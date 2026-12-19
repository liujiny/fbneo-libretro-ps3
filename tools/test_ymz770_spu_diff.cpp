/* Whole-chip host differential test:
 *   Candidate: src/burn/snd/spu/ymz770_spu_core.h + mpeg_amm_spu.h + ymz770_spu_protocol.h
 *   Reference: src/burn/snd/ymz770.cpp + src/burn/snd/stream.h + src/burn/snd/mpeg_audio.cpp
 *
 * Tests real CV1000 u23+u24 sound ROMs (mmpork, ddpdfk, ibara) across:
 *   - Real sequences (0x400..0x7ff table) + multi-channel SFX key-on/off/keep-playing/loop
 *   - Mid-frame register writes synchronized via CPU cycle timestamps
 *   - Global vlma / bsl / cpl (1, 2, 3) / mute transitions + volume=2.0 upsampling (16kHz -> 44.1kHz)
 *   - Mid-playback SAVE_STATE -> RESET -> LOAD_STATE round-trip continuity
 *   - Strict Cell SPU MFC DMA alignment (128B) & size (<=16384B) checks with non-aligned rom_ea
 */
#include <algorithm>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "burnint.h"
#include "ymz770.h"
#include "spu/ymz770_spu_core.h"

/* Globals required by FBNeo ymz770.cpp + stream.h */
INT32 nBurnSoundRate = 44100;
INT32 nBurnSoundLen = 735; /* 44100 / 60 */
INT32 nBurnFPS = 6000;
UINT32 nCurrentFrame = 0;
INT16 *pBurnSoundOut = nullptr;

static INT32 g_fake_cpu_cycles = 0;
static INT32 fake_cpu_cycles_cb() { return g_fake_cpu_cycles; }

/* Simulated XDR address space for strict MFC DMA verification */
static constexpr uint32_t EA_ROM_BASE    = 0x10000025u; /* Deliberately non-128B aligned (+37) */
static constexpr uint32_t EA_LOG_BASE    = 0x20000000u;
static constexpr uint32_t EA_PCM_BASE    = 0x20100000u;
static constexpr uint32_t EA_BACK_BASE   = 0x20200000u;
static constexpr uint32_t EA_STATE_BASE  = 0x20300000u;

static const uint8_t *g_xdr_rom = nullptr;
static uint32_t g_xdr_rom_size = 0;
static struct YmzWriteLog  g_xdr_log;
static struct YmzPcmRing   g_xdr_pcm;
static struct YmzChBacking g_xdr_back[16];
static struct YmzSpuStateBlob g_xdr_state;
static uint64_t g_dma_get_cnt = 0, g_dma_put_cnt = 0, g_dma_rom_cnt = 0;

static void check_dma_args(const char *op, uint32_t ea, uint32_t bytes) {
    if ((ea & 127u) != 0u || (bytes & 127u) != 0u || bytes == 0u || bytes > 16384u) {
        fprintf(stderr, "FATAL: illegal %s ea=0x%08x bytes=%u\n", op, ea, bytes);
        std::exit(2);
    }
}

static uint8_t *resolve_xdr(uint32_t ea, uint32_t bytes) {
    if (ea >= EA_LOG_BASE && ea + bytes <= EA_LOG_BASE + sizeof(g_xdr_log))
        return reinterpret_cast<uint8_t *>(&g_xdr_log) + (ea - EA_LOG_BASE);
    if (ea >= EA_PCM_BASE && ea + bytes <= EA_PCM_BASE + sizeof(g_xdr_pcm))
        return reinterpret_cast<uint8_t *>(&g_xdr_pcm) + (ea - EA_PCM_BASE);
    if (ea >= EA_BACK_BASE && ea + bytes <= EA_BACK_BASE + sizeof(g_xdr_back))
        return reinterpret_cast<uint8_t *>(g_xdr_back) + (ea - EA_BACK_BASE);
    if (ea >= EA_STATE_BASE && ea + bytes <= EA_STATE_BASE + sizeof(g_xdr_state))
        return reinterpret_cast<uint8_t *>(&g_xdr_state) + (ea - EA_STATE_BASE);
    fprintf(stderr, "FATAL: unmapped XDR DMA ea=0x%08x bytes=%u\n", ea, bytes);
    std::exit(2);
}

extern "C" void amm_host_dma_fetch(void *ls, uint32_t ea, uint32_t len) {
    check_dma_args("amm_dma_fetch", ea, len);
    ++g_dma_rom_cnt;
    uint8_t *dst = static_cast<uint8_t *>(ls);
    for (uint32_t i = 0; i < len; ++i) {
        uint32_t cur = ea + i;
        if (cur >= EA_ROM_BASE && cur < EA_ROM_BASE + g_xdr_rom_size)
            dst[i] = g_xdr_rom[cur - EA_ROM_BASE];
        else
            dst[i] = 0xAAu;
    }
}

extern "C" void ymz_host_dma_get(void *ls, uint32_t ea, uint32_t bytes) {
    check_dma_args("ymz_dma_get", ea, bytes);
    ++g_dma_get_cnt;
    memcpy(ls, resolve_xdr(ea, bytes), bytes);
}

extern "C" void ymz_host_dma_put(const void *ls, uint32_t ea, uint32_t bytes) {
    check_dma_args("ymz_dma_put", ea, bytes);
    ++g_dma_put_cnt;
    memcpy(resolve_xdr(ea, bytes), ls, bytes);
}

static bool load_cv1k_sound_rom(const char *u23_path, const char *u24_path, std::vector<uint8_t> &rom) {
    rom.assign(0x800100, 0);
    FILE *f1 = fopen(u23_path, "rb");
    FILE *f2 = fopen(u24_path, "rb");
    if (!f1 || !f2) {
        if (f1) fclose(f1);
        if (f2) fclose(f2);
        return false;
    }
    size_t r1 = fread(rom.data(), 1, 0x400000, f1);
    size_t r2 = fread(rom.data() + 0x400000, 1, 0x400000, f2);
    fclose(f1);
    fclose(f2);
    if (r1 != 0x400000 || r2 != 0x400000) return false;
    for (size_t i = 0; i < 0x800000; i += 2) std::swap(rom[i], rom[i + 1]);
    return true;
}

/* Helper mirroring PPU proxy logic */
struct PpuProxy {
    YmzSpuCore core;
    struct YmzSpuEcho echo;
    uint8_t cur_reg;
    uint32_t write_head;
    uint32_t seq;
    uint32_t pcm_slot;
    uint32_t sample_size;
    int32_t cpu_mhz;
    double volume;

    void init(uint32_t rom_size, int32_t mhz, double vol) {
        memset(&g_xdr_log, 0, sizeof(g_xdr_log));
        memset(&g_xdr_pcm, 0, sizeof(g_xdr_pcm));
        memset(g_xdr_back, 0, sizeof(g_xdr_back));
        memset(&g_xdr_state, 0, sizeof(g_xdr_state));
        memset(&echo, 0, sizeof(echo));
        cur_reg = 0;
        write_head = 0;
        seq = 0;
        pcm_slot = 0;
        cpu_mhz = mhz;
        volume = vol;

        struct YmzSpuSetup setup;
        memset(&setup, 0, sizeof(setup));
        setup.magic = YMZ_SPU_MAGIC;
        setup.chip_mode = 0; /* YMZ770C */
        setup.sample_rate_from = 16000;
        setup.sample_rate_to = (uint32_t)nBurnSoundRate;
        setup.rom_ea = EA_ROM_BASE;
        setup.rom_size = rom_size;
        setup.rom_mask = rom_size - 1u;
        setup.log_ea = EA_LOG_BASE;
        setup.pcm_ring_ea = EA_PCM_BASE;
        setup.ch_backing_ea = EA_BACK_BASE;
        setup.state_blob_ea = EA_STATE_BASE;
        ymz_core_init(&core, &setup);
        sample_size = core.sample_size;
    }

    uint32_t framelen() const {
        return (uint32_t)(((uint64_t)sample_size * (uint64_t)nBurnSoundLen) >> 16) + 1u;
    }

    uint32_t sync_pos() const {
        uint32_t fl = framelen();
        double pos = (double)fl * ((double)g_fake_cpu_cycles / ((double)cpu_mhz / ((double)nBurnFPS / 100.0)));
        int32_t ip = (int32_t)pos;
        if (ip < 0) ip = 0;
        if ((uint32_t)ip > fl) ip = (int32_t)fl;
        return (uint32_t)ip;
    }

    void write(int offset, uint8_t data) {
        if ((offset & 1) == 0) {
            cur_reg = data;
            return;
        }
        bool need_sync = (cur_reg < 0x40u || (cur_reg < 0x60u && (cur_reg & 3u) == 3u) || cur_reg >= 0x80u);
        uint32_t spos = need_sync ? sync_pos() : 0u;
        struct YmzLogEntry &e = g_xdr_log.entries[write_head & YMZ_LOG_MASK];
        e.src_pos = spos;
        e.reg = cur_reg;
        e.data = data;
        e.flags = need_sync ? YMZ_LOG_FLAG_SYNC_BEFORE : 0u;
        e.pad = 0;
        ++write_head;
    }

    void exec_cmd(uint32_t cmd, uint32_t target_src_pos, uint32_t frame_id) {
        struct YmzSpuBell bell;
        memset(&bell, 0, sizeof(bell));
        bell.magic = YMZ_SPU_MAGIC;
        bell.cmd = cmd;
        bell.write_head = write_head;
        bell.target_src_pos = target_src_pos;
        bell.framelen = framelen();
        bell.out_samples = (uint32_t)nBurnSoundLen;
        bell.pcm_slot = pcm_slot;
        bell.volume_q16 = (uint32_t)(volume * 65536.0 + 0.5);
        bell.frame_id = frame_id;
        bell.seq = ++seq;
        uint32_t st = ymz_core_execute_cmd(&core, &bell, &echo);
        if (st != 0) {
            fprintf(stderr, "FATAL: ymz_core_execute_cmd failed st=%u cmd=%u\n", st, cmd);
            std::exit(2);
        }
    }

    void render(int16_t *out, uint32_t frame_id) {
        exec_cmd(YMZ_CMD_RENDER_FRAME, framelen(), frame_id);
        memcpy(out, g_xdr_pcm.slots[pcm_slot].lr, (size_t)nBurnSoundLen * 4u);
        pcm_slot = (pcm_slot + 1u) & YMZ_PCM_SLOT_MASK;
    }
};

static void dual_write(PpuProxy &ppu, uint8_t reg, uint8_t data) {
    ymz770_write(0, reg);
    ymz770_write(1, data);
    ppu.write(0, reg);
    ppu.write(1, data);
}

static int run_chip_diff(const char *name, const std::vector<uint8_t> &rom,
                         int round_mode, int max_diff_tol, double max_rms_tol) {
    g_xdr_rom = rom.data();
    g_xdr_rom_size = 0x800000u;
    g_dma_get_cnt = g_dma_put_cnt = g_dma_rom_cnt = 0;

    std::vector<int16_t> ref_buf((size_t)nBurnSoundLen * 2u, 0);
    std::vector<int16_t> cand_buf((size_t)nBurnSoundLen * 2u, 0);
    pBurnSoundOut = ref_buf.data();

    ymz770_init(const_cast<uint8_t *>(rom.data()), 0x800000);
    ymz770_set_volume(2.0);
    ymz770_set_buffered(fake_cpu_cycles_cb, 100000000);
    ymz770_reset();

    PpuProxy ppu;
    ppu.init(0x800000u, 100000000, 2.0);

    /* Find first 2 non-empty sequences and first 6 non-empty phrases in this ROM */
    std::vector<uint8_t> valid_seqs, valid_phrases;
    for (int s = 0; s < 256 && valid_seqs.size() < 4; ++s) {
        uint32_t o = ((uint32_t)rom[0x400 + 4 * s + 1] << 16)
                   | ((uint32_t)rom[0x400 + 4 * s + 2] << 8)
                   | ((uint32_t)rom[0x400 + 4 * s + 3]);
        if (o > 0 && o < 0x7ff000u) valid_seqs.push_back((uint8_t)s);
    }
    for (int p = 0; p < 256 && valid_phrases.size() < 12; ++p) {
        uint32_t o = ((uint32_t)rom[4 * p + 1] << 16)
                   | ((uint32_t)rom[4 * p + 2] << 8)
                   | ((uint32_t)rom[4 * p + 3]);
        if (o > 0 && o < 0x7ff000u) valid_phrases.push_back((uint8_t)p);
    }

    int64_t total_samples = 0, exact_samples = 0, le2_samples = 0, nonzero_ref = 0;
    int max_abs_diff = 0;
    double sq_err_sum = 0.0;
    const int total_frames = 180;
    const int cycles_per_frame = 100000000 / 60;

    for (int f = 0; f < total_frames; ++f) {
        nCurrentFrame = (uint32_t)f;
        g_fake_cpu_cycles = 0;

        if (f == 0) {
            /* Global setup: unmute, vlma=128, cpl=1, bsl=1 */
            dual_write(ppu, 0x00, 0x02);
            dual_write(ppu, 0x01, 0x80);
            dual_write(ppu, 0x02, 0x11);
            /* Kick off 1 real sequence on seq 0 if present */
            if (!valid_seqs.empty()) {
                dual_write(ppu, 0x82, 0x00);
                dual_write(ppu, 0x83, 0x04);
                dual_write(ppu, 0x86, 0x0f);
                dual_write(ppu, 0x80, valid_seqs[0]);
                dual_write(ppu, 0x81, 0x03); /* KON + loop */
            }
            /* Trigger 4 direct SFX channels with varied pan/vol */
            for (int ch = 4; ch < 8 && (size_t)(ch - 4) < valid_phrases.size(); ++ch) {
                uint8_t base = (uint8_t)(0x40 + ch * 4);
                dual_write(ppu, base + 0, valid_phrases[ch - 4]);
                dual_write(ppu, base + 1, (uint8_t)(96 + (ch - 4) * 8));
                dual_write(ppu, base + 2, (uint8_t)(4 + (ch - 4) * 3));
                dual_write(ppu, base + 3, (ch == 4) ? 0x03 : 0x02); /* ch4 loops */
            }
        }

        /* Mid-frame register events at ~1/3 and ~2/3 of frame */
        if (f == 30 && valid_phrases.size() > 6) {
            g_fake_cpu_cycles = cycles_per_frame / 3;
            dual_write(ppu, 0x02, 0x22); /* cpl=2, bsl=2 */
            dual_write(ppu, 0x54, valid_phrases[5]);
            dual_write(ppu, 0x55, 110);
            dual_write(ppu, 0x56, 8);
            dual_write(ppu, 0x57, 0x02);
        }
        if (f == 60) {
            g_fake_cpu_cycles = (cycles_per_frame * 2) / 3;
            dual_write(ppu, 0x02, 0x31); /* cpl=3, bsl=1 */
            dual_write(ppu, 0x53, 0x06); /* Keep playing test on ch4 */
            dual_write(ppu, 0x5f, 0x00); /* Key-off ch7 */
        }
        if (f == 90) {
            /* Frame-boundary SAVE_STATE -> RESET -> LOAD_STATE round-trip (matches FBNeo DrvScan timing) */
            ppu.exec_cmd(YMZ_CMD_SAVE_STATE, 0, (uint32_t)f);
            struct YmzSpuStateBlob saved_blob = g_xdr_state;
            struct YmzChBacking saved_back[16];
            memcpy(saved_back, g_xdr_back, sizeof(saved_back));

            ppu.exec_cmd(YMZ_CMD_RESET, 0, (uint32_t)f);

            g_xdr_state = saved_blob;
            memcpy(g_xdr_back, saved_back, sizeof(saved_back));
            ppu.write_head = 0;
            ppu.exec_cmd(YMZ_CMD_LOAD_STATE, 0, (uint32_t)f);
        }
        if (f == 120) {
            g_fake_cpu_cycles = cycles_per_frame / 2;
            dual_write(ppu, 0x00, 0x03); /* Mute on */
        }
        if (f == 125) {
            g_fake_cpu_cycles = cycles_per_frame / 2;
            dual_write(ppu, 0x00, 0x02); /* Mute off */
            dual_write(ppu, 0x01, 0x98); /* Change vlma */
            dual_write(ppu, 0x02, 0x11); /* cpl=1, bsl=1 */
            if (valid_phrases.size() > 8) {
                dual_write(ppu, 0x58, valid_phrases[7]);
                dual_write(ppu, 0x59, 120);
                dual_write(ppu, 0x5a, 10);
                dual_write(ppu, 0x5b, 0x02);
            }
        }
        if (f == 150) {
            /* Also exercise mid-frame STEP pre-run before RENDER_FRAME */
            g_fake_cpu_cycles = cycles_per_frame / 2;
            ppu.exec_cmd(YMZ_CMD_STEP, ppu.sync_pos(), (uint32_t)f);
        }

        g_fake_cpu_cycles = cycles_per_frame;

        std::fesetround(FE_TONEAREST);
        ymz770_update(ref_buf.data(), nBurnSoundLen);

        std::fesetround(round_mode);
        ppu.render(cand_buf.data(), (uint32_t)f);
        std::fesetround(FE_TONEAREST);

        const int n = nBurnSoundLen * 2;
        for (int i = 0; i < n; ++i) {
            if (ref_buf[i] != 0) ++nonzero_ref;
            int d = std::abs((int)ref_buf[i] - (int)cand_buf[i]);
            if (d == 0) ++exact_samples;
            if (d <= 2) ++le2_samples;
            if (d > max_abs_diff) max_abs_diff = d;
            sq_err_sum += (double)d * (double)d;
        }
        total_samples += n;
    }

    ymz770_exit();

    double rms = total_samples ? std::sqrt(sq_err_sum / (double)total_samples) : 0.0;
    const char *mname = (round_mode == FE_TOWARDZERO) ? "SPU_TRUNC" : "IEEE_NEAR";
    bool pass = (nonzero_ref > 10000 && max_abs_diff <= max_diff_tol && rms <= max_rms_tol);
    printf("%s [%s %-9s] frames=%d samples=%lld nonzero=%lld exact=%.2f%% <=2=%.2f%% max_diff=%d rms=%.4f dma(get=%llu put=%llu rom=%llu)\n",
           pass ? "PASS" : "FAIL", name, mname, total_frames, (long long)total_samples, (long long)nonzero_ref,
           100.0 * exact_samples / total_samples, 100.0 * le2_samples / total_samples,
           max_abs_diff, rms,
           (unsigned long long)g_dma_get_cnt, (unsigned long long)g_dma_put_cnt, (unsigned long long)g_dma_rom_cnt);
    return pass ? 0 : 1;
}

int main() {
    struct GameRom { const char *name; const char *u23; const char *u24; };
    const GameRom games[] = {
        { "mmpork", "roms/mmpork/u23",     "roms/mmpork/u24"     },
        { "ddpdfk", "roms/ddpdfk/u23.bin", "roms/ddpdfk/u24.bin" },
        { "ibara",  "roms/ibara/u23.bin",  "roms/ibara/u24.bin"  },
    };

    printf("YmzSpuCore sizeof=%zu B (protocol: setup=%zu bell=%zu echo=%zu log=%zu pcm=%zu backing=%zu state=%zu)\n",
           sizeof(YmzSpuCore), sizeof(struct YmzSpuSetup), sizeof(struct YmzSpuBell),
           sizeof(struct YmzSpuEcho), sizeof(struct YmzWriteLog), sizeof(struct YmzPcmRing),
           sizeof(struct YmzChBacking), sizeof(struct YmzSpuStateBlob));

    int fails = 0;
    for (const auto &g : games) {
        std::vector<uint8_t> rom;
        if (!load_cv1k_sound_rom(g.u23, g.u24, rom)) {
            fprintf(stderr, "ERROR: failed to load %s (%s + %s)\n", g.name, g.u23, g.u24);
            return 1;
        }
        fails += run_chip_diff(g.name, rom, FE_TONEAREST,  8, 0.35);
        fails += run_chip_diff(g.name, rom, FE_TOWARDZERO, 12, 0.70);
    }

    if (fails) {
        fprintf(stderr, "WHOLE-CHIP YMZ770 DIFF FAILED (%d failures)\n", fails);
        return 1;
    }
    printf("ALL 3 GAMES x 2 ROUNDING MODES + SAVE/LOAD ROUND-TRIP PASSED\n");
    return 0;
}
