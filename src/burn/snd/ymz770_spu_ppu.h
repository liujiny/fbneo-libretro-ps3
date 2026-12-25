/* PPU host runtime for 5th-SPU YMZ770C / YMZ774 audio offload.
 * Included by src/burn/snd/ymz770.cpp when defined(__PS3__) && YMZ770_SPU_OFFLOAD.
 * - All shared buffers live in 128B-aligned static BSS (zero heap allocations).
 * - Uses 128B lock-line doorbell (YmzSpuBell / YmzSpuEcho), zero LV2 syscalls on hot path.
 * - Falls back seamlessly to PPU Stream path if rom == NULL or SPU init fails.
 */
#ifndef FBNEO_SND_YMZ770_SPU_PPU_H
#define FBNEO_SND_YMZ770_SPU_PPU_H

#include <stdint.h>
#include <string.h>
#if defined(__PSL1GHT__)
#include <sys/spu.h>
#include <lv2/spu.h>
#include <sys/systime.h>
#include <lv2/systime.h>
#include <lv2/process.h>
typedef sysSpuImage     ymz_spu_image_t;
typedef sys_spu_group_t ymz_spu_group_t;
typedef u32             ymz_spu_join_t;
static inline uint64_t ymz_sys_time_us(void) { return (uint64_t)sysGetSystemTime(); }
static inline void ymz_usleep(uint32_t us) { sysUsleep(us); }
#else
#include <sys/spu_image.h>
#include <sys/spu_thread.h>
#include <sys/spu_thread_group.h>
#include <sys/spu_utility.h>
#include <sys/sys_time.h>
#include <sys/timer.h>
#include <sys/process.h>
typedef sys_spu_image_t        ymz_spu_image_t;
typedef sys_spu_thread_group_t ymz_spu_group_t;
typedef int                    ymz_spu_join_t;
static inline uint64_t ymz_sys_time_us(void) { return sys_time_get_system_time(); }
static inline void ymz_usleep(uint32_t us) { sys_timer_usleep(us); }
#endif

#include "spu/ymz770_spu_protocol.h"
#include "ymz770_spu_image.h"

#ifndef YMZ770_SPU_SHADOW_CHECK
#define YMZ770_SPU_SHADOW_CHECK 0
#endif

#ifndef YMZ770_SPU_ASYNC_FRAME
#if YMZ770_SPU_SHADOW_CHECK
#define YMZ770_SPU_ASYNC_FRAME 0
#else
#define YMZ770_SPU_ASYNC_FRAME 1
#endif
#endif

static struct YmzSpuSetup     g_ymz_spu_setup   __attribute__((aligned(128)));
static struct YmzSpuBell      g_ymz_spu_bell    __attribute__((aligned(128)));
static struct YmzSpuEcho      g_ymz_spu_echo    __attribute__((aligned(128)));
static struct YmzWriteLog     g_ymz_spu_log     __attribute__((aligned(128)));
static struct YmzPcmRing      g_ymz_spu_pcm     __attribute__((aligned(128)));
static struct YmzChBacking    g_ymz_spu_back[16] __attribute__((aligned(128)));
static struct YmzSpuStateBlob g_ymz_spu_state   __attribute__((aligned(128)));

struct YmzSpuRuntime {
	ymz_spu_image_t        image;
	ymz_spu_group_t        group;
	sys_spu_thread_t       thread;
	bool image_ok, group_ok, started, ready;
	bool inflight, frame_inflight;

	uint32_t chip_mode;
	uint32_t sample_rate_from;
	uint32_t sample_rate_to;
	uint32_t sample_size;
	uint32_t volume_q16;
	uint32_t write_head;
	uint32_t cached_tail;
	uint32_t frame_src_pos;
	uint32_t seq;
	uint32_t inflight_seq;
	uint32_t cur_slot;
	uint32_t inflight_slot;
	uint32_t inflight_samples;
	uint32_t frame_id;

	uint32_t stat_cmds;
	uint32_t stat_decodes;
	uint64_t stat_spu_ticks;

	INT32 (*cpu_cycles_cb)();
	INT32 cpu_mhz;
	mutable INT32    cached_fps;
	mutable INT32    cached_sound_len;
	mutable uint32_t cached_fl;
	mutable uint64_t cached_pos_mul_q32;

#if YMZ770_SPU_SHADOW_CHECK
	uint32_t shadow_frames;
	int32_t  shadow_max_diff;
#endif

	static inline void release_fence() { __asm__ __volatile__("lwsync" ::: "memory"); }
	static inline void acquire_fence() { __asm__ __volatile__("lwsync" ::: "memory"); }
	static inline void ppe_spin_hint() { __asm__ __volatile__("or 1,1,1; or 2,2,2" ::: "memory"); }

	inline uint32_t framelen_for(INT32 out_samples) const {
		if (out_samples <= 0) return 0u;
		uint32_t fl = (uint32_t)(((uint64_t)sample_size * (uint64_t)(uint32_t)out_samples) >> 16) + 1u;
		if (fl > YMZ_SRC_BUF_MAX) fl = YMZ_SRC_BUF_MAX;
		return fl;
	}

	inline uint32_t calc_src_pos() const {
		if (!cpu_cycles_cb || cpu_mhz <= 0 || nBurnSoundLen <= 0 || nBurnFPS <= 0)
			return frame_src_pos;
		if (__builtin_expect(nBurnFPS != cached_fps || nBurnSoundLen != cached_sound_len, 0)) {
			cached_fps = nBurnFPS;
			cached_sound_len = nBurnSoundLen;
			cached_fl = framelen_for(nBurnSoundLen);
			double denom = (double)cpu_mhz / ((double)nBurnFPS / 100.0);
			cached_pos_mul_q32 = (denom > 0.0)
				? (uint64_t)(((double)cached_fl * 4294967296.0) / denom)
				: 0ULL;
		}
		if (!cached_pos_mul_q32) return frame_src_pos;
		INT32 cyc = cpu_cycles_cb();
		if (cyc <= 0) return frame_src_pos;
		uint32_t pos = (uint32_t)(((uint64_t)(uint32_t)cyc * cached_pos_mul_q32) >> 32);
		if (pos < frame_src_pos) pos = frame_src_pos;
		if (pos > cached_fl) pos = cached_fl;
		return pos;
	}

	bool wait_inflight() {
		if (!inflight) return true;
		bool timed_out = false;
		uint64_t t0 = 0;
		unsigned spins = 0;
		while (g_ymz_spu_echo.seq != inflight_seq) {
			ppe_spin_hint();
			if ((++spins & 255u) == 0u) {
				if (!t0) t0 = ymz_sys_time_us();
				uint64_t elapsed = ymz_sys_time_us() - t0;
				if (elapsed > 50000ULL) { timed_out = true; break; }
				if (elapsed > 500ULL) ymz_usleep(30);
			}
		}
		acquire_fence();
		inflight = false;
		if (timed_out || g_ymz_spu_echo.status != 0u) {
			/* Disable SPU offload on transport/protocol error and fall back safely */
			shutdown_force();
			return false;
		}
		cached_tail = g_ymz_spu_echo.write_tail;
		stat_cmds++;
		stat_decodes += g_ymz_spu_echo.decode_calls;
		stat_spu_ticks += g_ymz_spu_echo.spu_ticks;
		return true;
	}

	void kick_cmd(uint32_t cmd, uint32_t target_src_pos, uint32_t framelen,
	              uint32_t out_samples, uint32_t slot, uint32_t fid) {
		if (!++seq) ++seq;
		g_ymz_spu_bell.magic = YMZ_SPU_MAGIC;
		g_ymz_spu_bell.cmd = cmd;
		g_ymz_spu_bell.write_head = write_head;
		g_ymz_spu_bell.target_src_pos = target_src_pos;
		g_ymz_spu_bell.framelen = framelen;
		g_ymz_spu_bell.out_samples = out_samples;
		g_ymz_spu_bell.pcm_slot = slot;
		g_ymz_spu_bell.volume_q16 = volume_q16;
		g_ymz_spu_bell.flags = 0u;
		g_ymz_spu_bell.frame_id = fid;
		release_fence();
		g_ymz_spu_bell.seq = seq;
		inflight = true;
		inflight_seq = seq;
	}

	bool exec_sync(uint32_t cmd, uint32_t target_src_pos = 0u, uint32_t framelen = 0u,
	               uint32_t out_samples = 0u, uint32_t slot = 0u) {
		if (!ready) return false;
		if (!wait_inflight()) return false;
		kick_cmd(cmd, target_src_pos, framelen, out_samples, slot, frame_id);
		return wait_inflight();
	}

	void shutdown_force() {
		ready = false;
		inflight = false;
		frame_inflight = false;
		if (started) {
#if defined(__PSL1GHT__)
			sysSpuThreadGroupTerminate(group, 0);
			ymz_spu_join_t cause = 0, status = 0;
			sysSpuThreadGroupJoin(group, &cause, &status);
#else
			sys_spu_thread_group_terminate(group, 0);
			ymz_spu_join_t cause = 0, status = 0;
			sys_spu_thread_group_join(group, &cause, &status);
#endif
			started = false;
		}
#if defined(__PSL1GHT__)
		if (group_ok) { sysSpuThreadGroupDestroy(group); group_ok = false; }
		if (image_ok) { sysSpuImageClose(&image); image_ok = false; }
#else
		if (group_ok) { sys_spu_thread_group_destroy(group); group_ok = false; }
		if (image_ok) { sys_spu_image_close(&image); image_ok = false; }
#endif
	}

	void shutdown() {
		if (ready) {
			(void)wait_inflight();
		}
		ready = false;
		inflight = false;
		frame_inflight = false;
		if (started) {
			g_ymz_spu_bell.cmd = YMZ_CMD_QUIT;
			g_ymz_spu_bell.quit = 1u;
			release_fence();
			if (!++seq) ++seq;
			g_ymz_spu_bell.seq = seq;
			uint64_t t0 = ymz_sys_time_us();
			bool exited = false;
			while (ymz_sys_time_us() - t0 < 100000ULL) {
				if (g_ymz_spu_echo.state == YMZ_SPU_EXITED) { exited = true; break; }
				ymz_usleep(1000);
			}
			int rc = 0;
			ymz_spu_join_t cause = 0, status = 0;
#if defined(__PSL1GHT__)
			if (!exited) rc = sysSpuThreadGroupTerminate(group, 0);
			if (!rc) sysSpuThreadGroupJoin(group, &cause, &status);
#else
			if (!exited) rc = sys_spu_thread_group_terminate(group, 0);
			if (!rc) sys_spu_thread_group_join(group, &cause, &status);
#endif
			started = false;
		}
#if defined(__PSL1GHT__)
		if (group_ok) { sysSpuThreadGroupDestroy(group); group_ok = false; }
		if (image_ok) { sysSpuImageClose(&image); image_ok = false; }
#else
		if (group_ok) { sys_spu_thread_group_destroy(group); group_ok = false; }
		if (image_ok) { sys_spu_image_close(&image); image_ok = false; }
#endif
	}

	bool init(uint32_t mode, UINT8 *rom, INT32 rom_length, uint32_t rate_from) {
		shutdown();
		memset(this, 0, sizeof(*this));
		volume_q16 = 65536u;

		/* Fallback cleanly if ROM is not mapped linearly in memory (e.g., PGM2 file cache) */
		if (!rom || rom_length <= 0)
			return false;

		chip_mode = mode;
		sample_rate_from = rate_from;
		sample_rate_to = (nBurnSoundRate > 0) ? (uint32_t)nBurnSoundRate : 44100u;
		sample_size = (uint32_t)(((uint64_t)sample_rate_from << 16) / (uint64_t)sample_rate_to);

		memset(&g_ymz_spu_setup, 0, sizeof(g_ymz_spu_setup));
		memset(&g_ymz_spu_bell,  0, sizeof(g_ymz_spu_bell));
		memset(&g_ymz_spu_echo,  0, sizeof(g_ymz_spu_echo));
		memset(&g_ymz_spu_log,   0, sizeof(g_ymz_spu_log));
		memset(&g_ymz_spu_pcm,   0, sizeof(g_ymz_spu_pcm));
		memset(g_ymz_spu_back,   0, sizeof(g_ymz_spu_back));
		memset(&g_ymz_spu_state, 0, sizeof(g_ymz_spu_state));

		g_ymz_spu_setup.magic            = YMZ_SPU_MAGIC;
		g_ymz_spu_setup.chip_mode        = mode;
		g_ymz_spu_setup.sample_rate_from = sample_rate_from;
		g_ymz_spu_setup.sample_rate_to   = sample_rate_to;
		g_ymz_spu_setup.rom_ea           = (uint32_t)(uintptr_t)rom;
		g_ymz_spu_setup.rom_size         = (uint32_t)rom_length;
		g_ymz_spu_setup.rom_mask         = (uint32_t)(rom_length - 1);
		g_ymz_spu_setup.log_ea           = (uint32_t)(uintptr_t)&g_ymz_spu_log;
		g_ymz_spu_setup.pcm_ring_ea      = (uint32_t)(uintptr_t)&g_ymz_spu_pcm;
		g_ymz_spu_setup.ch_backing_ea    = (uint32_t)(uintptr_t)g_ymz_spu_back;
		g_ymz_spu_setup.state_blob_ea    = (uint32_t)(uintptr_t)&g_ymz_spu_state;

#if defined(__PSL1GHT__)
		(void)sysSpuInitialize(6, 0);
		int rc = sysSpuImageImport(&image, (const void *)ymz770_spu_image, SPU_IMAGE_PROTECT);
		if (rc) { shutdown(); return false; }
		image_ok = true;

		sysSpuThreadGroupAttribute ga;
		sysSpuThreadGroupAttributeInitialize(ga);
		sysSpuThreadGroupAttributeName(ga, "ymz770-spu");
		rc = sysSpuThreadGroupCreate(&group, 1, 100, &ga);
		if (rc) { shutdown(); return false; }
		group_ok = true;

		sysSpuThreadAttribute ta;
		sysSpuThreadAttributeInitialize(ta);
		sysSpuThreadAttributeName(ta, "ymz770-spu-0");
		sysSpuThreadArgument args;
		sysSpuThreadArgumentInitialize(args);
		args.arg0 = (uint64_t)(uintptr_t)&g_ymz_spu_bell;
		args.arg1 = (uint64_t)(uintptr_t)&g_ymz_spu_echo;
		args.arg2 = (uint64_t)(uintptr_t)&g_ymz_spu_setup;
		rc = sysSpuThreadInitialize(&thread, group, 0, &image, &ta, &args);
		if (rc) { shutdown(); return false; }

		release_fence();
		rc = sysSpuThreadGroupStart(group);
		if (rc) { shutdown(); return false; }
		started = true;
#else
		int rc = sys_spu_image_import(&image, (void *)ymz770_spu_image, SYS_SPU_IMAGE_DIRECT);
		if (rc) { shutdown(); return false; }
		image_ok = true;

		sys_spu_thread_group_attribute_t ga;
		sys_spu_thread_group_attribute_initialize(ga);
		sys_spu_thread_group_attribute_name(ga, "ymz770-spu");
		rc = sys_spu_thread_group_create(&group, 1, 100, &ga);
		if (rc) { shutdown(); return false; }
		group_ok = true;

		sys_spu_thread_attribute_t ta;
		sys_spu_thread_attribute_initialize(ta);
		sys_spu_thread_attribute_name(ta, "ymz770-spu-0");
		sys_spu_thread_argument_t args;
		sys_spu_thread_argument_initialize(args);
		args.arg1 = (uint64_t)(uintptr_t)&g_ymz_spu_bell;
		args.arg2 = (uint64_t)(uintptr_t)&g_ymz_spu_echo;
		args.arg3 = (uint64_t)(uintptr_t)&g_ymz_spu_setup;
		rc = sys_spu_thread_initialize(&thread, group, 0, &image, &ta, &args);
		if (rc) { shutdown(); return false; }

		release_fence();
		rc = sys_spu_thread_group_start(group);
		if (rc) { shutdown(); return false; }
		started = true;
#endif

		uint64_t t0 = ymz_sys_time_us();
		bool running = false;
		while (ymz_sys_time_us() - t0 < 2000000ULL) {
			if (g_ymz_spu_echo.state == YMZ_SPU_RUNNING) { running = true; break; }
			ymz_usleep(100);
		}
		acquire_fence();
		if (!running || g_ymz_spu_echo.status != 0u) {
			shutdown();
			return false;
		}
		ready = true;
		return true;
	}

	void enqueue_write(UINT8 reg, UINT8 data) {
		if (!ready) return;
		/* Prevent log ring overflow (drain if fewer than 16 slots remain) */
		if ((uint32_t)(write_head - cached_tail) >= (YMZ_LOG_CAP - 16u)) {
			if (!wait_inflight()) return;
			if ((uint32_t)(write_head - cached_tail) >= (YMZ_LOG_CAP - 16u)) {
				if (!exec_sync(YMZ_CMD_STEP, frame_src_pos)) return;
			}
		}
		bool need_sync = (chip_mode != 0u) ||
		                 (reg < 0x40u || (reg < 0x60u && (reg & 3u) == 3u) || reg >= 0x80u);
		uint32_t spos = 0u;
		if (need_sync) {
			spos = calc_src_pos();
			frame_src_pos = spos;
		}
		struct YmzLogEntry &e = g_ymz_spu_log.entries[write_head & YMZ_LOG_MASK];
		e.src_pos = spos;
		e.reg     = reg;
		e.data    = data;
		e.flags   = need_sync ? YMZ_LOG_FLAG_SYNC_BEFORE : 0u;
		e.pad     = 0u;
		++write_head;
	}

	UINT8 sync_read_ymz774(UINT8 cur_reg) {
		if (!ready) return 0;
		uint32_t target = calc_src_pos();
		frame_src_pos = target;
		if (inflight || write_head != cached_tail || target > g_ymz_spu_echo.cur_src_pos) {
			if (!exec_sync(YMZ_CMD_SYNC_READ, target)) return 0;
		}
		uint32_t mask = g_ymz_spu_echo.playing_mask;
		return (UINT8)((cur_reg == 0xe3u) ? ((mask >> 8) & 0xffu) : (mask & 0xffu));
	}

	bool render_frame(INT16 *output, INT32 samples_len) {
		if (!ready || samples_len <= 0) return false;
		if (samples_len > (INT32)YMZ_PCM_SLOT_MAX_FRAMES)
			samples_len = (INT32)YMZ_PCM_SLOT_MAX_FRAMES;

		uint32_t fl = framelen_for(samples_len);
		uint32_t fid = ++frame_id;
		size_t copy_bytes = (size_t)samples_len * 4u;

#if YMZ770_SPU_ASYNC_FRAME
		/* 1-frame overlapped pipeline: consume previous frame's completed PCM, then kick current frame */
		if (frame_inflight) {
			if (!wait_inflight()) return false;
			uint32_t avail_samples = (inflight_samples > 0u && inflight_samples <= (uint32_t)samples_len)
				? inflight_samples : (uint32_t)samples_len;
			size_t avail_bytes = (size_t)avail_samples * 4u;
			memcpy(output, g_ymz_spu_pcm.slots[inflight_slot].lr, avail_bytes);
			if (avail_bytes < copy_bytes) {
				memset((uint8_t *)output + avail_bytes, 0, copy_bytes - avail_bytes);
			}
		} else {
			if (!wait_inflight()) return false;
			memset(output, 0, copy_bytes);
		}
		uint32_t slot = cur_slot;
		cur_slot = (cur_slot + 1u) & YMZ_PCM_SLOT_MASK;
		inflight_slot = slot;
		inflight_samples = (uint32_t)samples_len;
		frame_inflight = true;
		frame_src_pos = 0u;
		kick_cmd(YMZ_CMD_RENDER_FRAME, fl, fl, (uint32_t)samples_len, slot, fid);
		return true;
#else
		/* Synchronous 0-frame-latency mode */
		uint32_t slot = cur_slot;
		cur_slot = (cur_slot + 1u) & YMZ_PCM_SLOT_MASK;
		frame_src_pos = 0u;
		if (!exec_sync(YMZ_CMD_RENDER_FRAME, fl, fl, (uint32_t)samples_len, slot))
			return false;
#if YMZ770_SPU_SHADOW_CHECK
		const INT16 *spu_lr = g_ymz_spu_pcm.slots[slot].lr;
		for (INT32 i = 0; i < samples_len * 2; ++i) {
			int32_t d = (int32_t)output[i] - (int32_t)spu_lr[i];
			if (d < 0) d = -d;
			if (d > shadow_max_diff) shadow_max_diff = d;
		}
		++shadow_frames;
#else
		memcpy(output, g_ymz_spu_pcm.slots[slot].lr, copy_bytes);
#endif
		return true;
#endif
	}

	void reset() {
		if (!ready) return;
		frame_src_pos = 0u;
		frame_inflight = false;
		(void)exec_sync(YMZ_CMD_RESET, 0u);
	}
};

static YmzSpuRuntime g_ymz_spu;

#endif /* FBNEO_SND_YMZ770_SPU_PPU_H */
