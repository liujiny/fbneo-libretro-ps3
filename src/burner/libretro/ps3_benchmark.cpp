#include "ps3_benchmark.h"
#include "burnint.h"
#include "ps3_memory_pool.h"
#include "libretro.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

#if defined(__PS3__)
#include <sys/memory.h>
#if defined(__PSL1GHT__)
#include <ppu-lv2.h>
#include <ppu-types.h>
#else
#include <sys/process.h>
#include <sys/sys_time.h>
#include <sys/timer.h>
#endif
#endif

extern retro_environment_t environ_cb;
extern char g_driver_name[128];
extern UINT32 nBurnDrvActive;
extern UINT32 nBurnDrvCount;
extern INT32 nGameInpCount;
extern struct GameInp* GameInp;

ps3_benchmark_state_t g_ps3_bench;
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
extern int epic12_spu_gate_active;
extern void epic12_spu_gate_dump();
#endif
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
extern void epic12_overlap_frame_before(unsigned frame, int active);
extern void epic12_overlap_dump();
#endif
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
extern void ps3_flash_trace_dump();
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
/* Frame-boundary copies only: no per-instruction clocks or in-window I/O. */
struct ps3_frame_census_row {
    unsigned frame;
    unsigned long long total_us,render_ticks,phase_us[8];
};
#ifndef PS3_FRAME_CENSUS_MAX
#define PS3_FRAME_CENSUS_MAX 19000
#endif
static ps3_frame_census_row ps3_frame_census[PS3_FRAME_CENSUS_MAX];
static unsigned ps3_frame_census_count;

struct ps3_slow_frame_row {
    unsigned frame;
    unsigned long long work_us,total_us,p0,p1,p2,p3,p4;
};
#define PS3_SLOW_FRAMES_MAX 8192
static ps3_slow_frame_row ps3_slow_frames[PS3_SLOW_FRAMES_MAX];
static unsigned ps3_slow_frames_count;

static void ps3_frame_census_dump()
{
    FILE *f=fopen("/dev_hdd0/tmp/fbneo_frame_census.csv","w");
    if(f) {
        fprintf(f,"frame,total_us,render_ticks,phase0_us,phase1_us,phase2_us,phase3_us,phase4_us,phase5_us,phase6_us,phase7_us\n");
        for(unsigned n=0;n<ps3_frame_census_count;++n) {
            const ps3_frame_census_row &r=ps3_frame_census[n];
            fprintf(f,"%u,%llu,%llu",r.frame,r.total_us,r.render_ticks);
            for(unsigned i=0;i<8;++i)fprintf(f,",%llu",r.phase_us[i]);
            fprintf(f,"\n");
        }
        fclose(f);
    }
    if (ps3_slow_frames_count > 0) {
        FILE *sf = fopen("/dev_hdd0/tmp/fbneo_slow_frames.csv", "w");
        if (sf) {
            fprintf(sf, "frame,work_us,total_us,p0_us,p1_us,p2_us,p3_us,p4_us\n");
            for (unsigned n = 0; n < ps3_slow_frames_count; ++n) {
                const ps3_slow_frame_row &r = ps3_slow_frames[n];
                fprintf(sf, "%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
                    r.frame, r.work_us, r.total_us, r.p0, r.p1, r.p2, r.p3, r.p4);
            }
            fclose(sf);
        }
    }
}
#endif
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE >= 2
extern "C" { int sh3_static_profile_active = 0; }
#endif

#if EPIC12_RSX_PHASE_PROFILE
extern "C" { extern int epic12_rsx_phase_active; extern unsigned epic12_rsx_phase_frames; }
#endif
#ifdef EXCLUDE_CV1000
static inline int cv1k_get_frame_nonzero_pixels(void) { return 0; }
static inline unsigned epic12_get_blitter_commands(void) { return 0; }
static inline double cv1k_get_frame_nonzero_ratio(void) { return 0.0; }
static inline void cv1k_dump_frame_ppm(const char *) {}
static inline unsigned long long epic12_GetBlitTicks(void) { return 0; }
#else
extern "C" int cv1k_get_frame_nonzero_pixels(void);
extern "C" unsigned epic12_get_blitter_commands(void);
extern "C" double cv1k_get_frame_nonzero_ratio(void);
extern "C" void cv1k_dump_frame_ppm(const char *path);
extern unsigned long long epic12_GetBlitTicks(void);
#endif
#if defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE
extern int epic12_present_profile_active;
extern unsigned long long epic12_present_profile[20];
#endif
#if defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE
extern "C" {
extern int epic12_vmx_alpha_active;
extern unsigned long long epic12_vmx_alpha_totals[8][3];
}
#endif
#if defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE
extern "C" {
extern int epic12_vmx_span_active;
extern unsigned long long epic12_vmx_span_totals[6];
}
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
extern void epic12_dump_draw_profile(void);
extern int epic12_draw_profile_active;
#endif

#ifdef SH3_STATIC_REC
extern "C" void sh3_dump_misses(void);
#endif

#if defined(__PS3__)
#define PS3_BENCHMARK_CONFIG_PATH "/dev_hdd0/tmp/fbneo_benchmark.cfg"
#define PS3_BENCHMARK_REPORT_PATH "/dev_hdd0/tmp/fbneo_benchmark_report.txt"
#else
#define PS3_BENCHMARK_CONFIG_PATH "/tmp/fbneo_benchmark.cfg"
#define PS3_BENCHMARK_REPORT_PATH "/tmp/fbneo_benchmark_report.txt"
#endif

static inline unsigned long long ps3_bench_now_us(void)
{
#if defined(__PS3__)
	unsigned long long tb;
#if defined(__PSL1GHT__)
	__asm__ __volatile__("mftb %0" : "=r"(tb));
#else
	tb = __mftb();
#endif
	return (tb * 10ULL) / 798ULL;
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (unsigned long long)ts.tv_sec * 1000000ULL + (unsigned long long)(ts.tv_nsec / 1000);
#endif
}

extern "C" unsigned long long ps3_bench_diagnostic_now_us()
{
	return ps3_bench_now_us();
}
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
extern void ps3_flash_io_dump();
#endif

static unsigned long ps3_bench_get_user_memory(void)
{
#if defined(__PS3__) && !defined(__PSL1GHT__)
	sys_memory_info_t info;
	if (sys_memory_get_user_memory_size(&info) == 0) {
		return (unsigned long)info.available_user_memory;
	}
#elif defined(__PS3__) && defined(__PSL1GHT__)
	struct {
		uint32_t total;
		uint32_t available;
	} info;
	lv2syscall1(352, (uint64_t)&info);
	return (unsigned long)info.available;
#endif
	return 0;
}

static void trim_whitespace(char *str)
{
	char *end;
	char *start = str;
	while (isspace((unsigned char)*start)) start++;
	if (start != str) memmove(str, start, strlen(start) + 1);
	end = str + strlen(str) - 1;
	while (end >= str && isspace((unsigned char)*end)) {
		*end = '\0';
		end--;
	}
}

static void parse_config_file(const char *path, ps3_benchmark_config_t *cfg)
{
	int fd = open(path, O_RDONLY);
	if (fd < 0) return;
	char buf[4096];
	int rd = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (rd <= 0) return;
	buf[rd] = '\0';

	char *line = buf;
	while (line && *line) {
		char *next = strchr(line, '\n');
		if (next) *next = '\0';
		char *p_cr = strchr(line, '\r');
		if (p_cr) *p_cr = '\0';

		char *eq = strchr(line, '=');
		if (eq) {
			*eq = '\0';
			char *key = line;
			char *val = eq + 1;
			trim_whitespace(key);
			trim_whitespace(val);

			if (strcmp(key, "enabled") == 0 || strcmp(key, "benchmark_enabled") == 0) {
				cfg->enabled = atoi(val);
			} else if (strcmp(key, "max_frames") == 0 || strcmp(key, "frames") == 0) {
				cfg->max_frames = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "warmup_frames") == 0) {
				cfg->warmup_frames = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "auto_coin") == 0) {
				cfg->auto_coin = atoi(val);
			} else if (strcmp(key, "coin_frame") == 0) {
				cfg->coin_frame = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "coin_duration") == 0) {
				cfg->coin_duration = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "coin_retry_interval") == 0) {
				cfg->coin_retry_interval = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "auto_start") == 0) {
				cfg->auto_start = atoi(val);
			} else if (strcmp(key, "start_frame") == 0) {
				cfg->start_frame = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "start_duration") == 0) {
				cfg->start_duration = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "start_retry_interval") == 0) {
				cfg->start_retry_interval = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "start_retry_count") == 0) {
				cfg->start_retry_count = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "auto_action") == 0) {
				cfg->auto_action = atoi(val);
			} else if (strcmp(key, "action_start_frame") == 0) {
				cfg->action_start_frame = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "action_interval") == 0) {
				cfg->action_interval = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "auto_bomb") == 0) {
				cfg->auto_bomb = atoi(val);
			} else if (strcmp(key, "save_state_frame") == 0) {
				cfg->save_state_frame = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "load_state") == 0) {
				cfg->load_state = (int)strtol(val, NULL, 10);
			} else if (strcmp(key, "exit_after_frames") == 0) {
				cfg->exit_after_frames = atoi(val);
			} else if (strcmp(key, "log_window_frames") == 0) {
				cfg->log_window_frames = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "census_start_frame") == 0) {
				cfg->census_start_frame = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "census_frames") == 0) {
				cfg->census_frames = (unsigned)strtoul(val, NULL, 10);
			} else if (strcmp(key, "record_input") == 0) {
				cfg->record_input = atoi(val);
			} else if (strcmp(key, "replay_input") == 0) {
				cfg->replay_input = atoi(val);
			} else if (strcmp(key, "record_path") == 0 && val[0]) {
				strncpy(cfg->record_path, val, sizeof(cfg->record_path) - 1);
				cfg->record_path[sizeof(cfg->record_path) - 1] = '\0';
			}
		}
		if (next) line = next + 1;
		else break;
	}
}

static uint8_t *s_rec_inp_ptrs[32];
static int s_rec_inp_count = 0;
#define PS3_INPUT_REC_MAX_FRAMES 36000u
static uint32_t *s_rec_masks = NULL;
static unsigned s_rec_count = 0;
static uint32_t *s_replay_masks = NULL;
static unsigned s_replay_count = 0;
static unsigned s_last_seen_frame = 0;
static int s_reports_written = 0;

static void ps3_benchmark_scan_inputs(void)
{
	g_ps3_bench.p_coin = NULL;
	g_ps3_bench.p_start = NULL;
	g_ps3_bench.p_btn1 = NULL;
	g_ps3_bench.p_btn2 = NULL;
	g_ps3_bench.p_btn3 = NULL;
	g_ps3_bench.p_up = NULL;
	g_ps3_bench.p_down = NULL;
	g_ps3_bench.p_left = NULL;
	g_ps3_bench.p_right = NULL;
	s_rec_inp_count = 0;

	for (INT32 i = 0; i < nGameInpCount; i++) {
		struct BurnInputInfo bii;
		memset(&bii, 0, sizeof(bii));
		if (BurnDrvGetInputInfo(&bii, i) != 0 || !bii.pVal) continue;
		if (bii.nType & BIT_GROUP_CONSTANT) continue;

		if (bii.nType == BIT_DIGITAL && s_rec_inp_count < 32) {
			s_rec_inp_ptrs[s_rec_inp_count++] = bii.pVal;
		}

		const char *info = bii.szInfo ? bii.szInfo : "";
		const char *name = bii.szName ? bii.szName : "";

		// Coin 1
		if (!g_ps3_bench.p_coin) {
			if (strstr(info, "coin 1") || strstr(info, "coin") ||
			    strstr(name, "Coin 1") || strstr(name, "Coin")) {
				g_ps3_bench.p_coin = bii.pVal;
			}
		}

		// Start 1
		if (!g_ps3_bench.p_start) {
			if (strstr(info, "start 1") || strstr(info, "start") ||
			    strstr(name, "Start 1") || strstr(name, "Start")) {
				g_ps3_bench.p_start = bii.pVal;
			}
		}

		// Button 1 (Attack / Primary Fire)
		if (!g_ps3_bench.p_btn1) {
			if (strstr(info, "fire 1") || strstr(name, "Button 1") ||
			    strstr(name, "Fire 1") || strstr(name, "Button A") ||
			    strstr(info, "fire")) {
				g_ps3_bench.p_btn1 = bii.pVal;
			}
		}

		// Button 2 (Bomb / Secondary Weapon)
		if (!g_ps3_bench.p_btn2) {
			if (strstr(info, "fire 2") || strstr(name, "Button 2") ||
			    strstr(name, "Fire 2") || strstr(name, "Button B")) {
				g_ps3_bench.p_btn2 = bii.pVal;
			}
		}

		// Button 3
		if (!g_ps3_bench.p_btn3) {
			if (strstr(info, "fire 3") || strstr(name, "Button 3") ||
			    strstr(name, "Button C")) {
				g_ps3_bench.p_btn3 = bii.pVal;
			}
		}

		// Direction: Down
		if (!g_ps3_bench.p_down) {
			if (strstr(info, "down") || strstr(name, "Down")) {
				g_ps3_bench.p_down = bii.pVal;
			}
		}

		// Direction: Right
		if (!g_ps3_bench.p_right) {
			if (strstr(info, "right") || strstr(name, "Right")) {
				g_ps3_bench.p_right = bii.pVal;
			}
		}

		// Direction: Up
		if (!g_ps3_bench.p_up) {
			if (strstr(info, "up") || strstr(name, "Up")) {
				g_ps3_bench.p_up = bii.pVal;
			}
		}

		// Direction: Left
		if (!g_ps3_bench.p_left) {
			if (strstr(info, "left") || strstr(name, "Left")) {
				g_ps3_bench.p_left = bii.pVal;
			}
		}
	}
}

void ps3_benchmark_init(void)
{
	memset(&g_ps3_bench, 0, sizeof(g_ps3_bench));

	// Default benchmark settings
	g_ps3_bench.cfg.enabled = 0;
	g_ps3_bench.cfg.max_frames = 2400; // ~40s budget
	g_ps3_bench.cfg.warmup_frames = 300; // ~5s past boot screens
	g_ps3_bench.cfg.auto_coin = 1;
	g_ps3_bench.cfg.coin_frame = 900; // ~15s (title screen active)
	g_ps3_bench.cfg.coin_duration = 30; // 0.5s hold
	g_ps3_bench.cfg.coin_retry_interval = 0;
	g_ps3_bench.cfg.auto_start = 1;
	g_ps3_bench.cfg.start_frame = 1020; // ~17s (start game)
	g_ps3_bench.cfg.start_duration = 20; // 0.33s hold
	g_ps3_bench.cfg.start_retry_interval = 0;
	g_ps3_bench.cfg.start_retry_count = 0;
	g_ps3_bench.cfg.auto_action = 1;
	g_ps3_bench.cfg.action_start_frame = 1140; // ~19s (character select & gameplay)
	g_ps3_bench.cfg.action_interval = 4;
	g_ps3_bench.cfg.auto_bomb = 0;
	g_ps3_bench.cfg.exit_after_frames = 1;
	g_ps3_bench.cfg.log_window_frames = 300;
	strncpy(g_ps3_bench.cfg.record_path, "/dev_hdd0/tmp/fbneo_input_rec.bin", sizeof(g_ps3_bench.cfg.record_path) - 1);

	s_rec_count = 0;
	s_replay_count = 0;
	s_last_seen_frame = 0;
	s_reports_written = 0;
	if (s_rec_masks) { free(s_rec_masks); s_rec_masks = NULL; }
	if (s_replay_masks) { free(s_replay_masks); s_replay_masks = NULL; }

	// Check if config file exists (skip HDD open in release builds when PS3_BENCHMARK_ENABLE=0)
#if !defined(PS3_BENCHMARK_ENABLE) || PS3_BENCHMARK_ENABLE
	int cfd = open(PS3_BENCHMARK_CONFIG_PATH, O_RDONLY);
	if (cfd >= 0) {
		close(cfd);
		g_ps3_bench.cfg.enabled = 1; // Default to enabled if config file is present
		parse_config_file(PS3_BENCHMARK_CONFIG_PATH, &g_ps3_bench.cfg);
	}
#endif

	if (!g_ps3_bench.cfg.enabled) {
		g_ps3_bench.active = 0;
		return;
	}

	g_ps3_bench.active = 1;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
    ps3_frame_census_count=0;
    ps3_slow_frames_count=0;
#endif
	g_ps3_bench.min_frame_us = (unsigned long long)-1;
	g_ps3_bench.max_frame_us = 0;
	g_ps3_bench.max_frame_number = 0;
	for (int i = 0; i < 8; ++i) g_ps3_bench.max_frame_phase_us[i] = 0;
	g_ps3_bench.total_emulation_time_us = 0;
	g_ps3_bench.benchmarked_frames = 0;
	g_ps3_bench.window_time_us = 0;
	g_ps3_bench.window_frames = 0;

	ps3_benchmark_scan_inputs();

	if (g_ps3_bench.cfg.replay_input) {
		FILE *rf = fopen(g_ps3_bench.cfg.record_path, "rb");
		if (rf) {
			uint32_t hdr[4] = {0, 0, 0, 0};
			if (fread(hdr, sizeof(uint32_t), 4, rf) == 4 && memcmp(hdr, "IBIN", 4) == 0) {
				uint32_t cnt = hdr[2];
				if (cnt > 0 && cnt <= PS3_INPUT_REC_MAX_FRAMES) {
					s_replay_masks = (uint32_t *)malloc((size_t)cnt * sizeof(uint32_t));
					if (s_replay_masks) {
						size_t got = fread(s_replay_masks, sizeof(uint32_t), cnt, rf);
						s_replay_count = (unsigned)got;
						if (g_ps3_bench.cfg.max_frames == 0 || g_ps3_bench.cfg.max_frames > s_replay_count) {
							g_ps3_bench.cfg.max_frames = s_replay_count;
						}
					}
				}
			}
			fclose(rf);
		}
		ps3_mem_diag_print("[INPUT REPLAY] path=%s frames=%u inp_count=%d max_frames=%u\n",
			g_ps3_bench.cfg.record_path, s_replay_count, s_rec_inp_count, g_ps3_bench.cfg.max_frames);
	} else if (g_ps3_bench.cfg.record_input) {
		s_rec_masks = (uint32_t *)calloc(PS3_INPUT_REC_MAX_FRAMES, sizeof(uint32_t));
		ps3_mem_diag_print("[INPUT RECORD] armed path=%s max_frames=%u inp_count=%d\n",
			g_ps3_bench.cfg.record_path, g_ps3_bench.cfg.max_frames, s_rec_inp_count);
	}

	g_ps3_bench.initial_available_user_memory = ps3_bench_get_user_memory();
	g_ps3_bench.memory_valid = (g_ps3_bench.initial_available_user_memory > 0);

	g_ps3_bench.wall_start_us = ps3_bench_now_us();
	g_ps3_bench.wall_bench_start_us = g_ps3_bench.wall_start_us;

	const char *hw_str = "other";
	UINT32 hw = BurnDrvGetHardwareCode() & HARDWARE_PUBLIC_MASK;
	if (hw == HARDWARE_CAVE_CV1000) hw_str = "Cave CV1000";
	else if (hw == HARDWARE_IGS_PGM) hw_str = "IGS PGM";
	else if (hw == HARDWARE_SNK_NEOGEO) hw_str = "SNK NeoGeo";
	else if (hw == HARDWARE_CAPCOM_CPS3) hw_str = "Capcom CPS3";

	ps3_mem_diag_print(
		"\n[PS3 BENCHMARK START] game=%s driver=\"%s\" hardware=\"%s\" max_frames=%u warmup=%u auto_coin=%u(%u) auto_start=%u(%u) auto_action=%u(%u) exit=%u\n",
		g_driver_name,
		BurnDrvGetTextA(DRV_FULLNAME) ? BurnDrvGetTextA(DRV_FULLNAME) : "unknown",
		hw_str,
		g_ps3_bench.cfg.max_frames,
		g_ps3_bench.cfg.warmup_frames,
		g_ps3_bench.cfg.auto_coin, g_ps3_bench.cfg.coin_frame,
		g_ps3_bench.cfg.auto_start, g_ps3_bench.cfg.start_frame,
		g_ps3_bench.cfg.auto_action, g_ps3_bench.cfg.action_start_frame,
		g_ps3_bench.cfg.exit_after_frames
	);
}

#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
#include "sh3_battle_profile.h"
extern "C" {
int sh3_battle_active = 0;
uint64_t sh3_battle_ticks[5], sh3_battle_insns, sh3_battle_blocks;
}
struct battle_pc_record { uint32_t key, count; uint64_t ticks; };
static battle_pc_record battle_pcs[16384];
static unsigned battle_shard;
static uint64_t battle_native_insns, battle_dropped, battle_zero_spans;
static uint64_t battle_clock_ticks, battle_clock_zero;
void sh3_battle_miss(uint32_t pc, uint64_t ticks)
{
    ++battle_native_insns;
    sh3_battle_ticks[4] += ticks;
    if (!ticks) ++battle_zero_spans;
    const uint32_t key = (pc & 0x1fffffff) + 1;
    const uint32_t hash=(key>>1) ^ (key>>15) ^ (key>>23);
    if ((hash & 3) != battle_shard) return;
    unsigned slot = ((hash >> 2) * 2654435761u) & 16383;
    for (unsigned i = 0; i < 64; ++i, slot = (slot + 1) & 16383) {
        battle_pc_record &r = battle_pcs[slot];
        if (!r.key || r.key == key) {
            r.key = key; ++r.count; r.ticks += ticks; return;
        }
    }
    ++battle_dropped;
}
void sh3_battle_dump(void)
{
    FILE *f = fopen("/dev_hdd0/tmp/sh3_battle_profile.txt", "w");
    if (!f) return;
    fprintf(f, "# instrumented window; ticks=79.8MHz; native inclusive includes lookup and render\n");
    fprintf(f, "frames=%u\nstatic_insns=%llu\nnative_insns=%llu\nstatic_entries=%llu\ndropped=%llu\nzero_native_spans=%llu\nclock_pair_ticks=%llu\nclock_pair_zero=%llu\nclock_pairs=10000\n",
        g_ps3_bench.benchmarked_frames, (unsigned long long)sh3_battle_insns,
        (unsigned long long)battle_native_insns, (unsigned long long)sh3_battle_blocks,
        (unsigned long long)battle_dropped, (unsigned long long)battle_zero_spans,
        (unsigned long long)battle_clock_ticks, (unsigned long long)battle_clock_zero);
    for (int i=0; i<5; ++i) fprintf(f,"ticks_%d=%llu\n",i,(unsigned long long)sh3_battle_ticks[i]);
    fprintf(f, "# pc executed_instructions exclusive_execution_ticks (lookup excluded, timer handling included)\n");
    fprintf(f,"shard=%u\nshards=4\n",battle_shard);
    for (unsigned i=0; i<16384; ++i) if (battle_pcs[i].key)
        fprintf(f,"%08x %u %llu\n",battle_pcs[i].key-1,battle_pcs[i].count,
            (unsigned long long)battle_pcs[i].ticks);
    fclose(f);
}
#endif

#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
#include "sh3_battle_exit_profile.h"
#include "sh3_battle_code_cache.h"
int sh3_battle_exit_active;
uint64_t sh3_battle_entry_counts[2];
unsigned sh3_battle_budget_kind;
static uint64_t battle_budget_kind_counts[3];
struct battle_canonical_count {uint32_t pc,calls,zero;uint64_t cycles;};
static battle_canonical_count battle_canonical[512];
static unsigned battle_canonical_dropped;
void sh3_battle_canonical_record(uint32_t pc,int cycles)
{
    if(!sh3_battle_exit_active)return;
    unsigned slot=(pc>>1)&511;
    for(unsigned i=0;i<512;++i,slot=(slot+1)&511){
        battle_canonical_count &e=battle_canonical[slot];
        if(!e.calls || e.pc==pc){e.pc=pc;++e.calls;if(cycles>0)e.cycles+=cycles;else ++e.zero;return;}
    }
    ++battle_canonical_dropped;
}
static uint64_t battle_exit_counts[13],battle_exit_dropped;
struct battle_exit_edge {uint32_t from,to,reason,count;};
static battle_exit_edge battle_exit_edges[32768];
void sh3_battle_exit_record(unsigned reason,uint32_t from,uint32_t to)
{
    if(!sh3_battle_exit_active)return;
    ++battle_exit_counts[reason];
    if(reason==3 && sh3_battle_budget_kind<3)++battle_budget_kind_counts[sh3_battle_budget_kind];
    unsigned slot=((from>>1)^(to*2654435761u)^(reason*719u))&32767;
    for(unsigned i=0;i<32768;++i,slot=(slot+1)&32767){
        battle_exit_edge &e=battle_exit_edges[slot];
        if(!e.count || (e.from==from && e.to==to && e.reason==reason)){
            e.from=from;e.to=to;e.reason=reason;++e.count;return;
        }
    }
    ++battle_exit_dropped;
}
void sh3_battle_exit_dump()
{
    FILE *f=fopen("/dev_hdd0/tmp/sh3_battle_exits.txt","w");if(!f)return;
    fprintf(f,"frames=%u\ncanonical_entries=%llu\nregion_entries=%llu\ndropped=%llu\n",
        g_ps3_bench.benchmarked_frames,(unsigned long long)sh3_battle_entry_counts[0],
        (unsigned long long)sh3_battle_entry_counts[1],(unsigned long long)battle_exit_dropped);
    const char *names[]={"cross_region","uncovered_target","indirect","budget","opcode_changed",
        "mmio","ram_alias","unaligned_ram","idle_read","dt_busy","invalid_entry","other_guard","code_write"};
    for(unsigned i=0;i<13;++i)fprintf(f,"reason_%u_%s=%llu\n",i,names[i],(unsigned long long)battle_exit_counts[i]);
    fprintf(f,"budget_slice=%llu\nbudget_cap=%llu\nbudget_device_deadline=%llu\ncanonical_dropped=%u\n",
        (unsigned long long)battle_budget_kind_counts[0],(unsigned long long)battle_budget_kind_counts[1],
        (unsigned long long)battle_budget_kind_counts[2],battle_canonical_dropped);
#ifdef SH3_BATTLE_CYCLE_CAP
    fprintf(f,"budget_configured_cap=%u\n",(unsigned)SH3_BATTLE_CYCLE_CAP);
#else
    fprintf(f,"budget_configured_cap=256\n");
#endif
#if SH3_BATTLE_CODE_TRACK || SH3_BATTLE_PAGE_CACHE
    fprintf(f,"code_page_writes=%llu\ncode_validations=%llu\ncode_validation_failures=%llu\n",
        (unsigned long long)sh3_battle_code_writes,(unsigned long long)sh3_battle_code_checks,
        (unsigned long long)sh3_battle_code_failures);
#endif
    fprintf(f,"# reason from_pc to_pc count\n");
    for(unsigned i=0;i<32768;++i){const battle_exit_edge &e=battle_exit_edges[i];
        if(e.count)fprintf(f,"%u %08x %08x %u\n",e.reason,e.from,e.to,e.count);}
    fprintf(f,"# canonical pc calls zero_cycle_calls cycles\n");
    for(unsigned i=0;i<512;++i){const battle_canonical_count &e=battle_canonical[i];
        if(e.calls)fprintf(f,"canonical %08x %u %u %llu\n",e.pc,e.calls,e.zero,(unsigned long long)e.cycles);}
    fclose(f);
}
#endif

void ps3_bench_phase_begin(int idx)
{
	if (!g_ps3_bench.active || idx < 0 || idx >= 8 || g_ps3_bench.phase_active[idx])
		return;
	g_ps3_bench.phase_active[idx]   = 1;
	g_ps3_bench.phase_start_us[idx] = ps3_bench_now_us();
}

void ps3_bench_phase_end(int idx)
{
	unsigned long long now;
	if (!g_ps3_bench.active || idx < 0 || idx >= 8 || !g_ps3_bench.phase_active[idx])
		return;
	now = ps3_bench_now_us();
	g_ps3_bench.phase_us[idx] += now - g_ps3_bench.phase_start_us[idx];
	g_ps3_bench.phase_active[idx] = 0;
}

unsigned g_ps3_bench_cur_frame = 0;

void ps3_benchmark_input_step(unsigned frame)
{
	g_ps3_bench_cur_frame = frame;
	if (!g_ps3_bench.active) return;
	s_last_seen_frame = frame;

	if (g_ps3_bench.cfg.replay_input && s_replay_masks && frame < s_replay_count) {
		uint32_t mask = s_replay_masks[frame];
		for (int k = 0; k < s_rec_inp_count; k++) {
			*s_rec_inp_ptrs[k] = (uint8_t)((mask >> k) & 1u);
		}
		return;
	}

	if (g_ps3_bench.cfg.record_input && s_rec_masks) {
		if (frame < PS3_INPUT_REC_MAX_FRAMES) {
			uint32_t mask = 0;
			for (int k = 0; k < s_rec_inp_count; k++) {
				if (*s_rec_inp_ptrs[k] & 1u) mask |= (1u << k);
			}
			s_rec_masks[frame] = mask;
			if (frame + 1 > s_rec_count) s_rec_count = frame + 1;
			if (frame > 0 && (frame % 300u) == 0u) {
				FILE *wf = fopen(g_ps3_bench.cfg.record_path, "wb");
				if (wf) {
					uint32_t hdr[4] = { 0, 1u, (uint32_t)s_rec_count, (uint32_t)s_rec_inp_count };
					memcpy(&hdr[0], "IBIN", 4);
					fwrite(hdr, sizeof(uint32_t), 4, wf);
					fwrite(s_rec_masks, sizeof(uint32_t), s_rec_count, wf);
					fclose(wf);
				}
			}
		}
		return;
	}

	// 1. Auto Coin
	if (g_ps3_bench.cfg.auto_coin && g_ps3_bench.p_coin) {
		unsigned start    = g_ps3_bench.cfg.coin_frame;
		unsigned duration = g_ps3_bench.cfg.coin_duration ? g_ps3_bench.cfg.coin_duration : 1;
		unsigned interval = g_ps3_bench.cfg.coin_retry_interval;

		if (frame >= start) {
			unsigned rel = frame - start;
			/* Retry mode repeats the pulse every 'interval' frames. The game
			 * ignores input while it boots, so an early start costs nothing and
			 * the coin lands as soon as the title screen accepts it - no
			 * per-game tuning needed. */
			if (interval == 0) {
				if (rel < duration)
					*g_ps3_bench.p_coin = 1;
			} else if ((rel % interval) < duration) {
				*g_ps3_bench.p_coin = 1;
			}
		}
	}

	// 2. Auto Start
	if (g_ps3_bench.cfg.auto_start && g_ps3_bench.p_start) {
		unsigned start    = g_ps3_bench.cfg.start_frame;
		unsigned duration = g_ps3_bench.cfg.start_duration ? g_ps3_bench.cfg.start_duration : 1;
		unsigned interval = g_ps3_bench.cfg.start_retry_interval;
		unsigned count    = g_ps3_bench.cfg.start_retry_count;

		if (frame >= start) {
			unsigned rel = frame - start;
			if (interval == 0) {
				if (rel < duration)
					*g_ps3_bench.p_start = 1;
			} else {
				unsigned idx = rel / interval;
				/* count == 0 means "keep trying"; a finite count avoids
				 * spamming START once the game is already running. */
				if ((count == 0 || idx < count) && (rel % interval) < duration)
					*g_ps3_bench.p_start = 1;
			}
		}
	}

    // With auto-start disabled, start_frame optionally marks a single Up
    // pulse in the slot9 replay. Blue uses zero; green uses a nonzero frame.
    if (g_ps3_bench.cfg.load_state && !g_ps3_bench.cfg.auto_start &&
        g_ps3_bench.cfg.start_frame && frame == g_ps3_bench.cfg.start_frame &&
        g_ps3_bench.p_up)
        *g_ps3_bench.p_up = 1;

	// 3. Auto Action & Navigation
	if (g_ps3_bench.cfg.auto_action && frame >= g_ps3_bench.cfg.action_start_frame) {
		unsigned rel = frame - g_ps3_bench.cfg.action_start_frame;
		unsigned interval = g_ps3_bench.cfg.action_interval ? g_ps3_bench.cfg.action_interval : 4;

		const bool pulse = (rel % interval) < (interval / 2);
		const bool square_replay = g_ps3_bench.cfg.auto_action == 2;
		const bool laser_replay  = g_ps3_bench.cfg.auto_action == 3;
		if (laser_replay) {
			// Hold Button 1 (Cross / X) continuously, tap Bomb (Button 2 / O), wiggle, and auto-coin/start
			if (g_ps3_bench.p_btn1) *g_ps3_bench.p_btn1 = 1;
			if (g_ps3_bench.cfg.auto_bomb && (rel % 180) < 4 && g_ps3_bench.p_btn2) {
				*g_ps3_bench.p_btn2 = 1;
			}
			if ((rel % 60) < 30) {
				if (g_ps3_bench.p_right) *g_ps3_bench.p_right = 1;
			} else {
				if (g_ps3_bench.p_left) *g_ps3_bench.p_left = 1;
			}
			if (g_ps3_bench.cfg.auto_coin) {
				unsigned c_mod = frame % 120;
				if (c_mod < 4 && g_ps3_bench.p_coin) *g_ps3_bench.p_coin = 1;
				if (c_mod >= 16 && c_mod < 20 && g_ps3_bench.p_start) *g_ps3_bench.p_start = 1;
			}
		} else if (square_replay) {
			// Confirm the ship, bomb style and controls on separate presses.
			const bool confirm = rel < 2 || (rel >= 120 && rel < 122) ||
			                     (rel >= 240 && rel < 242);
			if (confirm && g_ps3_bench.p_btn1) *g_ps3_bench.p_btn1 = 1;
			if (rel >= 270 && g_ps3_bench.p_btn3) *g_ps3_bench.p_btn3 = 1;
			if (rel < 270) return;
			if (g_ps3_bench.cfg.auto_coin) {
				unsigned c_mod = frame % 180;
				if (c_mod < 6 && g_ps3_bench.p_coin) *g_ps3_bench.p_coin = 1;
				if (c_mod >= 20 && c_mod < 26 && g_ps3_bench.p_start) *g_ps3_bench.p_start = 1;
			}
		} else if (pulse) {
			if (g_ps3_bench.p_btn1) *g_ps3_bench.p_btn1 = 1;
			if (g_ps3_bench.p_btn3) *g_ps3_bench.p_btn3 = 1;
		}

		// Character selection phase (~frames 0 to 250 only if booting without a savestate):
		// When loading a savestate, we are already in gameplay.
		bool in_char_select = (g_ps3_bench.cfg.load_state == 0 && rel < 250);
		if (in_char_select) {
			if ((rel % 40) < 10) {
				if (g_ps3_bench.p_down) *g_ps3_bench.p_down = 1;
			}
		} else {
			// In-game movement & secondary actions: wiggle left and right while firing
			if ((rel % 60) < 30) {
				if (g_ps3_bench.p_right) *g_ps3_bench.p_right = 1;
			} else {
				if (g_ps3_bench.p_left) *g_ps3_bench.p_left = 1;
			}
			// Optional Bomb / Special (Button 2)
			if (g_ps3_bench.cfg.auto_bomb) {
				if ((rel % 240) >= 120 && (rel % 240) < 125) {
					if (g_ps3_bench.p_btn2) *g_ps3_bench.p_btn2 = 1;
				}
			}
		}
	}
}

/* Called with the framebuffer before presentation: remembers the first frame
 * whose pixels are not all zero, so the boot self-test is excluded from the
 * statistics instead of dominating them. */
void ps3_benchmark_note_image(unsigned frame, const void *buf, unsigned w, unsigned h, size_t pitch)
{
	const unsigned char *p = (const unsigned char *)buf;
	unsigned y, x, hits = 0;
	if (!g_ps3_bench.active || g_ps3_bench.image_seen || !p || !w || !h) return;
	for (y = 0; y < h; y += 8) {
		const unsigned char *row = p + (size_t)y * pitch;
		for (x = 0; x < w; x += 4) {
			if (row[x]) { ++hits; if (hits > 8) break; }
		}
		if (hits > 8) break;
	}
	if (hits > 8) {
		g_ps3_bench.image_seen = 1;
		g_ps3_bench.image_frame = frame;
	}
}


/* Core-level save state: the game's boot self-test takes well over a thousand
 * frames, so a run can save a state once the game is actually playable and
 * every later run restores it instead of re-running the self test. */
#define BENCH_STATE_PATH "/dev_hdd0/tmp/fbneo_bench_state.bin"

#include "ps3_bench_state_stream.h"

void ps3_benchmark_state_tick(unsigned frame)
{
    if (!g_ps3_bench.active || !g_ps3_bench.cfg.save_state_frame ||
        frame != g_ps3_bench.cfg.save_state_frame) return;
    bool ok = ps3_bench_stream_save(BENCH_STATE_PATH);
    ps3_mem_diag_print("[BENCH STATE] save frame=%u ok=%d path=%s\n", frame, ok, BENCH_STATE_PATH);
}

void ps3_benchmark_state_restore(void)
{
    static int done;
    if (done || !g_ps3_bench.active || !g_ps3_bench.cfg.load_state) return;
    done = 1;
    ps3_mem_diag_print("[BENCH STATE] restore begin path=%s\n", BENCH_STATE_PATH);
    bool ok = ps3_bench_stream_load(BENCH_STATE_PATH);
    ps3_mem_diag_print("[BENCH STATE] restore ok=%d game_frame=%u path=%s\n", ok, nCurrentFrame, BENCH_STATE_PATH);
    // Fail a requested checkpoint test promptly instead of silently booting.
    if (!ok) g_ps3_bench.cfg.max_frames = 0;
}

void ps3_benchmark_frame_before(unsigned frame)
{
#if (defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE) || (defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE)
    g_ps3_bench.current_frame = frame;
#endif
#if !(defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE) && \
    !(defined(EPIC12_RSX_PHASE_PROFILE) && EPIC12_RSX_PHASE_PROFILE) && \
    !(defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE) && \
    !(defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE) && \
    !(defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE) && \
    !(defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE) && \
    !(defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE) && \
    !(defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE >= 2) && \
    !(defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE) && \
    !(defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE)
    if (__builtin_expect(!g_ps3_bench.active, 1)) return;
#endif
    unsigned warm = g_ps3_bench.cfg.warmup_frames;
    if (!g_ps3_bench.cfg.load_state && g_ps3_bench.image_seen && g_ps3_bench.image_frame + 30 > warm)
        warm = g_ps3_bench.image_frame + 30;
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
    epic12_spu_gate_active=g_ps3_bench.active && frame>=warm;
#endif
#if EPIC12_RSX_PHASE_PROFILE
    epic12_rsx_phase_active=g_ps3_bench.active && frame>=warm;
    if(epic12_rsx_phase_active)++epic12_rsx_phase_frames;
#endif
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
    epic12_overlap_frame_before(frame, g_ps3_bench.active && frame>=warm);
#endif
#if defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE
    epic12_vmx_alpha_active=g_ps3_bench.active && frame>=warm;
#endif
#if defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE
    epic12_vmx_span_active=g_ps3_bench.active && frame>=warm;
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    epic12_draw_profile_active=g_ps3_bench.active && frame>=warm;
#endif
#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
    sh3_battle_exit_active=g_ps3_bench.active && frame>=warm;
#endif
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE >= 2
    sh3_static_profile_active = g_ps3_bench.active && frame >= warm;
#endif
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
    if (g_ps3_bench.active && frame == warm) {
        FILE *shard_file=fopen("/dev_hdd0/tmp/sh3_battle_shard.txt","r");
        if(shard_file) { if(fscanf(shard_file,"%u",&battle_shard)!=1) battle_shard=0; fclose(shard_file); }
        battle_shard &= 3;
        for (int i=0; i<10000; ++i) {
            const uint64_t a=sh3_battle_clock(), b=sh3_battle_clock();
            battle_clock_ticks += b-a;
            if (a == b) ++battle_clock_zero;
        }
    }
    sh3_battle_active = g_ps3_bench.active && frame >= warm;
#endif
	(void)frame;
#if defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE
	epic12_present_profile_active = g_ps3_bench.active && frame >= warm;
#endif
	if (!g_ps3_bench.active) return;
	for (int i=0; i<8; ++i) g_ps3_bench.frame_phase_us[i]=g_ps3_bench.phase_us[i];
	g_ps3_bench.frame_render_ticks=epic12_GetBlitTicks();
	g_ps3_bench.frame_start_us = ps3_bench_now_us();
}

void ps3_benchmark_frame_after(unsigned frame)
{
	if (!g_ps3_bench.active) return;

	unsigned long long now = ps3_bench_now_us();
#if defined(__PS3__) && !defined(__PSL1GHT__)
	const unsigned long long target_us = g_ps3_bench.frame_start_us + 16683ULL;
	if (now < target_us) {
		const unsigned long long rem = target_us - now;
		if (rem > 1500ULL) sys_timer_usleep(rem - 1200ULL);
		while ((now = ps3_bench_now_us()) < target_us) {}
	}
#endif
	unsigned long long delta_us = now - g_ps3_bench.frame_start_us;

	unsigned warm = g_ps3_bench.cfg.warmup_frames;
	if (!g_ps3_bench.cfg.load_state && g_ps3_bench.image_seen) {
		unsigned from_image = g_ps3_bench.image_frame + 30;
		if (from_image > warm) warm = from_image;
	}
	if (frame >= warm) {
        const unsigned long long frame_render_ticks=epic12_GetBlitTicks()-g_ps3_bench.frame_render_ticks;
		g_ps3_bench.measured_render_ticks += frame_render_ticks;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        unsigned census_start = g_ps3_bench.cfg.census_start_frame ? g_ps3_bench.cfg.census_start_frame : 1350;
        unsigned census_max = g_ps3_bench.cfg.census_frames ? g_ps3_bench.cfg.census_frames : 256;
        if (census_max > PS3_FRAME_CENSUS_MAX) census_max = PS3_FRAME_CENSUS_MAX;
        if (frame >= census_start && ps3_frame_census_count < census_max) {
            ps3_frame_census_row &r = ps3_frame_census[ps3_frame_census_count++];
            r.frame = frame; r.total_us = delta_us; r.render_ticks = frame_render_ticks;
            for (unsigned i = 0; i < 8; ++i) r.phase_us[i] = g_ps3_bench.phase_us[i] - g_ps3_bench.frame_phase_us[i];
        }

        unsigned long long p0 = g_ps3_bench.phase_us[0] - g_ps3_bench.frame_phase_us[0];
        unsigned long long p1 = g_ps3_bench.phase_us[1] - g_ps3_bench.frame_phase_us[1];
        unsigned long long p2 = g_ps3_bench.phase_us[2] - g_ps3_bench.frame_phase_us[2];
        unsigned long long p3 = g_ps3_bench.phase_us[3] - g_ps3_bench.frame_phase_us[3];
        unsigned long long p4 = g_ps3_bench.phase_us[4] - g_ps3_bench.frame_phase_us[4];
        unsigned long long work_us = p0 + p1 + p2 + p3;
        if ((work_us > 16940 || delta_us > 17241) && ps3_slow_frames_count < PS3_SLOW_FRAMES_MAX) {
            ps3_slow_frame_row &sr = ps3_slow_frames[ps3_slow_frames_count++];
            sr.frame = frame; sr.work_us = work_us; sr.total_us = delta_us;
            sr.p0 = p0; sr.p1 = p1; sr.p2 = p2; sr.p3 = p3; sr.p4 = p4;
        }
#endif
		for (int i=0; i<8; ++i)
			g_ps3_bench.measured_phase_us[i] += g_ps3_bench.phase_us[i]-g_ps3_bench.frame_phase_us[i];
		if (frame == warm) {
			g_ps3_bench.wall_bench_start_us = g_ps3_bench.frame_start_us;
		}

		g_ps3_bench.total_emulation_time_us += delta_us;
		g_ps3_bench.benchmarked_frames++;

		if (delta_us < g_ps3_bench.min_frame_us) g_ps3_bench.min_frame_us = delta_us;
		// Per user instruction: savestate write/load peaks can be ignored
		bool is_state_io = (g_ps3_bench.cfg.save_state_frame &&
		                    (frame >= g_ps3_bench.cfg.save_state_frame && frame <= g_ps3_bench.cfg.save_state_frame + 1));
		if (!is_state_io && delta_us > g_ps3_bench.max_frame_us) {
			g_ps3_bench.max_frame_us = delta_us;
			g_ps3_bench.max_frame_number = frame;
			for (int i = 0; i < 8; ++i)
				g_ps3_bench.max_frame_phase_us[i] = g_ps3_bench.phase_us[i] - g_ps3_bench.frame_phase_us[i];
		}

		g_ps3_bench.window_time_us += delta_us;
		g_ps3_bench.window_frames++;

		if (g_ps3_bench.cfg.log_window_frames > 0 &&
		    g_ps3_bench.window_frames >= g_ps3_bench.cfg.log_window_frames) {
			double win_fps = (double)g_ps3_bench.window_frames * 1000000.0 / (double)g_ps3_bench.window_time_us;
			double avg_ms = (double)g_ps3_bench.window_time_us / (double)g_ps3_bench.window_frames / 1000.0;

			ps3_memory_stats_t mem;
			ps3_mem_get_stats(&mem);

			ps3_mem_diag_print(
				"[PS3 BENCHMARK WINDOW] frame=%u window_fps=%.2f avg_ms=%.3f pool_used=%lu system_live=%lu native_live=%lu\n",
				frame, win_fps, avg_ms,
				(unsigned long)mem.pool_used,
				(unsigned long)mem.system_live,
				(unsigned long)mem.native_live
			);

			g_ps3_bench.window_time_us = 0;
			g_ps3_bench.window_frames = 0;
		}
	}
}

static void ps3_bench_finalize_reports(unsigned frame)
{
	if (!g_ps3_bench.active || s_reports_written) return;
	s_reports_written = 1;

	if (g_ps3_bench.cfg.record_input && s_rec_masks && s_rec_count > 0) {
		FILE *wf = fopen(g_ps3_bench.cfg.record_path, "wb");
		if (wf) {
			uint32_t hdr[4] = { 0, 1u, (uint32_t)s_rec_count, (uint32_t)s_rec_inp_count };
			memcpy(&hdr[0], "IBIN", 4);
			fwrite(hdr, sizeof(uint32_t), 4, wf);
			fwrite(s_rec_masks, sizeof(uint32_t), s_rec_count, wf);
			fclose(wf);
			ps3_mem_diag_print("[INPUT RECORD] saved %u frames (%u inputs) -> %s\n",
				s_rec_count, (unsigned)s_rec_inp_count, g_ps3_bench.cfg.record_path);
		}
	}

	g_ps3_bench.wall_end_us = ps3_bench_now_us();

	unsigned long final_user_memory = ps3_bench_get_user_memory();
	long memory_consumed = 0;
	if (g_ps3_bench.memory_valid && final_user_memory > 0) {
		memory_consumed = (long)g_ps3_bench.initial_available_user_memory - (long)final_user_memory;
	}

	unsigned long long bench_wall_us = g_ps3_bench.wall_end_us - g_ps3_bench.wall_bench_start_us;
	if (bench_wall_us == 0) bench_wall_us = 1;
	unsigned long long total_emu_us = g_ps3_bench.total_emulation_time_us;
	if (total_emu_us == 0) total_emu_us = 1;
	unsigned b_frames = g_ps3_bench.benchmarked_frames ? g_ps3_bench.benchmarked_frames : 1;

	double wall_fps = (double)b_frames * 1000000.0 / (double)bench_wall_us;
	double emu_fps = (double)b_frames * 1000000.0 / (double)total_emu_us;
	double avg_ms = (double)total_emu_us / (double)b_frames / 1000.0;
	double min_ms = (double)g_ps3_bench.min_frame_us / 1000.0;
	double max_ms = (double)g_ps3_bench.max_frame_us / 1000.0;

	ps3_memory_stats_t mem;
	ps3_mem_get_stats(&mem);

	const char *hw_str = "other";
	UINT32 hw = BurnDrvGetHardwareCode() & HARDWARE_PUBLIC_MASK;
	if (hw == HARDWARE_CAVE_CV1000) hw_str = "Cave CV1000";
	else if (hw == HARDWARE_IGS_PGM) hw_str = "IGS PGM";
	else if (hw == HARDWARE_SNK_NEOGEO) hw_str = "SNK NeoGeo";
	else if (hw == HARDWARE_CAPCOM_CPS3) hw_str = "Capcom CPS3";

	// Write structured report to memory log
	ps3_mem_diag_print("\n[PS3 BENCHMARK REPORT BEGIN]\n");
	ps3_mem_diag_print("game=%s\n", g_driver_name);
	ps3_mem_diag_print("driver=%s\n", BurnDrvGetTextA(DRV_FULLNAME) ? BurnDrvGetTextA(DRV_FULLNAME) : "unknown");
	ps3_mem_diag_print("hardware=%s\n", hw_str);
	ps3_mem_diag_print("total_frames=%u\n", frame + 1);
	ps3_mem_diag_print("benchmarked_frames=%u\n", b_frames);
	ps3_mem_diag_print("wall_time_us=%llu\n", bench_wall_us);
	ps3_mem_diag_print("wall_fps=%.2f\n", wall_fps);
	ps3_mem_diag_print("emulation_time_us=%llu\n", total_emu_us);
	ps3_mem_diag_print("emulation_fps=%.2f\n", emu_fps);
	ps3_mem_diag_print("frame_time_avg_ms=%.3f\n", avg_ms);
	ps3_mem_diag_print("frame_time_min_ms=%.3f\n", min_ms);
	ps3_mem_diag_print("frame_time_max_ms=%.3f\n", max_ms);
	ps3_mem_diag_print("frame_time_max_frame=%u\n", g_ps3_bench.max_frame_number);
	ps3_mem_diag_print("frame_time_max_cpu_ms=%.3f\n", (double)g_ps3_bench.max_frame_phase_us[0] / 1000.0);
	ps3_mem_diag_print("frame_time_max_audio_ms=%.3f\n", (double)g_ps3_bench.max_frame_phase_us[4] / 1000.0);
	ps3_mem_diag_print("user_memory_initial=%lu\n", g_ps3_bench.initial_available_user_memory);
	ps3_mem_diag_print("user_memory_final=%lu\n", final_user_memory);
	ps3_mem_diag_print("user_memory_consumed=%ld\n", memory_consumed);
	ps3_mem_diag_print("pool_total=%lu\n", (unsigned long)mem.pool_total);
	ps3_mem_diag_print("pool_used=%lu\n", (unsigned long)mem.pool_used);
	ps3_mem_diag_print("pool_peak=%lu\n", (unsigned long)mem.pool_peak);
	ps3_mem_diag_print("system_live=%lu\n", (unsigned long)mem.system_live);
	ps3_mem_diag_print("system_peak=%lu\n", (unsigned long)mem.system_peak);
	ps3_mem_diag_print("native_live=%lu\n", (unsigned long)mem.native_live);
	ps3_mem_diag_print("native_peak=%lu\n", (unsigned long)mem.native_peak);
	ps3_mem_diag_print("tracked_live_peak=%lu\n", (unsigned long)mem.tracked_live_peak);
	ps3_mem_diag_print("fallback_count=%lu\n", (unsigned long)mem.fallback_count);
	ps3_mem_diag_print("allocation_failures=%lu\n", (unsigned long)mem.allocation_failure_count);
	ps3_mem_diag_print("[PS3 BENCHMARK REPORT END]\n");

	// Also write standalone report file
	int rfd = open(PS3_BENCHMARK_REPORT_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (rfd >= 0) {
		char rpt[2048];
		int n = snprintf(rpt, sizeof(rpt),
			"[PS3 BENCHMARK REPORT BEGIN]\n"
			"game=%s\n"
			"driver=%s\n"
			"hardware=%s\n"
			"total_frames=%u\n"
			"benchmarked_frames=%u\n"
			"wall_time_us=%llu\n"
			"wall_fps=%.2f\n"
			"emulation_time_us=%llu\n"
			"emulation_fps=%.2f\n"
			"frame_time_avg_ms=%.3f\n"
			"frame_time_min_ms=%.3f\n"
			"frame_time_max_ms=%.3f\n"
			"frame_time_max_frame=%u\n"
			"frame_time_max_cpu_ms=%.3f\n"
			"frame_time_max_audio_ms=%.3f\n"
			"user_memory_initial=%lu\n"
			"user_memory_final=%lu\n"
			"user_memory_consumed=%ld\n"
			"pool_total=%lu\n"
			"pool_used=%lu\n"
			"pool_peak=%lu\n"
			"system_live=%lu\n"
			"system_peak=%lu\n"
			"native_live=%lu\n"
			"native_peak=%lu\n"
			"tracked_live_peak=%lu\n"
			"fallback_count=%lu\n"
			"allocation_failures=%lu\n"
			"phase_cpu_ms=%u\n"
			"phase_sound_ms=%u\n"
			"phase_blit_ms=%u\n"
			"phase_video_ms=%u\n"
			"phase_retrorun_ms=%u\n"
			"phase_cpu_total_ms=%u\n"
			"phase_total_ms=%u\n"
			"epic12_blitter_commands=%u\n"
			"non_black_pixels=%d\n"
			"non_black_pixel_ratio=%.2f%%\n"
			"[PS3 BENCHMARK REPORT END]\n",
			g_driver_name,
			BurnDrvGetTextA(DRV_FULLNAME) ? BurnDrvGetTextA(DRV_FULLNAME) : "unknown",
			hw_str,
			frame + 1,
			b_frames,
			bench_wall_us,
			wall_fps,
			total_emu_us,
			emu_fps,
			avg_ms,
			min_ms,
			max_ms,
			g_ps3_bench.max_frame_number,
			(double)g_ps3_bench.max_frame_phase_us[0] / 1000.0,
			(double)g_ps3_bench.max_frame_phase_us[4] / 1000.0,
			g_ps3_bench.initial_available_user_memory,
			final_user_memory,
			memory_consumed,
			(unsigned long)mem.pool_total,
			(unsigned long)mem.pool_used,
			(unsigned long)mem.pool_peak,
			(unsigned long)mem.system_live,
			(unsigned long)mem.system_peak,
			(unsigned long)mem.native_live,
			(unsigned long)mem.native_peak,
			(unsigned long)mem.tracked_live_peak,
			(unsigned long)mem.fallback_count,
			(unsigned long)mem.allocation_failure_count,
			(unsigned)(g_ps3_bench.phase_us[0] / 1000ULL),
			(unsigned)(g_ps3_bench.phase_us[1] / 1000ULL),
			(unsigned)(g_ps3_bench.phase_us[2] / 1000ULL),
			(unsigned)(g_ps3_bench.phase_us[3] / 1000ULL),
			(unsigned)(g_ps3_bench.phase_us[4] / 1000ULL),
			(unsigned)(g_ps3_bench.phase_us[0] / 1000ULL),
			(unsigned)((g_ps3_bench.phase_us[0] + g_ps3_bench.phase_us[1] + g_ps3_bench.phase_us[2] + g_ps3_bench.phase_us[3]) / 1000ULL),
			epic12_get_blitter_commands(),
			cv1k_get_frame_nonzero_pixels(),
			cv1k_get_frame_nonzero_ratio()
		);
		if (n > 0) write(rfd, rpt, (size_t)n);
		for (int i=0; i<4; ++i) {
			const int used=snprintf(rpt,sizeof(rpt),"measured_phase_%d_us=%llu\n",i,
				g_ps3_bench.measured_phase_us[i]);
			if (used>0) write(rfd,rpt,(size_t)used);
		}
		const int render_used=snprintf(rpt,sizeof(rpt),"measured_epic12_ticks=%llu\n",g_ps3_bench.measured_render_ticks);
		if(render_used>0) write(rfd,rpt,(size_t)render_used);
#if defined(__PS3__) && !defined(__PSL1GHT__)
		const int timebase_used = snprintf(rpt, sizeof(rpt), "ppu_timebase_hz=%llu\n",
			(unsigned long long)sys_time_get_timebase_frequency());
		if (timebase_used > 0) write(rfd, rpt, (size_t)timebase_used);
#endif
#if defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE
        for(unsigned i=0;i<20;++i) {
            const int used=snprintf(rpt,sizeof(rpt),"present_profile_%u=%llu\n",i,epic12_present_profile[i]);
            if(used>0)write(rfd,rpt,(size_t)used);
        }
        epic12_present_profile_active=0;
#endif
#if defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
        extern unsigned epic12_worker_jobs(),epic12_worker_sync_jobs();
        const int worker_used=snprintf(rpt,sizeof(rpt),"epic12_worker_jobs=%u\nepic12_worker_sync_jobs=%u\n",
            epic12_worker_jobs(),epic12_worker_sync_jobs());
        if(worker_used>0)write(rfd,rpt,(size_t)worker_used);
#endif
#if defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE
        for(int mode=0;mode<8;++mode)for(int bin=0;bin<3;++bin) {
            const int used=snprintf(rpt,sizeof(rpt),"vmx_alpha_%d_%d=%llu\n",mode,bin,epic12_vmx_alpha_totals[mode][bin]);
            if(used>0)write(rfd,rpt,(size_t)used);
        }
        epic12_vmx_alpha_active=0;
#endif
#if defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE
        const char *span_names[]={"rows","pixels","aligned_pixels","long_rows","prefetchable_pixels","bounded_prefetch_hints"};
        for(int i=0;i<6;++i) {
            const int used=snprintf(rpt,sizeof(rpt),"vmx_span_%s=%llu\n",span_names[i],epic12_vmx_span_totals[i]);
            if(used>0)write(rfd,rpt,(size_t)used);
        }
        epic12_vmx_span_active=0;
#endif
		close(rfd);
	}
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
    sh3_battle_active = 0;
    sh3_battle_dump();
#endif

#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
    ps3_frame_census_dump();
#endif
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
    ps3_flash_trace_dump();
#endif
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
    ps3_flash_io_dump();
#endif
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
    epic12_overlap_dump();
#endif
	cv1k_dump_frame_ppm("/dev_hdd0/tmp/frame_600.ppm");
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
    epic12_spu_gate_active=0;
    epic12_spu_gate_dump();
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    epic12_draw_profile_active=0;
    epic12_dump_draw_profile();
#endif
#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
    sh3_battle_exit_active=0;
    sh3_battle_exit_dump();
#endif

#ifdef SH3_STATIC_REC
	sh3_dump_misses();
#endif

	ps3_mem_diag_summary("benchmark_completed");
}

void ps3_benchmark_shutdown(void)
{
	if (!g_ps3_bench.active) return;
	ps3_bench_finalize_reports(s_last_seen_frame);
	if (s_rec_masks) { free(s_rec_masks); s_rec_masks = NULL; }
	if (s_replay_masks) { free(s_replay_masks); s_replay_masks = NULL; }
}

int ps3_benchmark_check_exit(unsigned frame)
{
	if (!g_ps3_bench.active) return 0;
	if (g_ps3_bench.cfg.max_frames == 0 || frame < g_ps3_bench.cfg.max_frames) return 0;

	ps3_bench_finalize_reports(frame);

	if (g_ps3_bench.cfg.exit_after_frames) {
		static int s_exit_counter = 0;
		if (s_exit_counter == 0) {
			s_exit_counter = 1;
			ps3_mem_diag_print("[PS3 BENCHMARK] requesting frontend clean shutdown\n");
			environ_cb(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
		} else {
			s_exit_counter++;
			if (s_exit_counter > 20) {
				ps3_mem_diag_print("[PS3 BENCHMARK] frontend shutdown fallback -> sys_process_exit\n");
#if defined(__PS3__) && !defined(__PSL1GHT__)
				sys_process_exit(0);
#endif
			}
		}
		return 1;
	}

	return 0;
}

