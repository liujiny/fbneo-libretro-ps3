// FinalBurn Neo Cave-1000 System driver module
// Based on MAME driver by David Haywood, Luca Elia, MetalliC

#include "tiles_generic.h"
#include "sh4_intf.h"
#include "sh3comn.h"
#include "epic12.h"
#include "serflash.h"
#include "rtc9701.h"
#include "ymz770.h"
#include "burn_endian.h"
#ifdef __PS3__
#include "ps3_memory_pool.h"
#include "ps3_benchmark.h"
#include "cv1k_fps_stats.h"
#endif

#ifdef SH3_STATIC_REC
extern "C" {
	extern uint8_t *g_main_ram;
	extern uint8_t *g_main_rom;
	extern uint8_t *g_cache_ram;
	extern uint32_t g_main_ram_mask;
	extern void sh3_init_dispatch_table(void);
	extern int g_sh3_static_rec_enabled;
	extern uint32_t g_inputs[4];
	extern uint8_t  g_dips[4];
}
#endif

#define SH3_CLOCK (12800000 * 8)

static UINT8 *AllMem;
static UINT8 *AllRam;
static UINT8 *RamEnd;
static UINT8 *MemEnd;

static UINT8 *DrvMainROM;
static UINT8 *DrvFlashROM;
static UINT8 *DrvSoundROM;

static UINT8 *DrvMainRAM;
static UINT8 *DrvCacheRAM;
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
static bool   cv1k_fastmem_active = false;
static UINT8 *cv1k_fm_ram = NULL;
static UINT8 *cv1k_fm_rom = NULL;
static UINT32 cv1k_fm_ram_len = 0;
#endif
#ifdef __PS3__
static char Cv1kFlashPathDynamic[128];
static const char Cv1kFlashPathPrimary[] = "/dev_hdd0/tmp/fbneo-cv1k-flash.bin";
static const char Cv1kFlashPathFallback[] = "/dev_hdd0/game/FBNE00005/USRDIR/fbneo-cv1k-flash.bin";
static const char *Cv1kFlashPath = Cv1kFlashPathPrimary;
#endif
static UINT8 DrvRecalc;

static INT32 nExtraCycles[1];

static UINT8 DrvJoy1[8];
static UINT8 DrvJoy2[8];
static UINT8 DrvJoy3[8];
static UINT8 DrvJoy4[8];
static UINT8 DrvDips[4];
static UINT8 DrvInputs[5];
static UINT8 DrvReset;
static HoldCoin<2> hold_coin;

static INT32 is_type_d;

// cpu speed changing
static INT32 DriverClock; // selected cpu clockrate
static INT32 nPrevBurnCPUSpeedAdjust;
static UINT8 nPrevCPUTenth;
static INT32 speedhack_burn; // 10ms @ cpu clock, calculated in DrvFrame

static struct BurnInputInfo Cv1kInputList[] = {
	{"P1 Coin",			BIT_DIGITAL,	DrvJoy1 + 2,	"p1 coin"	},
	{"P1 Start",		BIT_DIGITAL,	DrvJoy1 + 4,	"p1 start"	},
	{"P1 Up",			BIT_DIGITAL,	DrvJoy2 + 0,	"p1 up"		},
	{"P1 Down",			BIT_DIGITAL,	DrvJoy2 + 1,	"p1 down"	},
	{"P1 Left",			BIT_DIGITAL,	DrvJoy2 + 2,	"p1 left"	},
	{"P1 Right",		BIT_DIGITAL,	DrvJoy2 + 3,	"p1 right"	},
	{"P1 Button 1",		BIT_DIGITAL,	DrvJoy2 + 4,	"p1 fire 1"	},
	{"P1 Button 2",		BIT_DIGITAL,	DrvJoy2 + 5,	"p1 fire 2"	},
	{"P1 Button 3",		BIT_DIGITAL,	DrvJoy2 + 6,	"p1 fire 3"	},
	{"P1 Button 4",		BIT_DIGITAL,	DrvJoy2 + 7,	"p1 fire 4"	},

	{"P2 Coin",			BIT_DIGITAL,	DrvJoy1 + 3,	"p2 coin"	},
	{"P2 Start",		BIT_DIGITAL,	DrvJoy1 + 5,	"p2 start"	},
	{"P2 Up",			BIT_DIGITAL,	DrvJoy4 + 0,	"p2 up"		},
	{"P2 Down",			BIT_DIGITAL,	DrvJoy4 + 1,	"p2 down"	},
	{"P2 Left",			BIT_DIGITAL,	DrvJoy4 + 2,	"p2 left"	},
	{"P2 Right",		BIT_DIGITAL,	DrvJoy4 + 3,	"p2 right"	},
	{"P2 Button 1",		BIT_DIGITAL,	DrvJoy4 + 4,	"p2 fire 1"	},
	{"P2 Button 2",		BIT_DIGITAL,	DrvJoy4 + 5,	"p2 fire 2"	},
	{"P2 Button 3",		BIT_DIGITAL,	DrvJoy4 + 6,	"p2 fire 3"	},
	{"P2 Button 4",		BIT_DIGITAL,	DrvJoy4 + 7,	"p2 fire 4"	},

	{"Reset",			BIT_DIGITAL,	&DrvReset,		"reset"		},
	{"Service",			BIT_DIGITAL,	DrvJoy1 + 0,	"service"	},
	{"S3 Test (Jamma)",	BIT_DIGITAL,	DrvJoy1 + 1,	"service2"	},
	{"S3 Test",			BIT_DIGITAL,	DrvJoy3 + 1,	"diag"		},
	{"Dip A",			BIT_DIPSWITCH,	DrvDips + 0,	"dip"		},
	{"Dip B",			BIT_DIPSWITCH,	DrvDips + 1,	"dip"		},
	{"Dip C",			BIT_DIPSWITCH,	DrvDips + 2,	"dip"		},
	{"Dip D",			BIT_DIPSWITCH,	DrvDips + 3,	"dip"		},
};

STDINPUTINFO(Cv1k)

static struct BurnDIPInfo DefaultDIPList[]=
{
	{0   , 0xfe, 0   ,    2, "Thread Blitter"	},
	{0x01, 0x01, 0x01, 0x00, "Off"				},
	{0x01, 0x01, 0x01, 0x01, "On"				},

	{0   , 0xfe, 0   ,    2, "Speed Hacks"		},
	{0x01, 0x01, 0x02, 0x00, "Off"				},
	{0x01, 0x01, 0x02, 0x02, "On"				},

	{0   , 0xfe, 0   ,    2, "Thread Sync"		},
	{0x01, 0x01, 0x04, 0x00, "Before Exec"		},
	{0x01, 0x01, 0x04, 0x04, "Before Draw"		},

	{0   , 0xfe, 0   ,    2, "Blitter Timing"	},
	{0x02, 0x01, 0x20, 0x00, "Accurate (Buffis)"},
	{0x02, 0x01, 0x20, 0x20, "Antiquity"		},

	{0   , 0xfe, 0   ,    2, "Clip Margin (test)"},
	{0x02, 0x01, 0x40, 0x40, "0  (off)"			},
	{0x02, 0x01, 0x40, 0x00, "32 (on)"			},

	{0   , 0xfe, 0   ,    2, "Busy Sleep (test)"},
	{0x02, 0x01, 0x80, 0x80, "Off"				},
	{0x02, 0x01, 0x80, 0x00, "On"				},

	{0   , 0xfe, 0   , 0x20, "Blitter Delay"	},
	{0x02, 0x01, 0x1f, 0x00, "Off"				},
	{0x02, 0x01, 0x1f, 0x01, "50"				},
	{0x02, 0x01, 0x1f, 0x02, "51"				},
	{0x02, 0x01, 0x1f, 0x03, "52"				},
	{0x02, 0x01, 0x1f, 0x04, "53"				},
	{0x02, 0x01, 0x1f, 0x05, "54"				},
	{0x02, 0x01, 0x1f, 0x06, "55"				},
	{0x02, 0x01, 0x1f, 0x07, "56"				},
	{0x02, 0x01, 0x1f, 0x08, "57"				},
	{0x02, 0x01, 0x1f, 0x09, "58"				},
	{0x02, 0x01, 0x1f, 0x0a, "59"				},
	{0x02, 0x01, 0x1f, 0x0b, "60"				},
	{0x02, 0x01, 0x1f, 0x0c, "61"				},
	{0x02, 0x01, 0x1f, 0x0d, "62"				},
	{0x02, 0x01, 0x1f, 0x0e, "63"				},
	{0x02, 0x01, 0x1f, 0x0f, "64"				},
	{0x02, 0x01, 0x1f, 0x10, "65"				},
	{0x02, 0x01, 0x1f, 0x11, "66"				},
	{0x02, 0x01, 0x1f, 0x12, "67"				},
	{0x02, 0x01, 0x1f, 0x13, "68"				},
	{0x02, 0x01, 0x1f, 0x14, "69"				},
	{0x02, 0x01, 0x1f, 0x15, "70"				},
	{0x02, 0x01, 0x1f, 0x16, "71"				},
	{0x02, 0x01, 0x1f, 0x17, "72"				},
	{0x02, 0x01, 0x1f, 0x18, "73"				},
	{0x02, 0x01, 0x1f, 0x19, "74"				},
	{0x02, 0x01, 0x1f, 0x1a, "75"				},
	{0x02, 0x01, 0x1f, 0x1b, "76"				},
	{0x02, 0x01, 0x1f, 0x1c, "77"				},
	{0x02, 0x01, 0x1f, 0x1d, "78"				},
	{0x02, 0x01, 0x1f, 0x1e, "79"				},
	{0x02, 0x01, 0x1f, 0x1f, "80"				},

	{0   , 0xfe, 0   ,   10, "el_rika's CPU Rate tenth-percent adjust"},
	{0x03, 0x01, 0x0f, 0x00, ".0"				},
	{0x03, 0x01, 0x0f, 0x01, ".1"				},
	{0x03, 0x01, 0x0f, 0x02, ".2"				},
	{0x03, 0x01, 0x0f, 0x03, ".3"				},
	{0x03, 0x01, 0x0f, 0x04, ".4"				},
	{0x03, 0x01, 0x0f, 0x05, ".5"				},
	{0x03, 0x01, 0x0f, 0x06, ".6"				},
	{0x03, 0x01, 0x0f, 0x07, ".7"				},
	{0x03, 0x01, 0x0f, 0x08, ".8"				},
	{0x03, 0x01, 0x0f, 0x09, ".9"				},
};

static struct BurnDIPInfo Cv1kDIPList[]=
{
	DIP_OFFSET(0x18)
	{0x00, 0xff, 0xff, 0x00, NULL				},
	{0x01, 0xff, 0xff, 0x07, NULL				},
	{0x02, 0xff, 0xff, 0x00, NULL				},
	{0x03, 0xff, 0xff, 0x00, NULL				},

	{0   , 0xfe, 0   ,    2, "S2:1"				},
	{0x00, 0x01, 0x01, 0x00, "Off"				},
	{0x00, 0x01, 0x01, 0x01, "On"				},

	{0   , 0xfe, 0   ,    2, "S2:2"				},
	{0x00, 0x01, 0x02, 0x00, "Off"				},
	{0x00, 0x01, 0x02, 0x02, "On"				},

	{0   , 0xfe, 0   ,    2, "S2:3"				},
	{0x00, 0x01, 0x04, 0x00, "Off"				},
	{0x00, 0x01, 0x04, 0x04, "On"				},

	{0   , 0xfe, 0   ,    2, "S2:4"				},
	{0x00, 0x01, 0x08, 0x00, "Off"				},
	{0x00, 0x01, 0x08, 0x08, "On"				},
};

static struct BurnDIPInfo Cv1ksDIPList[]=
{
	DIP_OFFSET(0x18)
	{0x00, 0xff, 0xff, 0x00, NULL				},
	{0x01, 0xff, 0xff, 0x07, NULL				},
	{0x02, 0xff, 0xff, 0x00, NULL				},
	{0x03, 0xff, 0xff, 0x00, NULL				},

	{0   , 0xfe, 0   ,    2, "Service Mode"		},
	{0x00, 0x01, 0x01, 0x00, "Off"				},
	{0x00, 0x01, 0x01, 0x01, "On"				},

	{0   , 0xfe, 0   ,    2, "Special Mode"		},
	{0x00, 0x01, 0x02, 0x00, "Off"				},
	{0x00, 0x01, 0x02, 0x02, "On"				},
};

STDDIPINFOEXT(Cv1k, Cv1k, Default)
STDDIPINFOEXT(Cv1ks, Cv1ks, Default)

static INT32 Cv1kBootDIPInfo(struct BurnDIPInfo* pdi, UINT32 i)
{
	const unsigned base = sizeof(Cv1kDIPList) / sizeof(Cv1kDIPList[0]) + sizeof(DefaultDIPList) / sizeof(DefaultDIPList[0]);
	static const BurnDIPInfo boot[] = {
		{0, 0xfe, 0, 2, "Skip Startup RAM Test (restart)"},
		{0x03, 0x01, 0x40, 0x00, "On"},
		{0x03, 0x01, 0x40, 0x40, "Off"}
	};
	if (i >= base) {
		if (i - base >= sizeof(boot) / sizeof(boot[0])) return 1;
		if (pdi) *pdi = boot[i - base];
		return 0;
	}
	return Cv1kDIPInfo(pdi, i);
}

#ifdef __PS3__
/* Distinct read addresses seen through the driver handler, with the last value
 * and a hit count. Used to compare interpreter vs DRC polling behaviour. */
struct Ps3DbgRead { UINT32 addr, value, count; };
static Ps3DbgRead ps3_dbg_read_table[24];
static unsigned ps3_dbg_read_entries;
void ps3_cv1k_note_read(UINT32 addr, UINT32 value)
{
 unsigned i;
 for (i = 0; i < ps3_dbg_read_entries; i++)
  if (ps3_dbg_read_table[i].addr == addr) {
   ++ps3_dbg_read_table[i].count;
   ps3_dbg_read_table[i].value = value;
   return;
  }
 if (ps3_dbg_read_entries < 24) {
  ps3_dbg_read_table[ps3_dbg_read_entries].addr = addr;
  ps3_dbg_read_table[ps3_dbg_read_entries].value = value;
  ps3_dbg_read_table[ps3_dbg_read_entries].count = 1;
  ++ps3_dbg_read_entries;
 }
}
void ps3_cv1k_log_reads(unsigned frame)
{
 unsigned i;
 ps3_mem_diag_print("reads f=%u distinct=%u", frame, ps3_dbg_read_entries);
 for (i = 0; i < ps3_dbg_read_entries && i < 12; i++)
  ps3_mem_diag_print("  rd %08x val=%08x n=%u", ps3_dbg_read_table[i].addr,
   ps3_dbg_read_table[i].value, ps3_dbg_read_table[i].count);
}
#endif

#ifdef __PS3__
/* Per-frame CPU work: cycles the SH3 actually consumed versus the budget, plus
 * the dispatcher rate. A stuck wait loop shows up as a huge dispatch count with
 * the cycle budget still being spent normally. */
unsigned ps3_dbg_drv_cycles, ps3_dbg_drv_dispatches, ps3_dbg_drv_frames;
void ps3_cv1k_log_cycles(unsigned frame, INT32 cycles_done, INT32 cycles_total)
{
 static unsigned last_disp;
#ifdef SH3_PPC_DRC
 unsigned d = sh3_dbg_dispatches;
#else
 unsigned d = 0;
#endif
 ps3_mem_diag_print("cyc f=%u done=%d total=%d disp=%u(+%u)",
  frame, (int)cycles_done, (int)cycles_total, d, d - last_disp);
 last_disp = d;
}
#endif

#ifdef __PS3__
unsigned ps3_dbg_blit_writes = 0;
unsigned ps3_dbg_iow_writes = 0;
void ps3_cv1k_log_blit(unsigned frame)
{
 static unsigned last;
 ps3_mem_diag_print("blit f=%u writes=%u(+%u)", frame, ps3_dbg_blit_writes,
  ps3_dbg_blit_writes - last);
 last = ps3_dbg_blit_writes;
}
#endif

static void __fastcall main_write_long(UINT32 offset, UINT32 data)
{
	if ((offset & 0xffffff80) == 0x18000000) { // 0x18000000 - 0x18000057
#ifdef __PS3__
		++ps3_dbg_blit_writes;
#endif
		epic12_blitter_write(offset & 0xff, data);
		return;
	}

	if (offset > 0x03fffff) bprintf(0, _T("mwl %x  %x\n"), offset, data);
}
static void __fastcall main_write_word(UINT32 offset, UINT16 data)
{
	if (offset > 0x03fffff) bprintf(0, _T("mww %x  %x\n"), offset, data);
}
static void __fastcall main_write_byte(UINT32 offset, UINT8 data)
{
	if ((offset & 0xffffff80) == 0x18000000) {
		epic12_blitter_write(offset & 0xff, data);
		return;
	}

	switch (offset) {
		case 0x10000000: serflash_data_write(data); return;
		case 0x10000001: serflash_cmd_write(data); return;
		case 0x10000002: serflash_addr_write(data); return;

		case 0x10400000: case 0x10400001: case 0x10400002: case 0x10400003:
		case 0x10400004: case 0x10400005: case 0x10400006: case 0x10400007:
			ymz770_write(offset & 7, data);
			return;


		case 0x10c00001: {
			rtc9701_write_bit(data & 1);
			rtc9701_set_clock_line((data & 2) >> 1);
			rtc9701_set_cs_line((~data & 4) >> 2);
			return;
		}
		case 0x10c00002: /* ?? */ return;
		case 0x10c00003: serflash_enab_write(data); return;
	}

	if (offset > 0x03fffff) bprintf(0, _T("mwb %x  %x\n"), offset, data);
}

static UINT32 __fastcall main_read_long(UINT32 offset)
{
	if ((offset & 0xffffff80) == 0x18000000) {
#ifdef __PS3__
		{
			const UINT32 v = epic12_blitter_read(offset & 0xff);
			ps3_cv1k_note_read(offset, v);
			return v;
		}
#else
		return epic12_blitter_read(offset & 0xff);
#endif
	}

	//bprintf(0, _T("mrl %x\n"), offset);

	return 0;
}
static UINT16 __fastcall main_read_word(UINT32 offset)
{
	if ((offset & 0xffffff80) == 0x18000000) {
		return epic12_blitter_read(offset & 0xff);
	}

	bprintf(0, _T("mrw %x\n"), offset);

	return 0;
}
static UINT8 __fastcall main_read_byte(UINT32 offset)
{
	if ((offset & 0xffffff80) == 0x18000000) {
		return epic12_blitter_read(offset & 0xff);
	}

	switch (offset) {
		case 0x10000000: return serflash_io_read();
		case 0x10000001: case 0x10000002: case 0x10000003:
		case 0x10000004: case 0x10000005: case 0x10000006:
		case 0x10000007: return 0xff;

		case 0x10c00001: return (rtc9701_read_bit() & 1) | 0xfe;
	}

	bprintf(0, _T("mrb %x\n"), offset);

	return 0;
}

static UINT32 __fastcall main_read_port(UINT32 offset)
{
	//bprintf(0, _T("before_mrp %x\n"), offset);
	switch (offset & ~7) {
		case SH3_PORT_C: return DrvInputs[0];
		case SH3_PORT_D: return DrvInputs[1];
		case SH3_PORT_E: return 0xdf | 0x20; // flash ready
		case SH3_PORT_F: return DrvInputs[2];
		case SH3_PORT_L: return DrvInputs[3];
		case SH3_PORT_J: return 0xff; // blitter(?)
	}

	bprintf(0, _T("mrp %x\n"), offset);
	return 0;
}
static void __fastcall main_write_port(UINT32 offset, UINT32 data)
{
	switch (offset & ~7) {
		case SH3_PORT_E: return; // "not, sure"
		case SH3_PORT_J: return; // blitter(?)
	}

	bprintf(0, _T("mwp %x, %x\n"), offset, data);
}

// hacky speedhack handler
static UINT32 hacky_idle_ram;
static UINT32 hacky_idle_pc;

static UINT32 __fastcall speedhack_read_long(UINT32 offset)
{
	if ( offset == hacky_idle_ram ) {
		UINT32 pc = Sh3GetPC(-1);
		if (pc >= hacky_idle_pc && pc <= hacky_idle_pc + 10) {
			INT32 rem = Sh3GetRemainingCycles();
			Sh3BurnCycles(rem > 0 ? rem : speedhack_burn);
		}
	}
	UINT32 V = *((UINT32 *)(DrvMainRAM + (offset & 0xfffffc)));
#ifdef LSB_FIRST
	V = (V << 16) | (V >> 16);
#endif
	return V;
}

static UINT16 __fastcall speedhack_read_word(UINT32 offset)
{
#if 0
	UINT32 pc = Sh3GetPC(-1);
	if ( offset == hacky_idle_ram && (pc >= hacky_idle_pc && pc <= hacky_idle_pc + 10)) {
		INT32 rem = Sh3GetRemainingCycles();
		Sh3BurnCycles(rem > 0 ? rem : speedhack_burn);
	}
#endif
	return *((UINT16 *)(DrvMainRAM + (offset & 0xfffffe)));
}

static UINT8 __fastcall speedhack_read_byte(UINT32 offset)
{
#if 0
	UINT32 pc = Sh3GetPC(-1);
	if ( offset == hacky_idle_ram && (pc >= hacky_idle_pc && pc <= hacky_idle_pc + 10)) {
		INT32 rem = Sh3GetRemainingCycles();
		Sh3BurnCycles(rem > 0 ? rem : speedhack_burn);
	}
#endif
	offset &= 0xffffff;
#ifdef LSB_FIRST
	offset ^= 1;
#endif
	return DrvMainRAM[offset];
}

static void speedhack_set(UINT32 ram, UINT32 pc)
{
	hacky_idle_ram = ram;
	hacky_idle_pc = pc;

	Sh3MapHandler(1, 0xc000000, 0xc00ffff, MAP_READ);
	Sh3SetReadByteHandler (1, speedhack_read_byte);
	Sh3SetReadWordHandler (1, speedhack_read_word);
	Sh3SetReadLongHandler (1, speedhack_read_long);

#if defined(__PS3__) || defined(_XBOX) || defined(SH3_PPC_DRC_TEST)
	/* Tell the DRC about the one RAM page whose read handler is side-effect
	 * free except for the watched longword, and about the idle loop it may
	 * fast-forward. */
	Sh3SetDrcReadMirror(DrvMainRAM, 0x0c000000, hacky_idle_ram, 1);
	Sh3SetDrcIdleWatch(&hacky_idle_ram, &hacky_idle_pc);
#endif
}

#include "cv1k_fastboot.h"

static INT32 DrvDoReset()
{
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
	epic12_drain_worker();
#endif
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	if (cv1k_fastmem_active) {
		memset(DrvMainRAM, 0, cv1k_fm_ram_len);
		memset(DrvCacheRAM, 0, 0x0004000);
	} else
#endif
	memset (AllRam, 0, RamEnd - AllRam);

	Sh3Open(0);
	Sh3Reset();
	Sh3Close();
	cv1k_boot_prepare();

	epic12_reset();
	serflash_reset();
	rtc9701_reset();
	ymz770_reset();

	nExtraCycles[0] = 0;

	nPrevBurnCPUSpeedAdjust = -1;
	nPrevCPUTenth = 0xff;

	hold_coin.reset();

	HiscoreReset();

#ifdef SH3_STATIC_REC
	if (g_sh3_static_rec_enabled && BurnDrvGetTextA(DRV_NAME)) {
		if (strcmp(BurnDrvGetTextA(DRV_NAME), "ddpdfk") == 0) {
			if (cv1k_fastboot_preload_ram()) {
				bprintf(0, _T("[FASTBOOT] Fastboot RAM preload completed successfully!\n"));
#ifdef __PS3__
				ps3_mem_diag_print("[FASTBOOT] Fastboot RAM preload completed successfully!\n");
#endif
			}
		} else if (strcmp(BurnDrvGetTextA(DRV_NAME), "mmpork") == 0) {
			if (cv1k_fastboot_preload_ram_mmpork()) {
				bprintf(0, _T("[FASTBOOT] mmpork Fastboot RAM preload completed successfully!\n"));
#ifdef __PS3__
				ps3_mem_diag_print("[FASTBOOT] mmpork Fastboot RAM preload completed successfully!\n");
#endif
			} else {
				bprintf(0, _T("[BOOT] mmpork clean boot from 0x00000000 (RAM test bypass enabled via cv1k_boot_step)\n"));
#ifdef __PS3__
				ps3_mem_diag_print("[BOOT] mmpork clean boot from 0x00000000 (RAM test bypass enabled via cv1k_boot_step)\n");
#endif
			}
		} else if (strcmp(BurnDrvGetTextA(DRV_NAME), "ibara") == 0 || strcmp(BurnDrvGetTextA(DRV_NAME), "ibarao") == 0) {
			if (cv1k_fastboot_preload_ram_ibara()) {
				bprintf(0, _T("[FASTBOOT] ibara Fastboot RAM preload completed successfully!\n"));
#ifdef __PS3__
				ps3_mem_diag_print("[FASTBOOT] ibara Fastboot RAM preload completed successfully!\n");
#endif
			} else {
				bprintf(0, _T("[BOOT] ibara clean boot from 0x00000000 (ibara_ram_init.bin not found)\n"));
#ifdef __PS3__
				ps3_mem_diag_print("[BOOT] ibara clean boot from 0x00000000 (ibara_ram_init.bin not found)\n");
#endif
			}
		}
	}
#endif

	return 0;
}

static INT32 MemIndex()
{
	UINT8 *Next; Next = AllMem;

#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	if (cv1k_fastmem_active) {
		DrvMainROM = cv1k_fm_rom;
	} else
#endif
	{ DrvMainROM		= Next; Next += 0x0400100; } // +0x100 overdump crud
#ifdef __PS3__
	DrvFlashROM		= NULL;
#else
	DrvFlashROM		= Next; Next += 0x8400000;
#endif
	DrvSoundROM		= Next; Next += 0x0800100; // +0x100 overdump crud

	AllRam			= Next;

#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	if (cv1k_fastmem_active) {
		DrvMainRAM = cv1k_fm_ram;
	} else
#endif
	if (is_type_d) {
		DrvMainRAM		= Next; Next += 0x1000000;
	} else {
		DrvMainRAM		= Next; Next +=  0x800000;
	}
	DrvCacheRAM		= Next; Next += 0x0004000;

	RamEnd			= Next;

	MemEnd			= Next;

	return 0;
}

static INT32 DrvLoadRoms()
{
	struct BurnRomInfo ri;
	BurnDrvGetRomInfo(&ri, 0);

	if (BurnLoadRom(DrvMainROM,  0, 1)) return 1;
	if (ri.nLen == 0x200000) memcpy (DrvMainROM + 0x200000, DrvMainROM, 0x200000);
	//if (ri.nLen >= 0x400000) type_d = 1;
#ifndef LSB_FIRST
	// Program dumps store each instruction low byte first; SH3 fetches native
	// 16-bit words. Convert once for PowerPC instead of executing swapped opcodes.
	BurnByteswap(DrvMainROM, 0x400000);
#endif

#ifdef __PS3__
	bool need_extract = true;
	snprintf(Cv1kFlashPathDynamic, sizeof(Cv1kFlashPathDynamic), "/dev_hdd0/tmp/fbneo-cv1k-%s-flash.bin", BurnDrvGetTextA(DRV_NAME));
	FILE *fp_check = fopen(Cv1kFlashPathDynamic, "rb");
	if (fp_check) {
		fseek(fp_check, 0, SEEK_END);
		if (ftell(fp_check) == 0x8400000) {
			need_extract = false;
			Cv1kFlashPath = Cv1kFlashPathDynamic;
		}
		fclose(fp_check);
	}
	if (need_extract && strcmp(BurnDrvGetTextA(DRV_NAME), "ddpdfk") == 0) {
		fp_check = fopen(Cv1kFlashPathPrimary, "rb");
		if (fp_check) {
			fseek(fp_check, 0, SEEK_END);
			if (ftell(fp_check) == 0x8400000) {
				need_extract = false;
				Cv1kFlashPath = Cv1kFlashPathPrimary;
			}
			fclose(fp_check);
		}
		if (need_extract) {
			fp_check = fopen(Cv1kFlashPathFallback, "rb");
			if (fp_check) {
				fseek(fp_check, 0, SEEK_END);
				if (ftell(fp_check) == 0x8400000) {
					need_extract = false;
					Cv1kFlashPath = Cv1kFlashPathFallback;
				}
				fclose(fp_check);
			}
		}
	}

	if (need_extract) {
		Cv1kFlashPath = Cv1kFlashPathDynamic;
		ps3_mem_diag_print("[CV1K] extracting flash to %s...\n", Cv1kFlashPath);
		const char mode[] = {'w','b',0};
		FILE *fp = fopen(Cv1kFlashPath, mode);
		UINT8 *chunk = (UINT8*)BurnMalloc(0x10000);
		if (!fp || !chunk || !BurnExtLoadRomChunk) {
			if (fp) fclose(fp);
			if (chunk) BurnFree(chunk);
			return 1;
		}
		for (UINT32 offset = 0; offset < 0x8400000; offset += 0x10000) {
			INT32 wrote = 0;
			if (BurnExtLoadRomChunk(chunk, &wrote, 1, offset, 0x10000) || wrote != 0x10000) {
				fclose(fp);
				BurnFree(chunk);
				return 1;
			}
			if (fwrite(chunk, 1, 0x10000, fp) != 0x10000) {
				fclose(fp);
				BurnFree(chunk);
				return 1;
			}
		}
		fclose(fp);
		BurnFree(chunk);
		ps3_mem_diag_print("[CV1K] flash extraction complete\n");
	}
#else
	if (BurnLoadRom(DrvFlashROM, 1, 1)) return 1;
#endif

	if (BurnLoadRom(DrvSoundROM + 0x000000, 2, 1)) return 1;
	if (BurnLoadRom(DrvSoundROM + 0x400000, 3, 1)) return 1;
	BurnByteswap(DrvSoundROM, 0x800000);

	return 0;
}

struct speedy_s {
	char set[16][16];
	UINT32 pc;
	UINT32 ram;
};

static speedy_s gamelist[] = {
	{ {"mushisam", "mushisamb", "\0", }, 				0xc04a2aa, 0xc0024d8 },
	{ {"matsuri15", "\0", },			 				0xc04a2aa, 0xc0024d8 },
	{ {"ibara", "ibarao", "mushisama", "\0", }, 		0xc04a0aa, 0xc0022f0 },
	{ {"espgal2", "espgal2a", "espgal2b", "\0", }, 		0xc05177a, 0xc002310 },
	{ {"mushitam", "mushitama", "\0", }, 				0xc04a0da, 0xc0022f0 },
	{ {"ibarablk", "ibarablka", "\0", }, 				0xc05176a, 0xc002310 },
	{ {"futari15", "futari15a", "futari10", "\0", }, 	0xc05176a, 0xc002310 },
	{ {"futaribl", "futariblj", "mmpork", "\0", }, 		0xc05176a, 0xc002310 },
	{ {"pinkswts", "pinkswtsa", "pinkswtsb",
	   "pinkswtsx", "pinkswtssc", "\0", }, 				0xc05176a, 0xc002310 },
	{ {"deathsml", "\0", }, 							0xc0519a2, 0xc002310 },
	{ {"dsmbl", "ddpdfk", "ddpdfk10", "dfkbl",
	   "akatana", "ddpsdoj", "sdojak", "\0", },			0xc1d1346, 0xc002310 },
	{ {"\0", }, 0, 0 },
};

static void init_speedhack()
{
	UINT32 hack_ram = 0;
	UINT32 hack_pc = 0;

	for (INT32 i = 0; gamelist[i].pc != 0; i++) {
		for (INT32 setnum = 0; gamelist[i].set[setnum][0] != '\0'; setnum++) {
			if (!strcmp(BurnDrvGetTextA(DRV_NAME), gamelist[i].set[setnum])) {
				bprintf(0, _T("*** found speedhack for %S\n"),gamelist[i].set[setnum]);
				hack_ram = gamelist[i].ram;
				hack_pc = gamelist[i].pc;
				break;
			}
		}
	}

	if (hack_ram && hack_pc) {
		bprintf(0, _T("hack_ram: %x  hack_pc: %x\n"), hack_ram, hack_pc);
	} else {
		bprintf(0, _T("*** UHOH!  Speedhack not found!  ***\n"));
	}

	speedhack_set(hack_ram, hack_pc);
}

static INT32 DrvInit()
{
	struct BurnRomInfo ri;
	BurnDrvGetRomInfo(&ri, 0);
	is_type_d = (ri.nLen >= 0x400000) ? 1 : 0;

#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	cv1k_fastmem_active = false;
	cv1k_fm_ram = NULL;
	cv1k_fm_rom = NULL;
	cv1k_fm_ram_len = is_type_d ? 0x1000000u : 0x800000u;
	if (ri.nLen <= 0x400000u) {
		cv1k_fastmem_active = (Sh3FastmemInit(cv1k_fm_ram_len, 0x400000u, &cv1k_fm_ram, &cv1k_fm_rom) != 0);
	}
#endif

	BurnAllocMemIndex();
	GenericTilesInit();

	if (DrvLoadRoms()) { return 1; }

	Sh3Init(0, SH3_CLOCK, 0, 0, 0, 0, 0, 1, 0, 1, 0);
	Sh3Open(0);

	Sh3MapMemory(DrvMainROM,		0x0000000, 	0x03fffff,	MAP_ROM);
	if (is_type_d == 0) {
		Sh3MapMemory(DrvMainRAM,	0xc000000, 	0xc7fffff,	MAP_RAM);
		Sh3MapMemory(DrvMainRAM,	0xc800000, 	0xcffffff,	MAP_RAM);
	} else {
		Sh3MapMemory(DrvMainRAM,	0xc000000, 	0xcffffff,	MAP_RAM);
	}
	Sh3MapMemory(DrvCacheRAM,		0xf0000000,	0xf0003fff,	MAP_RAM); // this 16k cache area used as ram

	Sh3SetReadByteHandler (0, main_read_byte);
	Sh3SetReadWordHandler (0, main_read_word);
	Sh3SetReadLongHandler (0, main_read_long);
	Sh3SetWriteByteHandler(0, main_write_byte);
	Sh3SetWriteWordHandler(0, main_write_word);
	Sh3SetWriteLongHandler(0, main_write_long);

	Sh3SetReadPortHandler(main_read_port);
	Sh3SetWritePortHandler(main_write_port);

	init_speedhack(); // install the hacky speedhack handler

#if defined(__PS3__) || defined(_XBOX) || defined(SH3_PPC_DRC_TEST)
#if defined(__PS3__) || defined(_XBOX) || defined(SH3_PPC_DRC_TEST)
	/* Reserve the JIT tables before the driver allocates VRAM: after that there
	 * is not enough free memory for calloc and the DRC degrades to the
	 * interpreter without saying so. */
	Sh3DrcPreallocate();
#endif
	Sh3SetDrcRam(DrvMainRAM, 0x0c000000, 0x1000000, is_type_d ? 0x1000000 : 0x800000);
	/* CV1000 polls the blitter busy bit and DMA channel 0 constantly. */
	Sh3SetDrcDeviceRead(0, 0x18000010, 0);
	Sh3SetDrcDeviceRead(1, 0x04000000, 7);
#endif

	Sh3Close();

#ifdef __PS3__
	if (serflash_init_file(Cv1kFlashPath, 0x8400000)) return 1;
#else
	serflash_init(DrvFlashROM, 0x8400000);
#endif
	rtc9701_init();

	ymz770_init(DrvSoundROM, 0x800000);
	ymz770_set_volume(2.0);
	ymz770_set_buffered(Sh3TotalCycles, SH3_CLOCK);

	epic12_init((is_type_d) ? 0x1000000 : 0x0800000, (UINT16*)DrvMainRAM, &DrvDips[0]);

#ifdef SH3_STATIC_REC
	if (BurnDrvGetTextA(DRV_NAME) && (strcmp(BurnDrvGetTextA(DRV_NAME), "ddpdfk") == 0 || strcmp(BurnDrvGetTextA(DRV_NAME), "mmpork") == 0 || strcmp(BurnDrvGetTextA(DRV_NAME), "ibara") == 0 || strcmp(BurnDrvGetTextA(DRV_NAME), "ibarao") == 0)) {
		g_main_ram = DrvMainRAM;
		g_main_rom = DrvMainROM;
		g_cache_ram = DrvCacheRAM;
		g_main_ram_mask = is_type_d ? 0x00ffffff : 0x007fffff;
		sh3_init_dispatch_table();
		g_sh3_static_rec_enabled = 1;
		bprintf(0, _T("[SH3REC] %s Static Recompiler Active!\n"), BurnDrvGetTextA(DRV_NAME));
	} else {
		g_sh3_static_rec_enabled = 0;
	}
#endif

	DrvDoReset();
#ifdef __PS3__
#ifdef SH3_STATIC_REC
	cv1k_fps_init(BurnDrvGetTextA(DRV_NAME), g_sh3_static_rec_enabled ? 1 : 0);
#else
	cv1k_fps_init(BurnDrvGetTextA(DRV_NAME), 0);
#endif
	ps3_mem_diag_print("[BOOT] DrvInit complete, returning 0\n");
#endif

	return 0;
}

static INT32 DrvExit()
{
#ifdef __PS3__
	cv1k_fps_exit();
#endif
#ifdef SH3_STATIC_REC
	g_sh3_static_rec_enabled = 0;
#endif
	Sh3Exit();

	epic12_exit();
	serflash_exit();
	rtc9701_exit();
	ymz770_exit();

	BurnFreeMemIndex();
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
	if (cv1k_fastmem_active) {
		Sh3FastmemExit();
		cv1k_fastmem_active = false;
		cv1k_fm_ram = NULL;
		cv1k_fm_rom = NULL;
		cv1k_fm_ram_len = 0;
	}
#endif
	GenericTilesExit();

	is_type_d = 0;

	return 0;
}

static INT32 DrvDraw()
{
	epic12_draw_screen(DrvRecalc);

	return 0;
}

#if defined(__PS3__)
static inline unsigned long long ps3_cv1k_tb(void)
{
	unsigned long long v;
	__asm__ __volatile__("mftb %0" : "=r"(v));
	return v;
}
#endif
static INT32 DrvFrame()
{
#ifdef __PS3__
	cv1k_fps_frame_begin();
	static INT32 ps3_cv1k_frame_count = 0;
	if (ps3_cv1k_frame_count < 10 || (!PS3_QUIET_FRAME_LOGS && (ps3_cv1k_frame_count % 60) == 0)) {
		ps3_mem_diag_print("[CV1K FRAME %d] enter DrvFrame\n", ps3_cv1k_frame_count);
	}
#endif
	if (DrvReset) {
		DrvDoReset();
	}

	cv1k_boot_step();

	// check if cpu rate changes here..
	if (nPrevBurnCPUSpeedAdjust != nBurnCPUSpeedAdjust || DrvDips[3] != nPrevCPUTenth) {
		bprintf(0, _T("Setting CPU Clock selection.\n"));
		nPrevBurnCPUSpeedAdjust = nBurnCPUSpeedAdjust;
		nPrevCPUTenth = DrvDips[3];

		INT32 i_percent = ((double)100 * nBurnCPUSpeedAdjust / 256) + 0.5; // whole percent comes from UI
		double dPercent = i_percent + (0.1 * (DrvDips[3] & 0xf)); // .x tenth percent comes from DIPS

		DriverClock = (INT32)((INT64)SH3_CLOCK * dPercent / 100);
		speedhack_burn = (double)((double)DriverClock / 1000000) * 10; // 10us

		Sh3SetClockCV1k(DriverClock);
		ymz770_set_buffered(Sh3TotalCycles, DriverClock);

		bprintf(0, _T("Main Clock %d  at %0.1f%%  Adjusted Clock %d\n"), SH3_CLOCK, dPercent, DriverClock);
	}
	// set blitter delay, blitter threading & speedhack via dip setting
	{
		INT32 delay = DrvDips[2] & 0x1f;

		epic12_set_blitterdelay_method(DrvDips[2] & 0x20);
		epic12_set_blitterdelay((delay) ? ((delay - 1) + 50) : 0, speedhack_burn);
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
		// Experimental native Cell worker with bounded immutable commands.
		epic12_set_blitterthreading(DrvDips[1] & 1);
#elif defined(__PS3__)
		// PSL1GHT's pthread scheduling can deadlock the CV1000 worker on the
		// first 128 MiB EPIC12 blit. Execute it synchronously on PS3.
		epic12_set_blitterthreading(0);
#else
		epic12_set_blitterthreading(DrvDips[1] & 1);
#endif
		Sh3SetTimerGranularity(DrvDips[1] & 2);
#if defined(__PS3__) || defined(_XBOX) || defined(SH3_PPC_DRC_TEST)
		Sh3SetDrc(!(DrvDips[3] & 0x10));
#endif

		// test stuff for el_rika
		epic12_set_blitter_clipping_margin(!(DrvDips[2] & 0x40));
		epic12_set_blitter_sleep_on_busy(!(DrvDips[2] & 0x80));
	}

#ifdef __PS3__
	serflash_rsx_warmup();
#endif
	{
		DrvInputs[0] = 0xff;
		DrvInputs[1] = 0xff;
		DrvInputs[2] = 0xff;
		DrvInputs[3] = 0xff;

		for (INT32 i = 0; i < 8; i++) {
			DrvInputs[0] ^= (DrvJoy1[i] & 1) << i;
			DrvInputs[1] ^= (DrvJoy2[i] & 1) << i;
			DrvInputs[2] ^= (DrvJoy3[i] & 1) << i;
			DrvInputs[3] ^= (DrvJoy4[i] & 1) << i;
		}

		hold_coin.checklow(0, DrvInputs[0], 1<<2, 8);
		hold_coin.checklow(1, DrvInputs[0], 1<<3, 8);
	}

#ifdef SH3_STATIC_REC
	if (g_sh3_static_rec_enabled) {
		g_inputs[0] = DrvInputs[0];
		g_inputs[1] = DrvInputs[1];
		g_inputs[2] = DrvInputs[2];
		g_inputs[3] = DrvInputs[3];
		g_dips[0]   = DrvDips[0];
		g_dips[1]   = DrvDips[1];
		g_dips[2]   = DrvDips[2];
		g_dips[3]   = DrvDips[3];
	}
#endif

	Sh3NewFrame();

	/* Salvia's CV1000 measurement: Cave hardware has no per-scanline interrupt, the
	 * only raster IRQ is VBLANK, so the 240-slice interleave only pays dispatcher
	 * teardown and short-budget interpreter fallbacks 240 times a frame. 60 slices
	 * (4 scanlines, 28,444 cycles each) cut those transitions by 75% and let blocks
	 * chain for four times longer. */
	INT32 nInterleave = 60;
	INT32 nCyclesTotal[1] = { DriverClock / 60 };
	INT32 nCyclesDone[1] = { nExtraCycles[0] };

	Sh3Open(0);

	ps3_bench_phase_begin(0);
#if defined(__PS3__)
	cv1k_fps_phase_begin();
#if !PS3_QUIET_FRAME_LOGS
	unsigned long long ps3_run_t0 = ps3_cv1k_tb();
#endif
#endif
	for (INT32 i = 0; i < nInterleave; i++)
	{
		CPU_RUN(0, Sh3);
#ifdef __PS3__
		if (ps3_cv1k_frame_count < 2 && (i == 0 || i == 59 || i == 119 || i == 179 || i == 239)) {
			ps3_mem_diag_print("[CV1K] frame %d: SH3 slice %d/240 complete\n", ps3_cv1k_frame_count, i + 1);
		}
#endif
	}

	Sh3SetIRQLine(2, CPU_IRQSTATUS_HOLD);

#if defined(__PS3__)
	cv1k_fps_phase_end(0);
#endif
	ps3_bench_phase_end(0);
#if defined(__PS3__) && !PS3_QUIET_FRAME_LOGS
	{
		static unsigned long long run_ticks = 0;
		const unsigned long long now = ps3_cv1k_tb();
		run_ticks += now - ps3_run_t0;
		if ((ps3_cv1k_frame_count % 60) == 0)
			ps3_mem_diag_print("[CV1K RUN] f=%d run_us=%u", (int)ps3_cv1k_frame_count, (unsigned)(run_ticks / 79.8));
	}
#endif

	if (pBurnSoundOut) {
		ps3_bench_phase_begin(1);
#ifdef __PS3__
		cv1k_fps_phase_begin();
#endif
		ymz770_update(pBurnSoundOut, nBurnSoundLen);
#ifdef __PS3__
		cv1k_fps_phase_end(1);
#endif
		ps3_bench_phase_end(1);
	}

	nExtraCycles[0] = nCyclesDone[0] - nCyclesTotal[0];
#ifdef __PS3__
	/* A translated closed loop can overshoot its slice; carrying the whole
	 * overshoot starves the following frames for minutes. Clamp the debt to one
	 * frame so progress resumes immediately. */
	if (nExtraCycles[0] >  nCyclesTotal[0]) nExtraCycles[0] =  nCyclesTotal[0];
	if (nExtraCycles[0] < -nCyclesTotal[0]) nExtraCycles[0] = -nCyclesTotal[0];
#endif

	Sh3Close();

	rtc9701_once_per_frame();

#ifdef __PS3__
	cv1k_fps_phase_begin();
#endif
	if (DrvDips[1] & 4) { // Thread Sync: Before Draw
		epic12_wait_blitterthread();
	}
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
	// Even on skipped video frames, drain before next-frame DIP/benchmark access.
	// This host barrier must not clear the guest blitter timer when bit 4 is off.
	epic12_drain_worker();
#endif
#ifdef __PS3__
	cv1k_fps_phase_end(2);   // p2_drain: worker/SPU drain wait
	cv1k_fps_phase_begin();
#endif

	if (pBurnDraw) {
#ifdef __PS3__
		if (ps3_cv1k_frame_count < 10) {
			ps3_mem_diag_print("[CV1K FRAME %d] before redraw\n", ps3_cv1k_frame_count);
		}
#endif
		ps3_bench_phase_begin(2);
		BurnDrvRedraw();
		ps3_bench_phase_end(2);
#ifdef __PS3__
		/* Frame dumps are requested by the benchmark harness. Do not perform
		 * synchronous screenshot I/O during ordinary gameplay. */
		if (ps3_cv1k_frame_count < 10) {
			ps3_mem_diag_print("[CV1K FRAME %d] after redraw\n", ps3_cv1k_frame_count);
		}
#endif
	}
#ifdef __PS3__
	cv1k_fps_phase_end(3);   // p2_draw: epic12_draw_screen present copy
	cv1k_fps_frame_end();
#endif

#ifdef __PS3__
	ps3_cv1k_frame_count++;
#if !PS3_QUIET_FRAME_LOGS
#ifdef SH3_PPC_DRC_TEST
	if ((ps3_cv1k_frame_count % 60) == 0) Sh3DrcLogCounters((unsigned)ps3_cv1k_frame_count);
#endif
	if ((ps3_cv1k_frame_count % 60) == 0) ps3_cv1k_log_blit((unsigned)ps3_cv1k_frame_count);
	{
		static unsigned long long lb = 0, lpx = 0;
		const unsigned long long b = epic12_GetBlitTicks();
		const unsigned long long px = epic12_blit_pixels;
		if ((ps3_cv1k_frame_count % 60) == 0) {
			const unsigned long long dms = (b - lb) / 79800;      /* microseconds this window */
			const unsigned long long dpx = px - lpx;
			const unsigned long long cyc = (b - lb) * (unsigned long long)(3200000000ULL / 79800000ULL);
			ps3_mem_diag_print("[CV1K BLIT] f=%d blit_us=%u px=%u cycles_per_px=%u calls=%u",
				(int)ps3_cv1k_frame_count, (unsigned)dms, (unsigned)dpx,
				(unsigned)(dpx ? cyc / dpx : 0), (unsigned)epic12_blit_calls);
		}
		lb = b; lpx = px;
	}
	if ((ps3_cv1k_frame_count % 60) == 0) ps3_cv1k_log_reads((unsigned)ps3_cv1k_frame_count);
	if ((ps3_cv1k_frame_count % 60) == 0) ps3_cv1k_log_cycles((unsigned)ps3_cv1k_frame_count, nCyclesDone[0], nCyclesTotal[0]);
#endif
#endif

	return 0;
}

static INT32 DrvScan(INT32 nAction, INT32 *pnMin)
{
	if (pnMin) {
		*pnMin = 0x029704;
	}

	if (nAction & ACB_VOLATILE) {
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
		if (cv1k_fastmem_active) {
			ScanVar(DrvMainRAM, cv1k_fm_ram_len, "Main RAM");
			ScanVar(DrvCacheRAM, 0x0004000, "Cache RAM");
		} else
#endif
		ScanVar(AllRam, RamEnd - AllRam, "All RAM");
	}

	if (nAction & ACB_DRIVER_DATA)
	{
		Sh3Scan(nAction);

		ymz770_scan(nAction, pnMin);
		epic12_scan(nAction, pnMin);

		SCAN_VAR(nExtraCycles);

		hold_coin.scan();
	}

	serflash_scan(nAction, pnMin); // writes back to flash (hiscores ddpdfk, etc) here
	rtc9701_scan(nAction, pnMin); // eeprom (nvram) lives here

	return 0;
}

// Mushihime-Sama (2004/10/12.MASTER VER.)

static struct BurnRomInfo mushisamRomDesc[] = {
	{ "mushisam_u4",	0x0200000, 0x15321b30, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "mushisam_u2",	0x8400000, 0x4f0a842a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x138e2050, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe3d05c9f, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mushisam)
STD_ROM_FN(mushisam)

struct BurnDriver BurnDrvMushisam = {
	"mushisam", NULL, NULL, NULL, "2004",
	"Mushihime-Sama (2004/10/12.MASTER VER.)\0", NULL, "Cave (AMI license)", "CA011",
	L"Mushihime-Sama\0\u866b\u59eb\u3055\u307e (2004/10/12.MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, mushisamRomInfo, mushisamRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama (2004/10/12 MASTER VER.)

static struct BurnRomInfo mushisamaRomDesc[] = {
	{ "mushisama_u4",	0x0200000, 0x0b5b30b2, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "mushisam_u2",	0x8400000, 0x4f0a842a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x138e2050, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe3d05c9f, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mushisama)
STD_ROM_FN(mushisama)

struct BurnDriver BurnDrvMushisama = {
	"mushisama", "mushisam", NULL, NULL, "2004",
	"Mushihime-Sama (2004/10/12 MASTER VER.)\0", NULL, "Cave (AMI license)", "CA011",
	L"Mushihime-Sama\0\u866b\u59eb\u3055\u307e (2004/10/12 MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, mushisamaRomInfo, mushisamaRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama (2004/10/12 MASTER VER)

static struct BurnRomInfo mushisambRomDesc[] = {
	{ "mushisamb_u4",	0x0200000, 0x9f1c7f51, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "mushisam_u2",	0x8400000, 0x4f0a842a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x138e2050, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe3d05c9f, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mushisamb)
STD_ROM_FN(mushisamb)

struct BurnDriver BurnDrvMushisamb = {
	"mushisamb", "mushisam", NULL, NULL, "2004",
	"Mushihime-Sama (2004/10/12 MASTER VER)\0", NULL, "Cave (AMI license)", "CA011",
	L"Mushihime-Sama\0\u866b\u59eb\u3055\u307e (2004/10/12 MASTER VER)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, mushisambRomInfo, mushisambRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Espgaluda II (2005/11/14.MASTER VER.)

static struct BurnRomInfo espgal2RomDesc[] = {
	{ "espgal2_u4",	0x0200000, 0x2cb37c03, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",			0x8400000, 0x222f58c7, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",		0x0400000, 0xb9a10c22, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",		0x0400000, 0xc76b1ec4, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(espgal2)
STD_ROM_FN(espgal2)

struct BurnDriver BurnDrvEspgal2 = {
	"espgal2", NULL, NULL, NULL, "2005",
	"Espgaluda II (2005/11/14.MASTER VER.)\0", NULL, "Cave (AMI license)", "CA013",
	L"Espgaluda II\0\u30a8\u30b9\u30d7\u30ac\u30eb\u30fc\u30c0II (2005/11/14.MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, espgal2RomInfo, espgal2RomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Espgaluda II (2005/11/14 MASTER VER, newer CV1000-B PCB)

static struct BurnRomInfo espgal2aRomDesc[] = {
	{ "espgal2a_u4",	0x0200000, 0x843608b8, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x222f58c7, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xb9a10c22, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc76b1ec4, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(espgal2a)
STD_ROM_FN(espgal2a)

struct BurnDriver BurnDrvEspgal2a = {
	"espgal2a", "espgal2", NULL, NULL, "2005",
	"Espgaluda II (2005/11/14 MASTER VER, newer CV1000-B PCB)\0", NULL, "Cave (AMI license)", "CA013",
	L"Espgaluda II\0\u30a8\u30b9\u30d7\u30ac\u30eb\u30fc\u30c0II (2005/11/14 MASTER VER, newer CV1000-B PCB)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, espgal2aRomInfo, espgal2aRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Espgaluda II (2005/11/14 MASTER VER, original CV1000-B PCB)

static struct BurnRomInfo espgal2bRomDesc[] = {
	{ "espgal2b_u4",	0x0200000, 0x09c908bb, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x222f58c7, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xb9a10c22, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc76b1ec4, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(espgal2b)
STD_ROM_FN(espgal2b)

struct BurnDriver BurnDrvEspgal2b = {
	"espgal2b", "espgal2", NULL, NULL, "2005",
	"Espgaluda II (2005/11/14 MASTER VER, original CV1000-B PCB)\0", NULL, "Cave (AMI license)", "CA013",
	L"Espgaluda II\0\u30a8\u30b9\u30d7\u30ac\u30eb\u30fc\u30c0II (2005/11/14 MASTER VER, original CV1000-B PCB)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, espgal2bRomInfo, espgal2bRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Puzzle! Mushihime-Tama (2005/09/09.MASTER VER)

static struct BurnRomInfo mushitamRomDesc[] = {
	{ "mushitam_u4",	0x0200000, 0xc49eb6b1, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "mushitam_u2",	0x8400000, 0x8ba498ab, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x701a912a, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x6feeb9a1, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mushitam)
STD_ROM_FN(mushitam)

struct BurnDriver BurnDrvMushitam = {
	"mushitam", NULL, NULL, NULL, "2005",
	"Puzzle! Mushihime-Tama (2005/09/09.MASTER VER)\0", NULL, "Cave (AMI license)", "CA???",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING, 2, HARDWARE_CAVE_CV1000, GBF_PUZZLE, 0,
	NULL, mushitamRomInfo, mushitamRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};


// Puzzle! Mushihime-Tama (2005/09/09 MASTER VER)

static struct BurnRomInfo mushitamaRomDesc[] = {
	{ "mushitama_u4",	0x0200000, 0x4a23e6c8, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "mushitam_u2",	0x8400000, 0x8ba498ab, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x701a912a, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x6feeb9a1, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mushitama)
STD_ROM_FN(mushitama)

struct BurnDriver BurnDrvMushitama = {
	"mushitama", "mushitam", NULL, NULL, "2005",
	"Puzzle! Mushihime-Tama (2005/09/09 MASTER VER)\0", NULL, "Cave (AMI license)", "CA???",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_CAVE_CV1000, GBF_PUZZLE, 0,
	NULL, mushitamaRomInfo, mushitamaRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};


// Mushihime-Sama Futari Ver 1.5 (2006/12/8.MASTER VER. 1.54.)

static struct BurnRomInfo futari15RomDesc[] = {
	{ "futari15_u4",	0x0200000, 0xe8c5f128, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "futari15_u2",	0x8400000, 0xb9eae1fc, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x39f1e1f4, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc631a766, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(futari15)
STD_ROM_FN(futari15)

struct BurnDriver BurnDrvFutari15 = {
	"futari15", NULL, NULL, NULL, "2006",
	"Mushihime-Sama Futari Ver 1.5 (2006/12/8.MASTER VER. 1.54.)\0", NULL, "Cave (AMI license)", "CA015",
	L"Mushihime-Sama Futari Ver 1.5\0\u866b\u59eb\u3055\u307e\u3075\u305f\u308a Ver 1.5 (2006/12/8.MASTER VER. 1.54.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, futari15RomInfo, futari15RomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama Futari Ver 1.5 (2006/12/8 MASTER VER 1.54)

static struct BurnRomInfo futari15aRomDesc[] = {
	{ "futari15a_u4",	0x0200000, 0xa609cf89, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "futari15_u2",	0x8400000, 0xb9eae1fc, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x39f1e1f4, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc631a766, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(futari15a)
STD_ROM_FN(futari15a)

struct BurnDriver BurnDrvFutari15a = {
	"futari15a", "futari15", NULL, NULL, "2006",
	"Mushihime-Sama Futari Ver 1.5 (2006/12/8 MASTER VER 1.54)\0", NULL, "Cave (AMI license)", "CA015",
	L"Mushihime-Sama Futari Ver 1.5\0\u866b\u59eb\u3055\u307e\u3075\u305f\u308a Ver 1.5 (2006/12/8 MASTER VER 1.54)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, futari15aRomInfo, futari15aRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama Futari Ver 1.0 (2006/10/23 MASTER VER.)

static struct BurnRomInfo futari10RomDesc[] = {
	{ "futari10_u4",	0x0200000, 0xb127dca7, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "futari10_u2",	0x8400000, 0x78ffcd0c, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x39f1e1f4, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc631a766, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(futari10)
STD_ROM_FN(futari10)

struct BurnDriver BurnDrvFutari10 = {
	"futari10", "futari15", NULL, NULL, "2006",
	"Mushihime-Sama Futari Ver 1.0 (2006/10/23 MASTER VER.)\0", NULL, "Cave (AMI license)", "CA015",
	L"Mushihime-Sama Futari Ver 1.0\0\u866b\u59eb\u3055\u307e\u3075\u305f\u308a Ver 1.0 (2006/10/23 MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, futari10RomInfo, futari10RomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama Futari Black Label - Another Ver (2009/11/27 INTERNATIONAL BL)

static struct BurnRomInfo futariblRomDesc[] = {
	{ "futaribli_u4",	0x0200000, 0x1971dd16, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "futariblk_u2",	0x8400000, 0x08c6fd62, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x39f1e1f4, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc631a766, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(futaribl)
STD_ROM_FN(futaribl)

struct BurnDriver BurnDrvFutaribl = {
	"futaribl", NULL, NULL, NULL, "2007",
	"Mushihime-Sama Futari Black Label - Another Ver (2009/11/27 INTERNATIONAL BL)\0", NULL, "Cave (AMI license)", "CA015B",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, futariblRomInfo, futariblRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama Futari Black Label (2007/12/11 BLACK LABEL VER)

static struct BurnRomInfo futaribljRomDesc[] = {
	{ "futariblk_u4",	0x0200000, 0xb9467b6d, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "futariblk_u2",	0x8400000, 0x08c6fd62, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x39f1e1f4, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xc631a766, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(futariblj)
STD_ROM_FN(futariblj)

struct BurnDriver BurnDrvFutariblj = {
	"futariblj", "futaribl", NULL, NULL, "2007",
	"Mushihime-Sama Futari Black Label (2007/12/11 BLACK LABEL VER)\0", NULL, "Cave (AMI license)", "CA015B",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, futaribljRomInfo, futaribljRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Mushihime-Sama Matsuri Ver 1.5 (2011/5/23 CAVEMATSURI VER1.5)

static struct BurnRomInfo matsuri15RomDesc[] = {
	{ "matsuri15_u4",	0x0200000, 0x6af99f0e, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "matsuri15_u2",	0x8400000, 0xfbc6f3c1, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x6dff634f, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xf228b801, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(matsuri15)
STD_ROM_FN(matsuri15)

struct BurnDriver BurnDrvMatsuri15 = {
	"matsuri15", NULL, NULL, NULL, "2011",
	"Mushihime-Sama Matsuri Ver 1.5 (2011/5/23 CAVEMATSURI VER1.5)\0", NULL, "Cave (AMI license)", "CA0??",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, matsuri15RomInfo, matsuri15RomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};

// Ibara (2005/03/22 MASTER VER.., '06. 3. 7 ver.)

static struct BurnRomInfo ibaraRomDesc[] = {
	{ "ibara_u4",		0x0200000, 0xd5fb6657, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x55840976, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xee5e585d, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xf0aa3cb6, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ibara)
STD_ROM_FN(ibara)

struct BurnDriver BurnDrvIbara = {
	"ibara", NULL, NULL, NULL, "2005",
	"Ibara (2005/03/22 MASTER VER.., '06. 3. 7 ver.)\0", NULL, "Cave (AMI license)", "CA012",
	L"Ibara\0\u92f3\u8594\u8587 (2005/03/22 MASTER VER.., '06. 3. 7 ver.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, ibaraRomInfo, ibaraRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Ibara (2005/03/22 MASTER VER..)

static struct BurnRomInfo ibaraoRomDesc[] = {
	{ "ibarao_u4",		0x0200000, 0x8e6c155d, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x55840976, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xee5e585d, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xf0aa3cb6, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ibarao)
STD_ROM_FN(ibarao)

struct BurnDriver BurnDrvIbarao = {
	"ibarao", "ibara", NULL, NULL, "2005",
	"Ibara (2005/03/22 MASTER VER..)\0", NULL, "Cave (AMI license)", "CA012",
	L"Ibara\0\u92f3\u8594\u8587 (2005/03/22 MASTER VER..)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, ibaraoRomInfo, ibaraoRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Ibara Kuro Black Label (2006/02/06. MASTER VER.)

static struct BurnRomInfo ibarablkRomDesc[] = {
	{ "ibarablk_u4",	0x0200000, 0xee1f1f77, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "ibarablk_u2",	0x8400000, 0x5e46be44, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xa436bb22, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xd11ab6b6, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ibarablk)
STD_ROM_FN(ibarablk)

struct BurnDriver BurnDrvIbarablk = {
	"ibarablk", NULL, NULL, NULL, "2006",
	"Ibara Kuro Black Label (2006/02/06. MASTER VER.)\0", NULL, "Cave (AMI license)", "CA012B",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, ibarablkRomInfo, ibarablkRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Ibara Kuro Black Label (2006/02/06 MASTER VER.)

static struct BurnRomInfo ibarablkaRomDesc[] = {
	{ "ibarablka_u4",	0x0200000, 0xa9d43839, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "ibarablka_u2",	0x8400000, 0x33400d96, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xa436bb22, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xd11ab6b6, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ibarablka)
STD_ROM_FN(ibarablka)

struct BurnDriver BurnDrvIbarablka = {
	"ibarablka", "ibarablk", NULL, NULL, "2006",
	"Ibara Kuro Black Label (2006/02/06 MASTER VER.)\0", NULL, "Cave (AMI license)", "CA012B",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, ibarablkaRomInfo, ibarablkaRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Deathsmiles (2007/10/09 MASTER VER)

static struct BurnRomInfo deathsmlRomDesc[] = {
	{ "u4",				0x0200000, 0x1a7b98bf, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x59ef5d78, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xaab718c8, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x83881d84, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(deathsml)
STD_ROM_FN(deathsml)

struct BurnDriver BurnDrvDeathsml = {
	"deathsml", NULL, NULL, NULL, "2007",
	"Deathsmiles (2007/10/09 MASTER VER)\0", NULL, "Cave (AMI license)", "CA017",
	L"Deathsmiles\0\uc730\ub930\ub930\ua430\ueb30\uba30 (2007/10/09 MASTER VER)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_HORSHOOT, 0,
	NULL, deathsmlRomInfo, deathsmlRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};


// Muchi Muchi Pork! (2007/ 4/17 MASTER VER.)

static struct BurnRomInfo mmporkRomDesc[] = {
	{ "u4",				0x0200000, 0xd06cfa42, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x1ee961b8, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4a4b36df, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xce83d07b, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mmpork)
STD_ROM_FN(mmpork)

struct BurnDriver BurnDrvMmpork = {
	"mmpork", NULL, NULL, NULL, "2007",
	"Muchi Muchi Pork! (2007/ 4/17 MASTER VER.)\0", NULL, "Cave (AMI license)", "CA016",
	L"Muchi Muchi Pork!\0\u3080\u3061\u3080\u3061\u30dd\u30fc\u30af! (2007/ 4/17 MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, mmporkRomInfo, mmporkRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Medal Mahjong Moukari Bancho (2007/06/05 MASTER VER.)

static struct BurnRomInfo mmmbancRomDesc[] = {
	{ "u4",				0x0200000, 0x5589d8c6, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x2e38965a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4caaa1bf, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x8e3a51ba, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(mmmbanc)
STD_ROM_FN(mmmbanc)

struct BurnDriverD BurnDrvMmmbanc = {
	"mmmbanc", NULL, NULL, NULL, "2007",
	"Medal Mahjong Moukari Bancho (2007/06/05 MASTER VER.)\0", NULL, "Cave (AMI license)", "CMDL01",
	NULL, NULL, NULL, NULL,
	BDF_GAME_NOT_WORKING, 2, HARDWARE_CAVE_CV1000, GBF_MISC, 0,
	NULL, mmmbancRomInfo, mmmbancRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};


// Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER....)

static struct BurnRomInfo pinkswtsRomDesc[] = {
	{ "pinkswts_u4",	0x0200000, 0x5d812c9e, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "pinkswts_u2",	0x8400000, 0xa2fa5363, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4b82d250, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe93f0627, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(pinkswts)
STD_ROM_FN(pinkswts)

struct BurnDriver BurnDrvPinkswts = {
	"pinkswts", NULL, NULL, NULL, "2006",
	"Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER....)\0", NULL, "Cave (AMI license)", "CA014",
	L"Pink Sweets: Ibara Sorekara\0\u30d4\u30f3\u30af\u30b9\u30a6\u30a3\u30fc\u30c4 \uff5e\u92f3\u8594\u8587\u305d\u308c\u304b\u3089\uff5e (2006/04/06 MASTER VER....)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, pinkswtsRomInfo, pinkswtsRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER...)

static struct BurnRomInfo pinkswtsaRomDesc[] = {
	{ "pnkswtsa_u4",	0x0200000, 0xee3339b2, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "pnkswtsa_u2",	0x8400000, 0x829a862e, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4b82d250, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe93f0627, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(pinkswtsa)
STD_ROM_FN(pinkswtsa)

struct BurnDriver BurnDrvPinkswtsa = {
	"pinkswtsa", "pinkswts", NULL, NULL, "2006",
	"Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER...)\0", NULL, "Cave (AMI license)", "CA014",
	L"Pink Sweets: Ibara Sorekara\0\u30d4\u30f3\u30af\u30b9\u30a6\u30a3\u30fc\u30c4 \uff5e\u92f3\u8594\u8587\u305d\u308c\u304b\u3089\uff5e (2006/04/06 MASTER VER...)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, pinkswtsaRomInfo, pinkswtsaRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER.)

static struct BurnRomInfo pinkswtsbRomDesc[] = {
	{ "pnkswtsb_u4",	0x0200000, 0x68bcc009, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "pnkswtsx_u2",	0x8400000, 0x91e4deb2, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4b82d250, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe93f0627, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(pinkswtsb)
STD_ROM_FN(pinkswtsb)

struct BurnDriver BurnDrvPinkswtsb = {
	"pinkswtsb", "pinkswts", NULL, NULL, "2006",
	"Pink Sweets: Ibara Sorekara (2006/04/06 MASTER VER.)\0", NULL, "Cave (AMI license)", "CA014",
	L"Pink Sweets: Ibara Sorekara\0\u30d4\u30f3\u30af\u30b9\u30a6\u30a3\u30fc\u30c4 \uff5e\u92f3\u8594\u8587\u305d\u308c\u304b\u3089\uff5e (2006/04/06 MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, pinkswtsbRomInfo, pinkswtsbRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Pink Sweets: Ibara Sorekara (2006/xx/xx MASTER VER.)

static struct BurnRomInfo pinkswtsxRomDesc[] = {
	{ "pnkswtsx_u4",	0x0200000, 0x8fe05bf0, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "pnkswtsx_u2",	0x8400000, 0x91e4deb2, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4b82d250, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe93f0627, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(pinkswtsx)
STD_ROM_FN(pinkswtsx)

struct BurnDriver BurnDrvPinkswtsx = {
	"pinkswtsx", "pinkswts", NULL, NULL, "2006",
	"Pink Sweets: Ibara Sorekara (2006/xx/xx MASTER VER.)\0", NULL, "Cave (AMI license)", "CA014",
	L"Pink Sweets: Ibara Sorekara\0\u30d4\u30f3\u30af\u30b9\u30a6\u30a3\u30fc\u30c4 \uff5e\u92f3\u8594\u8587\u305d\u308c\u304b\u3089\uff5e (2006/xx/xx MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, pinkswtsxRomInfo, pinkswtsxRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Pink Sweets: Suicide Club (2017/10/31 SUICIDECLUB VER., bootleg)

static struct BurnRomInfo pinkswtsscRomDesc[] = {
	{ "suicideclub.u4",	0x0200000, 0x5e03662f, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "suicideclub.u2",	0x8400000, 0x32324608, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x4b82d250, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xe93f0627, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(pinkswtssc)
STD_ROM_FN(pinkswtssc)

struct BurnDriver BurnDrvPinkswtssc = {
	"pinkswtssc", "pinkswts", NULL, NULL, "2017",
	"Pink Sweets: Suicide Club (2017/10/31 SUICIDECLUB VER., bootleg)\0", NULL, "bootleg (Four Horsemen)", "CA014",
	L"Pink Sweets: Suicide Club\0\u30d4\u30f3\u30af\u30b9\u30a6\u30a3\u30fc\u30c4 \uff5e\u92f3\u8594\u8587\u305d\u308c\u304b\u3089\uff5e (2017/10/31 SUICIDECLUB VER., bootleg)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_BOOTLEG | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, 0,
	NULL, pinkswtsscRomInfo, pinkswtsscRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1ksDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// DoDonPachi Dai-Fukkatsu Ver 1.5 (2008/06/23 MASTER VER 1.5)

static struct BurnRomInfo ddpdfkRomDesc[] = {
	{ "ddpdfk_u4",		0x0400000, 0x9976d699, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "ddpdfk_u2",		0x8400000, 0x84a51a4f, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x27032cde, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xa6178c2c, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ddpdfk)
STD_ROM_FN(ddpdfk)

struct BurnDriver BurnDrvDdpdfk = {
	"ddpdfk", NULL, NULL, NULL, "2008",
	"DoDonPachi Dai-Fukkatsu Ver 1.5 (2008/06/23 MASTER VER 1.5)\0", NULL, "Cave (AMI license)", "CA019",
	L"DoDonPachi Dai-Fukkatsu Ver 1.5\0\u6012\u9996\u9818\u8702 \u5927\u5fa9\u6d3b Ver 1.5 (2008/06/23 MASTER VER 1.5)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, FBF_DONPACHI,
	NULL, ddpdfkRomInfo, ddpdfkRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kBootDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// DoDonPachi Dai-Fukkatsu Ver 1.0 (2008/05/16 MASTER VER)

static struct BurnRomInfo ddpdfk10RomDesc[] = {
	{ "ddpdfk10_u4",	0x0400000, 0xa3d650b2, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "ddpdfk10_u2",	0x8400000, 0xd349cb2a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x27032cde, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0xa6178c2c, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(ddpdfk10)
STD_ROM_FN(ddpdfk10)

struct BurnDriver BurnDrvDdpdfk10 = {
	"ddpdfk10", "ddpdfk", NULL, NULL, "2008",
	"DoDonPachi Dai-Fukkatsu Ver 1.0 (2008/05/16 MASTER VER)\0", NULL, "Cave (AMI license)", "CA019",
	L"DoDonPachi Dai-Fukkatsu Ver 1.0\0\u6012\u9996\u9818\u8702 \u5927\u5fa9\u6d3b Ver 1.0 (2008/05/16 MASTER VER)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, FBF_DONPACHI,
	NULL, ddpdfk10RomInfo, ddpdfk10RomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Deathsmiles MegaBlack Label (2008/10/06 MEGABLACK LABEL VER)

static struct BurnRomInfo dsmblRomDesc[] = {
	{ "u4",				0x0400000, 0x77fc5ad1, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0xd6b85b7a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0xa9536a6a, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x3b673326, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(dsmbl)
STD_ROM_FN(dsmbl)

struct BurnDriver BurnDrvDsmbl = {
	"dsmbl", NULL, NULL, NULL, "2008",
	"Deathsmiles MegaBlack Label (2008/10/06 MEGABLACK LABEL VER)\0", NULL, "Cave (AMI license)", "CA017B",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_HORSHOOT, 0,
	NULL, dsmblRomInfo, dsmblRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};


// DoDonPachi Dai-Fukkatsu Black Label (2010/1/18 BLACK LABEL)

static struct BurnRomInfo dfkblRomDesc[] = {
	{ "u4",				0x0400000, 0x8092ca9d, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x29f9d73a, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x36d4093b, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x31f9eb0a, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(dfkbl)
STD_ROM_FN(dfkbl)

struct BurnDriver BurnDrvDfkbl = {
	"dfkbl", NULL, NULL, NULL, "2010",
	"DoDonPachi Dai-Fukkatsu Black Label (2010/1/18 BLACK LABEL)\0", NULL, "Cave", "CA019B",
	L"DoDonPachi Dai-Fukkatsu Black Label\0\u6012\u9996\u9818\u8702 \u5927\u5fa9\u6d3b (2010/1/18 BLACK LABEL)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, FBF_DONPACHI,
	NULL, dfkblRomInfo, dfkblRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kBootDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// DoDonPachi SaiDaiOuJou (2012/ 4/20)

static struct BurnRomInfo ddpsdojRomDesc[] = {
	{ "u4",				0x0400100, 0xe2a4411c, 2 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x668e4cd6, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400100, 0xac94801c, 4 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400100, 0xf593045b, 4 | BRF_SND },           //  3
};

STD_ROM_PICK(ddpsdoj)
STD_ROM_FN(ddpsdoj)

struct BurnDriver BurnDrvDdpsdoj = {
	"ddpsdoj", NULL, NULL, NULL, "2012",
	"DoDonPachi SaiDaiOuJou (2012/ 4/20)\0", NULL, "Cave", "CA???",
	L"DoDonPachi SaiDaiOuJou\0\u6012\u9996\u9818\u8702 \u6700\u5927\u5f80\u751f (2012/4/20)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, FBF_DONPACHI,
	NULL, ddpsdojRomInfo, ddpsdojRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kBootDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// DoDonPachi SaiDaiOuJou & Knuckles (CaveDwellers Hack)

static struct BurnRomInfo sdojakRomDesc[] = {
	{ "sdojak.u4",		0x0400000, 0xa878ff4c, 2 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "sdojak.u2",		0x8400000, 0x54353425, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x32b91544, 4 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x7b9e749f, 4 | BRF_SND },           //  3
};

STD_ROM_PICK(sdojak)
STD_ROM_FN(sdojak)

struct BurnDriver BurnDrvsdojak = {
	"sdojak", "ddpsdoj", NULL, NULL, "2021",
	"DoDonPachi SaiDaiOuJou & Knuckles (CaveDwellers Hack)\0", NULL, "hack", "CA???",
	L"DoDonPachi SaiDaiOuJou & Knuckles (CaveDwellers Hack)\0\u6012\u9996\u9818\u8702 \u6700\u5927\u5f80\u751f & \u30ca\u30c3\u30af\u30eb\u30ba (CaveDwellers, 2021/12/01)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_HACK | BDF_ORIENTATION_VERTICAL, 2, HARDWARE_CAVE_CV1000, GBF_VERSHOOT, FBF_DONPACHI,
	NULL, sdojakRomInfo, sdojakRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	240, 320, 3, 4
};


// Akai Katana (2010/ 8/13 MASTER VER.)

static struct BurnRomInfo akatanaRomDesc[] = {
	{ "u4",				0x0400000, 0x613fd380, 1 | BRF_PRG | BRF_ESS }, //  0 SH3 Code

	{ "u2",				0x8400000, 0x89a2e1a5, 2 | BRF_PRG | BRF_ESS }, //  1 Flash

	{ "u23",			0x0400000, 0x34a67e24, 3 | BRF_SND },           //  2 YMZ770 Samples
	{ "u24",			0x0400000, 0x10760fed, 3 | BRF_SND },           //  3
};

STD_ROM_PICK(akatana)
STD_ROM_FN(akatana)

struct BurnDriver BurnDrvAkatana = {
	"akatana", NULL, NULL, NULL, "2010",
	"Akai Katana (2010/ 8/13 MASTER VER.)\0", NULL, "Cave", "CA021",
	L"Akai Katana\0\u8d64\u3044\u5200 (2010/ 8/13 MASTER VER.)\0", NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_HISCORE_SUPPORTED, 2, HARDWARE_CAVE_CV1000, GBF_HORSHOOT, 0,
	NULL, akatanaRomInfo, akatanaRomName, NULL, NULL, NULL, NULL, Cv1kInputInfo, Cv1kDIPInfo,
	DrvInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x10000,
	320, 240, 4, 3
};
