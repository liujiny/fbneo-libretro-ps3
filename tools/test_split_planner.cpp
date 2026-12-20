#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cassert>

#define E12_SPU_BATCH_CAP 304u
#include "../src/burn/devices/spu/epic12_spu_batch_protocol.h"
#include "e12_split_planner.h"

static const unsigned VRAM_W = 8192;
static const unsigned VRAM_H = 4096;

/* Exact scalar execution of a single E12SpuJob on VRAM (matching SPU semantics) */
static void exec_job_scalar(std::vector<uint16_t> &vram, const E12SpuJob &j)
{
    const unsigned sx_px = (j.src_ea + j.src_offset) / 2;
    const unsigned dx_px = (j.dst_ea + j.dst_offset) / 2;
    const unsigned sy0 = j.reserved[0];
    const unsigned dy0 = j.reserved[1];
    const bool flipx = (j.flags & E12_SPU_FLIPX) != 0;
    const bool flipy = (j.flags & E12_SPU_FLIPY) != 0;
    std::vector<uint16_t> src_buf(j.width);
    for (unsigned row = 0; row < j.height; ++row) {
        const unsigned sy = (sy0 + (flipy ? (j.height - 1u - row) : row)) & 4095u;
        const unsigned dy = dy0 + row;
        const uint16_t *srow = &vram[sy * VRAM_W + sx_px];
        uint16_t *drow = &vram[dy * VRAM_W + dx_px];
        memcpy(src_buf.data(), srow, j.width * sizeof(uint16_t));
        for (unsigned x = 0; x < j.width; ++x) {
            uint16_t sp = src_buf[flipx ? (j.width - 1u - x) : x];
            drow[x] = e12_spu_scalar(sp, drow[x], &j);
        }
    }
}

/* Exact SPU band clipping from epic12_spu_probe.c lines 717-735 */
static void exec_band(std::vector<uint16_t> &vram, const E12SpuJob *jobs, unsigned count,
                      unsigned band_y0, unsigned band_y1)
{
    for (unsigned i = 0; i < count; ++i) {
        E12SpuJob j = jobs[i];
        if (band_y1 > band_y0) {
            const unsigned jy0 = j.reserved[1], jy1 = jy0 + j.height;
            const unsigned lo = jy0 > band_y0 ? jy0 : band_y0;
            const unsigned hi = jy1 < band_y1 ? jy1 : band_y1;
            if (lo >= hi) continue;
            const unsigned skip = lo - jy0, new_h = hi - lo;
            if (new_h != j.height) {
                const unsigned source_start = (j.flags & E12_SPU_FLIPY) ? (j.height - skip - new_h) : skip;
                j.reserved[0] = (j.reserved[0] + source_start) & 4095u;
                j.reserved[1] = lo;
                j.height = new_h;
            }
        }
        exec_job_scalar(vram, j);
    }
}

static bool make_job(E12SpuJob &j, int sx, int sy, int dx, int dy, int w, int h,
                     unsigned flags, unsigned sa = 16, unsigned da = 16)
{
    return e12_spu_prepare(&j, sx, sy, dx, dy, w, h, 0, 0, 8191, 4095,
                           flags, sa, da, 31, 31, 31) != 0;
}

static uint32_t rng_state = 0x12345678u;
static uint32_t xorshift() {
    uint32_t x = rng_state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return rng_state = x;
}

static void verify_batch(const char *name, const std::vector<E12SpuJob> &jobs,
                         unsigned max_workers, bool expect_multi = false)
{
    static std::vector<uint16_t> vram_init(VRAM_W * VRAM_H);
    static std::vector<uint16_t> ref(VRAM_W * VRAM_H);
    static std::vector<uint16_t> got(VRAM_W * VRAM_H);
    static bool inited = false;
    if (!inited) {
        for (size_t i = 0; i < vram_init.size(); ++i)
            vram_init[i] = (uint16_t)((i * 2654435761u) >> 16) | 0x8000u;
        ref = vram_init;
        got = vram_init;
        inited = true;
    }

    /* Collect all touched destination rows to avoid copying 64 MiB per batch */
    uint8_t touched[VRAM_H] = {0};
    for (size_t i = 0; i < jobs.size(); ++i) {
        for (unsigned r = 0; r < jobs[i].height; ++r)
            touched[(jobs[i].reserved[1] + r) & 4095u] = 1;
    }
    auto reset_touched = [&](std::vector<uint16_t> &buf) {
        for (unsigned y = 0; y < VRAM_H; ++y)
            if (touched[y]) memcpy(&buf[y * VRAM_W], &vram_init[y * VRAM_W], VRAM_W * sizeof(uint16_t));
    };

    reset_touched(ref);
    for (size_t i = 0; i < jobs.size(); ++i) exec_job_scalar(ref, jobs[i]);

    E12PlanSeg segs[E12_SPU_BATCH_CAP];
    E12PlanStats stats = {0, 0, 0, 0};
    unsigned nsegs = e12_plan_segments(jobs.data(), (unsigned)jobs.size(), max_workers, segs, &stats);
    assert(nsegs >= 1);
    assert(segs[0].start == 0);
    assert(segs[nsegs - 1].end == jobs.size());
    for (unsigned s = 0; s < nsegs; ++s) {
        assert(segs[s].end > segs[s].start);
        if (s > 0) assert(segs[s].start == segs[s - 1].end);
        if (segs[s].multi) {
            assert(segs[s].workers >= 2 && segs[s].workers <= max_workers);
            for (unsigned w = 0; w < segs[s].workers; ++w)
                assert(segs[s].bands[w + 1] > segs[s].bands[w]);
            assert(segs[s].bands[0] == segs[s].y0);
            assert(segs[s].bands[segs[s].workers] == segs[s].y1 + 1);
        }
    }

    bool any_multi = false;
    unsigned multi_jobs = 0;
    for (unsigned s = 0; s < nsegs; ++s) {
        if (segs[s].multi) { any_multi = true; multi_jobs += (segs[s].end - segs[s].start); }
    }
    if (expect_multi) assert(any_multi);

    /* Test forward AND reverse worker execution orders to catch ANY RAW/WAR race! */
    for (int order = 0; order < 2; ++order) {
        reset_touched(got);
        for (unsigned s = 0; s < nsegs; ++s) {
            const E12PlanSeg &seg = segs[s];
            const unsigned scnt = seg.end - seg.start;
            if (!seg.multi) {
                exec_band(got, jobs.data() + seg.start, scnt, 0, 0);
            } else if (order == 0) {
                for (unsigned w = 0; w < seg.workers; ++w)
                    exec_band(got, jobs.data() + seg.start, scnt, seg.bands[w], seg.bands[w + 1]);
            } else {
                for (int w = (int)seg.workers - 1; w >= 0; --w)
                    exec_band(got, jobs.data() + seg.start, scnt, seg.bands[w], seg.bands[w + 1]);
            }
        }
        for (unsigned y = 0; y < VRAM_H; ++y) {
            if (!touched[y]) continue;
            if (memcmp(&ref[y * VRAM_W], &got[y * VRAM_W], VRAM_W * sizeof(uint16_t)) != 0) {
                for (unsigned x = 0; x < VRAM_W; ++x) {
                    if (ref[y * VRAM_W + x] != got[y * VRAM_W + x]) {
                        fprintf(stderr, "FAIL [%s] order=%d mismatch at y=%u x=%u ref=%04x got=%04x\n",
                                name ? name : "rand", order, y, x, ref[y * VRAM_W + x], got[y * VRAM_W + x]);
                        exit(1);
                    }
                }
            }
        }
    }
    /* Restore touched rows so next test sees clean vram_init */
    reset_touched(ref);
    reset_touched(got);

    if (name) {
        printf("PASS %-24s jobs=%3zu segs=%u multi_jobs=%3u raw=%u war=%u idy=%u coal=%u\n",
               name, jobs.size(), nsegs, multi_jobs,
               stats.raw_splits, stats.war_splits, stats.id_y_saved, stats.coalesced_singles);
    }
}

int main()
{
    /* Test 1: ab4 Pattern A (304 jobs, p=2 writes [128,368), i=5 reads [128,240) writes [128,368) shifted) */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        for (int k = 0; k < 5; ++k) {
            assert(make_job(j, 1000 + k * 40, 500, 160, 128 + k * 2, 64, 120, E12_SPU_BLEND));
            jobs.push_back(j);
        }
        /* Job 5: reads from dx=160..224, sy=128..240 and writes to dx=260..324, dy=150..262 (cross-band RAW) */
        assert(make_job(j, 160, 128, 260, 150, 64, 112, E12_SPU_BLEND));
        jobs.push_back(j);
        /* Remaining 298 independent sprites across Y=128..368 */
        for (int k = 6; k < 304; ++k) {
            int y = 128 + (k * 17) % 200;
            assert(make_job(j, 2000 + (k % 10) * 64, 800, 160 + (k % 8) * 32, y, 32, 32,
                            E12_SPU_TRANSPARENT | E12_SPU_BLEND));
            jobs.push_back(j);
        }
        verify_batch("ab4_pattern_A_304", jobs, 4, true);
    }

    /* Test 2: ab4 Pattern B (65 jobs, early offscreen write, last 2 read back) */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        assert(make_job(j, 1200, 900, 3024, 40, 16, 16, 0));
        jobs.push_back(j);
        for (int k = 1; k < 63; ++k) {
            int y = 128 + (k * 13) % 200;
            assert(make_job(j, 1500, 900, 100 + (k % 6) * 32, y, 32, 32, E12_SPU_BLEND));
            jobs.push_back(j);
        }
        /* Job 63 reads offscreen x=3024, y=40..56 -> writes screen y=200..216 */
        assert(make_job(j, 3024, 40, 120, 200, 16, 16, E12_SPU_BLEND));
        jobs.push_back(j);
        assert(make_job(j, 3024, 40, 140, 220, 16, 16, E12_SPU_BLEND));
        jobs.push_back(j);
        verify_batch("ab4_pattern_B_65", jobs, 4, true);
    }

    /* Test 3: WAR hazard (earlier job reads screen Y=140..200 -> writes Y=240..300;
     * later job writes Y=140..200; without WAR split, worker 0 would overwrite Y=140..200
     * before worker 2 reads it!) */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        for (int k = 0; k < 20; ++k) {
            assert(make_job(j, 200, 140, 200, 240, 64, 60, 0));
            jobs.push_back(j);
            assert(make_job(j, 1000 + k * 8, 500, 200, 140, 64, 60, 0));
            jobs.push_back(j);
        }
        verify_batch("war_hazard_chain", jobs, 4, false);
    }

    /* Test 4: Identity-Y RAW & WAR (safe without split!) */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        for (int k = 0; k < 40; ++k) {
            assert(make_job(j, 1000, 600, 100, 128, 32, 200, E12_SPU_BLEND));
            jobs.push_back(j);
            /* Identity-Y read of x=100, y=128..328 writing x=200, y=128..328 */
            assert(make_job(j, 100, 128, 200, 128, 32, 200, E12_SPU_BLEND));
            jobs.push_back(j);
        }
        verify_batch("identity_y_safe", jobs, 4, true);
    }

    /* Test 5: FlipY + Y-wrap around 4096 */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        for (int k = 0; k < 24; ++k) {
            assert(make_job(j, 1000, 500, 300, 0, 48, 40, 0));
            jobs.push_back(j);
            assert(make_job(j, 300, 4080, 300, 100 + k * 4, 48, 32, E12_SPU_FLIPY | E12_SPU_FLIPX));
            jobs.push_back(j);
        }
        verify_batch("flipy_ywrap_4096", jobs, 4, false);
    }

    /* Test 6: 200 randomized stress batches across 2, 3, 4, 5 workers */
    for (int t = 0; t < 200; ++t) {
        unsigned n = 1 + (xorshift() % 180);
        unsigned workers = 2 + (t % 4);
        std::vector<E12SpuJob> jobs;
        jobs.reserve(n);
        for (unsigned k = 0; k < n; ++k) {
            /* Concentrate coordinates into a small hot box to provoke lots of RAW/WAR/WAW */
            int sx = (xorshift() % 6) * 32 + (xorshift() % 7);
            int dx = (xorshift() % 6) * 32 + (xorshift() % 7);
            int sy = (xorshift() % 20 == 0) ? (4080 + (xorshift() % 16)) : (100 + (xorshift() % 180));
            int dy = 100 + (xorshift() % 180);
            int w = 8 + (xorshift() % 56);
            int h = 4 + (xorshift() % 44);
            unsigned flags = xorshift() & 15u;
            E12SpuJob j;
            if (make_job(j, sx, sy, dx, dy, w, h, flags))
                jobs.push_back(j);
        }
        if (!jobs.empty()) verify_batch(nullptr, jobs, workers, false);
    }
    printf("PASS 200 randomized RAW/WAR/WAW/FlipY/Y-wrap stress batches (2..5 workers, fwd+rev order)\n");
    /* Test 7: Pixel-exact adjacent 2px narrow columns sharing 16B aligned chunks (zero false-positive splits!) */
    {
        std::vector<E12SpuJob> jobs;
        E12SpuJob j;
        /* Even columns write x=800, 804, 808...; odd jobs read x=802, 806, 810... (same 16B chunk, different pixels!) */
        for (int k = 0; k < 20; ++k) {
            int x_w = 800 + k * 4;
            int x_r = x_w + 2;
            assert(make_job(j, 2000 + k * 8, 500, x_w, 100 + k * 4, 2, 32, 0));
            jobs.push_back(j);
            assert(make_job(j, x_r, 100 + k * 4, 100 + k * 4, 200 + k * 4, 2, 32, 0));
            jobs.push_back(j);
        }
        E12PlanSeg segs[E12_SPU_BATCH_CAP];
        E12PlanStats stats = {0, 0, 0, 0};
        unsigned nsegs = e12_plan_segments(jobs.data(), (unsigned)jobs.size(), 4, segs, &stats);
        assert(stats.raw_splits == 0 && stats.war_splits == 0 && nsegs == 1 && segs[0].multi == 1);
        verify_batch("narrow_2px_no_false_pos", jobs, 4, true);
    }

    /* Test 8: 500 randomized narrow-column (1..4px) stress batches */
    for (int t = 0; t < 500; ++t) {
        unsigned n = 12 + (xorshift() % 120);
        unsigned workers = 2 + (t % 4);
        std::vector<E12SpuJob> jobs;
        jobs.reserve(n);
        for (unsigned k = 0; k < n; ++k) {
            int sx = 768 + (xorshift() % 32);
            int dx = 768 + (xorshift() % 32);
            int sy = (xorshift() % 16 == 0) ? (4084 + (xorshift() % 12)) : (60 + (xorshift() % 120));
            int dy = 60 + (xorshift() % 120);
            int w = 1 + (xorshift() % 4);
            int h = 4 + (xorshift() % 32);
            unsigned flags = xorshift() & 15u;
            E12SpuJob j;
            if (make_job(j, sx, sy, dx, dy, w, h, flags))
                jobs.push_back(j);
        }
        if (!jobs.empty()) verify_batch(nullptr, jobs, workers, false);
    }
    printf("PASS 500 randomized narrow-column (1..4px) stress batches (2..5 workers, fwd+rev order)\n");
    return 0;
}
