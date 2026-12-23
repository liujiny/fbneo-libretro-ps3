/* Lightweight CV1000 PS3 FPS & Phase Timing Stats (zero hot-path I/O, zero heap).
 * Enabled only when -DCV1K_FPS_STATS=1 on __PS3__.
 * - Uses 79.8 MHz PPU timebase (mftb) at DrvFrame boundaries (p0=SH3 CPU, p1=YMZ770, p2=EPIC12).
 * - Logs 1 rolling line every 120 frames (~2s) to /dev_hdd0/tmp/cv1k_fps.log.
 * - Maintains a 600-bin (0.1 ms resolution, 0..60 ms) BSS histogram for exact P50/P95/P99 on DrvExit.
 * - Reports optional 5th-SPU audio and universal SH-3 JIT (Fastmem/Stamp/Block-Link) counters.
 */
#ifndef FBNEO_CV1K_FPS_STATS_H
#define FBNEO_CV1K_FPS_STATS_H

#if defined(__PS3__) && defined(CV1K_FPS_STATS) && CV1K_FPS_STATS

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#if !defined(__PSL1GHT__)
#include <sys/sys_time.h>
#endif

#define CV1K_FPS_STR1(x) #x
#define CV1K_FPS_STR(x)  CV1K_FPS_STR1(x)
#ifndef CV1K_FPS_TAG
#define CV1K_FPS_TAG cv1k
#endif
#define CV1K_FPS_TAG_STR CV1K_FPS_STR(CV1K_FPS_TAG)

#ifndef CV1K_FPS_WINDOW_FRAMES
#define CV1K_FPS_WINDOW_FRAMES 120u
#endif

#define CV1K_FPS_LOG_PATH "/dev_hdd0/tmp/cv1k_fps.log"
#define CV1K_FPS_HIST_BINS 600u /* 0.1 ms per bin, 0.0 .. 59.9+ ms */

#if defined(YMZ770_SPU_OFFLOAD) && YMZ770_SPU_OFFLOAD
extern "C" void ymz770_spu_get_telemetry(uint32_t *ready, uint32_t *cmds,
                                         uint32_t *decodes, uint64_t *spu_ticks);
#endif

#if defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
extern "C" void sh3_drc_fastmem_get_stats(uint32_t *win_base, uint32_t *faults,
                                          uint32_t *patches, uint32_t *learned);
#endif

#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
extern "C" void sh3_drc_link_get_stats(uint32_t *links_created, uint32_t *links_unlinked,
                                       uint32_t *stamp_clean, uint32_t *stamp_dirty,
                                       uint32_t *dyn_ic_fills);
#endif

extern "C" void epic12_spu_get_telemetry(unsigned long long *blit_ticks,
                                         unsigned long long *spu_wait_ticks,
                                         unsigned *batches,
                                         unsigned *multi_batches,
                                         unsigned *segs_single,
                                         unsigned *fallbacks);

struct Cv1kFpsStats {
    int active;
    double tb_mhz;
    char game_name[48];

    /* Per-frame scratch */
    uint64_t f_enter_tb;
    uint64_t f_prev_enter_tb;
    uint64_t p0_tb, p1_tb, p2_tb, p2_drain_tb, p2_draw_tb;
    uint64_t phase_t0;

    /* Rolling 120-frame window */
    uint32_t win_frames;
    uint64_t win_wall_tb;
    uint64_t win_emu_tb;
    uint64_t win_p0_tb;
    uint64_t win_p1_tb;
    uint64_t win_p2_tb;
    uint64_t win_p2_drain_tb;
    uint64_t win_p2_draw_tb;
    uint64_t win_max_p2_drain_tb;
    uint64_t win_max_p2_draw_tb;
    uint64_t win_max_emu_tb;
    uint64_t win_max_wall_tb;

    /* Session totals (skipping first 60 warmup frames for summary percentiles) */
    uint32_t total_frames;
    uint32_t steady_frames;
    uint64_t tot_wall_tb;
    uint64_t tot_emu_tb;
    uint64_t tot_p0_tb;
    uint64_t tot_p1_tb;
    uint64_t tot_p2_tb;
    uint64_t tot_p2_drain_tb;
    uint64_t tot_p2_draw_tb;
    uint64_t min_emu_tb;
    uint64_t max_emu_tb;
    uint32_t slow_gt16_frames;
    uint32_t emu_hist[CV1K_FPS_HIST_BINS];

    /* Previous SPU5 telemetry snapshot for window deltas */
    uint32_t prev_spu5_cmds;
    uint32_t prev_spu5_decodes;
    uint64_t prev_spu5_ticks;

    /* Previous EPIC12 worker/SPU telemetry snapshot for window deltas */
    unsigned long long prev_e12_blit_tb;
    unsigned long long prev_e12_spu_tb;
    unsigned prev_e12_batches;
    unsigned prev_e12_multi;
    unsigned prev_e12_s1;
    unsigned prev_e12_fb;
    unsigned long long steady_e12_blit_base;
    unsigned long long steady_e12_spu_base;
    int steady_e12_captured;
    struct Epic12SpuDetail prev_e12_det;
};

static Cv1kFpsStats g_cv1k_fps;

static inline uint64_t cv1k_fps_tb(void) {
    uint64_t v;
    __asm__ __volatile__("mftb %0" : "=r"(v));
    return v;
}

static void cv1k_fps_write_line(const char *s, int trunc) {
    int flags = O_WRONLY | O_CREAT | (trunc ? O_TRUNC : O_APPEND);
    int fd = open(CV1K_FPS_LOG_PATH, flags, 0666);
    if (fd < 0) return;
    size_t len = strlen(s);
    if (len > 0) {
        if (write(fd, s, len) < 0) {}
    }
    close(fd);
}

static void cv1k_fps_init(const char *game_name, int aot_enabled) {
    memset(&g_cv1k_fps, 0, sizeof(g_cv1k_fps));
#if defined(__PSL1GHT__)
    uint64_t freq = 79800000ULL;
#else
    uint64_t freq = sys_time_get_timebase_frequency();
#endif
    g_cv1k_fps.tb_mhz = (freq > 0) ? ((double)freq / 1e6) : 79.8;
    if (game_name && game_name[0]) {
        strncpy(g_cv1k_fps.game_name, game_name, sizeof(g_cv1k_fps.game_name) - 1);
    } else {
        strcpy(g_cv1k_fps.game_name, "unknown");
    }
    g_cv1k_fps.min_emu_tb = ~0ULL;
    g_cv1k_fps.active = 1;

    uint32_t spu5_ready = 0, spu5_cmds = 0, spu5_dec = 0;
    uint64_t spu5_ticks = 0;
#if defined(YMZ770_SPU_OFFLOAD) && YMZ770_SPU_OFFLOAD
    ymz770_spu_get_telemetry(&spu5_ready, &spu5_cmds, &spu5_dec, &spu5_ticks);
#endif
    uint32_t fm_win = 0, fm_flt = 0, fm_pat = 0, fm_lrn = 0;
#if defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
    sh3_drc_fastmem_get_stats(&fm_win, &fm_flt, &fm_pat, &fm_lrn);
#endif
    (void)spu5_cmds; (void)spu5_dec; (void)spu5_ticks;
    (void)fm_flt; (void)fm_pat; (void)fm_lrn;

    epic12_spu_get_telemetry(&g_cv1k_fps.prev_e12_blit_tb, &g_cv1k_fps.prev_e12_spu_tb,
                             &g_cv1k_fps.prev_e12_batches, &g_cv1k_fps.prev_e12_multi,
                             &g_cv1k_fps.prev_e12_s1, &g_cv1k_fps.prev_e12_fb);
    epic12_spu_get_detail(&g_cv1k_fps.prev_e12_det);

    char buf[384];
    snprintf(buf, sizeof(buf),
             "=== CV1K FPS STATS BEGIN ===\n"
             "game=%s tag=%s aot=%d spu5_ready=%u fastmem_win=0x%08X tb_mhz=%.2f window=%u\n",
             g_cv1k_fps.game_name, CV1K_FPS_TAG_STR, aot_enabled,
             spu5_ready, fm_win, g_cv1k_fps.tb_mhz, (unsigned)CV1K_FPS_WINDOW_FRAMES);
    cv1k_fps_write_line(buf, 1);
}

static inline void cv1k_fps_frame_begin(void) {
    if (!g_cv1k_fps.active) return;
    uint64_t now = cv1k_fps_tb();
    if (g_cv1k_fps.f_prev_enter_tb != 0) {
        uint64_t wdt = now - g_cv1k_fps.f_prev_enter_tb;
        g_cv1k_fps.win_wall_tb += wdt;
        if (wdt > g_cv1k_fps.win_max_wall_tb) g_cv1k_fps.win_max_wall_tb = wdt;
        if (g_cv1k_fps.total_frames >= 60u) g_cv1k_fps.tot_wall_tb += wdt;
    }
    g_cv1k_fps.f_prev_enter_tb = now;
    g_cv1k_fps.f_enter_tb = now;
    g_cv1k_fps.p0_tb = 0;
    g_cv1k_fps.p1_tb = 0;
    g_cv1k_fps.p2_tb = 0;
    g_cv1k_fps.p2_drain_tb = 0;
    g_cv1k_fps.p2_draw_tb = 0;
}

static inline void cv1k_fps_phase_begin(void) {
    if (!g_cv1k_fps.active) return;
    g_cv1k_fps.phase_t0 = cv1k_fps_tb();
}

static inline void cv1k_fps_phase_end(int phase) {
    if (!g_cv1k_fps.active) return;
    uint64_t dt = cv1k_fps_tb() - g_cv1k_fps.phase_t0;
    if (phase == 0)      g_cv1k_fps.p0_tb += dt;
    else if (phase == 1) g_cv1k_fps.p1_tb += dt;
    else if (phase == 2) { g_cv1k_fps.p2_drain_tb += dt; g_cv1k_fps.p2_tb += dt; }
    else if (phase == 3) { g_cv1k_fps.p2_draw_tb  += dt; g_cv1k_fps.p2_tb += dt; }
}

static uint32_t cv1k_fps_percentile_tenths_ms(uint32_t pct) {
    uint32_t total = g_cv1k_fps.steady_frames;
    if (!total) return 0;
    uint32_t target = (total * pct + 99u) / 100u;
    uint32_t acc = 0;
    for (uint32_t i = 0; i < CV1K_FPS_HIST_BINS; ++i) {
        acc += g_cv1k_fps.emu_hist[i];
        if (acc >= target) return i;
    }
    return CV1K_FPS_HIST_BINS - 1u;
}

static inline void cv1k_fps_frame_end(void) {
    if (!g_cv1k_fps.active) return;
    uint64_t now = cv1k_fps_tb();
    uint64_t emu = now - g_cv1k_fps.f_enter_tb;

    g_cv1k_fps.total_frames++;
    g_cv1k_fps.win_frames++;
    g_cv1k_fps.win_emu_tb += emu;
    g_cv1k_fps.win_p0_tb  += g_cv1k_fps.p0_tb;
    g_cv1k_fps.win_p1_tb  += g_cv1k_fps.p1_tb;
    g_cv1k_fps.win_p2_tb  += g_cv1k_fps.p2_tb;
    g_cv1k_fps.win_p2_drain_tb += g_cv1k_fps.p2_drain_tb;
    g_cv1k_fps.win_p2_draw_tb  += g_cv1k_fps.p2_draw_tb;
    if (g_cv1k_fps.p2_drain_tb > g_cv1k_fps.win_max_p2_drain_tb) g_cv1k_fps.win_max_p2_drain_tb = g_cv1k_fps.p2_drain_tb;
    if (g_cv1k_fps.p2_draw_tb  > g_cv1k_fps.win_max_p2_draw_tb)  g_cv1k_fps.win_max_p2_draw_tb  = g_cv1k_fps.p2_draw_tb;
    if (emu > g_cv1k_fps.win_max_emu_tb) g_cv1k_fps.win_max_emu_tb = emu;

    if (g_cv1k_fps.total_frames == 60u && !g_cv1k_fps.steady_e12_captured) {
        epic12_spu_get_telemetry(&g_cv1k_fps.steady_e12_blit_base, &g_cv1k_fps.steady_e12_spu_base,
                                 NULL, NULL, NULL, NULL);
        g_cv1k_fps.steady_e12_captured = 1;
    }

    if (g_cv1k_fps.total_frames > 60u) {
        g_cv1k_fps.steady_frames++;
        g_cv1k_fps.tot_emu_tb += emu;
        g_cv1k_fps.tot_p0_tb  += g_cv1k_fps.p0_tb;
        g_cv1k_fps.tot_p1_tb  += g_cv1k_fps.p1_tb;
        g_cv1k_fps.tot_p2_tb  += g_cv1k_fps.p2_tb;
        g_cv1k_fps.tot_p2_drain_tb += g_cv1k_fps.p2_drain_tb;
        g_cv1k_fps.tot_p2_draw_tb  += g_cv1k_fps.p2_draw_tb;
        if (emu < g_cv1k_fps.min_emu_tb) g_cv1k_fps.min_emu_tb = emu;
        if (emu > g_cv1k_fps.max_emu_tb) g_cv1k_fps.max_emu_tb = emu;

        double emu_ms = (double)emu / (g_cv1k_fps.tb_mhz * 1000.0);
        if (emu_ms > 16.667) g_cv1k_fps.slow_gt16_frames++;
        uint32_t bin = (uint32_t)(emu_ms * 10.0);
        if (bin >= CV1K_FPS_HIST_BINS) bin = CV1K_FPS_HIST_BINS - 1u;
        g_cv1k_fps.emu_hist[bin]++;
    }

    if (g_cv1k_fps.total_frames == 1u || g_cv1k_fps.total_frames == 5u ||
        g_cv1k_fps.total_frames == 30u || g_cv1k_fps.win_frames >= CV1K_FPS_WINDOW_FRAMES) {
        double ticks_per_ms = g_cv1k_fps.tb_mhz * 1000.0;
        double ticks_per_s  = g_cv1k_fps.tb_mhz * 1e6;
        double n = (double)g_cv1k_fps.win_frames;
        double wall_fps = g_cv1k_fps.win_wall_tb ? (n * ticks_per_s / (double)g_cv1k_fps.win_wall_tb) : 0.0;
        double emu_fps  = g_cv1k_fps.win_emu_tb  ? (n * ticks_per_s / (double)g_cv1k_fps.win_emu_tb)  : 0.0;
        double tot_ms   = (double)g_cv1k_fps.win_emu_tb / (n * ticks_per_ms);
        double p0_ms    = (double)g_cv1k_fps.win_p0_tb  / (n * ticks_per_ms);
        double p1_ms    = (double)g_cv1k_fps.win_p1_tb  / (n * ticks_per_ms);
        double p2_ms    = (double)g_cv1k_fps.win_p2_tb  / (n * ticks_per_ms);
        double max_ms   = (double)g_cv1k_fps.win_max_emu_tb / ticks_per_ms;

        char extra[640];
        extra[0] = '\0';
        size_t pos = 0;

        {
            unsigned long long e_bt = 0, e_st = 0;
            unsigned e_b = 0, e_mb = 0, e_s1 = 0, e_fb = 0;
            epic12_spu_get_telemetry(&e_bt, &e_st, &e_b, &e_mb, &e_s1, &e_fb);
            unsigned long long d_bt = e_bt - g_cv1k_fps.prev_e12_blit_tb;
            unsigned long long d_st = e_st - g_cv1k_fps.prev_e12_spu_tb;
            unsigned d_b  = e_b  - g_cv1k_fps.prev_e12_batches;
            unsigned d_mb = e_mb - g_cv1k_fps.prev_e12_multi;
            unsigned d_s1 = e_s1 - g_cv1k_fps.prev_e12_s1;
            unsigned d_fb = e_fb - g_cv1k_fps.prev_e12_fb;
            g_cv1k_fps.prev_e12_blit_tb = e_bt;
            g_cv1k_fps.prev_e12_spu_tb  = e_st;
            g_cv1k_fps.prev_e12_batches = e_b;
            g_cv1k_fps.prev_e12_multi   = e_mb;
            g_cv1k_fps.prev_e12_s1      = e_s1;
            g_cv1k_fps.prev_e12_fb      = e_fb;
            double drn_ms = (double)g_cv1k_fps.win_p2_drain_tb / (n * ticks_per_ms);
            double drw_ms = (double)g_cv1k_fps.win_p2_draw_tb  / (n * ticks_per_ms);
            double dmx_ms = (double)g_cv1k_fps.win_max_p2_drain_tb / ticks_per_ms;
            double rmx_ms = (double)g_cv1k_fps.win_max_p2_draw_tb  / ticks_per_ms;
            double wrk_ms = (double)d_bt / (n * ticks_per_ms);
            double spu_ms = (double)d_st / (n * ticks_per_ms);
            int w = snprintf(extra + pos, sizeof(extra) - pos,
                             " | e12(drn=%.2f drw=%.2f dmx=%.2f rmx=%.2f wrk=%.2f spu=%.2f b=%u/%u s1=%u fb=%u)",
                             drn_ms, drw_ms, dmx_ms, rmx_ms, wrk_ms, spu_ms, d_mb, d_b, d_s1, d_fb);
            if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);

            struct Epic12SpuDetail det;
            epic12_spu_get_detail(&det);
            unsigned df[10];
            for (unsigned i = 0; i < 10u; ++i) df[i] = det.flush_reason[i] - g_cv1k_fps.prev_e12_det.flush_reason[i];
            unsigned d_sks = det.skip_small   - g_cv1k_fps.prev_e12_det.skip_small;
            unsigned d_sko = det.skip_overlap - g_cv1k_fps.prev_e12_det.skip_overlap;
            unsigned d_raw = det.raw_splits   - g_cv1k_fps.prev_e12_det.raw_splits;
            unsigned d_war = det.war_splits   - g_cv1k_fps.prev_e12_det.war_splits;
            w = snprintf(extra + pos, sizeof(extra) - pos,
                         " | e12d(fl=%u,%u,%u,%u,%u,%u,%u,%u,%u sk=%u/%u rw=%u/%u)",
                         df[0], df[1], df[2], df[3], df[4], df[5], df[6], df[7], df[8],
                         d_sks, d_sko, d_raw, d_war);
            if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);

            if (d_fb > 0u) {
                unsigned dfc[6];
                for (unsigned i = 0; i < 6u; ++i) dfc[i] = det.fb_cause[i] - g_cv1k_fps.prev_e12_det.fb_cause[i];
                w = snprintf(extra + pos, sizeof(extra) - pos,
                             " | fbm(c=%u,%u,%u,%u,%u,%u",
                             dfc[0], dfc[1], dfc[2], dfc[3], dfc[4], dfc[5]);
                if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
                /* Top 3 blend modes in this window */
                unsigned used_mask[3] = {64u, 64u, 64u};
                for (unsigned k = 0; k < 3u; ++k) {
                    unsigned best_i = 64u, best_v = 0u;
                    for (unsigned i = 0; i < 64u; ++i) {
                        if (i == used_mask[0] || i == used_mask[1] || i == used_mask[2]) continue;
                        unsigned dv = det.fb_blend_mode[i] - g_cv1k_fps.prev_e12_det.fb_blend_mode[i];
                        if (dv > best_v) { best_v = dv; best_i = i; }
                    }
                    if (best_i < 64u && best_v > 0u) {
                        used_mask[k] = best_i;
                        w = snprintf(extra + pos, sizeof(extra) - pos,
                                     " s%ud%u:%u", (best_i >> 3) & 7u, best_i & 7u, best_v);
                        if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
                    }
                }
                w = snprintf(extra + pos, sizeof(extra) - pos, ")");
                if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
            }
            g_cv1k_fps.prev_e12_det = det;
        }

#if defined(YMZ770_SPU_OFFLOAD) && YMZ770_SPU_OFFLOAD
        {
            uint32_t rdy = 0, cmds = 0, decs = 0;
            uint64_t stks = 0;
            ymz770_spu_get_telemetry(&rdy, &cmds, &decs, &stks);
            uint32_t d_cmds = cmds - g_cv1k_fps.prev_spu5_cmds;
            uint32_t d_decs = decs - g_cv1k_fps.prev_spu5_decodes;
            uint64_t d_tks  = stks - g_cv1k_fps.prev_spu5_ticks;
            g_cv1k_fps.prev_spu5_cmds    = cmds;
            g_cv1k_fps.prev_spu5_decodes = decs;
            g_cv1k_fps.prev_spu5_ticks   = stks;
            double spu5_us = d_cmds ? ((double)d_tks / ((double)d_cmds * g_cv1k_fps.tb_mhz)) : 0.0;
            int w = snprintf(extra + pos, sizeof(extra) - pos,
                             " | spu5(rdy=%u us=%.0f dec=%u)", rdy, spu5_us, d_decs);
            if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
        }
#endif
#if defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
        {
            uint32_t w_base = 0, flt = 0, pat = 0, lrn = 0;
            sh3_drc_fastmem_get_stats(&w_base, &flt, &pat, &lrn);
            int w = snprintf(extra + pos, sizeof(extra) - pos,
                             " | fm(flt=%u pat=%u lrn=%u)", flt, pat, lrn);
            if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
        }
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
        {
            uint32_t lc = 0, lu = 0, sc = 0, sd = 0, dic = 0;
            sh3_drc_link_get_stats(&lc, &lu, &sc, &sd, &dic);
            int w = snprintf(extra + pos, sizeof(extra) - pos,
                             " | lnk(%u/%u dic=%u stp=%u/%u)", lc, lu, dic, sc, sd);
            if (w > 0) pos += ((size_t)w < sizeof(extra) - pos) ? (size_t)w : (sizeof(extra) - 1u - pos);
        }
#endif

        char line[832];
        snprintf(line, sizeof(line),
                 "[CV1K FPS] f=%u wall_fps=%.2f emu_fps=%.2f | tot=%.2fms (p0=%.2f p1=%.3f p2=%.2f max=%.2f)%s\n",
                 g_cv1k_fps.total_frames, wall_fps, emu_fps,
                 tot_ms, p0_ms, p1_ms, p2_ms, max_ms, extra);
        cv1k_fps_write_line(line, 0);

        g_cv1k_fps.win_frames      = 0;
        g_cv1k_fps.win_wall_tb     = 0;
        g_cv1k_fps.win_emu_tb      = 0;
        g_cv1k_fps.win_p0_tb       = 0;
        g_cv1k_fps.win_p1_tb       = 0;
        g_cv1k_fps.win_p2_tb       = 0;
        g_cv1k_fps.win_p2_drain_tb = 0;
        g_cv1k_fps.win_p2_draw_tb  = 0;
        g_cv1k_fps.win_max_p2_drain_tb = 0;
        g_cv1k_fps.win_max_p2_draw_tb  = 0;
        g_cv1k_fps.win_max_emu_tb  = 0;
        g_cv1k_fps.win_max_wall_tb = 0;
    }
}

static void cv1k_fps_exit(void) {
    if (!g_cv1k_fps.active) return;
    g_cv1k_fps.active = 0;

    double ticks_per_ms = g_cv1k_fps.tb_mhz * 1000.0;
    double ticks_per_s  = g_cv1k_fps.tb_mhz * 1e6;
    uint32_t sf = g_cv1k_fps.steady_frames;
    double wall_fps = (sf && g_cv1k_fps.tot_wall_tb) ? ((double)sf * ticks_per_s / (double)g_cv1k_fps.tot_wall_tb) : 0.0;
    double emu_fps  = (sf && g_cv1k_fps.tot_emu_tb)  ? ((double)sf * ticks_per_s / (double)g_cv1k_fps.tot_emu_tb)  : 0.0;
    double avg_ms   = sf ? ((double)g_cv1k_fps.tot_emu_tb / ((double)sf * ticks_per_ms)) : 0.0;
    double p0_ms    = sf ? ((double)g_cv1k_fps.tot_p0_tb  / ((double)sf * ticks_per_ms)) : 0.0;
    double p1_ms    = sf ? ((double)g_cv1k_fps.tot_p1_tb  / ((double)sf * ticks_per_ms)) : 0.0;
    double p2_ms    = sf ? ((double)g_cv1k_fps.tot_p2_tb  / ((double)sf * ticks_per_ms)) : 0.0;
    double p2_drn   = sf ? ((double)g_cv1k_fps.tot_p2_drain_tb / ((double)sf * ticks_per_ms)) : 0.0;
    double p2_drw   = sf ? ((double)g_cv1k_fps.tot_p2_draw_tb  / ((double)sf * ticks_per_ms)) : 0.0;
    unsigned long long end_bt = 0, end_st = 0;
    unsigned end_b = 0, end_mb = 0, end_s1 = 0, end_fb = 0;
    epic12_spu_get_telemetry(&end_bt, &end_st, &end_b, &end_mb, &end_s1, &end_fb);
    struct Epic12SpuDetail end_det;
    epic12_spu_get_detail(&end_det);
    double p2_wrk   = (sf && g_cv1k_fps.steady_e12_captured) ? ((double)(end_bt - g_cv1k_fps.steady_e12_blit_base) / ((double)sf * ticks_per_ms)) : 0.0;
    double p2_spu   = (sf && g_cv1k_fps.steady_e12_captured) ? ((double)(end_st - g_cv1k_fps.steady_e12_spu_base)  / ((double)sf * ticks_per_ms)) : 0.0;
    double min_ms   = (sf && g_cv1k_fps.min_emu_tb != ~0ULL) ? ((double)g_cv1k_fps.min_emu_tb / ticks_per_ms) : 0.0;
    double max_ms   = sf ? ((double)g_cv1k_fps.max_emu_tb / ticks_per_ms) : 0.0;
    double p50_ms   = (double)cv1k_fps_percentile_tenths_ms(50u) / 10.0;
    double p95_ms   = (double)cv1k_fps_percentile_tenths_ms(95u) / 10.0;
    double p99_ms   = (double)cv1k_fps_percentile_tenths_ms(99u) / 10.0;

    char buf[1536];
    size_t bpos = 0;
    int bw = snprintf(buf, sizeof(buf),
             "=== CV1K FPS SUMMARY ===\n"
             "game=%s tag=%s total_frames=%u steady_frames=%u slow_gt16ms=%u\n"
             "wall_fps=%.2f emu_fps=%.2f\n"
             "frame_ms: avg=%.2f min=%.2f p50=%.1f p95=%.1f p99=%.1f max=%.2f\n"
             "phases_ms: p0_cpu=%.2f p1_snd=%.3f p2_blit=%.2f\n"
             "p2_sub_ms: drain=%.2f draw=%.2f wrk=%.2f spu=%.2f batches=%u/%u s1=%u fb=%u\n"
             "p2_flush: r0=%u r1=%u r2=%u r3=%u r4=%u r5=%u r6=%u r7=%u r8=%u r9=%u\n"
             "p2_split: skip_small=%u skip_ov=%u raw=%u war=%u idy=%u coal=%u\n"
             "p2_fb: blend=%u geom=%u bbox=%u rows=%u union=%u notrdy=%u | modes=",
             g_cv1k_fps.game_name, CV1K_FPS_TAG_STR,
             g_cv1k_fps.total_frames, sf, g_cv1k_fps.slow_gt16_frames,
             wall_fps, emu_fps, avg_ms, min_ms, p50_ms, p95_ms, p99_ms, max_ms,
             p0_ms, p1_ms, p2_ms,
             p2_drn, p2_drw, p2_wrk, p2_spu, end_mb, end_b, end_s1, end_fb,
             end_det.flush_reason[0], end_det.flush_reason[1], end_det.flush_reason[2],
             end_det.flush_reason[3], end_det.flush_reason[4], end_det.flush_reason[5],
             end_det.flush_reason[6], end_det.flush_reason[7], end_det.flush_reason[8],
             end_det.flush_reason[9],
             end_det.skip_small, end_det.skip_overlap, end_det.raw_splits,
             end_det.war_splits, end_det.id_y_saved, end_det.coalesced_singles,
             end_det.fb_cause[0], end_det.fb_cause[1], end_det.fb_cause[2],
             end_det.fb_cause[3], end_det.fb_cause[4], end_det.fb_cause[5]);
    if (bw > 0) bpos = ((size_t)bw < sizeof(buf)) ? (size_t)bw : (sizeof(buf) - 1u);
    int any_mode = 0;
    for (unsigned i = 0; i < 64u; ++i) {
        if (end_det.fb_blend_mode[i] > 0u) {
            bw = snprintf(buf + bpos, sizeof(buf) - bpos, "%ss%ud%u:%u",
                          any_mode ? " " : "", (i >> 3) & 7u, i & 7u, end_det.fb_blend_mode[i]);
            if (bw > 0) bpos += ((size_t)bw < sizeof(buf) - bpos) ? (size_t)bw : (sizeof(buf) - 1u - bpos);
            any_mode = 1;
        }
    }
    if (!any_mode) {
        bw = snprintf(buf + bpos, sizeof(buf) - bpos, "none");
        if (bw > 0) bpos += ((size_t)bw < sizeof(buf) - bpos) ? (size_t)bw : (sizeof(buf) - 1u - bpos);
    }
    snprintf(buf + bpos, sizeof(buf) - bpos, "\n");
    cv1k_fps_write_line(buf, 0);
}

#else

static inline void cv1k_fps_init(const char *, int) {}
static inline void cv1k_fps_frame_begin(void) {}
static inline void cv1k_fps_phase_begin(void) {}
static inline void cv1k_fps_phase_end(int) {}
static inline void cv1k_fps_frame_end(void) {}
static inline void cv1k_fps_exit(void) {}

#endif /* __PS3__ && CV1K_FPS_STATS */

#endif /* FBNEO_CV1K_FPS_STATS_H */
