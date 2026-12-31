// pgm2.h - PGM2 (IGS036) platform header for FBNeo
// Covers orleg2, kov2nl, kov3

#pragma once

#include "tiles_generic.h"
#include "arm7/arm7core.h"
#include "arm9_intf.h"
#include "ymz770.h"

// ---------------------------------------------------------------------------
// Memory pointers (allocated in pgm2_run.cpp)
// ---------------------------------------------------------------------------
extern UINT8 *Pgm2IntROM;          // IGS036 internal boot ROM (16 KB at 0x00000000)
extern INT32  Pgm2IntROMLen;
extern UINT8 *Pgm2ArmROM;          // ARM9 code flash (external, at 0x10000000)
extern UINT8 *Pgm2ArmRAM;          // Main RAM (512 KB at 0x20000000)
extern UINT8 *Pgm2SprROM;          // Sprite mask + colour ROM
extern UINT8 *Pgm2TileROM;         // Tilemap/text graphics ROM
extern UINT8 *Pgm2SndROM;          // YMZ774 sample ROM
extern UINT8 *Pgm2PalRAM;          // (legacy, NULL — palette in VidRAM sub-regions)
extern UINT8 *Pgm2VidRAM;          // Combined video RAM block (0x130000 bytes)
extern UINT8 *Pgm2SharedRAM;       // (legacy, NULL — inside VidRAM)
extern UINT8 *Pgm2ExtRAM;          // Battery SRAM (64 KB at 0x02000000)
extern UINT8 *Pgm2Cards[4];          // IC card images (0x108 bytes each, 4 player slots)
extern UINT8 *Pgm2RomBoardRAM;       // RAM/ROM board writable RAM (before ROM area)

extern INT32  Pgm2ArmROMLen;
extern INT32  Pgm2BgROMLen;
extern INT32  Pgm2SprROMLen;
extern INT32  Pgm2TileROMLen;
extern INT32  Pgm2SndROMLen;
extern INT32  Pgm2RomBoardRAMSize;   // size of RAM/ROM board RAM area

// Decryption state
extern INT32  Pgm2RomPreDecrypted;  // 1 = original ROM is pre-decrypted (skip runtime decrypt + mask xor)

// Sprite layout offsets (set by ROM loader, used by pgm2_draw.cpp)
extern INT32  Pgm2MaskROMOffset;   // byte offset in SprROM where mask data starts
extern INT32  Pgm2MaskROMLen;      // total mask data bytes
extern INT32  Pgm2ColourROMOffset; // byte offset in SprROM where colour data starts

// ---------------------------------------------------------------------------
// VidRAM sub-region pointers (set after allocation)
// Match MAME pgm2_map():
//   0x30000000  Sprite OAM        8 KB  (32-bit words, 4 per sprite)
//   0x30020000  BG videoram       8 KB  (32-bit tile entries)
//   0x30040000  FG videoram      24 KB  (32-bit tile entries, 8x8 text)
//   0x30060000  Sprite palette   16 KB  (32-bit xRGB888, 0x1000 entries)
//   0x30080000  BG palette        8 KB  (32-bit xRGB888, 0x800 entries)
//   0x300A0000  TX palette        2 KB  (32-bit xRGB888, 0x200 entries)
//   0x300C0000  Sprite zoom table 512 B (32-bit entries)
//   0x300E0000  Line scroll RAM   1 KB
//   0x30100000  Shared RAM       256 B  (MCU comms)
//   0x30120000  Video registers   64 B
// ---------------------------------------------------------------------------
extern UINT8  *Pgm2SpOAM;      // sprite OAM (raw 32-bit words, little-endian in hardware)
extern UINT8  *Pgm2BgVRAM;     // BG tilemap entries
extern UINT8  *Pgm2FgVRAM;     // FG (text) tilemap entries
extern UINT32 *Pgm2SpPal;      // sprite palette (xRGB888)
extern UINT32 *Pgm2BgPal;      // BG palette (xRGB888)
extern UINT32 *Pgm2TxPal;      // TX/FG palette (xRGB888)
extern UINT32 *Pgm2SpZoom;     // sprite zoom lookup table
extern UINT8  *Pgm2LineRAM;    // per-line X scroll
extern UINT8  *Pgm2SharedRAM2; // MCU shared RAM
extern UINT32 *Pgm2VideoRegs;  // video control registers
extern UINT16 Pgm2VideoReg14Lo;
extern UINT16 Pgm2VideoReg14Hi;
//   VideoRegs[0] = bgscroll (0x30120000) — lo16: X, hi16: Y
//   VideoRegs[2] = fgscroll (0x30120008) — lo16: X, hi16: Y
//   VideoRegs[3] = vidmode  (0x3012000C) — bits[17:16]: 0=320x240, 1=448x224, 2=512x240

// ---------------------------------------------------------------------------
// Input / misc
// ---------------------------------------------------------------------------
extern UINT8 Pgm2InputPort0[32];
extern UINT8 Pgm2InputPort1[32];
extern UINT8 Pgm2Dip[3];     // [0]=DipA, [1]=DipB(Region), [2]=DipC(Cardless)
extern UINT8 Pgm2Reset;

// ---------------------------------------------------------------------------
// Callbacks for game-specific init / reset / scan (set by d_pgm2.cpp)
// ---------------------------------------------------------------------------
extern void (*pPgm2InitCallback)();
extern void (*pPgm2ResetCallback)();
extern INT32 (*pPgm2ScanCallback)(INT32 nAction, INT32 *pnMin);

// ---------------------------------------------------------------------------
// Shared platform functions
// ---------------------------------------------------------------------------
INT32 pgm2Init();
INT32 pgm2Exit();
INT32 pgm2Frame();
INT32 pgm2DoReset();
INT32 pgm2Scan(INT32 nAction, INT32 *pnMin);
void pgm2SetSpeedhack(UINT32 id, UINT32 addr, UINT32 pc1, UINT32 pc2 = 0, UINT32 pc3 = 0, UINT32 pc4 = 0);
void pgm2SetRegionHack(UINT32 address);
void pgm2EnableKov3Module(const UINT8 *key, const UINT8 *sum, UINT32 addrXor, UINT16 dataXor);
void pgm2DisableKov3Module();
void pgm2SetStorageRomIndices(INT32 cardRomIndex, INT32 sramRomIndex);
void pgm2SetArmRomIndex(INT32 armRomIndex);
void pgm2SetCardRomIndex(INT32 slot, INT32 index);
void pgm2SetMaxCardSlots(INT32 count);
INT32 pgm2GetCardRomTemplate(UINT8* buffer, INT32 maxSize);
void pgm2SetRamRomBoard(INT32 ramSize);
void pgm2SetRefreshRate(double hz);

// Per-slot card state (exported for memcard UI)
extern INT32  Pgm2MaxCardSlots;
extern INT32  Pgm2ActiveCardSlot;
extern bool   Pgm2CardInserted[4];

// pgm2_draw.cpp
void pgm2InitDraw();
void pgm2ExitDraw();
INT32 pgm2DoDraw();
void pgm2SnapshotOam();     // call at vblank to snapshot sprite OAM
void pgm2SnapshotScroll();  // call at vblank (before IRQ) to snapshot BG/FG scroll + lineram
void pgm2ScanDraw(INT32 nAction);  // save/restore OAM double-buffer + scroll snapshot

// ---------------------------------------------------------------------------
// PS3 / low-RAM file-backed streaming cache for BG / Sprite Mask / Sprite Colour
// ---------------------------------------------------------------------------
#ifdef __PS3__
#include "ps3_memory_pool.h"
#define PGM2_MEM_LABEL(x) ps3_mem_diag_set_next_label(x)
#else
#define PGM2_MEM_LABEL(x) ((void)0)
#endif

#ifndef PS3_PGM2_FILE_CACHE
#ifdef __PS3__
#define PS3_PGM2_FILE_CACHE 1
#else
#define PS3_PGM2_FILE_CACHE 0
#endif
#endif

#if PS3_PGM2_FILE_CACHE
#define PGM2_PS3_PAGE_SHIFT       14
#define PGM2_PS3_PAGE_SIZE        (1u << PGM2_PS3_PAGE_SHIFT)
#define PGM2_PS3_PAGE_MASK        (PGM2_PS3_PAGE_SIZE - 1u)

#ifdef __PSL1GHT__
/* 4-way set-associative tree-PLRU + RSX VRAM backing (COL 128 + MASK 64 MiB):
 * XDR caches rebalanced to BG=4 + MASK=4 + COL=16 + SND=16 = 40 MiB (~18 MiB XDR headroom). */
#define PGM2_PS3_BG_CACHE_PAGES   256
#define PGM2_PS3_MASK_CACHE_PAGES 256
#define PGM2_PS3_COL_CACHE_PAGES  1024
#define PGM2_PS3_SND_CACHE_PAGES  1024
#else
#define PGM2_PS3_BG_CACHE_PAGES   128
#define PGM2_PS3_MASK_CACHE_PAGES 512
#define PGM2_PS3_COL_CACHE_PAGES  2048
#define PGM2_PS3_SND_CACHE_PAGES  1024
#endif

#define PGM2_PS3_BG_CACHE_MASK    (PGM2_PS3_BG_CACHE_PAGES - 1u)
#define PGM2_PS3_BG_SET_MASK      ((PGM2_PS3_BG_CACHE_PAGES >> 2) - 1u)
#define PGM2_PS3_MASK_CACHE_MASK  (PGM2_PS3_MASK_CACHE_PAGES - 1u)
#define PGM2_PS3_MASK_SET_MASK    ((PGM2_PS3_MASK_CACHE_PAGES >> 2) - 1u)
#define PGM2_PS3_COL_CACHE_MASK   (PGM2_PS3_COL_CACHE_PAGES - 1u)
#define PGM2_PS3_COL_SET_MASK     ((PGM2_PS3_COL_CACHE_PAGES >> 2) - 1u)

extern UINT8 *Pgm2BgPageCache;
extern INT32  Pgm2BgPageTag[PGM2_PS3_BG_CACHE_PAGES];
extern UINT8  Pgm2BgSetLru[PGM2_PS3_BG_CACHE_PAGES >> 2];
extern INT32  nPgm2BgFileCacheActive;

extern UINT8 *Pgm2MaskPageCache;
extern INT32  Pgm2MaskPageTag[PGM2_PS3_MASK_CACHE_PAGES];
extern UINT8  Pgm2MaskSetLru[PGM2_PS3_MASK_CACHE_PAGES >> 2];
extern INT32  nPgm2MaskFileCacheActive;

extern UINT8 *Pgm2ColPageCache;
extern INT32  Pgm2ColPageTag[PGM2_PS3_COL_CACHE_PAGES];
extern UINT8  Pgm2ColSetLru[PGM2_PS3_COL_CACHE_PAGES >> 2];
extern INT32  nPgm2ColFileCacheActive;

#define PGM2_PS3_SND_CACHE_MASK   (PGM2_PS3_SND_CACHE_PAGES - 1u)
#define PGM2_PS3_SND_SET_MASK     ((PGM2_PS3_SND_CACHE_PAGES >> 2) - 1u)
extern UINT8 *Pgm2SndPageCache;
extern INT32  Pgm2SndPageTag[PGM2_PS3_SND_CACHE_PAGES];
extern UINT8  Pgm2SndSetLru[PGM2_PS3_SND_CACHE_PAGES >> 2];
extern INT32  nPgm2SndFileCacheActive;
extern UINT8 *Pgm2SndHdrBuf;
extern UINT32 Pgm2SndHdrLen;
extern UINT8 *Pgm2SndTailBuf;
extern UINT32 Pgm2SndTailStart;
extern UINT32 Pgm2SndTailLen;

UINT32 pgm2_ps3_bg_cache_miss(UINT32 page);
UINT32 pgm2_ps3_mask_cache_miss(UINT32 page);
UINT32 pgm2_ps3_col_cache_miss(UINT32 page);
UINT32 pgm2_ps3_snd_cache_miss(UINT32 page);

static inline UINT32 pgm2_ps3_cache_slot4(const INT32 *tags, UINT8 *set_lru, UINT32 set_mask, UINT32 page, UINT32 (*miss_fn)(UINT32))
{
	UINT32 set = page & set_mask;
	UINT32 base = set << 2;
	if (__builtin_expect(tags[base + 0u] == (INT32)page, 1)) {
		set_lru[set] = (UINT8)((set_lru[set] & ~0x3u) | 0x3u);
		return base + 0u;
	}
	if (__builtin_expect(tags[base + 1u] == (INT32)page, 1)) {
		set_lru[set] = (UINT8)((set_lru[set] & ~0x3u) | 0x1u);
		return base + 1u;
	}
	if (tags[base + 2u] == (INT32)page) {
		set_lru[set] = (UINT8)((set_lru[set] & ~0x5u) | 0x4u);
		return base + 2u;
	}
	if (tags[base + 3u] == (INT32)page) {
		set_lru[set] = (UINT8)(set_lru[set] & ~0x5u);
		return base + 3u;
	}
	return miss_fn(page);
}

static inline const UINT8 *pgm2_ps3_bg_row_ptr(UINT32 offset)
{
	UINT32 page = offset >> PGM2_PS3_PAGE_SHIFT;
	UINT32 slot = pgm2_ps3_cache_slot4(Pgm2BgPageTag, Pgm2BgSetLru, PGM2_PS3_BG_SET_MASK, page, pgm2_ps3_bg_cache_miss);
	return Pgm2BgPageCache + (slot << PGM2_PS3_PAGE_SHIFT) + (offset & PGM2_PS3_PAGE_MASK);
}

static inline UINT8 pgm2_ps3_mask_read8(UINT32 offset)
{
	UINT32 page = offset >> PGM2_PS3_PAGE_SHIFT;
	UINT32 slot = pgm2_ps3_cache_slot4(Pgm2MaskPageTag, Pgm2MaskSetLru, PGM2_PS3_MASK_SET_MASK, page, pgm2_ps3_mask_cache_miss);
	return Pgm2MaskPageCache[(slot << PGM2_PS3_PAGE_SHIFT) + (offset & PGM2_PS3_PAGE_MASK)];
}

static inline UINT32 pgm2_ps3_mask_read32(UINT32 offset, UINT32 mask_mask)
{
	if (__builtin_expect((offset & PGM2_PS3_PAGE_MASK) <= PGM2_PS3_PAGE_SIZE - 4u, 1)) {
		UINT32 page = offset >> PGM2_PS3_PAGE_SHIFT;
		UINT32 slot = pgm2_ps3_cache_slot4(Pgm2MaskPageTag, Pgm2MaskSetLru, PGM2_PS3_MASK_SET_MASK, page, pgm2_ps3_mask_cache_miss);
		const UINT8 *p = Pgm2MaskPageCache + (slot << PGM2_PS3_PAGE_SHIFT) + (offset & PGM2_PS3_PAGE_MASK);
		return ((UINT32)p[0] << 24) | ((UINT32)p[1] << 16) | ((UINT32)p[2] << 8) | (UINT32)p[3];
	}
	return ((UINT32)pgm2_ps3_mask_read8((offset + 0u) & mask_mask) << 24)
		| ((UINT32)pgm2_ps3_mask_read8((offset + 1u) & mask_mask) << 16)
		| ((UINT32)pgm2_ps3_mask_read8((offset + 2u) & mask_mask) << 8)
		| (UINT32)pgm2_ps3_mask_read8((offset + 3u) & mask_mask);
}

static inline UINT8 pgm2_ps3_col_read(UINT32 offset)
{
	UINT32 page = offset >> PGM2_PS3_PAGE_SHIFT;
	UINT32 slot = pgm2_ps3_cache_slot4(Pgm2ColPageTag, Pgm2ColSetLru, PGM2_PS3_COL_SET_MASK, page, pgm2_ps3_col_cache_miss);
	return Pgm2ColPageCache[(slot << PGM2_PS3_PAGE_SHIFT) + (offset & PGM2_PS3_PAGE_MASK)];
}

static inline UINT8 pgm2_ps3_snd_read8(UINT32 offset)
{
	if (__builtin_expect(Pgm2SndTailBuf != NULL && offset >= Pgm2SndTailStart, 0)) {
		UINT32 rel = offset - Pgm2SndTailStart;
		if (__builtin_expect(rel < Pgm2SndTailLen, 1))
			return Pgm2SndTailBuf[rel];
	}
	if (__builtin_expect(Pgm2SndHdrBuf != NULL && offset < Pgm2SndHdrLen, 0)) {
		return Pgm2SndHdrBuf[offset];
	}
	UINT32 page = offset >> PGM2_PS3_PAGE_SHIFT;
	UINT32 slot = pgm2_ps3_cache_slot4(Pgm2SndPageTag, Pgm2SndSetLru, PGM2_PS3_SND_SET_MASK, page, pgm2_ps3_snd_cache_miss);
	return Pgm2SndPageCache[(slot << PGM2_PS3_PAGE_SHIFT) + (offset & PGM2_PS3_PAGE_MASK)];
}
#else
#define nPgm2BgFileCacheActive   0
#define nPgm2MaskFileCacheActive 0
#define nPgm2ColFileCacheActive  0
#define nPgm2SndFileCacheActive  0
#endif

bool pgm2TryLoadSprCaches(
	INT32 bgIdx0,   INT32 bgIdx1,   INT32 bgLen,
	INT32 maskIdx0, INT32 maskIdx1, INT32 maskLen,
	INT32 colIdx0,  INT32 colIdx1,  INT32 colLen,
	bool maskSwapEndian32Only = false);
bool pgm2TryLoadSprCachesMultiCol(
	INT32 bgIdx0,   INT32 bgIdx1,   INT32 bgLen,
	INT32 maskIdx0, INT32 maskIdx1, INT32 maskLen,
	INT32 col0Idx0, INT32 col0Idx1, INT32 col0Len,
	INT32 col2Idx0, INT32 col2Idx1, INT32 col2Off, INT32 col2Len,
	INT32 colTotalLen,
	bool maskSwapEndian32Only = false);
bool pgm2TryLoadSndCache(INT32 sndIdx, INT32 sndLen, bool rawNoSwap = false, INT32 sndIdx1 = -1);
int  pgm2_worker_is_ready();
void pgm2_worker_reset_stats();
void pgm2_worker_get_stats(uint64_t *frames, uint64_t *tot_us, uint64_t *max_us, uint32_t *slow, uint64_t *wait_us);
