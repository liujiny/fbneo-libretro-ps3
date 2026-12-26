// FB Neo Data East MLC Hardware driver module
// Based on MAME driver by Bryan Mcphail

#include "tiles_generic.h"
#include "sh2_intf.h"
#include "arm_intf.h"
#include "ymz280b.h"
#include "deco146.h"
#include "deco16ic.h"
#include "eeprom.h"

#if defined(__PSL1GHT__) && !defined(DECOMLC_PERF_LOG)
#define DECOMLC_PERF_LOG 0
#endif
static INT32 s_mlc_sh2_wait_lo = -1;
static INT32 s_mlc_sh2_wait_hi = -1;
static UINT32 s_mlc_sh2_wait_flag = 0;

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
static UINT32 s_mlc_vblank_polls = 0;
static UINT32 s_mlc_scanline_polls = 0;
static UINT64 s_mlc_sh2_skipped_slices = 0;
#endif

static UINT8 *AllMem;
static UINT8 *DrvPrgROM;
static UINT8 *DrvGfxROM0;
static UINT8 *DrvGfxROM1;
static UINT8 *DrvSndROM;
static UINT8 *DrvEEPROM;
static UINT32 *DrvPalette;
static UINT8 DrvRecalc;
static UINT8 *AllRam;
static UINT8 *DrvPrgRAM;
static UINT8 *DrvPalRAM;
static UINT8 *DrvSprRAM;
static UINT8 *DrvSprBuf;
static UINT8 *DrvVRAM;
static UINT8 *DrvIRQRAM;
static UINT8 *DrvClipRAM;
static UINT8 *RamEnd;
static UINT8 *MemEnd;

static INT32 scanline_timer;

static UINT8 DrvJoy1[32];
static UINT8 DrvJoy2[32];
static UINT8 DrvJoy3[32];
static UINT32 DrvInputs[3];
static UINT8 DrvReset;

static INT32 sprite_color_mask;
static INT32 sprite_depth;
static INT32 sprite_mask;
static INT32 use_sh2 = 0;
static UINT32 vblank_flip;
static INT32 global_scanline;
static INT32 game_select;

static struct BurnInputInfo MlcInputList[] = {
	{"P1 Coin",		BIT_DIGITAL,	DrvJoy1 + 16,	"p1 coin"	},
	{"P1 Start",		BIT_DIGITAL,	DrvJoy1 + 7,	"p1 start"	},
	{"P1 Up",		BIT_DIGITAL,	DrvJoy1 + 0,	"p1 up"		},
	{"P1 Down",		BIT_DIGITAL,	DrvJoy1 + 1,	"p1 down"	},
	{"P1 Left",		BIT_DIGITAL,	DrvJoy1 + 2,	"p1 left"	},
	{"P1 Right",		BIT_DIGITAL,	DrvJoy1 + 3,	"p1 right"	},
	{"P1 Button 1",		BIT_DIGITAL,	DrvJoy1 + 4,	"p1 fire 1"	},
	{"P1 Button 2",		BIT_DIGITAL,	DrvJoy1 + 5,	"p1 fire 2"	},
	{"P1 Button 3",		BIT_DIGITAL,	DrvJoy1 + 6,	"p1 fire 3"	},
	{"P1 Button 4",		BIT_DIGITAL,	DrvJoy1 + 24,	"p1 fire 4"	},

	{"P2 Coin",		BIT_DIGITAL,	DrvJoy1 + 17,	"p2 coin"	},
	{"P2 Start",		BIT_DIGITAL,	DrvJoy1 + 15,	"p2 start"	},
	{"P2 Up",		BIT_DIGITAL,	DrvJoy1 + 8,	"p2 up"		},
	{"P2 Down",		BIT_DIGITAL,	DrvJoy1 + 9,	"p2 down"	},
	{"P2 Left",		BIT_DIGITAL,	DrvJoy1 + 10,	"p2 left"	},
	{"P2 Right",		BIT_DIGITAL,	DrvJoy1 + 11,	"p2 right"	},
	{"P2 Button 1",		BIT_DIGITAL,	DrvJoy1 + 12,	"p2 fire 1"	},
	{"P2 Button 2",		BIT_DIGITAL,	DrvJoy1 + 13,	"p2 fire 2"	},
	{"P2 Button 3",		BIT_DIGITAL,	DrvJoy1 + 14,	"p2 fire 3"	},
	{"P2 Button 4",		BIT_DIGITAL,	DrvJoy1 + 27,	"p2 fire 4"	},

	{"P3 Coin",		BIT_DIGITAL,	DrvJoy1 + 20,	"p3 coin"	},
	{"P3 Start",		BIT_DIGITAL,	DrvJoy2 + 23,	"p3 start"	},
	{"P3 Up",		BIT_DIGITAL,	DrvJoy2 + 16,	"p3 up"		},
	{"P3 Down",		BIT_DIGITAL,	DrvJoy2 + 17,	"p3 down"	},
	{"P3 Left",		BIT_DIGITAL,	DrvJoy2 + 18,	"p3 left"	},
	{"P3 Right",		BIT_DIGITAL,	DrvJoy2 + 19,	"p3 right"	},
	{"P3 Button 1",		BIT_DIGITAL,	DrvJoy2 + 20,	"p3 fire 1"	},
	{"P3 Button 2",		BIT_DIGITAL,	DrvJoy2 + 21,	"p3 fire 2"	},
	{"P3 Button 3",		BIT_DIGITAL,	DrvJoy2 + 22,	"p3 fire 3"	},

	{"P4 Coin",		BIT_DIGITAL,	DrvJoy1 + 21,	"p4 coin"	},
	{"P4 Start",		BIT_DIGITAL,	DrvJoy3 + 23,	"p4 start"	},
	{"P4 Up",		BIT_DIGITAL,	DrvJoy3 + 16,	"p4 up"		},
	{"P4 Down",		BIT_DIGITAL,	DrvJoy3 + 17,	"p4 down"	},
	{"P4 Left",		BIT_DIGITAL,	DrvJoy3 + 18,	"p4 left"	},
	{"P4 Right",		BIT_DIGITAL,	DrvJoy3 + 19,	"p4 right"	},
	{"P4 Button 1",		BIT_DIGITAL,	DrvJoy3 + 20,	"p4 fire 1"	},
	{"P4 Button 2",		BIT_DIGITAL,	DrvJoy3 + 21,	"p4 fire 2"	},
	{"P4 Button 3",		BIT_DIGITAL,	DrvJoy3 + 22,	"p4 fire 3"	},

	{"Reset",		BIT_DIGITAL,	&DrvReset,	"reset"		},
	{"Service 1",		BIT_DIGITAL,	DrvJoy1 + 18,	"service"	},
	{"Service 2",		BIT_DIGITAL,	DrvJoy1 + 22,	"service"	},
	{"Service Mode",	BIT_DIGITAL,	DrvJoy1 + 19,	"diag"	        },
};

STDINPUTINFO(Mlc)

static UINT8 hilite(INT32 col)
{
	col += 0x22;
	if (col > 0xff) col = 0xff;
	return col;
}

static inline void palette_write(INT32 offset)
{
	offset &= 0x7ffc;

	if (offset >= 0x2000) return;

	offset /= 4;

	UINT32 *p = (UINT32*)DrvPalRAM;

	UINT32 palval = BURN_ENDIAN_SWAP_INT32(p[offset]);

	UINT8 b = (palval >> 10) & 0x1f;
	UINT8 g = (palval >>  5) & 0x1f;
	UINT8 r = (palval >>  0) & 0x1f;

	r = (r << 3) | (r >> 2);
	g = (g << 3) | (g >> 2);
	b = (b << 3) | (b >> 2);

	DrvPalette[offset] = BurnHighCol(r,g,b,0);

	DrvPalette[0x1000+offset] = BurnHighCol(hilite(r),hilite(g),hilite(b),0);

	b = (b * 0x7f) >> 8;
	g = (g * 0x7f) >> 8;
	r = (r * 0x7f) >> 8;

	DrvPalette[0x800+offset] = BurnHighCol(r,g,b,0);
}

static void mlc_irq_write(INT32 offset)
{
	switch (offset & 0x7c)
	{
		case 0x10:
			if (use_sh2) {
				Sh2SetIRQLine(1, CPU_IRQSTATUS_NONE);
			} else {
				ArmSetIRQLine(ARM_IRQ_LINE, CPU_IRQSTATUS_NONE);
			}
		return;

		case 0x14:
			scanline_timer = BURN_ENDIAN_SWAP_INT32(*((UINT32*)(DrvIRQRAM + 0x14))) & 0xffff;
		return;
	}
}

static void decomlc_write_byte(UINT32 address, UINT8 data)
{
	if (address < 0xfffff) {
		// NOP
		return;
	}

	if ((address & 0xff8000) == 0x300000) {
		DrvPalRAM[address & 0x7fff] = data;
		palette_write(address);
		return;
	}

	if ((address & 0xffff80) == 0x200000) {
		DrvIRQRAM[address & 0x7f] = data;
		mlc_irq_write(address);
		return;
	}

	if ((address & 0xffff80) == 0x200080) {
		DrvClipRAM[address & 0x7f] = data;
		return;
	}

	Write16Byte(DrvSprRAM, 0x204000, 0x206fff)

	if ((address & 0xfff000) == 0x70f000) {
		deco146_104_prot_wb(0, ((address & 0xffc) >> 1) | (address & 1), data);
		return;
	}

	switch (address)
	{
		case 0x44001c:
		return;		// nop

		case 0x500000:
			YMZ280BSetRoute(BURN_SND_YMZ280B_YMZ280B_ROUTE_1, (255.00 - data) / 255.00, (game_select == 2) ? BURN_SND_ROUTE_BOTH : BURN_SND_ROUTE_LEFT);
			YMZ280BSetRoute(BURN_SND_YMZ280B_YMZ280B_ROUTE_2, (255.00 - data) / 255.00, (game_select == 2) ? BURN_SND_ROUTE_BOTH : BURN_SND_ROUTE_RIGHT);
		return;

		case 0x500001: 
			EEPROMSetClockLine((data & 2) ? EEPROM_ASSERT_LINE : EEPROM_CLEAR_LINE);
			EEPROMWriteBit(data & 1);
			EEPROMSetCSLine((data & 4) ? EEPROM_CLEAR_LINE : EEPROM_ASSERT_LINE);
		return;

		case 0x500002:
			// coin counter
		return;

		case 0x600000:
		case 0x600003:
		case 0x600004:
		case 0x600007:
			YMZ280BWrite((address / 4) & 1, data);
		return;
	}

	bprintf (0, _T("WB: %5.5x, %2.2x\n"), address, data);
}

static void decomlc_write_long(UINT32 address, UINT32 data)
{
	if (address < 0xfffff) {
		// NOP
		return;
	}

	if ((address & 0xff8000) == 0x300000) {
		*((UINT32*)(DrvPalRAM + (address & 0x7ffc))) = BURN_ENDIAN_SWAP_INT32(data);
		palette_write(address);
		return;
	}

	Write16Long(DrvSprRAM, 0x204000, 0x206fff)

	if ((address & 0xffff80) == 0x200000) {
		*((UINT32*)(DrvIRQRAM + (address & 0x7c))) = BURN_ENDIAN_SWAP_INT32(data);
		mlc_irq_write(address);
		return;
	}

	if ((address & 0xffff80) == 0x200080) {
		*((UINT32*)(DrvClipRAM + (address & 0x7c))) = BURN_ENDIAN_SWAP_INT32(data);
		return;
	}

	if ((address & 0xfff000) == 0x70f000) {
		deco146_104_prot_ww(0, ((address & 0xffc) >> 1), data >> 16);
		return;
	}

	switch (address & ~3)
	{
		case 0x44000c:
		case 0x44001c:
		case 0x708004:
		return;		// nop

		case 0x500000:
			data >>= 8;
			EEPROMWrite(data & 0x02, data & 0x04, data & 0x01);
		return;

		case 0x600000:
		case 0x600003:
		case 0x600004:
		case 0x600007:
			YMZ280BWrite((address / 4) & 1, data >> 24);
		return;
	}

	bprintf (0, _T("WL: %5.5x, %4.4x\n"), address, data);
}

static UINT8 decomlc_read_byte(UINT32 address)
{
	if ((address & 0xff8000) == 0x300000) {
		return DrvPalRAM[address & 0x7fff];
	}

	if ((address & 0xffff80) == 0x200080) {
		return DrvClipRAM[address & 0x7f];
	}

	Read16Byte(DrvSprRAM, 0x204000, 0x206fff)

	if ((address & 0xfff000) == 0x70f000) {
		return deco146_104_prot_rb(0, ((address & 0xffc) >> 1) | (address & 1));
	}

	switch (address)
	{
		case 0x200000:
		case 0x200004:
		case 0x20007c:
		case 0x321a34:
		case 0x440008:
		case 0x44001c:
			return ~0;

		case 0x200070:
			vblank_flip ^= ~0;
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
			s_mlc_vblank_polls++;
#endif
			return vblank_flip;

		case 0x200074:
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
			s_mlc_scanline_polls++;
#endif
			return global_scanline;

		case 0x400000:
			return ((DrvInputs[0] & ~0x00800000)| (EEPROMRead() << 23)) >> ((address & 3) * 8); // inputs

		case 0x440000:
			return ~0; // inputs2

		case 0x440004:
			return ~0; // inputs3

		case 0x600003:
		case 0x600007:
			return YMZ280BRead((address / 4) & 1);
	}

	bprintf (0, _T("RB: %5.5x\n"), address);

	return 0;
}

static UINT32 decomlc_read_long(UINT32 address)
{
	if ((address & 0xff8000) == 0x300000) {
		return BURN_ENDIAN_SWAP_INT32(*((UINT32*)(DrvPalRAM + (address & 0x7ffc))));
	}

	if ((address & 0xffff80) == 0x200080) {
		return BURN_ENDIAN_SWAP_INT32(*((UINT32*)(DrvClipRAM + (address & 0x7c))));
	}

	Read16Long(DrvSprRAM, 0x204000, 0x206fff)

	if ((address & 0xfff000) == 0x70f000) {
		UINT16 ret = deco146_104_prot_rw(0, ((address & 0xffc) >> 1));
		return ret | (ret << 16);
	}

	switch (address & ~3)
	{
		case 0x200000:
		case 0x200004:
		case 0x20007c:
		case 0x440008:
		case 0x44000c: // ?
		case 0x44001c:
		case 0x314304: // skullfang weird reads
		case 0x2f94e8:
		case 0x2d333c:
		case 0x18f690:
		case 0x206ddfc:
		case 0x39e6d4:
		case 0x342fe0:
		case 0x321a30:
		case 0x33db50:
		case 0x353718:
		case 0x2d2f6c:
		case 0x222b1c:
			return ~0;

		case 0x200070:
			vblank_flip ^= ~0;
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
			s_mlc_vblank_polls++;
#endif
			return vblank_flip;

		case 0x200074:
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
			s_mlc_scanline_polls++;
#endif
			return global_scanline;

		case 0x400000:
			return (DrvInputs[0] & ~0x00800000) | (EEPROMRead() << 23);

		case 0x440000:
			return DrvInputs[1];

		case 0x440004:
			return DrvInputs[2];

		case 0x600000:
		case 0x600004:
			return YMZ280BRead((address / 4) & 1);
	}

	bprintf (0, _T("RL: %5.5x\n"), address);

	return 0;
}

static void __fastcall mlcsh2_write_long(UINT32 address, UINT32 data)
{
	decomlc_write_long(address& 0xffffff, data);
}

static void __fastcall mlcsh2_write_word(UINT32 address, UINT16 data)
{
	bprintf (0, _T("SH2 WW: %8.8x %4.4x\n"), address & 0xffffff, data);
}

static void __fastcall mlcsh2_write_byte(UINT32 address, UINT8 data)
{
	decomlc_write_byte((address ^ 3) & 0xffffff, data);
}

static UINT32 __fastcall mlcsh2_read_long(UINT32 address)
{
	return decomlc_read_long(address & 0xffffff);
}

static UINT16 __fastcall mlcsh2_read_word(UINT32 address)
{
	bprintf (0, _T("SH2 RW: %8.8x\n"), address & 0xffffff);

	return 0;
}

static UINT8 __fastcall mlcsh2_read_byte(UINT32 address)
{
	return decomlc_read_byte((address ^ 3) & 0xffffff);
}

static INT32 DrvDoReset()
{
	memset (AllRam, 0, RamEnd - AllRam);

	(use_sh2) ? Sh2Reset() : ArmReset();

	deco_146_104_reset();

	EEPROMReset();

	if (!EEPROMAvailable())
		EEPROMFill(DrvEEPROM, 0, 128);

	YMZ280BReset();

	scanline_timer = -1;
	vblank_flip = ~0;

	HiscoreReset();

	return 0;
}

static INT32 MemIndex()
{
	UINT8 *Next; Next = AllMem;

	DrvPrgROM		= Next; Next += 0x0100000;

	DrvGfxROM1		= Next; Next += 0x0080000;

	YMZ280BROM		= Next; 
	DrvSndROM		= Next; Next += YMZ280BROMSIZE;

	DrvEEPROM		= Next; Next += 0x0000080;

	DrvPalette		= (UINT32*)Next; Next += 0x800 * 3 * sizeof(UINT32);

	AllRam			= Next;

	DrvPrgRAM		= Next; Next += 0x0020000;
	DrvPalRAM		= Next; Next += 0x0008000;
	DrvSprRAM		= Next; Next += 0x0001800;
	DrvSprBuf		= Next; Next += 0x0001800;
	DrvVRAM			= Next; Next += 0x0020000;

	DrvIRQRAM		= Next; Next += 0x0000080;
	DrvClipRAM		= Next; Next += 0x0000080;

	RamEnd			= Next;

	MemEnd			= Next;

	return 0;
}

static void decode_sound()
{
	UINT8 *tmp = (UINT8*)BurnMalloc(0x200000);

	for (UINT32 i = 0; i < YMZ280BROMSIZE; i+= 0x200000)
	{
		memcpy (tmp, DrvSndROM + i, 0x200000);

		for (INT32 j = 0; j < 0x200000; j++)
		{
			INT32 k = ((j & 0x1ffffe) >> 1) | ((j & 1) << 20);

			DrvSndROM[k + i] = tmp[j];
		}
	}

	BurnFree(tmp);
}

static INT32 shadow_mask;
static INT32 shadow_shift;
static INT32 sprite_mask_is_pow2;
static UINT32 sprite_mask_m1;

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
#include <ppu-lv2.h>
static uint64_t s_mlc_frames = 0;
static uint64_t s_mlc_cpu_us = 0;
static uint64_t s_mlc_draw_us = 0;
static uint64_t s_mlc_snd_us = 0;
static uint64_t s_mlc_xfer_us = 0;
static uint64_t s_mlc_active_spr_sum = 0;
static uint64_t s_mlc_spr_calls = 0;
static uint64_t s_mlc_tile_calls = 0;
static uint64_t s_mlc_tile_skipped = 0;
static uint64_t s_mlc_lines_filled = 0;
static uint64_t s_mlc_tb_freq = 0;
static inline uint64_t mlc_now_us()
{
	uint64_t tb;
	if (!s_mlc_tb_freq) {
		__asm__ volatile("mftb %0" : "=r"(tb));
		s_mlc_tb_freq = 79800000ULL;
	}
	__asm__ volatile("mftb %0" : "=r"(tb));
	return (tb * 1000000ULL) / s_mlc_tb_freq;
}
#endif

static void set_sprite_config(INT32 len, INT32 bpp)
{
	sprite_depth = bpp;
	sprite_color_mask = 0x7f >> (bpp - 4);
	sprite_mask = (((len * 8) / ((bpp + 1) & 6)) / (16 * 16));

	INT32 ncol = 0x800 / (1<<bpp);
	shadow_mask = ncol | (ncol << 1);
	shadow_shift = 11 - bpp;

	for (INT32 i = 1; i < (1 << 31); i<=1) {
		if (i >= sprite_mask) {
			sprite_mask = i;
			break;
		}
	}
	sprite_mask_is_pow2 = (sprite_mask > 0) && ((sprite_mask & (sprite_mask - 1)) == 0);
	sprite_mask_m1 = (UINT32)(sprite_mask - 1);
}

static void decode_plane(UINT8 *src, UINT8 *dst, INT32 plane, INT32 ofst, INT32 len)
{
	for (INT32 i = 0; i < len; i+=2)
	{
		for (INT32 k = 0; k < 8; k++)
		{
			INT32  m  = ((src[i+0] >> (k & 7)) & 1) << 0;
			       m |= ((src[i+1] >> (k & 7)) & 1) << 1;

			dst[(i*8)+k+ofst] |= m << plane;
		}
	}
}

static INT32 CommonArmInit(INT32 game)
{
	game_select = game;
	use_sh2 = (game_select == 3) ? 1 : 0;
	YMZ280BROMSIZE = (game_select == 0 || game_select == 3) ? 0x600000 : 0x400000;

	MemIndex();
	INT32 nLen = MemEnd - (UINT8 *)0;
	if ((AllMem = (UINT8 *)BurnMalloc(nLen)) == NULL) return 1;
	memset(AllMem, 0, nLen);
	MemIndex();

	{
		switch (game_select)
		{	
			case 0: // skull fang
			{
				if (BurnLoadRomExt(DrvPrgROM + 0x000000, 0, 4, LD_GROUP(2))) return 1;
				if (BurnLoadRomExt(DrvPrgROM + 0x000002, 1, 4, LD_GROUP(2))) return 1;

				DrvGfxROM0 = (UINT8*)BurnMalloc(((0xc00000/6)*8));

				memset (DrvGfxROM0, 0, ((0xc00000/6)*8));

				UINT8 *tmp = DrvSndROM;

				for (INT32 i = 0; i < 6; i++)
				{
					if (BurnLoadRom(tmp,  2 + i, 1)) return 1;

					decode_plane(tmp, DrvGfxROM0, i & ~1, (i & 1) * 8, 0x200000);
				}

				if (BurnLoadRom(DrvGfxROM1 + 0x0000000,  8, 1)) return 1;

				if (BurnLoadRom(DrvSndROM  + 0x0200000,  9, 1)) return 1;
				if (BurnLoadRom(DrvSndROM  + 0x0400000, 10, 1)) return 1;

				if (BurnLoadRom(DrvEEPROM  + 0x0000000, 11, 1)) return 1;

				deco156_decrypt(DrvPrgROM, 0x100000);
				set_sprite_config(0xc00000, 6);
			}
			break;

			case 1: // Stadium Hero '96 
			{
				if (BurnLoadRomExt(DrvPrgROM + 0x000000, 0, 4, LD_GROUP(2))) return 1;
				if (BurnLoadRomExt(DrvPrgROM + 0x000002, 1, 4, LD_GROUP(2))) return 1;

				DrvGfxROM0 = (UINT8*)BurnMalloc(((0x1800000/6)*8));

				memset (DrvGfxROM0, 0, ((0x1800000/6)*8));

				UINT8 *tmp = DrvSndROM;

				for (INT32 i = 0; i < 6; i++)
				{
					if (BurnLoadRom(tmp,  2 + i, 1)) return 1;

					decode_plane(tmp, DrvGfxROM0, i & ~1, (i & 1) * 8, 0x400000);
				}

				if (BurnLoadRom(DrvGfxROM1 + 0x0000000,  8, 1)) return 1;

				if (BurnLoadRom(DrvSndROM  + 0x0000000,  9, 1)) return 1;

				if (BurnLoadRom(DrvEEPROM  + 0x0000000, 10, 1)) return 1;

				deco156_decrypt(DrvPrgROM, 0x100000);
				set_sprite_config(0x1800000, 6);
			}
			break;

			case 2: // Hoops '96
			{
				if (BurnLoadRomExt(DrvPrgROM + 0x000000, 0, 4, LD_GROUP(2))) return 1;
				if (BurnLoadRomExt(DrvPrgROM + 0x000002, 1, 4, LD_GROUP(2))) return 1;

				DrvGfxROM0 = (UINT8*)BurnMalloc(((0xc00000/6)*8));

				memset (DrvGfxROM0, 0, ((0xc00000/6)*8));

				UINT8 *tmp = DrvSndROM;

				for (INT32 i = 0; i < 4; i++)
				{
					if (BurnLoadRom(tmp,  2 + i, 1)) return 1;

					decode_plane(tmp, DrvGfxROM0, i & ~1, (i & 1) * 8, 0x200000);
				}

				if (BurnLoadRom(tmp, 6, 1)) return 1;

				decode_plane(tmp + 0x000000, DrvGfxROM0, 4, 0, 0x200000);
				decode_plane(tmp + 0x000001, DrvGfxROM0, 4, 8, 0x200000);

				for (INT32 i = 0; i < ((0xc00000/6)*8); i++) DrvGfxROM0[i] &= 0x1f;

				memset (DrvGfxROM1, 0xff, 0x80000);
				if (BurnLoadRom(DrvGfxROM1 + 0x0020000,  7, 1)) return 1;

				if (BurnLoadRom(DrvSndROM  + 0x0000000,  8, 1)) return 1;

				if (BurnLoadRom(DrvEEPROM  + 0x0000000,  9, 1)) return 1;

				deco156_decrypt(DrvPrgROM, 0x100000);
				set_sprite_config(0x0c00000, 5);
			}
			break;

			case 3: // Avengers In Galactic Storm
			{
				if (BurnLoadRomExt(DrvPrgROM + 0x000000, 0, 4, LD_GROUP(2))) return 1;
				if (BurnLoadRomExt(DrvPrgROM + 0x000002, 1, 4, LD_GROUP(2))) return 1;

				DrvGfxROM0 = (UINT8*)BurnMalloc(((0x1800000/4)*8));

				memset (DrvGfxROM0, 0, ((0x1800000/4)*8));

				UINT8 *tmp = DrvSndROM;

				for (INT32 i = 0; i < 12; i++)
				{
					if (BurnLoadRom(tmp,  2 + i, 1)) return 1;

					decode_plane(tmp, DrvGfxROM0 + (((i % 6) / 2) * 0x1000000), (i / 6) * 2, (i & 1) * 8, 0x200000);
				}

				if (BurnLoadRom(DrvGfxROM1 + 0x0000000, 14, 1)) return 1;

				if (BurnLoadRom(DrvSndROM  + 0x0000000, 15, 1)) return 1;
				if (BurnLoadRom(DrvSndROM  + 0x0200000, 16, 1)) return 1;
				if (BurnLoadRom(DrvSndROM  + 0x0400000, 17, 1)) return 1;

				if (BurnLoadRom(DrvEEPROM  + 0x0000000, 18, 1)) return 1;

#ifdef WORDS_BIGENDIAN
				for (INT32 i = 0; i < 0x100000; i += 4) {
					UINT8 t0 = DrvPrgROM[i + 0];
					UINT8 t1 = DrvPrgROM[i + 1];
					DrvPrgROM[i + 0] = DrvPrgROM[i + 3];
					DrvPrgROM[i + 1] = DrvPrgROM[i + 2];
					DrvPrgROM[i + 2] = t1;
					DrvPrgROM[i + 3] = t0;
				}
#endif

				set_sprite_config(0x1800000, 4);
			}
			break;
		}

		decode_sound();
	}

	if (use_sh2)
	{
		Sh2Init(1);
		Sh2Open(0);

		for (INT32 i = 0; i <= 0xc68; i+=8) {
			Sh2MapMemory(DrvPrgROM,		0x000000+(i<<20), 0x0fffff+(i<<20), MAP_ROM);
			Sh2MapMemory(DrvPrgRAM,		0x100000+(i<<20), 0x11ffff+(i<<20), MAP_RAM);
			Sh2MapMemory(DrvVRAM,		0x280000+(i<<20), 0x29ffff+(i<<20), MAP_RAM);
#ifndef WORDS_BIGENDIAN
			Sh2MapMemory(DrvPalRAM,		0x300000+(i<<20), 0x307fff+(i<<20), MAP_ROM);
#endif
		}

		Sh2SetReadByteHandler (0,	mlcsh2_read_byte);
		Sh2SetReadWordHandler (0,	mlcsh2_read_word);
		Sh2SetReadLongHandler (0,	mlcsh2_read_long);
		Sh2SetWriteByteHandler(0,	mlcsh2_write_byte);
		Sh2SetWriteWordHandler(0,	mlcsh2_write_word);
		Sh2SetWriteLongHandler(0,	mlcsh2_write_long);

		/* Auto-detect SH-2 VBLANK flag wait loop:
		 *   MOV.L @(disp,PC), R2; MOV.B @R2, R0; TST R0, R0; BF -5 (0x032da in avengrgs) */
		s_mlc_sh2_wait_lo = -1;
		s_mlc_sh2_wait_hi = -1;
		s_mlc_sh2_wait_flag = 0;
		for (UINT32 off = 0; off + 8 <= 0x100000u; off += 2) {
			UINT16 w0 = ((UINT16)DrvPrgROM[off + 0] << 8) | DrvPrgROM[off + 1];
			UINT16 w1 = ((UINT16)DrvPrgROM[off + 2] << 8) | DrvPrgROM[off + 3];
			UINT16 w2 = ((UINT16)DrvPrgROM[off + 4] << 8) | DrvPrgROM[off + 5];
			UINT16 w3 = ((UINT16)DrvPrgROM[off + 6] << 8) | DrvPrgROM[off + 7];
			if ((w0 & 0xff00u) == 0xd200u && w1 == 0x6020u && w2 == 0x2008u && w3 == 0x8bfbu) {
				UINT32 la = (off & ~3u) + 4u + ((UINT32)(w0 & 0xffu) * 4u);
				if (la + 4u <= 0x100000u) {
					UINT32 faddr = ((UINT32)DrvPrgROM[la] << 24) | ((UINT32)DrvPrgROM[la + 1] << 16) |
					               ((UINT32)DrvPrgROM[la + 2] << 8) | (UINT32)DrvPrgROM[la + 3];
					if (faddr >= 0x100000u && faddr < 0x120000u) {
						s_mlc_sh2_wait_lo = (INT32)off;
						s_mlc_sh2_wait_hi = (INT32)(off + 6u);
						s_mlc_sh2_wait_flag = faddr - 0x100000u;
						break;
					}
				}
			}
		}
	}
	else
	{
		ArmInit(0);
		ArmOpen(0);	
		ArmMapMemory(DrvPrgROM,		0x000000, 0x0fffff, MAP_ROM);
		ArmMapMemory(DrvPrgRAM,		0x100000, 0x11ffff, MAP_RAM);
		ArmMapMemory(DrvVRAM,		0x280000, 0x29ffff, MAP_RAM);
		ArmMapMemory(DrvPalRAM,		0x300000, 0x307fff, MAP_ROM);
		ArmSetWriteByteHandler(decomlc_write_byte);
		ArmSetWriteLongHandler(decomlc_write_long);
		ArmSetReadByteHandler(decomlc_read_byte);
		ArmSetReadLongHandler(decomlc_read_long);

		/* Auto-detect ARM VBLANK wait loop:
		 *   STR Rd, [Rn, #imm]; LDR Rd, [Rn, #imm]; CMP Rd, #0; Bcc -2 */
		UINT32 sh_pc = ~0u;
		for (UINT32 off = 4; off + 12 <= 0x100000u; off += 4)
		{
			UINT32 w_prev, w0, w1, w2;
			memcpy(&w_prev, DrvPrgROM + off - 4, 4);
			memcpy(&w0,     DrvPrgROM + off + 0, 4);
			memcpy(&w1,     DrvPrgROM + off + 4, 4);
			memcpy(&w2,     DrvPrgROM + off + 8, 4);
			w_prev = BURN_ENDIAN_SWAP_INT32(w_prev);
			w0     = BURN_ENDIAN_SWAP_INT32(w0);
			w1     = BURN_ENDIAN_SWAP_INT32(w1);
			w2     = BURN_ENDIAN_SWAP_INT32(w2);
			if ((w0 & 0xfff00000u) == 0xe5900000u &&
				(w_prev & 0xfff0ffffu) == ((w0 & 0xfff0ffffu) ^ 0x00100000u) &&
				(w2 & 0x0fffffffu) == 0x0afffffcu)
			{
				UINT32 cond = w2 >> 28;
				if (cond == 0x0u || cond == 0x1u || cond == 0x4u || cond == 0x5u)
				{
					UINT32 rd = (w0 >> 12) & 0xfu;
					if (w1 == (0xe3500000u | (rd << 16)))
					{
						sh_pc = off + 8u;
						break;
					}
				}
			}
		}
		if (sh_pc != ~0u)
			ArmSetSpeedHack(sh_pc, NULL);
	}

	deco_146_init();
	deco_146_104_set_use_magic_read_address_xor(1);

	EEPROMInit(&eeprom_interface_93C46);

	YMZ280BInit(14000000, NULL);
	YMZ280BSetRoute(BURN_SND_YMZ280B_YMZ280B_ROUTE_1, 1.00, (game_select == 2) ? BURN_SND_ROUTE_BOTH : BURN_SND_ROUTE_LEFT);
	YMZ280BSetRoute(BURN_SND_YMZ280B_YMZ280B_ROUTE_2, 1.00, (game_select == 2) ? BURN_SND_ROUTE_BOTH : BURN_SND_ROUTE_RIGHT);

	GenericTilesInit();

	DrvDoReset();

	return 0;
}

static INT32 DrvExit()
{
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
	if (s_mlc_frames > 0) {
		FILE *pf = fopen("/dev_hdd0/tmp/decomlc_perf.txt", "wb");
		if (pf) {
			double inv = 1.0 / (double)s_mlc_frames;
			double cpu_ms = (double)s_mlc_cpu_us * inv / 1000.0;
			double draw_ms = (double)s_mlc_draw_us * inv / 1000.0;
			double snd_ms = (double)s_mlc_snd_us * inv / 1000.0;
			double xfer_ms = (double)s_mlc_xfer_us * inv / 1000.0;
			double tot_ms = cpu_ms + draw_ms + snd_ms + xfer_ms;
			fprintf(pf,
				"game=%d\nuse_sh2=%d\nframes=%llu\ntot_ms=%.3f\nest_fps=%.2f\n"
				"cpu_ms=%.3f\ndraw_ms=%.3f\nsnd_ms=%.3f\nxfer_ms=%.3f\n"
				"avg_active_spr=%.1f\navg_spr_line_hits=%.1f\navg_tiles=%.1f\n"
				"avg_tiles_skipped=%.1f\navg_lines_filled=%.1f\n",
				game_select, use_sh2, (unsigned long long)s_mlc_frames,
				tot_ms, (tot_ms > 0.0) ? (1000.0 / tot_ms) : 0.0,
				cpu_ms, draw_ms, snd_ms, xfer_ms,
				(double)s_mlc_active_spr_sum * inv,
				(double)s_mlc_spr_calls * inv,
				(double)s_mlc_tile_calls * inv,
				(double)s_mlc_tile_skipped * inv,
				(double)s_mlc_lines_filled * inv);
			fclose(pf);
		}
	}
	s_mlc_sh2_skipped_slices = 0;
	s_mlc_frames = s_mlc_cpu_us = s_mlc_draw_us = s_mlc_snd_us = s_mlc_xfer_us = 0;
	s_mlc_active_spr_sum = s_mlc_spr_calls = s_mlc_tile_calls = 0;
	s_mlc_tile_skipped = s_mlc_lines_filled = 0;
	s_mlc_vblank_polls = s_mlc_scanline_polls = 0;
#endif
	if (use_sh2) {
		Sh2Exit();
	} else {
		ArmExit();
	}

	deco_146_104_exit();

	EEPROMExit();

	YMZ280BExit();
	YMZ280BROM = NULL;

	GenericTilesExit();

	BurnFree (DrvGfxROM0);

	BurnFree (AllMem);

	use_sh2 = 0;

	return 0;
}

static inline UINT32 mlc_wrap_code(UINT32 code)
{
	return sprite_mask_is_pow2 ? (code & sprite_mask_m1) : (code % (UINT32)sprite_mask);
}

static inline int mlc_span_occluded(const UINT8 *pri, INT32 x0, INT32 x1)
{
	const UINT8 *p = pri + x0;
	INT32 n = x1 - x0;
	while (n > 0 && ((uintptr_t)p & 3)) {
		if (!(*p & 0x80)) return 0;
		p++; n--;
	}
	while (n >= 4) {
		UINT32 w32;
		memcpy(&w32, p, 4);
		if ((w32 & 0x80808080u) != 0x80808080u) return 0;
		p += 4; n -= 4;
	}
	while (n > 0) {
		if (!(*p & 0x80)) return 0;
		p++; n--;
	}
	return 1;
}

static inline void mlc_drawgfxzoomline(UINT16 *dest, UINT8 *pri, INT32 sx, INT32 sprite_screen_width,
		INT32 x0, INT32 x1, UINT32 code1, UINT32 code2, UINT32 color, INT32 flipx,
		INT32 transparent_color, INT32 use8bpp, INT32 srcline, INT32 shadowMode, UINT32 alphaMode,
		INT32 *p_open_px)
{
	color = (color & sprite_color_mask) << sprite_depth;
	const UINT8 *source1 = DrvGfxROM0 + (mlc_wrap_code(code1) << 8) + (srcline << 4);
	const UINT8 *source2 = use8bpp ? (DrvGfxROM0 + (mlc_wrap_code(code2) << 8) + (srcline << 4)) : NULL;

	/* Fast path: unzoomed 1:1 16px tile (no integer divide or fixed-point stepping) */
	if (sprite_screen_width == 16 && !use8bpp && !(shadowMode && alphaMode))
	{
		INT32 k = x0 - sx;
		INT32 n = x1 - x0;
		UINT16 *d = dest + x0;
		UINT8 *p = pri + x0;
		UINT8 pmask = (UINT8)(0x80 | shadowMode);
		INT32 newly_filled = 0;
		if (!flipx)
		{
			const UINT8 *src = source1 + k;
			for (INT32 i = 0; i < n; i++)
			{
				if (!(p[i] & 0x80))
				{
					INT32 c = src[i];
					if (c != transparent_color)
					{
						d[i] = (UINT16)(c + color);
						p[i] |= pmask;
						newly_filled++;
					}
				}
			}
		}
		else
		{
			const UINT8 *src = source1 + (15 - k);
			for (INT32 i = 0; i < n; i++)
			{
				if (!(p[i] & 0x80))
				{
					INT32 c = src[-i];
					if (c != transparent_color)
					{
						d[i] = (UINT16)(c + color);
						p[i] |= pmask;
						newly_filled++;
					}
				}
			}
		}
		*p_open_px -= newly_filled;
		return;
	}

	INT32 dx = 0x100000 / sprite_screen_width;
	INT32 x_index_base = flipx ? ((sprite_screen_width - 1) * dx) : 0;
	if (flipx)
		dx = -dx;
	if (x0 > sx)
		x_index_base += (x0 - sx) * dx;

	if (shadowMode && alphaMode)
	{
		INT32 x_index = x_index_base;
		for (INT32 x = x0; x < x1; x++)
		{
			if (!(pri[x] & 0x80))
			{
				INT32 xi = x_index >> 16;
				INT32 c = source1[xi];
				if (use8bpp)
					c = (c << 4) | source2[xi];

				if (c != transparent_color)
					pri[x] |= shadowMode;
			}
			x_index += dx;
		}
	}
	else if (!use8bpp)
	{
		INT32 x_index = x_index_base;
		UINT8 pmask = (UINT8)(0x80 | shadowMode);
		INT32 newly_filled = 0;
		for (INT32 x = x0; x < x1; x++)
		{
			if (!(pri[x] & 0x80))
			{
				INT32 c = source1[x_index >> 16];
				if (c != transparent_color)
				{
					dest[x] = (UINT16)(c + color);
					pri[x] |= pmask;
					newly_filled++;
				}
			}
			x_index += dx;
		}
		*p_open_px -= newly_filled;
	}
	else
	{
		INT32 x_index = x_index_base;
		UINT8 pmask = (UINT8)(0x80 | shadowMode);
		INT32 newly_filled = 0;
		for (INT32 x = x0; x < x1; x++)
		{
			if (!(pri[x] & 0x80))
			{
				INT32 xi = x_index >> 16;
				INT32 c = (source1[xi] << 4) | source2[xi];
				if (c != transparent_color)
				{
					dest[x] = (UINT16)(c + color);
					pri[x] |= pmask;
					newly_filled++;
				}
			}
			x_index += dx;
		}
		*p_open_px -= newly_filled;
	}
}

struct MlcDecodedSprite {
	INT32 x, y;
	INT32 w, h;
	INT32 fx, fy;
	INT32 color;
	INT32 shadowMode;
	INT32 clipper;
	INT32 rasterMode;
	INT32 raster_select;
	INT32 indx_ram;
	INT32 indx2_ram;
	INT32 ram_indexed;
	INT32 fx_raw, fy_raw;
	INT32 xscale, yscale;
	INT32 xoffs, yoffs;
	INT32 sprite, sprite2;
	INT32 use8bppMode;
	INT32 blockIsTilemapIndex;
	INT32 useIndicesInRom;
	INT32 tileFormat;
	INT32 hibits;
	// Precomputed vertical geometry for non-raster sprites
	INT32 y_lo, y_hi;
	INT32 full_realybase;
	INT32 ratio;
	INT32 xbase;
	INT32 xinc;
};

static MlcDecodedSprite s_mlc_sprites[384];
static INT32 s_mlc_sprite_count = 0;

static inline UINT32 mlc_vram_rd32(const UINT32 *p)
{
#ifdef WORDS_BIGENDIAN
	return use_sh2 ? *p : BURN_ENDIAN_SWAP_INT32(*p);
#else
	return *p;
#endif
}

static void build_sprite_list()
{
	UINT8 *rom = DrvGfxROM1 + 0x20000, *index_ptr8;
	UINT16 *mlc_spriteram = (UINT16*)DrvSprBuf;
	UINT32 *m_mlc_vram = (UINT32*)DrvVRAM;
	INT32 count = 0;

	for (INT32 offs = 0; offs < (0x3000 / 4); offs += 8)
	{
		INT32 use8bppMode = (offs + 8 < (0x3000 / 4))
			&& (BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 8 + 1]) & 0x1000)
			&& (BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 8 + 0]) & 0x8000);
		if (use8bppMode)
			offs += 8;

		UINT16 s0 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 0]);
		if ((s0 & 0x8000) == 0)
			continue;
		UINT16 s1 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 1]);
		if ((s1 & 0x2000) && (nCurrentFrame & 1))
			continue;

		UINT16 s2 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 2]);
		UINT16 s3 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 3]);
		UINT16 s4 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 4]);
		UINT16 s5 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 5]);

		INT32 y = s2 & 0x7ff;
		INT32 x = s3 & 0x7ff;
		if (x & 0x400) x = -(0x400 - (x & 0x3ff));
		if (y & 0x400) y = -(0x400 - (y & 0x3ff));

		INT32 fx = s1 & 0x8000;
		INT32 fy = s1 & 0x4000;
		INT32 color = s1 & 0xff;
		INT32 raster_select = (s1 & 0x0180) >> 7;
		INT32 rasterMode = (s1 >> 10) & 0x1;
		INT32 clipper = (s1 >> 8) & 0x3;
		INT32 indx = s0 & 0x3fff;
		INT32 yscale = s4 & 0x3ff;
		INT32 xscale = s5 & 0x3ff;

		clipper = ((clipper & 2) >> 1) | ((clipper & 1) << 1);
		if ((s1 >> 10) & 0x2)
			clipper |= 0x4;

		INT32 shadowMode = (color & shadow_mask) >> shadow_shift;
		color &= sprite_color_mask;
		if (use8bppMode)
			color = (BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 1 - 8]) & 0x7f);

		INT32 h, w, sprite, sprite2 = 0;
		INT32 yoffs, xoffs, fx1, fy1;
		INT32 blockIsTilemapIndex, tileFormat, useIndicesInRom = 0, hibits = 0;

		if (s0 & 0x4000)
		{
			index_ptr8 = rom + indx * 8;
			if ((index_ptr8[5] & 0x01) && (nCurrentFrame & 1))
				continue;

			h = index_ptr8[1] & 0xf;
			w = index_ptr8[3] & 0xf;
			if (!h) h = 16;
			if (!w) w = 16;

			sprite = (index_ptr8[7] << 8) | index_ptr8[6] | ((index_ptr8[4] & 3) << 16);
			yoffs = index_ptr8[0] & 0xff;
			xoffs = index_ptr8[2] & 0xff;
			fy1 = (index_ptr8[1] & 0x10) >> 4;
			fx1 = (index_ptr8[3] & 0x10) >> 4;
			tileFormat = index_ptr8[4] & 0x80;
			blockIsTilemapIndex = (index_ptr8[4] & 0xc0) ? 1 : 0;
			useIndicesInRom = 0;
		}
		else
		{
			indx &= 0x1fff;
			UINT32 *index_ptr = m_mlc_vram + indx * 4;
			UINT32 ip0 = mlc_vram_rd32(&index_ptr[0]);
			UINT32 ip1 = mlc_vram_rd32(&index_ptr[1]);
			UINT32 ip2 = mlc_vram_rd32(&index_ptr[2]);
			UINT32 ip3 = mlc_vram_rd32(&index_ptr[3]);

			if ((ip2 & 0x0100) && (nCurrentFrame & 1))
				continue;

			h = (ip0 >> 8) & 0xf;
			w = (ip1 >> 8) & 0xf;
			if (!h) h = 16;
			if (!w) w = 16;

			sprite = ((ip2 & 0x3) << 16) | (ip3 & 0xffff);
			blockIsTilemapIndex = (ip2 & 0xc0) ? 1 : 0;
			tileFormat = ip2 & 0x80;
			hibits = (ip2 & 0x3c) << 10;
			useIndicesInRom = ip2 & 3;
			yoffs = ip0 & 0xff;
			xoffs = ip1 & 0xff;
			fy1 = (ip0 & 0x1000) >> 12;
			fx1 = (ip1 & 0x1000) >> 12;
		}

		if (use8bppMode)
		{
			INT32 indx2 = BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 0 - 8]) & 0x7fff;
			if (indx2 & 0x4000)
			{
				index_ptr8 = rom + indx2 * 8;
				sprite2 = (index_ptr8[7] << 8) | index_ptr8[6];
			}
			else
			{
				indx2 &= 0x1fff;
				UINT32 *index_ptr = m_mlc_vram + indx2 * 4;
				UINT32 ip2_2 = mlc_vram_rd32(&index_ptr[2]);
				UINT32 ip3_2 = mlc_vram_rd32(&index_ptr[3]);
				sprite2 = ((ip2_2 & 0x3) << 16) | (ip3_2 & 0xffff);
			}
		}

		if (fx1) fx ^= 0x8000;
		if (fy1) fy ^= 0x4000;

		INT32 ratio = yscale << 8;
		if (!ratio)
			continue;

		MlcDecodedSprite *sp = &s_mlc_sprites[count++];
		sp->x = x;
		sp->y = y;
		sp->w = w;
		sp->h = h;
		sp->fx = fx;
		sp->fy = fy;
		sp->color = color;
		sp->shadowMode = shadowMode;
		sp->clipper = clipper;
		sp->rasterMode = rasterMode;
		sp->raster_select = raster_select;
		sp->indx_ram = (s0 & 0x4000) ? -1 : (s0 & 0x1fff);
		sp->indx2_ram = (use8bppMode && !(BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 0 - 8]) & 0x4000))
			? (BURN_ENDIAN_SWAP_INT16(mlc_spriteram[offs + 0 - 8]) & 0x1fff) : -1;
		sp->ram_indexed = (s0 & 0x4000) ? 0 : 1;
		sp->fx_raw = s1 & 0x8000;
		sp->fy_raw = s1 & 0x4000;
		sp->xscale = xscale;
		sp->yscale = yscale;
		sp->xoffs = xoffs;
		sp->yoffs = yoffs;
		sp->sprite = sprite;
		sp->sprite2 = sprite2;
		sp->use8bppMode = use8bppMode;
		sp->blockIsTilemapIndex = blockIsTilemapIndex;
		sp->useIndicesInRom = useIndicesInRom;
		sp->tileFormat = tileFormat;
		sp->hibits = hibits;
		sp->ratio = ratio;

		if (!rasterMode && !sp->ram_indexed)
		{
			INT32 yscale_frac = ratio;
			INT32 ybase = y << 16;
			INT32 yinc = yscale_frac * 16;
			if (fy)
				ybase += (yoffs - 15) * yscale_frac - ((h - 1) * yinc);
			else
				ybase -= yoffs * yscale_frac;

			INT32 full_h = ratio * (h * 16);
			INT32 y0 = ybase >> 16;
			INT32 y1 = y0 + (full_h >> 16) - 1;
			if (y0 > 247 || y1 < 8)
			{
				count--;
				continue;
			}
			sp->full_realybase = ybase;
			sp->y_lo = (y0 < 8) ? 8 : y0;
			sp->y_hi = (y1 > 247) ? 247 : y1;

			INT32 xs = xscale * 0x100;
			INT32 xbase = x << 16;
			INT32 xinc = xs * 16;
			if (fx)
				xbase += (xoffs - 15) * xs - ((w - 1) * xinc);
			else
				xbase -= xoffs * xs;
			sp->xbase = xbase;
			sp->xinc = xinc;
		}
		else
		{
			sp->full_realybase = 0;
			sp->y_lo = 8;
			sp->y_hi = 247;
			sp->xbase = 0;
			sp->xinc = 0;
		}
	}

	s_mlc_sprite_count = count;
}

static void draw_sprites(INT32 scanline)
{
	if (s_mlc_sprite_count <= 0)
		return;

	UINT8 *rawrom = DrvGfxROM1;
	UINT16 *dest = pTransDraw + ((scanline - 8) * nScreenWidth);
	UINT8 *pri = pPrioDraw + ((scanline - 8) * nScreenWidth);
	UINT32 *m_mlc_clip_ram = (UINT32*)DrvClipRAM;
	UINT32 *m_mlc_vram = (UINT32*)DrvVRAM;
	UINT32 *m_irq_ram = (UINT32*)DrvIRQRAM;
	const UINT32 alphaMode = BURN_ENDIAN_SWAP_INT32(m_irq_ram[0x04 / 4]) & 0xc0;
	INT32 line_has_shadow = 0;
	INT32 open_px = nScreenWidth;

	for (INT32 si = 0; si < s_mlc_sprite_count; si++)
	{
		if (open_px <= 0)
		{
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
			s_mlc_lines_filled++;
#endif
			break;
		}
		const MlcDecodedSprite *sp = &s_mlc_sprites[si];
		if (scanline < sp->y_lo || scanline > sp->y_hi)
			continue;

		INT32 clipper = sp->clipper;
		INT32 min_y = BURN_ENDIAN_SWAP_INT32(m_mlc_clip_ram[(clipper * 4) + 0]);
		INT32 max_y = BURN_ENDIAN_SWAP_INT32(m_mlc_clip_ram[(clipper * 4) + 1]);
		if (scanline < min_y || scanline > max_y)
			continue;

		INT32 clip0 = BURN_ENDIAN_SWAP_INT32(m_mlc_clip_ram[(clipper * 4) + 2]);
		INT32 clip1_p1 = BURN_ENDIAN_SWAP_INT32(m_mlc_clip_ram[(clipper * 4) + 3]) + 1;
		if (clip0 < 0) clip0 = 0;
		if (clip1_p1 > nScreenWidth) clip1_p1 = nScreenWidth;
		if (clip0 >= clip1_p1)
			continue;

		INT32 w = sp->w, h = sp->h;
		INT32 fx = sp->fx, fy = sp->fy;
		INT32 xoffs = sp->xoffs, yoffs = sp->yoffs;
		INT32 sprite = sp->sprite, sprite2 = sp->sprite2;
		INT32 blockIsTilemapIndex = sp->blockIsTilemapIndex;
		INT32 useIndicesInRom = sp->useIndicesInRom;
		INT32 tileFormat = sp->tileFormat;
		INT32 hibits = sp->hibits;
		INT32 full_realybase, xbase, xinc, xs;

		/* Re-read RAM-indexed sprite descriptors live per scanline so mid-frame
		 * m_mlc_vram updates during scene transitions never shear or flash. */
		if (sp->ram_indexed)
		{
			UINT32 *index_ptr = m_mlc_vram + sp->indx_ram * 4;
			UINT32 ip0 = mlc_vram_rd32(&index_ptr[0]);
			UINT32 ip1 = mlc_vram_rd32(&index_ptr[1]);
			UINT32 ip2 = mlc_vram_rd32(&index_ptr[2]);
			UINT32 ip3 = mlc_vram_rd32(&index_ptr[3]);
			if ((ip2 & 0x0100) && (nCurrentFrame & 1))
				continue;
			h = (ip0 >> 8) & 0xf;
			w = (ip1 >> 8) & 0xf;
			if (!h) h = 16;
			if (!w) w = 16;
			sprite = ((ip2 & 0x3) << 16) | (ip3 & 0xffff);
			blockIsTilemapIndex = (ip2 & 0xc0) ? 1 : 0;
			tileFormat = ip2 & 0x80;
			hibits = (ip2 & 0x3c) << 10;
			useIndicesInRom = ip2 & 3;
			yoffs = ip0 & 0xff;
			xoffs = ip1 & 0xff;
			fx = sp->fx_raw ^ (((ip1 & 0x1000) >> 12) ? 0x8000 : 0);
			fy = sp->fy_raw ^ (((ip0 & 0x1000) >> 12) ? 0x4000 : 0);
			if (sp->indx2_ram >= 0)
			{
				UINT32 *ip_b = m_mlc_vram + sp->indx2_ram * 4;
				sprite2 = ((mlc_vram_rd32(&ip_b[2]) & 0x3) << 16) |
					(mlc_vram_rd32(&ip_b[3]) & 0xffff);
			}
		}

		if (!sp->rasterMode && !sp->ram_indexed)
		{
			full_realybase = sp->full_realybase;
			xbase = sp->xbase;
			xinc = sp->xinc;
			xs = sp->xscale * 0x100;
		}
		else
		{
			INT32 x = sp->x, y = sp->y;
			INT32 extra_x_scale = 0x100;
			if (sp->rasterMode)
			{
				INT32 rs = sp->raster_select;
				if (rs == 1 || rs == 2 || rs == 3)
				{
					INT32 irq_base_reg = (rs == 1) ? 6 : ((rs == 2) ? 9 : 12);
					INT32 extra_y_off = BURN_ENDIAN_SWAP_INT32(m_irq_ram[irq_base_reg + 0]) & 0x7ff;
					INT32 extra_x_off = BURN_ENDIAN_SWAP_INT32(m_irq_ram[irq_base_reg + 1]) & 0x7ff;
					extra_x_scale = BURN_ENDIAN_SWAP_INT32(m_irq_ram[irq_base_reg + 2]) & 0x3ff;
					if (extra_x_off & 0x400) extra_x_off -= 0x800;
					if (extra_y_off & 0x400) extra_y_off -= 0x800;
					x += extra_x_off;
					y += extra_y_off;
				}
			}
			INT32 yscale_frac = sp->ratio;
			INT32 ybase = y << 16;
			INT32 yinc = yscale_frac * 16;
			if (fy)
				ybase += (yoffs - 15) * yscale_frac - ((h - 1) * yinc);
			else
				ybase -= yoffs * yscale_frac;
			full_realybase = ybase;

			xs = sp->xscale * extra_x_scale;
			xbase = x << 16;
			xinc = xs * 16;
			if (fx)
				xbase += (xoffs - 15) * xs - ((w - 1) * xinc);
			else
				xbase -= xoffs * xs;
		}

		if (!xs)
			continue;

		INT32 bby = scanline - (full_realybase >> 16);
		if (bby < 0)
			continue;
		if (bby >= ((sp->ratio * (h * 16)) >> 16))
			continue;

		/* Fast horizontal reject for entire multi-tile sprite */
		INT32 sp_left, sp_right;
		if (w == 1)
		{
			sp_left = xbase >> 16;
			sp_right = sp_left + ((xs * 16 + (xbase & 0xffff)) >> 16);
		}
		else if (xinc > 0)
		{
			sp_left = xbase >> 16;
			INT32 last = xbase + (w - 1) * xinc;
			sp_right = (last >> 16) + ((xs * 16 + (last & 0xffff)) >> 16);
		}
		else
		{
			sp_left = sp_right = 0; /* defensive fallback */
		}
		if (sp_right > sp_left && (sp_right <= clip0 || sp_left >= clip1_p1))
			continue;

		INT32 srcline = (sp->ratio == 0x10000) ? bby : ((bby << 16) / sp->ratio);
		INT32 by = srcline >> 4;
		if (by >= h)
			continue;

		srcline &= 0xf;
		if (fy)
			srcline = 15 - srcline;

		if (sp->shadowMode)
			line_has_shadow = 1;

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
		s_mlc_spr_calls++;
		s_mlc_tile_calls += (uint64_t)w;
#endif

		INT32 row_base;
		if (fx)
			row_base = (fy ? (h - 1 - by) : by) * w + (w - 1);
		else
			row_base = (fy ? (h - 1 - by) : by) * w;
		INT32 bx_step = fx ? -1 : 1;

		for (INT32 bx = 0; bx < w; bx++)
		{
			INT32 realxbase = xbase + bx * xinc;
			INT32 tile_w = (xs * 16 + (realxbase & 0xffff)) >> 16;
			if (!tile_w)
				continue;
			INT32 sx = realxbase >> 16;
			INT32 ex = sx + tile_w;
			INT32 x0 = (sx < clip0) ? clip0 : sx;
			INT32 x1 = (ex > clip1_p1) ? clip1_p1 : ex;
			if (x0 >= x1)
			{
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
				s_mlc_tile_skipped++;
#endif
				continue;
			}
			if (!(sp->shadowMode && alphaMode) && mlc_span_occluded(pri, x0, x1))
			{
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
				s_mlc_tile_skipped++;
#endif
				continue;
			}

			INT32 count = row_base + bx * bx_step;
			INT32 tile = sprite + count;
			INT32 tile2 = sprite2 + count;
			INT32 colorOffset = 0;

			if (blockIsTilemapIndex)
			{
				if (useIndicesInRom)
				{
					const UINT8 *ptr = rawrom + (tile * 2);
					tile = ptr[0] | (ptr[1] << 8);
					if (sp->use8bppMode)
					{
						const UINT8 *ptr2 = rawrom + (tile2 * 2);
						tile2 = ptr2[0] | (ptr2[1] << 8);
					}
					else
					{
						tile2 = 0;
					}
					if (tileFormat)
					{
						colorOffset = (tile & 0xf000) >> 12;
						tile = (tile & 0x0fff) | hibits;
						tile2 = (tile2 & 0x0fff) | hibits;
					}
					else
					{
						tile = (tile & 0xffff) | (hibits << 2);
						tile2 = (tile2 & 0xffff) | (hibits << 2);
					}
				}
				else
				{
					tile = mlc_vram_rd32(&m_mlc_vram[tile & 0x7fff]) & 0xffff;
					if (tileFormat)
					{
						colorOffset = (tile & 0xf000) >> 12;
						tile = (tile & 0x0fff) | hibits;
					}
					else
					{
						tile = (tile & 0xffff) | (hibits << 2);
					}
					tile2 = 0;
				}
			}

			mlc_drawgfxzoomline(dest, pri, sx, tile_w, x0, x1,
				(UINT32)tile, (UINT32)tile2, (UINT32)(sp->color + colorOffset),
				fx, 0, sp->use8bppMode, srcline, sp->shadowMode, alphaMode, &open_px);
			if (open_px <= 0)
				break;
		}
	}

	// if needed, apply shadow/hilite to this line
	if (line_has_shadow)
	{
		for (INT32 x = 0; x < nScreenWidth; x++)
		{
			switch (pri[x] & 3)
			{
				case 1: dest[x] |= 0x800; break;	// shadow
				case 2: dest[x] |= 0x1000; break;	// hilite
			}
		}
	}
}

static INT32 DrvDraw()
{
	if (DrvRecalc) {
		for (INT32 i = 0; i < 0x2000; i+=4) {
			palette_write(i);
		}
		DrvRecalc = 0;
	}

	BurnTransferCopy(DrvPalette);

	return 0;
}

static INT32 DrvFrame()
{
	if (DrvReset) {
		DrvDoReset();
	}

	{
		memset (DrvInputs, 0xff, 3 * sizeof(UINT32));

		for (INT32 i = 0; i < 32; i++) {
			DrvInputs[0] ^= (DrvJoy1[i] & 1) << i;
			DrvInputs[1] ^= (DrvJoy2[i] & 1) << i;
			DrvInputs[2] ^= (DrvJoy3[i] & 1) << i;
		}
	}

	BurnTransferClear();
	build_sprite_list();

	INT32 nInterleave = 256;
	INT32 nCyclesTotal = (use_sh2 ? 21000000 : 14000000) / 58;
	INT32 nCyclesDone = 0;

	(use_sh2) ? Sh2NewFrame() : ArmNewFrame();

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
	uint64_t t_cpu = 0, t_draw = 0, t_snd = 0, t_xfer = 0;
	s_mlc_active_spr_sum += (uint64_t)s_mlc_sprite_count;
#endif

	const INT32 slice_cycles = nCyclesTotal / nInterleave;

	for (INT32 i = 0; i < nInterleave; i++)
	{
		global_scanline = ((i > 0) ? i - 1 : 0);
		INT32 irq_fired = 0;

		if (global_scanline == scanline_timer) {
			if (use_sh2) {
				Sh2SetIRQLine(1, CPU_IRQSTATUS_ACK);
			} else {
				ArmSetIRQLine(ARM_IRQ_LINE, CPU_IRQSTATUS_ACK);
			}
			scanline_timer = ~0;
			irq_fired = 1;
		}

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
		uint64_t t0 = mlc_now_us();
#endif
		if (use_sh2) {
			INT32 skipped = 0;
			if (!irq_fired && s_mlc_sh2_wait_lo >= 0 && DrvPrgRAM[s_mlc_sh2_wait_flag] != 0) {
				UINT32 spc = Sh2GetPC(0) & 0x000fffffu;
				if ((INT32)spc >= s_mlc_sh2_wait_lo && (INT32)spc <= s_mlc_sh2_wait_hi) {
					nCyclesDone += slice_cycles;
					skipped = 1;
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
					s_mlc_sh2_skipped_slices++;
#endif
				}
			}
			if (!skipped) {
				nCyclesDone += Sh2Run(slice_cycles);
			}
		} else {
			nCyclesDone += ArmRun(slice_cycles);
		}
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
		uint64_t t1 = mlc_now_us();
		t_cpu += (t1 - t0);
#endif

		if (i >= 8 && i < 248) draw_sprites(i);
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
		if (i >= 8 && i < 248) t_draw += (mlc_now_us() - t1);
#endif
	}

#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
	uint64_t ts0 = mlc_now_us();
#endif
	if (pBurnSoundOut) {
		YMZ280BRender(pBurnSoundOut, nBurnSoundLen);
	}
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
	uint64_t ts1 = mlc_now_us();
	t_snd = ts1 - ts0;
#endif

	if (pBurnDraw) {
		DrvDraw();
	}
#if defined(__PSL1GHT__) && DECOMLC_PERF_LOG
	t_xfer = mlc_now_us() - ts1;
	s_mlc_frames++;
	s_mlc_cpu_us += t_cpu;
	s_mlc_draw_us += t_draw;
	s_mlc_snd_us += t_snd;
	s_mlc_xfer_us += t_xfer;
#endif

	memcpy (DrvSprBuf, DrvSprRAM, 0x1800);

	return 0;
}

static INT32 DrvScan(INT32 nAction, INT32 *pnMin)
{
	struct BurnArea ba;
	
	if (pnMin != NULL) {
		*pnMin = 0x029707;
	}

	if (nAction & ACB_MEMORY_RAM) {
		memset(&ba, 0, sizeof(ba));
		ba.Data	  = AllRam;
		ba.nLen	  = RamEnd-AllRam;
		ba.szName = "All Ram";
		BurnAcb(&ba);
	}

	if (nAction & ACB_DRIVER_DATA) {
		(use_sh2) ? Sh2Scan(nAction) : ArmScan(nAction);

		deco_146_104_scan();

		EEPROMScan(nAction, pnMin);

		YMZ280BScan(nAction, pnMin);

		SCAN_VAR(scanline_timer);
	}

	return 0;
}


// Avengers In Galactic Storm (US/Europe 1.0)

static struct BurnRomInfo avengrgsRomDesc[] = {
	{ "sf_00-0.7k",			0x080000, 0x7d20e2df, 1 | BRF_PRG | BRF_ESS }, //  0 SH2 Code
	{ "sf_01-0.7l",			0x080000, 0xf37c0a01, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcg-00.1j",			0x200000, 0x99129d9a, 2 | BRF_GRA },           //  2 Sprites
	{ "mcg-02.1f",			0x200000, 0x29af9866, 2 | BRF_GRA },           //  3
	{ "mcg-01.1d",			0x200000, 0x3638861b, 2 | BRF_GRA },           //  4
	{ "mcg-03.7m",			0x200000, 0x4a0c965f, 2 | BRF_GRA },           //  5
	{ "mcg-08.7p",			0x200000, 0xc253943e, 2 | BRF_GRA },           //  6
	{ "mcg-09.7n",			0x200000, 0x8fb9870b, 2 | BRF_GRA },           //  7
	{ "mcg-04.3j",			0x200000, 0xa4954c0e, 2 | BRF_GRA },           //  8
	{ "mcg-06.3f",			0x200000, 0x01571cf6, 2 | BRF_GRA },           //  9
	{ "mcg-05.3d",			0x200000, 0x182c2b49, 2 | BRF_GRA },           // 10
	{ "mcg-07.8m",			0x200000, 0xd09a3635, 2 | BRF_GRA },           // 11
	{ "mcg-10.8p",			0x200000, 0x1383f524, 2 | BRF_GRA },           // 12
	{ "mcg-11.8n",			0x200000, 0x8f7fc281, 2 | BRF_GRA },           // 13

	{ "sf_02-0.6j",			0x080000, 0xc98585dd, 3 | BRF_GRA },           // 14 Sprite Look-up Table

	{ "mcg-12.5a",			0x200000, 0xbef9b28f, 4 | BRF_GRA },           // 15 YMZ280b Samples
	{ "mcg-13.9k",			0x200000, 0x92301551, 4 | BRF_GRA },           // 16
	{ "mcg-14.6a",			0x200000, 0xc0d8b5f0, 4 | BRF_GRA },           // 17

	{ "avengrgs.nv",		0x000080, 0xc0e84b4e, 5 | BRF_PRG }, // 18 Default Settings
};

STD_ROM_PICK(avengrgs)
STD_ROM_FN(avengrgs)

static INT32 AvengrgsInit()
{
	return CommonArmInit(3);
}

struct BurnDriver BurnDrvAvengrgs = {
	"avengrgs", NULL, NULL, NULL, "1995",
	"Avengers In Galactic Storm (US/Europe 1.0)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_HISCORE_SUPPORTED, 4, HARDWARE_PREFIX_DATAEAST, GBF_VSFIGHT, 0,
	NULL, avengrgsRomInfo, avengrgsRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	AvengrgsInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Avengers In Galactic Storm (Japan 1.2)

static struct BurnRomInfo avengrgsjRomDesc[] = {
	{ "sd_00-2.7k",			0x080000, 0x136be46a, 1 | BRF_PRG | BRF_ESS }, //  0 SH2 Code
	{ "sd_01-2.7l",			0x080000, 0x9d87f576, 1 | BRF_PRG | BRF_ESS }, //  1
	
	{ "mcg-00.1j",			0x200000, 0x99129d9a, 2 | BRF_GRA },           //  2 Sprites
	{ "mcg-02.1f",			0x200000, 0x29af9866, 2 | BRF_GRA },           //  3
	{ "mcg-01.1d",			0x200000, 0x3638861b, 2 | BRF_GRA },           //  4
	{ "mcg-03.7m",			0x200000, 0x4a0c965f, 2 | BRF_GRA },           //  5
	{ "mcg-08.7p",			0x200000, 0xc253943e, 2 | BRF_GRA },           //  6
	{ "mcg-09.7n",			0x200000, 0x8fb9870b, 2 | BRF_GRA },           //  7
	{ "mcg-04.3j",			0x200000, 0xa4954c0e, 2 | BRF_GRA },           //  8
	{ "mcg-06.3f",			0x200000, 0x01571cf6, 2 | BRF_GRA },           //  9
	{ "mcg-05.3d",			0x200000, 0x182c2b49, 2 | BRF_GRA },           // 10
	{ "mcg-07.8m",			0x200000, 0xd09a3635, 2 | BRF_GRA },           // 11
	{ "mcg-10.8p",			0x200000, 0x1383f524, 2 | BRF_GRA },           // 12
	{ "mcg-11.8n",			0x200000, 0x8f7fc281, 2 | BRF_GRA },           // 13

	{ "sd_02-0.6j",			0x080000, 0x24fc2b3c, 3 | BRF_GRA },           // 14 Sprite Look-up Table

	{ "mcg-12.5a",			0x200000, 0xbef9b28f, 4 | BRF_GRA },           // 15 YMZ280b Samples
	{ "mcg-13.9k",			0x200000, 0x92301551, 4 | BRF_GRA },           // 16
	{ "mcg-14.6a",			0x200000, 0xc0d8b5f0, 4 | BRF_GRA },           // 17

	{ "avengrgsj.nv",		0x000080, 0x7ea70843, 5 | BRF_PRG }, // 18 Default Settings
};

STD_ROM_PICK(avengrgsj)
STD_ROM_FN(avengrgsj)

struct BurnDriver BurnDrvAvengrgsj = {
	"avengrgsj", "avengrgs", NULL, NULL, "1995",
	"Avengers In Galactic Storm (Japan 1.2)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_HISCORE_SUPPORTED, 4, HARDWARE_PREFIX_DATAEAST, GBF_VSFIGHT, 0,
	NULL, avengrgsjRomInfo, avengrgsjRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	AvengrgsInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};

// Avengers In Galactic Storm (Playable Boss)
// https://www.romhacking.net/hacks/7050/

static struct BurnRomInfo avengrgsbhRomDesc[] = {
	{ "sfbh_00-0.7k",			0x080000, 0x83eae27c, 1 | BRF_PRG | BRF_ESS }, //  0 SH2 Code
	{ "sfbh_01-0.7l",			0x080000, 0x6ef1380a, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcg-00.1j",				0x200000, 0x99129d9a, 2 | BRF_GRA },           //  2 Sprites
	{ "mcg-02.1f",				0x200000, 0x29af9866, 2 | BRF_GRA },           //  3
	{ "mcg-01.1d",				0x200000, 0x3638861b, 2 | BRF_GRA },           //  4
	{ "mcg-03.7m",				0x200000, 0x4a0c965f, 2 | BRF_GRA },           //  5
	{ "mcg-08.7p",				0x200000, 0xc253943e, 2 | BRF_GRA },           //  6
	{ "mcg-09.7n",				0x200000, 0x8fb9870b, 2 | BRF_GRA },           //  7
	{ "mcg-04.3j",				0x200000, 0xa4954c0e, 2 | BRF_GRA },           //  8
	{ "mcg-06.3f",				0x200000, 0x01571cf6, 2 | BRF_GRA },           //  9
	{ "mcg-05.3d",				0x200000, 0x182c2b49, 2 | BRF_GRA },           // 10
	{ "mcg-07.8m",				0x200000, 0xd09a3635, 2 | BRF_GRA },           // 11
	{ "mcg-10.8p",				0x200000, 0x1383f524, 2 | BRF_GRA },           // 12
	{ "mcg-11.8n",				0x200000, 0x8f7fc281, 2 | BRF_GRA },           // 13

	{ "sf_02-0.6j",				0x080000, 0xc98585dd, 3 | BRF_GRA },           // 14 Sprite Look-up Table

	{ "mcg-12.5a",				0x200000, 0xbef9b28f, 4 | BRF_GRA },           // 15 YMZ280b Samples
	{ "mcg-13.9k",				0x200000, 0x92301551, 4 | BRF_GRA },           // 16
	{ "mcg-14.6a",				0x200000, 0xc0d8b5f0, 4 | BRF_GRA },           // 17

	{ "avengrgs.nv",			0x000080, 0xc0e84b4e, 5 | BRF_PRG }, // 18 Default Settings
};

STD_ROM_PICK(avengrgsbh)
STD_ROM_FN(avengrgsbh)

struct BurnDriver BurnDrvAvengrgsbh = {
	"avengrgsbh", "avengrgs", NULL, NULL, "2022",
	"Avengers In Galactic Storm (Playable Boss, Hack)\0", NULL, "hack", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_HACK, 4, HARDWARE_PREFIX_DATAEAST, GBF_VSFIGHT, 0,
	NULL, avengrgsbhRomInfo, avengrgsbhRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	AvengrgsInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};

// Skull Fang (Europe 1.13)

static struct BurnRomInfo skullfngRomDesc[] = {
	{ "sw00-0.2a",			0x080000, 0x9658d9ce, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sw01-0.2b",			0x080000, 0xc0d83d14, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mch-00.2e",			0x200000, 0xd5cc4238, 2 | BRF_GRA },           //  2 Sprites
	{ "mch-01.8m",			0x200000, 0xd37cf0cd, 2 | BRF_GRA },           //  3
	{ "mch-02.4e",			0x200000, 0x4046314d, 2 | BRF_GRA },           //  4
	{ "mch-03.10m",			0x200000, 0x1dea8f6c, 2 | BRF_GRA },           //  5
	{ "mch-04.6e",			0x200000, 0x4869dfe8, 2 | BRF_GRA },           //  6
	{ "mch-05.11m",			0x200000, 0xef0b54ba, 2 | BRF_GRA },           //  7

	{ "sw02-0.6h",			0x080000, 0x0d3ae757, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mch-06.6a",			0x200000, 0xb2efe4ae, 4 | BRF_SND },           //  9 YMZ280b Samples
	{ "mch-07.11j",			0x200000, 0xbc1a50a1, 4 | BRF_SND },           // 10

	{ "skullfng.eeprom",		0x000080, 0x240d882e, 5 | BRF_PRG }, // 11 Default Settings
};

STD_ROM_PICK(skullfng)
STD_ROM_FN(skullfng)

static INT32 SkullfngInit()
{
	return CommonArmInit(0);
}

struct BurnDriver BurnDrvSkullfng = {
	"skullfng", NULL, NULL, NULL, "1996",
	"Skull Fang (Europe 1.13)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 4, HARDWARE_PREFIX_DATAEAST, GBF_VERSHOOT, 0,
	NULL, skullfngRomInfo, skullfngRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	SkullfngInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	240, 320, 3, 4
};


// Skull Fang - Kuhga Gaiden (Japan 1.09)

static struct BurnRomInfo skullfngjRomDesc[] = {
	{ "sh00-0.2a",			0x080000, 0xe50358e8, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sh01-0.2b",			0x080000, 0x2c288bcc, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mch-00.2e",			0x200000, 0xd5cc4238, 2 | BRF_GRA },           //  2 Sprites
	{ "mch-01.8m",			0x200000, 0xd37cf0cd, 2 | BRF_GRA },           //  3
	{ "mch-02.4e",			0x200000, 0x4046314d, 2 | BRF_GRA },           //  4
	{ "mch-03.10m",			0x200000, 0x1dea8f6c, 2 | BRF_GRA },           //  5
	{ "mch-04.6e",			0x200000, 0x4869dfe8, 2 | BRF_GRA },           //  6
	{ "mch-05.11m",			0x200000, 0xef0b54ba, 2 | BRF_GRA },           //  7

	{ "sh02-0.6h",			0x080000, 0x0d3ae757, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mch-06.6a",			0x200000, 0xb2efe4ae, 4 | BRF_GRA },           //  9 YMZ280b Samples
	{ "mch-07.11j",			0x200000, 0xbc1a50a1, 4 | BRF_GRA },           // 10

	{ "skullfng.eeprom",		0x000080, 0x240d882e, 5 | BRF_PRG }, // 11 Default Settings
};

STD_ROM_PICK(skullfngj)
STD_ROM_FN(skullfngj)

struct BurnDriver BurnDrvSkullfngj = {
	"skullfngj", "skullfng", NULL, NULL, "1996",
	"Skull Fang - Kuhga Gaiden (Japan 1.09)\0", NULL, "Data East Corporation", "Miscellaneous",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 4, HARDWARE_PREFIX_DATAEAST, GBF_VERSHOOT, 0,
	NULL, skullfngjRomInfo, skullfngjRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	SkullfngInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	240, 320, 3, 4
};


// Skull Fang - Kuhga Gaiden (Asia 1.13)

static struct BurnRomInfo skullfngaRomDesc[] = {
	{ "sx00-0.2a",			0x080000, 0x749c0972, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sx01-0.2b",			0x080000, 0x61ae7dc3, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mch-00.2e",			0x200000, 0xd5cc4238, 2 | BRF_GRA },           //  2 Sprites
	{ "mch-01.8m",			0x200000, 0xd37cf0cd, 2 | BRF_GRA },           //  3
	{ "mch-02.4e",			0x200000, 0x4046314d, 2 | BRF_GRA },           //  4
	{ "mch-03.10m",			0x200000, 0x1dea8f6c, 2 | BRF_GRA },           //  5
	{ "mch-04.6e",			0x200000, 0x4869dfe8, 2 | BRF_GRA },           //  6
	{ "mch-05.11m",			0x200000, 0xef0b54ba, 2 | BRF_GRA },           //  7

	{ "sx02-0.6h",			0x080000, 0x0d3ae757, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mch-06.6a",			0x200000, 0xb2efe4ae, 4 | BRF_GRA },           //  9 YMZ280b Samples
	{ "mch-07.11j",			0x200000, 0xbc1a50a1, 4 | BRF_GRA },           // 10

	{ "skullfng.eeprom",		0x000080, 0x240d882e, 5 | BRF_PRG }, // 11 Default Settings
};

STD_ROM_PICK(skullfnga)
STD_ROM_FN(skullfnga)

struct BurnDriver BurnDrvSkullfnga = {
	"skullfnga", "skullfng", NULL, NULL, "1996",
	"Skull Fang - Kuhga Gaiden (Asia 1.13)\0", NULL, "Data East Corporation", "Miscellaneous",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE | BDF_ORIENTATION_VERTICAL | BDF_HISCORE_SUPPORTED, 4, HARDWARE_PREFIX_DATAEAST, GBF_VERSHOOT, 0,
	NULL, skullfngaRomInfo, skullfngaRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	SkullfngInit, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	240, 320, 3, 4
};


// Stadium Hero '96 (Europe, EAJ)

static struct BurnRomInfo stadhr96RomDesc[] = {
	{ "sh-eaj.2a",			0x080000, 0x10d1496a, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sh-eaj.2b",			0x080000, 0x608a9144, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcm-00.2e",			0x400000, 0xc1919c3c, 2 | BRF_GRA },           //  2 Sprites
	{ "mcm-01.8m",			0x400000, 0x2255d47d, 2 | BRF_GRA },           //  3
	{ "mcm-02.4e",			0x400000, 0x38c39822, 2 | BRF_GRA },           //  4
	{ "mcm-03.10m",			0x400000, 0x4bd84ca7, 2 | BRF_GRA },           //  5
	{ "mcm-04.6e",			0x400000, 0x7c0bd84c, 2 | BRF_GRA },           //  6
	{ "mcm-05.11m",			0x400000, 0x476f03d7, 2 | BRF_GRA },           //  7

	{ "sh-eaf.6h",			0x080000, 0xf074a5c8, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mcm-06.6a",			0x400000, 0xfbc178f3, 4 | BRF_GRA },           //  9 YMZ280b Samples

	{ "eeprom-stadhr96.bin",	0x000080, 0x77861793, 5 | BRF_PRG }, // 10 Default Settings
};

STD_ROM_PICK(stadhr96)
STD_ROM_FN(stadhr96)

static INT32 Stadhr96Init()
{
	return CommonArmInit(1);
}

struct BurnDriver BurnDrvStadhr96 = {
	"stadhr96", NULL, NULL, NULL, "1996",
	"Stadium Hero '96 (Europe, EAJ, Tuning license)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, stadhr96RomInfo, stadhr96RomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Stadhr96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Stadium Hero '96 (USA, EAH)

static struct BurnRomInfo stadhr96uRomDesc[] = {
	{ "eah00-0.2a",			0x080000, 0xf45b2ca0, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "eah01-0.2b",			0x080000, 0x328a2bca, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcm-00.2e",			0x400000, 0xc1919c3c, 2 | BRF_GRA },           //  2 Sprites
	{ "mcm-01.8m",			0x400000, 0x2255d47d, 2 | BRF_GRA },           //  3
	{ "mcm-02.4e",			0x400000, 0x38c39822, 2 | BRF_GRA },           //  4
	{ "mcm-03.10m",			0x400000, 0x4bd84ca7, 2 | BRF_GRA },           //  5
	{ "mcm-04.6e",			0x400000, 0x7c0bd84c, 2 | BRF_GRA },           //  6
	{ "mcm-05.11m",			0x400000, 0x476f03d7, 2 | BRF_GRA },           //  7

	{ "eaf02-0.6h",			0x080000, 0xf95ad7ce, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mcm-06.6a",			0x400000, 0xfbc178f3, 4 | BRF_GRA },           //  9 YMZ280b Samples

	{ "eeprom-stadhr96u.bin",	0x000080, 0x71d796ba, 5 | BRF_PRG }, // 10 Default Settings
};

STD_ROM_PICK(stadhr96u)
STD_ROM_FN(stadhr96u)

struct BurnDriver BurnDrvStadhr96u = {
	"stadhr96u", "stadhr96", NULL, NULL, "1996",
	"Stadium Hero '96 (USA, EAH)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, stadhr96uRomInfo, stadhr96uRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Stadhr96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Stadium Hero '96 (Japan, EAD)

static struct BurnRomInfo stadhr96jRomDesc[] = {
	{ "ead00-4.2a",			0x080000, 0xb0adfc39, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "ead01-4.2b",			0x080000, 0x0b332820, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcm-00.2e",			0x400000, 0xc1919c3c, 2 | BRF_GRA },           //  2 Sprites
	{ "mcm-01.8m",			0x400000, 0x2255d47d, 2 | BRF_GRA },           //  3
	{ "mcm-02.4e",			0x400000, 0x38c39822, 2 | BRF_GRA },           //  4
	{ "mcm-03.10m",			0x400000, 0x4bd84ca7, 2 | BRF_GRA },           //  5
	{ "mcm-04.6e",			0x400000, 0x7c0bd84c, 2 | BRF_GRA },           //  6
	{ "mcm-05.11m",			0x400000, 0x476f03d7, 2 | BRF_GRA },           //  7

	{ "ead02-0.6h",			0x080000, 0xf95ad7ce, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mcm-06.6a",			0x400000, 0xfbc178f3, 4 | BRF_GRA },           //  9 YMZ280b Samples

	{ "eeprom-stadhr96j.bin",	0x000080, 0xcf98098f, 5 | BRF_PRG }, // 10 Default Settings
};

STD_ROM_PICK(stadhr96j)
STD_ROM_FN(stadhr96j)

struct BurnDriver BurnDrvStadhr96j = {
	"stadhr96j", "stadhr96", NULL, NULL, "1996",
	"Stadium Hero '96 (Japan, EAD)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, stadhr96jRomInfo, stadhr96jRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Stadhr96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Stadium Hero '96 (Japan?, EAE)
// currently not working: 'This game board is not compatible with country code of mother board. Do not use, or damage will occur and void warranty of both boards.'
// according to a dumper: 'I ran into this issue a few years ago when I was "updating" some Stadium heros 96 boards to English. Some converted with an EPROM swap and other gave me the error.
// It wound up being a small serial EEPROM that was added to the PCB(it was socketed IIRC, on the bottom side of the PCB) and when I removed, it booted fine.
// The other SH 96's didn't have this part and was the only difference.

static struct BurnRomInfo stadhr96j2RomDesc[] = {
	{ "eae00-5.2a",		0x080000, 0x902b84e9, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "eae01-5.2b",		0x080000, 0x16245497, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcm-00.2e",		0x400000, 0xc1919c3c, 2 | BRF_GRA },           //  2 Sprites
	{ "mcm-01.8m",		0x400000, 0x2255d47d, 2 | BRF_GRA },           //  3
	{ "mcm-02.4e",		0x400000, 0x38c39822, 2 | BRF_GRA },           //  4
	{ "mcm-03.10m",		0x400000, 0x4bd84ca7, 2 | BRF_GRA },           //  5
	{ "mcm-04.6e",		0x400000, 0x7c0bd84c, 2 | BRF_GRA },           //  6
	{ "mcm-05.11m",		0x400000, 0x476f03d7, 2 | BRF_GRA },           //  7

	{ "eae02-0.6h",		0x080000, 0x57c30ca8, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mcm-06.6a",		0x400000, 0xfbc178f3, 4 | BRF_GRA },           //  9 YMZ280b Samples
};

STD_ROM_PICK(stadhr96j2)
STD_ROM_FN(stadhr96j2)

struct BurnDriver BurnDrvStadhr96j2 = {
	"stadhr96j2", "stadhr96", NULL, NULL, "1996",
	"Stadium Hero '96 (Japan?, EAE)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_NOT_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, stadhr96j2RomInfo, stadhr96j2RomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Stadhr96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Stadium Hero '96 (Korea, Dream Island license)

static struct BurnRomInfo stadhr96kRomDesc[] = {
	{ "sh_kr.2a",		0x080000, 0x5731a89c, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sh_kr.2b",		0x080000, 0x9f43d85a, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mcm-00.2e",		0x400000, 0xc1919c3c, 2 | BRF_GRA },           //  2 Sprites
	{ "mcm-01.8m",		0x400000, 0x2255d47d, 2 | BRF_GRA },           //  3
	{ "mcm-02.4e",		0x400000, 0x38c39822, 2 | BRF_GRA },           //  4
	{ "mcm-03.10m",		0x400000, 0x4bd84ca7, 2 | BRF_GRA },           //  5
	{ "mcm-04.6e",		0x400000, 0x7c0bd84c, 2 | BRF_GRA },           //  6
	{ "mcm-05.11m",		0x400000, 0x476f03d7, 2 | BRF_GRA },           //  7

	{ "eae02-0.6h",		0x080000, 0x57c30ca8, 3 | BRF_GRA },           //  8 Sprite Look-up Table

	{ "mcm-06.6a",		0x400000, 0xfbc178f3, 4 | BRF_GRA },           //  9 YMZ280b Samples
};

STD_ROM_PICK(stadhr96k)
STD_ROM_FN(stadhr96k)

struct BurnDriver BurnDrvStadhr96k = {
	"stadhr96k", "stadhr96", NULL, NULL, "1996",
	"Stadium Hero '96 (Korea, Dream Island license)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, stadhr96kRomInfo, stadhr96kRomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Stadhr96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Hoops '96 (Europe/Asia 2.0)

static struct BurnRomInfo hoops96RomDesc[] = {
	{ "sz00-0.2a",			0x080000, 0x971b4376, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "sz01-0.2b",			0x080000, 0xb9679d7b, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mce-00.2e",			0x200000, 0x11b9bd96, 2 | BRF_GRA },           //  2 Sprites
	{ "mce-01.8m",			0x200000, 0x6817d0c6, 2 | BRF_GRA },           //  3
	{ "mce-02.4e",			0x200000, 0xbe7ff8ba, 2 | BRF_GRA },           //  4
	{ "mce-03.10m",			0x200000, 0x756c282e, 2 | BRF_GRA },           //  5
	{ "mce-04.8n",			0x200000, 0x91da9b4f, 2 | BRF_GRA },           //  6

	{ "rr02-0.6h",			0x020000, 0x9490041c, 3 | BRF_GRA },           //  7 Sprite Look-up Table

	{ "mce-05.6a",			0x400000, 0xe7a9355a, 4 | BRF_GRA },           //  8 YMZ280b Samples

	{ "hoops.nv",			0x000080, 0x67b18457, 5 | BRF_PRG }, //  9 Default Settings
};

STD_ROM_PICK(hoops96)
STD_ROM_FN(hoops96)

static INT32 Hoops96Init()
{
	return CommonArmInit(2);
}

struct BurnDriver BurnDrvHoops96 = {
	"hoops96", NULL, NULL, NULL, "1996",
	"Hoops '96 (Europe/Asia 2.0)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, hoops96RomInfo, hoops96RomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Hoops96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Hoops (Europe/Asia 1.7)

static struct BurnRomInfo hoops95RomDesc[] = {
	{ "hoops.a2",			0x080000, 0x02b8c61a, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "hoops.b2",			0x080000, 0xa1dc3519, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mce-00.2e",			0x200000, 0x11b9bd96, 2 | BRF_GRA },           //  2 Sprites
	{ "mce-01.8m",			0x200000, 0x6817d0c6, 2 | BRF_GRA },           //  3
	{ "mce-02.4e",			0x200000, 0xbe7ff8ba, 2 | BRF_GRA },           //  4
	{ "mce-03.10m",			0x200000, 0x756c282e, 2 | BRF_GRA },           //  5
	{ "mce-04.8n",			0x200000, 0x91da9b4f, 2 | BRF_GRA },           //  6

	{ "rl02-0.6h",			0x020000, 0x9490041c, 3 | BRF_GRA },           //  7 Sprite Look-up Table

	{ "mce-05.6a",			0x400000, 0xe7a9355a, 4 | BRF_GRA },           //  8 YMZ280b Samples

	{ "hoops.nv",			0x000080, 0x67b18457, 5 | BRF_PRG }, //  9 Default Settings
};

STD_ROM_PICK(hoops95)
STD_ROM_FN(hoops95)

struct BurnDriver BurnDrvHoops95 = {
	"hoops95", "hoops96", NULL, NULL, "1995",
	"Hoops (Europe/Asia 1.7)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, hoops95RomInfo, hoops95RomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Hoops96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};


// Dunk Dream '95 (Japan 1.4, EAM)

static struct BurnRomInfo ddream95RomDesc[] = {
	{ "rl00-2.2a",			0x080000, 0x07645092, 1 | BRF_PRG | BRF_ESS }, //  0 Arm Code (Encrypted)
	{ "rl01-2.2b",			0x080000, 0xcfc629fc, 1 | BRF_PRG | BRF_ESS }, //  1

	{ "mce-00.2e",			0x200000, 0x11b9bd96, 2 | BRF_GRA },           //  2 Sprites
	{ "mce-01.8m",			0x200000, 0x6817d0c6, 2 | BRF_GRA },           //  3
	{ "mce-02.4e",			0x200000, 0xbe7ff8ba, 2 | BRF_GRA },           //  4
	{ "mce-03.10m",			0x200000, 0x756c282e, 2 | BRF_GRA },           //  5
	{ "mce-04.8n",			0x200000, 0x91da9b4f, 2 | BRF_GRA },           //  6

	{ "rl02-0.6h",			0x020000, 0x9490041c, 3 | BRF_GRA },           //  7 Sprite Look-up Table

	{ "mce-05.6a",			0x400000, 0xe7a9355a, 4 | BRF_GRA },           //  8 YMZ280b Samples

	{ "hoops.nv",			0x000080, 0x67b18457, 5 | BRF_PRG }, //  9 Default Settings
};

STD_ROM_PICK(ddream95)
STD_ROM_FN(ddream95)

struct BurnDriver BurnDrvDdream95 = {
	"ddream95", "hoops96", NULL, NULL, "1995",
	"Dunk Dream '95 (Japan 1.4, EAM)\0", NULL, "Data East Corporation", "DECO MLC",
	NULL, NULL, NULL, NULL,
	BDF_GAME_WORKING | BDF_CLONE, 2, HARDWARE_PREFIX_DATAEAST, GBF_SPORTSMISC, 0,
	NULL, ddream95RomInfo, ddream95RomName, NULL, NULL, NULL, NULL, MlcInputInfo, NULL,
	Hoops96Init, DrvExit, DrvFrame, DrvDraw, DrvScan, &DrvRecalc, 0x800,
	320, 240, 4, 3
};
