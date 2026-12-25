/* ported from mame 0.155 */
/*
Copyright (c) 1997-2015 Nicola Salmoria and the MAME team
Redistributions may not be sold, nor may they be used in a commercial product or activity.
*/
/*****************************************************************************
 *
 *   sh4.c
 *   Portable Hitachi SH-4 (SH7750 family) emulator
 *
 *   By R. Belmont, based on sh2.c by Juergen Buchmueller, Mariusz Wojcieszek,
 *      Olivier Galibert, Sylvain Glaize, and James Forshaw.
 *
 *
 *   TODO: FPU
 *         DMA
 *         on-board peripherals
 *
 *   DONE: boot/reset setup
 *         64-bit data bus
 *         banked registers
 *         additional registers for supervisor mode
 *         FPU status and data registers
 *         state save for the new registers
 *         interrupts
 *         store queues
 *
 *****************************************************************************/

#include "burnint.h"
#if SH3_BATTLE_CODE_TRACK || SH3_BATTLE_PAGE_CACHE
#include "sh3_battle_code_cache.h"
#else
#define sh3_battle_code_write(a,s) ((void)0)
#define sh3_battle_code_invalidate_all() ((void)0)
#endif
#if defined(_XBOX)
#include "salvia_cv1k_probe.h"
#endif
#ifndef SALVIA_CV1K_PROBE
#define SALVIA_CV1K_PROBE 0
#endif
#include "sh4_intf.h"
#ifdef __PS3__
static void sh3_trace_pc(UINT32 pc, UINT32 op);
#endif
#ifdef __PS3__
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#endif
#ifdef __PS3__
#include "ps3_memory_pool.h"
#endif
#include <stddef.h>
#include "sh4.h"
#include "sh4regs.h"
#include "sh4comn.h"
#include "sh3comn.h"
#include "sh4dmac.h"
#include "sh4tmu.h"

#if defined(__PS3__) && defined(CV1K_GAME_MMPORK)
static unsigned mmpork_tmu0_underflows, mmpork_tmu0_irq_entries;
#endif
#include "math.h"

#ifdef SH3_STATIC_REC
extern "C" void sh3_dump_misses(void);
#endif

#define COMBINE_DATA(varptr)		(*(varptr) = (*(varptr) & ~mem_mask) | (data & mem_mask))

static int c_md2;
static int c_md1;
static int c_md0;
static int c_md6;
static int c_md4;
static int c_md3;
static int c_md5;
static int c_md7;
static int c_md8;
static int c_clock;

// The PPC backend and the interpreter share this register file. Guest state is
// still scanned field by field, so existing save states retain their layout.
#if defined(_XBOX) || defined(SH3_PPC_DRC_TEST) || (defined(__PS3__) && !defined(__PSL1GHT__))
#define SH3_PPC_DRC 1
struct Sh3PpcState {
 UINT32 r[16], pc, ppc, pr, sr, gbr, mach, macl, ea, delay;
 INT32 icount, total;
 UINT8 **read_map, **write_map;
 // Optional board-declared RAM window behind a read handler. Long reads at
 // the watched address still use the handler (CV1000's idle-loop shortcut).
 UINT8 *read_mirror;
 UINT32 mirror_page, mirror_watch, mirror_handler;
 // Host copy of the registered RAM window base. A driver field, never scanned:
 // the generated code keeps it in r4 so a translated access does not rebuild
 // the 32-bit host pointer, and every registration or mapping change revokes
 // the code before this can go stale.
 UINT8 *ram_base;
 // Host pointer to the write stamps (sh3_drc_ppc.h), another driver field the
 // generated stores read through this structure. NULL unless the diagnostics
 // build compiles the mechanism in.
 UINT8 *code_stamp;
 UINT8 *fastmem_base;
 UINT32 last_block_entry;
 UINT32 *drc_read_table;
 UINT32 *drc_write_table;
 UINT32 drc_watch_ptr;
};
static Sh3PpcState sh3_ppc_state;
// Driver-owned idle configuration, used by servicing and diagnostics. Never scanned
// or embedded into generated instructions. The mirror lifecycle revokes it.
static const UINT32 *sh3_idle_watch_ram, *sh3_idle_watch_pc;
// Optional board-declared device reads. Configuration is not guest state.
struct Sh3DrcDeviceRead {
 UINT32 address, handler;
 pSh3ReadLongHandler callback;
};
static Sh3DrcDeviceRead sh3_device_reads[2];
#define m_r sh3_ppc_state.r
#define m_pc sh3_ppc_state.pc
#define m_ppc sh3_ppc_state.ppc
#define m_pr sh3_ppc_state.pr
#define m_sr sh3_ppc_state.sr
#define m_gbr sh3_ppc_state.gbr
#define m_mach sh3_ppc_state.mach
#define m_macl sh3_ppc_state.macl
#define m_ea sh3_ppc_state.ea
#define m_delay sh3_ppc_state.delay
#define m_sh4_icount sh3_ppc_state.icount
#define sh3_total_cycles sh3_ppc_state.total
static void sh3_drc_reset();
static void sh3_drc_exit();
static void sh3_drc_invalidate_ram();
static void sh3_drc_mapping_changed(UINT32 start, UINT32 end, INT32 type);
#if SALVIA_CV1K_STAMP_PROBE
// Write-stamp hook for the interpreter's three write primitives, which are the
// only interpreted route into RAM (and the DMAC's and the cheat path's route).
static void sh3_drc_stamp_mark(UINT32 addr);
#endif
#else
static UINT32 m_r[16], m_pc, m_ppc, m_pr, m_sr, m_gbr;
static UINT32 m_mach, m_macl, m_ea, m_delay;
static INT32 m_sh4_icount, sh3_total_cycles;
static void sh3_drc_reset() {}
static void sh3_drc_exit() {}
#if SALVIA_CV1K_STAMP_PROBE
static void sh3_drc_stamp_mark(UINT32) {}
#endif
void Sh3SetDrc(INT32) {}
void Sh3SetDrcReadMirror(UINT8*, UINT32, UINT32, INT32) {}
void Sh3SetDrcIdleWatch(const UINT32*, const UINT32*) {}
void Sh3SetDrcDeviceRead(INT32, UINT32, INT32) {}
INT32 Sh3SetDrcRam(UINT8*, UINT32, UINT32, UINT32) { return 0; }
bool Sh3DrcPreallocate(void) { return false; }
INT32 Sh3FastmemInit(UINT32, UINT32, UINT8**, UINT8**) { return 0; }
void Sh3FastmemExit(void) {}
#endif

static UINT32  m_spc;
static UINT32  m_ssr;
static UINT32  m_vbr;
static UINT32  m_rbnk[2][8];
static UINT32  m_sgr;
static UINT32  m_fr[16];
static UINT32  m_xf[16];
static UINT32  m_cpu_off;
static UINT32  m_pending_irq;
static UINT32  m_test_irq;
static UINT32  m_fpscr;
static UINT32  m_fpul;
static UINT32  m_dbr;

static UINT32  m_exception_priority[128];
static int     m_exception_requesting[128];

static UINT32  m_irq_line_state[17];

// sh4 internal
static UINT32 m_m[16384];

// timer regs handled manually for reuse
static UINT32 m_SH4_TSTR;
static UINT32 m_SH4_TCNT0;
static UINT32 m_SH4_TCNT1;
static UINT32 m_SH4_TCNT2;
static UINT32 m_SH4_TCR0;
static UINT32 m_SH4_TCR1;
static UINT32 m_SH4_TCR2;
static UINT32 m_SH4_TCOR0;
static UINT32 m_SH4_TCOR1;
static UINT32 m_SH4_TCOR2;
static UINT32 m_SH4_TOCR;
static UINT32 m_SH4_TCPR2;

// INTC regs
static UINT32 m_SH4_IPRA;

static UINT32 m_SH4_IPRC;

// DMAC regs
static UINT32 m_SH4_SAR0;
static UINT32 m_SH4_SAR1;
static UINT32 m_SH4_SAR2;
static UINT32 m_SH4_SAR3;

static UINT32 m_SH4_DAR0;
static UINT32 m_SH4_DAR1;
static UINT32 m_SH4_DAR2;
static UINT32 m_SH4_DAR3;

static UINT32 m_SH4_CHCR0;
static UINT32 m_SH4_CHCR1;
static UINT32 m_SH4_CHCR2;
static UINT32 m_SH4_CHCR3;

static UINT32 m_SH4_DMATCR0;
static UINT32 m_SH4_DMATCR1;
static UINT32 m_SH4_DMATCR2;
static UINT32 m_SH4_DMATCR3;

static UINT32 m_SH4_DMAOR;

static UINT32  m_nmi_line_state;

static UINT32  m_sleep_mode;

static int     m_frt_input;
static int     m_irln;
static int     m_internal_irq_level;
static int     m_internal_irq_vector;

/*emu_timer *m_dma_timer[4];
emu_timer *m_refresh_timer;
emu_timer *m_rtc_timer;
emu_timer *m_timer[3];*/

static UINT32  m_refresh_timer_base;
static int     m_dma_timer_active[4];
static UINT32  m_dma_source[4];
static UINT32  m_dma_destination[4];
static UINT32  m_dma_count[4];
static int     m_dma_wordsize[4];
static int     m_dma_source_increment[4];
static int     m_dma_destination_increment[4];
static int     m_dma_mode[4];

static int     m_is_slave;
static int     m_cpu_clock;
static int     m_bus_clock;
static int     m_pm_clock;

static int	   m_pm_divider; // clock divider of timer unit

// for scaling up to the prescaler of timer unit when using cpu rate selection
// see notes in Sh3SetClockCV1k
#define ratio_multi 100000 // float -> int, format ii.fffff  (for speed)
static int     m_ratio;
static int     m_ratio_rev;

static int     m_fpu_sz;
static int     m_fpu_pr;
static int     m_ioport16_pullup;
static int     m_ioport16_direction;
static int     m_ioport4_pullup;
static int     m_ioport4_direction;

//static void    (*m_ftcsr_read_callback)(UINT32 data);

/* This MMU simulation is good for the simple remap used on Naomi GD-ROM SQ access *ONLY* */
static UINT32  m_sh4_tlb_address[64];
static UINT32  m_sh4_tlb_data[64];
static UINT8   m_sh4_mmu_enabled;

static int     m_cpu_type;

// sh3 internal
static UINT32  m_sh3internal_upper[0x3000/4];
static UINT32  m_sh3internal_lower[0x1000];


static INT32   sh3_end_run;

static UINT32  area_last = 0;
static UINT32  area_cur = 0;
static UINT32  area_write = 0;

// Wait state config (WCR2 -> AreaWS[7]) - see sh3comn.c
#define EAT(c) { m_sh4_icount -= c; sh3_total_cycles += c; }
static INT32  AreaWS1[7];
static INT32  AreaWS2[7];
//extern int counter;
#if 0
static inline void WaitState(UINT32 a, UINT32 is_write) {
	// causes too much game-lag, perhaps I messed up the impl?
	extern int counter; // enabled via-debug counter (m/n keys in fbneo)
	if (counter) {
		area_cur = a & 0xff000000;
		if (area_cur != area_last || area_write != is_write) {
			EAT(AreaWS1[a >> (24+2)]);
		}
		area_last = area_cur;
		area_write = is_write;
	}
}
#else
#define WaitState
#endif

// logging stuff
static TCHAR *tag() { static TCHAR id[10] = _T("sh-3\0"); return &id[0]; }
#define logerror //(s, ...) bprintf(0, _T(s), __VA_ARGS__);
#define fatalerror(s, ...) bprintf(0, _T(s), __VA_ARGS__);
#define INPUT_LINE_NMI 0x20
#define CLEAR_LINE 0
#ifdef LSB_FIRST
#define NATIVE_ENDIAN_VALUE_LE_BE(le, be) (le)
#else
#define NATIVE_ENDIAN_VALUE_LE_BE(le, be) (be)
#endif

// timer granularity speedhack
static INT32 timer_granularity = 0;

void Sh3SetTimerGranularity(INT32 timergransh)
{
	timer_granularity = timergransh;
}

//-- timer jibbajabba --------------------+1
// simple timer system -dink 2019, v2 (2022-upgreydde ver.)
struct sh4_dtimer
{
	INT32 running;
	UINT32 time_trig;
	UINT32 time_current;
	INT32 timer_param;
	INT32 timer_prescaler;
	UINT32 prescale_counter;
	INT32 retrig;
	void (*timer_exec)(int);

	void scan() {
		SCAN_VAR(running);
		SCAN_VAR(time_trig);
		SCAN_VAR(time_current);
		SCAN_VAR(timer_param);
		SCAN_VAR(timer_prescaler);
		SCAN_VAR(prescale_counter);
		SCAN_VAR(retrig);
	}

	void start(UINT32 trig_at, INT32 tparam, INT32 run_now, INT32 retrigger) {
		running = run_now;
		if (tparam != -1) timer_param = tparam;
		time_trig = trig_at;
		time_current = 0;
		//prescale_counter = 0; <-- not here!
		retrig = retrigger;
		//if (counter) bprintf(0, _T("timer %d START:  %d  cycles - running: %d\n"), timer_param, time_trig, running);
		//if (counter) bprintf(0, _T("timer %d   running %d - timeleft  %d  time_trig %d  time_current %d\n"), timer_param, running, time_trig - time_current, time_trig, time_current);
	}

	void init(INT32 tparam, void (*callback)(int)) {
		config(tparam, callback);
		reset();
	}

	void config(INT32 tparam, void (*callback)(int)) {
		timer_param = tparam;
		timer_exec = callback;
		timer_prescaler = 1 * ratio_multi;
	}

	void set_prescaler(INT32 prescale) {
		timer_prescaler = prescale;
	}

	void run_prescale(INT32 cyc) {
		prescale_counter += cyc * m_ratio;
		while (prescale_counter >= timer_prescaler) {
			// The prescaler keeps running even when the timer is stopped.
			// Consume whole ticks together, stopping at EVERY callback: it may
			// reload the timer, change its prescaler, or alter the remainder.
			if (!running) {
				prescale_counter %= timer_prescaler;
				return;
			}

			UINT32 ticks = 1;
			if (prescale_counter - timer_prescaler >= (UINT32)timer_prescaler)
				ticks = prescale_counter / timer_prescaler;

			// Check the first increment separately to preserve zero periods,
			// overdue timers and the UINT32 counter's wraparound behavior.
			const UINT32 until_event = (UINT32)(time_current + 1) >= time_trig
				? 1 : time_trig - time_current;
			// A zero distance here represents a full 2^32-tick wrap.
			if (until_event == 0 || ticks < until_event) {
				time_current += ticks;
				prescale_counter -= ticks * timer_prescaler;
				return;
			}

			prescale_counter -= until_event * timer_prescaler;
			time_current += until_event;
			if (retrig == 0) {
				running = 0;
			}
			if (timer_exec) {
#if SALVIA_CV1K_PROBE
				++salvia_cv1k_probe[11];
#endif
				timer_exec(timer_param);
			}
		}
	}

	void run(INT32 cyc) {
		if (running) {
			time_current += cyc;

			if (time_current >= time_trig) { // should be while (retrig needs this, not used by sh4)
				//if (counter) bprintf(0, _T("timer %d hits @ %d\n"), timer_param, time_current);

				if (retrig == 0) {
					running = 0;
					//time_trig = -1;
					//stop();
					//break;
				}
				if (timer_exec) {
#if SALVIA_CV1K_PROBE
					++salvia_cv1k_probe[11];
#endif
					timer_exec(timer_param); // NOTE: this cb _might_ re-start/init the timer!
				}
				//time_current -= time_trig;
			}
		}
	}

	void reset() {
		stop();
		prescale_counter = 0; // this must be free-running (only reset here!)
	}
	void stop() {
		running = 0;
		time_current = 0;
		timer_param = 0;
	}
	INT32 isrunning() {
		return running;
	}
	UINT32 timeleft() {
		return time_trig - time_current;
	}
};

static sh4_dtimer m_timer[3];
static sh4_dtimer m_dma_timer[4];
static sh4_dtimer cave_blitter_delay;

static void sh4_run_timers(INT32 cycles) {
	m_timer[0].run_prescale(cycles);
	m_timer[1].run_prescale(cycles);
	m_timer[2].run_prescale(cycles);

	m_dma_timer[0].run(cycles);
	m_dma_timer[1].run(cycles);
	m_dma_timer[2].run(cycles);
	m_dma_timer[3].run(cycles);

	cave_blitter_delay.run(cycles);
}

#if SH3_BATTLE_CACHED_DEADLINE
static inline void sh4_flush_cached_timers(int &pending)
{
    if (pending) {
        sh4_run_timers(pending);
        pending = 0;
    }
}
#endif

static void (*pCaveBlitterDelayFunc)(int);

void sh4_set_cave_blitter_delay_func(void (*pfunc)(int))
{
	pCaveBlitterDelayFunc = pfunc;
}

void sh4_set_cave_blitter_delay_timer(int cycles)
{
	cave_blitter_delay.start(cycles, -1, 1, 0);
}

void sh4_clear_cave_blitter_delay_timer()
{
	cave_blitter_delay.stop();
}

static void cave_blitter_delay_func(int param)
{
	if (pCaveBlitterDelayFunc) {
		pCaveBlitterDelayFunc(0);
	}
}

void Sh3SetClockCV1k(INT32 clock)
{
	c_clock = clock;
	bprintf(0, _T("Sh3SetClockCV1k:  %d   tmu prescale %d\n"), c_clock, m_pm_divider);

	// cpu rate change
	// scale-up using integer representing floating point (ii.fffff, 1 = 100000 (ratio_multi))
	//m_ratio_needed = m_pm_divider * ratio_multi;
	m_ratio = ((double)(12800000 * 8) / clock) * ratio_multi;
	m_ratio_rev = ((double)clock / (12800000 * 8)) * ratio_multi;
}

INT32 sh4_get_cpu_speed() {
	return c_clock;
}

INT32 Sh3Scan(INT32 nAction)
{
	SCAN_VAR(m_ppc);
	SCAN_VAR(m_pc);
	SCAN_VAR(m_spc);
	SCAN_VAR(m_pr);
	SCAN_VAR(m_sr);
	SCAN_VAR(m_ssr);
	SCAN_VAR(m_gbr);
	SCAN_VAR(m_vbr);
	SCAN_VAR(m_mach);
	SCAN_VAR(m_macl);
	SCAN_VAR(m_r);
	SCAN_VAR(m_rbnk);
	SCAN_VAR(m_sgr);
	SCAN_VAR(m_fr);
	SCAN_VAR(m_xf);
	SCAN_VAR(m_ea);
	SCAN_VAR(m_delay);
	SCAN_VAR(m_cpu_off);
	SCAN_VAR(m_pending_irq);
	SCAN_VAR(m_test_irq);
	SCAN_VAR(m_fpscr);
	SCAN_VAR(m_fpul);
	SCAN_VAR(m_dbr);

	SCAN_VAR(m_exception_priority);
	SCAN_VAR(m_exception_requesting);

	SCAN_VAR(m_irq_line_state);

	SCAN_VAR(m_m);

	SCAN_VAR(m_SH4_TSTR);
	SCAN_VAR(m_SH4_TCNT0);
	SCAN_VAR(m_SH4_TCNT1);
	SCAN_VAR(m_SH4_TCNT2);
	SCAN_VAR(m_SH4_TCR0);
	SCAN_VAR(m_SH4_TCR1);
	SCAN_VAR(m_SH4_TCR2);
	SCAN_VAR(m_SH4_TCOR0);
	SCAN_VAR(m_SH4_TCOR1);
	SCAN_VAR(m_SH4_TCOR2);
	SCAN_VAR(m_SH4_TOCR);
	SCAN_VAR(m_SH4_TCPR2);

	SCAN_VAR(m_SH4_IPRA);

	SCAN_VAR(m_SH4_IPRC);


	SCAN_VAR(m_SH4_SAR0);
	SCAN_VAR(m_SH4_SAR1);
	SCAN_VAR(m_SH4_SAR2);
	SCAN_VAR(m_SH4_SAR3);

	SCAN_VAR(m_SH4_DAR0);
	SCAN_VAR(m_SH4_DAR1);
	SCAN_VAR(m_SH4_DAR2);
	SCAN_VAR(m_SH4_DAR3);

	SCAN_VAR(m_SH4_CHCR0);
	SCAN_VAR(m_SH4_CHCR1);
	SCAN_VAR(m_SH4_CHCR2);
	SCAN_VAR(m_SH4_CHCR3);

	SCAN_VAR(m_SH4_DMATCR0);
	SCAN_VAR(m_SH4_DMATCR1);
	SCAN_VAR(m_SH4_DMATCR2);
	SCAN_VAR(m_SH4_DMATCR3);

	SCAN_VAR(m_SH4_DMAOR);

	SCAN_VAR(m_nmi_line_state);

	SCAN_VAR(m_sleep_mode);

	SCAN_VAR(m_frt_input);
	SCAN_VAR(m_irln);
	SCAN_VAR(m_internal_irq_level);
	SCAN_VAR(m_internal_irq_vector);

	SCAN_VAR(m_refresh_timer_base);
	SCAN_VAR(m_dma_timer_active);
	SCAN_VAR(m_dma_source);
	SCAN_VAR(m_dma_destination);
	SCAN_VAR(m_dma_count);
	SCAN_VAR(m_dma_wordsize);
	SCAN_VAR(m_dma_source_increment);
	SCAN_VAR(m_dma_destination_increment);
	SCAN_VAR(m_dma_mode);

	SCAN_VAR(m_sh4_icount);
	SCAN_VAR(m_is_slave);
	SCAN_VAR(m_cpu_clock);
	SCAN_VAR(m_bus_clock);
	SCAN_VAR(m_pm_clock);

	SCAN_VAR(m_pm_divider); // timer clock prescaler
	SCAN_VAR(m_ratio);

	SCAN_VAR(m_fpu_sz);
	SCAN_VAR(m_fpu_pr);
	SCAN_VAR(m_ioport16_pullup);
	SCAN_VAR(m_ioport16_direction);
	SCAN_VAR(m_ioport4_pullup);
	SCAN_VAR(m_ioport4_direction);

	SCAN_VAR(m_sh4_tlb_address);
	SCAN_VAR(m_sh4_tlb_data);
	SCAN_VAR(m_sh4_mmu_enabled);

	SCAN_VAR(m_sh3internal_upper);
	SCAN_VAR(m_sh3internal_lower);

	SCAN_VAR(sh3_total_cycles);

	SCAN_VAR(sh3_end_run);

	SCAN_VAR(AreaWS1);
	SCAN_VAR(AreaWS2);
	SCAN_VAR(area_last);
	SCAN_VAR(area_write);

	m_timer[0].scan();
	m_timer[1].scan();
	m_timer[2].scan();

	m_dma_timer[0].scan();
	m_dma_timer[1].scan();
	m_dma_timer[2].scan();
	m_dma_timer[3].scan();

	cave_blitter_delay.scan();

	if (nAction & ACB_WRITE) {
        sh3_drc_reset();
        sh3_battle_code_invalidate_all();
    }

	return 0;
}

//-- sh3 memory handler for Finalburn Neo ---------------------

#define SH3_BITS		(16)					// 16 = 0x10000 page size
#define SH3_PAGE_COUNT  (1 << (32 - SH3_BITS))	// Number of pages
#define SH3_SHIFT		(SH3_BITS)				// Shift value = page bits
#define SH3_PAGE_SIZE	(1 << SH3_BITS)			// Page size
#define SH3_PAGEM		(SH3_PAGE_SIZE - 1)
#define SH3_WADD		(SH3_PAGE_COUNT)		// Value to add for write section = Number of pages
#define SH3_MASK		(SH3_WADD - 1)

#define	SH3_MAXHANDLER	(8)

static UINT8 *MemMapR[SH3_PAGE_COUNT];
static UINT8 *MemMapW[SH3_PAGE_COUNT];
static UINT8 *MemMapF[SH3_PAGE_COUNT];
static pSh3ReadByteHandler ReadByte[SH3_MAXHANDLER];
static pSh3WriteByteHandler WriteByte[SH3_MAXHANDLER];
static pSh3ReadWordHandler ReadWord[SH3_MAXHANDLER];
static pSh3WriteWordHandler WriteWord[SH3_MAXHANDLER];
static pSh3ReadLongHandler ReadLong[SH3_MAXHANDLER];
static pSh3WriteLongHandler WriteLong[SH3_MAXHANDLER];

static pSh3ReadLongHandler ReadPort;
static pSh3WriteLongHandler WritePort;

static UINT32 __fastcall Sh3DummyReadLong(UINT32) { return 0; }
static void __fastcall Sh3DummyWriteLong(UINT32, UINT32) { }

static INT32 Sh3MapInit()
{
	//bprintf(0, _T("Init Sh3 MEMMAP\n"));
	memset(MemMapR, 0, sizeof(MemMapR));
	memset(MemMapW, 0, sizeof(MemMapW));
	memset(MemMapF, 0, sizeof(MemMapF));

	return 0;
}

INT32 Sh3MapMemory(UINT8* pMemory, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
#ifdef SH3_PPC_DRC
	sh3_drc_mapping_changed(nStart, nEnd, nType);
#endif
	UINT8* Ptr = pMemory - nStart;
	UINT8** pMemMapR = MemMapR + (nStart >> SH3_SHIFT);
	UINT8** pMemMapW = MemMapW + (nStart >> SH3_SHIFT);
	UINT8** pMemMapF = MemMapF + (nStart >> SH3_SHIFT);

	for (UINT64 i = (nStart & ~SH3_PAGEM); i <= nEnd; i += SH3_PAGE_SIZE, pMemMapR++, pMemMapW++, pMemMapF++) {
		if (nType & MAP_READ)	  pMemMapR[0] = Ptr + i;
		if (nType & MAP_WRITE)	  pMemMapW[0] = Ptr + i;
		if (nType & MAP_FETCHOP)  pMemMapF[0] = Ptr + i;
	}

	return 0;
}

INT32 Sh3MapHandler(uintptr_t nHandler, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
#ifdef SH3_PPC_DRC
	sh3_drc_mapping_changed(nStart, nEnd, nType);
#endif
	UINT8** pMemMapR = MemMapR + (nStart >> SH3_SHIFT);
	UINT8** pMemMapW = MemMapW + (nStart >> SH3_SHIFT);
	UINT8** pMemMapF = MemMapF + (nStart >> SH3_SHIFT);

	for (UINT64 i = (nStart & ~SH3_PAGEM); i <= nEnd; i += SH3_PAGE_SIZE, pMemMapR++, pMemMapW++, pMemMapF++) {
		if (nType & MAP_READ)	 pMemMapR[0] = (UINT8*)nHandler;
		if (nType & MAP_WRITE)	 pMemMapW[0] = (UINT8*)nHandler;
		if (nType & MAP_FETCHOP) pMemMapF[0] = (UINT8*)nHandler;
	}
	return 0;
}

INT32 Sh3SetReadPortHandler(pSh3ReadLongHandler pHandler)
{
	ReadPort = pHandler;
	return 0;
}

INT32 Sh3SetWritePortHandler(pSh3WriteLongHandler pHandler)
{
	WritePort = pHandler;
	return 0;
}

INT32 Sh3SetReadByteHandler(INT32 i, pSh3ReadByteHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetReadByteHandler called with invalid index %x\n"), i);
		return 1;
	}

#ifdef SH3_PPC_DRC
	if (sh3_ppc_state.mirror_handler == (UINT32)i) {
		sh3_ppc_state.read_mirror = NULL;
		sh3_drc_invalidate_ram();
	}
#endif
	ReadByte[i] = pHandler;
	return 0;
}

INT32 Sh3SetWriteByteHandler(INT32 i, pSh3WriteByteHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetWriteByteHandler called with invalid index %x\n"), i);
		return 1;
	}

	WriteByte[i] = pHandler;
	return 0;
}

INT32 Sh3SetReadWordHandler(INT32 i, pSh3ReadWordHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetReadWordHandler called with invalid index %x\n"), i);
		return 1;
	}

#ifdef SH3_PPC_DRC
	if (sh3_ppc_state.mirror_handler == (UINT32)i) {
		sh3_ppc_state.read_mirror = NULL;
		sh3_drc_invalidate_ram();
	}
#endif
	ReadWord[i] = pHandler;
	return 0;
}

INT32 Sh3SetWriteWordHandler(INT32 i, pSh3WriteWordHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetWriteWordHandler called with invalid index %x\n"), i);
		return 1;
	}

	WriteWord[i] = pHandler;
	return 0;
}

INT32 Sh3SetReadLongHandler(INT32 i, pSh3ReadLongHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetReadLongHandler called with invalid index %x\n"), i);
		return 1;
	}

#ifdef SH3_PPC_DRC
	if (sh3_ppc_state.mirror_handler == (UINT32)i) {
		sh3_ppc_state.read_mirror = NULL;
		sh3_drc_invalidate_ram();
	}
#endif
	ReadLong[i] = pHandler;
	return 0;
}

INT32 Sh3SetWriteLongHandler(INT32 i, pSh3WriteLongHandler pHandler)
{
	if (i >= SH3_MAXHANDLER) {
		bprintf(PRINT_ERROR, _T("Sh3SetWriteLongHandler called with invalid index %x\n"), i);
		return 1;
	}

	WriteLong[i] = pHandler;
	return 0;
}

UINT32 Sh3GetPC(int)
{
	return (m_delay) ? (m_delay & AM) : (m_pc & AM);
}

void Sh3BurnUntilInt()
{
	m_cpu_off = 1;
}

void Sh3RunEnd()
{
	bprintf(PRINT_ERROR, _T("Sh3RunEnd() disabled (for speed)\n"));
	sh3_end_run = 1;
}

INT32 Sh3TotalCycles()
{
	return sh3_total_cycles;
}

void Sh3NewFrame()
{
	sh3_total_cycles = 0;
}

void Sh3BurnCycles(INT32 cycles)
{
	m_sh4_icount -= cycles;
	sh3_total_cycles += cycles;
}

INT32 Sh3GetRemainingCycles()
{
	return m_sh4_icount;
}

INT32 Sh3Idle(INT32 cycles)
{
	m_sh4_icount -= cycles;
	sh3_total_cycles += cycles;

	return cycles;
}

static UINT8 __fastcall Sh3LowerReadByte(UINT32 a)
{
	return sh3_internal_r((a - SH3_LOWER_REGBASE)>>2, (0xff << (((~a) & 3)*8))) >> (((~a) & 3)*8);
}

static UINT16 __fastcall Sh3LowerReadWord(UINT32 a)
{
	return sh3_internal_r((a - SH3_LOWER_REGBASE)>>2, (0xffff << (((~a) & 2)*8))) >> (((~a) & 2)*8);
}

static UINT32 __fastcall Sh3LowerReadLong(UINT32 a)
{
	return sh3_internal_r((a - SH3_LOWER_REGBASE)>>2, 0xffffffff);
}

static void __fastcall Sh3LowerWriteByte(UINT32 a, UINT8 d)
{
	sh3_internal_w((a - SH3_LOWER_REGBASE)>>2, d << (((~a) & 3)*8), (0xff << (((~a) & 3)*8)));
}

static void __fastcall Sh3LowerWriteWord(UINT32 a, UINT16 d)
{
	sh3_internal_w((a - SH3_LOWER_REGBASE)>>2, d << (((~a) & 2)*8), (0xffff << (((~a) & 2)*8)));
}

static void __fastcall Sh3LowerWriteLong(UINT32 a, UINT32 d)
{
	sh3_internal_w((a - SH3_LOWER_REGBASE)>>2, d, 0xffffffff);
}

static UINT8 __fastcall Sh3UpperReadByte(UINT32 a)
{
	return sh3_internal_high_r((a - SH3_UPPER_REGBASE)>>2, (0xff << (((~a) & 3)*8))) >> (((~a) & 3)*8);
}

static UINT16 __fastcall Sh3UpperReadWord(UINT32 a)
{
	return sh3_internal_high_r((a - SH3_UPPER_REGBASE)>>2, (0xffff << (((~a) & 2)*8))) >> (((~a) & 2)*8);
}

static UINT32 __fastcall Sh3UpperReadLong(UINT32 a)
{
	return sh3_internal_high_r((a - SH3_UPPER_REGBASE)>>2, 0xffffffff);
}

static void __fastcall Sh3UpperWriteByte(UINT32 a, UINT8 d)
{
	sh3_internal_high_w((a - SH3_UPPER_REGBASE)>>2, d << (((~a) & 3)*8), (0xff << (((~a) & 3)*8)));
}

static void __fastcall Sh3UpperWriteWord(UINT32 a, UINT16 d)
{
	sh3_internal_high_w((a - SH3_UPPER_REGBASE)>>2, d << (((~a) & 2)*8), (0xffff << (((~a) & 2)*8)));
}

static void __fastcall Sh3UpperWriteLong(UINT32 a, UINT32 d)
{
	sh3_internal_high_w((a - SH3_UPPER_REGBASE)>>2, d, 0xffffffff);
}

static inline void WB(UINT32 A, UINT8 V); // forward
static inline UINT8 RB(UINT32 A); // forward

static void cheat_write(UINT32 a, UINT8 d)
{
	WB(a, d);
}

static UINT8 cheat_read(UINT32 a)
{
	return RB(a);
}

void Sh3CheatSetIRQLine(INT32 cpunum, INT32 line, INT32 state)
{
	Sh3SetIRQLine(line, state);
}

cpu_core_config sh3Config =
{
	"sh3",
	Sh3Open,
	Sh3Close,
	cheat_read,
	cheat_write,
	Sh3GetActive,
	Sh3TotalCycles,
	Sh3NewFrame,
	Sh3Idle,
	Sh3CheatSetIRQLine,
	Sh3Run,
	Sh3RunEnd,
	Sh3Reset,
	Sh3Scan,
	Sh3Exit,
	0x1000000,
	0
};

void Sh3Init(INT32 num, INT32 hz, char md0, char md1, char md2, char md3, char md4, char md5, char md6, char md7, char md8 )
{
	if (num != 0) {
		bprintf(0, _T("--- Sh3Init(): only supports single cpu.\n"));
		return;
	}

	bprintf(0, _T("--  sh3 init @ %dhz\n"), hz);

	c_clock = hz;

	m_cpu_type = CPU_TYPE_SH3;

	c_md0 = md0; c_md1 = md1; c_md2 = md2; c_md3 = md3;
	c_md4 = md4; c_md5 = md5; c_md6 = md6; c_md7 = md7; c_md8 = md8;

	Sh3SetReadPortHandler(Sh3DummyReadLong);
	Sh3SetWritePortHandler(Sh3DummyWriteLong);

	Sh3SetDrcReadMirror(NULL, 0, 0, 0);
	Sh3SetDrcDeviceRead(0, 0, -1);
	Sh3SetDrcDeviceRead(1, 0, -1);
	Sh3MapInit();

	Sh3MapHandler(SH3_MAXHANDLER - 1, SH3_LOWER_REGBASE, SH3_LOWER_REGEND, MAP_READ | MAP_WRITE);
	Sh3MapHandler(SH3_MAXHANDLER - 2, SH3_UPPER_REGBASE, SH3_UPPER_REGEND, MAP_READ | MAP_WRITE);

	Sh3SetReadByteHandler (SH3_MAXHANDLER - 1, Sh3LowerReadByte);
	Sh3SetReadWordHandler (SH3_MAXHANDLER - 1, Sh3LowerReadWord);
	Sh3SetReadLongHandler (SH3_MAXHANDLER - 1, Sh3LowerReadLong);
	Sh3SetWriteByteHandler(SH3_MAXHANDLER - 1, Sh3LowerWriteByte);
	Sh3SetWriteWordHandler(SH3_MAXHANDLER - 1, Sh3LowerWriteWord);
	Sh3SetWriteLongHandler(SH3_MAXHANDLER - 1, Sh3LowerWriteLong);

	Sh3SetReadByteHandler (SH3_MAXHANDLER - 2, Sh3UpperReadByte);
	Sh3SetReadWordHandler (SH3_MAXHANDLER - 2, Sh3UpperReadWord);
	Sh3SetReadLongHandler (SH3_MAXHANDLER - 2, Sh3UpperReadLong);
	Sh3SetWriteByteHandler(SH3_MAXHANDLER - 2, Sh3UpperWriteByte);
	Sh3SetWriteWordHandler(SH3_MAXHANDLER - 2, Sh3UpperWriteWord);
	Sh3SetWriteLongHandler(SH3_MAXHANDLER - 2, Sh3UpperWriteLong);

	for (INT32 i = 0; i < 3; i++) {
		m_timer[i].init(i, sh4_timer_callback);
	}

	for (INT32 i = 0; i < 4; i++) {
		m_dma_timer[i].init(i | 0x10, sh4_dmac_callback); // "| 0x10" for timer logging
	}

	cave_blitter_delay.init(0 | 0x100, cave_blitter_delay_func); // "| 0x100" for timer logging

	sh4_set_cave_blitter_delay_func(NULL);

	sh4_parse_configuration();
	sh4_default_exception_priorities();
	m_irln = 15;
	m_test_irq = 0;

	Sh3SetClockCV1k(c_clock);

	CpuCheatRegister(0, &sh3Config);
}

void Sh3Exit()
{
#ifdef SH3_STATIC_REC
	sh3_dump_misses();
#endif
	sh3_drc_exit();
}

void Sh3Open(const INT32 i)
{
	if (i != 0) bprintf(0, _T("Sh3Open(%d): only supports single cpu, currently.\n"));
}

void Sh3Close()
{
}

INT32 Sh3GetActive()
{
	return 0;
}

/* Called for unimplemented opcodes */
static void TODO(const UINT16 opcode)
{
}

//static UINT8 *pr = NULL;

static inline UINT16 sh3_cpu_readop16(UINT32 A)
{
	WaitState(A, 0);

	UINT8 *pr = MemMapF[ A >> SH3_SHIFT ]; // fetch

	return *((UINT16 *)(pr + (A & SH3_PAGEM)));
}

static inline UINT8 RB(UINT32 A)
{
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 0);
	}

	UINT8 *pr = MemMapR[ A >> SH3_SHIFT ];
	if ( (uintptr_t)pr >= SH3_MAXHANDLER ) {
#ifdef LSB_FIRST
		A ^= 1;
#endif
		return pr[A & SH3_PAGEM];
	}
	return ReadByte[(uintptr_t)pr](A);
}

static inline UINT16 RW(UINT32 A)
{
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 0);
	}

	UINT8 *pr = MemMapR[ A >> SH3_SHIFT ];
	if ( (uintptr_t)pr >= SH3_MAXHANDLER ) {
#ifdef LSB_FIRST
	//	A ^= 2;
#endif
		//return (pr[A & SH3_PAGEM] << 8) | pr[(A & SH3_PAGEM) + 1];
		return *((UINT16 *)(pr + (A & SH3_PAGEM)));
	}
	return ReadWord[(uintptr_t)pr](A);
}

static inline UINT32 RL(UINT32 A)
{
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 0);
	}

	UINT8 *pr = MemMapR[ A >> SH3_SHIFT ];
	if ( (uintptr_t)pr >= SH3_MAXHANDLER ) {
		UINT32 V = *((UINT32 *)(pr + (A & SH3_PAGEM)));
#ifdef LSB_FIRST
		// Mapped memory contains native-endian 16-bit words. Only little-
		// endian hosts need to exchange the halves of a 32-bit SH3 access.
		V = (V << 16) | (V >> 16);
#endif
		return V;
	}
	return ReadLong[(uintptr_t)pr](A);
}

static inline void WB(UINT32 A, UINT8 V)
{
    sh3_battle_code_write(A,1);
#if SALVIA_CV1K_STAMP_PROBE
	sh3_drc_stamp_mark(A);
#endif
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 1);
	}

	UINT8 *pr = MemMapW[ A >> SH3_SHIFT ];
	if ((uintptr_t)pr >= SH3_MAXHANDLER) {
#ifdef LSB_FIRST
	    A ^= 1;
#endif
		pr[A & SH3_PAGEM] = (UINT8)V;
		return;
	}
	WriteByte[(uintptr_t)pr](A, V);
}

static inline void WW(UINT32 A, UINT16 V)
{
    sh3_battle_code_write(A,2);
#if SALVIA_CV1K_STAMP_PROBE
	sh3_drc_stamp_mark(A);
#endif
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 1);
	}

	UINT8 *pr = MemMapW[ A >> SH3_SHIFT ];
	if ((uintptr_t)pr >= SH3_MAXHANDLER) {
#ifdef LSB_FIRST
	 //   A ^= 2;
#endif
		*((UINT16 *)(pr + (A & SH3_PAGEM))) = (UINT16)V;
		return;
	}
	WriteWord[(uintptr_t)pr](A, V);
}

static inline void WL(UINT32 A, UINT32 V)
{
    sh3_battle_code_write(A,4);
#if SALVIA_CV1K_STAMP_PROBE
	sh3_drc_stamp_mark(A);
#endif
	if (A < 0xe0000000) {
		A &= AM;
		WaitState(A, 1);
	}

	UINT8 *pr = MemMapW[ A >> SH3_SHIFT ];
	if ((uintptr_t)pr >= SH3_MAXHANDLER) {
#ifdef LSB_FIRST
		V = (V << 16) | (V >> 16);
#endif
		*((UINT32 *)(pr + (A & SH3_PAGEM))) = (UINT32)V;
		return;
	}
	WriteLong[(uintptr_t)pr](A, V);
}

#include "sh4comn.inc"
#if defined(__PS3__) && defined(CV1K_GAME_MMPORK) && defined(SH3_STATIC_REC)
static void sh3_drc_log(const char *fmt, ...);
#endif
#include "sh3comn.inc"
#include "sh4tmu.inc"
#include "sh4dmac.inc"

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 1100  1       -
 *  ADD     Rm,Rn
 */
static inline void ADD(const UINT16 opcode)
{
	m_r[Rn] += m_r[Rm];
}

/*  code                 cycles  t-bit
 *  0111 nnnn iiii iiii  1       -
 *  ADD     #imm,Rn
 */
static inline void ADDI(const UINT16 opcode)
{
	m_r[Rn] += (INT32)(INT16)(INT8)(opcode&0xff);
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 1110  1       carry
 *  ADDC    Rm,Rn
 */
static inline void ADDC(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;
	UINT32 tmp0, tmp1;

	tmp1 = m_r[n] + m_r[m];
	tmp0 = m_r[n];
	m_r[n] = tmp1 + (m_sr & T);
	if (tmp0 > tmp1)
		m_sr |= T;
	else
		m_sr &= ~T;
	if (tmp1 > m_r[n])
		m_sr |= T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 1111  1       overflow
 *  ADDV    Rm,Rn
 */
static inline void ADDV(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;
	INT32 dest, src, ans;

	if ((INT32) m_r[n] >= 0)
		dest = 0;
	else
		dest = 1;
	if ((INT32) m_r[m] >= 0)
		src = 0;
	else
		src = 1;
	src += dest;
	m_r[n] += m_r[m];
	if ((INT32) m_r[n] >= 0)
		ans = 0;
	else
		ans = 1;
	ans += dest;
	if (src == 0 || src == 2)
	{
		if (ans == 1)
			m_sr |= T;
		else
			m_sr &= ~T;
	}
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0010 nnnn mmmm 1001  1       -
 *  AND     Rm,Rn
 */
static inline void AND(const UINT16 opcode)
{
	m_r[Rn] &= m_r[Rm];
}


/*  code                 cycles  t-bit
 *  1100 1001 iiii iiii  1       -
 *  AND     #imm,R0
 */
static inline void ANDI(const UINT16 opcode)
{
	m_r[0] &= (opcode&0xff);
}

/*  code                 cycles  t-bit
 *  1100 1101 iiii iiii  1       -
 *  AND.B   #imm,@(R0,GBR)
 */
static inline void ANDM(const UINT16 opcode)
{
	UINT32 temp;

	m_ea = m_gbr + m_r[0];
	temp = (opcode&0xff) & RB( m_ea );
	WB(m_ea, temp );
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  code                 cycles  t-bit
 *  1000 1011 dddd dddd  3/1     -
 *  BF      disp8
 */
static inline void BF(const UINT16 opcode)
{
	if ((m_sr & T) == 0)
	{
		INT32 disp = ((INT32)(opcode&0xff) << 24) >> 24;
		m_pc = m_ea = m_pc + disp * 2 + 2;
		m_sh4_icount -= 2;
		sh3_total_cycles += 2;
	}
}

/*  code                 cycles  t-bit
 *  1000 1111 dddd dddd  3/1     -
 *  BFS     disp8
 */
static inline void BFS(const UINT16 opcode)
{
	if ((m_sr & T) == 0)
	{
		INT32 disp = ((INT32)(opcode&0xff) << 24) >> 24;
		m_delay = m_pc;
		m_pc = m_ea = m_pc + disp * 2 + 2;
		m_sh4_icount--;
		sh3_total_cycles += 1;
	}
}

/*  code                 cycles  t-bit
 *  1010 dddd dddd dddd  2       -
 *  BRA     disp12
 */
static inline void BRA(const UINT16 opcode)
{
	INT32 disp = ((INT32)(opcode&0xfff) << 20) >> 20;

#if BUSY_LOOP_HACKS
	if (disp == -2)
	{
		UINT32 next_opcode = RW(m_ppc & AM);
		/* BRA  $
		 * NOP
		 */
		if (next_opcode == 0x0009) {
			m_sh4_icount %= 3;   /* cycles for BRA $ and NOP taken (3) */
		}
	}
#endif
	m_delay = m_pc;
	m_pc = m_ea = m_pc + disp * 2 + 2;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  code                 cycles  t-bit
 *  0000 mmmm 0010 0011  2       -
 *  BRAF    Rm
 */
static inline void BRAF(const UINT16 opcode)
{
	m_delay = m_pc;
	m_pc += m_r[Rn] + 2;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  code                 cycles  t-bit
 *  1011 dddd dddd dddd  2       -
 *  BSR     disp12
 */
static inline void BSR(const UINT16 opcode)
{
	INT32 disp = ((INT32)(opcode&0xfff) << 20) >> 20;

	m_pr = m_pc + 2;
	m_delay = m_pc;
	m_pc = m_ea = m_pc + disp * 2 + 2;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  code                 cycles  t-bit
 *  0000 mmmm 0000 0011  2       -
 *  BSRF    Rm
 */
static inline void BSRF(const UINT16 opcode)
{
	m_pr = m_pc + 2;
	m_delay = m_pc;
	m_pc += m_r[Rn] + 2;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  code                 cycles  t-bit
 *  1000 1001 dddd dddd  3/1     -
 *  BT      disp8
 */
static inline void BT(const UINT16 opcode)
{
	if ((m_sr & T) != 0)
	{
		INT32 disp = ((INT32)(opcode&0xff) << 24) >> 24;
		m_pc = m_ea = m_pc + disp * 2 + 2;
		m_sh4_icount -= 2;
		sh3_total_cycles += 2;
	}
}

/*  code                 cycles  t-bit
 *  1000 1101 dddd dddd  2/1     -
 *  BTS     disp8
 */
static inline void BTS(const UINT16 opcode)
{
	if ((m_sr & T) != 0)
	{
		INT32 disp = ((INT32)(opcode&0xff) << 24) >> 24;
		m_delay = m_pc;
		m_pc = m_ea = m_pc + disp * 2 + 2;
		m_sh4_icount--;
		sh3_total_cycles += 1;
	}
}

/*  code                 cycles  t-bit
 *  0000 0000 0010 1000  1       -
 *  CLRMAC
 */
static inline void CLRMAC(const UINT16 opcode)
{
	m_mach = 0;
	m_macl = 0;
}

/*  code                 cycles  t-bit
 *  0000 0000 0000 1000  1       -
 *  CLRT
 */
static inline void CLRT(const UINT16 opcode)
{
	m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0000  1       comparison result
 *  CMP_EQ  Rm,Rn
 */
static inline void CMPEQ(const UINT16 opcode)
{
	if (m_r[Rn] == m_r[Rm])
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0011  1       comparison result
 *  CMP_GE  Rm,Rn
 */
static inline void CMPGE(const UINT16 opcode)
{
	if ((INT32) m_r[Rn] >= (INT32) m_r[Rm])
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0111  1       comparison result
 *  CMP_GT  Rm,Rn
 */
static inline void CMPGT(const UINT16 opcode)
{
	if ((INT32) m_r[Rn] > (INT32) m_r[Rm])
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0110  1       comparison result
 *  CMP_HI  Rm,Rn
 */
static inline void CMPHI(const UINT16 opcode)
{
	if ((UINT32) m_r[Rn] > (UINT32) m_r[Rm])
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0010  1       comparison result
 *  CMP_HS  Rm,Rn
 */
static inline void CMPHS(const UINT16 opcode)
{
	if ((UINT32) m_r[Rn] >= (UINT32) m_r[Rm])
		m_sr |= T;
	else
		m_sr &= ~T;
}


/*  code                 cycles  t-bit
 *  0100 nnnn 0001 0101  1       comparison result
 *  CMP_PL  Rn
 */
static inline void CMPPL(const UINT16 opcode)
{
	if ((INT32) m_r[Rn] > 0)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0100 nnnn 0001 0001  1       comparison result
 *  CMP_PZ  Rn
 */
static inline void CMPPZ(const UINT16 opcode)
{
	if ((INT32) m_r[Rn] >= 0)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0010 nnnn mmmm 1100  1       comparison result
 * CMP_STR  Rm,Rn
 */
static inline void CMPSTR(const UINT16 opcode)
{
	UINT32 temp;
	INT32 HH, HL, LH, LL;
	temp = m_r[Rn] ^ m_r[Rm];
	HH = (temp >> 24) & 0xff;
	HL = (temp >> 16) & 0xff;
	LH = (temp >> 8) & 0xff;
	LL = temp & 0xff;
	if (HH && HL && LH && LL)
	m_sr &= ~T;
	else
	m_sr |= T;
	}


/*  code                 cycles  t-bit
 *  1000 1000 iiii iiii  1       comparison result
 *  CMP/EQ #imm,R0
 */
static inline void CMPIM(const UINT16 opcode)
{
	UINT32 imm = (UINT32)(INT32)(INT16)(INT8)(opcode&0xff);

	if (m_r[0] == imm)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0010 nnnn mmmm 0111  1       calculation result
 *  DIV0S   Rm,Rn
 */
static inline void DIV0S(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if ((m_r[n] & 0x80000000) == 0)
		m_sr &= ~Q;
	else
		m_sr |= Q;
	if ((m_r[m] & 0x80000000) == 0)
		m_sr &= ~M;
	else
		m_sr |= M;
	if ((m_r[m] ^ m_r[n]) & 0x80000000)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  code                 cycles  t-bit
 *  0000 0000 0001 1001  1       0
 *  DIV0U
 */
static inline void DIV0U(const UINT16 opcode)
{
	m_sr &= ~(M | Q | T);
}

/*  code                 cycles  t-bit
 *  0011 nnnn mmmm 0100  1       calculation result
 *  DIV1 Rm,Rn
 */
static inline void DIV1(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 tmp0;
	UINT32 old_q;

	old_q = m_sr & Q;
	if (0x80000000 & m_r[n])
		m_sr |= Q;
	else
		m_sr &= ~Q;

	m_r[n] = (m_r[n] << 1) | (m_sr & T);

	if (!old_q)
	{
		if (!(m_sr & M))
		{
			tmp0 = m_r[n];
			m_r[n] -= m_r[m];
			if(!(m_sr & Q))
				if(m_r[n] > tmp0)
					m_sr |= Q;
				else
					m_sr &= ~Q;
			else
				if(m_r[n] > tmp0)
					m_sr &= ~Q;
				else
					m_sr |= Q;
		}
		else
		{
			tmp0 = m_r[n];
			m_r[n] += m_r[m];
			if(!(m_sr & Q))
			{
				if(m_r[n] < tmp0)
					m_sr &= ~Q;
				else
					m_sr |= Q;
			}
			else
			{
				if(m_r[n] < tmp0)
					m_sr |= Q;
				else
					m_sr &= ~Q;
			}
		}
	}
	else
	{
		if (!(m_sr & M))
		{
			tmp0 = m_r[n];
			m_r[n] += m_r[m];
			if(!(m_sr & Q))
				if(m_r[n] < tmp0)
					m_sr |= Q;
				else
					m_sr &= ~Q;
			else
				if(m_r[n] < tmp0)
					m_sr &= ~Q;
				else
					m_sr |= Q;
		}
		else
		{
			tmp0 = m_r[n];
			m_r[n] -= m_r[m];
			if(!(m_sr & Q))
				if(m_r[n] > tmp0)
					m_sr &= ~Q;
				else
					m_sr |= Q;
			else
				if(m_r[n] > tmp0)
					m_sr |= Q;
				else
					m_sr &= ~Q;
		}
	}

	tmp0 = (m_sr & (Q | M));
	if((!tmp0) || (tmp0 == 0x300)) /* if Q == M set T else clear T */
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  DMULS.L Rm,Rn */
static inline void DMULS(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 RnL, RnH, RmL, RmH, Res0, Res1, Res2;
	UINT32 temp0, temp1, temp2, temp3;
	INT32 tempm, tempn, fnLmL;

	tempn = (INT32) m_r[n];
	tempm = (INT32) m_r[m];
	if (tempn < 0)
		tempn = 0 - tempn;
	if (tempm < 0)
		tempm = 0 - tempm;
	if ((INT32) (m_r[n] ^ m_r[m]) < 0)
		fnLmL = -1;
	else
		fnLmL = 0;
	temp1 = (UINT32) tempn;
	temp2 = (UINT32) tempm;
	RnL = temp1 & 0x0000ffff;
	RnH = (temp1 >> 16) & 0x0000ffff;
	RmL = temp2 & 0x0000ffff;
	RmH = (temp2 >> 16) & 0x0000ffff;
	temp0 = RmL * RnL;
	temp1 = RmH * RnL;
	temp2 = RmL * RnH;
	temp3 = RmH * RnH;
	Res2 = 0;
	Res1 = temp1 + temp2;
	if (Res1 < temp1)
		Res2 += 0x00010000;
	temp1 = (Res1 << 16) & 0xffff0000;
	Res0 = temp0 + temp1;
	if (Res0 < temp0)
		Res2++;
	Res2 = Res2 + ((Res1 >> 16) & 0x0000ffff) + temp3;
	if (fnLmL < 0)
	{
		Res2 = ~Res2;
		if (Res0 == 0)
			Res2++;
		else
			Res0 = (~Res0) + 1;
	}
	m_mach = Res2;
	m_macl = Res0;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  DMULU.L Rm,Rn */
static inline void DMULU(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 RnL, RnH, RmL, RmH, Res0, Res1, Res2;
	UINT32 temp0, temp1, temp2, temp3;

	RnL = m_r[n] & 0x0000ffff;
	RnH = (m_r[n] >> 16) & 0x0000ffff;
	RmL = m_r[m] & 0x0000ffff;
	RmH = (m_r[m] >> 16) & 0x0000ffff;
	temp0 = RmL * RnL;
	temp1 = RmH * RnL;
	temp2 = RmL * RnH;
	temp3 = RmH * RnH;
	Res2 = 0;
	Res1 = temp1 + temp2;
	if (Res1 < temp1)
		Res2 += 0x00010000;
	temp1 = (Res1 << 16) & 0xffff0000;
	Res0 = temp0 + temp1;
	if (Res0 < temp0)
		Res2++;
	Res2 = Res2 + ((Res1 >> 16) & 0x0000ffff) + temp3;
	m_mach = Res2;
	m_macl = Res0;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  DT      Rn */
static inline void DT(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n]--;
	if (m_r[n] == 0)
		m_sr |= T;
	else
		m_sr &= ~T;
#if BUSY_LOOP_HACKS
	{
		UINT32 next_opcode = RW(m_ppc & AM);
		int step_cycles = 0;
		if (next_opcode == 0x8bfd)
		{
			/* DT   Rn
			 * BF   $-2
			 */
			step_cycles = 4;
		}
		else if (next_opcode == 0x8ffd && RW((m_ppc + 2) & AM) == 0x0009)
		{
			/* DT   Rn
			 * BF/S $-3
			 * NOP
			 */
			step_cycles = 4;
		}
		else if (next_opcode == 0x8ffc && RW((m_ppc + 2) & AM) == 0x0009 && m_pc >= 4 && RW((m_pc - 4) & AM) == 0x0009)
		{
			/* NOP
			 * DT   Rn
			 * BF/S $-4
			 * NOP
			 */
			step_cycles = 5;
		}

		if (step_cycles > 0 && m_r[n] > 1 && m_sh4_icount > step_cycles)
		{
			UINT32 max_r = m_r[n] - 1;
			UINT32 max_icount = (UINT32)(m_sh4_icount - 1) / (UINT32)step_cycles;
			UINT32 count = (max_r < max_icount) ? max_r : max_icount;
			if (count > 0)
			{
				m_r[n] -= count;
				INT32 cycle_delta = (INT32)(count * (UINT32)step_cycles);
				m_sh4_icount -= cycle_delta;
				sh3_total_cycles += cycle_delta;
			}
		}
	}
#endif
}

/*  EXTS.B  Rm,Rn */
static inline void EXTSB(const UINT16 opcode)
{
	m_r[Rn] = ((INT32)m_r[Rm] << 24) >> 24;
}

/*  EXTS.W  Rm,Rn */
static inline void EXTSW(const UINT16 opcode)
{
	m_r[Rn] = ((INT32)m_r[Rm] << 16) >> 16;
}

/*  EXTU.B  Rm,Rn */
static inline void EXTUB(const UINT16 opcode)
{
	m_r[Rn] = m_r[Rm] & 0x000000ff;
}

/*  EXTU.W  Rm,Rn */
static inline void EXTUW(const UINT16 opcode)
{
	m_r[Rn] = m_r[Rm] & 0x0000ffff;
}

/*  JMP     @Rm */
static inline void JMP(const UINT16 opcode)
{
	m_delay = m_pc;
	m_pc = m_ea = m_r[Rn];
}

#if defined(__PS3__) && defined(MMPORK_JSR_DIAGNOSTIC)
static struct { UINT32 pc, op, r5, r8, r10, r11, pr, sp; } mmpork_jsr_trace[512];
static unsigned mmpork_jsr_cursor;
static void mmpork_jsr_note(UINT32 pc, UINT16 op)
{
    if (pc < 0x0c087a00u || pc >= 0x0c087c20u) return;
    unsigned i = mmpork_jsr_cursor++ % 512;
    mmpork_jsr_trace[i].pc = pc;
    mmpork_jsr_trace[i].op = op;
    mmpork_jsr_trace[i].r5 = m_r[5];
    mmpork_jsr_trace[i].sp = m_r[15];
    mmpork_jsr_trace[i].r8 = m_r[8];
    mmpork_jsr_trace[i].r10 = m_r[10];
    mmpork_jsr_trace[i].r11 = m_r[11];
    mmpork_jsr_trace[i].pr = m_pr;
}
#endif

/*  JSR     @Rm */
static inline void JSR(const UINT16 opcode)
{
#if defined(__PS3__) && defined(MMPORK_JSR_DIAGNOSTIC)
    const UINT32 source = (m_pc - 2) & AM;
    const UINT32 target = m_r[Rn] & AM;
    if (source == 0x0c087b94u &&
        ((target & 1u) || (target >= 0x00400000u &&
          (target < 0x0c000000u || target >= 0x0c800000u)))) {
        static unsigned samples;
        if (samples++ == 0) {
            sh3_drc_log("mmpork_interp_jsr from=%08x to=%08x r8=%08x r9=%08x r10=%08x r11=%08x sr=%08x",
                source, m_r[Rn], m_r[8], m_r[9], m_r[10], m_r[11], m_sr);
            unsigned start = mmpork_jsr_cursor > 512 ? mmpork_jsr_cursor - 512 : 0;
            for (unsigned n = start; n < mmpork_jsr_cursor; ++n) {
                unsigned i = n % 512;
                sh3_drc_log("mmpork_jsr_trace pc=%08x op=%04x r5=%08x r8=%08x r10=%08x r11=%08x pr=%08x sp=%08x",
                    mmpork_jsr_trace[i].pc, mmpork_jsr_trace[i].op, mmpork_jsr_trace[i].r5, mmpork_jsr_trace[i].r8,
                    mmpork_jsr_trace[i].r10, mmpork_jsr_trace[i].r11, mmpork_jsr_trace[i].pr, mmpork_jsr_trace[i].sp);
            }
        }

    }
#endif

	m_delay = m_pc;
	m_pr = m_pc + 2;
	m_pc = m_ea = m_r[Rn];
	m_sh4_icount--;
	sh3_total_cycles += 1;
}


/*  LDC     Rm,SR */
static inline void LDCSR(const UINT16 opcode)
{
	UINT32 reg;

	reg = m_r[Rn];
//	if ((machine().debug_flags & DEBUG_FLAG_ENABLED) != 0)
//		sh4_syncronize_register_bank((m_sr & sRB) >> 29);
	if ((m_r[Rn] & sRB) != (m_sr & sRB))
		sh4_change_register_bank(m_r[Rn] & sRB ? 1 : 0);
	m_sr = reg & FLAGS;
	sh4_exception_recompute();
}

/*  LDC     Rm,GBR */
static inline void LDCGBR(const UINT16 opcode)
{
	m_gbr = m_r[Rn];
}

/*  LDC     Rm,VBR */
static inline void LDCVBR(const UINT16 opcode)
{
	m_vbr = m_r[Rn];
}

/*  LDC.L   @Rm+,SR */
static inline void LDCMSR(const UINT16 opcode)
{
	UINT32 old;

	old = m_sr;
	m_ea = m_r[Rn];
	m_sr = RL(m_ea ) & FLAGS;
//	if ((machine().debug_flags & DEBUG_FLAG_ENABLED) != 0)
//		sh4_syncronize_register_bank((old & sRB) >> 29);
	if ((old & sRB) != (m_sr & sRB))
		sh4_change_register_bank(m_sr & sRB ? 1 : 0);
	m_r[Rn] += 4;
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
	sh4_exception_recompute();
}

/*  LDC.L   @Rm+,GBR */
static inline void LDCMGBR(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_gbr = RL(m_ea );
	m_r[Rn] += 4;
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  LDC.L   @Rm+,VBR */
static inline void LDCMVBR(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_vbr = RL(m_ea );
	m_r[Rn] += 4;
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  LDS     Rm,MACH */
static inline void LDSMACH(const UINT16 opcode)
{
	m_mach = m_r[Rn];
}

/*  LDS     Rm,MACL */
static inline void LDSMACL(const UINT16 opcode)
{
	m_macl = m_r[Rn];
}

/*  LDS     Rm,PR */
static inline void LDSPR(const UINT16 opcode)
{
	m_pr = m_r[Rn];
}

/*  LDS.L   @Rm+,MACH */
static inline void LDSMMACH(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_mach = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDS.L   @Rm+,MACL */
static inline void LDSMMACL(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_macl = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDS.L   @Rm+,PR */
static inline void LDSMPR(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_pr = RL(m_ea );
	m_r[Rn] += 4;
}

/*  MAC.L   @Rm+,@Rn+ */
static inline void MAC_L(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 RnL, RnH, RmL, RmH, Res0, Res1, Res2;
	UINT32 temp0, temp1, temp2, temp3;
	INT32 tempm, tempn, fnLmL;

	tempn = (INT32) RL(m_r[n] );
	m_r[n] += 4;
	tempm = (INT32) RL(m_r[m] );
	m_r[m] += 4;
	if ((INT32) (tempn ^ tempm) < 0)
		fnLmL = -1;
	else
		fnLmL = 0;
	if (tempn < 0)
		tempn = 0 - tempn;
	if (tempm < 0)
		tempm = 0 - tempm;
	temp1 = (UINT32) tempn;
	temp2 = (UINT32) tempm;
	RnL = temp1 & 0x0000ffff;
	RnH = (temp1 >> 16) & 0x0000ffff;
	RmL = temp2 & 0x0000ffff;
	RmH = (temp2 >> 16) & 0x0000ffff;
	temp0 = RmL * RnL;
	temp1 = RmH * RnL;
	temp2 = RmL * RnH;
	temp3 = RmH * RnH;
	Res2 = 0;
	Res1 = temp1 + temp2;
	if (Res1 < temp1)
		Res2 += 0x00010000;
	temp1 = (Res1 << 16) & 0xffff0000;
	Res0 = temp0 + temp1;
	if (Res0 < temp0)
		Res2++;
	Res2 = Res2 + ((Res1 >> 16) & 0x0000ffff) + temp3;
	if (fnLmL < 0)
	{
		Res2 = ~Res2;
		if (Res0 == 0)
			Res2++;
		else
			Res0 = (~Res0) + 1;
	}
	if (m_sr & S)
	{
		Res0 = m_macl + Res0;
		if (m_macl > Res0)
			Res2++;
		Res2 += (m_mach & 0x0000ffff);
		if (((INT32) Res2 < 0) && (Res2 < 0xffff8000))
		{
			Res2 = 0x00008000;
			Res0 = 0x00000000;
		}
		else if (((INT32) Res2 > 0) && (Res2 > 0x00007fff))
		{
			Res2 = 0x00007fff;
			Res0 = 0xffffffff;
		}
		m_mach = Res2;
		m_macl = Res0;
	}
	else
	{
		Res0 = m_macl + Res0;
		if (m_macl > Res0)
			Res2++;
		Res2 += m_mach;
		m_mach = Res2;
		m_macl = Res0;
	}
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  MAC.W   @Rm+,@Rn+ */
static inline void MAC_W(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	INT32 tempm, tempn, dest, src, ans;
	UINT32 templ;

	tempn = (INT32) RW(m_r[n] );
	m_r[n] += 2;
	tempm = (INT32) RW(m_r[m] );
	m_r[m] += 2;
	templ = m_macl;
	tempm = ((INT32) (short) tempn * (INT32) (short) tempm);
	if ((INT32) m_macl >= 0)
		dest = 0;
	else
		dest = 1;
	if ((INT32) tempm >= 0)
	{
		src = 0;
		tempn = 0;
	}
	else
	{
		src = 1;
		tempn = 0xffffffff;
	}
	src += dest;
	m_macl += tempm;
	if ((INT32) m_macl >= 0)
		ans = 0;
	else
		ans = 1;
	ans += dest;
	if (m_sr & S)
	{
		if (ans == 1)
			{
				if (src == 0)
					m_macl = 0x7fffffff;
				if (src == 2)
					m_macl = 0x80000000;
			}
	}
	else
	{
		m_mach += tempn;
		if (templ > m_macl)
			m_mach += 1;
	}
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  MOV     Rm,Rn */
static inline void MOV(const UINT16 opcode)
{
	m_r[Rn] = m_r[Rm];
}

/*  MOV.B   Rm,@Rn */
static inline void MOVBS(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	WB(m_ea, m_r[Rm] & 0x000000ff);
}

/*  MOV.W   Rm,@Rn */
static inline void MOVWS(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	WW(m_ea, m_r[Rm] & 0x0000ffff);
}

/*  MOV.L   Rm,@Rn */
static inline void MOVLS(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	WL(m_ea, m_r[Rm] );
}

/*  MOV.B   @Rm,Rn */
static inline void MOVBL(const UINT16 opcode)
{
	m_ea = m_r[Rm];
	m_r[Rn] = (UINT32)(INT32)(INT16)(INT8) RB( m_ea );
}

/*  MOV.W   @Rm,Rn */
static inline void MOVWL(const UINT16 opcode)
{
	m_ea = m_r[Rm];
	m_r[Rn] = (UINT32)(INT32)(INT16) RW(m_ea );
}

/*  MOV.L   @Rm,Rn */
static inline void MOVLL(const UINT16 opcode)
{
	m_ea = m_r[Rm];
	m_r[Rn] = RL(m_ea );
}

/*  MOV.B   Rm,@-Rn */
static inline void MOVBM(const UINT16 opcode)
{
	UINT32 data = m_r[Rm] & 0x000000ff;

	m_r[Rn] -= 1;
	WB(m_r[Rn], data );
}

/*  MOV.W   Rm,@-Rn */
static inline void MOVWM(const UINT16 opcode)
{
	UINT32 data = m_r[Rm] & 0x0000ffff;

	m_r[Rn] -= 2;
	WW(m_r[Rn], data );
}

/*  MOV.L   Rm,@-Rn */
static inline void MOVLM(const UINT16 opcode)
{
	UINT32 data = m_r[Rm];

	m_r[Rn] -= 4;
	WL(m_r[Rn], data );
}

/*  MOV.B   @Rm+,Rn */
static inline void MOVBP(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	m_r[n] = (UINT32)(INT32)(INT16)(INT8) RB( m_r[m] );
	if (n != m)
		m_r[m] += 1;
}

/*  MOV.W   @Rm+,Rn */
static inline void MOVWP(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	m_r[n] = (UINT32)(INT32)(INT16) RW(m_r[m] );
	if (n != m)
		m_r[m] += 2;
}

/*  MOV.L   @Rm+,Rn */
static inline void MOVLP(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	m_r[n] = RL(m_r[m] );
	if (n != m)
		m_r[m] += 4;
}

/*  MOV.B   Rm,@(R0,Rn) */
static inline void MOVBS0(const UINT16 opcode)
{
	m_ea = m_r[Rn] + m_r[0];
	WB(m_ea, m_r[Rm] & 0x000000ff );
}

/*  MOV.W   Rm,@(R0,Rn) */
static inline void MOVWS0(const UINT16 opcode)
{
	m_ea = m_r[Rn] + m_r[0];
	WW(m_ea, m_r[Rm] & 0x0000ffff );
}

/*  MOV.L   Rm,@(R0,Rn) */
static inline void MOVLS0(const UINT16 opcode)
{
	m_ea = m_r[Rn] + m_r[0];
	WL(m_ea, m_r[Rm] );
}

/*  MOV.B   @(R0,Rm),Rn */
static inline void MOVBL0(const UINT16 opcode)
{
	m_ea = m_r[Rm] + m_r[0];
	m_r[Rn] = (UINT32)(INT32)(INT16)(INT8) RB( m_ea );
}

/*  MOV.W   @(R0,Rm),Rn */
static inline void MOVWL0(const UINT16 opcode)
{
	m_ea = m_r[Rm] + m_r[0];
	m_r[Rn] = (UINT32)(INT32)(INT16) RW(m_ea );
}

/*  MOV.L   @(R0,Rm),Rn */
static inline void MOVLL0(const UINT16 opcode)
{
	m_ea = m_r[Rm] + m_r[0];
	m_r[Rn] = RL(m_ea );
}

/*  MOV     #imm,Rn */
static inline void MOVI(const UINT16 opcode)
{
	m_r[Rn] = (UINT32)(INT32)(INT16)(INT8)(opcode&0xff);
}

/*  MOV.W   @(disp8,PC),Rn */
static inline void MOVWI(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_pc + disp * 2 + 2;
	m_r[Rn] = (UINT32)(INT32)(INT16) RW(m_ea );
}

/*  MOV.L   @(disp8,PC),Rn */
static inline void MOVLI(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = ((m_pc + 2) & ~3) + disp * 4;
	m_r[Rn] = RL(m_ea );
}

/*  MOV.B   @(disp8,GBR),R0 */
static inline void MOVBLG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp;
	m_r[0] = (UINT32)(INT32)(INT16)(INT8) RB( m_ea );
}

/*  MOV.W   @(disp8,GBR),R0 */
static inline void MOVWLG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp * 2;
	m_r[0] = (INT32)(INT16) RW(m_ea );
}

/*  MOV.L   @(disp8,GBR),R0 */
static inline void MOVLLG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp * 4;
	m_r[0] = RL(m_ea );
}

/*  MOV.B   R0,@(disp8,GBR) */
static inline void MOVBSG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp;
	WB(m_ea, m_r[0] & 0x000000ff );
}

/*  MOV.W   R0,@(disp8,GBR) */
static inline void MOVWSG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp * 2;
	WW(m_ea, m_r[0] & 0x0000ffff );
}

/*  MOV.L   R0,@(disp8,GBR) */
static inline void MOVLSG(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = m_gbr + disp * 4;
	WL(m_ea, m_r[0] );
}

/*  MOV.B   R0,@(disp4,Rm) */
static inline void MOVBS4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rm] + disp;
	WB(m_ea, m_r[0] & 0x000000ff );
}

/*  MOV.W   R0,@(disp4,Rm) */
static inline void MOVWS4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rm] + disp * 2;
	WW(m_ea, m_r[0] & 0x0000ffff );
}

/* MOV.L Rm,@(disp4,Rn) */
static inline void MOVLS4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rn] + disp * 4;
	WL(m_ea, m_r[Rm] );
}

/*  MOV.B   @(disp4,Rm),R0 */
static inline void MOVBL4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rm] + disp;
	m_r[0] = (UINT32)(INT32)(INT16)(INT8) RB( m_ea );
}

/*  MOV.W   @(disp4,Rm),R0 */
static inline void MOVWL4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rm] + disp * 2;
	m_r[0] = (UINT32)(INT32)(INT16) RW(m_ea );
}

/*  MOV.L   @(disp4,Rm),Rn */
static inline void MOVLL4(const UINT16 opcode)
{
	UINT32 disp = opcode & 0x0f;
	m_ea = m_r[Rm] + disp * 4;
	m_r[Rn] = RL(m_ea );
}

/*  MOVA    @(disp8,PC),R0 */
static inline void MOVA(const UINT16 opcode)
{
	UINT32 disp = opcode & 0xff;
	m_ea = ((m_pc + 2) & ~3) + disp * 4;
	m_r[0] = m_ea;
}

/*  MOVT    Rn */
void MOVT(const UINT16 opcode)
{
	m_r[Rn] = m_sr & T;
}

/*  MUL.L   Rm,Rn */
static inline void MULL(const UINT16 opcode)
{
	m_macl = m_r[Rn] * m_r[Rm];
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  MULS    Rm,Rn */
static inline void MULS(const UINT16 opcode)
{
	m_macl = (INT16) m_r[Rn] * (INT16) m_r[Rm];
}

/*  MULU    Rm,Rn */
static inline void MULU(const UINT16 opcode)
{
	m_macl = (UINT16) m_r[Rn] * (UINT16) m_r[Rm];
}

/*  NEG     Rm,Rn */
static inline void NEG(const UINT16 opcode)
{
	m_r[Rn] = 0 - m_r[Rm];
}

/*  NEGC    Rm,Rn */
static inline void NEGC(const UINT16 opcode)
{
	UINT32 temp;

	temp = m_r[Rm];
	m_r[Rn] = -temp - (m_sr & T);
	if (temp || (m_sr & T))
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  NOP */
static inline void NOP(const UINT16 opcode)
{
}

/*  NOT     Rm,Rn */
static inline void NOT(const UINT16 opcode)
{
	m_r[Rn] = ~m_r[Rm];
}

/*  OR      Rm,Rn */
static inline void OR(const UINT16 opcode)
{
	m_r[Rn] |= m_r[Rm];
}

/*  OR      #imm,R0 */
static inline void ORI(const UINT16 opcode)
{
	m_r[0] |= (opcode&0xff);
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  OR.B    #imm,@(R0,GBR) */
static inline void ORM(const UINT16 opcode)
{
	UINT32 temp;

	m_ea = m_gbr + m_r[0];
	temp = RB( m_ea );
	temp |= (opcode&0xff);
	WB(m_ea, temp );
}

/*  ROTCL   Rn */
static inline void ROTCL(const UINT16 opcode)
{
	UINT32 n = Rn;

	UINT32 temp;

	temp = (m_r[n] >> 31) & T;
	m_r[n] = (m_r[n] << 1) | (m_sr & T);
	m_sr = (m_sr & ~T) | temp;
}

/*  ROTCR   Rn */
static inline void ROTCR(const UINT16 opcode)
{
	UINT32 n = Rn;

	UINT32 temp;
	temp = (m_sr & T) << 31;
	if (m_r[n] & T)
		m_sr |= T;
	else
		m_sr &= ~T;
	m_r[n] = (m_r[n] >> 1) | temp;
}

/*  ROTL    Rn */
static inline void ROTL(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | ((m_r[n] >> 31) & T);
	m_r[n] = (m_r[n] << 1) | (m_r[n] >> 31);
}

/*  ROTR    Rn */
static inline void ROTR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | (m_r[n] & T);
	m_r[n] = (m_r[n] >> 1) | (m_r[n] << 31);
}

/*  RTE */
static inline void RTE(const UINT16 opcode)
{
	m_delay = m_pc;
	m_pc = m_ea = m_spc;
//	if ((machine().debug_flags & DEBUG_FLAG_ENABLED) != 0)
//		sh4_syncronize_register_bank((m_sr & sRB) >> 29);
	if ((m_ssr & sRB) != (m_sr & sRB))
		sh4_change_register_bank(m_ssr & sRB ? 1 : 0);
	m_sr = m_ssr;
	m_sh4_icount--;
	sh3_total_cycles += 1;
	sh4_exception_recompute();
}

/*  RTS */
static inline void RTS(const UINT16 opcode)
{
	m_delay = m_pc;
	m_pc = m_ea = m_pr;
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  SETT */
static inline void SETT(const UINT16 opcode)
{
	m_sr |= T;
}

/*  SHAL    Rn      (same as SHLL) */
static inline void SHAL(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | ((m_r[n] >> 31) & T);
	m_r[n] <<= 1;
}

/*  SHAR    Rn */
static inline void SHAR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | (m_r[n] & T);
	m_r[n] = (UINT32)((INT32)m_r[n] >> 1);
}

/*  SHLL    Rn      (same as SHAL) */
static inline void SHLL(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | ((m_r[n] >> 31) & T);
	m_r[n] <<= 1;
}

/*  SHLL2   Rn */
static inline void SHLL2(const UINT16 opcode)
{
	m_r[Rn] <<= 2;
}

/*  SHLL8   Rn */
static inline void SHLL8(const UINT16 opcode)
{
	m_r[Rn] <<= 8;
}

/*  SHLL16  Rn */
static inline void SHLL16(const UINT16 opcode)
{
	m_r[Rn] <<= 16;
}

/*  SHLR    Rn */
static inline void SHLR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_sr = (m_sr & ~T) | (m_r[n] & T);
	m_r[n] >>= 1;
}

/*  SHLR2   Rn */
static inline void SHLR2(const UINT16 opcode)
{
	m_r[Rn] >>= 2;
}

/*  SHLR8   Rn */
static inline void SHLR8(const UINT16 opcode)
{
	m_r[Rn] >>= 8;
}

/*  SHLR16  Rn */
static inline void SHLR16(const UINT16 opcode)
{
	m_r[Rn] >>= 16;
}

/*  SLEEP */
static inline void SLEEP(const UINT16 opcode)
{
	/* 0 = normal mode */
	/* 1 = enters into power-down mode */
	/* 2 = go out the power-down mode after an exception */
	if(m_sleep_mode != 2)
		m_pc -= 2;
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
	/* Wait_for_exception; */
	if(m_sleep_mode == 0)
		m_sleep_mode = 1;
	else if(m_sleep_mode == 2)
		m_sleep_mode = 0;
}

/*  STC     SR,Rn */
static inline void STCSR(const UINT16 opcode)
{
	m_r[Rn] = m_sr;
}

/*  STC     GBR,Rn */
static inline void STCGBR(const UINT16 opcode)
{
	m_r[Rn] = m_gbr;
}

/*  STC     VBR,Rn */
static inline void STCVBR(const UINT16 opcode)
{
	m_r[Rn] = m_vbr;
}

/*  STC.L   SR,@-Rn */
static inline void STCMSR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_sr );
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  STC.L   GBR,@-Rn */
static inline void STCMGBR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_gbr );
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  STC.L   VBR,@-Rn */
static inline void STCMVBR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_vbr );
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  STS     MACH,Rn */
static inline void STSMACH(const UINT16 opcode)
{
	m_r[Rn] = m_mach;
}

/*  STS     MACL,Rn */
static inline void STSMACL(const UINT16 opcode)
{
	m_r[Rn] = m_macl;
}

/*  STS     PR,Rn */
static inline void STSPR(const UINT16 opcode)
{
	m_r[Rn] = m_pr;
}

/*  STS.L   MACH,@-Rn */
static inline void STSMMACH(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_mach );
}

/*  STS.L   MACL,@-Rn */
static inline void STSMMACL(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_macl );
}

/*  STS.L   PR,@-Rn */
static inline void STSMPR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_pr );
}

/*  SUB     Rm,Rn */
static inline void SUB(const UINT16 opcode)
{
	m_r[Rn] -= m_r[Rm];
}

/*  SUBC    Rm,Rn */
static inline void SUBC(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 tmp0, tmp1;

	tmp1 = m_r[n] - m_r[m];
	tmp0 = m_r[n];
	m_r[n] = tmp1 - (m_sr & T);
	if (tmp0 < tmp1)
		m_sr |= T;
	else
		m_sr &= ~T;
	if (tmp1 < m_r[n])
		m_sr |= T;
}

/*  SUBV    Rm,Rn */
static inline void SUBV(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	INT32 dest, src, ans;

	if ((INT32) m_r[n] >= 0)
		dest = 0;
	else
		dest = 1;
	if ((INT32) m_r[m] >= 0)
		src = 0;
	else
		src = 1;
	src += dest;
	m_r[n] -= m_r[m];
	if ((INT32) m_r[n] >= 0)
		ans = 0;
	else
		ans = 1;
	ans += dest;
	if (src == 1)
	{
		if (ans == 1)
			m_sr |= T;
		else
			m_sr &= ~T;
	}
	else
		m_sr &= ~T;
}

/*  SWAP.B  Rm,Rn */
static inline void SWAPB(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 temp0, temp1;

	temp0 = m_r[m] & 0xffff0000;
	temp1 = (m_r[m] & 0x000000ff) << 8;
	m_r[n] = (m_r[m] >> 8) & 0x000000ff;
	m_r[n] = m_r[n] | temp1 | temp0;
}

/*  SWAP.W  Rm,Rn */
static inline void SWAPW(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 temp;

	temp = (m_r[m] >> 16) & 0x0000ffff;
	m_r[n] = (m_r[m] << 16) | temp;
}

/*  TAS.B   @Rn */
static inline void TAS(const UINT16 opcode)
{
	UINT32 n = Rn;

	UINT32 temp;
	m_ea = m_r[n];
	/* Bus Lock enable */
	temp = RB( m_ea );
	if (temp == 0)
		m_sr |= T;
	else
		m_sr &= ~T;
	temp |= 0x80;
	/* Bus Lock disable */
	WB(m_ea, temp );
	m_sh4_icount -= 3;
	sh3_total_cycles += 3;
}

/*  TRAPA   #imm */
static inline void TRAPA(const UINT16 opcode)
{
	UINT32 imm = opcode & 0xff;

	if (m_cpu_type == CPU_TYPE_SH4)
	{
		m_m[TRA] = imm << 2;
	}
	else /* SH3 */
	{
		m_sh3internal_upper[SH3_TRA_ADDR] = imm << 2;
	}


	m_ssr = m_sr;
	m_spc = m_pc;
	m_sgr = m_r[15];

	m_sr |= MD;
//	if ((machine().debug_flags & DEBUG_FLAG_ENABLED) != 0)
//		sh4_syncronize_register_bank((m_sr & sRB) >> 29);
	if (!(m_sr & sRB))
		sh4_change_register_bank(1);
	m_sr |= sRB;
	m_sr |= BL;
	sh4_exception_recompute();

	if (m_cpu_type == CPU_TYPE_SH4)
	{
		m_m[EXPEVT] = 0x00000160;
	}
	else /* SH3 */
	{
		m_sh3internal_upper[SH3_EXPEVT_ADDR] = 0x00000160;
	}

	m_pc = m_vbr + 0x00000100;

	m_sh4_icount -= 7;
	sh3_total_cycles += 7;
}

/*  TST     Rm,Rn */
static inline void TST(const UINT16 opcode)
{
	if ((m_r[Rn] & m_r[Rm]) == 0)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  TST     #imm,R0 */
static inline void TSTI(const UINT16 opcode)
{
	UINT32 imm = opcode & 0xff;

	if ((imm & m_r[0]) == 0)
		m_sr |= T;
	else
		m_sr &= ~T;
}

/*  TST.B   #imm,@(R0,GBR) */
static inline void TSTM(const UINT16 opcode)
{
	UINT32 imm = opcode & 0xff;

	m_ea = m_gbr + m_r[0];
	if ((imm & RB( m_ea )) == 0)
		m_sr |= T;
	else
		m_sr &= ~T;
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  XOR     Rm,Rn */
static inline void XOR(const UINT16 opcode)
{
	m_r[Rn] ^= m_r[Rm];
}

/*  XOR     #imm,R0 */
static inline void XORI(const UINT16 opcode)
{
	UINT32 imm = opcode & 0xff;
	m_r[0] ^= imm;
}

/*  XOR.B   #imm,@(R0,GBR) */
static inline void XORM(const UINT16 opcode)
{
	UINT32 imm = opcode & 0xff;
	UINT32 temp;

	m_ea = m_gbr + m_r[0];
	temp = RB( m_ea );
	temp ^= imm;
	WB(m_ea, temp );
	m_sh4_icount -= 2;
	sh3_total_cycles += 2;
}

/*  XTRCT   Rm,Rn */
static inline void XTRCT(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	UINT32 temp;

	temp = (m_r[m] << 16) & 0xffff0000;
	m_r[n] = (m_r[n] >> 16) & 0x0000ffff;
	m_r[n] |= temp;
}

/*  STC     SSR,Rn */
static inline void STCSSR(const UINT16 opcode)
{
	m_r[Rn] = m_ssr;
}

/*  STC     SPC,Rn */
static inline void STCSPC(const UINT16 opcode)
{
	m_r[Rn] = m_spc;
}

/*  STC     SGR,Rn */
static inline void STCSGR(const UINT16 opcode)
{
	m_r[Rn] = m_sgr;
}

/*  STS     FPUL,Rn */
static inline void STSFPUL(const UINT16 opcode)
{
	m_r[Rn] = m_fpul;
}

/*  STS     FPSCR,Rn */
static inline void STSFPSCR(const UINT16 opcode)
{
	m_r[Rn] = m_fpscr & 0x003FFFFF;
}

/*  STC     DBR,Rn */
static inline void STCDBR(const UINT16 opcode)
{
	m_r[Rn] = m_dbr;
}

/*  STCRBANK   Rm_BANK,Rn */
static inline void STCRBANK(const UINT16 opcode)
{
	UINT32 m = Rm;

	m_r[Rn] = m_rbnk[m_sr&sRB ? 0 : 1][m & 7];
}

/*  STCMRBANK   Rm_BANK,@-Rn */
static inline void STCMRBANK(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_rbnk[m_sr&sRB ? 0 : 1][m & 7]);
	m_sh4_icount--;
	sh3_total_cycles += 1;
}

/*  MOVCA.L     R0,@Rn */
static inline void MOVCAL(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	WL(m_ea, m_r[0] );
}

static inline void CLRS(const UINT16 opcode)
{
	m_sr &= ~S;
}

static inline void SETS(const UINT16 opcode)
{
	m_sr |= S;
}

/*  STS.L   SGR,@-Rn */
static inline void STCMSGR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_sgr );
}

/*  STS.L   FPUL,@-Rn */
static inline void STSMFPUL(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_fpul );
}

/*  STS.L   FPSCR,@-Rn */
static inline void STSMFPSCR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_fpscr & 0x003FFFFF);
}

/*  STC.L   DBR,@-Rn */
static inline void STCMDBR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_dbr );
}

/*  STC.L   SSR,@-Rn */
static inline void STCMSSR(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_ssr );
}

/*  STC.L   SPC,@-Rn */
static inline void STCMSPC(const UINT16 opcode)
{
	UINT32 n = Rn;

	m_r[n] -= 4;
	m_ea = m_r[n];
	WL(m_ea, m_spc );
}

/*  LDS.L   @Rm+,FPUL */
static inline void LDSMFPUL(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_fpul = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDS.L   @Rm+,FPSCR */
static inline void LDSMFPSCR(const UINT16 opcode)
{
	UINT32 s;

	s = m_fpscr;
	m_ea = m_r[Rn];
	m_fpscr = RL(m_ea );
	m_fpscr &= 0x003FFFFF;
	m_r[Rn] += 4;
	if ((s & FR) != (m_fpscr & FR))
		sh4_swap_fp_registers();
#ifdef LSB_FIRST
	if ((s & PR) != (m_fpscr & PR))
		sh4_swap_fp_couples();
#endif
	m_fpu_sz = (m_fpscr & SZ) ? 1 : 0;
	m_fpu_pr = (m_fpscr & PR) ? 1 : 0;
}

/*  LDC.L   @Rm+,DBR */
static inline void LDCMDBR(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_dbr = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDC.L   @Rn+,Rm_BANK */
static inline void LDCMRBANK(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	m_ea = m_r[n];
	m_rbnk[m_sr&sRB ? 0 : 1][m & 7] = RL(m_ea );
	m_r[n] += 4;
}

/*  LDC.L   @Rm+,SSR */
static inline void LDCMSSR(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_ssr = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDC.L   @Rm+,SPC */
static inline void LDCMSPC(const UINT16 opcode)
{
	m_ea = m_r[Rn];
	m_spc = RL(m_ea );
	m_r[Rn] += 4;
}

/*  LDS     Rm,FPUL */
static inline void LDSFPUL(const UINT16 opcode)
{
	m_fpul = m_r[Rn];
}

/*  LDS     Rm,FPSCR */
static inline void LDSFPSCR(const UINT16 opcode)
{
	UINT32 s;

	s = m_fpscr;
	m_fpscr = m_r[Rn] & 0x003FFFFF;
	if ((s & FR) != (m_fpscr & FR))
		sh4_swap_fp_registers();
#ifdef LSB_FIRST
	if ((s & PR) != (m_fpscr & PR))
		sh4_swap_fp_couples();
#endif
	m_fpu_sz = (m_fpscr & SZ) ? 1 : 0;
	m_fpu_pr = (m_fpscr & PR) ? 1 : 0;
}

/*  LDC     Rm,DBR */
static inline void LDCDBR(const UINT16 opcode)
{
	m_dbr = m_r[Rn];
}

/*  SHAD    Rm,Rn */
static inline void SHAD(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if ((m_r[m] & 0x80000000) == 0)
		m_r[n] = m_r[n] << (m_r[m] & 0x1F);
	else if ((m_r[m] & 0x1F) == 0) {
		if ((m_r[n] & 0x80000000) == 0)
			m_r[n] = 0;
		else
			m_r[n] = 0xFFFFFFFF;
	} else
		m_r[n]=(INT32)m_r[n] >> ((~m_r[m] & 0x1F)+1);
}

/*  SHLD    Rm,Rn */
static inline void SHLD(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if ((m_r[m] & 0x80000000) == 0)
		m_r[n] = m_r[n] << (m_r[m] & 0x1F);
	else if ((m_r[m] & 0x1F) == 0)
		m_r[n] = 0;
	else
		m_r[n] = m_r[n] >> ((~m_r[m] & 0x1F)+1);
}

/*  LDCRBANK   Rn,Rm_BANK */
static inline void LDCRBANK(const UINT16 opcode)
{
	UINT32 m = Rm;

	m_rbnk[m_sr&sRB ? 0 : 1][m & 7] = m_r[Rn];
}

/*  LDC     Rm,SSR */
static inline void LDCSSR(const UINT16 opcode)
{
	m_ssr = m_r[Rn];
}

/*  LDC     Rm,SPC */
static inline void LDCSPC(const UINT16 opcode)
{
	m_spc = m_r[Rn];
}

/*  PREF     @Rn */
static inline void PREFM(const UINT16 opcode)
{
	int a;
	UINT32 addr,dest,sq;

	addr = m_r[Rn]; // address
	if ((addr >= 0xE0000000) && (addr <= 0xE3FFFFFF))
	{
		if (m_sh4_mmu_enabled)
		{
			addr = addr & 0xFFFFFFE0;
			dest = sh4_getsqremap(addr); // good enough for naomi-gd rom, probably not much else

		}
		else
		{
			sq = (addr & 0x20) >> 5;
			dest = addr & 0x03FFFFE0;
			if (sq == 0)
			{
				if (m_cpu_type == CPU_TYPE_SH4)
				{
					dest |= (m_m[QACR0] & 0x1C) << 24;
				}
				else
				{
					fatalerror("m_cpu_type != CPU_TYPE_SH4 but access internal regs\n", 0);
				}
			}
			else
			{
				if (m_cpu_type == CPU_TYPE_SH4)
				{
					dest |= (m_m[QACR1] & 0x1C) << 24;
				}
				else
				{
					fatalerror("m_cpu_type != CPU_TYPE_SH4 but access internal regs\n", 0);
				}

			}
			addr = addr & 0xFFFFFFE0;
		}

		for (a = 0;a < 4;a++)
		{
			// shouldn't be causing a memory read, should store sq writes in registers.
			//m_program->write_qword(dest, m_program->read_qword(addr));
			WL(dest, RL(addr));
			WL(dest+4, RL(addr+4));
			addr += 8;
			dest += 8;
		}
	}
}

/*****************************************************************************
 *  OPCODE DISPATCHERS
 *****************************************************************************/

















/*  FMOV.S  @Rm+,FRn PR=0 SZ=0 1111nnnnmmmm1001 */
/*  FMOV    @Rm+,DRn PR=0 SZ=1 1111nnn0mmmm1001 */
/*  FMOV    @Rm+,XDn PR=0 SZ=1 1111nnn1mmmm1001 */
/*  FMOV    @Rm+,XDn PR=1      1111nnn1mmmm1001 */
static inline void FMOVMRIFR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m_ea = m_r[m];
		m_r[m] += 8;
		m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] = RL(m_ea );
		m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] = RL(m_ea+4 );
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (n & 1) {
				n = n & 14;
				m_ea = m_r[m];
				m_xf[n] = RL(m_ea );
				m_r[m] += 4;
				m_xf[n+1] = RL(m_ea+4 );
				m_r[m] += 4;
			} else {
				m_ea = m_r[m];
				m_fr[n] = RL(m_ea );
				m_r[m] += 4;
				m_fr[n+1] = RL(m_ea+4 );
				m_r[m] += 4;
			}
		} else {              /* SZ = 0 */
			m_ea = m_r[m];
			m_fr[n] = RL(m_ea );
			m_r[m] += 4;
		}
	}
}

/*  FMOV.S  FRm,@Rn PR=0 SZ=0 1111nnnnmmmm1010 */
/*  FMOV    DRm,@Rn PR=0 SZ=1 1111nnnnmmm01010 */
/*  FMOV    XDm,@Rn PR=0 SZ=1 1111nnnnmmm11010 */
/*  FMOV    XDm,@Rn PR=1      1111nnnnmmm11010 */
static inline void FMOVFRMR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		m= m & 14;
		m_ea = m_r[n];
		WL(m_ea,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] );
		WL(m_ea+4,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] );
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (m & 1) {
				m= m & 14;
				m_ea = m_r[n];
				WL(m_ea,m_xf[m] );
				WL(m_ea+4,m_xf[m+1] );
			} else {
				m_ea = m_r[n];
				WL(m_ea,m_fr[m] );
				WL(m_ea+4,m_fr[m+1] );
			}
		} else {              /* SZ = 0 */
			m_ea = m_r[n];
			WL(m_ea,m_fr[m] );
		}
	}
}

/*  FMOV.S  FRm,@-Rn PR=0 SZ=0 1111nnnnmmmm1011 */
/*  FMOV    DRm,@-Rn PR=0 SZ=1 1111nnnnmmm01011 */
/*  FMOV    XDm,@-Rn PR=0 SZ=1 1111nnnnmmm11011 */
/*  FMOV    XDm,@-Rn PR=1      1111nnnnmmm11011 */
static inline void FMOVFRMDR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		m= m & 14;
		m_r[n] -= 8;
		m_ea = m_r[n];
		WL(m_ea,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] );
		WL(m_ea+4,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] );
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (m & 1) {
				m= m & 14;
				m_r[n] -= 8;
				m_ea = m_r[n];
				WL(m_ea,m_xf[m] );
				WL(m_ea+4,m_xf[m+1] );
			} else {
				m_r[n] -= 8;
				m_ea = m_r[n];
				WL(m_ea,m_fr[m] );
				WL(m_ea+4,m_fr[m+1] );
			}
		} else {              /* SZ = 0 */
			m_r[n] -= 4;
			m_ea = m_r[n];
			WL(m_ea,m_fr[m] );
		}
	}
}

/*  FMOV.S  FRm,@(R0,Rn) PR=0 SZ=0 1111nnnnmmmm0111 */
/*  FMOV    DRm,@(R0,Rn) PR=0 SZ=1 1111nnnnmmm00111 */
/*  FMOV    XDm,@(R0,Rn) PR=0 SZ=1 1111nnnnmmm10111 */
/*  FMOV    XDm,@(R0,Rn) PR=1      1111nnnnmmm10111 */
static inline void FMOVFRS0(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		m= m & 14;
		m_ea = m_r[0] + m_r[n];
		WL(m_ea,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] );
		WL(m_ea+4,m_xf[m+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] );
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (m & 1) {
				m= m & 14;
				m_ea = m_r[0] + m_r[n];
				WL(m_ea,m_xf[m] );
				WL(m_ea+4,m_xf[m+1] );
			} else {
				m_ea = m_r[0] + m_r[n];
				WL(m_ea,m_fr[m] );
				WL(m_ea+4,m_fr[m+1] );
			}
		} else {              /* SZ = 0 */
			m_ea = m_r[0] + m_r[n];
			WL(m_ea,m_fr[m] );
		}
	}
}

/*  FMOV.S  @(R0,Rm),FRn PR=0 SZ=0 1111nnnnmmmm0110 */
/*  FMOV    @(R0,Rm),DRn PR=0 SZ=1 1111nnn0mmmm0110 */
/*  FMOV    @(R0,Rm),XDn PR=0 SZ=1 1111nnn1mmmm0110 */
/*  FMOV    @(R0,Rm),XDn PR=1      1111nnn1mmmm0110 */
static inline void FMOVS0FR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n= n & 14;
		m_ea = m_r[0] + m_r[m];
		m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] = RL(m_ea );
		m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] = RL(m_ea+4 );
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (n & 1) {
				n= n & 14;
				m_ea = m_r[0] + m_r[m];
				m_xf[n] = RL(m_ea );
				m_xf[n+1] = RL(m_ea+4 );
			} else {
				m_ea = m_r[0] + m_r[m];
				m_fr[n] = RL(m_ea );
				m_fr[n+1] = RL(m_ea+4 );
			}
		} else {              /* SZ = 0 */
			m_ea = m_r[0] + m_r[m];
			m_fr[n] = RL(m_ea );
		}
	}
}

/*  FMOV.S  @Rm,FRn PR=0 SZ=0 1111nnnnmmmm1000 */
/*  FMOV    @Rm,DRn PR=0 SZ=1 1111nnn0mmmm1000 */
/*  FMOV    @Rm,XDn PR=0 SZ=1 1111nnn1mmmm1000 */
/*  FMOV    @Rm,XDn PR=1      1111nnn1mmmm1000 */
/*  FMOV    @Rm,DRn PR=1      1111nnn0mmmm1000 */
static inline void FMOVMRFR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		if (n & 1) {
			n= n & 14;
			m_ea = m_r[m];
			m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] = RL(m_ea );
			m_xf[n+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] = RL(m_ea+4 );
		} else {
			n= n & 14;
			m_ea = m_r[m];
			m_fr[n+NATIVE_ENDIAN_VALUE_LE_BE(1,0)] = RL(m_ea );
			m_fr[n+NATIVE_ENDIAN_VALUE_LE_BE(0,1)] = RL(m_ea+4 );
		}
	} else {              /* PR = 0 */
		if (m_fpu_sz) { /* SZ = 1 */
			if (n & 1) {
				n= n & 14;
				m_ea = m_r[m];
				m_xf[n] = RL(m_ea );
				m_xf[n+1] = RL(m_ea+4 );
			} else {
				n= n & 14;
				m_ea = m_r[m];
				m_fr[n] = RL(m_ea );
				m_fr[n+1] = RL(m_ea+4 );
			}
		} else {              /* SZ = 0 */
			m_ea = m_r[m];
			m_fr[n] = RL(m_ea );
		}
	}
}

/*  FMOV    FRm,FRn PR=0 SZ=0 FRm -> FRn 1111nnnnmmmm1100 */
/*  FMOV    DRm,DRn PR=0 SZ=1 DRm -> DRn 1111nnn0mmm01100 */
/*  FMOV    XDm,DRn PR=1      XDm -> DRn 1111nnn0mmm11100 */
/*  FMOV    DRm,XDn PR=1      DRm -> XDn 1111nnn1mmm01100 */
/*  FMOV    XDm,XDn PR=1      XDm -> XDn 1111nnn1mmm11100 */
static inline void FMOVFR(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if ((m_fpu_sz == 0) && (m_fpu_pr == 0)) /* SZ = 0 */
		m_fr[n] = m_fr[m];
	else { /* SZ = 1 or PR = 1 */
		if (m & 1) {
			if (n & 1) {
				m_xf[n & 14] = m_xf[m & 14];
				m_xf[n | 1] = m_xf[m | 1];
			} else {
				m_fr[n] = m_xf[m & 14];
				m_fr[n | 1] = m_xf[m | 1];
			}
		} else {
			if (n & 1) {
				m_xf[n & 14] = m_fr[m];
				m_xf[n | 1] = m_fr[m | 1]; // (a&14)+1 -> a|1
			} else {
				m_fr[n] = m_fr[m];
				m_fr[n | 1] = m_fr[m | 1];
			}
		}
	}
}

/*  FLDI1  FRn 1111nnnn10011101 */
static inline void FLDI1(const UINT16 opcode)
{
	m_fr[Rn] = 0x3F800000;
}

/*  FLDI0  FRn 1111nnnn10001101 */
static inline void FLDI0(const UINT16 opcode)
{
	m_fr[Rn] = 0;
}

/*  FLDS FRm,FPUL 1111mmmm00011101 */
static inline void  FLDS(const UINT16 opcode)
{
	m_fpul = m_fr[Rn];
}

/*  FSTS FPUL,FRn 1111nnnn00001101 */
static inline void  FSTS(const UINT16 opcode)
{
	m_fr[Rn] = m_fpul;
}

/* FRCHG 1111101111111101 */
void FRCHG()
{
	m_fpscr ^= FR;
	sh4_swap_fp_registers();
}

/* FSCHG 1111001111111101 */
void FSCHG()
{
	m_fpscr ^= SZ;
	m_fpu_sz = (m_fpscr & SZ) ? 1 : 0;
}

/* FTRC FRm,FPUL PR=0 1111mmmm00111101 */
/* FTRC DRm,FPUL PR=1 1111mmm000111101 */
static inline void FTRC(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		if(n & 1)
			fatalerror("SH-4: FTRC opcode used with n %d",n);

		n = n & 14;
		*((INT32 *)&m_fpul) = (INT32)FP_RFD(n);
	} else {              /* PR = 0 */
		/* read m_fr[n] as float -> truncate -> fpul(32) */
		*((INT32 *)&m_fpul) = (INT32)FP_RFS(n);
	}
}

/* FLOAT FPUL,FRn PR=0 1111nnnn00101101 */
/* FLOAT FPUL,DRn PR=1 1111nnn000101101 */
static inline void FLOAT(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		if(n & 1)
			fatalerror("SH-4: FLOAT opcode used with n %d",n);

		n = n & 14;
		FP_RFD(n) = (double)*((INT32 *)&m_fpul);
	} else {              /* PR = 0 */
		FP_RFS(n) = (float)*((INT32 *)&m_fpul);
	}
}

/* FNEG FRn PR=0 1111nnnn01001101 */
/* FNEG DRn PR=1 1111nnn001001101 */
static inline void FNEG(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		FP_RFD(n) = -FP_RFD(n);
	} else {              /* PR = 0 */
		FP_RFS(n) = -FP_RFS(n);
	}
}

/* FABS FRn PR=0 1111nnnn01011101 */
/* FABS DRn PR=1 1111nnn001011101 */
static inline void FABS(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
#ifdef LSB_FIRST
		n = n | 1; // n & 14 + 1
		m_fr[n] = m_fr[n] & 0x7fffffff;
#else
		n = n & 14;
		m_fr[n] = m_fr[n] & 0x7fffffff;
#endif
	} else {              /* PR = 0 */
		m_fr[n] = m_fr[n] & 0x7fffffff;
	}
}

/* FCMP/EQ FRm,FRn PR=0 1111nnnnmmmm0100 */
/* FCMP/EQ DRm,DRn PR=1 1111nnn0mmm00100 */
static inline void FCMP_EQ(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		if (FP_RFD(n) == FP_RFD(m))
			m_sr |= T;
		else
			m_sr &= ~T;
	} else {              /* PR = 0 */
		if (FP_RFS(n) == FP_RFS(m))
			m_sr |= T;
		else
			m_sr &= ~T;
	}
}

/* FCMP/GT FRm,FRn PR=0 1111nnnnmmmm0101 */
/* FCMP/GT DRm,DRn PR=1 1111nnn0mmm00101 */
static inline void FCMP_GT(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		if (FP_RFD(n) > FP_RFD(m))
			m_sr |= T;
		else
			m_sr &= ~T;
	} else {              /* PR = 0 */
		if (FP_RFS(n) > FP_RFS(m))
			m_sr |= T;
		else
			m_sr &= ~T;
	}
}

/* FCNVDS DRm,FPUL PR=1 1111mmm010111101 */
static inline void FCNVDS(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		if (m_fpscr & RM)
			m_fr[n | NATIVE_ENDIAN_VALUE_LE_BE(0,1)] &= 0xe0000000; /* round toward zero*/
		*((float *)&m_fpul) = (float)FP_RFD(n);
	}
}

/* FCNVSD FPUL, DRn PR=1 1111nnn010101101 */
static inline void FCNVSD(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		FP_RFD(n) = (double)*((float *)&m_fpul);
	}
}

/* FADD FRm,FRn PR=0 1111nnnnmmmm0000 */
/* FADD DRm,DRn PR=1 1111nnn0mmm00000 */
static inline void FADD(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		FP_RFD(n) = FP_RFD(n) + FP_RFD(m);
	} else {              /* PR = 0 */
		FP_RFS(n) = FP_RFS(n) + FP_RFS(m);
	}
}

/* FSUB FRm,FRn PR=0 1111nnnnmmmm0001 */
/* FSUB DRm,DRn PR=1 1111nnn0mmm00001 */
static inline void FSUB(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		FP_RFD(n) = FP_RFD(n) - FP_RFD(m);
	} else {              /* PR = 0 */
		FP_RFS(n) = FP_RFS(n) - FP_RFS(m);
	}
}


/* FMUL FRm,FRn PR=0 1111nnnnmmmm0010 */
/* FMUL DRm,DRn PR=1 1111nnn0mmm00010 */
static inline void FMUL(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		FP_RFD(n) = FP_RFD(n) * FP_RFD(m);
	} else {              /* PR = 0 */
		FP_RFS(n) = FP_RFS(n) * FP_RFS(m);
	}
}

/* FDIV FRm,FRn PR=0 1111nnnnmmmm0011 */
/* FDIV DRm,DRn PR=1 1111nnn0mmm00011 */
static inline void FDIV(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		m = m & 14;
		if (FP_RFD(m) == 0)
			return;
		FP_RFD(n) = FP_RFD(n) / FP_RFD(m);
	} else {              /* PR = 0 */
		if (FP_RFS(m) == 0)
			return;
		FP_RFS(n) = FP_RFS(n) / FP_RFS(m);
	}
}

/* FMAC FR0,FRm,FRn PR=0 1111nnnnmmmm1110 */
static inline void FMAC(const UINT16 opcode)
{
	UINT32 m = Rm; UINT32 n = Rn;

	if (m_fpu_pr == 0) { /* PR = 0 */
		FP_RFS(n) = (FP_RFS(0) * FP_RFS(m)) + FP_RFS(n);
	}
}

/* FSQRT FRn PR=0 1111nnnn01101101 */
/* FSQRT DRn PR=1 1111nnnn01101101 */
static inline void FSQRT(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (m_fpu_pr) { /* PR = 1 */
		n = n & 14;
		if (FP_RFD(n) < 0)
			return;
		FP_RFD(n) = sqrtf(FP_RFD(n));
	} else {              /* PR = 0 */
		if (FP_RFS(n) < 0)
			return;
		FP_RFS(n) = sqrtf(FP_RFS(n));
	}
}

/* FSRRA FRn PR=0 1111nnnn01111101 */
static inline void FSRRA(const UINT16 opcode)
{
	UINT32 n = Rn;

	if (FP_RFS(n) < 0)
		return;
	FP_RFS(n) = 1.0 / sqrtf(FP_RFS(n));
}

/*  FSSCA FPUL,FRn PR=0 1111nnn011111101 */
void FSSCA(const UINT16 opcode)
{
	UINT32 n = Rn;

float angle;

	angle = (((float)(m_fpul & 0xFFFF)) / 65536.0) * 2.0 * M_PI;
	FP_RFS(n) = sinf(angle);
	FP_RFS(n+1) = cosf(angle);
}

/* FIPR FVm,FVn PR=0 1111nnmm11101101 */
static inline void FIPR(const UINT16 opcode)
{
	UINT32 n = Rn;

UINT32 m;
float ml[4];
int a;

	m = (n & 3) << 2;
	n = n & 12;
	for (a = 0;a < 4;a++)
		ml[a] = FP_RFS(n+a) * FP_RFS(m+a);
	FP_RFS(n+3) = ml[0] + ml[1] + ml[2] + ml[3];
}

/* FTRV XMTRX,FVn PR=0 1111nn0111111101 */
void FTRV(const UINT16 opcode)
{
	UINT32 n = Rn;

int i,j;
float sum[4];

	n = n & 12;
	for (i = 0;i < 4;i++) {
		sum[i] = 0;
		for (j=0;j < 4;j++)
			sum[i] += FP_XFS((j << 2) + i)*FP_RFS(n + j);
	}
	for (i = 0;i < 4;i++)
		FP_RFS(n + i) = sum[i];
}

static inline void op1111_0xf13(const UINT16 opcode)
{
	if (opcode & 0x100) {
			if (opcode & 0x200) {
				switch (opcode & 0xC00)
				{
					case 0x000:
						FSCHG();
						break;
					case 0x800:
						FRCHG();
						break;
					default:
						//debugger_break(machine());
						break;
				}
			} else {
				FTRV(opcode);
			}
		} else {
			FSSCA(opcode);
		}
}

static void dbreak(const UINT16 opcode)
{
	//debugger_break(machine());
}


static inline void op1111_0x13(UINT16 opcode)
{
	switch((opcode >> 4) & 0x0f)
	{
		case 0x00:  FSTS(opcode); break;
		case 0x01:  FLDS(opcode); break;
		case 0x02:  FLOAT(opcode); break;
		case 0x03:  FTRC(opcode); break;
		case 0x04:  FNEG(opcode); break;
		case 0x05:  FABS(opcode); break;
		case 0x06:  FSQRT(opcode); break;
		case 0x07:  FSRRA(opcode); break;
		case 0x08:  FLDI0(opcode); break;
		case 0x09:  FLDI1(opcode); break;
		case 0x0a:  FCNVSD(opcode); break;
		case 0x0b:  FCNVDS(opcode); break;
		case 0x0c:  dbreak(opcode); break;
		case 0x0d:  dbreak(opcode); break;
		case 0x0e:  FIPR(opcode); break;
		case 0x0f:  op1111_0xf13(opcode); break;
	}
}


/*****************************************************************************
 *  MAME CPU INTERFACE
 *****************************************************************************/

static void sh34_device_reset()
{
	m_ppc = 0;
	m_spc = 0;
	m_pr = 0;
	m_sr = 0;
	m_ssr = 0;
	m_gbr = 0;
	m_vbr = 0;
	m_mach = 0;
	m_macl = 0;
	memset(m_r, 0, sizeof(m_r));
	memset(m_rbnk, 0, sizeof(m_rbnk));
	m_sgr = 0;
	memset(m_fr, 0, sizeof(m_fr));
	memset(m_xf, 0, sizeof(m_xf));
	m_ea = 0;
	m_delay = 0;
	m_cpu_off = 0;
	m_pending_irq = 0;
	m_test_irq = 0;
	memset(m_exception_priority, 0, sizeof(m_exception_priority));
	memset(m_exception_requesting, 0, sizeof(m_exception_requesting));
	memset(m_m, 0, sizeof(m_m));
	memset(m_sh3internal_upper, 0, sizeof(m_sh3internal_upper));
	memset(m_sh3internal_lower, 0, sizeof(m_sh3internal_lower));
	memset(m_irq_line_state, 0, sizeof(m_irq_line_state));
	m_SH4_TSTR = 0;
	m_SH4_TCNT0 = 0;
	m_SH4_TCNT1 = 0;
	m_SH4_TCNT2 = 0;
	m_SH4_TCR0 = 0;
	m_SH4_TCR1 = 0;
	m_SH4_TCR2 = 0;
	m_SH4_TCOR0 = 0;
	m_SH4_TCOR1 = 0;
	m_SH4_TCOR2 = 0;
	m_SH4_TOCR = 0;
	m_SH4_TCPR2 = 0;
	m_SH4_IPRA = 0;
	m_SH4_IPRC = 0;
	m_SH4_SAR0 = 0;
	m_SH4_SAR1 = 0;
	m_SH4_SAR2 = 0;
	m_SH4_SAR3 = 0;
	m_SH4_DAR0 = 0;
	m_SH4_DAR1 = 0;
	m_SH4_DAR2 = 0;
	m_SH4_DAR3 = 0;
	m_SH4_CHCR0 = 0;
	m_SH4_CHCR1 = 0;
	m_SH4_CHCR2 = 0;
	m_SH4_CHCR3 = 0;
	m_SH4_DMATCR0 = 0;
	m_SH4_DMATCR1 = 0;
	m_SH4_DMATCR2 = 0;
	m_SH4_DMATCR3 = 0;
	m_SH4_DMAOR = 0;
	m_nmi_line_state = 0;
	m_frt_input = 0;
	m_internal_irq_vector = 0;
	m_refresh_timer_base = 0;
	memset(m_dma_timer_active, 0, sizeof(m_dma_timer_active));
	memset(m_dma_source, 0, sizeof(m_dma_source));
	memset(m_dma_destination, 0, sizeof(m_dma_destination));
	memset(m_dma_count, 0, sizeof(m_dma_count));
	memset(m_dma_wordsize, 0, sizeof(m_dma_wordsize));
	memset(m_dma_source_increment, 0, sizeof(m_dma_source_increment));
	memset(m_dma_destination_increment, 0, sizeof(m_dma_destination_increment));
	memset(m_dma_mode, 0, sizeof(m_dma_mode));
	m_ioport16_pullup = 0;
	m_ioport16_direction = 0;
	m_ioport4_pullup = 0;
	m_ioport4_direction = 0;

	sh4_default_exception_priorities();

	//m_rtc_timer->adjust(attotime::from_hz(128)); sh4 only.

	m_pc = 0xa0000000;
	m_r[15] = RL(4);
	m_sr = 0x700000f0;
	m_fpscr = 0x00040001;
	m_fpu_sz = (m_fpscr & SZ) ? 1 : 0;
	m_fpu_pr = (m_fpscr & PR) ? 1 : 0;
	m_fpul = 0;
	m_dbr = 0;

	m_internal_irq_level = -1;
	m_irln = 15;
	m_sleep_mode = 0;

	m_sh4_mmu_enabled = 0;

	m_sh4_icount = 0;
	sh3_total_cycles = 0;
	sh3_end_run = 0;

	memset(AreaWS1, 0, sizeof(AreaWS1));
	memset(AreaWS2, 0, sizeof(AreaWS2));
	area_cur = 0;
	area_last = 0;
	area_write = 0;
}

/*-------------------------------------------------
    sh3_reset - reset the processor
-------------------------------------------------*/

void Sh3Reset()
{
    sh3_battle_code_invalidate_all();
	sh3_drc_reset();
	sh34_device_reset();

	m_SH4_TCOR0 = 0xffffffff;
	m_SH4_TCNT0 = 0xffffffff;
	m_SH4_TCOR1 = 0xffffffff;
	m_SH4_TCNT1 = 0xffffffff;
	m_SH4_TCOR2 = 0xffffffff;
	m_SH4_TCNT2 = 0xffffffff;

	m_timer[0].reset();
	m_timer[1].reset();
	m_timer[2].reset();

	m_dma_timer[0].reset();
	m_dma_timer[1].reset();
	m_dma_timer[2].reset();
	m_dma_timer[3].reset();

	cave_blitter_delay.reset();
}

#if 0
// no sh4 -dink
void sh4_base_device::device_reset()
{
	device_reset();

	m_m[RCR2] = 0x09;
	m_SH4_TCOR0 = 0xffffffff;
	m_SH4_TCNT0 = 0xffffffff;
	m_SH4_TCOR1 = 0xffffffff;
	m_SH4_TCNT1 = 0xffffffff;
	m_SH4_TCOR2 = 0xffffffff;
	m_SH4_TCNT2 = 0xffffffff;
}
#endif

static inline void execute_one_0000(const UINT16 opcode)
{
	switch(opcode & 0xff)
	{
		// 0x00
		case 0x00:  NOP(opcode); break;
		case 0x10:  NOP(opcode); break;
		case 0x20:  NOP(opcode); break;
		case 0x30:  NOP(opcode); break;
		case 0x40:  NOP(opcode); break;
		case 0x50:  NOP(opcode); break;
		case 0x60:  NOP(opcode); break;
		case 0x70:  NOP(opcode); break;
		case 0x80:  NOP(opcode); break;
		case 0x90:  NOP(opcode); break;
		case 0xa0:  NOP(opcode); break;
		case 0xb0:  NOP(opcode); break;
		case 0xc0:  NOP(opcode); break;
		case 0xd0:  NOP(opcode); break;
		case 0xe0:  NOP(opcode); break;
		case 0xf0:  NOP(opcode); break;
		// 0x10
		case 0x01:  NOP(opcode); break;
		case 0x11:  NOP(opcode); break;
		case 0x21:  NOP(opcode); break;
		case 0x31:  NOP(opcode); break;
		case 0x41:  NOP(opcode); break;
		case 0x51:  NOP(opcode); break;
		case 0x61:  NOP(opcode); break;
		case 0x71:  NOP(opcode); break;
		case 0x81:  NOP(opcode); break;
		case 0x91:  NOP(opcode); break;
		case 0xa1:  NOP(opcode); break;
		case 0xb1:  NOP(opcode); break;
		case 0xc1:  NOP(opcode); break;
		case 0xd1:  NOP(opcode); break;
		case 0xe1:  NOP(opcode); break;
		case 0xf1:  NOP(opcode); break;
		// 0x20
		case 0x02:  STCSR(opcode); break;
		case 0x12:  STCGBR(opcode); break;
		case 0x22:  STCVBR(opcode); break;
		case 0x32:  STCSSR(opcode); break;
		case 0x42:  STCSPC(opcode); break;
		case 0x52:  NOP(opcode); break;
		case 0x62:  NOP(opcode); break;
		case 0x72:  NOP(opcode); break;
		case 0x82:  STCRBANK(opcode); break;
		case 0x92:  STCRBANK(opcode); break;
		case 0xa2:  STCRBANK(opcode); break;
		case 0xb2:  STCRBANK(opcode); break;
		case 0xc2:  STCRBANK(opcode); break;
		case 0xd2:  STCRBANK(opcode); break;
		case 0xe2:  STCRBANK(opcode); break;
		case 0xf2:  STCRBANK(opcode); break;
		// 0x30
		case 0x03:  BSRF(opcode); break;
		case 0x13:  NOP(opcode); break;
		case 0x23:  BRAF(opcode); break;
		case 0x33:  NOP(opcode); break;
		case 0x43:  NOP(opcode); break;
		case 0x53:  NOP(opcode); break;
		case 0x63:  NOP(opcode); break;
		case 0x73:  NOP(opcode); break;
		case 0x83:  PREFM(opcode); break;
		case 0x93:  TODO(opcode); break;
		case 0xa3:  TODO(opcode); break;
		case 0xb3:  TODO(opcode); break;
		case 0xc3:  MOVCAL(opcode); break;
		case 0xd3:  NOP(opcode); break;
		case 0xe3:  NOP(opcode); break;
		case 0xf3:  NOP(opcode); break;
		// 0x40
		case 0x04:  MOVBS0(opcode); break;
		case 0x14:  MOVBS0(opcode); break;
		case 0x24:  MOVBS0(opcode); break;
		case 0x34:  MOVBS0(opcode); break;
		case 0x44:  MOVBS0(opcode); break;
		case 0x54:  MOVBS0(opcode); break;
		case 0x64:  MOVBS0(opcode); break;
		case 0x74:  MOVBS0(opcode); break;
		case 0x84:  MOVBS0(opcode); break;
		case 0x94:  MOVBS0(opcode); break;
		case 0xa4:  MOVBS0(opcode); break;
		case 0xb4:  MOVBS0(opcode); break;
		case 0xc4:  MOVBS0(opcode); break;
		case 0xd4:  MOVBS0(opcode); break;
		case 0xe4:  MOVBS0(opcode); break;
		case 0xf4:  MOVBS0(opcode); break;
		// 0x50
		case 0x05:  MOVWS0(opcode); break;
		case 0x15:  MOVWS0(opcode); break;
		case 0x25:  MOVWS0(opcode); break;
		case 0x35:  MOVWS0(opcode); break;
		case 0x45:  MOVWS0(opcode); break;
		case 0x55:  MOVWS0(opcode); break;
		case 0x65:  MOVWS0(opcode); break;
		case 0x75:  MOVWS0(opcode); break;
		case 0x85:  MOVWS0(opcode); break;
		case 0x95:  MOVWS0(opcode); break;
		case 0xa5:  MOVWS0(opcode); break;
		case 0xb5:  MOVWS0(opcode); break;
		case 0xc5:  MOVWS0(opcode); break;
		case 0xd5:  MOVWS0(opcode); break;
		case 0xe5:  MOVWS0(opcode); break;
		case 0xf5:  MOVWS0(opcode); break;
		// 0x60
		case 0x06:  MOVLS0(opcode); break;
		case 0x16:  MOVLS0(opcode); break;
		case 0x26:  MOVLS0(opcode); break;
		case 0x36:  MOVLS0(opcode); break;
		case 0x46:  MOVLS0(opcode); break;
		case 0x56:  MOVLS0(opcode); break;
		case 0x66:  MOVLS0(opcode); break;
		case 0x76:  MOVLS0(opcode); break;
		case 0x86:  MOVLS0(opcode); break;
		case 0x96:  MOVLS0(opcode); break;
		case 0xa6:  MOVLS0(opcode); break;
		case 0xb6:  MOVLS0(opcode); break;
		case 0xc6:  MOVLS0(opcode); break;
		case 0xd6:  MOVLS0(opcode); break;
		case 0xe6:  MOVLS0(opcode); break;
		case 0xf6:  MOVLS0(opcode); break;
		// 0x70
		case 0x07:  MULL(opcode); break;
		case 0x17:  MULL(opcode); break;
		case 0x27:  MULL(opcode); break;
		case 0x37:  MULL(opcode); break;
		case 0x47:  MULL(opcode); break;
		case 0x57:  MULL(opcode); break;
		case 0x67:  MULL(opcode); break;
		case 0x77:  MULL(opcode); break;
		case 0x87:  MULL(opcode); break;
		case 0x97:  MULL(opcode); break;
		case 0xa7:  MULL(opcode); break;
		case 0xb7:  MULL(opcode); break;
		case 0xc7:  MULL(opcode); break;
		case 0xd7:  MULL(opcode); break;
		case 0xe7:  MULL(opcode); break;
		case 0xf7:  MULL(opcode); break;
		// 0x80
		case 0x08:  CLRT(opcode); break;
		case 0x18:  SETT(opcode); break;
		case 0x28:  CLRMAC(opcode); break;
		case 0x38:  TODO(opcode); break;
		case 0x48:  CLRS(opcode); break;
		case 0x58:  SETS(opcode); break;
		case 0x68:  NOP(opcode); break;
		case 0x78:  NOP(opcode); break;
		case 0x88:  CLRT(opcode); break;
		case 0x98:  SETT(opcode); break;
		case 0xa8:  CLRMAC(opcode); break;
		case 0xb8:  TODO(opcode); break;
		case 0xc8:  CLRS(opcode); break;
		case 0xd8:  SETS(opcode); break;
		case 0xe8:  NOP(opcode); break;
		case 0xf8:  NOP(opcode); break;
		// 0x90
		case 0x09:  NOP(opcode); break;
		case 0x19:  DIV0U(opcode); break;
		case 0x29:  MOVT(opcode); break;
		case 0x39:  NOP(opcode); break;
		case 0x49:  NOP(opcode); break;
		case 0x59:  DIV0U(opcode); break;
		case 0x69:  MOVT(opcode); break;
		case 0x79:  NOP(opcode); break;
		case 0x89:  NOP(opcode); break;
		case 0x99:  DIV0U(opcode); break;
		case 0xa9:  MOVT(opcode); break;
		case 0xb9:  NOP(opcode); break;
		case 0xc9:  NOP(opcode); break;
		case 0xd9:  DIV0U(opcode); break;
		case 0xe9:  MOVT(opcode); break;
		case 0xf9:  NOP(opcode); break;
		// 0xa0
		case 0x0a:  STSMACH(opcode); break;
		case 0x1a:  STSMACL(opcode); break;
		case 0x2a:  STSPR(opcode); break;
		case 0x3a:  STCSGR(opcode); break;
		case 0x4a:  NOP(opcode); break;
		case 0x5a:  STSFPUL(opcode); break;
		case 0x6a:  STSFPSCR(opcode); break;
		case 0x7a:  STCDBR(opcode); break;
		case 0x8a:  STSMACH(opcode); break;
		case 0x9a:  STSMACL(opcode); break;
		case 0xaa:  STSPR(opcode); break;
		case 0xba:  STCSGR(opcode); break;
		case 0xca:  NOP(opcode); break;
		case 0xda:  STSFPUL(opcode); break;
		case 0xea:  STSFPSCR(opcode); break;
		case 0xfa:  STCDBR(opcode); break;
		// 0xb0
		case 0x0b:  RTS(opcode); break;
		case 0x1b:  SLEEP(opcode); break;
		case 0x2b:  RTE(opcode); break;
		case 0x3b:  NOP(opcode); break;
		case 0x4b:  RTS(opcode); break;
		case 0x5b:  SLEEP(opcode); break;
		case 0x6b:  RTE(opcode); break;
		case 0x7b:  NOP(opcode); break;
		case 0x8b:  RTS(opcode); break;
		case 0x9b:  SLEEP(opcode); break;
		case 0xab:  RTE(opcode); break;
		case 0xbb:  NOP(opcode); break;
		case 0xcb:  RTS(opcode); break;
		case 0xdb:  SLEEP(opcode); break;
		case 0xeb:  RTE(opcode); break;
		case 0xfb:  NOP(opcode); break;
		// 0xc0
		case 0x0c:  MOVBL0(opcode); break;
		case 0x1c:  MOVBL0(opcode); break;
		case 0x2c:  MOVBL0(opcode); break;
		case 0x3c:  MOVBL0(opcode); break;
		case 0x4c:  MOVBL0(opcode); break;
		case 0x5c:  MOVBL0(opcode); break;
		case 0x6c:  MOVBL0(opcode); break;
		case 0x7c:  MOVBL0(opcode); break;
		case 0x8c:  MOVBL0(opcode); break;
		case 0x9c:  MOVBL0(opcode); break;
		case 0xac:  MOVBL0(opcode); break;
		case 0xbc:  MOVBL0(opcode); break;
		case 0xcc:  MOVBL0(opcode); break;
		case 0xdc:  MOVBL0(opcode); break;
		case 0xec:  MOVBL0(opcode); break;
		case 0xfc:  MOVBL0(opcode); break;
		// 0xd0
		case 0x0d:  MOVWL0(opcode); break;
		case 0x1d:  MOVWL0(opcode); break;
		case 0x2d:  MOVWL0(opcode); break;
		case 0x3d:  MOVWL0(opcode); break;
		case 0x4d:  MOVWL0(opcode); break;
		case 0x5d:  MOVWL0(opcode); break;
		case 0x6d:  MOVWL0(opcode); break;
		case 0x7d:  MOVWL0(opcode); break;
		case 0x8d:  MOVWL0(opcode); break;
		case 0x9d:  MOVWL0(opcode); break;
		case 0xad:  MOVWL0(opcode); break;
		case 0xbd:  MOVWL0(opcode); break;
		case 0xcd:  MOVWL0(opcode); break;
		case 0xdd:  MOVWL0(opcode); break;
		case 0xed:  MOVWL0(opcode); break;
		case 0xfd:  MOVWL0(opcode); break;
		// 0xe0
		case 0x0e:  MOVLL0(opcode); break;
		case 0x1e:  MOVLL0(opcode); break;
		case 0x2e:  MOVLL0(opcode); break;
		case 0x3e:  MOVLL0(opcode); break;
		case 0x4e:  MOVLL0(opcode); break;
		case 0x5e:  MOVLL0(opcode); break;
		case 0x6e:  MOVLL0(opcode); break;
		case 0x7e:  MOVLL0(opcode); break;
		case 0x8e:  MOVLL0(opcode); break;
		case 0x9e:  MOVLL0(opcode); break;
		case 0xae:  MOVLL0(opcode); break;
		case 0xbe:  MOVLL0(opcode); break;
		case 0xce:  MOVLL0(opcode); break;
		case 0xde:  MOVLL0(opcode); break;
		case 0xee:  MOVLL0(opcode); break;
		case 0xfe:  MOVLL0(opcode); break;
		// 0xf0
		case 0x0f:  MAC_L(opcode); break;
		case 0x1f:  MAC_L(opcode); break;
		case 0x2f:  MAC_L(opcode); break;
		case 0x3f:  MAC_L(opcode); break;
		case 0x4f:  MAC_L(opcode); break;
		case 0x5f:  MAC_L(opcode); break;
		case 0x6f:  MAC_L(opcode); break;
		case 0x7f:  MAC_L(opcode); break;
		case 0x8f:  MAC_L(opcode); break;
		case 0x9f:  MAC_L(opcode); break;
		case 0xaf:  MAC_L(opcode); break;
		case 0xbf:  MAC_L(opcode); break;
		case 0xcf:  MAC_L(opcode); break;
		case 0xdf:  MAC_L(opcode); break;
		case 0xef:  MAC_L(opcode); break;
		case 0xff:  MAC_L(opcode); break;
	}
}

static inline void execute_one_4000(const UINT16 opcode)
{
	switch(opcode & 0xff)
	{
		// 0x00
		case 0x00:  SHLL(opcode); break;
		case 0x10:  DT(opcode); break;
		case 0x20:  SHAL(opcode); break;
		case 0x30:  NOP(opcode); break;
		case 0x40:  SHLL(opcode); break;
		case 0x50:  DT(opcode); break;
		case 0x60:  SHAL(opcode); break;
		case 0x70:  NOP(opcode); break;
		case 0x80:  SHLL(opcode); break;
		case 0x90:  DT(opcode); break;
		case 0xa0:  SHAL(opcode); break;
		case 0xb0:  NOP(opcode); break;
		case 0xc0:  SHLL(opcode); break;
		case 0xd0:  DT(opcode); break;
		case 0xe0:  SHAL(opcode); break;
		case 0xf0:  NOP(opcode); break;
		// 0x10
		case 0x01:  SHLR(opcode); break;
		case 0x11:  CMPPZ(opcode); break;
		case 0x21:  SHAR(opcode); break;
		case 0x31:  NOP(opcode); break;
		case 0x41:  SHLR(opcode); break;
		case 0x51:  CMPPZ(opcode); break;
		case 0x61:  SHAR(opcode); break;
		case 0x71:  NOP(opcode); break;
		case 0x81:  SHLR(opcode); break;
		case 0x91:  CMPPZ(opcode); break;
		case 0xa1:  SHAR(opcode); break;
		case 0xb1:  NOP(opcode); break;
		case 0xc1:  SHLR(opcode); break;
		case 0xd1:  CMPPZ(opcode); break;
		case 0xe1:  SHAR(opcode); break;
		case 0xf1:  NOP(opcode); break;
		// 0x20
		case 0x02:  STSMMACH(opcode); break;
		case 0x12:  STSMMACL(opcode); break;
		case 0x22:  STSMPR(opcode); break;
		case 0x32:  STCMSGR(opcode); break;
		case 0x42:  NOP(opcode); break;
		case 0x52:  STSMFPUL(opcode); break;
		case 0x62:  STSMFPSCR(opcode); break;
		case 0x72:  NOP(opcode); break;
		case 0x82:  NOP(opcode); break;
		case 0x92:  NOP(opcode); break;
		case 0xa2:  NOP(opcode); break;
		case 0xb2:  NOP(opcode); break;
		case 0xc2:  NOP(opcode); break;
		case 0xd2:  NOP(opcode); break;
		case 0xe2:  NOP(opcode); break;
		case 0xf2:  STCMDBR(opcode); break;
		// 0x30
		case 0x03:  STCMSR(opcode); break;
		case 0x13:  STCMGBR(opcode); break;
		case 0x23:  STCMVBR(opcode); break;
		case 0x33:  STCMSSR(opcode); break;
		case 0x43:  STCMSPC(opcode); break;
		case 0x53:  NOP(opcode); break;
		case 0x63:  NOP(opcode); break;
		case 0x73:  NOP(opcode); break;
		case 0x83:  STCMRBANK(opcode); break;
		case 0x93:  STCMRBANK(opcode); break;
		case 0xa3:  STCMRBANK(opcode); break;
		case 0xb3:  STCMRBANK(opcode); break;
		case 0xc3:  STCMRBANK(opcode); break;
		case 0xd3:  STCMRBANK(opcode); break;
		case 0xe3:  STCMRBANK(opcode); break;
		case 0xf3:  STCMRBANK(opcode); break;
		// 0x40
		case 0x04:  ROTL(opcode); break;
		case 0x14:  NOP(opcode); break;
		case 0x24:  ROTCL(opcode); break;
		case 0x34:  NOP(opcode); break;
		case 0x44:  ROTL(opcode); break;
		case 0x54:  NOP(opcode); break;
		case 0x64:  ROTCL(opcode); break;
		case 0x74:  NOP(opcode); break;
		case 0x84:  ROTL(opcode); break;
		case 0x94:  NOP(opcode); break;
		case 0xa4:  ROTCL(opcode); break;
		case 0xb4:  NOP(opcode); break;
		case 0xc4:  ROTL(opcode); break;
		case 0xd4:  NOP(opcode); break;
		case 0xe4:  ROTCL(opcode); break;
		case 0xf4:  NOP(opcode); break;
		// 0x50
		case 0x05:  ROTR(opcode); break;
		case 0x15:  CMPPL(opcode); break;
		case 0x25:  ROTCR(opcode); break;
		case 0x35:  NOP(opcode); break;
		case 0x45:  ROTR(opcode); break;
		case 0x55:  CMPPL(opcode); break;
		case 0x65:  ROTCR(opcode); break;
		case 0x75:  NOP(opcode); break;
		case 0x85:  ROTR(opcode); break;
		case 0x95:  CMPPL(opcode); break;
		case 0xa5:  ROTCR(opcode); break;
		case 0xb5:  NOP(opcode); break;
		case 0xc5:  ROTR(opcode); break;
		case 0xd5:  CMPPL(opcode); break;
		case 0xe5:  ROTCR(opcode); break;
		case 0xf5:  NOP(opcode); break;
		// 0x60
		case 0x06:  LDSMMACH(opcode); break;
		case 0x16:  LDSMMACL(opcode); break;
		case 0x26:  LDSMPR(opcode); break;
		case 0x36:  NOP(opcode); break;
		case 0x46:  NOP(opcode); break;
		case 0x56:  LDSMFPUL(opcode); break;
		case 0x66:  LDSMFPSCR(opcode); break;
		case 0x76:  NOP(opcode); break;
		case 0x86:  NOP(opcode); break;
		case 0x96:  NOP(opcode); break;
		case 0xa6:  NOP(opcode); break;
		case 0xb6:  NOP(opcode); break;
		case 0xc6:  NOP(opcode); break;
		case 0xd6:  NOP(opcode); break;
		case 0xe6:  NOP(opcode); break;
		case 0xf6:  LDCMDBR(opcode); break;
		// 0x70
		case 0x07:  LDCMSR(opcode); break;
		case 0x17:  LDCMGBR(opcode); break;
		case 0x27:  LDCMVBR(opcode); break;
		case 0x37:  LDCMSSR(opcode); break;
		case 0x47:  LDCMSPC(opcode); break;
		case 0x57:  NOP(opcode); break;
		case 0x67:  NOP(opcode); break;
		case 0x77:  NOP(opcode); break;
		case 0x87:  LDCMRBANK(opcode); break;
		case 0x97:  LDCMRBANK(opcode); break;
		case 0xa7:  LDCMRBANK(opcode); break;
		case 0xb7:  LDCMRBANK(opcode); break;
		case 0xc7:  LDCMRBANK(opcode); break;
		case 0xd7:  LDCMRBANK(opcode); break;
		case 0xe7:  LDCMRBANK(opcode); break;
		case 0xf7:  LDCMRBANK(opcode); break;
		// 0x80
		case 0x08:  SHLL2(opcode); break;
		case 0x18:  SHLL8(opcode); break;
		case 0x28:  SHLL16(opcode); break;
		case 0x38:  NOP(opcode); break;
		case 0x48:  SHLL2(opcode); break;
		case 0x58:  SHLL8(opcode); break;
		case 0x68:  SHLL16(opcode); break;
		case 0x78:  NOP(opcode); break;
		case 0x88:  SHLL2(opcode); break;
		case 0x98:  SHLL8(opcode); break;
		case 0xa8:  SHLL16(opcode); break;
		case 0xb8:  NOP(opcode); break;
		case 0xc8:  SHLL2(opcode); break;
		case 0xd8:  SHLL8(opcode); break;
		case 0xe8:  SHLL16(opcode); break;
		case 0xf8:  NOP(opcode); break;
		// 0x90
		case 0x09:  SHLR2(opcode); break;
		case 0x19:  SHLR8(opcode); break;
		case 0x29:  SHLR16(opcode); break;
		case 0x39:  NOP(opcode); break;
		case 0x49:  SHLR2(opcode); break;
		case 0x59:  SHLR8(opcode); break;
		case 0x69:  SHLR16(opcode); break;
		case 0x79:  NOP(opcode); break;
		case 0x89:  SHLR2(opcode); break;
		case 0x99:  SHLR8(opcode); break;
		case 0xa9:  SHLR16(opcode); break;
		case 0xb9:  NOP(opcode); break;
		case 0xc9:  SHLR2(opcode); break;
		case 0xd9:  SHLR8(opcode); break;
		case 0xe9:  SHLR16(opcode); break;
		case 0xf9:  NOP(opcode); break;
		// 0xa0
		case 0x0a:  LDSMACH(opcode); break;
		case 0x1a:  LDSMACL(opcode); break;
		case 0x2a:  LDSPR(opcode); break;
		case 0x3a:  NOP(opcode); break;
		case 0x4a:  NOP(opcode); break;
		case 0x5a:  LDSFPUL(opcode); break;
		case 0x6a:  LDSFPSCR(opcode); break;
		case 0x7a:  NOP(opcode); break;
		case 0x8a:  NOP(opcode); break;
		case 0x9a:  NOP(opcode); break;
		case 0xaa:  NOP(opcode); break;
		case 0xba:  NOP(opcode); break;
		case 0xca:  NOP(opcode); break;
		case 0xda:  NOP(opcode); break;
		case 0xea:  NOP(opcode); break;
		case 0xfa:  LDCDBR(opcode); break;
		// 0xb0
		case 0x0b:  JSR(opcode); break;
		case 0x1b:  TAS(opcode); break;
		case 0x2b:  JMP(opcode); break;
		case 0x3b:  NOP(opcode); break;
		case 0x4b:  JSR(opcode); break;
		case 0x5b:  TAS(opcode); break;
		case 0x6b:  JMP(opcode); break;
		case 0x7b:  NOP(opcode); break;
		case 0x8b:  JSR(opcode); break;
		case 0x9b:  TAS(opcode); break;
		case 0xab:  JMP(opcode); break;
		case 0xbb:  NOP(opcode); break;
		case 0xcb:  JSR(opcode); break;
		case 0xdb:  TAS(opcode); break;
		case 0xeb:  JMP(opcode); break;
		case 0xfb:  NOP(opcode); break;
		// 0xc0
		case 0x0c:  SHAD(opcode); break;
		case 0x1c:  SHAD(opcode); break;
		case 0x2c:  SHAD(opcode); break;
		case 0x3c:  SHAD(opcode); break;
		case 0x4c:  SHAD(opcode); break;
		case 0x5c:  SHAD(opcode); break;
		case 0x6c:  SHAD(opcode); break;
		case 0x7c:  SHAD(opcode); break;
		case 0x8c:  SHAD(opcode); break;
		case 0x9c:  SHAD(opcode); break;
		case 0xac:  SHAD(opcode); break;
		case 0xbc:  SHAD(opcode); break;
		case 0xcc:  SHAD(opcode); break;
		case 0xdc:  SHAD(opcode); break;
		case 0xec:  SHAD(opcode); break;
		case 0xfc:  SHAD(opcode); break;
		// 0xd0
		case 0x0d:  SHLD(opcode); break;
		case 0x1d:  SHLD(opcode); break;
		case 0x2d:  SHLD(opcode); break;
		case 0x3d:  SHLD(opcode); break;
		case 0x4d:  SHLD(opcode); break;
		case 0x5d:  SHLD(opcode); break;
		case 0x6d:  SHLD(opcode); break;
		case 0x7d:  SHLD(opcode); break;
		case 0x8d:  SHLD(opcode); break;
		case 0x9d:  SHLD(opcode); break;
		case 0xad:  SHLD(opcode); break;
		case 0xbd:  SHLD(opcode); break;
		case 0xcd:  SHLD(opcode); break;
		case 0xdd:  SHLD(opcode); break;
		case 0xed:  SHLD(opcode); break;
		case 0xfd:  SHLD(opcode); break;
		// 0xe0
		case 0x0e:  LDCSR(opcode); break;
		case 0x1e:  LDCGBR(opcode); break;
		case 0x2e:  LDCVBR(opcode); break;
		case 0x3e:  LDCSSR(opcode); break;
		case 0x4e:  LDCSPC(opcode); break;
		case 0x5e:  NOP(opcode); break;
		case 0x6e:  NOP(opcode); break;
		case 0x7e:  NOP(opcode); break;
		case 0x8e:  LDCRBANK(opcode); break;
		case 0x9e:  LDCRBANK(opcode); break;
		case 0xae:  LDCRBANK(opcode); break;
		case 0xbe:  LDCRBANK(opcode); break;
		case 0xce:  LDCRBANK(opcode); break;
		case 0xde:  LDCRBANK(opcode); break;
		case 0xee:  LDCRBANK(opcode); break;
		case 0xfe:  LDCRBANK(opcode); break;
		// 0xf0
		case 0x0f:  MAC_W(opcode); break;
		case 0x1f:  MAC_W(opcode); break;
		case 0x2f:  MAC_W(opcode); break;
		case 0x3f:  MAC_W(opcode); break;
		case 0x4f:  MAC_W(opcode); break;
		case 0x5f:  MAC_W(opcode); break;
		case 0x6f:  MAC_W(opcode); break;
		case 0x7f:  MAC_W(opcode); break;
		case 0x8f:  MAC_W(opcode); break;
		case 0x9f:  MAC_W(opcode); break;
		case 0xaf:  MAC_W(opcode); break;
		case 0xbf:  MAC_W(opcode); break;
		case 0xcf:  MAC_W(opcode); break;
		case 0xdf:  MAC_W(opcode); break;
		case 0xef:  MAC_W(opcode); break;
		case 0xff:  MAC_W(opcode); break;
	}
}


static inline void execute_one(const UINT16 opcode)
{
	switch(opcode & 0xf000)
	{
		case 0x0000:
			execute_one_0000(opcode);
			break;

		case 0x1000:
			MOVLS4(opcode);
			break;

		case 0x2000:
			switch(opcode & 0x0f)
			{
				case 0x00:  MOVBS(opcode); break;
				case 0x01:  MOVWS(opcode); break;
				case 0x02:  MOVLS(opcode); break;
				case 0x03:  NOP(opcode); break;
				case 0x04:  MOVBM(opcode); break;
				case 0x05:  MOVWM(opcode); break;
				case 0x06:  MOVLM(opcode); break;
				case 0x07:  DIV0S(opcode); break;
				case 0x08:  TST(opcode); break;
				case 0x09:  AND(opcode); break;
				case 0x0a:  XOR(opcode); break;
				case 0x0b:  OR(opcode); break;
				case 0x0c:  CMPSTR(opcode); break;
				case 0x0d:  XTRCT(opcode); break;
				case 0x0e:  MULU(opcode); break;
				case 0x0f:  MULS(opcode); break;
			}
			break;

		case 0x3000:
			switch(opcode & 0x0f)
			{
				case 0x00:  CMPEQ(opcode); break;
				case 0x01:  NOP(opcode); break;
				case 0x02:  CMPHS(opcode); break;
				case 0x03:  CMPGE(opcode); break;
				case 0x04:  DIV1(opcode); break;
				case 0x05:  DMULU(opcode); break;
				case 0x06:  CMPHI(opcode); break;
				case 0x07:  CMPGT(opcode); break;
				case 0x08:  SUB(opcode); break;
				case 0x09:  NOP(opcode); break;
				case 0x0a:  SUBC(opcode); break;
				case 0x0b:  SUBV(opcode); break;
				case 0x0c:  ADD(opcode); break;
				case 0x0d:  DMULS(opcode); break;
				case 0x0e:  ADDC(opcode); break;
				case 0x0f:  ADDV(opcode); break;
			}
			break;

		case 0x4000:
			execute_one_4000(opcode);
			break;

		case 0x5000:
			MOVLL4(opcode);
			break;

		case 0x6000:
			switch(opcode & 0x0f)
			{
				case 0x00:  MOVBL(opcode); break;
				case 0x01:  MOVWL(opcode); break;
				case 0x02:  MOVLL(opcode); break;
				case 0x03:  MOV(opcode); break;
				case 0x04:  MOVBP(opcode); break;
				case 0x05:  MOVWP(opcode); break;
				case 0x06:  MOVLP(opcode); break;
				case 0x07:  NOT(opcode); break;
				case 0x08:  SWAPB(opcode); break;
				case 0x09:  SWAPW(opcode); break;
				case 0x0a:  NEGC(opcode); break;
				case 0x0b:  NEG(opcode); break;
				case 0x0c:  EXTUB(opcode); break;
				case 0x0d:  EXTUW(opcode); break;
				case 0x0e:  EXTSB(opcode); break;
				case 0x0f:  EXTSW(opcode); break;
			}
			break;

		case 0x7000:
			ADDI(opcode);
			break;

		case 0x8000:
			switch((opcode >> 8) & 0x0f)
			{
				case 0x00:  MOVBS4(opcode); break;
				case 0x01:  MOVWS4(opcode); break;
				case 0x02:  NOP(opcode); break;
				case 0x03:  NOP(opcode); break;
				case 0x04:  MOVBL4(opcode); break;
				case 0x05:  MOVWL4(opcode); break;
				case 0x06:  NOP(opcode); break;
				case 0x07:  NOP(opcode); break;
				case 0x08:  CMPIM(opcode); break;
				case 0x09:  BT(opcode); break;
				case 0x0a:  NOP(opcode); break;
				case 0x0b:  BF(opcode); break;
				case 0x0c:  NOP(opcode); break;
				case 0x0d:  BTS(opcode); break;
				case 0x0e:  NOP(opcode); break;
				case 0x0f:  BFS(opcode); break;
			}
			break;

		case 0x9000:
			MOVWI(opcode);
			break;

		case 0xa000:
			BRA(opcode);
			break;

		case 0xb000:
			BSR(opcode);
			break;

		case 0xc000:
			switch((opcode >> 8) & 0x0f)
			{
				case 0x00:  MOVBSG(opcode); break;
				case 0x01:  MOVWSG(opcode); break;
				case 0x02:  MOVLSG(opcode); break;
				case 0x03:  TRAPA(opcode); break;
				case 0x04:  MOVBLG(opcode); break;
				case 0x05:  MOVWLG(opcode); break;
				case 0x06:  MOVLLG(opcode); break;
				case 0x07:  MOVA(opcode); break;
				case 0x08:  TSTI(opcode); break;
				case 0x09:  ANDI(opcode); break;
				case 0x0a:  XORI(opcode); break;
				case 0x0b:  ORI(opcode); break;
				case 0x0c:  TSTM(opcode); break;
				case 0x0d:  ANDM(opcode); break;
				case 0x0e:  XORM(opcode); break;
				case 0x0f:  ORM(opcode); break;
			}
			break;

		case 0xd000:
			MOVLI(opcode);
			break;

		case 0xe000:
			MOVI(opcode);
			break;

		case 0xf000:
			switch(opcode & 0x0f)
			{
				case 0x00:  FADD(opcode); break;
				case 0x01:  FSUB(opcode); break;
				case 0x02:  FMUL(opcode); break;
				case 0x03:  FDIV(opcode); break;
				case 0x04:  FCMP_EQ(opcode); break;
				case 0x05:  FCMP_GT(opcode); break;
				case 0x06:  FMOVS0FR(opcode); break;
				case 0x07:  FMOVFRS0(opcode); break;
				case 0x08:  FMOVMRFR(opcode); break;
				case 0x09:  FMOVMRIFR(opcode); break;
				case 0x0a:  FMOVFRMR(opcode); break;
				case 0x0b:  FMOVFRMDR(opcode); break;
				case 0x0c:  FMOVFR(opcode); break;
				case 0x0d:  op1111_0x13(opcode); break;
				case 0x0e:  FMAC(opcode); break;
				case 0x0f:  dbreak(opcode); break;
			}
			break;
	}
}

	static inline void sh4_check_pending_irq(/*const char *message*/) // look for highest priority active exception and handle it
	{
		int a,irq,z;

		irq = 0;
		z = -1;
		for (a=0;a <= SH4_INTC_ROVI;a++)
		{
			if (m_exception_requesting[a])
			{
				if ((int)m_exception_priority[a] > z)
				{
					z = m_exception_priority[a];
					irq = a;
				}
			}
		}
		if (z >= 0)
		{
			sh4_exception(/*message, */irq);
		}
	}


#include "sh3_drc_work_profile.h"
#ifdef SH3_PPC_DRC
template<bool Count> static bool sh3_drc_service_movll(unsigned opcode);
#include "sh3_drc_ppc.h"
#if SALVIA_CV1K_STAMP_PROBE
// The interpreter's WB/WW/WL call this from far above, before the DRC headers
// exist. It is the whole write-side hook set the stamps need.
static void sh3_drc_stamp_mark(UINT32 addr) { Sh3Ppc::stamp_mark(addr); }
#endif
#endif

#include "sh3_interpreter_hot.h"
#include "sh3_fallback_observer.h"
#ifdef SH3_PPC_DRC
#include "sh3_drc_movll_service.h"
#endif

unsigned sh3_dbg_interp_op[16];
unsigned long long sh3_prof_total_ticks, sh3_prof_prev_tick;
namespace Sh3Ppc { extern unsigned long long sh3_gen_words[6]; extern unsigned long long sh3_gen_blocks; }
unsigned long long sh3_prof_page_ticks[1024];
unsigned sh3_prof_samples, sh3_prof_interp_samples;
namespace Sh3Ppc { unsigned sh3_dbg_end_reason[8]; unsigned sh3_dbg_total_blocks; }
unsigned long long sh3_dbg_timer_ticks, sh3_dbg_irq_ticks;
unsigned long long sh3_dbg_svc_ticks, sh3_dbg_tail_ticks, sh3_dbg_tail_start;
unsigned long long sh3_dbg_dispcall_ticks; unsigned sh3_dbg_dispcall_ok, sh3_dbg_dispcall_no;
unsigned sh3_dbg_svc_calls;

template<bool Count> static int Sh3Run_timerhack_impl(int cycles)
{
	if (Count) ++sh3_drc_work.slices;
	m_sh4_icount = cycles;
	sh3_end_run = 0;

	if (m_cpu_off)
	{
		if (Count) ++sh3_drc_work.cpu_off_slices;
		m_sh4_icount = 0;
		sh3_total_cycles += cycles;
		return cycles;
	}

	do
	{
		if (Count) {
#ifdef SH3_PPC_DRC
			sh3_drc_work.fallback.last_origin=!sh3_drc_enabled?SH3_FB_DISABLED:
				(m_delay?SH3_FB_DELAY:(m_test_irq?SH3_FB_IRQ:SH3_FB_UNKNOWN));
#else
			sh3_drc_work.fallback.last_origin=SH3_FB_UNKNOWN;
#endif
		}
#ifdef SH3_PPC_DRC
#if SALVIA_CV1K_PROBE
		// One pair per chained entry (about 900 per frame) instead of one per
		// block, so the clock cost cannot dominate the measured span.
		{
			const unsigned long long dispatchStart=salvia_cv1k_tick();
			const bool dispatchOk=sh3_drc_enabled && !m_delay && !m_test_irq && sh3_drc_dispatch_impl<true,Count>();
			const unsigned long long dispatchEnd=salvia_cv1k_tick();
			if(dispatchStart&&dispatchEnd) { salvia_cv1k_probe[4]+=dispatchEnd-dispatchStart; ++salvia_cv1k_probe[5]; }
			if(dispatchOk) continue;
		}
#else
		if (!sh3_drc_enabled) ++sh3_dbg_skip_disabled;
		else if (m_delay) ++sh3_dbg_skip_delay;
		else if (m_test_irq) ++sh3_dbg_skip_irq;
		if (sh3_drc_enabled && !m_delay && !m_test_irq && sh3_drc_dispatch_impl<true,Count>()) continue;
#endif
#endif
#ifdef SH3_PPC_DRC
		++sh3_dbg_interp;
#if defined(__PS3__) && (!defined(PS3_QUIET_FRAME_LOGS) || !PS3_QUIET_FRAME_LOGS)
		/* Which opcodes still fall back to the interpreter? Bucketed by
		 * (opcode >> 12) because the top nibble is the phase class. */
		if (sh3_dbg_interp > 8000000u && sh3_dbg_interp < 8000400u) {
			unsigned op = sh3_cpu_readop16((UINT32)(m_pc & AM));
			++sh3_dbg_interp_op[(op >> 12) & 0x0f];
			if (sh3_dbg_interp < 8000060u)
				sh3_drc_log("interp pc=%08x op=%04x r0=%08x r1=%08x",
					(unsigned)(m_pc & AM), op,
					(unsigned)m_r[0], (unsigned)m_r[1]);
		}
#endif
#endif
		int interpreterBefore = 0;
		if (Count) { interpreterBefore = m_sh4_icount; ++sh3_drc_work.interpreter_steps; }
		if (m_delay)
		{
			const UINT16 opcode = sh3_cpu_readop16((UINT32)(m_delay & AM));
			if (Count) sh3_work_fallback_observe(opcode,m_delay,true);

			m_delay = 0;
			m_ppc = m_pc;

			if (Count) ++sh3_drc_work.interpreter_hi8[opcode >> 8];
#if defined(SH3_PPC_DRC_WORK_TEST)
			if (Count) ++sh3_drc_work.interpreter_op16[opcode];
#endif
			sh3_execute_hot_fallback(opcode);
		}
		else
		{
			const UINT16 opcode = sh3_cpu_readop16((UINT32)(m_pc & AM));
			if (Count) sh3_work_fallback_observe(opcode,m_pc,false);

			m_pc += 2;
			m_ppc = m_pc;

			if (Count) ++sh3_drc_work.interpreter_hi8[opcode >> 8];
#if defined(SH3_PPC_DRC_WORK_TEST)
			if (Count) ++sh3_drc_work.interpreter_op16[opcode];
#endif
			sh3_execute_hot_fallback(opcode);
		}
		if (m_test_irq && !m_delay)
		{
			sh4_check_pending_irq(/*"mame_sh4_execute"*/);
		}

		EAT(1);
		if (Count) {
			unsigned elapsed=(unsigned)(interpreterBefore-m_sh4_icount);
			sh3_drc_work.interpreter_cycles+=elapsed;
			sh3_drc_work.fallback.finish(elapsed);
		}
	} while( m_sh4_icount > 0);// && !sh3_end_run );

	cycles = cycles - m_sh4_icount;

#if SALVIA_CV1K_PROBE
	{
		const unsigned long long timerStart=salvia_cv1k_tick();
		{ const unsigned long long __t0 = sh3_tb_now();
		{ const unsigned long long __tt0 = sh3_tb_now();
		sh4_run_timers(cycles);
		sh3_dbg_timer_ticks += sh3_tb_now() - __tt0; }
		sh3_dbg_timer_ticks += sh3_tb_now() - __t0; }
		const unsigned long long timerEnd=salvia_cv1k_tick();
		if(timerStart && timerEnd) salvia_cv1k_probe[10]+=timerEnd-timerStart;
	}
#else
	sh4_run_timers(cycles);
#endif

	m_sh4_icount = 0;

	return cycles;
}

unsigned long long sh3_dbg_sh3run_ticks;
static int Sh3Run_timerhack(int cycles)
{
#ifdef SH3_PPC_DRC
	const unsigned long long t0 = sh3_tb_now();
	const int r = Sh3Run_timerhack_impl<false>(cycles);
	sh3_dbg_sh3run_ticks += sh3_tb_now() - t0;
	return r;
#else
	return Sh3Run_timerhack_impl<false>(cycles);
#endif
}

#if defined(__PS3__)
/* Instruction-level pc trace for interpreter/DRC divergence hunting.
 * Enabled by /dev_hdd0/tmp/fbneo-pc-trace; buffered, capped. */
static unsigned sh3_trace_count;
static char sh3_trace_buf[65536];
static unsigned sh3_trace_used;
static int sh3_trace_on(void)
{
 static int on = -1;
 if (on < 0)
 {
  int fd = open("/dev_hdd0/tmp/fbneo-pc-trace", O_RDONLY);
  on = (fd >= 0) ? 1 : 0;
  if (fd >= 0) close(fd);
  if (on) unlink("/dev_hdd0/tmp/fbneo-pctrace.log");
 }
 return on;
}
static void sh3_trace_flush(void)
{
 int fd;
 if (!sh3_trace_used) return;
 fd = open("/dev_hdd0/tmp/fbneo-pctrace.log", O_WRONLY | O_CREAT | O_APPEND, 0666);
 if (fd >= 0) { if (write(fd, sh3_trace_buf, sh3_trace_used) < 0) { } close(fd); }
 sh3_trace_used = 0;
}
/* Binary instruction-state trace for interpreter/static divergence hunting.
 * /dev_hdd0/tmp/fbneo-trace.cfg holds "stride start count"; records go to
 * /dev_hdd0/tmp/fbneo-trace.bin in execution order, so two builds that behave
 * identically produce identical streams and the first differing record is the
 * first divergence. Fields: pc, r0..r15, sr, pr, mach, macl, gbr, vbr, t,
 * test_irq, delay, total_cycles, icount. */
#define SH3_BT_WORDS 28
static int sh3_bt_fd = -2;
static unsigned sh3_bt_stride = 1, sh3_bt_start, sh3_bt_limit = 1u << 24;
static unsigned long long sh3_bt_seen, sh3_bt_written;
#define SH3_BT_BUFFER_BYTES 65536
/* This target has only ~36 KiB spare after CV1000 startup. Do not reserve
 * a 64 KiB BSS trace buffer in every image when tracing is disabled. */
static char *sh3_bt_buf;
static unsigned sh3_bt_used;

static void sh3_bt_init(void)
{
    char cfg[64];
    int fd;
    ssize_t n;
    unsigned stride = 1, start = 0, count = 1u << 24;
    sh3_bt_fd = -1;
    fd = open("/dev_hdd0/tmp/fbneo-trace.cfg", O_RDONLY);
    if (fd < 0) return;
    n = read(fd, cfg, sizeof(cfg) - 1);
    close(fd);
    if (n <= 0) return;
    cfg[n] = 0;
    if (sscanf(cfg, "%u %u %u", &stride, &start, &count) < 1) return;
    sh3_bt_stride = stride ? stride : 1;
    sh3_bt_start = start;
    sh3_bt_limit = count ? count : (1u << 24);
    sh3_bt_buf = (char *)malloc(SH3_BT_BUFFER_BYTES);
    if (!sh3_bt_buf) return;
    unlink("/dev_hdd0/tmp/fbneo-trace.bin");
    sh3_bt_fd = open("/dev_hdd0/tmp/fbneo-trace.bin", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (sh3_bt_fd < 0) { free(sh3_bt_buf); sh3_bt_buf = NULL; }
}

static void sh3_bt_flush(void)
{
    if (sh3_bt_fd < 0 || !sh3_bt_used) return;
    if (write(sh3_bt_fd, sh3_bt_buf, sh3_bt_used) < 0) { }
    sh3_bt_used = 0;
}

static void sh3_bt_insn(UINT32 pc)
{
    UINT32 rec[SH3_BT_WORDS];
    int i;
    unsigned long long idx;
    if (sh3_bt_fd == -2) sh3_bt_init();
    if (sh3_bt_fd < 0) return;
    idx = sh3_bt_seen++;
    if (idx < sh3_bt_start) return;
    if (sh3_bt_written >= sh3_bt_limit) return;
    if ((idx - sh3_bt_start) % sh3_bt_stride) return;
    rec[0] = pc;
    for (i = 0; i < 16; ++i) rec[1 + i] = m_r[i];
    rec[17] = m_sr;
    rec[18] = m_pr;
    rec[19] = m_mach;
    rec[20] = m_macl;
    rec[21] = m_gbr;
    rec[22] = m_vbr;
    rec[23] = (m_sr & 1);
    rec[24] = (UINT32)m_test_irq;
    rec[25] = (UINT32)m_delay;
    rec[26] = (UINT32)sh3_total_cycles;
    rec[27] = (UINT32)m_sh4_icount;
    if (sh3_bt_used + sizeof(rec) > SH3_BT_BUFFER_BYTES) sh3_bt_flush();
    memcpy(sh3_bt_buf + sh3_bt_used, rec, sizeof(rec));
    sh3_bt_used += sizeof(rec);
    ++sh3_bt_written;
    if (sh3_bt_written == sh3_bt_limit) sh3_bt_flush();
}

static void sh3_trace_pc(UINT32 pc, UINT32 op)
{
 int n;
 sh3_bt_insn(pc);
 if (!sh3_trace_on()) return;
 if (sh3_trace_count >= 200000) return;
 ++sh3_trace_count;
 if (sh3_trace_used > sizeof(sh3_trace_buf) - 16) sh3_trace_flush();
 n = snprintf(sh3_trace_buf + sh3_trace_used, 24, "%08x %04x\n", (unsigned)pc, (unsigned)op);
 if (n > 0) sh3_trace_used += (unsigned)n;
 if (sh3_trace_count == 200000) sh3_trace_flush();
}
#endif

#if defined(SH3_STATIC_REC) && defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
#include "sh3_static_profile.h"
#endif
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
#include "sh3_battle_profile.h"
#endif

#if defined(SH3_STATIC_REC) && !defined(SH3_STATIC_NATIVE_SPAN)
#define SH3_STATIC_NATIVE_SPAN 1
#endif
#if defined(SH3_STATIC_NATIVE_SPAN) && SH3_STATIC_NATIVE_SPAN
static bool sh3_static_resume_at(UINT32 pc);
#endif
#if defined(SH3_STATIC_NATIVE_TRACES) && SH3_STATIC_NATIVE_TRACES
#include "sh3_native_traces_generated.h"
#endif

static int Sh3Run_normal(int cycles
#if defined(SH3_STATIC_NATIVE_SPAN) && SH3_STATIC_NATIVE_SPAN
    , bool stop_on_static = false
#endif
)
{
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
    sh3_battle_scope battle_native(1);
#endif
	m_sh4_icount = cycles;
	sh3_end_run = 0;

	if (m_cpu_off)
	{
		m_sh4_icount = 0;
		sh3_total_cycles += cycles;
		return cycles;
	}

#if defined(__PS3__) && defined(MMPORK_NATIVE_TRACE_GATE)
	// Both opt-in trace settings are cached for the lifetime of the core.
	// Resolve them once per interpreter span instead of calling the trace
	// machinery on every opcode when neither trace is active.
	int trace_opcodes = -1;
#endif
	do
	{
#if defined(SH3_STATIC_NATIVE_TRACES) && SH3_STATIC_NATIVE_TRACES
        if (!m_delay && sh3_native_trace_region(m_pc) &&
            sh3_run_native_trace(stop_on_static)) {
            if (m_sh4_icount <= 0 || (stop_on_static &&
                (m_cpu_off || (!m_delay && sh3_static_resume_at(m_pc))))) break;
            continue;
        }
#endif
		INT32 tot_cyc_start = sh3_total_cycles;
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
        const UINT32 battle_pc = m_delay ? m_delay : m_pc;
        const uint64_t battle_render = sh3_battle_ticks[3];
        const uint64_t battle_start = sh3_battle_active ? sh3_battle_clock() : 0;
#endif
#if defined(SH3_STATIC_REC) && defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
        const UINT32 profile_pc = m_delay ? m_delay : m_pc;
#endif
		if (m_delay)
		{
			const UINT32 fetch_pc = m_delay & AM;
			const UINT16 opcode = sh3_cpu_readop16(fetch_pc);
#if defined(__PS3__) && defined(MMPORK_JSR_DIAGNOSTIC)
            mmpork_jsr_note(fetch_pc, opcode);
#endif

			m_delay = 0;
			m_ppc = m_pc;

#if defined(SH3_STATIC_NATIVE_HOT) && SH3_STATIC_NATIVE_HOT
			sh3_execute_hot_fallback(opcode);
#else
			execute_one(opcode);
#endif
		}
		else
		{
			const UINT32 fetch_pc = m_pc & AM;
			const UINT16 opcode = sh3_cpu_readop16(fetch_pc);
#if defined(__PS3__) && defined(MMPORK_JSR_DIAGNOSTIC)
            mmpork_jsr_note(fetch_pc, opcode);
#endif

#ifdef __PS3__
#ifdef MMPORK_NATIVE_TRACE_GATE
			if (trace_opcodes < 0) {
				if (sh3_bt_fd == -2) sh3_bt_init();
				trace_opcodes = sh3_bt_fd >= 0 || sh3_trace_on();
			}
			if (trace_opcodes)
#endif
			sh3_trace_pc((UINT32)(m_pc & AM), opcode);
#endif
			m_pc += 2;
			m_ppc = m_pc;

#if defined(SH3_STATIC_NATIVE_HOT) && SH3_STATIC_NATIVE_HOT
			sh3_execute_hot_fallback(opcode);
#else
			execute_one(opcode);
#endif
		}
		if (m_test_irq && !m_delay)
		{
			sh4_check_pending_irq(/*"mame_sh4_execute"*/);
		}

		EAT(1);
		sh4_run_timers((sh3_total_cycles - tot_cyc_start));
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
        if (sh3_battle_active)
            sh3_battle_miss(battle_pc, sh3_battle_clock()-battle_start-
                (sh3_battle_ticks[3]-battle_render));
#endif
#if defined(SH3_STATIC_REC) && defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
        if (!(++sh3_static_profile_sample_tick & 255))
            sh3_static_profile_record(profile_pc, 2);
#endif
#if defined(SH3_STATIC_NATIVE_SPAN) && SH3_STATIC_NATIVE_SPAN
        if (stop_on_static && (m_cpu_off ||
            (!m_delay && sh3_static_resume_at(m_pc)))) break;
#endif
	} while( m_sh4_icount > 0);// && !sh3_end_run );

	cycles = cycles - m_sh4_icount;

	m_sh4_icount = 0;

	return cycles;
}

#ifdef SH3_PPC_DRC
/* Sh3DrcPreallocate_glue: the implementation lives in namespace Sh3Ppc. */
bool Sh3DrcPreallocate(void) { return Sh3Ppc::Sh3DrcPreallocate(); }
INT32 Sh3FastmemInit(UINT32 ram_bytes, UINT32 rom_bytes, UINT8 **ram_out, UINT8 **rom_out)
{
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	int ok = sh3_fastmem_init(ram_bytes, rom_bytes, ram_out, rom_out);
	sh3_ppc_state.fastmem_base = ok ? (UINT8 *)(uintptr_t)g_sh3_fm.win : NULL;
	sh3_drc_reset();
	return ok;
#else
	(void)ram_bytes; (void)rom_bytes; (void)ram_out; (void)rom_out;
	return 0;
#endif
}
void Sh3FastmemExit(void)
{
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	sh3_ppc_state.fastmem_base = NULL;
	sh3_drc_reset();
	sh3_fastmem_shutdown();
#endif
}
#endif

#ifdef SH3_STATIC_REC
#include "sh3_types.h"

#ifndef SH3_STATIC_FALLBACK_BATCH
#define SH3_STATIC_FALLBACK_BATCH 1
#endif
#ifndef SH3_STATIC_MISS_CACHE
#define SH3_STATIC_MISS_CACHE 1
#endif

#ifdef SH3_STATIC_REC
#if !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
#include "sh3_context.h"
#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
#include "sh3_battle_exit_profile.h"
#endif
#endif
extern "C" {
    extern int g_sh3_static_rec_enabled;
    extern Sh3VM g_vm;
#if !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
    Sh3BlockFn sh3_find_block(uint32_t pc);
#endif
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
    Sh3BlockFn sh3_find_battle(uint32_t pc);
#endif
    void sh3_interpret_block(Sh3VM *vm);
}

#define MAX_RECORDED_MISSES 4096
static uint32_t s_miss_ring[MAX_RECORDED_MISSES];
static uint32_t s_miss_count = 0;
#ifdef __PS3__
extern unsigned sh3_static_block_hits;
#endif

extern "C" void sh3_record_miss(uint32_t pc)
{
    if (sh3_find_block(pc) != NULL) return;
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
    if (sh3_find_battle(pc) != NULL) return;
#endif
    if (s_miss_count == MAX_RECORDED_MISSES)
        return;

    // Zero means empty. Other values are one-based indices into the ordered PC list.
    static uint16_t entries[2 * MAX_RECORDED_MISSES];
    const unsigned mask = 2 * MAX_RECORDED_MISSES - 1;
    unsigned slot = ((pc >> 1 ^ pc << 16) * 2654435761u) >> 19;
    while (entries[slot]) {
        if (s_miss_ring[entries[slot] - 1] == pc)
            return;
        slot = (slot + 1) & mask;
    }
    s_miss_ring[s_miss_count++] = pc;
    entries[slot] = static_cast<uint16_t>(s_miss_count);
}

#ifdef MMPORK_BOSS_CPU_PROFILE
#include "ps3_benchmark.h"
#ifndef MMPORK_CPU_PROFILE_FIRST_FRAME
#define MMPORK_CPU_PROFILE_FIRST_FRAME 840u
#endif
#ifndef MMPORK_CPU_PROFILE_END_FRAME
#define MMPORK_CPU_PROFILE_END_FRAME 1200u
#endif
struct MmporkCpuSample { UINT32 pc, count; unsigned long long ticks; };
static MmporkCpuSample mmpork_cpu_samples[2][4096];
static unsigned mmpork_cpu_calls[2], mmpork_cpu_dropped[2];
static unsigned long long mmpork_cpu_clock()
{
    unsigned long long ticks;
    __asm__ volatile("mftb %0" : "=r"(ticks));
    return ticks;
}
static unsigned long long mmpork_cpu_begin(unsigned kind)
{
    const unsigned frame = g_ps3_bench.current_frame;
    if (!g_ps3_bench.active || frame < MMPORK_CPU_PROFILE_FIRST_FRAME
        || frame >= MMPORK_CPU_PROFILE_END_FRAME)
        return 0;
    return (++mmpork_cpu_calls[kind] & 127) ? 0 : mmpork_cpu_clock();
}
static void mmpork_cpu_end(unsigned kind, UINT32 pc, unsigned long long begin)
{
    if (!begin) return;
    const unsigned long long elapsed = mmpork_cpu_clock() - begin;
    pc &= AM;
    unsigned i = ((pc >> 1) * 2654435761u) >> 20;
    for (unsigned n = 0; n < 16; ++n, i = (i + 1) & 4095) {
        MmporkCpuSample &row = mmpork_cpu_samples[kind][i];
        if (row.count && row.pc != pc) continue;
        row.pc = pc;
        ++row.count;
        row.ticks += elapsed;
        return;
    }
    ++mmpork_cpu_dropped[kind];
}
static void mmpork_cpu_dump()
{
    FILE *file = fopen("/dev_hdd0/tmp/mmpork_boss_cpu.csv", "w");
    if (!file) return;
    fprintf(file,"# sampled 1/128 frames=%u..%u drops=%u,%u\n",
        (unsigned)MMPORK_CPU_PROFILE_FIRST_FRAME, (unsigned)MMPORK_CPU_PROFILE_END_FRAME - 1,
        mmpork_cpu_dropped[0],mmpork_cpu_dropped[1]);
    fprintf(file,"kind,pc,samples,ticks\n");
    for (unsigned kind = 0; kind < 2; ++kind)
        for (unsigned i = 0; i < 4096; ++i) {
            const MmporkCpuSample &row = mmpork_cpu_samples[kind][i];
            if (row.count) fprintf(file,"%u,%08x,%u,%llu\n",kind,row.pc,row.count,row.ticks);
        }
    fclose(file);
}
#endif

extern "C" void sh3_dump_misses(void)
{
#ifdef MMPORK_BOSS_CPU_PROFILE
    mmpork_cpu_dump();
#endif
#ifdef __PS3__
    ps3_mem_diag_print("[SH3REC] exit pc=%08x pr=%08x sr=%08x sp=%08x hits=%u\n",
                       g_vm.pc, g_vm.pr, g_vm.sr, g_vm.r[15], sh3_static_block_hits);
#endif
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
    FILE *profile = fopen("/dev_hdd0/tmp/sh3_static_profile.txt", "w");
    if (profile) { sh3_static_profile_dump(profile); fclose(profile); }
#endif
    const char mode[] = {'w', 0};
    FILE *f = fopen("/dev_hdd0/tmp/sh3_miss_pcs.txt", mode);
    if (f) {
        fprintf(f, "# exit pc=%08x pr=%08x sr=%08x sp=%08x hits=%u\n",
                g_vm.pc, g_vm.pr, g_vm.sr, g_vm.r[15], sh3_static_block_hits);
        for (uint32_t i = 0; i < s_miss_count; ++i) {
            fprintf(f, "0x%08x\n", s_miss_ring[i]);
        }
        fclose(f);
        bprintf(0, _T("[SH3REC] Dumped %u missed PC addresses to /dev_hdd0/tmp/sh3_miss_pcs.txt\n"), s_miss_count);
    }
}
#endif

extern "C" void Sh3SetFastbootState(uint32_t pc, uint32_t r15, uint32_t sr, uint32_t vbr, uint32_t gbr)
{
    sh3_battle_code_invalidate_all();
    for (int i = 0; i < 15; ++i) {
        m_r[i] = 0;
#ifdef SH3_STATIC_REC
        g_vm.r[i] = 0;
#endif
    }
    m_pc = pc;
    m_r[15] = r15;
    m_sr = sr;
    m_vbr = vbr;
    m_gbr = gbr;
    m_delay = 0;
#ifdef SH3_STATIC_REC
    g_vm.pc = pc & AM;
    g_vm.r[15] = r15;
    g_vm.sr = sr;
    g_vm.t = sr & 1;
    g_vm.vbr = vbr;
    g_vm.gbr = gbr;
#endif
    bprintf(0, _T("[SH3] Fastboot state set: PC=%08x R15=%08x SR=%08x VBR=%08x GBR=%08x\n"), pc, r15, sr, vbr, gbr);
}

extern "C" void Sh3SetFastbootPR(uint32_t pr)
{
    m_pr = pr;
#ifdef SH3_STATIC_REC
    g_vm.pr = pr;
#endif
    bprintf(0, _T("[SH3] Fastboot PR set: %08x\n"), pr);
}

extern "C" void Sh3SetFastbootFullState(
    uint32_t pc, uint32_t pr, uint32_t sr, uint32_t vbr, uint32_t gbr,
    uint32_t mach, uint32_t macl,
    const uint32_t *r, const uint32_t *r_bank)
{
    sh3_battle_code_invalidate_all();
    m_pc = pc;
    m_pr = pr;
    m_sr = sr;
    m_vbr = vbr;
    m_gbr = gbr;
    m_mach = mach;
    m_macl = macl;
    m_delay = 0;
    for (int i = 0; i < 16; ++i) {
        m_r[i] = r[i];
    }
    if (sr & sRB) {
        for (int i = 0; i < 8; ++i) {
            m_rbnk[1][i] = r[i];
            m_rbnk[0][i] = r_bank ? r_bank[i] : 0;
        }
    } else {
        for (int i = 0; i < 8; ++i) {
            m_rbnk[0][i] = r[i];
            m_rbnk[1][i] = r_bank ? r_bank[i] : 0;
        }
    }
#ifdef SH3_STATIC_REC
    g_vm.pc = pc & AM;
    g_vm.pr = pr;
    g_vm.sr = sr;
    g_vm.t = sr & 1;
    g_vm.vbr = vbr;
    g_vm.gbr = gbr;
    g_vm.mach = mach;
    g_vm.macl = macl;
    for (int i = 0; i < 16; ++i) {
        g_vm.r[i] = r[i];
    }
    if (r_bank) {
        for (int i = 0; i < 8; ++i) {
            g_vm.r_bank[i] = r_bank[i];
        }
    }
#endif
    bprintf(0, _T("[SH3] Fastboot full state set: PC=%08x PR=%08x R2=%08x R4=%08x R15=%08x\n"),
            pc, pr, r[2], r[4], r[15]);
}

extern "C" UINT32 sh3_internal_read_bridge(UINT32 phys, UINT32 mem_mask)
{
    UINT32 offset = (phys - 0x04000000) >> 2;
    return sh3_internal_r(offset, mem_mask);
}

extern "C" void sh3_internal_write_bridge(UINT32 phys, UINT32 data, UINT32 mem_mask)
{
    UINT32 offset = (phys - 0x04000000) >> 2;
    sh3_internal_w(offset, data, mem_mask);
}

extern "C" {
UINT8  sh3_lower_read_b(UINT32 a) { return Sh3LowerReadByte(a); }
UINT16 sh3_lower_read_w(UINT32 a) { return Sh3LowerReadWord(a); }
UINT32 sh3_lower_read_l(UINT32 a) { return Sh3LowerReadLong(a); }
void   sh3_lower_write_b(UINT32 a, UINT8 d) { Sh3LowerWriteByte(a, d); }
void   sh3_lower_write_w(UINT32 a, UINT16 d) { Sh3LowerWriteWord(a, d); }
void   sh3_lower_write_l(UINT32 a, UINT32 d) { Sh3LowerWriteLong(a, d); }

UINT8  sh3_upper_read_b(UINT32 a) { return Sh3UpperReadByte(a); }
UINT16 sh3_upper_read_w(UINT32 a) { return Sh3UpperReadWord(a); }
UINT32 sh3_upper_read_l(UINT32 a) { return Sh3UpperReadLong(a); }
void   sh3_upper_write_b(UINT32 a, UINT8 d) { Sh3UpperWriteByte(a, d); }
void   sh3_upper_write_w(UINT32 a, UINT16 d) { Sh3UpperWriteWord(a, d); }
void   sh3_upper_write_l(UINT32 a, UINT32 d) { Sh3UpperWriteLong(a, d); }
}



static void sh3_static_import_state()
{
    g_vm.pc = (m_delay) ? (m_delay & AM) : (m_pc & AM);
    g_vm.pr = m_pr;
    g_vm.sr = m_sr;
    g_vm.t  = m_sr & 1;
    g_vm.gbr = m_gbr;
    g_vm.vbr = m_vbr;
    g_vm.mach = m_mach;
    g_vm.macl = m_macl;
    g_vm.spc = m_spc;
    g_vm.ssr = m_ssr;
    for (int i = 0; i < 16; ++i) g_vm.r[i] = m_r[i];
    for (int i = 0; i < 8; ++i) g_vm.r_bank[i] = m_rbnk[(m_sr & sRB) ? 0 : 1][i];
    m_delay = 0;
}

static void sh3_static_export_state()
{
    m_pc = g_vm.pc;
    m_pr = g_vm.pr;
    m_sr = (g_vm.sr & ~1) | (g_vm.t & 1);
    m_gbr = g_vm.gbr;
    m_vbr = g_vm.vbr;
    m_mach = g_vm.mach;
    m_macl = g_vm.macl;
    m_spc = g_vm.spc;
    m_ssr = g_vm.ssr;
    for (int i = 8; i < 16; ++i) m_r[i] = g_vm.r[i];
    if (m_sr & sRB) {
        for (int i = 0; i < 8; ++i) {
            m_r[i] = g_vm.r[i];
            m_rbnk[0][i] = g_vm.r_bank[i];
            m_rbnk[1][i] = g_vm.r[i];
        }
    } else {
        for (int i = 0; i < 8; ++i) {
            m_r[i] = g_vm.r[i];
            m_rbnk[0][i] = g_vm.r[i];
            m_rbnk[1][i] = g_vm.r_bank[i];
        }
    }

}

#if defined(__PS3__)
/* Runtime experiment switch: /dev_hdd0/tmp/fbneo-static-disable holds two hex
 * physical addresses "lo hi". Blocks whose entry lies in [lo,hi) are skipped
 * and their instructions run on the interpreter instead. This isolates a bad
 * block from a bad scheduler without rebuilding: disabling everything must
 * reproduce the interpreter exactly, so a hang that survives that is not a
 * block's fault. Empty range = every block enabled. */
unsigned sh3_static_disabled_hits;
unsigned sh3_static_block_hits;
#if defined(SH3_STATIC_CHAINS) && SH3_STATIC_CHAINS
extern "C" { int sh3_static_chain_enabled = 1; }
#endif
static uint32_t sh3_static_disable_lo, sh3_static_disable_hi;
static int sh3_static_disable_loaded;
static void sh3_static_disable_init(void)
{
    char buf[64];
    int fd;
    if (sh3_static_disable_loaded) return;
    sh3_static_disable_loaded = 1;
    fd = open("/dev_hdd0/tmp/fbneo-static-disable", O_RDONLY);
    if (fd < 0) return;
    {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        if (n <= 0) return;
        buf[n] = 0;
    }
    {
        unsigned lo = 0, hi = 0;
        if (sscanf(buf, "%x %x", &lo, &hi) == 2) {
            sh3_static_disable_lo = lo & AM;
            sh3_static_disable_hi = hi & AM;
#if defined(SH3_STATIC_CHAINS) && SH3_STATIC_CHAINS
            if (sh3_static_disable_hi) sh3_static_chain_enabled = 0;
#endif
            sh3_drc_log("static_disable lo=%08x hi=%08x", lo, hi);
        }
    }
}
static int sh3_static_block_disabled(uint32_t pc)
{
    uint32_t p = pc & AM;
#if defined(CV1K_GAME_MMPORK)
    // Keep the NAND loader on the interpreter until its static path matches
    // the page index and copy length observed in the reference core.
    if (p >= 0x0c0dd200u && p < 0x0c0de100u) return 1;
    // The object callback at dc7a0 returns with SP advanced by one word
    // in the expanded AOT build. Keep its body and the adjacent shared
    // callback on the interpreter while investigating the AOT mismatch.
    if (p >= 0x0c0dc3b0u && p < 0x0c0dc830u) return 1;
#ifdef MMPORK_NATIVE_IDLE_POLL
    // Run the wait routine through its mapped read handler. AOT RAM
    // reads bypass the driver speedhack at 0x0c002310.
    if (p >= 0x0c051762u && p < 0x0c051776u) return 1;
#endif
#endif
    if (!sh3_static_disable_hi) return 0;
    return p >= sh3_static_disable_lo && p < sh3_static_disable_hi;
}
#endif

#if defined(SH3_STATIC_FALLBACK_BATCH) && SH3_STATIC_FALLBACK_BATCH
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
static bool sh3_battle_enabled;
#if defined(__PS3__) && SH3_BATTLE_PACKED_DISPATCH
static Sh3BlockFn sh3_cached_dispatch(uint32_t pc, Sh3BlockFn &battle)
{
    struct Entry { uint32_t key, tagged; };
    static Entry entries[2048];
    if (pc == 0xffffffffu) {
        battle = sh3_find_battle(pc);
        return battle ? battle : sh3_find_block(pc);
    }
    Entry &entry = entries[((pc >> 1) ^ (pc >> 12)) & 2047];
    const uint32_t key = pc + 1;
    if (entry.key != key) {
        const Sh3BlockFn region = sh3_find_battle(pc);
        const Sh3BlockFn block = region ? region : sh3_find_block(pc);
        // Cell function descriptors are aligned and linked below 4 GiB.
        entry.tagged = (uint32_t)reinterpret_cast<uintptr_t>(block) | (region != NULL);
        entry.key = key;
    }
    const Sh3BlockFn block = reinterpret_cast<Sh3BlockFn>(uintptr_t(entry.tagged & ~1u));
    battle = entry.tagged & 1u ? block : NULL;
    return block;
}
#endif
#endif
static bool sh3_static_resume_at(UINT32 pc)
{
    /* Keep this short ddpdfk status-poll loop on the native executor after
     * a device read. Each opcode, read, timer and IRQ still executes normally;
     * this only avoids native -> AOT -> native handoffs for its four PCs.
     * Declining an immutable AOT entry is also safe if RAM code was rewritten. */
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS && !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
    if (sh3_battle_enabled && ((pc & AM) - 0x0c1d171eu) <= 6u)
        return false;
#endif
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
    sh3_battle_scope battle_lookup(2);
#endif
#ifdef __PS3__
    if (sh3_static_block_disabled(pc)) return false;
#endif
#if defined(__PS3__) && SH3_BATTLE_PACKED_DISPATCH && SH3_BATTLE_CHAINS
    if (sh3_battle_enabled) {
        Sh3BlockFn battle;
        if ((pc & 0xff800001u) == 0x0c000000u) {
            struct MissingLine { uint32_t key, absent; };
            static MissingLine lines[512];
            const uint32_t key = pc >> 6;
            MissingLine &line = lines[(key ^ (key >> 8)) & 511];
            const uint32_t bit = 1u << ((pc >> 1) & 31u);
            if (line.key == key && (line.absent & bit)) return false;
            if (sh3_cached_dispatch(pc, battle)) return true;
            if (line.key != key) { line.key = key; line.absent = 0; }
            line.absent |= bit;
            return false;
        }
        return sh3_cached_dispatch(pc, battle) != NULL;
    }
#endif
#if defined(SH3_STATIC_MISS_CACHE) && SH3_STATIC_MISS_CACHE
    /* Only cache absence from the immutable AOT entry table, never guest
     * opcode bytes or a device read. Aliased PCs share physical membership.
     * A zero tag is invalid; even physical PC zero has the nonzero key 1. */
    static uint32_t missing[256];
    const uint32_t physical = pc & AM;
    const uint32_t key = physical + 1;
    const unsigned slot = (physical >> 1) & 255;
    if (missing[slot] == key) return false;
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
    if (sh3_battle_enabled && sh3_find_battle(pc) != NULL) return true;
#endif
    if (sh3_find_block(pc) != NULL) return true;
    missing[slot] = key;
    return false;
#else
    return sh3_find_block(pc) != NULL;
#endif
}
#endif

#include "sh3_static_deadline.h"

#if defined(SH3_STATIC_PRECISE_COPY) && SH3_STATIC_PRECISE_COPY
#if !SH3_STATIC_TIMER_SYNC || !SH3_STATIC_BUDGET_YIELD
#error Precise copy requires timer synchronization and native budget yield
#endif
#if !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
static int sh3_static_copy_allowance(int limit)
{
    if (m_test_irq || m_cpu_off) return 0;
    // Only ordinary work RAM is safe to batch: device reads/writes may burn
    // cycles or reprogram the very timer that bounds this execution span.
    const UINT32 src = g_vm.r[5] & AM, dst = g_vm.r[4] & AM;
    if (src < 0x0c000000 || src >= 0x0d000000 ||
        dst < 0x0c000000 || dst >= 0x0d000000) return 0;
    UINT32 bytes = 0x0d000000 - src;
    if (bytes > 0x0d000000 - dst) bytes = 0x0d000000 - dst;
    // Do not batch a copy that can rewrite the instructions being executed.
    if (dst >= 0x0c1d7958 && dst < 0x0c1d7962) return 0;
    if (dst < 0x0c1d7958 && bytes > 0x0c1d7958 - dst)
        bytes = 0x0c1d7958 - dst;
    if ((UINT32)limit > bytes * 5) limit = bytes * 5;
    const UINT16 opcodes[5] = { 0x6054, 0x2400, 0x4610, 0x8ffb, 0x7401 };
    for (int i = 0; i < 5; ++i)
        if (sh3_cpu_readop16(0x0c1d7958 + i * 2) != opcodes[i]) return 0;
    for (int i = 0; i < 3 && limit; ++i)
        limit = sh3_static_timer_allowance(limit, m_timer[i].running,
            m_timer[i].time_current, m_timer[i].time_trig,
            m_timer[i].prescale_counter, m_timer[i].timer_prescaler, m_ratio);
    for (int i = 0; i < 4 && limit; ++i)
        limit = sh3_static_direct_timer_allowance(limit, m_dma_timer[i].running,
            m_dma_timer[i].time_current, m_dma_timer[i].time_trig);
    return sh3_static_direct_timer_allowance(limit, cave_blitter_delay.running,
        cave_blitter_delay.time_current, cave_blitter_delay.time_trig);
}
#endif
#endif

#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
#if !SH3_STATIC_PRECISE_COPY || !SH3_STATIC_TIMER_SYNC
#error Battle chains require bounded scheduler synchronization
#endif
#ifndef SH3_BATTLE_CYCLE_CAP
#define SH3_BATTLE_CYCLE_CAP 256
#endif
#if SH3_BATTLE_CYCLE_CAP < 1
#error Battle cycle cap must be positive
#endif
static int sh3_battle_event_allowance(int limit)
{
    if (m_test_irq || m_cpu_off) return 0;
    for (int i=0; i<3 && limit; ++i)
        limit=sh3_static_timer_allowance(limit,m_timer[i].running,
            m_timer[i].time_current,m_timer[i].time_trig,
            m_timer[i].prescale_counter,m_timer[i].timer_prescaler,m_ratio);
    for (int i=0; i<4 && limit; ++i)
        limit=sh3_static_direct_timer_allowance(limit,m_dma_timer[i].running,
            m_dma_timer[i].time_current,m_dma_timer[i].time_trig);
    return sh3_static_direct_timer_allowance(limit,cave_blitter_delay.running,
        cave_blitter_delay.time_current,cave_blitter_delay.time_trig);
}
#endif

INT32 Sh3EventBoundedBlitterBurn(INT32 max_cycles)
{
    if (!cave_blitter_delay.running) return 0;
    if (cave_blitter_delay.time_current >= cave_blitter_delay.time_trig) return 0;

    int blit_rem = (int)(cave_blitter_delay.time_trig - cave_blitter_delay.time_current);
    if (blit_rem <= 0) return 0;

    int limit = blit_rem;
    if (max_cycles > 0 && limit > max_cycles) limit = max_cycles;

    for (int i = 0; i < 3 && limit > 0; ++i) {
        if (m_timer[i].running) {
            limit = sh3_static_timer_allowance(limit, m_timer[i].running,
                m_timer[i].time_current, m_timer[i].time_trig,
                m_timer[i].prescale_counter, m_timer[i].timer_prescaler, m_ratio);
        }
    }

    for (int i = 0; i < 4 && limit > 0; ++i) {
        if (m_dma_timer[i].running) {
            limit = sh3_static_direct_timer_allowance(limit, m_dma_timer[i].running,
                m_dma_timer[i].time_current, m_dma_timer[i].time_trig);
        }
    }

    const bool is_static = g_sh3_static_rec_enabled && g_vm.cycles > 0;
    int budget = is_static ? g_vm.cycles : m_sh4_icount;
    if (budget > 0 && limit > budget) limit = budget;

    if (limit <= 0) limit = 1;

    m_sh4_icount -= limit;
    if (is_static) {
        g_vm.cycles -= limit;
        if (g_vm.cycles < 0) g_vm.cycles = 0;
    } else {
        sh3_total_cycles += limit;
    }

    return limit;
}

#if defined(CV1K_GAME_MMPORK)
static inline uint32_t mmpork_sanitize_address(uint32_t addr) {
    if (__builtin_expect((addr & 0xffff0000u) == 0xffff0000u, 0)) {
        if ((addr & 0xffffu) == 0xee3au) return 0x0c0aee3au;
        if ((addr & 0xffffu) == 0xe09eu) return 0x0c0de09eu;
        return 0x0c000000u | (addr & 0x000fffffu);
    }
    return addr;
}
#endif

static int Sh3Run_static(int cycles)
{
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
    const char *const driver = BurnDrvGetTextA(DRV_NAME);
#if defined(CV1K_GAME_MMPORK)
    sh3_battle_enabled = driver && !strcmp(driver, "mmpork");
#elif defined(CV1K_GAME_IBARA)
    sh3_battle_enabled = 0;
#else
    sh3_battle_enabled = driver && !strcmp(driver, "ddpdfk");
#endif
#endif
#ifdef SH3_STATIC_REFERENCE
    /* Diagnostic control: keep identical fastboot/device state while using
     * the established CPU executor to separate snapshot and AOT faults. */
    return Sh3Run_normal(cycles);
#endif
    /* A slice boundary can fall between a branch and its delay slot: the
     * interpreter then keeps m_delay pointing at the slot while m_pc already
     * holds the branch target. The static context has a single pc and no
     * delay-slot state, so importing here would drop the branch and continue
     * linearly from the slot. Run the pending slot (and any slot chained
     * behind it) on the interpreter first, then import the settled state. */
    int native_pre = 0;
    while (m_delay) {
        int step = Sh3Run_normal(1);
        if (step <= 0) break;
        native_pre += step;
    }

    /* Static LDC/RTE update SR directly, bypassing the interpreter's
     * interrupt recomputation. Re-evaluate requests against the exported SR. */
    sh4_exception_recompute();
    if (m_test_irq && !m_delay)
        sh4_check_pending_irq();

    sh3_static_import_state();

    int native_done = 0;
#if defined(SH3_STATIC_TIMER_SYNC) && SH3_STATIC_TIMER_SYNC
    int static_done = 0;
#endif
    int budget = cycles - native_pre;
    if (budget < 0) budget = 0;
#ifdef __PS3__
    sh3_static_disable_init();
#endif
    g_vm.cycles += budget;
#if defined(SH3_BATTLE_QUIET_HANDOFF) && SH3_BATTLE_QUIET_HANDOFF
#if !SH3_BATTLE_CHAINS || !SH3_STATIC_PRECISE_COPY || !SH3_STATIC_TIMER_SYNC
#error Quiet handoff requires deadline-bounded battle regions and timer synchronization
#endif
    bool battle_state_dirty=false;
#endif
#if SH3_BATTLE_CACHED_DEADLINE
#if !SH3_BATTLE_QUIET_HANDOFF
#error Cached deadlines require RAM-only quiet handoff
#endif
    const int horizon = sh3_static_timer_horizon(m_ratio);
    int deadline_left = 0;
    int pending_timer_cycles = 0;
    bool event_limited = false;
#endif
#if defined(CV1K_GAME_MMPORK)
    g_vm.pc = mmpork_sanitize_address(g_vm.pc);
    g_vm.pr = mmpork_sanitize_address(g_vm.pr);
#endif
    while (g_vm.cycles > 0) {
#if defined(CV1K_GAME_MMPORK)
        g_vm.pc = mmpork_sanitize_address(g_vm.pc);
        g_vm.pr = mmpork_sanitize_address(g_vm.pr);
#endif
        const uint32_t static_entry_pc = g_vm.pc;
        Sh3BlockFn block;
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
        Sh3BlockFn battle;
#endif
        {
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
            sh3_battle_scope battle_lookup(2);
#endif
#if defined(__PS3__) && SH3_BATTLE_PACKED_DISPATCH && SH3_BATTLE_CHAINS
            battle = NULL;
            block = sh3_battle_enabled ? sh3_cached_dispatch(g_vm.pc, battle) : sh3_find_block(g_vm.pc);
#else
            block = sh3_find_block(g_vm.pc);
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
            battle = sh3_battle_enabled ? sh3_find_battle(g_vm.pc) : NULL;
            if (battle) block=battle;
#endif
#endif
        }
#if defined(__PS3__) && (defined(CV1K_GAME_MMPORK) || defined(CV1K_GAME_IBARA))
        if (__builtin_expect(block == NULL && (uintptr_t)MemMapF[(static_entry_pc & AM) >> SH3_SHIFT] < SH3_MAXHANDLER, 0)) {
            g_vm.cycles = 0;
            break;
        }
#endif
#if defined(SH3_BATTLE_QUIET_HANDOFF) && SH3_BATTLE_QUIET_HANDOFF
        /* Canonical blocks may call device bridges. Publish the preceding
         * RAM-only region before entering any such block. */
#if SH3_BATTLE_CACHED_DEADLINE
        if (!battle) {
            sh4_flush_cached_timers(pending_timer_cycles);
            deadline_left = 0;
        }
#endif
        if (block && !battle && battle_state_dirty) {
            sh3_static_export_state();
            battle_state_dirty=false;
        }
#endif
#if defined(SH3_STATIC_PRECISE_COPY) && SH3_STATIC_PRECISE_COPY
        int deferred_budget = 0;
#if defined(SH3_BATTLE_CHAINS) && SH3_BATTLE_CHAINS
        if (battle) {
            const int cap = g_vm.cycles < SH3_BATTLE_CYCLE_CAP ? g_vm.cycles : SH3_BATTLE_CYCLE_CAP;
#if SH3_BATTLE_CACHED_DEADLINE
            const bool reuse = horizon && !m_test_irq && !m_cpu_off;
            if (!reuse || deadline_left <= 0 || (!event_limited && deadline_left < cap)) {
                sh4_flush_cached_timers(pending_timer_cycles);
                deadline_left = reuse ? sh3_battle_event_allowance(horizon) : 0;
                event_limited = deadline_left < horizon;
            }
            const int allowance = reuse ? (deadline_left < cap ? deadline_left : cap) :
                sh3_battle_event_allowance(cap);
#else
            const int allowance = sh3_battle_event_allowance(cap);
#endif
#if SH3_BATTLE_EXIT_PROFILE
            sh3_battle_budget_kind=allowance<(g_vm.cycles<SH3_BATTLE_CYCLE_CAP?g_vm.cycles:SH3_BATTLE_CYCLE_CAP)?2:
                (g_vm.cycles>SH3_BATTLE_CYCLE_CAP?1:0);
#endif
            if (!allowance) block=NULL;
            else { deferred_budget=g_vm.cycles-allowance; g_vm.cycles=allowance; }
        }
#if !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
        else
#endif
#endif
#if !defined(CV1K_GAME_MMPORK) && !defined(CV1K_GAME_IBARA)
        if (block && static_entry_pc == 0x0c1d7958) {
            const int allowance = sh3_static_copy_allowance(g_vm.cycles);
            if (allowance < 6) block = NULL;
            else {
                deferred_budget = g_vm.cycles - allowance;
                g_vm.cycles = allowance;
            }
        }
#endif
#endif
#ifdef __PS3__
        if (__builtin_expect(sh3_static_disable_hi != 0, 0) && block != NULL && sh3_static_block_disabled(static_entry_pc)) {
            block = NULL;
            ++sh3_static_disabled_hits;
        }
#endif
        if (__builtin_expect(block != NULL, 1)) {
#if defined(SH3_STATIC_TIMER_SYNC) && SH3_STATIC_TIMER_SYNC
            const int block_budget = g_vm.cycles;
#endif
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
            sh3_static_profile_record(static_entry_pc, 0);
#endif
            g_vm.exit_code = 0;
#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
            if(sh3_battle_exit_active) ++sh3_battle_entry_counts[battle!=NULL];
#endif
            {
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
                sh3_battle_scope battle_static(0);
                if (sh3_battle_active) ++sh3_battle_blocks;
#endif
#ifdef MMPORK_BOSS_CPU_PROFILE
                const unsigned long long sample = mmpork_cpu_begin(0);
#endif
                block(&g_vm);
#ifdef MMPORK_BOSS_CPU_PROFILE
                mmpork_cpu_end(0, static_entry_pc, sample);
#endif
            }
#if SH3_BATTLE_EXIT_PROFILE && SH3_STATIC_TIMER_SYNC
            if(!battle)sh3_battle_canonical_record(static_entry_pc,block_budget-g_vm.cycles);
#endif
            if ((g_vm.exit_code & 0xffffff00u) == 0x100u) {
                /* TRAPA ends a generated block. Reuse the architectural
                 * exception entry (TRA/EXPEVT/SSR/SPC/SGR and bank switch),
                 * with the post-instruction PC already exported. The block
                 * charged all eight cycles; avoid charging TRAPA's internal
                 * seven-cycle adjustment again through the native counters. */
                const UINT16 trap_opcode = 0xc300u | (g_vm.exit_code & 0xffu);
                const INT32 saved_icount = m_sh4_icount;
                const INT32 saved_total = sh3_total_cycles;
                sh3_static_export_state();
                TRAPA(trap_opcode);
                m_sh4_icount = saved_icount;
                sh3_total_cycles = saved_total;
                sh3_static_import_state();
                g_vm.exit_code = 0;
            }
#if defined(SH3_STATIC_TIMER_SYNC) && SH3_STATIC_TIMER_SYNC
            /* Experimental block-boundary scheduling. Publish elapsed static
             * cycles before native code can read a peripheral; never charge
             * these cycles again at slice exit. This does not yet make a
             * multi-instruction block interruptible inside the block. */
            const int block_cycles = block_budget - g_vm.cycles;
            if (block_cycles > 0) {
#if defined(SH3_BATTLE_QUIET_HANDOFF) && SH3_BATTLE_QUIET_HANDOFF
                /* The region budget ends BEFORE every timer/DMA/blitter
                 * event, and its memory guards exclude MMIO. With unchanged
                 * interrupt/bank bits, only timer counters need advancing.
                 * Keep architectural registers in g_vm across region exits.
                 * A changed SR mask or unexpected overrun uses the old path. */
                const bool quiet=battle && block_cycles<=block_budget &&
                    !m_test_irq && ((m_sr^g_vm.sr)&~0x301u)==0;
                if (quiet) {
                    sh3_total_cycles+=block_cycles;
                    static_done+=block_cycles;
#if SH3_BATTLE_CACHED_DEADLINE
                    if (deadline_left >= block_cycles) {
                        pending_timer_cycles += block_cycles;
                        deadline_left -= block_cycles;
                    } else {
                        sh4_flush_cached_timers(pending_timer_cycles);
                        sh4_run_timers(block_cycles);
                        deadline_left = 0;
                    }
#else
                    sh4_run_timers(block_cycles);
#endif
                    battle_state_dirty=true;
                } else {
#if SH3_BATTLE_CACHED_DEADLINE
                    sh4_flush_cached_timers(pending_timer_cycles);
                    deadline_left = 0;
#endif
                    battle_state_dirty=false;
#endif
                sh3_static_export_state();
                sh4_exception_recompute();
                if (m_test_irq && !m_delay)
                    sh4_check_pending_irq();
                sh3_total_cycles += block_cycles;
                static_done += block_cycles;
                sh4_run_timers(block_cycles);
                sh3_static_import_state();
#if defined(SH3_BATTLE_QUIET_HANDOFF) && SH3_BATTLE_QUIET_HANDOFF
                }
#endif
            }
#endif
        }
#if defined(SH3_STATIC_PRECISE_COPY) && SH3_STATIC_PRECISE_COPY
        g_vm.cycles += deferred_budget;
#endif
        if (block == NULL
#if defined(SH3_STATIC_BUDGET_YIELD) && SH3_STATIC_BUDGET_YIELD
            || g_vm.exit_code == 1
#endif
        ) {
#if SH3_BATTLE_CACHED_DEADLINE
            sh4_flush_cached_timers(pending_timer_cycles);
            deadline_left = 0;
#endif
            if (block == NULL) {
#if defined(CV1K_GAME_MMPORK)
                if (__builtin_expect((g_vm.pc & 0xffff0000u) == 0xffff0000u, 0)) {
                    uint32_t fixed_pc = mmpork_sanitize_address(g_vm.pc);
                    sh3_drc_log("sanitizing pre-fallback pc 0x%08x -> 0x%08x", g_vm.pc, fixed_pc);
                    g_vm.pc = fixed_pc;
                    g_vm.pr = mmpork_sanitize_address(g_vm.pr);
                    block = sh3_find_block(g_vm.pc);
                    if (block) {
                        continue;
                    }
                }
#endif
                sh3_record_miss(g_vm.pc);
            }
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
            sh3_static_profile_record(static_entry_pc, 1);
#endif
            sh3_static_export_state();
#if defined(SH3_BATTLE_QUIET_HANDOFF) && SH3_BATTLE_QUIET_HANDOFF
            battle_state_dirty=false;
#endif
#ifdef MMPORK_BOSS_CPU_PROFILE
            const unsigned long long sample = mmpork_cpu_begin(1);
#endif
            int step;
            do {
#if defined(SH3_STATIC_NATIVE_SPAN) && SH3_STATIC_NATIVE_SPAN
                // Preserve the established native idle/read handlers' ability
                // to burn the remaining slice. Return at the next AOT entry.
                step = Sh3Run_normal(g_vm.cycles > 0 ? g_vm.cycles : 1, true);
#else
                step = Sh3Run_normal(1);
#endif
                native_done += step;
                g_vm.cycles -= step;
                /* Keep native ownership across consecutive missing entries.
                 * The span path preserves full-slice idle-handler budgets;
                 * the diagnostic non-span path retains single-step budgets. */
            } while (m_delay
#if defined(SH3_STATIC_FALLBACK_BATCH) && SH3_STATIC_FALLBACK_BATCH
                || (g_vm.cycles > 0 && !sh3_static_resume_at(m_pc))
#endif
            );
#ifdef MMPORK_BOSS_CPU_PROFILE
            mmpork_cpu_end(1, static_entry_pc, sample);
#endif
            sh3_static_import_state();
        }
#ifdef __PS3__
#if defined(CV1K_GAME_MMPORK)
        if (__builtin_expect((g_vm.pc & 0xffff0000u) == 0xffff0000u, 0)) {
            uint32_t fixed_pc = mmpork_sanitize_address(g_vm.pc);
            sh3_drc_log("sanitizing post-slice pc 0x%08x -> 0x%08x", g_vm.pc, fixed_pc);
            g_vm.pc = fixed_pc;
            g_vm.pr = mmpork_sanitize_address(g_vm.pr);
        }

#endif
        static unsigned bad_static_pc_count;
        if (__builtin_expect(bad_static_pc_count < 8, 0)) {
            const uint32_t next_phys = g_vm.pc & AM;
            if (next_phys >= 0x00400000 &&
                !(next_phys >= 0x0c000000 && next_phys < 0x0d000000)) {
                ++bad_static_pc_count;
                sh3_drc_log("static_badpc from=%08x to=%08x r0=%08x r1=%08x pr=%08x sr=%08x spc=%08x ssr=%08x",
                    static_entry_pc, g_vm.pc, g_vm.r[0], g_vm.r[1],
                    g_vm.pr, g_vm.sr, g_vm.spc, g_vm.ssr);
            }
        }
#endif
    }

#if SH3_BATTLE_CACHED_DEADLINE
    sh4_flush_cached_timers(pending_timer_cycles);
#endif
    int done = budget - g_vm.cycles;
    g_vm.cycles = 0;
#if defined(SH3_STATIC_TIMER_SYNC) && SH3_STATIC_TIMER_SYNC
    sh3_total_cycles += done - native_done - static_done;
#else
    sh3_total_cycles += done - native_done;
#endif

    sh3_static_export_state();
#if !defined(SH3_STATIC_TIMER_SYNC) || !SH3_STATIC_TIMER_SYNC
    sh4_run_timers(done - native_done);
#endif
#ifdef __PS3__
    static unsigned static_diag_slices;
    if (++static_diag_slices <= 8 || (!PS3_QUIET_FRAME_LOGS && static_diag_slices % 3600 == 0)) {
        sh3_drc_log("static_slice n=%u pc=%08x sr=%08x sp=%08x irq=%u blocks=%u dis=%u tmu=%d,%d,%d dmaor=%08x chcr0=%08x",
            static_diag_slices, m_pc, m_sr, m_r[15], m_test_irq,
            sh3_static_block_hits, sh3_static_disabled_hits,
            m_timer[0].isrunning(), m_timer[1].isrunning(), m_timer[2].isrunning(),
            m_SH4_DMAOR, m_SH4_CHCR0);
        ps3_mem_diag_print("[CV1K SLICE %u] pc=%08x sp=%08x hits=%u\n",
            static_diag_slices, m_pc, m_r[15], sh3_static_block_hits);
    }
#if defined(CV1K_GAME_MMPORK) && !PS3_QUIET_FRAME_LOGS
    const UINT32 clear_offset = (m_pc & AM) - 0x0c056638u;
    if ((clear_offset < 8 || (clear_offset - 0x230u) < 8) &&
        static_diag_slices % 3600 == 0) {
        sh3_drc_log("calloc_slice n=%u pc=%08x sr=%08x r0=%08x r2=%08x r3=%08x macl=%08x",
            static_diag_slices, m_pc, m_sr, m_r[0], m_r[2], m_r[3], m_macl);
    }
    if (static_diag_slices % 7200 == 0) {
        sh3_drc_log("mmpork_tmu0 n=%u tstr=%x tcr=%x tcor=%x left=%x pri=%x pending=%u underflows=%u irq_entries=%u",
            static_diag_slices, m_SH4_TSTR, m_SH4_TCR0, m_SH4_TCOR0,
            m_timer[0].timeleft(), (m_exception_priority[SH4_INTC_TUNI0] >> 8) & 255,
            (unsigned)m_exception_requesting[SH4_INTC_TUNI0],
            mmpork_tmu0_underflows, mmpork_tmu0_irq_entries);
    }
#endif
#endif
    return native_pre + done;
}
#else
INT32 Sh3EventBoundedBlitterBurn(INT32 max_cycles)
{
    INT32 burn = max_cycles > 0 ? max_cycles : 1024;
    Sh3BurnCycles(burn);
    return burn;
}
#endif

int Sh3Run(int cycles)
{
#ifdef SH3_STATIC_REC
    if (g_sh3_static_rec_enabled) {
        return Sh3Run_static(cycles);
    }
#endif
	#ifdef SH3_PPC_DRC
		if (timer_granularity == 0) { ++sh3_dbg_normal_runs; return Sh3Run_normal(cycles); }
#else
		if (timer_granularity == 0) return Sh3Run_normal(cycles);
#endif
	return Sh3Run_timerhack(cycles);
}

#if defined(_XBOX) || defined(SH3_PPC_DRC_TEST) || (defined(__PS3__) && !defined(__PSL1GHT__))
// Portable 64-bit counter format: MSVC spells it %I64u, everything else %llu.
#if defined(_MSC_VER)
#define SH3_WORK_COUNT "I64u"
#else
#define SH3_WORK_COUNT "llu"
#endif
unsigned sh3_dbg_native_calls, sh3_dbg_fallbacks, sh3_dbg_dispatches;
unsigned sh3_dbg_hist_try[64], sh3_dbg_hist_native[64], sh3_dbg_hist_fetch[64];
unsigned sh3_dbg_skip_delay, sh3_dbg_skip_irq, sh3_dbg_skip_disabled, sh3_dbg_normal_runs;
unsigned sh3_dbg_compiles, sh3_dbg_resets, sh3_dbg_invalidates;
unsigned sh3_dbg_rb_tag, sh3_dbg_rb_map, sh3_dbg_rb_src, sh3_dbg_rb_ok;
unsigned long long sh3_dbg_blk_ticks, sh3_dbg_disp_ticks;
unsigned sh3_dbg_exit_hist[17];
unsigned sh3_dbg_timed_calls;
unsigned sh3_dbg_ex_fetch, sh3_dbg_ex_budget, sh3_dbg_interp;

void Sh3DrcLogCounters(unsigned frame)
{
 static unsigned ln_, lf_, ldel_, lirq_, ldis_, lnorm_;
 unsigned n = sh3_dbg_native_calls, f = sh3_dbg_fallbacks;
 unsigned dl = sh3_dbg_skip_delay, iq = sh3_dbg_skip_irq, di = sh3_dbg_skip_disabled;
 unsigned nm = sh3_dbg_normal_runs;
 (void)sh3_dbg_dispatches;
 {
  static unsigned long long ld_ = 0, lb_ = 0;
  unsigned long long d = sh3_dbg_disp_ticks, b = sh3_dbg_blk_ticks;
  /* mftb runs at 79.8 MHz: 1 tick = 12.53 ns */
  {
   static unsigned le_[17]; char buf[160]; int k, n = 0;
   for(k = 0; k < 17; k++) {
    unsigned cur = sh3_dbg_exit_hist[k];
    n += snprintf(buf + n, sizeof(buf) - n, " %u:%u", k, cur - le_[k]);
    le_[k] = cur;
   }
   {
    static unsigned long long tt_ = 0;
    sh3_drc_log("  timer_us f=%u timer_us=%u", frame, (unsigned)((sh3_dbg_timer_ticks - tt_) / 79.8));
    tt_ = sh3_dbg_timer_ticks;
    {
     static unsigned long long ls_ = 0, lt2_ = 0; static unsigned lc_ = 0;
     {
      static unsigned long long ld_ = 0; static unsigned a_ = 0, b_ = 0;
      static unsigned long long lr_ = 0;
      sh3_drc_log("  sh3run f=%u us=%u", frame, (unsigned)((sh3_dbg_sh3run_ticks - lr_) / 79.8));
      lr_ = sh3_dbg_sh3run_ticks;
      sh3_drc_log("  dispcall f=%u us=%u ok=%u nook=%u", frame,
       (unsigned)((sh3_dbg_dispcall_ticks - ld_) / 79.8), sh3_dbg_dispcall_ok - a_, sh3_dbg_dispcall_no - b_);
      ld_ = sh3_dbg_dispcall_ticks; a_ = sh3_dbg_dispcall_ok; b_ = sh3_dbg_dispcall_no;
     }
     sh3_drc_log("  svc f=%u svc_us=%u calls=%u tail_us=%u", frame,
      (unsigned)((sh3_dbg_svc_ticks - ls_) / 79.8), sh3_dbg_svc_calls - lc_,
      (unsigned)((sh3_dbg_tail_ticks - lt2_) / 79.8));
     ls_ = sh3_dbg_svc_ticks; lc_ = sh3_dbg_svc_calls; lt2_ = sh3_dbg_tail_ticks;
    }
   }
   {
    char b3[200]; int k3, n3 = 0;
    for(k3 = 0; k3 < 8; k3++)
     n3 += snprintf(b3 + n3, sizeof(b3) - n3, " %d:%u", k3, Sh3Ppc::sh3_dbg_end_reason[k3]);
    sh3_drc_log("  endreason f=%u total=%u%s", frame, Sh3Ppc::sh3_dbg_total_blocks, b3);
   {
    int rank, k, used = 0, best[8], i;
    unsigned long long bestv[8];
    for (i = 0; i < 8; i++) { best[i] = -1; bestv[i] = 0; }
    for (k = 0; k < 1024; k++) {
     unsigned long long v = sh3_prof_page_ticks[k];
     if (!v) continue;
     for (rank = 0; rank < 8; rank++) {
      if (v > bestv[rank]) {
       int m;
       for (m = 7; m > rank; m--) { bestv[m] = bestv[m-1]; best[m] = best[m-1]; }
       bestv[rank] = v; best[rank] = k;
       break;
      }
     }
     used++;
    }
    {
     char b4[300]; int n4 = 0;
     for (rank = 0; rank < 8 && best[rank] >= 0; rank++) {
      const unsigned addr = (best[rank] >= 1) ? (0x3c0000u + (unsigned)(best[rank]-1)*16u) : 0u;
      n4 += snprintf(b4 + n4, sizeof(b4) - n4, " %05x:%u", addr, (unsigned)(bestv[rank] / 79.8));
     }
     sh3_drc_log("  hot16 f=%u used=%d%s", frame, used, b4);
    {
     char b5[220]; int n5 = 0;
     for (k = 0; k < 6; k++)
      n5 += snprintf(b5 + n5, sizeof(b5) - n5, " %d:%u", k,
                     Sh3Ppc::sh3_gen_blocks ? (unsigned)(Sh3Ppc::sh3_gen_words[k] / Sh3Ppc::sh3_gen_blocks) : 0u);
     sh3_drc_log("  genwords f=%u blocks=%u avg%s", frame, (unsigned)Sh3Ppc::sh3_gen_blocks, b5);
    }
    }
    memset(sh3_prof_page_ticks, 0, sizeof(sh3_prof_page_ticks));
   }
   }
#if SH3_PROFILE_SAMPLE
   {
    static unsigned long long lt_ = 0; static unsigned ls_ = 0;
    sh3_drc_log("  prof f=%u samples=%u us=%u", frame,
     (sh3_prof_samples - ls_) / 64u, (unsigned)((sh3_prof_total_ticks - lt_) / 79.8));
    lt_ = sh3_prof_total_ticks; ls_ = sh3_prof_samples;
   }
#endif
   sh3_drc_log("  exits_hist f=%u%s", frame, buf);
   {
    char b2[200]; int k2, n2 = 0;
    for(k2 = 0; k2 < 16; k2++)
     n2 += snprintf(b2 + n2, sizeof(b2) - n2, " %x:%u", k2, sh3_dbg_interp_op[k2]);
    sh3_drc_log("  interp_op f=%u%s", frame, b2);
   }
  }
  sh3_drc_log("  split f=%u disp_us=%u blk_us=%u native_d=%u",
   frame, (unsigned)((d - ld_) / 79.8), (unsigned)((b - lb_) / 79.8), n - ln_);
  ld_ = d; lb_ = b;
 }
 sh3_drc_log("work f=%u native=%u(+%u) fallback=%u(+%u) skip_delay=%u(+%u) skip_irq=%u(+%u) disabled=%u(+%u) normruns=%u(+%u)",
  frame, n, n - ln_, f, f - lf_, dl, dl - ldel_, iq, iq - lirq_, di, di - ldis_, nm, nm - lnorm_);
 {
  static unsigned lc_ = 0, lr_ = 0, li_ = 0;
  unsigned c = sh3_dbg_compiles, r = sh3_dbg_resets, iv = sh3_dbg_invalidates;
 sh3_drc_log("  exits fetch=%u budget=%u interp=%u",
   sh3_dbg_ex_fetch, sh3_dbg_ex_budget, sh3_dbg_interp);
 sh3_drc_log("  rebuild tag=%u map=%u src=%u clean=%u",
   sh3_dbg_rb_tag, sh3_dbg_rb_map, sh3_dbg_rb_src, sh3_dbg_rb_ok);
  sh3_drc_log("  compile=%u(+%u) reset=%u(+%u) invalidate=%u(+%u)",
   c, c - lc_, r, r - lr_, iv, iv - li_);
  lc_ = c; lr_ = r; li_ = iv;
 }
 ln_ = n; lf_ = f; ldel_ = dl; lirq_ = iq; ldis_ = di; lnorm_ = nm;
}

void Sh3WorkBeginFrame() { ++sh3_drc_work.frames; }
void Sh3WorkReset() { sh3_drc_work.clear(); }
int Sh3WorkRun(int cycles)
{
	if (timer_granularity == 0) {
		++sh3_drc_work.normal_mode_slices;
		return Sh3Run_normal(cycles);
	}
	return Sh3Run_timerhack_impl<true>(cycles);
}
// Invoked from the existing CV1000 pause hook. No clocks or file operations here.
void Sh3WorkReport(void (*emit)(const char*))
{
	if (!emit) return;
	char text[768];
	const Sh3DrcWorkProfile &p = sh3_drc_work;
	sprintf(text,"drc_work sampling=random-1-in-256-disjoint frames=%" SH3_WORK_COUNT " slices=%" SH3_WORK_COUNT " cpu_off=%" SH3_WORK_COUNT " normal_mode=%" SH3_WORK_COUNT " counts_only=1",
		p.frames,p.slices,p.cpu_off_slices,p.normal_mode_slices); emit(text);
	sprintf(text,"drc_work_dispatch calls=%" SH3_WORK_COUNT " lookups=%" SH3_WORK_COUNT " rebuilds=%" SH3_WORK_COUNT " validation_spans=%" SH3_WORK_COUNT " requested_words=%" SH3_WORK_COUNT,
		p.dispatch_calls,p.lookups,p.rebuilds,p.validation_spans,p.validation_words); emit(text);
#if SALVIA_CV1K_SHADOW
	// Shadow dispatch record: the entries that read the copy instead of the
	// record. `lookups` above is then only the entries that did not.
	{
		const Sh3WorkCount entries=p.lookups+p.shadow_hits;
		sprintf(text,"drc_work_shadow hits=%" SH3_WORK_COUNT " entries=%" SH3_WORK_COUNT " hits_pct=%u bytes=%u entry_bytes=%u pred_miss=%" SH3_WORK_COUNT " pred_miss_pct=%u touch=%d",
			p.shadow_hits,entries,entries?(unsigned)(p.shadow_hits*100/entries):0u,
			(unsigned)(Sh3Ppc::CACHE_SETS*(int)sizeof(Sh3Ppc::Shadow)),(unsigned)sizeof(Sh3Ppc::Shadow),
			p.shadow_pred_miss,p.shadow_hits?(unsigned)(p.shadow_pred_miss*100/p.shadow_hits):0u,
			(int)SALVIA_CV1K_SHADOW_TOUCH); emit(text);
	}
#endif
	sprintf(text,"drc_work_rebuild_causes conflict=%" SH3_WORK_COUNT " source=%" SH3_WORK_COUNT " read_map=%" SH3_WORK_COUNT,
		p.rebuild_conflict,p.rebuild_source,p.rebuild_map); emit(text);
	// Why the blocks that ran ended: window_out, jump_rel, jump_indirect,
	// branch_delayed, self_loop, unsupported. Only window_out and jump_rel and
	// branch_delayed have compile-time targets a fusion pass could continue
	// into, so this is the sizing measurement for longer blocks.
	sprintf(text,"drc_work_block_ends window_out=%" SH3_WORK_COUNT " jump_rel=%" SH3_WORK_COUNT " jump_indirect=%" SH3_WORK_COUNT " branch_delayed=%" SH3_WORK_COUNT " self_loop=%" SH3_WORK_COUNT " unsupported=%" SH3_WORK_COUNT " delayed_eligible=%" SH3_WORK_COUNT " delayed_ineligible=%" SH3_WORK_COUNT,
		p.block_ends[0],p.block_ends[1],p.block_ends[2],p.block_ends[3]+p.block_ends[6]+p.block_ends[7],p.block_ends[4],p.block_ends[5],p.block_ends[6],p.block_ends[7]); emit(text);
	sprintf(text,"drc_work_arena bytes=%u words=%u recycles=%" SH3_WORK_COUNT " evictions=%" SH3_WORK_COUNT " evicted_slots=%" SH3_WORK_COUNT " peak_words=%" SH3_WORK_COUNT " peak_bytes=%" SH3_WORK_COUNT,
		(unsigned)Sh3Ppc::CACHE_BYTES,(unsigned)(Sh3Ppc::CACHE_BYTES/4),p.arena_recycles,p.arena_evictions,p.arena_evicted_slots,p.arena_peak,p.arena_peak*4); emit(text);
	// Guest stores the emitted blocks perform per sampled entry, summed over
	// blocks that ran. This is the cost side of any per-store invalidation
	// signal (a write stamp per store), so it is what decides whether a
	// store-side epoch is affordable at all.
	sprintf(text,"drc_work_stores per_entry=%u entries=%" SH3_WORK_COUNT " generated=%" SH3_WORK_COUNT,
		p.native_calls?(unsigned)(p.block_stores/p.native_calls):0u,p.native_calls,p.block_stores); emit(text);
#if SALVIA_CV1K_STAMP_PROBE
	// Write-stamp cross-check on the same sampled entries. `clean` is the share
	// of validations whose block's two lines had not been written since the
	// dispatcher last cleared them -- the share a stamp skip would remove --
	// and `missed` is the count that must be zero before it may.
	sprintf(text,"drc_work_stamp level=%d entries=%" SH3_WORK_COUNT " clean=%" SH3_WORK_COUNT " dirty=%" SH3_WORK_COUNT " missed=%" SH3_WORK_COUNT " lines=%u",
		(int)SALVIA_CV1K_STAMP_PROBE,p.stamp_entries,p.stamp_clean,p.stamp_dirty,p.stamp_missed,
		(unsigned)Sh3Ppc::STAMP_LINES); emit(text);
#endif
#if SALVIA_CV1K_CHAIN_PROBE
	// Chain probe: the share of entries that ran in a chain that had not yet
	// executed a guest store. That share is the ceiling a chain-scoped link
	// could skip revalidation for.
	sprintf(text,"drc_work_chain clean=%" SH3_WORK_COUNT " dirty=%" SH3_WORK_COUNT,
		p.chain_clean_entries,p.chain_dirty_entries); emit(text);
#endif
#if SALVIA_CV1K_LINK_PROBE
	// Block-link sizing: the share of entries that follow a block ending at its
	// own sequential completion (what a successor fast path could enter without
	// a lookup), and the lookup-set footprint those entries read.
	{
		unsigned touched=0;
		for(unsigned i=0;i<(unsigned)Sh3Ppc::CACHE_SETS;++i) if(Sh3Ppc::lookup_touched[i]) ++touched;
		sprintf(text,"drc_work_link entries=%" SH3_WORK_COUNT " sequential=%" SH3_WORK_COUNT " sequential_pct=%u sets=%u sets_touched=%u sets_bytes=%u touched_bytes=%u",
			p.link_entries,p.link_sequential,p.link_entries?(unsigned)(p.link_sequential*100/p.link_entries):0u,
			(unsigned)Sh3Ppc::CACHE_SETS,touched,(unsigned)(Sh3Ppc::CACHE_SETS*sizeof(Sh3Ppc::Lookup)),(unsigned)(touched*sizeof(Sh3Ppc::Lookup))); emit(text);
	}
#endif
#if SALVIA_CV1K_LINK_PROBE >= 2
	// Gate probe for a block link. Every share is printed with the raw counts so
	// the numbers can be re-derived from the log; `stale` and `changed` are the
	// two counters that must be zero. The line counts are the footprint of each
	// candidate record layout over the window, in bytes.
	{
		unsigned hot=0,rec=0,src=0;
		for(unsigned i=0;i<(unsigned)Sh3Ppc::LP_HOT_LINES;++i) if(Sh3Ppc::lp_hot_line[i]) ++hot;
		for(unsigned i=0;i<(unsigned)Sh3Ppc::LP_REC_LINES;++i) if(Sh3Ppc::lp_rec_line[i]) ++rec;
		for(unsigned i=0;i<(unsigned)Sh3Ppc::LP_SRC_LINES;++i) if(Sh3Ppc::lp_src_line[i]) ++src;
		sprintf(text,"drc_work_link2 steps=%" SH3_WORK_COUNT " rom=%" SH3_WORK_COUNT " ram=%" SH3_WORK_COUNT " rom_pct=%u set_mask=%u"
			" rec_hit=%" SH3_WORK_COUNT " rec_page=%" SH3_WORK_COUNT " rec_ok=%" SH3_WORK_COUNT " rec_ok_pct=%u rom_ok=%" SH3_WORK_COUNT
			" set_hit=%" SH3_WORK_COUNT " set_page=%" SH3_WORK_COUNT " set_ok=%" SH3_WORK_COUNT " set_ok_pct=%u set_rom_ok=%" SH3_WORK_COUNT
			" stale=%" SH3_WORK_COUNT " changed=%" SH3_WORK_COUNT " sh_hit=%" SH3_WORK_COUNT " sh_ok=%" SH3_WORK_COUNT " sh_ok_pct=%u sh_stale=%" SH3_WORK_COUNT,
			p.link2_steps,p.link2_rom_entries,p.link2_ram_entries,
			(p.link2_rom_entries+p.link2_ram_entries)?(unsigned)(p.link2_rom_entries*100/(p.link2_rom_entries+p.link2_ram_entries)):0u,
			(unsigned)Sh3Ppc::LP_SET_MASK,
			p.link2_rec_hit,p.link2_rec_page,p.link2_rec_ok,p.link2_steps?(unsigned)(p.link2_rec_ok*100/p.link2_steps):0u,p.link2_rom_ok,
			p.link2_set_hit,p.link2_set_page,p.link2_set_ok,p.link2_steps?(unsigned)(p.link2_set_ok*100/p.link2_steps):0u,p.link2_set_rom_ok,
			p.link2_stale,p.link2_rom_changed,
			p.link2_sh_hit,p.link2_sh_ok,(p.link2_rom_entries+p.link2_ram_entries)?(unsigned)(p.link2_sh_ok*100/(p.link2_rom_entries+p.link2_ram_entries)):0u,p.link2_sh_stale); emit(text);
		sprintf(text,"drc_work_link2_footprint hot_lines=%u hot_bytes=%u rec_lines=%u rec_bytes=%u src_lines=%u src_bytes=%u"
			" hot_bytes_max=%u rec_bytes_max=%u",
			hot,(unsigned)(hot*64),rec,(unsigned)(rec*64),src,(unsigned)(src*64),
			(unsigned)Sh3Ppc::LP_HOT_LINES*64,(unsigned)Sh3Ppc::LP_REC_LINES*64); emit(text);
	}
#endif
	// Emitted words per compiled block by phase: where the generated code goes,
	// independent of how often each block then runs.
	sprintf(text,"drc_work_codegen blocks=%" SH3_WORK_COUNT " body=%" SH3_WORK_COUNT " memaddr=%" SH3_WORK_COUNT " memguard=%" SH3_WORK_COUNT " memaccess=%" SH3_WORK_COUNT " complete=%" SH3_WORK_COUNT " exit=%" SH3_WORK_COUNT,
		Sh3Ppc::sh3_gen_blocks,Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_BODY],Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_MEMADDR],
		Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_MEMGUARD],Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_MEMACCESS],
		Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_COMPLETE],Sh3Ppc::sh3_gen_words[Sh3Ppc::CAT_EXIT]); emit(text);
	sprintf(text,"drc_work_execution native_calls=%" SH3_WORK_COUNT " native_guest_cycles=%" SH3_WORK_COUNT " interpreter_steps=%" SH3_WORK_COUNT " interpreter_guest_cycles=%" SH3_WORK_COUNT " not_host_time=1",
		p.native_calls,p.native_cycles,p.interpreter_steps,p.interpreter_cycles); emit(text);
	sprintf(text,"drc_work_exits gate=%" SH3_WORK_COUNT " fetch=%" SH3_WORK_COUNT " no_entry=%" SH3_WORK_COUNT " short_budget=%" SH3_WORK_COUNT " partial=%" SH3_WORK_COUNT " boundary=%" SH3_WORK_COUNT,
		p.exit_gate,p.exit_fetch,p.exit_no_entry,p.exit_budget,p.exit_partial,p.exit_boundary); emit(text);
	// Bounded groups remain safe even if every 64-bit counter reaches 20 digits.
	for (unsigned start=0;start<34;start+=8) {
		int n=sprintf(text,"drc_work_snapshot_lengths");
		for (unsigned i=start;i<start+8 && i<34;++i) n+=sprintf(text+n," %u=%" SH3_WORK_COUNT,i,p.snapshot_lengths[i]);
		emit(text);
	}
	bool selected[256]={false};
	for (unsigned rank=0;rank<8;++rank) {
		unsigned best=256;
		for (unsigned i=0;i<256;++i)
			if (!selected[i] && p.interpreter_hi8[i] && (best==256 || p.interpreter_hi8[i]>p.interpreter_hi8[best])) best=i;
		if (best==256) break;
		selected[best]=true;
		sprintf(text,"drc_work_interpreter rank=%u opcode_hi8=%02X count=%" SH3_WORK_COUNT,rank+1,best,p.interpreter_hi8[best]); emit(text);
	}
#if defined(SH3_PPC_DRC_WORK_TEST)
	{
		// Exact interpreter opcodes, highest first. Bounded output; a fixed
		// 16-entry insertion list keeps the report allocation-free.
		unsigned top_op[16]; Sh3WorkCount top_ct[16];
		memset(top_op,0,sizeof(top_op)); memset(top_ct,0,sizeof(top_ct));
		for (unsigned i=0;i<0x10000u;++i) {
			Sh3WorkCount v=p.interpreter_op16[i];
			if (!v) continue;
			for (unsigned k=0;k<16;++k) {
				if (v>top_ct[k]) {
					for (unsigned j=15;j>k;--j) { top_ct[j]=top_ct[j-1]; top_op[j]=top_op[j-1]; }
					top_ct[k]=v; top_op[k]=i;
					break;
				}
			}
		}
		for (unsigned k=0;k<16 && top_ct[k];++k) {
			sprintf(text,"drc_work_opcode16 rank=%u opcode=%04X count=%" SH3_WORK_COUNT,k+1,top_op[k],top_ct[k]);
			emit(text);
		}
	}
#endif
	sh3_fallback_report(p.fallback,emit);
	sh3_idle_candidate_report(p.idle_candidates,emit);
	sprintf(text,"drc_movll_service handled=%" SH3_WORK_COUNT " guest_cycles=%" SH3_WORK_COUNT " rejected=%" SH3_WORK_COUNT " handler=RL native_returns_retained=1",
		p.movll_services,p.movll_service_cycles,p.movll_service_rejects); emit(text);
	for(unsigned i=0;i<2;++i) {
		sprintf(text,"drc_device_read slot=%u address=%08X handler=%u handled=%" SH3_WORK_COUNT " guest_cycles=%" SH3_WORK_COUNT " fallback=%" SH3_WORK_COUNT " handler_path=RL",
			i,sh3_device_reads[i].address,sh3_device_reads[i].handler,p.device_services[i],p.device_service_cycles[i],p.device_fallbacks[i]); emit(text);
	}
	sh3_drc_work.clear();
}
#undef SH3_WORK_COUNT
#endif

#if 0
void device_start()
{
	for (int i=0; i<3; i++)
	{
		m_timer[i] = machine().scheduler().timer_alloc(timer_expired_delegate(FUNC(sh4_timer_callback), this));
		m_timer[i]->adjust(attotime::never, i);
	}

	for (int i=0; i<4; i++)
	{
		m_dma_timer[i] = machine().scheduler().timer_alloc(timer_expired_delegate(FUNC(sh4_dmac_callback), this));
		m_dma_timer[i]->adjust(attotime::never, i);
	}

	m_refresh_timer = machine().scheduler().timer_alloc(timer_expired_delegate(FUNC(sh4_refresh_timer_callback), this));
	m_refresh_timer->adjust(attotime::never);
	m_refresh_timer_base = 0;

	m_rtc_timer = machine().scheduler().timer_alloc(timer_expired_delegate(FUNC(sh4_rtc_timer_callback), this));
	m_rtc_timer->adjust(attotime::never);

	sh4_parse_configuration();

	m_internal = &space(AS_PROGRAM);
	m_program = &space(AS_PROGRAM);
	m_io = &space(AS_IO);
	m_direct = &m_program->direct();
	sh4_default_exception_priorities();
	m_irln = 15;
	m_test_irq = 0;

	save_item(NAME(m_pc));
	save_item(NAME(m_r[15]));
	save_item(NAME(m_sr));
	save_item(NAME(m_pr));
	save_item(NAME(m_gbr));
	save_item(NAME(m_vbr));
	save_item(NAME(m_mach));
	save_item(NAME(m_macl));
	save_item(NAME(m_spc));
	save_item(NAME(m_ssr));
	save_item(NAME(m_sgr));
	save_item(NAME(m_fpscr));
	save_item(NAME(m_r[ 0]));
	save_item(NAME(m_r[ 1]));
	save_item(NAME(m_r[ 2]));
	save_item(NAME(m_r[ 3]));
	save_item(NAME(m_r[ 4]));
	save_item(NAME(m_r[ 5]));
	save_item(NAME(m_r[ 6]));
	save_item(NAME(m_r[ 7]));
	save_item(NAME(m_r[ 8]));
	save_item(NAME(m_r[ 9]));
	save_item(NAME(m_r[10]));
	save_item(NAME(m_r[11]));
	save_item(NAME(m_r[12]));
	save_item(NAME(m_r[13]));
	save_item(NAME(m_r[14]));
	save_item(NAME(m_fr[ 0]));
	save_item(NAME(m_fr[ 1]));
	save_item(NAME(m_fr[ 2]));
	save_item(NAME(m_fr[ 3]));
	save_item(NAME(m_fr[ 4]));
	save_item(NAME(m_fr[ 5]));
	save_item(NAME(m_fr[ 6]));
	save_item(NAME(m_fr[ 7]));
	save_item(NAME(m_fr[ 8]));
	save_item(NAME(m_fr[ 9]));
	save_item(NAME(m_fr[10]));
	save_item(NAME(m_fr[11]));
	save_item(NAME(m_fr[12]));
	save_item(NAME(m_fr[13]));
	save_item(NAME(m_fr[14]));
	save_item(NAME(m_fr[15]));
	save_item(NAME(m_xf[ 0]));
	save_item(NAME(m_xf[ 1]));
	save_item(NAME(m_xf[ 2]));
	save_item(NAME(m_xf[ 3]));
	save_item(NAME(m_xf[ 4]));
	save_item(NAME(m_xf[ 5]));
	save_item(NAME(m_xf[ 6]));
	save_item(NAME(m_xf[ 7]));
	save_item(NAME(m_xf[ 8]));
	save_item(NAME(m_xf[ 9]));
	save_item(NAME(m_xf[10]));
	save_item(NAME(m_xf[11]));
	save_item(NAME(m_xf[12]));
	save_item(NAME(m_xf[13]));
	save_item(NAME(m_xf[14]));
	save_item(NAME(m_xf[15]));
	save_item(NAME(m_ea));
	save_item(NAME(m_fpul));
	save_item(NAME(m_dbr));
	save_item(NAME(m_exception_priority));
	save_item(NAME(m_exception_requesting));

	save_item(NAME(m_SH4_TSTR));
	save_item(NAME(m_SH4_TCNT0));
	save_item(NAME(m_SH4_TCNT1));
	save_item(NAME(m_SH4_TCNT2));
	save_item(NAME(m_SH4_TCR0));
	save_item(NAME(m_SH4_TCR1));
	save_item(NAME(m_SH4_TCR2));
	save_item(NAME(m_SH4_TCOR0));
	save_item(NAME(m_SH4_TCOR1));
	save_item(NAME(m_SH4_TCOR2));
	save_item(NAME(m_SH4_TOCR));
	save_item(NAME(m_SH4_TCPR2));

	save_item(NAME(m_SH4_IPRA));

	save_item(NAME(m_SH4_IPRC));

	// Debugger state

	state_add(SH4_PC,             "PC", m_pc).formatstr("%08X").callimport();
	state_add(SH4_SR,             "SR", m_sr).formatstr("%08X").callimport();
	state_add(SH4_PR,             "PR", m_pr).formatstr("%08X");
	state_add(SH4_GBR,            "GBR", m_gbr).formatstr("%08X");
	state_add(SH4_VBR,            "VBR", m_vbr).formatstr("%08X");
	state_add(SH4_DBR,            "DBR", m_dbr).formatstr("%08X");
	state_add(SH4_MACH,           "MACH", m_mach).formatstr("%08X");
	state_add(SH4_MACL,           "MACL", m_macl).formatstr("%08X");
	state_add(SH4_R0,             "R0", m_r[ 0]).formatstr("%08X");
	state_add(SH4_R1,             "R1", m_r[ 1]).formatstr("%08X");
	state_add(SH4_R2,             "R2", m_r[ 2]).formatstr("%08X");
	state_add(SH4_R3,             "R3", m_r[ 3]).formatstr("%08X");
	state_add(SH4_R4,             "R4", m_r[ 4]).formatstr("%08X");
	state_add(SH4_R5,             "R5", m_r[ 5]).formatstr("%08X");
	state_add(SH4_R6,             "R6", m_r[ 6]).formatstr("%08X");
	state_add(SH4_R7,             "R7", m_r[ 7]).formatstr("%08X");
	state_add(SH4_R8,             "R8", m_r[ 8]).formatstr("%08X");
	state_add(SH4_R9,             "R9", m_r[ 9]).formatstr("%08X");
	state_add(SH4_R10,            "R10", m_r[10]).formatstr("%08X");
	state_add(SH4_R11,            "R11", m_r[11]).formatstr("%08X");
	state_add(SH4_R12,            "R12", m_r[12]).formatstr("%08X");
	state_add(SH4_R13,            "R13", m_r[13]).formatstr("%08X");
	state_add(SH4_R14,            "R14", m_r[14]).formatstr("%08X");
	state_add(SH4_R15,            "R15", m_r[15]).formatstr("%08X");
	state_add(SH4_EA,             "EA", m_ea).formatstr("%08X");
	state_add(SH4_R0_BK0,         "R0 BK 0", m_rbnk[0][0]).formatstr("%08X");
	state_add(SH4_R1_BK0,         "R1 BK 0", m_rbnk[0][1]).formatstr("%08X");
	state_add(SH4_R2_BK0,         "R2 BK 0", m_rbnk[0][2]).formatstr("%08X");
	state_add(SH4_R3_BK0,         "R3 BK 0", m_rbnk[0][3]).formatstr("%08X");
	state_add(SH4_R4_BK0,         "R4 BK 0", m_rbnk[0][4]).formatstr("%08X");
	state_add(SH4_R5_BK0,         "R5 BK 0", m_rbnk[0][5]).formatstr("%08X");
	state_add(SH4_R6_BK0,         "R6 BK 0", m_rbnk[0][6]).formatstr("%08X");
	state_add(SH4_R7_BK0,         "R7 BK 0", m_rbnk[0][7]).formatstr("%08X");
	state_add(SH4_R0_BK1,         "R0 BK 1", m_rbnk[1][0]).formatstr("%08X");
	state_add(SH4_R1_BK1,         "R1 BK 1", m_rbnk[1][1]).formatstr("%08X");
	state_add(SH4_R2_BK1,         "R2 BK 1", m_rbnk[1][2]).formatstr("%08X");
	state_add(SH4_R3_BK1,         "R3 BK 1", m_rbnk[1][3]).formatstr("%08X");
	state_add(SH4_R4_BK1,         "R4 BK 1", m_rbnk[1][4]).formatstr("%08X");
	state_add(SH4_R5_BK1,         "R5 BK 1", m_rbnk[1][5]).formatstr("%08X");
	state_add(SH4_R6_BK1,         "R6 BK 1", m_rbnk[1][6]).formatstr("%08X");
	state_add(SH4_R7_BK1,         "R7 BK 1", m_rbnk[1][7]).formatstr("%08X");
	state_add(SH4_SPC,            "SPC", m_spc).formatstr("%08X");
	state_add(SH4_SSR,            "SSR", m_ssr).formatstr("%08X");
	state_add(SH4_SGR,            "SGR", m_sgr).formatstr("%08X");
	state_add(SH4_FPSCR,          "FPSCR", m_fpscr).formatstr("%08X");
	state_add(SH4_FPUL,           "FPUL", m_fpul).formatstr("%08X");

	state_add(SH4_FR0,            "FR0", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR1,            "FR1", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR2,            "FR2", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR3,            "FR3", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR4,            "FR4", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR5,            "FR5", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR6,            "FR6", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR7,            "FR7", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR8,            "FR8", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR9,            "FR9", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR10,           "FR10", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR11,           "FR11", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR12,           "FR12", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR13,           "FR13", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR14,           "FR14", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_FR15,           "FR15", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF0,            "XF0", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF1,            "XF1", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF2,            "XF2", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF3,            "XF3", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF4,            "XF4", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF5,            "XF5", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF6,            "XF6", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF7,            "XF7", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF8,            "XF8", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF9,            "XF9", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF10,           "XF10", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF11,           "XF11", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF12,           "XF12", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF13,           "XF13", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF14,           "XF14", m_debugger_temp).callimport().formatstr("%25s");
	state_add(SH4_XF15,           "XF15", m_debugger_temp).callimport().formatstr("%25s");

	state_add(STATE_GENPC, "GENPC", m_debugger_temp).callimport().callexport().noshow();
	state_add(STATE_GENSP, "GENSP", m_r[15]).noshow();
	state_add(STATE_GENPCBASE, "GENPCBASE", m_ppc).noshow();
	state_add(STATE_GENFLAGS, "GENFLAGS", m_sr).formatstr("%20s").noshow();

	m_icountptr = &m_sh4_icount;
}

void state_import(const device_state_entry &entry)
{
#ifdef LSB_FIRST
	UINT8 fpu_xor = m_fpu_pr;
#else
	UINT8 fpu_xor = 0;
#endif

	switch (entry.index())
	{
		case STATE_GENPC:
			m_pc = m_debugger_temp;
		case SH4_PC:
			m_delay = 0;
			break;

		case SH4_SR:
			sh4_exception_recompute();
			sh4_check_pending_irq("sh4_set_info");
			break;

		case SH4_FR0:
			m_fr[0 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR1:
			m_fr[1 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR2:
			m_fr[2 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR3:
			m_fr[3 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR4:
			m_fr[4 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR5:
			m_fr[5 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR6:
			m_fr[6 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR7:
			m_fr[7 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR8:
			m_fr[8 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR9:
			m_fr[9 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR10:
			m_fr[10 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR11:
			m_fr[11 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR12:
			m_fr[12 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR13:
			m_fr[13 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR14:
			m_fr[14 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_FR15:
			m_fr[15 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF0:
			m_xf[0 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF1:
			m_xf[1 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF2:
			m_xf[2 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF3:
			m_xf[3 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF4:
			m_xf[4 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF5:
			m_xf[5 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF6:
			m_xf[6 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF7:
			m_xf[7 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF8:
			m_xf[8 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF9:
			m_xf[9 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF10:
			m_xf[10 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF11:
			m_xf[11 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF12:
			m_xf[12 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF13:
			m_xf[13 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF14:
			m_xf[14 ^ fpu_xor] = m_debugger_temp;
			break;

		case SH4_XF15:
			m_xf[15 ^ fpu_xor] = m_debugger_temp;
			break;
	}
}

void state_export(const device_state_entry &entry)
{
	switch (entry.index())
	{
		case STATE_GENPC:
			m_debugger_temp = (m_delay) ? (m_delay & AM) : (m_pc & AM);
			break;
	}
}

void state_string_export(const device_state_entry &entry, astring &string)
{
#ifdef LSB_FIRST
	UINT8 fpu_xor = m_fpu_pr;
#else
	UINT8 fpu_xor = 0;
#endif

	switch (entry.index())
	{
		case STATE_GENFLAGS:
			string.printf("%s%s%s%s%c%c%d%c%c",
					m_sr & MD ? "MD ":"   ",
					m_sr & sRB ? "RB ":"   ",
					m_sr & BL ? "BL ":"   ",
					m_sr & FD ? "FD ":"   ",
					m_sr & M ? 'M':'.',
					m_sr & Q ? 'Q':'.',
					(m_sr & I) >> 4,
					m_sr & S ? 'S':'.',
					m_sr & T ? 'T':'.');
			break;

		case SH4_FR0:
			string.printf("%08X %f", m_fr[0 ^ fpu_xor], (double)FP_RFS(0 ^ fpu_xor));
			break;

		case SH4_FR1:
			string.printf("%08X %f", m_fr[1 ^ fpu_xor], (double)FP_RFS(1 ^ fpu_xor));
			break;

		case SH4_FR2:
			string.printf("%08X %f", m_fr[2 ^ fpu_xor], (double)FP_RFS(2 ^ fpu_xor));
			break;

		case SH4_FR3:
			string.printf("%08X %f", m_fr[3 ^ fpu_xor], (double)FP_RFS(3 ^ fpu_xor));
			break;

		case SH4_FR4:
			string.printf("%08X %f", m_fr[4 ^ fpu_xor], (double)FP_RFS(4 ^ fpu_xor));
			break;

		case SH4_FR5:
			string.printf("%08X %f", m_fr[5 ^ fpu_xor], (double)FP_RFS(5 ^ fpu_xor));
			break;

		case SH4_FR6:
			string.printf("%08X %f", m_fr[6 ^ fpu_xor], (double)FP_RFS(6 ^ fpu_xor));
			break;

		case SH4_FR7:
			string.printf("%08X %f", m_fr[7 ^ fpu_xor], (double)FP_RFS(7 ^ fpu_xor));
			break;

		case SH4_FR8:
			string.printf("%08X %f", m_fr[8 ^ fpu_xor], (double)FP_RFS(8 ^ fpu_xor));
			break;

		case SH4_FR9:
			string.printf("%08X %f", m_fr[9 ^ fpu_xor], (double)FP_RFS(9 ^ fpu_xor));
			break;

		case SH4_FR10:
			string.printf("%08X %f", m_fr[10 ^ fpu_xor], (double)FP_RFS(10 ^ fpu_xor));
			break;

		case SH4_FR11:
			string.printf("%08X %f", m_fr[11 ^ fpu_xor], (double)FP_RFS(11 ^ fpu_xor));
			break;

		case SH4_FR12:
			string.printf("%08X %f", m_fr[12 ^ fpu_xor], (double)FP_RFS(12 ^ fpu_xor));
			break;

		case SH4_FR13:
			string.printf("%08X %f", m_fr[13 ^ fpu_xor], (double)FP_RFS(13 ^ fpu_xor));
			break;

		case SH4_FR14:
			string.printf("%08X %f", m_fr[14 ^ fpu_xor], (double)FP_RFS(14 ^ fpu_xor));
			break;

		case SH4_FR15:
			string.printf("%08X %f", m_fr[15 ^ fpu_xor], (double)FP_RFS(15 ^ fpu_xor));
			break;

		case SH4_XF0:
			string.printf("%08X %f", m_xf[0 ^ fpu_xor], (double)FP_XFS(0 ^ fpu_xor));
			break;

		case SH4_XF1:
			string.printf("%08X %f", m_xf[1 ^ fpu_xor], (double)FP_XFS(1 ^ fpu_xor));
			break;

		case SH4_XF2:
			string.printf("%08X %f", m_xf[2 ^ fpu_xor], (double)FP_XFS(2 ^ fpu_xor));
			break;

		case SH4_XF3:
			string.printf("%08X %f", m_xf[3 ^ fpu_xor], (double)FP_XFS(3 ^ fpu_xor));
			break;

		case SH4_XF4:
			string.printf("%08X %f", m_xf[4 ^ fpu_xor], (double)FP_XFS(4 ^ fpu_xor));
			break;

		case SH4_XF5:
			string.printf("%08X %f", m_xf[5 ^ fpu_xor], (double)FP_XFS(5 ^ fpu_xor));
			break;

		case SH4_XF6:
			string.printf("%08X %f", m_xf[6 ^ fpu_xor], (double)FP_XFS(6 ^ fpu_xor));
			break;

		case SH4_XF7:
			string.printf("%08X %f", m_xf[7 ^ fpu_xor], (double)FP_XFS(7 ^ fpu_xor));
			break;

		case SH4_XF8:
			string.printf("%08X %f", m_xf[8 ^ fpu_xor], (double)FP_XFS(8 ^ fpu_xor));
			break;

		case SH4_XF9:
			string.printf("%08X %f", m_xf[9 ^ fpu_xor], (double)FP_XFS(9 ^ fpu_xor));
			break;

		case SH4_XF10:
			string.printf("%08X %f", m_xf[10 ^ fpu_xor], (double)FP_XFS(10 ^ fpu_xor));
			break;

		case SH4_XF11:
			string.printf("%08X %f", m_xf[11 ^ fpu_xor], (double)FP_XFS(11 ^ fpu_xor));
			break;

		case SH4_XF12:
			string.printf("%08X %f", m_xf[12 ^ fpu_xor], (double)FP_XFS(12 ^ fpu_xor));
			break;

		case SH4_XF13:
			string.printf("%08X %f", m_xf[13 ^ fpu_xor], (double)FP_XFS(13 ^ fpu_xor));
			break;

		case SH4_XF14:
			string.printf("%08X %f", m_xf[14 ^ fpu_xor], (double)FP_XFS(14 ^ fpu_xor));
			break;

		case SH4_XF15:
			string.printf("%08X %f", m_xf[15 ^ fpu_xor], (double)FP_XFS(15 ^ fpu_xor));
			break;

	}
}


void sh4_set_ftcsr_callback(sh4_ftcsr_callback callback)
{
	m_ftcsr_read_callback = callback;
}
// unnecessary -dink
#endif
