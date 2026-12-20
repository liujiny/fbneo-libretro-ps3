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
#include <sys/sys_time.h>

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

struct Cv1kFpsStats {
    int active;
    double tb_mhz;
    char game_name[48];

    /* Per-frame scratch */
    uint64_t f_enter_tb;
    uint64_t f_prev_enter_tb;
    uint64_t p0_tb, p1_tb, p2_tb;
    uint64_t phase_t0;

    /* Rolling 120-frame window */
    uint32_t win_frames;
    uint64_t win_wall_tb;
    uint64_t win_emu_tb;
    uint64_t win_p0_tb;
    uint64_t win_p1_tb;
    uint64_t win_p2_tb;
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
    uint64_t min_emu_tb;
    uint64_t max_emu_tb;
    uint32_t slow_gt16_frames;
    uint32_t emu_hist[CV1K_FPS_HIST_BINS];

    /* Previous SPU5 telemetry snapshot for window deltas */
    uint32_t prev_spu5_cmds;
    uint32_t prev_spu5_decodes;
    uint64_t prev_spu5_ticks;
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
    uint64_t freq = sys_time_get_timebase_frequency();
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
    else if (phase == 2) g_cv1k_fps.p2_tb += dt;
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
    if (emu > g_cv1k_fps.win_max_emu_tb) g_cv1k_fps.win_max_emu_tb = emu;

    if (g_cv1k_fps.total_frames > 60u) {
        g_cv1k_fps.steady_frames++;
        g_cv1k_fps.tot_emu_tb += emu;
        g_cv1k_fps.tot_p0_tb  += g_cv1k_fps.p0_tb;
        g_cv1k_fps.tot_p1_tb  += g_cv1k_fps.p1_tb;
        g_cv1k_fps.tot_p2_tb  += g_cv1k_fps.p2_tb;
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

        char extra[160];
        extra[0] = '\0';
        size_t pos = 0;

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
            pos += (size_t)snprintf(extra + pos, sizeof(extra) - pos,
                                    " | spu5(rdy=%u us=%.0f dec=%u)", rdy, spu5_us, d_decs);
        }
#endif
#if defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
        {
            uint32_t w = 0, flt = 0, pat = 0, lrn = 0;
            sh3_drc_fastmem_get_stats(&w, &flt, &pat, &lrn);
            pos += (size_t)snprintf(extra + pos, sizeof(extra) - pos,
                                    " | fm(flt=%u pat=%u lrn=%u)", flt, pat, lrn);
        }
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
        {
            uint32_t lc = 0, lu = 0, sc = 0, sd = 0, dic = 0;
            sh3_drc_link_get_stats(&lc, &lu, &sc, &sd, &dic);
            pos += (size_t)snprintf(extra + pos, sizeof(extra) - pos,
                                    " | lnk(%u/%u dic=%u stp=%u/%u)", lc, lu, dic, sc, sd);
        }
#endif

        char line[384];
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
    double min_ms   = (sf && g_cv1k_fps.min_emu_tb != ~0ULL) ? ((double)g_cv1k_fps.min_emu_tb / ticks_per_ms) : 0.0;
    double max_ms   = sf ? ((double)g_cv1k_fps.max_emu_tb / ticks_per_ms) : 0.0;
    double p50_ms   = (double)cv1k_fps_percentile_tenths_ms(50u) / 10.0;
    double p95_ms   = (double)cv1k_fps_percentile_tenths_ms(95u) / 10.0;
    double p99_ms   = (double)cv1k_fps_percentile_tenths_ms(99u) / 10.0;

    char buf[512];
    snprintf(buf, sizeof(buf),
             "=== CV1K FPS SUMMARY ===\n"
             "game=%s tag=%s total_frames=%u steady_frames=%u slow_gt16ms=%u\n"
             "wall_fps=%.2f emu_fps=%.2f\n"
             "frame_ms: avg=%.2f min=%.2f p50=%.1f p95=%.1f p99=%.1f max=%.2f\n"
             "phases_ms: p0_cpu=%.2f p1_snd=%.3f p2_blit=%.2f\n",
             g_cv1k_fps.game_name, CV1K_FPS_TAG_STR,
             g_cv1k_fps.total_frames, sf, g_cv1k_fps.slow_gt16_frames,
             wall_fps, emu_fps, avg_ms, min_ms, p50_ms, p95_ms, p99_ms, max_ms,
             p0_ms, p1_ms, p2_ms);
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
