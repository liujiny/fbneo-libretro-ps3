/* Host differential test for src/burn/snd/spu/mpeg_amm_spu.h vs src/burn/snd/mpeg_audio.cpp
 * using real CV1000 u23 + u24 sound ROMs (mmpork, ddpdfk, ibara).
 *
 * Build & run:
 *   g++ -O2 -frounding-math -I/tmp/mpeg_stub -Isrc/burn/snd \
 *       tools/test_mpeg_spu_diff.cpp src/burn/snd/mpeg_audio.cpp -lm \
 *       -o /tmp/test_mpeg_spu_diff && /tmp/test_mpeg_spu_diff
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
#include "mpeg_audio.h"
#include "spu/mpeg_amm_spu.h"

#if defined(__clang__) || defined(_MSC_VER)
#pragma STDC FENV_ACCESS ON
#endif

static const uint8_t *g_host_rom = nullptr;
static uint32_t g_host_rom_size = 0;
static constexpr uint32_t FAKE_UNALIGNED_EA = 0x10000025u; /* +37 bytes: deliberately non-128B aligned */
static uint64_t g_dma_calls = 0;

extern "C" void amm_host_dma_fetch(void *ls, uint32_t ea, uint32_t len) {
    if ((ea & 127u) != 0u || (len & 127u) != 0u || len == 0u || len > 16384u) {
        fprintf(stderr, "FATAL: illegal SPU DMA ea=0x%08x len=%u\n", ea, len);
        std::exit(2);
    }
    ++g_dma_calls;
    uint8_t *dst = static_cast<uint8_t *>(ls);
    for (uint32_t i = 0; i < len; ++i) {
        uint32_t cur = ea + i;
        if (cur >= FAKE_UNALIGNED_EA && cur < FAKE_UNALIGNED_EA + g_host_rom_size) {
            dst[i] = g_host_rom[cur - FAKE_UNALIGNED_EA];
        } else {
            dst[i] = 0xAAu; /* sentinel outside ROM range */
        }
    }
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
    /* Exact match with d_cv1k.cpp:668 BurnByteswap(DrvSoundROM, 0x800000) */
    for (size_t i = 0; i < 0x800000; i += 2) {
        std::swap(rom[i], rom[i + 1]);
    }
    return true;
}

static int run_diff_for_game(const char *name, const std::vector<uint8_t> &rom,
                             int round_mode, int max_diff_tol, double max_rms_tol) {
    g_host_rom = rom.data();
    g_host_rom_size = 0x800000u;
    g_dma_calls = 0;

    mpeg_audio ref(rom.data(), mpeg_audio::AMM, false, 0);
    AmmDecoder cand;
    AmmRomWin win;

    int64_t phrases_tested = 0;
    int64_t total_frames = 0;
    int64_t total_samples = 0;
    int64_t exact_samples = 0;
    int64_t diff_le1 = 0;
    int max_abs_diff = 0;
    double sq_err_sum = 0.0;

    int16_t out_ref[0x1000];
    int16_t out_cand[0x1000];
    const int limit_bits = 0x800000 * 8;

    for (int phrase = 0; phrase < 256; ++phrase) {
        uint32_t offs = ((uint32_t)rom[4 * phrase + 1] << 16)
                      | ((uint32_t)rom[4 * phrase + 2] << 8)
                      | ((uint32_t)rom[4 * phrase + 3]);
        if (offs == 0 || offs >= 0x800000u) continue;

        ++phrases_tested;
        ref.clear();
        amm_decoder_clear(&cand);
        amm_rom_win_init(&win, FAKE_UNALIGNED_EA, 0x800000u);

        int pos_ref = static_cast<int>(offs * 8u);
        int32_t pos_cand = pos_ref;

        for (int blk = 0; blk < 128; ++blk) {
            int rem_r = 0, sr_r = 0, ch_r = 0;
            int rem_c = 0, sr_c = 0, ch_c = 0;

            std::fesetround(FE_TONEAREST);
            bool ok_r = ref.decode_buffer(pos_ref, limit_bits, out_ref, rem_r, sr_r, ch_r);

            std::fesetround(round_mode);
            bool ok_c = amm_decode_buffer(&cand, &win, &pos_cand, limit_bits, out_cand, &rem_c, &sr_c, &ch_c) != 0;
            std::fesetround(FE_TONEAREST);

            if (ok_r != ok_c || pos_ref != pos_cand || rem_r != rem_c || sr_r != sr_c || ch_r != ch_c) {
                fprintf(stderr, "FAIL [%s mode=%d] phrase=%d blk=%d ok=%d/%d pos=%d/%d rem=%d/%d sr=%d/%d ch=%d/%d\n",
                        name, round_mode, phrase, blk, ok_r, ok_c, pos_ref, pos_cand, rem_r, rem_c, sr_r, sr_c, ch_r, ch_c);
                return 1;
            }
            if (!ok_r || rem_r == 0) break;

            ++total_frames;
            int n = rem_r * ch_r;
            for (int i = 0; i < n; ++i) {
                int d = std::abs((int)out_ref[i] - (int)out_cand[i]);
                if (d == 0) ++exact_samples;
                if (d <= 1) ++diff_le1;
                if (d > max_abs_diff) max_abs_diff = d;
                sq_err_sum += (double)d * (double)d;
            }
            total_samples += n;
            if (rem_r < 1152) break; /* last_block */
        }
    }

    /* Truncation / limit_hit parity check across valid phrases */
    int trunc_checks = 0;
    int trunc_hits = 0;
    for (int phrase = 0; phrase < 256 && trunc_checks < 5; ++phrase) {
        uint32_t offs = ((uint32_t)rom[4 * phrase + 1] << 16)
                      | ((uint32_t)rom[4 * phrase + 2] << 8)
                      | ((uint32_t)rom[4 * phrase + 3]);
        if (offs == 0 || offs >= 0x7ff000u) continue;
        ++trunc_checks;
        for (int delta = 1; delta <= 3500; delta += 5) {
            ref.clear();
            amm_decoder_clear(&cand);
            amm_rom_win_init(&win, FAKE_UNALIGNED_EA, 0x800000u);
            int pr = static_cast<int>(offs * 8u);
            int32_t pc = pr;
            int lim = pr + delta;
            int rr = 0, sr = 0, cr = 0;
            int rc = 0, sc = 0, cc = 0;
            bool ok_r = ref.decode_buffer(pr, lim, out_ref, rr, sr, cr);
            bool ok_c = amm_decode_buffer(&cand, &win, &pc, lim, out_cand, &rc, &sc, &cc) != 0;
            if (ok_r != ok_c || pr != pc || (ok_r && (rr != rc || sr != sc || cr != cc))) {
                fprintf(stderr, "FAIL [%s] trunc phrase=%d delta=%d ok=%d/%d pos=%d/%d rem=%d/%d\n",
                        name, phrase, delta, ok_r, ok_c, pr, pc, rr, rc);
                return 1;
            }
            if (!ok_r) ++trunc_hits;
        }
    }

    double rms = total_samples ? std::sqrt(sq_err_sum / (double)total_samples) : 0.0;
    const char *mname = (round_mode == FE_TOWARDZERO) ? "SPU_TRUNC" : "IEEE_NEAR";
    bool pass = (total_frames > 0 && max_abs_diff <= max_diff_tol && rms <= max_rms_tol);
    printf("%s [%s %-9s] phrases=%lld frames=%lld samples=%lld exact=%.2f%% <=1=%.2f%% max_diff=%d rms=%.4f trunc_hits=%d dma=%llu\n",
           pass ? "PASS" : "FAIL", name, mname,
           (long long)phrases_tested, (long long)total_frames, (long long)total_samples,
           total_samples ? (100.0 * exact_samples / total_samples) : 0.0,
           total_samples ? (100.0 * diff_le1 / total_samples) : 0.0,
           max_abs_diff, rms, trunc_hits, (unsigned long long)g_dma_calls);
    return pass ? 0 : 1;
}

int main() {
    struct GameRom { const char *name; const char *u23; const char *u24; };
    const GameRom games[] = {
        { "mmpork", "roms/mmpork/u23",     "roms/mmpork/u24"     },
        { "ddpdfk", "roms/ddpdfk/u23.bin", "roms/ddpdfk/u24.bin" },
        { "ibara",  "roms/ibara/u23.bin",  "roms/ibara/u24.bin"  },
    };

    printf("AmmDecoder sizeof=%zu B, AmmRomWin sizeof=%zu B, shared tables: cos=%zu synth=%zu idx=%zu bits=%zu sf=%zu band=%zu (total=%zu B)\n",
           sizeof(AmmDecoder), sizeof(AmmRomWin),
           sizeof(amm_cos_transposed), sizeof(amm_synthesis_filter),
           sizeof(amm_band_param_indexed_values), sizeof(amm_band_param_index_bits_count),
           sizeof(amm_scalefactors), sizeof(amm_band_infos),
           sizeof(amm_cos_transposed) + sizeof(amm_synthesis_filter) +
           sizeof(amm_band_param_indexed_values) + sizeof(amm_band_param_index_bits_count) +
           sizeof(amm_scalefactors) + sizeof(amm_band_infos));

    int fails = 0;
    for (const auto &g : games) {
        std::vector<uint8_t> rom;
        if (!load_cv1k_sound_rom(g.u23, g.u24, rom)) {
            fprintf(stderr, "ERROR: failed to load %s (%s + %s)\n", g.name, g.u23, g.u24);
            return 1;
        }
        fails += run_diff_for_game(g.name, rom, FE_TONEAREST,  2, 0.35);
        fails += run_diff_for_game(g.name, rom, FE_TOWARDZERO, 4, 0.70);
    }

    if (fails) {
        fprintf(stderr, "DIFF FAILED (%d failures)\n", fails);
        return 1;
    }
    printf("ALL 3 GAMES x 2 ROUNDING MODES + TRUNCATION CHECKS PASSED\n");
    return 0;
}
