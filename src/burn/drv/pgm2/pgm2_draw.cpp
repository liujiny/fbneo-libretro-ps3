// PGM2 Draw - Video rendering (IGS037 video chip)
// Direct pixel rendering: sprites, BG 32x32 tiles (7bpp), FG 8x8 tiles (4bpp)
// Based on MAME pgm2_v.cpp (David Haywood) adapted to FBNeo conventions
// API: pgm2InitDraw / pgm2ExitDraw / pgm2DoDraw / pgm2SnapshotOam / pgm2SnapshotScroll / pgm2ScanDraw

#include "pgm2.h"
#include "burnint.h"

// ---------------------------------------------------------------------------
// Internal sprite render buffer
//   0x8000 = transparent
//   bit 12 = priority (1=behind BG, 0=in front of BG)
//   bits 11:0 = direct index into Pgm2SpPal[]
// ---------------------------------------------------------------------------
#define PGM2_SPRBUF_W   512
#define PGM2_SPRBUF_H   240

static UINT16 *Pgm2SpriteBuf = NULL;

// OAM double-buffer (8KB snapshot taken at vblank)
#define OAM_SNAPSHOT_SIZE  0x2000
static UINT8  OamSnapshot[OAM_SNAPSHOT_SIZE];

// Scroll/lineram snapshot (captured at vblank before IRQ fires)
#define LINERAM_SNAPSHOT_SIZE 0x400
static UINT8  SnapLineRAM[LINERAM_SNAPSHOT_SIZE];
static UINT32 SnapBgScroll;    // VideoRegs[0] at 0x30120000
static UINT32 SnapFgScroll;    // VideoRegs[2] at 0x30120008
static UINT32 SnapVidMode;     // VideoRegs[3] at 0x3012000C

// ROM geometry cached at init
static UINT32 nSprMaskBase;    // byte offset in SprROM where mask data starts
static UINT32 nSprMaskLen;     // total mask data bytes
static UINT32 nSprColBase;     // byte offset in SprROM where colour data starts
static UINT32 nSprColLen;      // total colour data bytes
static UINT32 nBgRomLen;       // BG tile ROM length

static UINT16 s_sp_pal16[4096];
static UINT16 s_bg_pal16[2048];
static UINT16 s_tx_pal16[512];

static const UINT8  *s_draw_oam      = OamSnapshot;
static const UINT8  *s_draw_lineram  = SnapLineRAM;
static UINT32        s_draw_bgscroll = 0;
static UINT32        s_draw_fgscroll = 0;
static UINT32        s_draw_sprkey   = 0;
static const UINT8  *s_draw_bgvram   = NULL;
static const UINT8  *s_draw_fgvram   = NULL;
static const UINT32 *s_draw_spzoom   = NULL;
static UINT8        *s_draw_buf      = NULL;
static INT32         s_draw_pitch    = 0;

static inline UINT16 pgm2_rgb888_to_565(UINT32 rgb)
{
	return (UINT16)(((rgb >> 8) & 0xF800u) | ((rgb >> 5) & 0x07E0u) | ((rgb >> 3) & 0x001Fu));
}

static void pgm2_build_pal16(const UINT32 *sp_pal, const UINT32 *bg_pal, const UINT32 *tx_pal)
{
	const bool fast_565 = (BurnHighCol(0xFF, 0xFF, 0xFF, 0) == 0xFFFFu);
	if (fast_565) {
		if (sp_pal) {
			for (INT32 i = 0; i < 4096; i++)
				s_sp_pal16[i] = pgm2_rgb888_to_565(BURN_ENDIAN_SWAP_INT32(sp_pal[i]));
		}
		if (bg_pal) {
			for (INT32 i = 0; i < 2048; i++)
				s_bg_pal16[i] = pgm2_rgb888_to_565(BURN_ENDIAN_SWAP_INT32(bg_pal[i]));
		}
		if (tx_pal) {
			for (INT32 i = 0; i < 512; i++)
				s_tx_pal16[i] = pgm2_rgb888_to_565(BURN_ENDIAN_SWAP_INT32(tx_pal[i]));
		}
		return;
	}
	if (sp_pal) {
		for (INT32 i = 0; i < 4096; i++) {
			UINT32 rgb = BURN_ENDIAN_SWAP_INT32(sp_pal[i]);
			s_sp_pal16[i] = (UINT16)BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0);
		}
	}
	if (bg_pal) {
		for (INT32 i = 0; i < 2048; i++) {
			UINT32 rgb = BURN_ENDIAN_SWAP_INT32(bg_pal[i]);
			s_bg_pal16[i] = (UINT16)BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0);
		}
	}
	if (tx_pal) {
		for (INT32 i = 0; i < 512; i++) {
			UINT32 rgb = BURN_ENDIAN_SWAP_INT32(tx_pal[i]);
			s_tx_pal16[i] = (UINT16)BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0);
		}
	}
}

// ---------------------------------------------------------------------------
// Pixel output helper (writes directly to pBurnDraw)
// ---------------------------------------------------------------------------
static inline void pgm2PutPix(INT32 x, INT32 y, UINT32 col)
{
	if ((UINT32)x < (UINT32)nScreenWidth && (UINT32)y < (UINT32)nScreenHeight)
		PutPix(pBurnDraw + y * nBurnPitch + x * nBurnBpp, col);
}

// ---------------------------------------------------------------------------
// Init / Exit
// ---------------------------------------------------------------------------

void pgm2InitDraw()
{
	GenericTilesInit();
	GenericTilesClearClip();

	Pgm2SpriteBuf = (UINT16*)BurnMalloc(PGM2_SPRBUF_W * PGM2_SPRBUF_H * sizeof(UINT16));

	// Cache ROM geometry for sprite mask/colour windows
	nSprMaskBase = (Pgm2MaskROMOffset > 0) ? (UINT32)Pgm2MaskROMOffset : 0u;
	nSprMaskLen  = (Pgm2MaskROMLen > 0) ? (UINT32)Pgm2MaskROMLen : 0u;
	nSprColBase  = (Pgm2ColourROMOffset > 0) ? (UINT32)Pgm2ColourROMOffset : 0u;
	if (Pgm2SprROM != NULL) {
		nSprColLen = (Pgm2SprROMLen > (INT32)nSprColBase)
			? (UINT32)(Pgm2SprROMLen - nSprColBase) : 0u;
	} else {
		// Streaming cache mode: Pgm2SprROMLen tracks colour length when SprROM is NULL
		nSprColLen = (Pgm2SprROMLen > (INT32)nSprColBase)
			? (UINT32)(Pgm2SprROMLen - nSprColBase) : 0u;
	}
	nBgRomLen    = (Pgm2BgROMLen > 0) ? (UINT32)Pgm2BgROMLen : 0u;

	memset(OamSnapshot, 0, sizeof(OamSnapshot));
	memset(SnapLineRAM, 0, sizeof(SnapLineRAM));
	SnapBgScroll = 0;
	SnapFgScroll = 0;
	SnapVidMode  = 0;
#if defined(__PS3__)
	extern void pgm2_worker_init();
	pgm2_worker_init();
#endif
}

void pgm2ExitDraw()
{
#if defined(__PS3__)
	extern void pgm2_worker_exit();
	pgm2_worker_exit();
#endif
	GenericTilesExit();
	BurnFree(Pgm2SpriteBuf);
	Pgm2SpriteBuf = NULL;
}

// ---------------------------------------------------------------------------
// OAM / Scroll snapshot (called from pgm2Frame at vblank)
// ---------------------------------------------------------------------------

void pgm2SnapshotOam()
{
	if (Pgm2SpOAM)
		memcpy(OamSnapshot, Pgm2SpOAM, OAM_SNAPSHOT_SIZE);
}

void pgm2SnapshotScroll()
{
	if (Pgm2VideoRegs) {
		SnapBgScroll = Pgm2VideoRegs[0];
		SnapFgScroll = Pgm2VideoRegs[2];
		SnapVidMode  = Pgm2VideoRegs[3];
	}
	if (Pgm2LineRAM)
		memcpy(SnapLineRAM, Pgm2LineRAM, LINERAM_SNAPSHOT_SIZE);
}

// ---------------------------------------------------------------------------
// Sprite rendering (1bpp mask + 6bpp colour, per-bit zoom from ZoomRAM)
// ---------------------------------------------------------------------------

static inline INT32 popcount32(UINT32 x)
{
	x = x - ((x >> 1) & 0x55555555);
	x = (x & 0x33333333) + ((x >> 2) & 0x33333333);
	return (((x + (x >> 4)) & 0x0F0F0F0F) * 0x01010101) >> 24;
}

static inline void pgm2_draw_sprite_pixel(UINT32 colour_base, UINT32 colour_mask,
	UINT32 palette_offset, INT32 realx, INT32 realy, UINT16 pal)
{
	if ((UINT32)realx >= PGM2_SPRBUF_W || (UINT32)realy >= PGM2_SPRBUF_H) return;
	UINT32 off = palette_offset & colour_mask;
#if PS3_PGM2_FILE_CACHE
	UINT8 raw = nPgm2ColFileCacheActive ? pgm2_ps3_col_read(off) : Pgm2SprROM[colour_base + off];
#else
	UINT8 raw = Pgm2SprROM[colour_base + off];
#endif
	Pgm2SpriteBuf[realy * PGM2_SPRBUF_W + realx] = (UINT16)((raw & 0x3F) + pal);
}

static inline void pgm2_skip_sprite_chunk(UINT32 &palette_offset, UINT32 maskdata,
	bool reverse, UINT32 colour_mask)
{
	INT32 bits = popcount32(maskdata);
	if (!reverse) palette_offset += bits;
	else          palette_offset -= bits;
	palette_offset &= colour_mask;
}

static void pgm2_draw_sprite_chunk(UINT32 colour_base, UINT32 colour_mask,
	UINT32 &palette_offset, INT32 x, INT32 realy, UINT16 pal,
	UINT32 maskdata, UINT32 zoomx_bits, UINT8 repeats,
	INT32 &realxdraw, INT32 realdraw_inc, INT32 palette_inc)
{
	for (INT32 xchunk = 0; xchunk < 32; xchunk++)
	{
		UINT8 pix, xzoombit;
		if (palette_inc == -1) {
			pix = (maskdata >> xchunk) & 1;
			xzoombit = (zoomx_bits >> xchunk) & 1;
		} else {
			pix = (maskdata >> (31 - xchunk)) & 1;
			xzoombit = (zoomx_bits >> (31 - xchunk)) & 1;
		}

		if (pix) {
			if (repeats != 0) {
				for (INT32 i = 0; i < repeats; i++) {
					pgm2_draw_sprite_pixel(colour_base, colour_mask, palette_offset,
						x + realxdraw, realy, pal);
					realxdraw += realdraw_inc;
				}
				if (xzoombit) {
					pgm2_draw_sprite_pixel(colour_base, colour_mask, palette_offset,
						x + realxdraw, realy, pal);
					realxdraw += realdraw_inc;
				}
				palette_offset = (palette_offset + palette_inc) & colour_mask;
			} else {
				if (xzoombit)
					pgm2_draw_sprite_pixel(colour_base, colour_mask, palette_offset,
						x + realxdraw, realy, pal);
				palette_offset = (palette_offset + palette_inc) & colour_mask;
				if (xzoombit) realxdraw += realdraw_inc;
			}
		} else {
			if (repeats != 0) {
				for (INT32 i = 0; i < repeats; i++) realxdraw += realdraw_inc;
				if (xzoombit) realxdraw += realdraw_inc;
			} else {
				if (xzoombit) realxdraw += realdraw_inc;
			}
		}
	}
}

static void pgm2_draw_sprite_line(UINT32 mask_base, UINT32 mask_mask,
	UINT32 colour_base, UINT32 colour_mask, UINT32 realspritekey,
	UINT32 &mask_offset, UINT32 &palette_offset,
	INT32 x, INT32 realy, bool flipx, bool reverse,
	UINT16 sizex, UINT16 pal, UINT8 zoomybit, UINT32 zoomx_bits, UINT8 xrepeats)
{
	INT32 realxdraw = 0;
	if (flipx ^ reverse)
		realxdraw = (popcount32(zoomx_bits) * sizex) - 1;

	const bool unscaled_1x = (xrepeats == 0 && zoomx_bits == 0xFFFFFFFFu);
	const bool fast_fwd = unscaled_1x && !flipx && !reverse && zoomybit && ((UINT32)realy < PGM2_SPRBUF_H);

	for (INT32 xdraw = 0; xdraw < sizex; xdraw++)
	{
		UINT32 masked_off = mask_offset & mask_mask;
#if PS3_PGM2_FILE_CACHE
		UINT32 maskdata;
		if (nPgm2MaskFileCacheActive) {
			maskdata = pgm2_ps3_mask_read32(masked_off, mask_mask);
		} else {
			UINT32 moff = mask_base + masked_off;
			maskdata = ((UINT32)Pgm2SprROM[moff + 0] << 24)
				| ((UINT32)Pgm2SprROM[moff + 1] << 16)
				| ((UINT32)Pgm2SprROM[moff + 2] << 8)
				| ((UINT32)Pgm2SprROM[moff + 3]);
		}
#else
		UINT32 moff = mask_base + masked_off;
		UINT32 maskdata = ((UINT32)Pgm2SprROM[moff + 0] << 24)
			| ((UINT32)Pgm2SprROM[moff + 1] << 16)
			| ((UINT32)Pgm2SprROM[moff + 2] << 8)
			| ((UINT32)Pgm2SprROM[moff + 3]);
#endif
		if (!Pgm2RomPreDecrypted) {
			maskdata ^= realspritekey;
		}

		if (reverse) mask_offset -= 4;
		else         mask_offset += 4;
		mask_offset &= mask_mask;

		if (fast_fwd) {
			if (!maskdata) {
				realxdraw += 32;
				continue;
			}
			UINT16 *dst_row = Pgm2SpriteBuf + realy * PGM2_SPRBUF_W + x + realxdraw;
			INT32 base_x = x + realxdraw;
			UINT32 m = maskdata;
			if ((UINT32)base_x <= (PGM2_SPRBUF_W - 32u)) {
#if PS3_PGM2_FILE_CACHE
				if (nPgm2ColFileCacheActive && ((palette_offset & PGM2_PS3_PAGE_MASK) <= (PGM2_PS3_PAGE_SIZE - 32u))) {
					UINT32 page = (palette_offset & colour_mask) >> PGM2_PS3_PAGE_SHIFT;
					UINT32 slot = pgm2_ps3_cache_slot4(Pgm2ColPageTag, Pgm2ColSetLru, PGM2_PS3_COL_SET_MASK, page, pgm2_ps3_col_cache_miss);
					const UINT8 *col_ptr = Pgm2ColPageCache + (slot << PGM2_PS3_PAGE_SHIFT) + (palette_offset & PGM2_PS3_PAGE_MASK);
					UINT32 ci = 0;
					while (m) {
						INT32 bit = __builtin_clz(m);
						m &= ~(0x80000000u >> bit);
						dst_row[bit] = (UINT16)((col_ptr[ci++] & 0x3F) + pal);
					}
					palette_offset = (palette_offset + ci) & colour_mask;
				} else
#endif
				{
					while (m) {
						INT32 bit = __builtin_clz(m);
						m &= ~(0x80000000u >> bit);
						UINT32 off = palette_offset & colour_mask;
#if PS3_PGM2_FILE_CACHE
						UINT8 raw = nPgm2ColFileCacheActive ? pgm2_ps3_col_read(off) : Pgm2SprROM[colour_base + off];
#else
						UINT8 raw = Pgm2SprROM[colour_base + off];
#endif
						dst_row[bit] = (UINT16)((raw & 0x3F) + pal);
						palette_offset = (palette_offset + 1) & colour_mask;
					}
				}
			} else {
				while (m) {
					INT32 bit = __builtin_clz(m);
					m &= ~(0x80000000u >> bit);
					pgm2_draw_sprite_pixel(colour_base, colour_mask, palette_offset, base_x + bit, realy, pal);
					palette_offset = (palette_offset + 1) & colour_mask;
				}
			}
			realxdraw += 32;
			continue;
		}

		if (zoomybit) {
			if ((UINT32)realy >= PGM2_SPRBUF_H) {
				pgm2_skip_sprite_chunk(palette_offset, maskdata, reverse, colour_mask);
				realxdraw += (flipx ^ reverse) ? -32 : 32;
				continue;
			}
			if (unscaled_1x && !maskdata) {
				realxdraw += (flipx ^ reverse) ? -32 : 32;
				continue;
			}
			if (unscaled_1x && flipx && !reverse && ((UINT32)(x + realxdraw - 31) <= (PGM2_SPRBUF_W - 32u))) {
				UINT16 *dst_row = Pgm2SpriteBuf + realy * PGM2_SPRBUF_W + x + realxdraw;
				UINT32 m = maskdata;
#if PS3_PGM2_FILE_CACHE
				if (nPgm2ColFileCacheActive && ((palette_offset & PGM2_PS3_PAGE_MASK) <= (PGM2_PS3_PAGE_SIZE - 32u))) {
					UINT32 page = (palette_offset & colour_mask) >> PGM2_PS3_PAGE_SHIFT;
					UINT32 slot = pgm2_ps3_cache_slot4(Pgm2ColPageTag, Pgm2ColSetLru, PGM2_PS3_COL_SET_MASK, page, pgm2_ps3_col_cache_miss);
					const UINT8 *col_ptr = Pgm2ColPageCache + (slot << PGM2_PS3_PAGE_SHIFT) + (palette_offset & PGM2_PS3_PAGE_MASK);
					UINT32 ci = 0;
					while (m) {
						INT32 bit = __builtin_clz(m);
						m &= ~(0x80000000u >> bit);
						dst_row[-bit] = (UINT16)((col_ptr[ci++] & 0x3F) + pal);
					}
					palette_offset = (palette_offset + ci) & colour_mask;
				} else
#endif
				{
					while (m) {
						INT32 bit = __builtin_clz(m);
						m &= ~(0x80000000u >> bit);
						UINT32 off = palette_offset & colour_mask;
#if PS3_PGM2_FILE_CACHE
						UINT8 raw = nPgm2ColFileCacheActive ? pgm2_ps3_col_read(off) : Pgm2SprROM[colour_base + off];
#else
						UINT8 raw = Pgm2SprROM[colour_base + off];
#endif
						dst_row[-bit] = (UINT16)((raw & 0x3F) + pal);
						palette_offset = (palette_offset + 1) & colour_mask;
					}
				}
				realxdraw -= 32;
				continue;
			}
			if (!flipx) {
				if (!reverse)
					pgm2_draw_sprite_chunk(colour_base, colour_mask, palette_offset,
						x, realy, pal, maskdata, zoomx_bits, xrepeats, realxdraw, 1, 1);
				else
					pgm2_draw_sprite_chunk(colour_base, colour_mask, palette_offset,
						x, realy, pal, maskdata, zoomx_bits, xrepeats, realxdraw, -1, -1);
			} else {
				if (!reverse)
					pgm2_draw_sprite_chunk(colour_base, colour_mask, palette_offset,
						x, realy, pal, maskdata, zoomx_bits, xrepeats, realxdraw, -1, 1);
				else
					pgm2_draw_sprite_chunk(colour_base, colour_mask, palette_offset,
						x, realy, pal, maskdata, zoomx_bits, xrepeats, realxdraw, 1, -1);
			}
		} else {
			pgm2_skip_sprite_chunk(palette_offset, maskdata, reverse, colour_mask);
		}
	}
}

static bool  s_spr_has_pri0 = false;
static bool  s_spr_has_pri1 = false;
static INT32 s_spr_y_min    = PGM2_SPRBUF_H;
static INT32 s_spr_y_max    = -1;

static void pgm2_draw_sprites()
{
	s_spr_has_pri0 = false;
	s_spr_has_pri1 = false;
	s_spr_y_min    = PGM2_SPRBUF_H;
	s_spr_y_max    = -1;
	if (!Pgm2SpriteBuf) return;
	if (!Pgm2SprROM && (!nPgm2MaskFileCacheActive || !nPgm2ColFileCacheActive)) return;
	if (!nSprMaskLen || !nSprColLen) return;

	// Clear buffer to transparent (0x8000) 4 pixels at a time
	{
		UINT64 *dst64 = (UINT64*)Pgm2SpriteBuf;
		const UINT32 cnt64 = (PGM2_SPRBUF_W * PGM2_SPRBUF_H) >> 2;
		for (UINT32 i = 0; i < cnt64; i++)
			dst64[i] = 0x8000800080008000ULL;
	}

	UINT32 *oam = (UINT32*)s_draw_oam;

	// Sprite mask encryption key (bitswap<32>(key ^ 0x90055555, 0..31))
	UINT32 realspritekey = s_draw_sprkey;

	// Find end-of-list (w2 bit 31)
	INT32 eol_dword = -1;
	for (INT32 di = 0; di < (OAM_SNAPSHOT_SIZE / 4); di += 4)
		if (BURN_ENDIAN_SWAP_INT32(oam[di + 2]) & 0x80000000u)
			{ eol_dword = di; break; }
	if (eol_dword == -1) return;

	UINT32 *zoom_tab = (UINT32*)s_draw_spzoom;
	UINT32 mask_mask = nSprMaskLen - 1;
	UINT32 colour_mask = nSprColLen - 1;

	for (INT32 di = 0; di < eol_dword - 2; di += 4)
	{
		UINT32 w0 = BURN_ENDIAN_SWAP_INT32(oam[di + 0]);
		UINT32 w1 = BURN_ENDIAN_SWAP_INT32(oam[di + 1]);
		UINT32 w2 = BURN_ENDIAN_SWAP_INT32(oam[di + 2]);
		UINT32 w3 = BURN_ENDIAN_SWAP_INT32(oam[di + 3]);

		INT32  sx = (INT32)(w0 & 0x7FFu); if (sx & 0x400) sx -= 0x800;
		INT32  sy = (INT32)((w0 >> 11) & 0x7FFu); if (sy & 0x400) sy -= 0x800;
		INT32  pal = (INT32)((w0 >> 22) & 0x3Fu);
		INT32  pri = (INT32)((w0 >> 31) & 1);
		if (w0 & 0x40000000) continue; // disable bit

		INT32  sizex   = (INT32)(w1 & 0x3Fu);
		INT32  sizey   = (INT32)((w1 >> 6) & 0x1FFu);
		INT32  zoomx_i = (INT32)((w1 >> 16) & 0x7Fu);
		INT32  flipx   = (INT32)((w1 >> 23) & 1);
		INT32  zoomy_i = (INT32)((w1 >> 24) & 0x7Fu);
		INT32  reverse = (INT32)((w1 >> 31) & 1);

		UINT32 mask_off = (w2 << 1);
		UINT32 col_off  = w3;

		if (!sizex || !sizey) continue;
		if (sy >= PGM2_SPRBUF_H) continue;

		UINT32 zx_bits = zoom_tab ? BURN_ENDIAN_SWAP_INT32(zoom_tab[zoomx_i & 0x7F]) : 0xFFFFFFFFu;
		UINT32 zy_bits = zoom_tab ? BURN_ENDIAN_SWAP_INT32(zoom_tab[zoomy_i & 0x7F]) : 0xFFFFFFFFu;
		INT32 xrepeats = (zoomx_i & 0x60) >> 5;
		INT32 yrepeats = (zoomy_i & 0x60) >> 5;
		if (yrepeats == 0 && (sy + sizey) <= 0) continue;

		// Horizontal offscreen culling before touching HDD mask/col cache
		if (xrepeats == 0) {
			INT32 span_w = popcount32(zx_bits) * sizex;
			if (span_w <= 0 || sx >= PGM2_SPRBUF_W || (sx + span_w) <= 0) continue;
		} else if (!(flipx ^ reverse)) {
			INT32 span_w = (xrepeats * 32 + popcount32(zx_bits)) * sizex;
			if (sx >= PGM2_SPRBUF_W || (sx + span_w) <= 0) continue;
		}

		// pal_base: bits 11:0 = pal * 64, bit 12 = priority
		UINT16 pal_base = (UINT16)((pal * 0x40) | (pri << 12));

		if (reverse) mask_off -= 2;
		mask_off &= mask_mask;
		col_off  &= colour_mask;

		INT32 realy = sy;
		INT32 sourceline = 0;
		INT32 drew_y0 = PGM2_SPRBUF_H;
		INT32 drew_y1 = -1;

		for (INT32 ydraw = 0; ydraw < sizey && realy < PGM2_SPRBUF_H; sourceline++)
		{
			UINT8 zy_bit = (zy_bits >> (sourceline & 0x1F)) & 1;
			UINT32 pre_mask_off = mask_off;
			UINT32 pre_col_off = col_off;

			if (yrepeats != 0) {
				for (INT32 rept = 0; rept < yrepeats; rept++) {
					mask_off = pre_mask_off;
					col_off = pre_col_off;
					if (realy >= 0 && realy < PGM2_SPRBUF_H) {
						if (realy < drew_y0) drew_y0 = realy;
						if (realy > drew_y1) drew_y1 = realy;
					}
					pgm2_draw_sprite_line(nSprMaskBase, mask_mask, nSprColBase, colour_mask,
						realspritekey, mask_off, col_off, sx, realy,
						flipx != 0, reverse != 0, (UINT16)sizex, pal_base,
						1, zx_bits, (UINT8)xrepeats);
					realy++;
				}
				if (zy_bit) {
					mask_off = pre_mask_off;
					col_off = pre_col_off;
					if (realy >= 0 && realy < PGM2_SPRBUF_H) {
						if (realy < drew_y0) drew_y0 = realy;
						if (realy > drew_y1) drew_y1 = realy;
					}
					pgm2_draw_sprite_line(nSprMaskBase, mask_mask, nSprColBase, colour_mask,
						realspritekey, mask_off, col_off, sx, realy,
						flipx != 0, reverse != 0, (UINT16)sizex, pal_base,
						1, zx_bits, (UINT8)xrepeats);
					realy++;
				}
				ydraw++;
			} else {
				if (realy >= 0 && realy < PGM2_SPRBUF_H) {
					if (realy < drew_y0) drew_y0 = realy;
					if (realy > drew_y1) drew_y1 = realy;
				}
				pgm2_draw_sprite_line(nSprMaskBase, mask_mask, nSprColBase, colour_mask,
					realspritekey, mask_off, col_off, sx, realy,
					flipx != 0, reverse != 0, (UINT16)sizex, pal_base,
					1, zx_bits, (UINT8)xrepeats);
				if (zy_bit) realy++;
				ydraw++;
			}
		}
		if (drew_y0 <= drew_y1) {
			if (pri) s_spr_has_pri1 = true;
			else     s_spr_has_pri0 = true;
			if (drew_y0 < s_spr_y_min) s_spr_y_min = drew_y0;
			if (drew_y1 > s_spr_y_max) s_spr_y_max = drew_y1;
		}
	}
}

// Blit one priority layer from sprite buffer to screen (direct RGB)
static void pgm2_blit_sprites(INT32 w, INT32 h, INT32 pri)
{
	if (!Pgm2SpriteBuf || !Pgm2SpPal) return;
	if (pri ? !s_spr_has_pri1 : !s_spr_has_pri0) return;
	INT32 y0 = (s_spr_y_min > 0) ? s_spr_y_min : 0;
	INT32 y1 = (s_spr_y_max < h - 1) ? s_spr_y_max : (h - 1);
	if (y0 > y1) return;
	UINT16 pri_mask = (UINT16)(pri << 12);
	if (nBurnBpp == 2) {
		for (INT32 y = y0; y <= y1; y++) {
			const UINT16 *src = Pgm2SpriteBuf + y * PGM2_SPRBUF_W;
			UINT16 *dst = (UINT16*)(s_draw_buf + y * s_draw_pitch);
			INT32 x = 0;
			for (; x + 4 <= w; x += 4) {
				if (*(const UINT64*)(src + x) == 0x8000800080008000ULL) continue;
				UINT16 p0 = src[x + 0];
				if (p0 != 0x8000 && (p0 & 0x1000) == pri_mask) dst[x + 0] = s_sp_pal16[p0 & 0xFFF];
				UINT16 p1 = src[x + 1];
				if (p1 != 0x8000 && (p1 & 0x1000) == pri_mask) dst[x + 1] = s_sp_pal16[p1 & 0xFFF];
				UINT16 p2 = src[x + 2];
				if (p2 != 0x8000 && (p2 & 0x1000) == pri_mask) dst[x + 2] = s_sp_pal16[p2 & 0xFFF];
				UINT16 p3 = src[x + 3];
				if (p3 != 0x8000 && (p3 & 0x1000) == pri_mask) dst[x + 3] = s_sp_pal16[p3 & 0xFFF];
			}
			for (; x < w; x++) {
				UINT16 pix = src[x];
				if (pix != 0x8000 && (pix & 0x1000) == pri_mask) {
					dst[x] = s_sp_pal16[pix & 0xFFF];
				}
			}
		}
		return;
	}
	for (INT32 y = 0; y < h; y++) {
		UINT16 *src = Pgm2SpriteBuf + y * PGM2_SPRBUF_W;
		for (INT32 x = 0; x < w; x++) {
			UINT16 pix = src[x];
			if (pix != 0x8000 && (pix & 0x1000) == pri_mask) {
				UINT32 rgb = BURN_ENDIAN_SWAP_INT32(Pgm2SpPal[pix & 0xFFF]);
				pgm2PutPix(x, y, BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0));
			}
		}
	}
}

// ---------------------------------------------------------------------------
// BG tilemap  (32x32 pixel tiles, 64x32 tile map, 7bpp)
// Tile data: raw bytes in Pgm2SprROM[0..BgROMLen-1], pen = byte & 0x7F
// VRAM entry: bits 17:0 = tile number, bits 21:18 = colour (×128), bits 24:23 = flipxy
// ---------------------------------------------------------------------------
static void pgm2_draw_bg(INT32 w, INT32 h)
{
	if (!s_draw_bgvram || !Pgm2BgPal) return;
	if (!Pgm2SprROM && !nPgm2BgFileCacheActive) return;

	UINT32 *vram = (UINT32*)s_draw_bgvram;
	UINT32 bgscroll = s_draw_bgscroll;
	INT32  scroll_x = (INT32)(bgscroll & 0xFFFF);
	INT32  scroll_y = (INT32)((bgscroll >> 16) & 0xFFFF);

	const INT32 MAP_W = 64, MAP_H = 32;
	const INT32 TILE_W = 32, TILE_H = 32;
	const INT32 VIRT_W = MAP_W * TILE_W;   // 2048
	const INT32 VIRT_H = MAP_H * TILE_H;   // 1024
	const UINT32 BG_TILE_SZ = TILE_W * TILE_H; // 1024 bytes per tile
	const UINT32 bg_tile_count = (nBgRomLen >= BG_TILE_SZ) ? (nBgRomLen / BG_TILE_SZ) : 0u;
	if (bg_tile_count == 0) return;

	const bool tile_count_pow2 = (bg_tile_count & (bg_tile_count - 1)) == 0;
	UINT32 *lineram = (UINT32*)s_draw_lineram;

	for (INT32 py = 0; py < h; py++)
	{
		INT32 src_y = (py + scroll_y) & (VIRT_H - 1);
		INT32 ty = src_y >> 5, ty_off = src_y & 31;

		// Per-line BG scroll (packed: even line = low 16, odd line = high 16)
		// MAME indexes lineram by screen row (py), not tilemap-space row (src_y)
		INT32 line_scroll_x = scroll_x;
		if (lineram) {
			UINT32 lrval = BURN_ENDIAN_SWAP_INT32(lineram[(py >> 1) & 0xFF]);
			UINT16 ls16 = (py & 1) ? (UINT16)((lrval >> 16) & 0xFFFF) : (UINT16)(lrval & 0xFFFF);
			line_scroll_x += (INT32)(INT16)ls16;
		}

		INT32 px = 0;
		while (px < w)
		{
			INT32 src_x = (px + line_scroll_x) & (VIRT_W - 1);
			INT32 tx = src_x >> 5;
			INT32 tx_start = src_x & 31;

			UINT32 entry = BURN_ENDIAN_SWAP_INT32(vram[ty * MAP_W + tx]);
			UINT32 tileno = entry & 0x3FFFFu;
			UINT8  colour = (entry >> 18) & 0xFu;
			UINT8  flipxy = (entry >> 23) & 3u;	// flip bits are 24:23

			if (tile_count_pow2) tileno &= (bg_tile_count - 1);
			else                 tileno %= bg_tile_count;

			UINT32 tile_base = tileno * BG_TILE_SZ;
			bool tile_valid = (tile_base + BG_TILE_SZ <= nBgRomLen);

			INT32 fy_base = (flipxy & 1) ? (TILE_H - 1 - ty_off) : ty_off;
			const UINT8 *tile_row = NULL;
			if (tile_valid) {
				UINT32 row_off = tile_base + fy_base * TILE_W;
#if PS3_PGM2_FILE_CACHE
				tile_row = nPgm2BgFileCacheActive ? pgm2_ps3_bg_row_ptr(row_off) : (Pgm2SprROM + row_off);
#else
				tile_row = Pgm2SprROM + row_off;
#endif
			}

			INT32 tx_end = TILE_W;
			if (px + (tx_end - tx_start) > w) tx_end = tx_start + (w - px);

			if (tile_row) {
				UINT32 pal_base = colour * 0x80u;
				if (nBurnBpp == 2) {
					UINT16 *dst = (UINT16*)(s_draw_buf + py * s_draw_pitch);
					for (INT32 tx_off = tx_start; tx_off < tx_end; tx_off++, px++) {
						INT32 fx = (flipxy & 2) ? (TILE_W - 1 - tx_off) : tx_off;
						UINT8 pix = tile_row[fx] & 0x7F;
						if (pix) dst[px] = s_bg_pal16[(pal_base + pix) & 0x7FFu];
					}
				} else {
					for (INT32 tx_off = tx_start; tx_off < tx_end; tx_off++, px++) {
						INT32 fx = (flipxy & 2) ? (TILE_W - 1 - tx_off) : tx_off;
						UINT8 pix = tile_row[fx] & 0x7F;
						if (pix == 0) continue;
						UINT32 rgb = BURN_ENDIAN_SWAP_INT32(Pgm2BgPal[(pal_base + pix) & 0x7FFu]);
						pgm2PutPix(px, py, BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0));
					}
				}
			} else {
				px += (tx_end - tx_start);
			}
		}
	}
}

// ---------------------------------------------------------------------------
// FG (text) tilemap  (8x8 tiles, 4bpp packed, 96×64 tile map)
// gfx_8x8x4_packed_lsb: even pixel = low nibble, odd pixel = high nibble
// VRAM entry: bits 17:0 = tile number, bits 22:18 = colour (×16), bits 24:23 = flipxy
// ---------------------------------------------------------------------------
static void pgm2_draw_fg(INT32 w, INT32 h)
{
	if (!s_draw_fgvram || !Pgm2TileROM || !Pgm2TxPal) return;

	UINT32 *vram = (UINT32*)s_draw_fgvram;
	UINT32 fgscroll = s_draw_fgscroll;
	INT32  scroll_x = (INT32)(fgscroll & 0xFFFF);
	INT32  scroll_y = (INT32)((fgscroll >> 16) & 0xFFFF);

	const INT32 MAP_W = 96, MAP_H = 64;
	const INT32 TILE_W = 8, TILE_H = 8;
	const INT32 VIRT_W = MAP_W * TILE_W;   // 768
	const INT32 VIRT_H = MAP_H * TILE_H;   // 512
	const UINT32 FG_TILE_SZ = 32;          // 8×8 4bpp = 32 bytes per tile
	const UINT32 fg_rom_len = (Pgm2TileROMLen > 0) ? (UINT32)Pgm2TileROMLen : 0u;
	const UINT32 fg_tile_count = (fg_rom_len >= FG_TILE_SZ) ? (fg_rom_len / FG_TILE_SZ) : 0u;
	if (fg_tile_count == 0) return;

	const bool tile_count_pow2 = (fg_tile_count & (fg_tile_count - 1)) == 0;
	INT32 sx0 = scroll_x % VIRT_W;
	if (sx0 < 0) sx0 += VIRT_W;

	for (INT32 py = 0; py < h; py++)
	{
		INT32 src_y = (py + scroll_y) & (VIRT_H - 1);
		INT32 ty = src_y >> 3, ty_off = src_y & 7;

		INT32 px = 0;
		while (px < w)
		{
			INT32 src_x = sx0 + px;
			if (src_x >= VIRT_W) src_x -= VIRT_W;
			INT32 tx = src_x >> 3;
			INT32 tx_start = src_x & 7;

			UINT32 entry = BURN_ENDIAN_SWAP_INT32(vram[ty * MAP_W + tx]);
			UINT32 tileno = entry & 0x3FFFFu;
			UINT8  colour = (entry >> 18) & 0x1Fu;
			UINT8  flipxy = (entry >> 23) & 3u;	// flip bits are 24:23

			if (tile_count_pow2) tileno &= (fg_tile_count - 1);
			else                 tileno %= fg_tile_count;

			INT32 fy = (flipxy & 1) ? (TILE_H - 1 - ty_off) : ty_off;
			UINT32 tile_row_base = tileno * FG_TILE_SZ + fy * (TILE_W / 2);
			bool tile_valid = (tile_row_base + (TILE_W / 2) <= fg_rom_len);

			INT32 tx_end = TILE_W;
			if (px + (tx_end - tx_start) > w) tx_end = tx_start + (w - px);

			if (tile_valid) {
				UINT32 pal_base = colour * 0x10u;
				if (nBurnBpp == 2) {
					const UINT32 row32 = *(const UINT32*)(Pgm2TileROM + tile_row_base);
					if (row32 == 0) {
						px += (tx_end - tx_start);
					} else {
						UINT16 *dst = (UINT16*)(s_draw_buf + py * s_draw_pitch);
						for (INT32 tx_off = tx_start; tx_off < tx_end; tx_off++, px++) {
							INT32 fx = (flipxy & 2) ? (TILE_W - 1 - tx_off) : tx_off;
							UINT8 byte_val = Pgm2TileROM[tile_row_base + (fx >> 1)];
							UINT8 pix = (fx & 1) ? (byte_val >> 4) : (byte_val & 0x0F);
							if (pix) dst[px] = s_tx_pal16[(pal_base + pix) & 0x1FFu];
						}
					}
				} else {
					for (INT32 tx_off = tx_start; tx_off < tx_end; tx_off++, px++) {
						INT32 fx = (flipxy & 2) ? (TILE_W - 1 - tx_off) : tx_off;
						UINT8 byte_val = Pgm2TileROM[tile_row_base + fx / 2];
						UINT8 pix = (fx & 1) ? (byte_val >> 4) : (byte_val & 0x0F);
						if (pix == 0) continue;
						UINT32 rgb = BURN_ENDIAN_SWAP_INT32(Pgm2TxPal[(pal_base + pix) & 0x1FFu]);
						pgm2PutPix(px, py, BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0));
					}
				}
			} else {
				px += (tx_end - tx_start);
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Main draw function (called from pgm2Frame after all scanlines)
// ---------------------------------------------------------------------------

#if defined(__PS3__)
#if defined(__PSL1GHT__)
#include <sys/thread.h>
#include <lv2/thread.h>
#include <sys/sem.h>
#include <sys/systime.h>
typedef sys_sem_t pgm2_sem_t;
#else
#include <sys/ppu_thread.h>
#include <sys/synchronization.h>
typedef sys_semaphore_t pgm2_sem_t;
#endif

static UINT8  s_wk_oam[OAM_SNAPSHOT_SIZE];
static UINT8  s_wk_lineram[LINERAM_SNAPSHOT_SIZE];
static UINT8  s_wk_bgvram[0x2000];
static UINT8  s_wk_fgvram[0x6000];
static UINT32 s_wk_sppal[4096];
static UINT32 s_wk_bgpal[2048];
static UINT32 s_wk_txpal[512];
static UINT32 s_wk_spzoom[128];
static UINT16 s_wk_drawbuf[PGM2_SPRBUF_W * PGM2_SPRBUF_H] __attribute__((aligned(16)));
static UINT32 s_wk_bgscroll = 0, s_wk_fgscroll = 0, s_wk_sprkey = 0;
static INT32  s_wk_w = 448, s_wk_h = 224;

static pgm2_sem_t s_wk_work, s_wk_done;
static sys_ppu_thread_t s_wk_thread;
static bool s_wk_ready = false, s_wk_pending = false, s_wk_has_frame = false;
static volatile int s_wk_stopping = 0;
static inline void pgm2_fence() { __asm__ volatile("sync" ::: "memory"); }

static uint64_t s_wk_stat_frames = 0;
static uint64_t s_wk_stat_tot_us = 0;
static uint64_t s_wk_stat_max_us = 0;
static uint32_t s_wk_stat_slow = 0;
static uint64_t s_wk_stat_wait_us = 0;

int pgm2_worker_is_ready() { return s_wk_ready ? 1 : 0; }
void pgm2_worker_reset_stats()
{
	s_wk_stat_frames = 0;
	s_wk_stat_tot_us = 0;
	s_wk_stat_max_us = 0;
	s_wk_stat_slow = 0;
	s_wk_stat_wait_us = 0;
}
void pgm2_worker_get_stats(uint64_t *frames, uint64_t *tot_us, uint64_t *max_us, uint32_t *slow, uint64_t *wait_us)
{
	if (frames) *frames = s_wk_stat_frames;
	if (tot_us) *tot_us = s_wk_stat_tot_us;
	if (max_us) *max_us = s_wk_stat_max_us;
	if (slow)   *slow   = s_wk_stat_slow;
	if (wait_us) *wait_us = s_wk_stat_wait_us;
}

static void pgm2_render_16bit_frame(INT32 w, INT32 h, UINT8 *dst_buf, INT32 dst_pitch, const UINT32 *sp_pal, const UINT32 *bg_pal, const UINT32 *tx_pal)
{
	s_draw_buf = dst_buf;
	s_draw_pitch = dst_pitch;
	pgm2_build_pal16(sp_pal, bg_pal, tx_pal);
	UINT16 bg_col = bg_pal ? s_bg_pal16[0] : 0;
	const UINT32 c32 = ((UINT32)bg_col << 16) | bg_col;
	const UINT64 c64 = ((UINT64)c32 << 32) | c32;
	for (INT32 y = 0; y < h; y++) {
		UINT64 *r64 = (UINT64*)(dst_buf + y * dst_pitch);
		const INT32 n64 = w >> 2;
		for (INT32 i = 0; i < n64; i++) r64[i] = c64;
	}
	pgm2_draw_sprites();
	pgm2_blit_sprites(w, h, 1);
	pgm2_draw_bg(w, h);
	pgm2_blit_sprites(w, h, 0);
	pgm2_draw_fg(w, h);
}

static inline void pgm2_worker_body()
{
	s_draw_oam      = s_wk_oam;
	s_draw_lineram  = s_wk_lineram;
	s_draw_bgscroll = s_wk_bgscroll;
	s_draw_fgscroll = s_wk_fgscroll;
	s_draw_sprkey   = s_wk_sprkey;
	s_draw_bgvram   = s_wk_bgvram;
	s_draw_fgvram   = s_wk_fgvram;
	s_draw_spzoom   = s_wk_spzoom;
	pgm2_render_16bit_frame(s_wk_w, s_wk_h, (UINT8*)s_wk_drawbuf, PGM2_SPRBUF_W * 2, s_wk_sppal, s_wk_bgpal, s_wk_txpal);
}

#if defined(__PSL1GHT__)
static void pgm2_worker_entry(void *)
{
	for (;;) {
		if (sysSemWait(s_wk_work, 0)) continue;
		pgm2_fence();
		if (s_wk_stopping) break;
		const uint64_t tw0 = (uint64_t)sysGetSystemTime();
		pgm2_worker_body();
		const uint64_t tw_dt = (uint64_t)sysGetSystemTime() - tw0;
		s_wk_stat_frames++;
		s_wk_stat_tot_us += tw_dt;
		if (tw_dt > s_wk_stat_max_us) s_wk_stat_max_us = tw_dt;
		if (tw_dt > 16930u) s_wk_stat_slow++;
		pgm2_fence();
		sysSemPost(s_wk_done, 1);
	}
	sysThreadExit(0);
}

void pgm2_worker_init()
{
	s_wk_ready = s_wk_pending = s_wk_has_frame = false;
	s_wk_stopping = 0;
	pgm2_worker_reset_stats();
	sys_sem_attr_t attr;
	memset(&attr, 0, sizeof(attr));
	attr.attr_protocol = SYS_SEM_ATTR_PROTOCOL;
	attr.attr_pshared  = SYS_SEM_ATTR_PSHARED;
	if (sysSemCreate(&s_wk_work, &attr, 0, 1)) return;
	if (sysSemCreate(&s_wk_done, &attr, 0, 1)) { sysSemDestroy(s_wk_work); return; }
	sys_ppu_thread_t cur; s32 prio = 1001;
	if (!sysThreadGetId(&cur)) sysThreadGetPriority(cur, &prio);
	pgm2_fence();
	if (sysThreadCreate(&s_wk_thread, pgm2_worker_entry, NULL, prio, 128*1024, THREAD_JOINABLE, (char *)"pgm2_worker")) {
		sysSemDestroy(s_wk_done); sysSemDestroy(s_wk_work); return;
	}
	s_wk_ready = true;
}

static void pgm2_worker_wait()
{
	if (!s_wk_pending) return;
	const uint64_t tw0 = (uint64_t)sysGetSystemTime();
	while (sysSemWait(s_wk_done, 0)) {}
	s_wk_stat_wait_us += (uint64_t)sysGetSystemTime() - tw0;
	pgm2_fence();
	s_wk_pending = false;
}

static inline int pgm2_worker_post()
{
	return sysSemPost(s_wk_work, 1);
}

void pgm2_worker_exit()
{
	if (!s_wk_ready) return;
	pgm2_worker_wait();
	s_wk_stopping = 1; pgm2_fence(); sysSemPost(s_wk_work, 1);
	u64 res = 0; sysThreadJoin(s_wk_thread, &res);
	sysSemDestroy(s_wk_done); sysSemDestroy(s_wk_work);
	s_wk_ready = s_wk_has_frame = false;
}
#else
static void pgm2_worker_entry(uint64_t)
{
	for (;;) {
		if (sys_semaphore_wait(s_wk_work, 0)) continue;
		pgm2_fence();
		if (s_wk_stopping) break;
		pgm2_worker_body();
		pgm2_fence();
		sys_semaphore_post(s_wk_done, 1);
	}
	sys_ppu_thread_exit(0);
}

void pgm2_worker_init()
{
	s_wk_ready = s_wk_pending = s_wk_has_frame = false;
	s_wk_stopping = 0;
	sys_semaphore_attribute_t attr;
	sys_semaphore_attribute_initialize(attr);
	if (sys_semaphore_create(&s_wk_work, &attr, 0, 1)) return;
	if (sys_semaphore_create(&s_wk_done, &attr, 0, 1)) { sys_semaphore_destroy(s_wk_work); return; }
	sys_ppu_thread_t cur; int prio = 1001;
	if (!sys_ppu_thread_get_id(&cur)) sys_ppu_thread_get_priority(cur, &prio);
	pgm2_fence();
	if (sys_ppu_thread_create(&s_wk_thread, pgm2_worker_entry, 0, prio, 128*1024, SYS_PPU_THREAD_CREATE_JOINABLE, "pgm2_worker")) {
		sys_semaphore_destroy(s_wk_done); sys_semaphore_destroy(s_wk_work); return;
	}
	s_wk_ready = true;
}

static void pgm2_worker_wait()
{
	if (!s_wk_pending) return;
	while (sys_semaphore_wait(s_wk_done, 0)) {}
	pgm2_fence();
	s_wk_pending = false;
}

static inline int pgm2_worker_post()
{
	return sys_semaphore_post(s_wk_work, 1);
}

void pgm2_worker_exit()
{
	if (!s_wk_ready) return;
	pgm2_worker_wait();
	s_wk_stopping = 1; pgm2_fence(); sys_semaphore_post(s_wk_work, 1);
	uint64_t res = 0; sys_ppu_thread_join(s_wk_thread, &res);
	sys_semaphore_destroy(s_wk_done); sys_semaphore_destroy(s_wk_work);
	s_wk_ready = s_wk_has_frame = false;
}
#endif
#else
int pgm2_worker_is_ready() { return 0; }
void pgm2_worker_reset_stats() {}
void pgm2_worker_get_stats(uint64_t *frames, uint64_t *tot_us, uint64_t *max_us, uint32_t *slow, uint64_t *wait_us)
{
	if (frames) *frames = 0;
	if (tot_us) *tot_us = 0;
	if (max_us) *max_us = 0;
	if (slow) *slow = 0;
	if (wait_us) *wait_us = 0;
}
#endif

static UINT32 pgm2_calc_sprkey()
{
	if (!Pgm2VideoRegs) return 0;
	UINT32 v = BURN_ENDIAN_SWAP_INT32(Pgm2VideoRegs[0x38 / 4]) ^ 0x90055555;
	v = ((v >> 1) & 0x55555555) | ((v & 0x55555555) << 1);
	v = ((v >> 2) & 0x33333333) | ((v & 0x33333333) << 2);
	v = ((v >> 4) & 0x0F0F0F0F) | ((v & 0x0F0F0F0F) << 4);
	v = ((v >> 8) & 0x00FF00FF) | ((v & 0x00FF00FF) << 8);
	return (v >> 16) | (v << 16);
}

INT32 pgm2DoDraw()
{
	if (!pBurnDraw) return 0;

	// Determine screen size from video mode (snapshotted at vblank)
	INT32 w = 320, h = 240;
	{
		UINT32 vmode = BURN_ENDIAN_SWAP_INT32(SnapVidMode);
		switch ((vmode >> 16) & 3) {
			case 1: w = 448; h = 224; break;
			case 2: w = 512; h = 240; break;
		}
	}
	if (w > nScreenWidth) w = nScreenWidth;
	if (h > nScreenHeight) h = nScreenHeight;

#if defined(__PS3__)
	if (nBurnBpp == 2 && s_wk_ready) {
		pgm2_worker_wait();
		if (s_wk_has_frame) {
			const INT32 cw = (s_wk_w < w) ? s_wk_w : w;
			const INT32 ch = (s_wk_h < h) ? s_wk_h : h;
			const size_t row_bytes = (size_t)cw * 2;
			for (INT32 y = 0; y < ch; y++) {
				memcpy(pBurnDraw + y * nBurnPitch, s_wk_drawbuf + y * PGM2_SPRBUF_W, row_bytes);
			}
		} else {
			memset(pBurnDraw, 0, (size_t)nScreenHeight * (size_t)nBurnPitch);
		}
		memcpy(s_wk_oam, OamSnapshot, OAM_SNAPSHOT_SIZE);
		memcpy(s_wk_lineram, SnapLineRAM, LINERAM_SNAPSHOT_SIZE);
		if (Pgm2BgVRAM) memcpy(s_wk_bgvram, Pgm2BgVRAM, 0x2000);
		if (Pgm2FgVRAM) memcpy(s_wk_fgvram, Pgm2FgVRAM, 0x6000);
		if (Pgm2SpPal)  memcpy(s_wk_sppal,  Pgm2SpPal,  4096 * 4);
		if (Pgm2BgPal)  memcpy(s_wk_bgpal,  Pgm2BgPal,  2048 * 4);
		if (Pgm2TxPal)  memcpy(s_wk_txpal,  Pgm2TxPal,  512 * 4);
		if (Pgm2SpZoom) memcpy(s_wk_spzoom, Pgm2SpZoom, 128 * 4);
		s_wk_bgscroll = BURN_ENDIAN_SWAP_INT32(SnapBgScroll);
		s_wk_fgscroll = BURN_ENDIAN_SWAP_INT32(SnapFgScroll);
		s_wk_sprkey   = pgm2_calc_sprkey();
		s_wk_w = w; s_wk_h = h;
		pgm2_fence();
		if (!pgm2_worker_post()) {
			s_wk_pending = true;
			s_wk_has_frame = true;
			return 0;
		}
	}
#endif

	s_draw_oam      = OamSnapshot;
	s_draw_lineram  = SnapLineRAM;
	s_draw_bgscroll = BURN_ENDIAN_SWAP_INT32(SnapBgScroll);
	s_draw_fgscroll = BURN_ENDIAN_SWAP_INT32(SnapFgScroll);
	s_draw_sprkey   = pgm2_calc_sprkey();
	s_draw_bgvram   = Pgm2BgVRAM;
	s_draw_fgvram   = Pgm2FgVRAM;
	s_draw_spzoom   = Pgm2SpZoom;
	s_draw_buf      = pBurnDraw;
	s_draw_pitch    = nBurnPitch;

	if (nBurnBpp == 2) pgm2_build_pal16(Pgm2SpPal, Pgm2BgPal, Pgm2TxPal);
	UINT32 bg_col = 0;
	if (Pgm2BgPal) {
		if (nBurnBpp == 2) bg_col = s_bg_pal16[0];
		else {
			UINT32 rgb = BURN_ENDIAN_SWAP_INT32(Pgm2BgPal[0]);
			bg_col = BurnHighCol((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0);
		}
	}
	if (nBurnBpp == 2) {
		const UINT16 c16 = (UINT16)bg_col;
		const UINT32 c32 = ((UINT32)c16 << 16) | c16;
		const UINT64 c64 = ((UINT64)c32 << 32) | c32;
		for (INT32 y = 0; y < nScreenHeight; y++) {
			UINT8 *row = pBurnDraw + y * nBurnPitch;
			if (!((uintptr_t)row & 7u) && (nScreenWidth & 3) == 0) {
				UINT64 *r64 = (UINT64*)row;
				const INT32 n64 = nScreenWidth >> 2;
				for (INT32 i = 0; i < n64; i++) r64[i] = c64;
			} else {
				UINT16 *r16 = (UINT16*)row;
				for (INT32 x = 0; x < nScreenWidth; x++) r16[x] = c16;
			}
		}
	} else {
		for (INT32 y = 0; y < nScreenHeight; y++)
			for (INT32 x = 0; x < nScreenWidth; x++)
				pgm2PutPix(x, y, bg_col);
	}

	pgm2_draw_sprites();
	pgm2_blit_sprites(w, h, 1);
	pgm2_draw_bg(w, h);
	pgm2_blit_sprites(w, h, 0);
	pgm2_draw_fg(w, h);

	return 0;
}

// ---------------------------------------------------------------------------
// State save/restore for draw module
// ---------------------------------------------------------------------------

void pgm2ScanDraw(INT32 nAction)
{
#if defined(__PS3__)
	pgm2_worker_wait();
	s_wk_has_frame = false;
#endif
	if (nAction & ACB_VOLATILE) {
		ScanVar(OamSnapshot, sizeof(OamSnapshot), "PGM2 OAM Snapshot");
		ScanVar(SnapLineRAM, sizeof(SnapLineRAM), "PGM2 Line Scroll Snap");
		SCAN_VAR(SnapBgScroll);
		SCAN_VAR(SnapFgScroll);
		SCAN_VAR(SnapVidMode);
	}
}
