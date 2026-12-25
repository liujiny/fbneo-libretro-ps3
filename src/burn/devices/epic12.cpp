/* ported from mame 0.155 */
/*
Copyright (c) 1997-2015 Nicola Salmoria and the MAME team
Redistributions may not be sold, nor may they be used in a commercial product or activity.
*/
/* emulation of Altera Cyclone EPIC12 FPGA programmed as a blitter */
/* code by David Haywood, Luca Elia, MetalliC */

#include "burnint.h"
#include "tiles_generic.h"
#include "sh4_intf.h"
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
#include "epic12_ppu_worker.h"
#include "epic12_command_snapshot.h"
#ifndef EPIC12_COMMAND_SNAPSHOT_WORDS
#define EPIC12_COMMAND_SNAPSHOT_WORDS 131072
#endif
static UINT16 epic12_commands[EPIC12_COMMAND_SNAPSHOT_WORDS] __attribute__((aligned(128)));
static UINT32 epic12_command_mask;
#define EPIC12_READ_MASK epic12_command_mask
unsigned epic12_worker_jobs() { return thready.submitted; }
unsigned epic12_worker_sync_jobs() { return thready.synchronous; }
void epic12_drain_worker() { thready.notify_wait(); }
#else
#include "thready.h"
#define EPIC12_READ_MASK m_main_rammask
#endif
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
#include "epic12_spu_gate.h"
#endif
#include "rectangle.h"
#include <math.h> // floor()
#if defined(__PS3__) && defined(EPIC12_PRESENT_VMX) && EPIC12_PRESENT_VMX
#include "epic12_present_vmx.h"
#endif
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
#include "epic12_overlap_profile.h"
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
#include "epic12_draw_profile.h"
#endif
#ifdef __PS3__
#include "ps3_memory_pool.h"
#include <sys/memory.h>
#include <fcntl.h>
#include <unistd.h>
#if defined(__PSL1GHT__)
#include <ppu-lv2.h>
#include <lv2/syscalls.h>
#endif
struct Epic12UserMemInfo {
	uint32_t total_user_memory;
	uint32_t available_user_memory;
};
static inline int epic12_get_user_memory_size(Epic12UserMemInfo *out)
{
#if defined(__PSL1GHT__)
	lv2syscall1(SYSCALL_MEMORY_GET_USER_MEMORY_SIZE, (u64)(uintptr_t)out);
	return_to_user_prog(s32);
#else
	sys_memory_info_t mi;
	int rc = sys_memory_get_user_memory_size(&mi);
	if (rc == 0) {
		out->total_user_memory     = (uint32_t)mi.total_user_memory;
		out->available_user_memory = (uint32_t)mi.available_user_memory;
	}
	return rc;
#endif
}
#endif

#if defined(EPIC12_SPU_STARTUP_PROBE) && EPIC12_SPU_STARTUP_PROBE
#include "epic12_spu_probe_ppu.h"
#endif

static const int EP1C_VRAM_CLK_NANOSEC = 13;
static const int EP1C_SRAM_CLK_NANOSEC = 20;
static const int EP1C_VRAM_H_LINE_PERIOD_NANOSEC = 63600;
static const int EP1C_VRAM_H_LINE_DURATION_NANOSEC = 2160;
static const int EP1C_FRAME_DURATION_NANOSEC = 16666666;
static const int EP1C_DRAW_OPERATION_SIZE_BYTES = 20;
static const int EP1C_CLIP_OPERATION_SIZE_BYTES = 2;

// When looking at VRAM viewer in Special mode in Muchi Muchi Pork, draws 32 pixels outside of
// the "clip area" is visible. This is likely why the frame buffers will have at least a 32 pixel offset
// from the VRAM borders or other buffers in all games.
static int EP1C_CLIP_MARGIN = 32;
// note: configurable via dipsetting  -dink may 2023

// Number of bytes that are read each time Blitter fetches operations from SRAM.
static const int OPERATION_CHUNK_SIZE_BYTES = 64;

// Approximate time it takes to fetch a chunk of operations.
// This is composed of the time that the Blitter holds the Bus Request (BREQ) signal
// of the SH-3, as well as the overhead between requests.
static const int OPERATION_READ_CHUNK_INTERVAL_NS = 700;

static UINT64 m_blit_delay_ns = 0;
static UINT16 m_blit_idle_op_bytes = 0;

static void idle_blitter(UINT8 operation_size_bytes)
{
	m_blit_idle_op_bytes += operation_size_bytes;
	if (m_blit_idle_op_bytes >= OPERATION_CHUNK_SIZE_BYTES)
	{
		m_blit_idle_op_bytes -= OPERATION_CHUNK_SIZE_BYTES;
		m_blit_delay_ns += OPERATION_READ_CHUNK_INTERVAL_NS;
	}
}

static UINT16* m_ram16;
static UINT16* m_ram16_copy;
static UINT32 m_gfx_addr;
static UINT32 m_gfx_addr_shadowcopy;
static UINT32 m_gfx_scroll_x, m_gfx_scroll_y;
static UINT32 m_gfx_clip_x, m_gfx_clip_y;
static UINT32 m_gfx_clip_x_shadowcopy, m_gfx_clip_y_shadowcopy;

static int m_gfx_size;
static UINT32 *m_bitmaps;
static rectangle m_clip;

#ifdef __PS3__
#define EPIC12_SLAB_LINES 32
#define EPIC12_TOTAL_LINES 4096
#define EPIC12_LINE_WIDTH 8192
#define EPIC12_SLAB_COUNT (EPIC12_TOTAL_LINES / EPIC12_SLAB_LINES)

static UINT16 *epic12_slabs[EPIC12_SLAB_COUNT];
static UINT16 *epic12_row_ptrs[EPIC12_TOTAL_LINES];
#if defined(EPIC12_CACHE_SPU_ROWS)
static unsigned epic12_row_generation;
#endif

static UINT16 *epic12_zero_row = NULL;
/* Slabs [tail_first, tail_first+tail_count) share one contiguous block. */
static UINT16 *epic12_slab_tail;
static UINT32 epic12_slab_tail_first, epic12_slab_tail_count;
static UINT16 *epic12_scratch_slab = NULL;

/* Unallocated VRAM rows must read as zeros. Returning the NULL entry from the
 * row table (as this used to) makes every blit that samples an untouched part of
 * VRAM read from address zero, which shows up as missing tiles and corruption. */
static UINT16 epic12_zero_line[EPIC12_LINE_WIDTH];

/* VRAM stores the hardware's native 1:5:5:5 word: bit 15 alpha, 5:5:5 colour.
 * Keeping it 16 bits halves VRAM to 64 MiB, which is what lets all 4096 lines
 * exist on a 213 MiB console. */
static inline UINT32 epic12_in16_to_argb(UINT16 v)
{
	return ((UINT32)(v & 0x8000) << 14) | ((UINT32)(v & 0x7c00) << 9) |
	       ((UINT32)(v & 0x03e0) << 6)  | ((UINT32)(v & 0x001f) << 3);
}
static inline UINT16 epic12_argb_to_in16(UINT32 p)
{
	return (UINT16)(((p >> 14) & 0x8000) | ((p >> 9) & 0x7c00) |
	                ((p >> 6) & 0x03e0)  | ((p >> 3) & 0x001f));
}

static inline UINT16* epic12_get_read_row(UINT32 y)
{
	UINT16 *row = epic12_row_ptrs[y & (EPIC12_TOTAL_LINES - 1)];
	if (!row) {
		if (!epic12_zero_row) epic12_zero_row = epic12_zero_line;
		return epic12_zero_row;
	}
	return row;
}

static inline UINT16* epic12_get_write_row(UINT32 y)
{
	y &= (EPIC12_TOTAL_LINES - 1);
	UINT32 slab_idx = y / EPIC12_SLAB_LINES;
	if (!epic12_slabs[slab_idx]) {
		Epic12UserMemInfo mi;
		if (epic12_get_user_memory_size(&mi) == 0 && mi.available_user_memory < 1024u * 1024u) {
#if defined(EPIC12_DIAGNOSTIC_SLAB_DENIAL)
            static bool reported[EPIC12_SLAB_COUNT];
            if (!reported[slab_idx]) {
                reported[slab_idx] = true;
                ps3_mem_diag_print("[EPIC12] denied slab=%u row=%u available=%u\n",
                    slab_idx, y, mi.available_user_memory);
            }
#endif
			return NULL;
		}
		ps3_mem_diag_set_next_label("epic12_vram");
		epic12_slabs[slab_idx] = (UINT16*)BurnMalloc(EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
		ps3_mem_diag_print("[EPIC12] alloc slab %u line %u ptr=%p\n", slab_idx, y, epic12_slabs[slab_idx]);
		if (!epic12_slabs[slab_idx]) {
			return NULL;
		}
		memset(epic12_slabs[slab_idx], 0, EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
#if defined(EPIC12_CACHE_SPU_ROWS)
        ++epic12_row_generation;
#endif
		UINT32 base = slab_idx * EPIC12_SLAB_LINES;
		for (UINT32 r = 0; r < EPIC12_SLAB_LINES; r++) {
			epic12_row_ptrs[base + r] = epic12_slabs[slab_idx] + (r * EPIC12_LINE_WIDTH);
		}
	}
	return epic12_row_ptrs[y];
}
#endif

static UINT64 epic12_device_blit_delay;
static int m_blitter_busy;
static unsigned g_epic12_blitter_commands = 0;

static int m_main_ramsize; // type D has double the main ram
static int m_main_rammask;

static int m_delay_method;
static int m_delay_scale;
static int m_burn_cycles;

static INT32 sleep_on_busy = 1;

static UINT8 epic12_device_colrtable[0x20][0x40];
static UINT8 epic12_device_colrtable_rev[0x20][0x40];
static UINT8 epic12_device_colrtable_add[0x20][0x20];

static UINT16 *pal16 = NULL; // palette lut for 16bpp video emulation

#include "epic12.h"

struct _clr_t
{
	UINT8 b,g,r,t;
};

typedef struct _clr_t clr_t;

union colour_t
{
	clr_t trgb;
	UINT32 u32;
};

typedef const void (*epic12_device_blitfunction)(
						const rectangle *,
						UINT32 *, /* gfx */
						int , /* src_x */
						int , /* src_y */
						const int , /* dst_x_start */
						const int , /* dst_y_start */
						int , /* dimx */
						int , /* dimy */
						const int , /* flipy */
						const UINT8 , /* s_alpha */
						const UINT8 , /* d_alpha */
						//int , /* tint */
						const clr_t * );

#define BLIT_PARAMS const rectangle *clip, UINT32 *gfx, int src_x, int src_y, const int dst_x_start, const int dst_y_start, int dimx, int dimy, const int flipy, const UINT8 s_alpha, const UINT8 d_alpha, const clr_t *tint_clr

	static inline void pen_to_clr(UINT32 pen, clr_t *clr)
	{
	// --t- ---- rrrr r--- gggg g--- bbbb b---  format
		clr->r = (pen >> (16+3));// & 0x1f;
		clr->g = (pen >>  (8+3));// & 0x1f;
		clr->b = (pen >>   3);// & 0x1f;

	// --t- ---- ---r rrrr ---g gggg ---b bbbb  format
	//  clr->r = (pen >> 16) & 0x1f;
	//  clr->g = (pen >> 8) & 0x1f;
	//  clr->b = (pen >> 0) & 0x1f;

	}


	// convert separate r,g,b biases (0..80..ff) to clr_t (-1f..0..1f)
	static inline void tint_to_clr(UINT8 r, UINT8 g, UINT8 b, clr_t *clr)
	{
		clr->r  =   r>>2;
		clr->g  =   g>>2;
		clr->b  =   b>>2;
	}

	// clr_t to r5g5b5
	static inline UINT32 clr_to_pen(const clr_t *clr)
	{
	// --t- ---- rrrr r--- gggg g--- bbbb b---  format
		return (clr->r << (16+3)) | (clr->g << (8+3)) | (clr->b << 3);

	// --t- ---- ---r rrrr ---g gggg ---b bbbb  format
	//  return (clr->r << (16)) | (clr->g << (8)) | (clr->b);
	}


	static inline void clr_add_with_clr_mul_fixed(clr_t *clr, const clr_t *clr0, const UINT8 mulfixed_val, const clr_t *mulfixed_clr0)
	{
		clr->r = epic12_device_colrtable_add[clr0->r][epic12_device_colrtable[(mulfixed_clr0->r)][mulfixed_val]];
		clr->g = epic12_device_colrtable_add[clr0->g][epic12_device_colrtable[(mulfixed_clr0->g)][mulfixed_val]];
		clr->b = epic12_device_colrtable_add[clr0->b][epic12_device_colrtable[(mulfixed_clr0->b)][mulfixed_val]];
	}

	static inline  void clr_add_with_clr_mul_3param(clr_t *clr, const clr_t *clr0, const clr_t *clr1, const clr_t *clr2)
	{
		clr->r = epic12_device_colrtable_add[clr0->r][epic12_device_colrtable[(clr2->r)][(clr1->r)]];
		clr->g = epic12_device_colrtable_add[clr0->g][epic12_device_colrtable[(clr2->g)][(clr1->g)]];
		clr->b = epic12_device_colrtable_add[clr0->b][epic12_device_colrtable[(clr2->b)][(clr1->b)]];
	}

	static inline  void clr_add_with_clr_square(clr_t *clr, const clr_t *clr0, const clr_t *clr1)
	{
		clr->r = epic12_device_colrtable_add[clr0->r][epic12_device_colrtable[(clr1->r)][(clr1->r)]];
		clr->g = epic12_device_colrtable_add[clr0->r][epic12_device_colrtable[(clr1->g)][(clr1->g)]];
		clr->b = epic12_device_colrtable_add[clr0->r][epic12_device_colrtable[(clr1->b)][(clr1->b)]];
	}

	static inline  void clr_add_with_clr_mul_fixed_rev(clr_t *clr, const clr_t *clr0, const UINT8 val, const clr_t *clr1)
	{
		clr->r =  epic12_device_colrtable_add[clr0->r][epic12_device_colrtable_rev[val][(clr1->r)]];
		clr->g =  epic12_device_colrtable_add[clr0->g][epic12_device_colrtable_rev[val][(clr1->g)]];
		clr->b =  epic12_device_colrtable_add[clr0->b][epic12_device_colrtable_rev[val][(clr1->b)]];
	}

	static inline  void clr_add_with_clr_mul_rev_3param(clr_t *clr, const clr_t *clr0, const clr_t *clr1, const clr_t *clr2)
	{
		clr->r =  epic12_device_colrtable_add[clr0->r][epic12_device_colrtable_rev[(clr2->r)][(clr1->r)]];
		clr->g =  epic12_device_colrtable_add[clr0->g][epic12_device_colrtable_rev[(clr2->g)][(clr1->g)]];
		clr->b =  epic12_device_colrtable_add[clr0->b][epic12_device_colrtable_rev[(clr2->b)][(clr1->b)]];
	}

	static inline  void clr_add_with_clr_mul_rev_square(clr_t *clr, const clr_t *clr0, const clr_t *clr1)
	{
		clr->r =  epic12_device_colrtable_add[clr0->r][epic12_device_colrtable_rev[(clr1->r)][(clr1->r)]];
		clr->g =  epic12_device_colrtable_add[clr0->g][epic12_device_colrtable_rev[(clr1->g)][(clr1->g)]];
		clr->b =  epic12_device_colrtable_add[clr0->b][epic12_device_colrtable_rev[(clr1->b)][(clr1->b)]];
	}


	static inline  void clr_add(clr_t *clr, const clr_t *clr0, const clr_t *clr1)
	{
	/*
	    clr->r = clr0->r + clr1->r;
	    clr->g = clr0->g + clr1->g;
	    clr->b = clr0->b + clr1->b;
	*/
		// use pre-clamped lookup table
		clr->r =  epic12_device_colrtable_add[clr0->r][clr1->r];
		clr->g =  epic12_device_colrtable_add[clr0->g][clr1->g];
		clr->b =  epic12_device_colrtable_add[clr0->b][clr1->b];

	}


	static inline void clr_mul(clr_t *clr0, const clr_t *clr1)
	{
		clr0->r = epic12_device_colrtable[(clr0->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable[(clr0->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable[(clr0->b)][(clr1->b)];
	}

	static inline void clr_square(clr_t *clr0, const clr_t *clr1)
	{
		clr0->r = epic12_device_colrtable[(clr1->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable[(clr1->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable[(clr1->b)][(clr1->b)];
	}

	static inline void clr_mul_3param(clr_t *clr0, const clr_t *clr1, const clr_t *clr2)
	{
		clr0->r = epic12_device_colrtable[(clr2->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable[(clr2->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable[(clr2->b)][(clr1->b)];
	}

	static inline void clr_mul_rev(clr_t *clr0, const clr_t *clr1)
	{
		clr0->r = epic12_device_colrtable_rev[(clr0->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable_rev[(clr0->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable_rev[(clr0->b)][(clr1->b)];
	}

	static inline void clr_mul_rev_square(clr_t *clr0, const clr_t *clr1)
	{
		clr0->r = epic12_device_colrtable_rev[(clr1->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable_rev[(clr1->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable_rev[(clr1->b)][(clr1->b)];
	}


	static inline void clr_mul_rev_3param(clr_t *clr0, const clr_t *clr1, const clr_t *clr2)
	{
		clr0->r = epic12_device_colrtable_rev[(clr2->r)][(clr1->r)];
		clr0->g = epic12_device_colrtable_rev[(clr2->g)][(clr1->g)];
		clr0->b = epic12_device_colrtable_rev[(clr2->b)][(clr1->b)];
	}

	static inline void clr_mul_fixed(clr_t *clr, const UINT8 val, const clr_t *clr0)
	{
		clr->r = epic12_device_colrtable[val][(clr0->r)];
		clr->g = epic12_device_colrtable[val][(clr0->g)];
		clr->b = epic12_device_colrtable[val][(clr0->b)];
	}

	static inline void clr_mul_fixed_rev(clr_t *clr, const UINT8 val, const clr_t *clr0)
	{
		clr->r = epic12_device_colrtable_rev[val][(clr0->r)];
		clr->g = epic12_device_colrtable_rev[val][(clr0->g)];
		clr->b = epic12_device_colrtable_rev[val][(clr0->b)];
	}

	static inline void clr_copy(clr_t *clr, const clr_t *clr0)
	{
		clr->r = clr0->r;
		clr->g = clr0->g;
		clr->b = clr0->b;
	}



	// (1|s|d) * s_factor * s + (1|s|d) * d_factor * d
	// 0: +alpha
	// 1: +source
	// 2: +dest
	// 3: *
	// 4: -alpha
	// 5: -source
	// 6: -dest
	// 7: *

#include "epic12_blit0.inc"
#include "epic12_blit1.inc"
#include "epic12_blit2.inc"
#include "epic12_blit3.inc"
#include "epic12_blit4.inc"
#include "epic12_blit5.inc"
#include "epic12_blit6.inc"
#include "epic12_blit7.inc"
#include "epic12_blit8.inc"

#if defined(__PS3__) && defined(EPIC12_FIXED_FAST) && EPIC12_FIXED_FAST
#include "epic12_fixed_ps3.h"
#endif

#ifdef __PS3__
#include "epic12_gpu.h"
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
#include "epic12_spu_batch_ppu.h"
#endif
#endif

static UINT8 *dips; // pointer to cv1k's dips

static void blitter_delay_callback(int)
{
	m_blitter_busy = 0;
	//bprintf(0, _T("cyc @ blitdelay callback: %d\n"), Sh3TotalCycles());
}

static void gfx_exec(); // forward

#ifdef __PS3__
static inline unsigned long long epic12_tb_now(void)
{
	unsigned long long v;
	__asm__ __volatile__("mftb %0" : "=r"(v));
	return v;
}
#endif
unsigned long long epic12_blit_pixels; /* destination pixels submitted to the blitter */
static inline void epic12_count_draw(int dimx, int dimy)
{
	if (dimx > 0 && dimy > 0)
		epic12_blit_pixels += (unsigned long long)dimx * (unsigned long long)dimy;
}
static unsigned long long epic12_blit_ticks;
#if defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE
int epic12_present_profile_active;
unsigned long long epic12_present_profile[20];
#endif
unsigned long long epic12_blit_skipped, epic12_blit_calls;
unsigned long long epic12_GetBlitTicks(void) { return epic12_blit_ticks; }

extern "C" void epic12_spu_get_telemetry(unsigned long long *blit_ticks,
                                         unsigned long long *spu_wait_ticks,
                                         unsigned *batches,
                                         unsigned *multi_batches,
                                         unsigned *segs_single,
                                         unsigned *fallbacks)
{
	if (blit_ticks) *blit_ticks = epic12_blit_ticks;
#if defined(__PS3__) && defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
	if (spu_wait_ticks) *spu_wait_ticks = e12_runtime.spu_wait_tb;
	if (batches)        *batches        = e12_runtime.batches;
	if (multi_batches)  *multi_batches  = e12_runtime.multi_batches;
#if EPIC12_SPU_MULTI_WORKERS > 1
	if (segs_single)    *segs_single    = (unsigned)e12_segs_single;
#else
	if (segs_single)    *segs_single    = 0u;
#endif
	if (fallbacks)      *fallbacks      = e12_runtime.fallbacks;
#else
	if (spu_wait_ticks) *spu_wait_ticks = 0ULL;
	if (batches)        *batches        = 0u;
	if (multi_batches)  *multi_batches  = 0u;
	if (segs_single)    *segs_single    = 0u;
	if (fallbacks)      *fallbacks      = 0u;
#endif
}

extern "C" void epic12_spu_get_detail(struct Epic12SpuDetail *out)
{
	if (!out) return;
	memset(out, 0, sizeof(*out));
#if defined(__PS3__) && defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
	memcpy(out->flush_reason, e12_runtime.flush_reason, sizeof(out->flush_reason));
	out->skip_small   = e12_runtime.skip_small;
	out->skip_overlap = e12_runtime.skip_overlap;
#if EPIC12_SPU_MULTI_WORKERS > 1
	out->raw_splits        = e12_plan_stats.raw_splits;
	out->war_splits        = e12_plan_stats.war_splits;
	out->id_y_saved        = e12_plan_stats.id_y_saved;
	out->coalesced_singles = e12_plan_stats.coalesced_singles;
#endif
	memcpy(out->fb_cause, e12_runtime.fb_cause, sizeof(out->fb_cause));
	memcpy(out->fb_blend_mode, e12_runtime.fb_blend_mode, sizeof(out->fb_blend_mode));
#endif
}

static inline void epic12_wait_for_job(unsigned reason)
{
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
	epic12_overlap_barrier(reason, epic12_tb_now());
#else
	(void)reason;
#endif
	thready.notify_wait();
}

static int epic12_skip_blit = -1;
static void run_blitter_cb()
{
	epic12_device_blit_delay = 0;
	if (epic12_skip_blit < 0) {
		int fd = open("/dev_hdd0/tmp/fbneo-skip-blit", O_RDONLY);
		epic12_skip_blit = (fd >= 0) ? 1 : 0;
		if (fd >= 0) close(fd);
	}
	if (epic12_skip_blit) { epic12_blit_skipped++; return; }
#ifdef __PS3__
	{
		const unsigned long long t0 = epic12_tb_now();
#if EPIC12_SPU_PROFILE
        {E12ProfileScope gfx_scope(0);gfx_exec();}
#else
		gfx_exec();
#endif
		++epic12_blit_calls;
		const unsigned long long t1=epic12_tb_now();
		epic12_blit_ticks += t1 - t0;
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
		epic12_overlap_job(t0,t1);
#endif
	}
#else
	gfx_exec();
#endif
}

void epic12_exit()
{
	thready.exit();
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
    e12_runtime.finish();
#if EPIC12_SPU_PROFILE
    e12_profile_dump();
#endif
#endif
#ifdef __PS3__
	epic12_gpu_exit();
#endif

#ifdef __PS3__
	if (epic12_slab_tail) {
		for (UINT32 k = 0; k < epic12_slab_tail_count; k++)
			epic12_slabs[epic12_slab_tail_first + k] = NULL;
		BurnFree(epic12_slab_tail);
		epic12_slab_tail = NULL;
	}
	for (UINT32 i = 0; i < EPIC12_SLAB_COUNT; i++) {
		if (epic12_slabs[i]) {
			BurnFree(epic12_slabs[i]);
			epic12_slabs[i] = NULL;
		}
	}
	if (epic12_scratch_slab) {
		BurnFree(epic12_scratch_slab);
		epic12_scratch_slab = NULL;
	}
	if (epic12_zero_row) {
		BurnFree(epic12_zero_row);
		epic12_zero_row = NULL;
	}
	m_bitmaps = NULL;
#else
	BurnFree(m_bitmaps);
#endif
#ifndef __PS3__
	BurnFree(m_ram16_copy);
#endif

	if (pal16) {
		BurnFree(pal16);
		pal16 = NULL;
	}
}

void epic12_init(INT32 ram_size, UINT16 *ram, UINT8 *dippy)
{
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
#if !defined(EPIC12_DIAGNOSTIC_PPU_ONLY)
    e12_runtime.init();
#endif
#endif
#if defined(EPIC12_SPU_STARTUP_PROBE) && EPIC12_SPU_STARTUP_PROBE
    epic12_spu_startup_probe();
#endif
	m_main_ramsize = ram_size;
	m_main_rammask = ram_size - 1;

	m_ram16 = ram;

#ifdef __PS3__
	ps3_mem_diag_set_next_label("epic12_ram16");
#endif
#ifdef __PS3__
	/* Synchronous fallback reads main RAM. The optional native worker uses a
	 * bounded immutable command snapshot instead of a full 16 MiB shadow. */
	m_ram16_copy = m_ram16;
#if defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
	epic12_command_mask = m_main_rammask;
#endif
#else
	m_ram16_copy = (UINT16*)BurnMalloc(ram_size);
#endif

	dips = dippy;

#ifdef __PS3__
	Epic12UserMemInfo mi_before = {0, 0};
	{
		if (epic12_get_user_memory_size(&mi_before) == 0)
			ps3_mem_diag_print("[EPIC12] init total_user=%u available_user=%u",
				(unsigned)mi_before.total_user_memory, (unsigned)mi_before.available_user_memory);
	}
	if (!epic12_zero_row) {
		epic12_zero_row = (UINT16*)BurnMalloc(EPIC12_LINE_WIDTH * sizeof(UINT16));
		if (epic12_zero_row) memset(epic12_zero_row, 0, EPIC12_LINE_WIDTH * sizeof(UINT16));
	}
	memset(epic12_slabs, 0, sizeof(epic12_slabs));
	for (UINT32 i = 0; i < EPIC12_TOTAL_LINES; i++) {
		epic12_row_ptrs[i] = epic12_zero_row ? epic12_zero_row : (UINT16*)m_ram16;
	}
#if defined(EPIC12_CACHE_SPU_ROWS)
    ++epic12_row_generation;
#endif
	/* Allocate the VRAM slabs now, while the game has not yet taken the memory.
	 * Lazy allocation during play always failed: by the first blit the process is
	 * down to a few megabytes, so every write was dropped and the screen stayed
	 * blank. Reserve as much as fits while keeping a working margin. */
	{
		UINT32 i;
		UINT32 reserved = 0;
		ps3_mem_diag_set_next_label("epic12_scratch");
		epic12_scratch_slab = (UINT16*)BurnMalloc(EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
		if (epic12_scratch_slab)
			memset(epic12_scratch_slab, 0, EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
		UINT32 slab_limit = EPIC12_SLAB_COUNT;
		{
			/* Cache-behaviour experiment: a tiny VRAM breaks the picture but keeps
			 * the instruction count identical, so a frame-time change isolates
			 * guest memory locality. */
			int fd = open("/dev_hdd0/tmp/fbneo-vram-small", O_RDONLY);
			if (fd >= 0) { close(fd); slab_limit = 8; }
		}
		/* Cap pre-allocated VRAM slabs to 112 slabs (3,584 lines out of 4,096).
		 * Cave CV1000 visible lines are 0-448; 112 slabs provides massive offscreen
		 * staging headroom while reserving 8 MB of user memory for RetroArch frontend
		 * and expanding the RSX starvation safety margin from 80 KB to > 4,000 KB. */
        unsigned reserve_bytes = 12u * 1024u * 1024u;
        const char *game = BurnDrvGetTextA(DRV_NAME);
        const bool full_vram = game && (strcmp(game, "mmpork") == 0 || strcmp(game, "ddpdfk") == 0 || strncmp(game, "ddpdfk", 6) == 0 || strcmp(game, "ibara") == 0 || strcmp(game, "ibarao") == 0);
        if (full_vram)
            reserve_bytes = 8u * 1024u * 1024u;
        else
            if (slab_limit > 112) slab_limit = 112;
		for (i = 0; i < slab_limit; i++) {
			Epic12UserMemInfo mi;
			if (epic12_get_user_memory_size(&mi) != 0) break;
			if (mi.available_user_memory < reserve_bytes) break;
			ps3_mem_diag_set_next_label("epic12_vram");
			epic12_slabs[i] = (UINT16*)BurnMalloc(EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
			if (!epic12_slabs[i]) break;
			memset(epic12_slabs[i], 0, EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
			{
				UINT32 base = i * EPIC12_SLAB_LINES, r;
				for (r = 0; r < EPIC12_SLAB_LINES; r++)
					epic12_row_ptrs[base + r] = epic12_slabs[i] + (r * EPIC12_LINE_WIDTH);
			}
			++reserved;
		}
		if (full_vram && slab_limit == EPIC12_SLAB_COUNT && reserved < slab_limit) {
            const size_t slab_bytes = (size_t)EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16);
            const UINT32 missing = slab_limit - reserved;
            const bool reuse_scratch = slab_limit == EPIC12_SLAB_COUNT && epic12_scratch_slab;
            const UINT32 tail_count = missing - (reuse_scratch ? 1u : 0u);
            Epic12UserMemInfo mi_tail;
            const bool tail_headroom_ok = (epic12_get_user_memory_size(&mi_tail) == 0) &&
                (mi_tail.available_user_memory >= reserve_bytes + (size_t)slab_bytes * tail_count);
            UINT16 *tail = (tail_count && tail_headroom_ok) ? (UINT16*)BurnMalloc(slab_bytes * tail_count) : NULL;
            if (!tail_count || tail) {
                if (tail) memset(tail, 0, slab_bytes * tail_count);
                const UINT32 tail_first = reserved + (reuse_scratch ? 1u : 0u);
                for (UINT32 index = reserved; index < slab_limit; ++index) {
                    UINT16 *slab = index < tail_first ? epic12_scratch_slab :
                        tail + (index - tail_first) * (EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH);
                    epic12_slabs[index] = slab;
                    for (UINT32 row = 0; row < EPIC12_SLAB_LINES; ++row)
                        epic12_row_ptrs[index * EPIC12_SLAB_LINES + row] = slab + row * EPIC12_LINE_WIDTH;
                }
                if (reuse_scratch) epic12_scratch_slab = NULL;
                epic12_slab_tail = tail;
                epic12_slab_tail_first = tail_first;
                epic12_slab_tail_count = tail_count;
                reserved = slab_limit;
                ps3_mem_diag_print("[EPIC12] tail reuse=%u bytes=%u slabs=%u\n",
                    (unsigned)reuse_scratch, (unsigned)(slab_bytes * tail_count), (unsigned)tail_count);
            } else {
                ps3_mem_diag_print("[EPIC12] tail reuse allocation failed: slabs=%u\n", (unsigned)tail_count);
            }
        }
		ps3_mem_diag_print("[EPIC12] reserved %u of %u VRAM slabs at init\n", reserved, (unsigned)EPIC12_SLAB_COUNT);
		{
			Epic12UserMemInfo mi_after = {0, 0};
			epic12_get_user_memory_size(&mi_after);
			int fd = open("/dev_hdd0/tmp/cv1k_epic12_init.log", O_WRONLY | O_CREAT | O_TRUNC, 0666);
			if (fd >= 0) {
				char buf[256];
				int n = snprintf(buf, sizeof(buf),
					"EPIC12_INIT game=%s full_vram=%u total=%u avail_before=%u avail_after=%u reserved=%u/%u reserve_bytes=%u%s\n",
					game ? game : "?", (unsigned)full_vram,
					(unsigned)mi_before.total_user_memory,
					(unsigned)mi_before.available_user_memory,
					(unsigned)mi_after.available_user_memory,
					reserved, slab_limit, reserve_bytes,
					(reserved < slab_limit) ? " SLABS_LOW" : "");
				if (n > 0) { if (write(fd, buf, (size_t)n) < 0) {} }
				close(fd);
			}
		}
	}
	m_gfx_size = 0x2000 * 0x1000;
	m_bitmaps = (UINT32*)epic12_zero_row;
#else
	m_gfx_size = 0x2000 * 0x1000;
	m_bitmaps = (UINT32*)BurnMalloc (m_gfx_size * 4);
#endif

	m_clip.set(0, 0x2000-1, 0, 0x1000-1);

	m_delay_method = 0; // accurate
	m_delay_scale = 50;
	m_blitter_busy = 0;
	m_gfx_addr = 0;
	m_gfx_addr_shadowcopy = 0;
	m_gfx_scroll_x = 0;
	m_gfx_scroll_y = 0;
	m_gfx_clip_x = 0;
	m_gfx_clip_y = 0;
	m_gfx_clip_x_shadowcopy = 0;
	m_gfx_clip_y_shadowcopy = 0;
	epic12_device_blit_delay = 0;

	m_blit_delay_ns = 0;
	m_blit_idle_op_bytes = 0;

	epic12_set_blitter_clipping_margin(1);
	{
		int fd = open("/dev_hdd0/tmp/fbneo-no-busyburn", O_RDONLY);
		epic12_set_blitter_sleep_on_busy(fd < 0 ? 1 : 0);
		if (fd >= 0) close(fd);
	}

	m_blitter_busy = 0;
	sh4_clear_cave_blitter_delay_timer();

	thready.init(run_blitter_cb);

	sh4_set_cave_blitter_delay_func(blitter_delay_callback);
}

void epic12_set_blitterthreading(INT32 value)
{
	thready.set_threading(value);
}

void epic12_set_blitterdelay(INT32 delay, INT32 burn_cycles)
{
	m_delay_scale = delay;
	m_burn_cycles = burn_cycles;
}

void epic12_set_blitterdelay_method(INT32 delay_method) // 0 = accurate, !0 = ancient
{
	m_delay_method = delay_method;
}

void epic12_set_blitter_clipping_margin(INT32 c_margin_on) // ??? not sure.
{
	EP1C_CLIP_MARGIN = (c_margin_on) ? 32 : 0;
}

void epic12_set_blitter_sleep_on_busy(INT32 busysleep_on)
{
	sleep_on_busy = (busysleep_on) ? 1 : 0;
}

void epic12_reset()
{
	thready.notify_wait();
	// cache table to avoid divides in blit code, also pre-clamped
	int x,y;
	for (y=0;y<0x40;y++)
	{
		for (x=0;x<0x20;x++)
		{
			epic12_device_colrtable[x][y] = (x*y) / 0x1f;
			if (epic12_device_colrtable[x][y]>0x1f) epic12_device_colrtable[x][y] = 0x1f;

			epic12_device_colrtable_rev[x^0x1f][y] = (x*y) / 0x1f;
			if (epic12_device_colrtable_rev[x^0x1f][y]>0x1f) epic12_device_colrtable_rev[x^0x1f][y] = 0x1f;
		}
	}

	// preclamped add table
	for (y=0;y<0x20;y++)
	{
		for (x=0;x<0x20;x++)
		{
			epic12_device_colrtable_add[x][y] = (x+y);
			if (epic12_device_colrtable_add[x][y]>0x1f) epic12_device_colrtable_add[x][y] = 0x1f;
		}
	}
#if defined(__PS3__) && defined(EPIC12_FIXED_FAST) && EPIC12_FIXED_FAST
    epic12_fixed_init();
#endif

	m_blitter_busy = 0;
	m_gfx_addr = 0;
	m_gfx_addr_shadowcopy = 0;
	m_gfx_scroll_x = 0;
	m_gfx_scroll_y = 0;
	m_gfx_clip_x = 0;
	m_gfx_clip_y = 0;
	m_gfx_clip_x_shadowcopy = 0;
	m_gfx_clip_y_shadowcopy = 0;
	epic12_device_blit_delay = 0;
	m_blit_delay_ns = 0;
	m_blit_idle_op_bytes = 0;

	thready.notify_wait();
	m_blitter_busy = 0;
	sh4_clear_cave_blitter_delay_timer();
	thready.reset();
#ifdef __PS3__
	epic12_gpu_reset();
#endif
}

static inline UINT16 READ_NEXT_WORD(UINT32 *addr)
{
	const UINT16 data = m_ram16_copy[((*addr & EPIC12_READ_MASK) >> 1)];

	*addr += 2;

	return data;
}

static inline UINT16 COPY_NEXT_WORD(UINT32 *addr)
{
	const UINT16 data = m_ram16[((*addr & m_main_rammask) >> 1)];
	m_ram16_copy[((*addr & m_main_rammask) >> 1)] = data;

	*addr += 2;

	return data;
}

static void gfx_upload_shadow_copy(UINT32 *addr)
{
	COPY_NEXT_WORD(addr);
	COPY_NEXT_WORD(addr);
	COPY_NEXT_WORD(addr);
	COPY_NEXT_WORD(addr);
	COPY_NEXT_WORD(addr);
	COPY_NEXT_WORD(addr);

	const UINT32 dimx = (COPY_NEXT_WORD(addr) & 0x1fff) + 1;
	const UINT32 dimy = (COPY_NEXT_WORD(addr) & 0x0fff) + 1;

	if (m_ram16_copy == m_ram16) {
		*addr += dimx * dimy * 2;
	} else {
		for (UINT32 y = 0; y < dimy; y++)
		{
			for (UINT32 x = 0; x < dimx; x++)
			{
				COPY_NEXT_WORD(addr);
			}
		}
	}

	// Time spent on uploads is mostly due to Main RAM accesses.
	// The Blitter will send BREQ requests to the SH-3, to access Main RAM
	// and then write it to VRAM.
	// The number of bytes to read are the sum of a 16b fixed header and the pixel
	// data (2 byte per pixel). RAM accesses are 32bit, so divide by four for clocks.
	//
	// TODO: There's additional overhead to these request thats are not included. The BREQ
	// assertion also puts CPU into WAIT, if it needs uncached RAM accesses.
	int num_sram_clk = (16 + dimx * dimy * 2 ) / 4;
	m_blit_delay_ns += num_sram_clk * EP1C_SRAM_CLK_NANOSEC;
	m_blit_idle_op_bytes = 0;
}

static void gfx_upload(UINT32 *addr)
{
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
    epic12_spu_batch_flush(6);
#endif
#if EPIC12_SPU_PROFILE
    E12ProfileScope upload_scope(6);
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    Epic12DrawScope draw_scope(4098);
#endif
	UINT32 x,y, dst_p,dst_x_start,dst_y_start, dimx,dimy;
#ifdef __PS3__
	UINT16 *dst;
#else
	UINT32 *dst;
#endif

	// 0x20000000
	READ_NEXT_WORD(addr);
	READ_NEXT_WORD(addr);

	// 0x99999999
	READ_NEXT_WORD(addr);
	READ_NEXT_WORD(addr);

	dst_x_start = READ_NEXT_WORD(addr);
	dst_y_start = READ_NEXT_WORD(addr);

	dst_p = 0;
	dst_x_start &= 0x1fff;
	dst_y_start &= 0x0fff;

	const UINT32 raw_dimx = (READ_NEXT_WORD(addr) & 0x1fff) + 1;
	const UINT32 raw_dimy = (READ_NEXT_WORD(addr) & 0x0fff) + 1;
	dimx = raw_dimx;
	dimy = raw_dimy;

	if (dst_x_start + dimx > 8192) dimx = 8192 - dst_x_start;
	if (dst_y_start + dimy > 4096) dimy = 4096 - dst_y_start;
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    draw_scope.pixels=dimx*dimy;
#endif

#ifdef __PS3__
	epic12_gpu_cpu_write(dst_x_start, dst_y_start, dimx, dimy, EPIC12_GPU_FLUSH_CPU_UPLOAD);
#endif

	//bprintf(0, _T("GFX COPY: DST %02X,%02X,%03X DIM %02X,%03X\n"), dst_p,dst_x_start,dst_y_start, dimx,dimy);

#ifdef __PS3__
	{
		const UINT32 read_mask = (UINT32)EPIC12_READ_MASK;
		const UINT32 word_cap  = (read_mask >> 1) + 1u;
		const UINT32 word_mask = word_cap - 1u;
		const UINT32 row_bytes = raw_dimx * 2u;

		for (y = 0; y < dimy; y++)
		{
			dst = epic12_get_write_row(dst_y_start + y);
			if (!dst) {
				*addr += row_bytes;
				continue;
			}
			dst += dst_x_start;

			/* Fast row-level memcpy from immutable snapshot / main RAM directly into
			 * 1:5:5:5 VRAM row, splitting only when wrapping around the power-of-two mask. */
			UINT32 wpos = ((*addr & read_mask) >> 1);
			UINT32 rem = dimx;
			UINT16 *row_dst = dst;
			while (rem) {
				UINT32 avail = word_cap - wpos;
				UINT32 chunk = (rem < avail) ? rem : avail;
				memcpy(row_dst, m_ram16_copy + wpos, (size_t)chunk * sizeof(UINT16));
				row_dst += chunk;
				rem -= chunk;
				wpos = (wpos + chunk) & word_mask;
			}
			*addr += row_bytes;
		}
		if (dimy < raw_dimy) {
			*addr += (raw_dimy - dimy) * row_bytes;
		}
	}
#else
	for (y = 0; y < dimy; y++)
	{
		dst = m_bitmaps + (dst_y_start + y) * 0x2000;
		dst += dst_x_start;

		for (x = 0; x < dimx; x++)
		{
			UINT16 pendat = READ_NEXT_WORD(addr);
			*dst++ = pendat;
		}
		if (dimx < raw_dimx) {
			*addr += (raw_dimx - dimx) * 2u;
		}
	}
	if (dimy < raw_dimy) {
		*addr += (raw_dimy - dimy) * raw_dimx * 2u;
	}
#endif
	(void)x;
	(void)dst_p;
}

#define draw_params &m_clip, m_bitmaps,src_x,src_y, x,y, dimx,dimy, flipy, s_alpha, d_alpha, &tint_clr



static epic12_device_blitfunction epic12_device_f0_ti1_tr1_blit_funcs[] =
{
	draw_sprite_f0_ti1_tr1_s0_d0, draw_sprite_f0_ti1_tr1_s1_d0, draw_sprite_f0_ti1_tr1_s2_d0, draw_sprite_f0_ti1_tr1_s3_d0, draw_sprite_f0_ti1_tr1_s4_d0, draw_sprite_f0_ti1_tr1_s5_d0, draw_sprite_f0_ti1_tr1_s6_d0, draw_sprite_f0_ti1_tr1_s7_d0,
	draw_sprite_f0_ti1_tr1_s0_d1, draw_sprite_f0_ti1_tr1_s1_d1, draw_sprite_f0_ti1_tr1_s2_d1, draw_sprite_f0_ti1_tr1_s3_d1, draw_sprite_f0_ti1_tr1_s4_d1, draw_sprite_f0_ti1_tr1_s5_d1, draw_sprite_f0_ti1_tr1_s6_d1, draw_sprite_f0_ti1_tr1_s7_d1,
	draw_sprite_f0_ti1_tr1_s0_d2, draw_sprite_f0_ti1_tr1_s1_d2, draw_sprite_f0_ti1_tr1_s2_d2, draw_sprite_f0_ti1_tr1_s3_d2, draw_sprite_f0_ti1_tr1_s4_d2, draw_sprite_f0_ti1_tr1_s5_d2, draw_sprite_f0_ti1_tr1_s6_d2, draw_sprite_f0_ti1_tr1_s7_d2,
	draw_sprite_f0_ti1_tr1_s0_d3, draw_sprite_f0_ti1_tr1_s1_d3, draw_sprite_f0_ti1_tr1_s2_d3, draw_sprite_f0_ti1_tr1_s3_d3, draw_sprite_f0_ti1_tr1_s4_d3, draw_sprite_f0_ti1_tr1_s5_d3, draw_sprite_f0_ti1_tr1_s6_d3, draw_sprite_f0_ti1_tr1_s7_d3,
	draw_sprite_f0_ti1_tr1_s0_d4, draw_sprite_f0_ti1_tr1_s1_d4, draw_sprite_f0_ti1_tr1_s2_d4, draw_sprite_f0_ti1_tr1_s3_d4, draw_sprite_f0_ti1_tr1_s4_d4, draw_sprite_f0_ti1_tr1_s5_d4, draw_sprite_f0_ti1_tr1_s6_d4, draw_sprite_f0_ti1_tr1_s7_d4,
	draw_sprite_f0_ti1_tr1_s0_d5, draw_sprite_f0_ti1_tr1_s1_d5, draw_sprite_f0_ti1_tr1_s2_d5, draw_sprite_f0_ti1_tr1_s3_d5, draw_sprite_f0_ti1_tr1_s4_d5, draw_sprite_f0_ti1_tr1_s5_d5, draw_sprite_f0_ti1_tr1_s6_d5, draw_sprite_f0_ti1_tr1_s7_d5,
	draw_sprite_f0_ti1_tr1_s0_d6, draw_sprite_f0_ti1_tr1_s1_d6, draw_sprite_f0_ti1_tr1_s2_d6, draw_sprite_f0_ti1_tr1_s3_d6, draw_sprite_f0_ti1_tr1_s4_d6, draw_sprite_f0_ti1_tr1_s5_d6, draw_sprite_f0_ti1_tr1_s6_d6, draw_sprite_f0_ti1_tr1_s7_d6,
	draw_sprite_f0_ti1_tr1_s0_d7, draw_sprite_f0_ti1_tr1_s1_d7, draw_sprite_f0_ti1_tr1_s2_d7, draw_sprite_f0_ti1_tr1_s3_d7, draw_sprite_f0_ti1_tr1_s4_d7, draw_sprite_f0_ti1_tr1_s5_d7, draw_sprite_f0_ti1_tr1_s6_d7, draw_sprite_f0_ti1_tr1_s7_d7,
};

static epic12_device_blitfunction epic12_device_f0_ti1_tr0_blit_funcs[] =
{
	draw_sprite_f0_ti1_tr0_s0_d0, draw_sprite_f0_ti1_tr0_s1_d0, draw_sprite_f0_ti1_tr0_s2_d0, draw_sprite_f0_ti1_tr0_s3_d0, draw_sprite_f0_ti1_tr0_s4_d0, draw_sprite_f0_ti1_tr0_s5_d0, draw_sprite_f0_ti1_tr0_s6_d0, draw_sprite_f0_ti1_tr0_s7_d0,
	draw_sprite_f0_ti1_tr0_s0_d1, draw_sprite_f0_ti1_tr0_s1_d1, draw_sprite_f0_ti1_tr0_s2_d1, draw_sprite_f0_ti1_tr0_s3_d1, draw_sprite_f0_ti1_tr0_s4_d1, draw_sprite_f0_ti1_tr0_s5_d1, draw_sprite_f0_ti1_tr0_s6_d1, draw_sprite_f0_ti1_tr0_s7_d1,
	draw_sprite_f0_ti1_tr0_s0_d2, draw_sprite_f0_ti1_tr0_s1_d2, draw_sprite_f0_ti1_tr0_s2_d2, draw_sprite_f0_ti1_tr0_s3_d2, draw_sprite_f0_ti1_tr0_s4_d2, draw_sprite_f0_ti1_tr0_s5_d2, draw_sprite_f0_ti1_tr0_s6_d2, draw_sprite_f0_ti1_tr0_s7_d2,
	draw_sprite_f0_ti1_tr0_s0_d3, draw_sprite_f0_ti1_tr0_s1_d3, draw_sprite_f0_ti1_tr0_s2_d3, draw_sprite_f0_ti1_tr0_s3_d3, draw_sprite_f0_ti1_tr0_s4_d3, draw_sprite_f0_ti1_tr0_s5_d3, draw_sprite_f0_ti1_tr0_s6_d3, draw_sprite_f0_ti1_tr0_s7_d3,
	draw_sprite_f0_ti1_tr0_s0_d4, draw_sprite_f0_ti1_tr0_s1_d4, draw_sprite_f0_ti1_tr0_s2_d4, draw_sprite_f0_ti1_tr0_s3_d4, draw_sprite_f0_ti1_tr0_s4_d4, draw_sprite_f0_ti1_tr0_s5_d4, draw_sprite_f0_ti1_tr0_s6_d4, draw_sprite_f0_ti1_tr0_s7_d4,
	draw_sprite_f0_ti1_tr0_s0_d5, draw_sprite_f0_ti1_tr0_s1_d5, draw_sprite_f0_ti1_tr0_s2_d5, draw_sprite_f0_ti1_tr0_s3_d5, draw_sprite_f0_ti1_tr0_s4_d5, draw_sprite_f0_ti1_tr0_s5_d5, draw_sprite_f0_ti1_tr0_s6_d5, draw_sprite_f0_ti1_tr0_s7_d5,
	draw_sprite_f0_ti1_tr0_s0_d6, draw_sprite_f0_ti1_tr0_s1_d6, draw_sprite_f0_ti1_tr0_s2_d6, draw_sprite_f0_ti1_tr0_s3_d6, draw_sprite_f0_ti1_tr0_s4_d6, draw_sprite_f0_ti1_tr0_s5_d6, draw_sprite_f0_ti1_tr0_s6_d6, draw_sprite_f0_ti1_tr0_s7_d6,
	draw_sprite_f0_ti1_tr0_s0_d7, draw_sprite_f0_ti1_tr0_s1_d7, draw_sprite_f0_ti1_tr0_s2_d7, draw_sprite_f0_ti1_tr0_s3_d7, draw_sprite_f0_ti1_tr0_s4_d7, draw_sprite_f0_ti1_tr0_s5_d7, draw_sprite_f0_ti1_tr0_s6_d7, draw_sprite_f0_ti1_tr0_s7_d7,
};

static epic12_device_blitfunction epic12_device_f1_ti1_tr1_blit_funcs[] =
{
	draw_sprite_f1_ti1_tr1_s0_d0, draw_sprite_f1_ti1_tr1_s1_d0, draw_sprite_f1_ti1_tr1_s2_d0, draw_sprite_f1_ti1_tr1_s3_d0, draw_sprite_f1_ti1_tr1_s4_d0, draw_sprite_f1_ti1_tr1_s5_d0, draw_sprite_f1_ti1_tr1_s6_d0, draw_sprite_f1_ti1_tr1_s7_d0,
	draw_sprite_f1_ti1_tr1_s0_d1, draw_sprite_f1_ti1_tr1_s1_d1, draw_sprite_f1_ti1_tr1_s2_d1, draw_sprite_f1_ti1_tr1_s3_d1, draw_sprite_f1_ti1_tr1_s4_d1, draw_sprite_f1_ti1_tr1_s5_d1, draw_sprite_f1_ti1_tr1_s6_d1, draw_sprite_f1_ti1_tr1_s7_d1,
	draw_sprite_f1_ti1_tr1_s0_d2, draw_sprite_f1_ti1_tr1_s1_d2, draw_sprite_f1_ti1_tr1_s2_d2, draw_sprite_f1_ti1_tr1_s3_d2, draw_sprite_f1_ti1_tr1_s4_d2, draw_sprite_f1_ti1_tr1_s5_d2, draw_sprite_f1_ti1_tr1_s6_d2, draw_sprite_f1_ti1_tr1_s7_d2,
	draw_sprite_f1_ti1_tr1_s0_d3, draw_sprite_f1_ti1_tr1_s1_d3, draw_sprite_f1_ti1_tr1_s2_d3, draw_sprite_f1_ti1_tr1_s3_d3, draw_sprite_f1_ti1_tr1_s4_d3, draw_sprite_f1_ti1_tr1_s5_d3, draw_sprite_f1_ti1_tr1_s6_d3, draw_sprite_f1_ti1_tr1_s7_d3,
	draw_sprite_f1_ti1_tr1_s0_d4, draw_sprite_f1_ti1_tr1_s1_d4, draw_sprite_f1_ti1_tr1_s2_d4, draw_sprite_f1_ti1_tr1_s3_d4, draw_sprite_f1_ti1_tr1_s4_d4, draw_sprite_f1_ti1_tr1_s5_d4, draw_sprite_f1_ti1_tr1_s6_d4, draw_sprite_f1_ti1_tr1_s7_d4,
	draw_sprite_f1_ti1_tr1_s0_d5, draw_sprite_f1_ti1_tr1_s1_d5, draw_sprite_f1_ti1_tr1_s2_d5, draw_sprite_f1_ti1_tr1_s3_d5, draw_sprite_f1_ti1_tr1_s4_d5, draw_sprite_f1_ti1_tr1_s5_d5, draw_sprite_f1_ti1_tr1_s6_d5, draw_sprite_f1_ti1_tr1_s7_d5,
	draw_sprite_f1_ti1_tr1_s0_d6, draw_sprite_f1_ti1_tr1_s1_d6, draw_sprite_f1_ti1_tr1_s2_d6, draw_sprite_f1_ti1_tr1_s3_d6, draw_sprite_f1_ti1_tr1_s4_d6, draw_sprite_f1_ti1_tr1_s5_d6, draw_sprite_f1_ti1_tr1_s6_d6, draw_sprite_f1_ti1_tr1_s7_d6,
	draw_sprite_f1_ti1_tr1_s0_d7, draw_sprite_f1_ti1_tr1_s1_d7, draw_sprite_f1_ti1_tr1_s2_d7, draw_sprite_f1_ti1_tr1_s3_d7, draw_sprite_f1_ti1_tr1_s4_d7, draw_sprite_f1_ti1_tr1_s5_d7, draw_sprite_f1_ti1_tr1_s6_d7, draw_sprite_f1_ti1_tr1_s7_d7,
};

static epic12_device_blitfunction epic12_device_f1_ti1_tr0_blit_funcs[] =
{
	draw_sprite_f1_ti1_tr0_s0_d0, draw_sprite_f1_ti1_tr0_s1_d0, draw_sprite_f1_ti1_tr0_s2_d0, draw_sprite_f1_ti1_tr0_s3_d0, draw_sprite_f1_ti1_tr0_s4_d0, draw_sprite_f1_ti1_tr0_s5_d0, draw_sprite_f1_ti1_tr0_s6_d0, draw_sprite_f1_ti1_tr0_s7_d0,
	draw_sprite_f1_ti1_tr0_s0_d1, draw_sprite_f1_ti1_tr0_s1_d1, draw_sprite_f1_ti1_tr0_s2_d1, draw_sprite_f1_ti1_tr0_s3_d1, draw_sprite_f1_ti1_tr0_s4_d1, draw_sprite_f1_ti1_tr0_s5_d1, draw_sprite_f1_ti1_tr0_s6_d1, draw_sprite_f1_ti1_tr0_s7_d1,
	draw_sprite_f1_ti1_tr0_s0_d2, draw_sprite_f1_ti1_tr0_s1_d2, draw_sprite_f1_ti1_tr0_s2_d2, draw_sprite_f1_ti1_tr0_s3_d2, draw_sprite_f1_ti1_tr0_s4_d2, draw_sprite_f1_ti1_tr0_s5_d2, draw_sprite_f1_ti1_tr0_s6_d2, draw_sprite_f1_ti1_tr0_s7_d2,
	draw_sprite_f1_ti1_tr0_s0_d3, draw_sprite_f1_ti1_tr0_s1_d3, draw_sprite_f1_ti1_tr0_s2_d3, draw_sprite_f1_ti1_tr0_s3_d3, draw_sprite_f1_ti1_tr0_s4_d3, draw_sprite_f1_ti1_tr0_s5_d3, draw_sprite_f1_ti1_tr0_s6_d3, draw_sprite_f1_ti1_tr0_s7_d3,
	draw_sprite_f1_ti1_tr0_s0_d4, draw_sprite_f1_ti1_tr0_s1_d4, draw_sprite_f1_ti1_tr0_s2_d4, draw_sprite_f1_ti1_tr0_s3_d4, draw_sprite_f1_ti1_tr0_s4_d4, draw_sprite_f1_ti1_tr0_s5_d4, draw_sprite_f1_ti1_tr0_s6_d4, draw_sprite_f1_ti1_tr0_s7_d4,
	draw_sprite_f1_ti1_tr0_s0_d5, draw_sprite_f1_ti1_tr0_s1_d5, draw_sprite_f1_ti1_tr0_s2_d5, draw_sprite_f1_ti1_tr0_s3_d5, draw_sprite_f1_ti1_tr0_s4_d5, draw_sprite_f1_ti1_tr0_s5_d5, draw_sprite_f1_ti1_tr0_s6_d5, draw_sprite_f1_ti1_tr0_s7_d5,
	draw_sprite_f1_ti1_tr0_s0_d6, draw_sprite_f1_ti1_tr0_s1_d6, draw_sprite_f1_ti1_tr0_s2_d6, draw_sprite_f1_ti1_tr0_s3_d6, draw_sprite_f1_ti1_tr0_s4_d6, draw_sprite_f1_ti1_tr0_s5_d6, draw_sprite_f1_ti1_tr0_s6_d6, draw_sprite_f1_ti1_tr0_s7_d6,
	draw_sprite_f1_ti1_tr0_s0_d7, draw_sprite_f1_ti1_tr0_s1_d7, draw_sprite_f1_ti1_tr0_s2_d7, draw_sprite_f1_ti1_tr0_s3_d7, draw_sprite_f1_ti1_tr0_s4_d7, draw_sprite_f1_ti1_tr0_s5_d7, draw_sprite_f1_ti1_tr0_s6_d7, draw_sprite_f1_ti1_tr0_s7_d7,
};



static epic12_device_blitfunction epic12_device_f0_ti0_tr1_blit_funcs[] =
{
	draw_sprite_f0_ti0_tr1_s0_d0, draw_sprite_f0_ti0_tr1_s1_d0, draw_sprite_f0_ti0_tr1_s2_d0, draw_sprite_f0_ti0_tr1_s3_d0, draw_sprite_f0_ti0_tr1_s4_d0, draw_sprite_f0_ti0_tr1_s5_d0, draw_sprite_f0_ti0_tr1_s6_d0, draw_sprite_f0_ti0_tr1_s7_d0,
	draw_sprite_f0_ti0_tr1_s0_d1, draw_sprite_f0_ti0_tr1_s1_d1, draw_sprite_f0_ti0_tr1_s2_d1, draw_sprite_f0_ti0_tr1_s3_d1, draw_sprite_f0_ti0_tr1_s4_d1, draw_sprite_f0_ti0_tr1_s5_d1, draw_sprite_f0_ti0_tr1_s6_d1, draw_sprite_f0_ti0_tr1_s7_d1,
	draw_sprite_f0_ti0_tr1_s0_d2, draw_sprite_f0_ti0_tr1_s1_d2, draw_sprite_f0_ti0_tr1_s2_d2, draw_sprite_f0_ti0_tr1_s3_d2, draw_sprite_f0_ti0_tr1_s4_d2, draw_sprite_f0_ti0_tr1_s5_d2, draw_sprite_f0_ti0_tr1_s6_d2, draw_sprite_f0_ti0_tr1_s7_d2,
	draw_sprite_f0_ti0_tr1_s0_d3, draw_sprite_f0_ti0_tr1_s1_d3, draw_sprite_f0_ti0_tr1_s2_d3, draw_sprite_f0_ti0_tr1_s3_d3, draw_sprite_f0_ti0_tr1_s4_d3, draw_sprite_f0_ti0_tr1_s5_d3, draw_sprite_f0_ti0_tr1_s6_d3, draw_sprite_f0_ti0_tr1_s7_d3,
	draw_sprite_f0_ti0_tr1_s0_d4, draw_sprite_f0_ti0_tr1_s1_d4, draw_sprite_f0_ti0_tr1_s2_d4, draw_sprite_f0_ti0_tr1_s3_d4, draw_sprite_f0_ti0_tr1_s4_d4, draw_sprite_f0_ti0_tr1_s5_d4, draw_sprite_f0_ti0_tr1_s6_d4, draw_sprite_f0_ti0_tr1_s7_d4,
	draw_sprite_f0_ti0_tr1_s0_d5, draw_sprite_f0_ti0_tr1_s1_d5, draw_sprite_f0_ti0_tr1_s2_d5, draw_sprite_f0_ti0_tr1_s3_d5, draw_sprite_f0_ti0_tr1_s4_d5, draw_sprite_f0_ti0_tr1_s5_d5, draw_sprite_f0_ti0_tr1_s6_d5, draw_sprite_f0_ti0_tr1_s7_d5,
	draw_sprite_f0_ti0_tr1_s0_d6, draw_sprite_f0_ti0_tr1_s1_d6, draw_sprite_f0_ti0_tr1_s2_d6, draw_sprite_f0_ti0_tr1_s3_d6, draw_sprite_f0_ti0_tr1_s4_d6, draw_sprite_f0_ti0_tr1_s5_d6, draw_sprite_f0_ti0_tr1_s6_d6, draw_sprite_f0_ti0_tr1_s7_d6,
	draw_sprite_f0_ti0_tr1_s0_d7, draw_sprite_f0_ti0_tr1_s1_d7, draw_sprite_f0_ti0_tr1_s2_d7, draw_sprite_f0_ti0_tr1_s3_d7, draw_sprite_f0_ti0_tr1_s4_d7, draw_sprite_f0_ti0_tr1_s5_d7, draw_sprite_f0_ti0_tr1_s6_d7, draw_sprite_f0_ti0_tr1_s7_d7,
};

static epic12_device_blitfunction epic12_device_f0_ti0_tr0_blit_funcs[] =
{
	draw_sprite_f0_ti0_tr0_s0_d0, draw_sprite_f0_ti0_tr0_s1_d0, draw_sprite_f0_ti0_tr0_s2_d0, draw_sprite_f0_ti0_tr0_s3_d0, draw_sprite_f0_ti0_tr0_s4_d0, draw_sprite_f0_ti0_tr0_s5_d0, draw_sprite_f0_ti0_tr0_s6_d0, draw_sprite_f0_ti0_tr0_s7_d0,
	draw_sprite_f0_ti0_tr0_s0_d1, draw_sprite_f0_ti0_tr0_s1_d1, draw_sprite_f0_ti0_tr0_s2_d1, draw_sprite_f0_ti0_tr0_s3_d1, draw_sprite_f0_ti0_tr0_s4_d1, draw_sprite_f0_ti0_tr0_s5_d1, draw_sprite_f0_ti0_tr0_s6_d1, draw_sprite_f0_ti0_tr0_s7_d1,
	draw_sprite_f0_ti0_tr0_s0_d2, draw_sprite_f0_ti0_tr0_s1_d2, draw_sprite_f0_ti0_tr0_s2_d2, draw_sprite_f0_ti0_tr0_s3_d2, draw_sprite_f0_ti0_tr0_s4_d2, draw_sprite_f0_ti0_tr0_s5_d2, draw_sprite_f0_ti0_tr0_s6_d2, draw_sprite_f0_ti0_tr0_s7_d2,
	draw_sprite_f0_ti0_tr0_s0_d3, draw_sprite_f0_ti0_tr0_s1_d3, draw_sprite_f0_ti0_tr0_s2_d3, draw_sprite_f0_ti0_tr0_s3_d3, draw_sprite_f0_ti0_tr0_s4_d3, draw_sprite_f0_ti0_tr0_s5_d3, draw_sprite_f0_ti0_tr0_s6_d3, draw_sprite_f0_ti0_tr0_s7_d3,
	draw_sprite_f0_ti0_tr0_s0_d4, draw_sprite_f0_ti0_tr0_s1_d4, draw_sprite_f0_ti0_tr0_s2_d4, draw_sprite_f0_ti0_tr0_s3_d4, draw_sprite_f0_ti0_tr0_s4_d4, draw_sprite_f0_ti0_tr0_s5_d4, draw_sprite_f0_ti0_tr0_s6_d4, draw_sprite_f0_ti0_tr0_s7_d4,
	draw_sprite_f0_ti0_tr0_s0_d5, draw_sprite_f0_ti0_tr0_s1_d5, draw_sprite_f0_ti0_tr0_s2_d5, draw_sprite_f0_ti0_tr0_s3_d5, draw_sprite_f0_ti0_tr0_s4_d5, draw_sprite_f0_ti0_tr0_s5_d5, draw_sprite_f0_ti0_tr0_s6_d5, draw_sprite_f0_ti0_tr0_s7_d5,
	draw_sprite_f0_ti0_tr0_s0_d6, draw_sprite_f0_ti0_tr0_s1_d6, draw_sprite_f0_ti0_tr0_s2_d6, draw_sprite_f0_ti0_tr0_s3_d6, draw_sprite_f0_ti0_tr0_s4_d6, draw_sprite_f0_ti0_tr0_s5_d6, draw_sprite_f0_ti0_tr0_s6_d6, draw_sprite_f0_ti0_tr0_s7_d6,
	draw_sprite_f0_ti0_tr0_s0_d7, draw_sprite_f0_ti0_tr0_s1_d7, draw_sprite_f0_ti0_tr0_s2_d7, draw_sprite_f0_ti0_tr0_s3_d7, draw_sprite_f0_ti0_tr0_s4_d7, draw_sprite_f0_ti0_tr0_s5_d7, draw_sprite_f0_ti0_tr0_s6_d7, draw_sprite_f0_ti0_tr0_s7_d7,
};

static epic12_device_blitfunction epic12_device_f1_ti0_tr1_blit_funcs[] =
{
	draw_sprite_f1_ti0_tr1_s0_d0, draw_sprite_f1_ti0_tr1_s1_d0, draw_sprite_f1_ti0_tr1_s2_d0, draw_sprite_f1_ti0_tr1_s3_d0, draw_sprite_f1_ti0_tr1_s4_d0, draw_sprite_f1_ti0_tr1_s5_d0, draw_sprite_f1_ti0_tr1_s6_d0, draw_sprite_f1_ti0_tr1_s7_d0,
	draw_sprite_f1_ti0_tr1_s0_d1, draw_sprite_f1_ti0_tr1_s1_d1, draw_sprite_f1_ti0_tr1_s2_d1, draw_sprite_f1_ti0_tr1_s3_d1, draw_sprite_f1_ti0_tr1_s4_d1, draw_sprite_f1_ti0_tr1_s5_d1, draw_sprite_f1_ti0_tr1_s6_d1, draw_sprite_f1_ti0_tr1_s7_d1,
	draw_sprite_f1_ti0_tr1_s0_d2, draw_sprite_f1_ti0_tr1_s1_d2, draw_sprite_f1_ti0_tr1_s2_d2, draw_sprite_f1_ti0_tr1_s3_d2, draw_sprite_f1_ti0_tr1_s4_d2, draw_sprite_f1_ti0_tr1_s5_d2, draw_sprite_f1_ti0_tr1_s6_d2, draw_sprite_f1_ti0_tr1_s7_d2,
	draw_sprite_f1_ti0_tr1_s0_d3, draw_sprite_f1_ti0_tr1_s1_d3, draw_sprite_f1_ti0_tr1_s2_d3, draw_sprite_f1_ti0_tr1_s3_d3, draw_sprite_f1_ti0_tr1_s4_d3, draw_sprite_f1_ti0_tr1_s5_d3, draw_sprite_f1_ti0_tr1_s6_d3, draw_sprite_f1_ti0_tr1_s7_d3,
	draw_sprite_f1_ti0_tr1_s0_d4, draw_sprite_f1_ti0_tr1_s1_d4, draw_sprite_f1_ti0_tr1_s2_d4, draw_sprite_f1_ti0_tr1_s3_d4, draw_sprite_f1_ti0_tr1_s4_d4, draw_sprite_f1_ti0_tr1_s5_d4, draw_sprite_f1_ti0_tr1_s6_d4, draw_sprite_f1_ti0_tr1_s7_d4,
	draw_sprite_f1_ti0_tr1_s0_d5, draw_sprite_f1_ti0_tr1_s1_d5, draw_sprite_f1_ti0_tr1_s2_d5, draw_sprite_f1_ti0_tr1_s3_d5, draw_sprite_f1_ti0_tr1_s4_d5, draw_sprite_f1_ti0_tr1_s5_d5, draw_sprite_f1_ti0_tr1_s6_d5, draw_sprite_f1_ti0_tr1_s7_d5,
	draw_sprite_f1_ti0_tr1_s0_d6, draw_sprite_f1_ti0_tr1_s1_d6, draw_sprite_f1_ti0_tr1_s2_d6, draw_sprite_f1_ti0_tr1_s3_d6, draw_sprite_f1_ti0_tr1_s4_d6, draw_sprite_f1_ti0_tr1_s5_d6, draw_sprite_f1_ti0_tr1_s6_d6, draw_sprite_f1_ti0_tr1_s7_d6,
	draw_sprite_f1_ti0_tr1_s0_d7, draw_sprite_f1_ti0_tr1_s1_d7, draw_sprite_f1_ti0_tr1_s2_d7, draw_sprite_f1_ti0_tr1_s3_d7, draw_sprite_f1_ti0_tr1_s4_d7, draw_sprite_f1_ti0_tr1_s5_d7, draw_sprite_f1_ti0_tr1_s6_d7, draw_sprite_f1_ti0_tr1_s7_d7,
};

static epic12_device_blitfunction epic12_device_f1_ti0_tr0_blit_funcs[] =
{
	draw_sprite_f1_ti0_tr0_s0_d0, draw_sprite_f1_ti0_tr0_s1_d0, draw_sprite_f1_ti0_tr0_s2_d0, draw_sprite_f1_ti0_tr0_s3_d0, draw_sprite_f1_ti0_tr0_s4_d0, draw_sprite_f1_ti0_tr0_s5_d0, draw_sprite_f1_ti0_tr0_s6_d0, draw_sprite_f1_ti0_tr0_s7_d0,
	draw_sprite_f1_ti0_tr0_s0_d1, draw_sprite_f1_ti0_tr0_s1_d1, draw_sprite_f1_ti0_tr0_s2_d1, draw_sprite_f1_ti0_tr0_s3_d1, draw_sprite_f1_ti0_tr0_s4_d1, draw_sprite_f1_ti0_tr0_s5_d1, draw_sprite_f1_ti0_tr0_s6_d1, draw_sprite_f1_ti0_tr0_s7_d1,
	draw_sprite_f1_ti0_tr0_s0_d2, draw_sprite_f1_ti0_tr0_s1_d2, draw_sprite_f1_ti0_tr0_s2_d2, draw_sprite_f1_ti0_tr0_s3_d2, draw_sprite_f1_ti0_tr0_s4_d2, draw_sprite_f1_ti0_tr0_s5_d2, draw_sprite_f1_ti0_tr0_s6_d2, draw_sprite_f1_ti0_tr0_s7_d2,
	draw_sprite_f1_ti0_tr0_s0_d3, draw_sprite_f1_ti0_tr0_s1_d3, draw_sprite_f1_ti0_tr0_s2_d3, draw_sprite_f1_ti0_tr0_s3_d3, draw_sprite_f1_ti0_tr0_s4_d3, draw_sprite_f1_ti0_tr0_s5_d3, draw_sprite_f1_ti0_tr0_s6_d3, draw_sprite_f1_ti0_tr0_s7_d3,
	draw_sprite_f1_ti0_tr0_s0_d4, draw_sprite_f1_ti0_tr0_s1_d4, draw_sprite_f1_ti0_tr0_s2_d4, draw_sprite_f1_ti0_tr0_s3_d4, draw_sprite_f1_ti0_tr0_s4_d4, draw_sprite_f1_ti0_tr0_s5_d4, draw_sprite_f1_ti0_tr0_s6_d4, draw_sprite_f1_ti0_tr0_s7_d4,
	draw_sprite_f1_ti0_tr0_s0_d5, draw_sprite_f1_ti0_tr0_s1_d5, draw_sprite_f1_ti0_tr0_s2_d5, draw_sprite_f1_ti0_tr0_s3_d5, draw_sprite_f1_ti0_tr0_s4_d5, draw_sprite_f1_ti0_tr0_s5_d5, draw_sprite_f1_ti0_tr0_s6_d5, draw_sprite_f1_ti0_tr0_s7_d5,
	draw_sprite_f1_ti0_tr0_s0_d6, draw_sprite_f1_ti0_tr0_s1_d6, draw_sprite_f1_ti0_tr0_s2_d6, draw_sprite_f1_ti0_tr0_s3_d6, draw_sprite_f1_ti0_tr0_s4_d6, draw_sprite_f1_ti0_tr0_s5_d6, draw_sprite_f1_ti0_tr0_s6_d6, draw_sprite_f1_ti0_tr0_s7_d6,
	draw_sprite_f1_ti0_tr0_s0_d7, draw_sprite_f1_ti0_tr0_s1_d7, draw_sprite_f1_ti0_tr0_s2_d7, draw_sprite_f1_ti0_tr0_s3_d7, draw_sprite_f1_ti0_tr0_s4_d7, draw_sprite_f1_ti0_tr0_s5_d7, draw_sprite_f1_ti0_tr0_s6_d7, draw_sprite_f1_ti0_tr0_s7_d7,
};

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

/*
    Calculate number of VRAM row accesses a draw will perform.
    Source data will typically be aligned well with VRAM, but this is not the case for the destination.
    As an example, drawing a 64x32 pixel image will usually read from two VRAM rows for source data,
    but if the destination start coordinate is (x=10, y=10), each of the 32x32px chunks of source data will
    touch 4 rows of destination VRAM, leading to a total of 8 destination VRAM accesses.
*/
static inline UINT32 vram_rows_on_axis(UINT16 start, UINT16 dimension)
{
    const UINT32 offset = start & 31;
    const UINT32 full_blocks = dimension >> 5;
    const UINT32 tail = dimension & 31;
    return full_blocks * (1 + (offset != 0)) + (tail != 0) + (offset + tail > 32);
}

inline UINT16 calculate_vram_accesses(UINT16 start_x, UINT16 start_y, UINT16 dimx, UINT16 dimy)
{
    return vram_rows_on_axis(start_x, dimx) * vram_rows_on_axis(start_y, dimy);
}

static void gfx_draw_shadow_copy(UINT32 *addr)
{
    UINT16 src_x_start, src_y_start, dst_x_start, dst_y_start, src_dimx, src_dimy;
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
    const UINT32 ram_mask = m_main_rammask;
    const UINT32 offset = *addr & ram_mask;
    if (m_ram16_copy == m_ram16 && ram_mask >= 19 && offset <= ram_mask - 19) {
        // The worker takes a complete command snapshot after this timing pass.
        const UINT16 *words = m_ram16 + (offset >> 1);
        src_x_start = words[2];
        src_y_start = words[3];
        dst_x_start = words[4];
        dst_y_start = words[5];
        src_dimx = (words[6] & 0x1fff) + 1;
        src_dimy = (words[7] & 0x0fff) + 1;
        *addr += 20;
    } else
#endif
    {
        COPY_NEXT_WORD(addr);
        COPY_NEXT_WORD(addr);
        src_x_start = COPY_NEXT_WORD(addr);
        src_y_start = COPY_NEXT_WORD(addr);
        dst_x_start = COPY_NEXT_WORD(addr);
        dst_y_start = COPY_NEXT_WORD(addr);
        src_dimx = (COPY_NEXT_WORD(addr) & 0x1fff) + 1;
        src_dimy = (COPY_NEXT_WORD(addr) & 0x0fff) + 1;
        COPY_NEXT_WORD(addr);
        COPY_NEXT_WORD(addr);
    }

	// Calculate Blitter delay for the Draw operation.
	// On real hardware, the Blitter will read operations into a FIFO queue
	// by asserting BREQ on the SH3 and then reading from Main RAM.
	// Since the reads are done concurrently to executions of operations, its
	// ok to estimate the delay all at once instead for emulation purposes.
	
	UINT16 dst_x_end = dst_x_start + src_dimx - 1;
	UINT16 dst_y_end = dst_y_start + src_dimy - 1;

	// Sprites fully outside of clipping area should not be drawn.
	if (dst_x_start > m_clip.max_x || dst_x_end < m_clip.min_x || dst_y_start > m_clip.max_y || dst_y_end < m_clip.min_y)
	{
		idle_blitter(EP1C_DRAW_OPERATION_SIZE_BYTES);
		return;
	}

	// Clip the blitter operations, to have the calculations only respect the area being written.
	// It's not 100% clear this is how this is performed, but it is clear that there should be some amount of clipping
	// applied here to match the hardware. This way seems most likely, and maps well to the delays seen on hardware.
	// One example of this being utilized heavily is the transparent fog in Mushihimesama Futari Stage 1. This is drawn as
	// 256x256 sprites, with large parts clipped away.

	dst_x_start = MAX(dst_x_start, (UINT16)m_clip.min_x);
	dst_y_start = MAX(dst_y_start, (UINT16)m_clip.min_y);
	dst_x_end = MIN(dst_x_end, (UINT16)m_clip.max_x);
	dst_y_end = MIN(dst_y_end, (UINT16)m_clip.max_y);
	src_dimx = dst_x_end - dst_x_start + 1;
	src_dimy = dst_y_end - dst_y_start + 1;

	m_blit_idle_op_bytes = 0;  // Blitter no longer idle.

	// VRAM data is laid out in 32x32 pixel rows. Calculate amount of rows accessed. 
	int src_num_vram_rows = calculate_vram_accesses(src_x_start, src_y_start, src_dimx, src_dimy);
	int dst_num_vram_rows = calculate_vram_accesses(dst_x_start, dst_y_start, src_dimx, src_dimy);

	// Since draws are done 4 pixels at the time, extend the draw area to coordinates aligned for this.
	// Doing this after VRAM calculations simplify things a bit, and these extensions will never make the
	// destination area span additional VRAM rows. 
	dst_x_start -= dst_x_start & 3;
	dst_x_end += (4 - ((dst_x_end + 1) & 3)) & 3;
	UINT16 dst_dimx = dst_x_end - dst_x_start + 1;
	UINT16 dst_dimy = dst_y_end - dst_y_start + 1;

	// Number of VRAM CLK cycles needed to draw a sprite is sum of:
	// - Number of pixels read from source divided by 4 (Each CLK reads 4 pixels, since 32bit DDR).
	// - Number of pixels read from destination divided by 4.
	// - Pixels written to destination divided by 4.
	// - VRAM access overhead:
	//   - 6 CLK of overhead after each read from a source VRAM row.
	//   - 20 CLK of overhead between read and write of each destination VRAM row.
	//   - 11 CLK of overhead after each write to a destination VRAM row.
	// - 12 CLK of additional overhead per sprite at the end of writing.
	// Note: Details are from https://buffis.com/docs/CV1000_Blitter_Research_by_buffi.pdf
	//       There may be mistakes.	
	UINT32 num_vram_clk = src_dimx * src_dimy / 4 + dst_dimx * dst_dimy / 2 + src_num_vram_rows * 6 + dst_num_vram_rows * (20 + 11) + 12;
	m_blit_delay_ns += num_vram_clk * EP1C_VRAM_CLK_NANOSEC;
}

static void gfx_draw(UINT32 *addr)
{
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    Epic12DrawScope draw_scope(4097);
#endif
	int x,y, dimx,dimy, flipx,flipy;//, src_p;
	int trans,blend, s_mode, d_mode;
	clr_t tint_clr;
	int tinted = 0;

	UINT16 attr     =   READ_NEXT_WORD(addr);
	UINT16 alpha    =   READ_NEXT_WORD(addr);
	UINT16 src_x    =   READ_NEXT_WORD(addr);
	UINT16 src_y    =   READ_NEXT_WORD(addr);
	UINT16 dst_x_start  =   READ_NEXT_WORD(addr);
	UINT16 dst_y_start  =   READ_NEXT_WORD(addr);
	UINT16 w        =   READ_NEXT_WORD(addr);
	UINT16 h        =   READ_NEXT_WORD(addr);
	UINT16 tint_r   =   READ_NEXT_WORD(addr);
	UINT16 tint_gb  =   READ_NEXT_WORD(addr);

	// 0: +alpha
	// 1: +source
	// 2: +dest
	// 3: *
	// 4: -alpha
	// 5: -source
	// 6: -dest
	// 7: *

	d_mode  =    attr & 0x0007;
	s_mode  =   (attr & 0x0070) >> 4;

	trans   =    attr & 0x0100;
	blend   =      attr & 0x0200;

	flipy   =    attr & 0x0400;
	flipx   =    attr & 0x0800;

	UINT8 d_alpha =   ((alpha & 0x00ff)       )>>3;
	const UINT8 s_alpha =   ((alpha & 0xff00) >> 8  )>>3;

//  src_p   =   0;
	src_x   =   src_x & 0x1fff;
	src_y   =   src_y & 0x0fff;


	x       =   (dst_x_start & 0x7fff) - (dst_x_start & 0x8000);
	y       =   (dst_y_start & 0x7fff) - (dst_y_start & 0x8000);

	dimx    =   (w & 0x1fff) + 1;
	dimy    =   (h & 0x0fff) + 1;

	// Fast clip rejection
	if (x > m_clip.max_x || y > m_clip.max_y || x + dimx - 1 < m_clip.min_x || y + dimy - 1 < m_clip.min_y) {
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
        if(epic12_spu_gate_active)++epic12_spu_gate_clipped;
#endif
		return;
	}
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    const int px0=x<m_clip.min_x?m_clip.min_x:x;
    const int py0=y<m_clip.min_y?m_clip.min_y:y;
    const int px1=x+dimx-1>m_clip.max_x?m_clip.max_x:x+dimx-1;
    const int py1=y+dimy-1>m_clip.max_y?m_clip.max_y:y+dimy-1;
    draw_scope.pixels=(px1-px0+1)*(py1-py0+1);
#endif

#ifdef __PS3__
	// Direct stream execution for off-screen staging blits (x >= 768, non-blended, non-transparent 2-pixel columns)
	if (x >= 768 && !blend && !trans && dimx == 2 && dimy >= 8) {
		const UINT32 cur_addr = *addr - 20;
		Epic12StagingColumns cols;
		unsigned ccount = epic12_staging_collect_columns(m_ram16_copy, EPIC12_READ_MASK, cur_addr,
			m_clip.min_x, m_clip.min_y, m_clip.max_x, m_clip.max_y, cols);
		if (ccount > 0) {
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
			// Column detection only reads the immutable command list.
			// Drain pending writes just before the CPU touches VRAM.
			epic12_spu_batch_flush(7);
#endif
#if EPIC12_SPU_PROFILE
			E12ProfileScope staging_scope(5);
#endif
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
            if(epic12_spu_gate_active)epic12_spu_gate_staging+=ccount;
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
            draw_scope.key=4096; draw_scope.pixels=cols.width*cols.height;
            if(epic12_draw_profile_active) epic12_draw_written+=draw_scope.pixels;
#endif
			epic12_gpu_cpu_write(x, y, cols.width, cols.height, EPIC12_GPU_FLUSH_CPU_DRAW);
			epic12_staging_draw_columns_ps3(x, y, cols);
			*addr = cur_addr + ccount * 20;
			return;
		}
	}
#endif

	// convert parameters to clr


	tint_to_clr(tint_r & 0x00ff, (tint_gb >>  8) & 0xff, tint_gb & 0xff, &tint_clr);

	/* interestingly this gets set to 0x20 for 'normal' not 0x1f */

	if (tint_clr.r!=0x20)
		tinted = 1;

	if (tint_clr.g!=0x20)
		tinted = 1;

	if (tint_clr.b!=0x20)
		tinted = 1;


	// surprisingly frequent, need to verify if it produces a worthwhile speedup tho.
	if ((s_mode==0 && s_alpha==0x1f) && (d_mode==4 && d_alpha==0x1f))
		blend = 0;
#if defined(__PS3__) && defined(EPIC12_FIXED_REVERSE_ALPHA)
    // The reverse destination table is the fixed-alpha table at 31 - alpha.
    // Route the equivalent blend through the existing fixed-alpha paths.
    if (blend && s_mode == 0 && d_mode == 4) {
        d_mode = 0;
        d_alpha = 31 - d_alpha;
    }
#endif
#if defined(__PS3__) && defined(EPIC12_FIXED_ADDITIVE)
    // Both of these modes add the full destination channel to the source.
    if (blend && s_mode == 0 && (d_mode == 3 || d_mode == 7)) {
        d_mode = 0;
        d_alpha = 31;
    }
#endif
#if defined(EPIC12_DRAW_PROFILE) && EPIC12_DRAW_PROFILE
    draw_scope.key=d_mode+(s_mode<<3)+(blend?64:0)+(tinted?128:0)+
        (trans?256:0)+(flipx?512:0)+(x>=768?1024:0)+(flipy?2048:0);
#endif

#ifdef __PS3__
#if defined(EPIC12_SPU_GATE) && EPIC12_SPU_GATE
    epic12_spu_gate_draw(!blend?1:((s_mode==0 && d_mode==0)?0:2),flipx,flipy,
        src_x,src_y,x,y,dimx,dimy,m_clip.min_x,m_clip.min_y,m_clip.max_x,m_clip.max_y);
#endif
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
    if(epic12_spu_batch_submit(*addr-20,flipx,trans,blend,s_mode,d_mode,draw_params))return;
#endif
#if EPIC12_SPU_PROFILE
    E12ProfileScope fallback_scope(4,blend?(s_mode|(d_mode<<3)):64,
        (e12_min(x+dimx-1,m_clip.max_x)-e12_max(x,m_clip.min_x)+1)*
        (e12_min(y+dimy-1,m_clip.max_y)-e12_max(y,m_clip.min_y)+1));
#endif
	if (epic12_gpu_submit(flipx, trans, blend, s_mode, d_mode, draw_params)) {
		return;
	}
	epic12_gpu_cpu_draw(x, y, dimx, dimy, m_clip);
#if defined(EPIC12_FIXED_FAST) && EPIC12_FIXED_FAST
    if (blend && s_mode==0 && d_mode==0) {
        epic12_count_draw(dimx,dimy);
        if (flipx) {
            if (trans) epic12_fixed_select<true,true>(draw_params);
            else epic12_fixed_select<true,false>(draw_params);
        } else {
            if (trans) epic12_fixed_select<false,true>(draw_params);
            else epic12_fixed_select<false,false>(draw_params);
        }
        return;
    }
#endif
#endif

	if (tinted)
	{
		if (!flipx)
		{
			if (trans)
			{
				if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti1_tr1_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f0_ti1_tr1_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
			else
			{
			if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti1_tr0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f0_ti1_tr0_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
		}
		else // flipx
		{
			if (trans)
			{
				if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti1_tr1_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f1_ti1_tr1_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
			else
			{
			if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti1_tr0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f1_ti1_tr0_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
		}
	}
	else
	{
		if (blend==0 && tinted==0)
		{
			if (!flipx)
			{
				if (trans)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti0_tr1_simple(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti0_tr0_simple(draw_params);
				}
			}
			else
			{
				if (trans)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti0_tr1_simple(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti0_tr0_simple(draw_params);
				}

			}

			return;
		}



		//printf("smode %d dmode %d\n", s_mode, d_mode);

		if (!flipx)
		{
			if (trans)
			{
				if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f0_ti0_tr1_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
			else
			{
			if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f0_ti0_tr0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f0_ti0_tr0_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
		}
		else // flipx
		{
			if (trans)
			{
				if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f1_ti0_tr1_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
			else
			{
			if (!blend)
				{
					epic12_count_draw(dimx, dimy);
					draw_sprite_f1_ti0_tr0_plain(draw_params);
				}
				else
				{
					epic12_count_draw(dimx, dimy);
					epic12_device_f1_ti0_tr0_blit_funcs[s_mode | (d_mode<<3)](draw_params);
				}
			}
		}
	}
}

static UINT32 gfx_create_shadow_copy()
{
	UINT32 addr = m_gfx_addr & 0x1fffffff;
	const UINT32 start = addr;
#if defined(EPIC12_OVERLAP_PROFILE) && EPIC12_OVERLAP_PROFILE
	Epic12OverlapShadowScope overlap_scope(addr);
#endif

	m_clip.set(m_gfx_clip_x_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_x_shadowcopy + 320 - 1 + EP1C_CLIP_MARGIN,
			   m_gfx_clip_y_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_y_shadowcopy + 240 - 1 + EP1C_CLIP_MARGIN);

	while (1)
	{
		// request commands from main CPU RAM
		const UINT16 data = COPY_NEXT_WORD(&addr);

		switch (data & 0xf000)
		{
			case 0x0000:
			case 0xf000:
				return addr-start;

			case 0xc000:
				if (COPY_NEXT_WORD(&addr)) // cliptype
					m_clip.set(m_gfx_clip_x_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_x_shadowcopy + 320 - 1 + EP1C_CLIP_MARGIN,
							   m_gfx_clip_y_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_y_shadowcopy + 240 - 1 + EP1C_CLIP_MARGIN);
				else
					m_clip.set(0, 0x2000 - 1, 0, 0x1000 - 1);
				idle_blitter(EP1C_CLIP_OPERATION_SIZE_BYTES);
				break;

			case 0x2000:
				addr -= 2;
				gfx_upload_shadow_copy(&addr);
				break;

			case 0x1000:
				addr -= 2;
				gfx_draw_shadow_copy(&addr);
				break;

			default:
				//popmessage("GFX op = %04X", data);
				return addr-start;
		}
	}
}


#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
#include "sh3_battle_profile.h"
#endif
static void gfx_exec()
{
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
    sh3_battle_scope battle_render(3);
#endif
	UINT32 addr = m_gfx_addr_shadowcopy & 0x1fffffff;
	m_clip.set(m_gfx_clip_x_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_x_shadowcopy + 320 - 1 + EP1C_CLIP_MARGIN,
			   m_gfx_clip_y_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_y_shadowcopy + 240 - 1 + EP1C_CLIP_MARGIN);

//  logerror("GFX EXEC: %08X\n", addr);

	while (1)
	{
		UINT16 data = READ_NEXT_WORD(&addr);

		switch( data & 0xf000 )
		{
			case 0x0000:
			case 0xf000:
#ifdef __PS3__
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
                epic12_spu_batch_flush(8);
#endif
				epic12_gpu_flush(EPIC12_GPU_FLUSH_END_LIST);
#endif
				return;

			case 0xc000:
				if (READ_NEXT_WORD(&addr)) // cliptype
					m_clip.set(m_gfx_clip_x_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_x_shadowcopy + 320 - 1 + EP1C_CLIP_MARGIN,
							   m_gfx_clip_y_shadowcopy - EP1C_CLIP_MARGIN, m_gfx_clip_y_shadowcopy + 240 - 1 + EP1C_CLIP_MARGIN);
				else
					m_clip.set(0, 0x2000-1, 0, 0x1000-1);
				break;

			case 0x2000:
				g_epic12_blitter_commands++;
				addr -= 2;
				gfx_upload(&addr);
				break;

			case 0x1000:
				g_epic12_blitter_commands++;
				addr -= 2;
				gfx_draw(&addr);
				break;

			default:
				//popmessage("GFX op = %04X", data);
#ifdef __PS3__
#if defined(EPIC12_SPU_BATCH_RENDER) && EPIC12_SPU_BATCH_RENDER
                epic12_spu_batch_flush();
#endif
				epic12_gpu_flush(EPIC12_GPU_FLUSH_OTHER);
#endif
				return;
		}
	}
}


void epic12_wait_blitterthread()
{
	epic12_wait_for_job(3);
	/* Host completion is not guest-time completion. Keep pending busy time
	 * across presentation and state scans; only guest events may end it. */
#if !defined(__PS3__)
	m_blitter_busy = 0;
	sh4_clear_cave_blitter_delay_timer();
#endif
}

static void gfx_exec_write(UINT32 data)
{
//	if ( ACCESSING_BITS_0_7 )
	{
		if (data & 1)
		{
			epic12_wait_for_job(2);
			g_epic12_blitter_commands++;

			m_gfx_clip_x_shadowcopy = m_gfx_clip_x;
			m_gfx_clip_y_shadowcopy = m_gfx_clip_y;

			// Create a copy of the blit list so we can safely thread it.
			// Copying the Blitter operations will also estimate the delay needed for processing.
			m_blit_delay_ns = 0;
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
			m_ram16_copy = m_ram16;
			epic12_command_mask = m_main_rammask;
			const UINT32 command_bytes = gfx_create_shadow_copy();
			const bool immutable = epic12_snapshot_copy(epic12_commands,sizeof(epic12_commands),
				m_ram16,m_main_rammask,m_gfx_addr & 0x1fffffff,command_bytes);
			if (immutable) {
				m_ram16_copy = epic12_commands;
				epic12_command_mask = sizeof(epic12_commands)-1;
			}
#else
			gfx_create_shadow_copy();
#endif

			m_gfx_addr_shadowcopy = m_gfx_addr;

			if (m_delay_method) // old method
			{
				if (epic12_device_blit_delay && m_delay_scale)
				{
					int delay = epic12_device_blit_delay*(15 * m_delay_scale / 50);
					INT32 cycles = (INT32)((double)((double)delay / 1000000000) * sh4_get_cpu_speed());

					//bprintf(0, _T("old_blitter_delay  %d   cycles  %d\n"),delay, cycles);

					if (cycles > 0) {
						m_blitter_busy = 1;
						sh4_set_cave_blitter_delay_timer(cycles);
					} else {
						m_blitter_busy = 0;
						sh4_clear_cave_blitter_delay_timer();
					}
				}
				else
				{
					m_blitter_busy = 0;
					sh4_clear_cave_blitter_delay_timer();
				}
			} else {  // new method (buffis)
				// Every EP1C_VRAM_H_LINE_PERIOD_NANOSEC, the Blitter will block other operations, due
				// to fetching a horizontal line from VRAM for output.
				m_blit_delay_ns += (m_blit_delay_ns / EP1C_VRAM_H_LINE_PERIOD_NANOSEC) * EP1C_VRAM_H_LINE_DURATION_NANOSEC;

				// Check if Blitter takes longer than a frame to render.
				// In practice, there's a bit less time than this to allow for lack of slowdown but
				// for debugging purposes this is an ok approximation.
				//if (m_blit_delay_ns > EP1C_FRAME_DURATION_NANOSEC)
				//	LOGDBG("Blitter delay! Blit duration %lld ns.\n", m_blit_delay_ns);

				INT32 cycles = (INT32)((double)((double)m_blit_delay_ns / 1000000000) * sh4_get_cpu_speed());

				//bprintf(0, _T("new blit_delay  %I64d   cycles  %d\n"),m_blit_delay_ns, cycles);

				if (cycles > 0) {
					m_blitter_busy = 1;
					sh4_set_cave_blitter_delay_timer(cycles);
				} else {
					m_blitter_busy = 0;
					sh4_clear_cave_blitter_delay_timer();
				}
			}

			epic12_device_blit_delay = 0;
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
#if EPIC12_RSX_EXACT
            ++thready.synchronous;run_blitter_cb();
#else
            thready.notify(immutable);
#endif
#else
			thready.notify(); // run gfx_exec(), w/ threading if set (via dip option)
#endif
		}
	}
}

static void pal16_check_init()
{
#ifdef __PS3__
	return;
#else
	if (nBurnBpp < 3 && !pal16) {
		pal16 = (UINT16 *)BurnMalloc((1 << 24) * sizeof (UINT16));

		for (INT32 i = 0; i < (1 << 24); i++) {
			pal16[i] = BurnHighCol(i / 0x10000, (i / 0x100) & 0xff, i & 0xff, 0);
		}
	}
#endif
}

static void epic12_draw_screen16_24bpp()
{
	INT32 scrollx = -m_gfx_scroll_x;
	INT32 scrolly = -m_gfx_scroll_y;

#ifdef __PS3__
	static int s_epic12_draw_count = 0;
	if (s_epic12_draw_count < 10 || (!PS3_QUIET_FRAME_LOGS && (s_epic12_draw_count % 60) == 0)) {
		ps3_mem_diag_print("[EPIC12] draw_screen frame=%d bpp=%d scroll=(%d,%d)\n", s_epic12_draw_count, nBurnBpp, scrollx, scrolly);
	}
	s_epic12_draw_count++;
#endif

	UINT8  *dst = (UINT8  *)pBurnDraw;
	UINT32 *src = (UINT32 *)m_bitmaps;
	const INT32 heightmask = 0x1000 - 1;
	const INT32 widthmask  = 0x2000 - 1;

#if defined(__PS3__) && defined(EPIC12_PRESENT_PROFILE) && EPIC12_PRESENT_PROFILE
	if (epic12_present_profile_active) {
		++epic12_present_profile[16];
		if (nBurnBpp==2) epic12_present_profile[17]+=(unsigned)nScreenWidth*nScreenHeight;
		for(int y=0;nBurnBpp==2 && y<nScreenHeight;++y) {
			const UINT16 *row=epic12_get_read_row((y-scrolly)&heightmask);
			const unsigned x=(0u-(unsigned)scrollx)&widthmask;
			++epic12_present_profile[((uintptr_t)(row+x)&15)/2];
			++epic12_present_profile[8+(((uintptr_t)(dst+y*nScreenWidth*2)&15)/2)];
			if(x+(unsigned)nScreenWidth>8192)++epic12_present_profile[18];
			if((uintptr_t)row&15)++epic12_present_profile[19];
		}
	}
#endif

	for (INT32 y = 0; y < nScreenHeight; y++)
	{
#ifdef __PS3__
		UINT16 *s0 = epic12_get_read_row((y - scrolly) & heightmask);
#else
		UINT32 *s0 = &src[((y - scrolly) & heightmask) * 0x2000];
#endif
		INT32 sx;

		switch (nBurnBpp) {
			case 2: // 16bpp
#if defined(__PS3__) && defined(EPIC12_PRESENT_VMX) && EPIC12_PRESENT_VMX
				if(epic12_present_rgb565_row((UINT16*)dst,s0,
					(0u-(unsigned)scrollx)&widthmask,(unsigned)nScreenWidth)) {
					dst+=nScreenWidth*2;
					break;
				}
#endif
				for (INT32 x = 0; x < nScreenWidth; x++, dst += nBurnBpp)
				{
					sx = x - scrollx;
					#ifdef __PS3__
					{
						/* 1:5:5:5 VRAM word -> RGB565 */
						const UINT32 v = s0[sx & widthmask];
						PutPix(dst, (UINT16)(((v & 0x7c00) >> 10 << 11) |
						                     (((v & 0x03e0) >> 5) * 2 + ((v & 0x03e0) >> 9) << 5) |
						                     (v & 0x001f)));
					}
					#else
					PutPix(dst, pal16[s0[sx & widthmask]&((1<<24)-1)]);
					#endif
				}
				break;
			case 3: // 24bpp
				for (INT32 x = 0; x < nScreenWidth; x++, dst += nBurnBpp)
				{
					sx = x - scrollx;
					PutPix(dst, s0[sx & widthmask]);
				}
				break;
		}
	}
}

void epic12_draw_screen(UINT8 &recalc_palette)
{
	epic12_wait_for_job(4);
	/* Host completion is not guest-time completion. Keep pending busy time
	 * across presentation and state scans; only guest events may end it. */
#if !defined(__PS3__)
	m_blitter_busy = 0;
	sh4_clear_cave_blitter_delay_timer();
#endif

	INT32 scrollx = -m_gfx_scroll_x;
	INT32 scrolly = -m_gfx_scroll_y;

	if (nBurnBpp != 4) {
		if (recalc_palette) {
			pal16_check_init();
			recalc_palette = 0;
		}

		epic12_draw_screen16_24bpp();
		return;
	}

	UINT32 *dst = (UINT32 *)pBurnDraw;
	UINT32 *src = (UINT32 *)m_bitmaps;
	const INT32 heightmask = 0x1000 - 1;
	const INT32 widthmask  = 0x2000 - 1;

	for (INT32 y = 0; y < nScreenHeight; y++)
	{
#ifdef __PS3__
		UINT16 *s0 = epic12_get_read_row((y - scrolly) & heightmask);
#else
		UINT32 *s0 = &src[((y - scrolly) & heightmask) * 0x2000];
#endif
		UINT32 *d0 = dst + (y * nScreenWidth);
		INT32 sx;
		for (INT32 x = 0; x < nScreenWidth; x+=16)
		{
			sx = x - scrollx;
			d0[x + 0] = epic12_in16_to_argb(s0[((sx + 0)) & widthmask]);
			d0[x + 1] = epic12_in16_to_argb(s0[((sx + 1)) & widthmask]);
			d0[x + 2] = epic12_in16_to_argb(s0[((sx + 2)) & widthmask]);
			d0[x + 3] = epic12_in16_to_argb(s0[((sx + 3)) & widthmask]);
			d0[x + 4] = epic12_in16_to_argb(s0[((sx + 4)) & widthmask]);
			d0[x + 5] = epic12_in16_to_argb(s0[((sx + 5)) & widthmask]);
			d0[x + 6] = epic12_in16_to_argb(s0[((sx + 6)) & widthmask]);
			d0[x + 7] = epic12_in16_to_argb(s0[((sx + 7)) & widthmask]);
			d0[x + 8] = epic12_in16_to_argb(s0[((sx + 8)) & widthmask]);
			d0[x + 9] = epic12_in16_to_argb(s0[((sx + 9)) & widthmask]);
			d0[x +10] = epic12_in16_to_argb(s0[((sx +10)) & widthmask]);
			d0[x +11] = epic12_in16_to_argb(s0[((sx +11)) & widthmask]);
			d0[x +12] = epic12_in16_to_argb(s0[((sx +12)) & widthmask]);
			d0[x +13] = epic12_in16_to_argb(s0[((sx +13)) & widthmask]);
			d0[x +14] = epic12_in16_to_argb(s0[((sx +14)) & widthmask]);
			d0[x +15] = epic12_in16_to_argb(s0[((sx +15)) & widthmask]);
		}
	}
}



// 0x18000000 - 0x18000057

UINT32 epic12_blitter_read(UINT32 offset)
{
	switch (offset)
	{
		case 0x10:
			if (m_blitter_busy)
			{
				if (sleep_on_busy) {
					Sh3BurnCycles(m_burn_cycles);
				}
				return 0x00000000;
			}
			else
				return 0x00000010;

		case 0x24:
			return 0xffffffff;

		case 0x28:
			return 0xffffffff;

		case 0x50:
			return *dips;

		default:
			//logerror("unknownblitter_r %08x %08x\n", offset*4, mem_mask);
			break;

	}
	return 0;
}


void epic12_blitter_write(UINT32 offset, UINT32 data)
{
	switch (offset)
	{
		case 0x04:
			gfx_exec_write(data);
			break;

		case 0x08:
			m_gfx_addr = data & 0xffffff;
			break;

		case 0x14:
			m_gfx_scroll_x = data;
			break;

		case 0x18:
			m_gfx_scroll_y = data;
			break;

		case 0x40:
			m_gfx_clip_x = data;
			break;

		case 0x44:
			m_gfx_clip_y = data;
			break;
	}
}

void epic12_scan(INT32 nAction, INT32 *pnMin)
{
	epic12_wait_for_job(5);
	/* Host completion is not guest-time completion. Keep pending busy time
	 * across presentation and state scans; only guest events may end it. */
#if !defined(__PS3__)
	m_blitter_busy = 0;
	sh4_clear_cave_blitter_delay_timer();
#endif

	SCAN_VAR(m_gfx_addr);
//	SCAN_VAR(m_gfx_addr_shadowcopy); // probably not needed!
	SCAN_VAR(m_gfx_scroll_x);
	SCAN_VAR(m_gfx_scroll_y);
	SCAN_VAR(m_gfx_clip_x);
	SCAN_VAR(m_gfx_clip_y);
//	SCAN_VAR(m_gfx_clip_x_shadowcopy);
//	SCAN_VAR(m_gfx_clip_y_shadowcopy);
	SCAN_VAR(epic12_device_blit_delay);
	SCAN_VAR(m_delay_scale);
	SCAN_VAR(m_blitter_busy);
	SCAN_VAR(m_blit_delay_ns);
	SCAN_VAR(m_blit_idle_op_bytes);

	if (~nAction & ACB_RUNAHEAD) {
#ifdef __PS3__
		for (int s = 0; s < EPIC12_SLAB_COUNT; s++) {
			if ((nAction & ACB_WRITE) && !epic12_slabs[s]) {
				ps3_mem_diag_set_next_label("epic12_vram");
				epic12_slabs[s] = (UINT16*)BurnMalloc(EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(UINT16));
				if (epic12_slabs[s]) {
					UINT32 base = s * EPIC12_SLAB_LINES;
					for (UINT32 r = 0; r < EPIC12_SLAB_LINES; r++) {
						epic12_row_ptrs[base + r] = epic12_slabs[s] + (r * EPIC12_LINE_WIDTH);
					}
#if defined(EPIC12_CACHE_SPU_ROWS)
					++epic12_row_generation;
#endif
				}
			}
			UINT16 *ptr = epic12_slabs[s] ? epic12_slabs[s] : epic12_scratch_slab;
			if (ptr) {
				ScanVar(ptr, EPIC12_SLAB_LINES * EPIC12_LINE_WIDTH * sizeof(*ptr), "epic12 slab");
			}
		}
#else
		ScanVar(m_bitmaps, m_gfx_size * 4, "epic12 vram");
#endif
	}
	thready.scan();
}

extern "C" int cv1k_get_frame_nonzero_pixels(void)
{
	if (!pBurnDraw) return 0;
	UINT16 *pix = (UINT16 *)pBurnDraw;
	int nz = 0;
	int total = nScreenWidth * nScreenHeight;
	for (int i = 0; i < total; ++i) {
		if (pix[i] != 0) nz++;
	}
	return nz;
}

extern "C" unsigned epic12_get_blitter_commands(void)
{
#if EPIC12_RSX_EXACT
    epic12_rsx_diag();
#endif
	return g_epic12_blitter_commands;
}

extern "C" double cv1k_get_frame_nonzero_ratio(void)
{
	if (!pBurnDraw || nScreenWidth <= 0 || nScreenHeight <= 0) return 0.0;
	int total = nScreenWidth * nScreenHeight;
	int nz = cv1k_get_frame_nonzero_pixels();
	return ((double)nz / (double)total) * 100.0;
}

extern "C" void cv1k_dump_frame_ppm(const char *path)
{
	if (!pBurnDraw || nScreenWidth <= 0 || nScreenHeight <= 0) return;
	FILE *fp = fopen(path, "wb");
	if (!fp) return;
	fprintf(fp, "P6\n%d %d\n255\n", nScreenWidth, nScreenHeight);
	int total = nScreenWidth * nScreenHeight;
	if (nBurnBpp == 2) {
		const UINT16 *pix = (const UINT16 *)pBurnDraw;
		for (int i = 0; i < total; ++i) {
			UINT16 p = pix[i];
			UINT8 r = (UINT8)(((p >> 11) & 0x1f) * 255 / 31);
			UINT8 g = (UINT8)(((p >> 5) & 0x3f) * 255 / 63);
			UINT8 b = (UINT8)((p & 0x1f) * 255 / 31);
			fputc(r, fp); fputc(g, fp); fputc(b, fp);
		}
	} else if (nBurnBpp == 4) {
		const UINT32 *pix = (const UINT32 *)pBurnDraw;
		for (int i = 0; i < total; ++i) {
			UINT32 p = pix[i];
			UINT8 r = (UINT8)((p >> 16) & 0xff);
			UINT8 g = (UINT8)((p >> 8) & 0xff);
			UINT8 b = (UINT8)(p & 0xff);
			fputc(r, fp); fputc(g, fp); fputc(b, fp);
		}
	}
	fclose(fp);
}

