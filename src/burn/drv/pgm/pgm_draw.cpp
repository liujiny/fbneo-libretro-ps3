#include "pgm.h"
#include "pgm_sprite.h"

#ifdef __PS3__
#include "../../ps3_memory_pool.h"
#define PS3_PGM_MEM_LABEL(x) ps3_mem_diag_set_next_label(x)
#else
#define PS3_PGM_MEM_LABEL(x) ((void)0)
#endif

/*
	Video flag notes (b0e000 writes)

	0000 0000 0000 000x - sprite dma enable - pulse 0->1 to trigger (does 1->0 work?)
	0000 0000 0000 00x0 - nothing?
	0000 0000 0000 0x00 - IRQ4 ACK - pulse to trigger (0->1 and 1->0 work?)
	0000 0000 0000 x000 - IRQ6 ACK - pulse to trigger (0->1 and 1->0 work?)
	0000 0000 0xx0 0000 - all games except CAVE, but seems to serve no purpose when set?
	0000 0000 x000 0000	- loses refresh rate?
	0000 000x 0000 0000 - shows garbage on screen for all except background?
	0000 00x0 0000 0000 - disable everything except background layer?
	0000 0x00 0000 0000 - nothing?
	0000 x000 0000 0000 - disable text layer
	000x 0000 0000 0000 - disable background layer
	00x0 0000 0000 0000 - disable high priority sprites
	xx00 0000 0000 0000 - nothing?


	Sprite zooming notes:
	
	Dragon World II - set to English language has horrible zoom problems - this happens on real hardware
*/

//#define DUMP_SPRITE_BITMAPS
//#define DRAW_SPRITE_NUMBER

static INT32 enable_blending = 0;

static inline UINT8 pgm_sprite_color(UINT32 pixel)
{
	pixel &= nPGMSPRColMaskLen;
#ifdef __PS3__
	if (!nPGMSPRColPacked) return PGMSPRColROM[pixel];
	UINT32 actual = (nPGMSPRColROMLen / 2) * 3;
	if (pixel >= actual) return 0;
	UINT32 pair = (UINT32)(((UINT64)pixel * 0xAAAAAAABULL) >> 33);
	UINT32 shift = (pixel - pair * 3) * 5;
	UINT16 packed = pgm_ps3_color_read_pair(pair);
	return (packed >> shift) & 0x1f;
#else
	return PGMSPRColROM[pixel];
#endif
}

static inline void pgm_sprite_colors8_unpack_span(const UINT8 *span, UINT32 phase, UINT8 *out)
{
#if defined(__PS3__) && defined(WORDS_BIGENDIAN)
	UINT32 w0 = arm7_ppc_ld16(span, 0);
	UINT32 w1 = arm7_ppc_ld16(span, 2);
	UINT32 w2 = arm7_ppc_ld16(span, 4);
#else
	UINT32 w0 = span[0] | (span[1] << 8);
	UINT32 w1 = span[2] | (span[3] << 8);
	UINT32 w2 = span[4] | (span[5] << 8);
#endif

	if (phase == 0)
	{
		out[0] = w0 & 0x1f;
		out[1] = (w0 >> 5) & 0x1f;
		out[2] = (w0 >> 10) & 0x1f;
		out[3] = w1 & 0x1f;
		out[4] = (w1 >> 5) & 0x1f;
		out[5] = (w1 >> 10) & 0x1f;
		out[6] = w2 & 0x1f;
		out[7] = (w2 >> 5) & 0x1f;
	}
	else if (phase == 1)
	{
		out[0] = (w0 >> 5) & 0x1f;
		out[1] = (w0 >> 10) & 0x1f;
		out[2] = w1 & 0x1f;
		out[3] = (w1 >> 5) & 0x1f;
		out[4] = (w1 >> 10) & 0x1f;
		out[5] = w2 & 0x1f;
		out[6] = (w2 >> 5) & 0x1f;
		out[7] = (w2 >> 10) & 0x1f;
	}
	else
	{
#if defined(__PS3__) && defined(WORDS_BIGENDIAN)
		UINT32 w3 = arm7_ppc_ld16(span, 6);
#else
		UINT32 w3 = span[6] | (span[7] << 8);
#endif
		out[0] = (w0 >> 10) & 0x1f;
		out[1] = w1 & 0x1f;
		out[2] = (w1 >> 5) & 0x1f;
		out[3] = (w1 >> 10) & 0x1f;
		out[4] = w2 & 0x1f;
		out[5] = (w2 >> 5) & 0x1f;
		out[6] = (w2 >> 10) & 0x1f;
		out[7] = w3 & 0x1f;
	}
}

static inline void pgm_sprite_colors8(UINT32 pixel, UINT8 *out)
{
#ifdef __PS3__
	pixel &= nPGMSPRColMaskLen;
	UINT32 actual = (nPGMSPRColROMLen / 2) * 3;
	if (nPGMSPRColPacked && pixel + 7 < actual && pixel + 7 <= (UINT32)nPGMSPRColMaskLen) {
		UINT32 pair = (UINT32)(((UINT64)pixel * 0xAAAAAAABULL) >> 33);
		UINT32 phase = pixel - pair * 3;
		UINT32 offset = pair << 1;
		UINT32 page_off = offset & (PGM_PS3_COLOR_PAGE_SIZE - 1);
		if (nPGMSPRColFileCacheActive && page_off <= PGM_PS3_COLOR_PAGE_SIZE - 8) {
			UINT32 page = offset >> PGM_PS3_COLOR_PAGE_SHIFT;
			UINT32 set = page & PGM_PS3_COLOR_CACHE_MASK;
			UINT32 base_slot = set << 1;
			const UINT8 *pg;
			if (PGMSPRColPageTag[base_slot] == (INT32)page) {
				g_ps3_color_set_rr[set] = 1;
				pg = PGMSPRColPageCache + (base_slot << PGM_PS3_COLOR_PAGE_SHIFT);
			} else if (PGMSPRColPageTag[base_slot + 1] == (INT32)page) {
				g_ps3_color_set_rr[set] = 0;
				pg = PGMSPRColPageCache + ((base_slot + 1) << PGM_PS3_COLOR_PAGE_SHIFT);
			} else {
				pg = pgm_ps3_color_cache_miss(page);
			}
			pgm_sprite_colors8_unpack_span(pg + page_off, phase, out);
			return;
		}
		UINT16 packed = pgm_ps3_color_read_pair(pair);
		for (INT32 i = 0; i < 8; i++) {
			out[i] = (packed >> (phase * 5)) & 0x1f;
			if (++phase == 3 && i != 7) {
				phase = 0;
				pair++;
				packed = pgm_ps3_color_read_pair(pair);
			}
		}
		return;
	}
#endif
	for (INT32 i = 0; i < 8; i++) out[i] = pgm_sprite_color(pixel + i);
}

#ifdef __PS3__
static inline void pgm_unpack8_cached(UINT32 aoffset, UINT32 &col_cur_page, const UINT8 *&col_page_ptr, UINT8 *out)
{
	UINT32 pixel = aoffset & (UINT32)nPGMSPRColMaskLen;
	UINT32 pair = (UINT32)(((UINT64)pixel * 0xAAAAAAABULL) >> 33);
	UINT32 phase = pixel - pair * 3;
	UINT32 offset = pair << 1;
	UINT32 in_page = offset & (PGM_PS3_COLOR_PAGE_SIZE - 1);
	if (__builtin_expect(nPGMSPRColPacked && in_page <= PGM_PS3_COLOR_PAGE_SIZE - 8 &&
		pixel + 7 < ((UINT32)nPGMSPRColROMLen >> 1) * 3u && pixel + 7 <= (UINT32)nPGMSPRColMaskLen, 1)) {
		UINT32 page = offset >> PGM_PS3_COLOR_PAGE_SHIFT;
		if (__builtin_expect(page != col_cur_page, 0)) {
			col_page_ptr = pgm_ps3_color_page_ptr(offset, &col_cur_page);
		}
		pgm_sprite_colors8_unpack_span(col_page_ptr + in_page, phase, out);
		return;
	}
	pgm_sprite_colors8(aoffset, out);
}
#endif

static INT32   nTileMask = 0;
static UINT8   sprmsktab[0x100];
static UINT8  *SpritePrio;		// sprite priorities
static INT32   s_spr_prev_min_y = 0, s_spr_prev_max_y = -1;
static INT32   s_spr_cur_min_y  = 0, s_spr_cur_max_y  = -1;
#ifdef __PS3__
#define PGM_BG_CACHE_TILES 512
static UINT8 *pgmBgTileCache;
static INT32 pgmBgTileTag[PGM_BG_CACHE_TILES];

static UINT8 *pgm_bg_tile(INT32 code)
{
	INT32 slot = code & (PGM_BG_CACHE_TILES - 1);
	UINT8 *base = pgmBgTileCache + (slot << 10);
	if (pgmBgTileTag[slot] != code) {
		const UINT8 *src = PGMTileROMExp + code * 640;
		UINT8 *dst = base;
		for (INT32 i = 0; i < 128; i++, src += 5, dst += 8) {
			dst[0] = src[0] & 0x1f;
			dst[1] = (src[0] >> 5) | ((src[1] << 3) & 0x18);
			dst[2] = (src[1] >> 2) & 0x1f;
			dst[3] = (src[1] >> 7) | ((src[2] << 1) & 0x1e);
			dst[4] = (src[2] >> 4) | ((src[3] << 4) & 0x10);
			dst[5] = (src[3] >> 1) & 0x1f;
			dst[6] = (src[3] >> 6) | ((src[4] << 2) & 0x1c);
			dst[7] = (src[4] >> 3) & 0x1f;
		}
		pgmBgTileTag[slot] = code;
	}
	return base;
}
#endif
static UINT16 *pTempScreen;		// sprites
static UINT16 *pTempDraw;		// pre-zoomed sprites
static UINT8  *tiletrans;		// tile transparency table
static UINT8  *texttrans;		// text transparency table
static UINT32 *pTempDraw32;		// 32 bit temporary bitmap (blending!)
static UINT8  *pSpriteBlendTable;	// if blending is available, allocate this.

static inline UINT32 alpha_blend(UINT32 d, UINT32 s, UINT32 p)
{
	INT32 a = 255 - p;

	return (((((s & 0xff00ff) * p) + ((d & 0xff00ff) * a)) & 0xff00ff00) +
		((((s & 0x00ff00) * p) + ((d & 0x00ff00) * a)) & 0x00ff0000)) >> 8;
}

#ifdef DRAW_SPRITE_NUMBER

static UINT8 font_pixels[16][7*5] = {
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,0,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// 0
	{ 0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,},// 1
	{ 0,0,0,0,0,0,0,1,1,0,0,1,0,1,0,0,0,0,1,0,0,0,1,0,0,0,1,1,1,0,0,0,0,0,0,},// 2
	{ 0,0,0,0,0,0,1,1,1,0,0,0,0,1,0,0,1,1,1,0,0,0,0,1,0,0,1,1,1,0,0,0,0,0,0,},// 3
	{ 0,0,0,0,0,0,1,0,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,},// 4
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,1,0,0,0,0,0,1,0,0,1,1,1,0,0,0,0,0,0,},// 5
	{ 0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// 6
	{ 0,0,0,0,0,0,1,1,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,},// 7
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// 8
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,},// 9
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,1,0,1,0,0,1,0,1,0,0,0,0,0,0,},// A
//	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,0,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// B (looks like '8')
	{ 0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// b
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,1,1,0,0,0,0,0,0,},// C
//	{ 0,0,0,0,0,0,1,1,0,0,0,1,0,1,0,0,1,0,1,0,0,1,0,1,0,0,1,1,0,0,0,0,0,0,0,},// D (looks like '0')
	{ 0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1,1,0,0,1,0,1,0,0,1,1,1,0,0,0,0,0,0,},// d
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,1,1,0,0,0,0,0,0,},// E
	{ 0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,} // F
};

static void draw_font(INT32 sx, INT32 sy, UINT32 code)
{
	INT32 enable1 = 0;

	for (INT32 z = 7; z >= 0; z--)
	{
		INT32 chr = (code >> (z*4))&0xf;

		if (enable1 == 0 && chr == 0) continue; // skip leading 0's
		enable1 = 1;

		UINT8 *gfx = font_pixels[chr];

		if (enable_blending) {
			for (INT32 y = 0; y < 7; y++) {
				if ((sy+y)<0 || (sy+y)>=nScreenHeight) continue; // clip
	
				UINT32 *dst = pTempDraw32 + (sy + y) * nScreenWidth;
	
				for (INT32 x = 0; x < 5; x++) {
					if ((sx+x)<0 || (sx+x)>=nScreenWidth) continue; // clip
	
					INT32 pxl = gfx[(y*5)+x];
					if (pxl) {
						dst[(sx+x)] = 0xffffff;
					} else {
						dst[(sx+x)] = 0x000000;
					}
				}
			}
		} else {
			for (INT32 y = 0; y < 7; y++) {
				if ((sy+y)<0 || (sy+y)>=nScreenHeight) continue; // clip
	
				UINT16 *dst = pTransDraw + (sy + y) * nScreenWidth;
	
				for (INT32 x = 0; x < 5; x++) {
					if ((sx+x)<0 || (sx+x)>=nScreenWidth) continue; // clip
	
					INT32 pxl = gfx[(y*5)+x];
					if (pxl) {
						dst[(sx+x)] = 0x901;
					} else {
						dst[(sx+x)] = 0x900;
					}
				}
			}
		}

		sx += 5;
	}
}

static void pgm_drawsprites_fonts(INT32 priority)
{
	UINT16 *source = PGMSprBuf;
	UINT16 *finish = PGMSprBuf + 0xa00/2;

	while (finish > source)
	{
		if (source[4] == 0) break;

		INT32 xpos =  BURN_ENDIAN_SWAP_INT16(source[0]) & 0x07ff;
		INT32 ypos =  BURN_ENDIAN_SWAP_INT16(source[1]) & 0x03ff;
		INT32 prio = (BURN_ENDIAN_SWAP_INT16(source[2]) & 0x0080) >> 7;
		INT32 boff =((BURN_ENDIAN_SWAP_INT16(source[2]) & 0x007f) << 16) | (BURN_ENDIAN_SWAP_INT16(source[3]) & 0xffff);

		if (priority==prio)
			draw_font(xpos, ypos, boff);

		source += 5;
	}
}
#endif

static inline UINT8 pgm_mask_byte(UINT32 offset)
{
#ifdef __PS3__
	return pgm_ps3_mask_read(offset);
#else
	return PGMSPRMaskROM[offset & nPGMSPRMaskMaskLen];
#endif
}

inline static UINT32 CalcCol(UINT16 nColour)
{
	INT32 r, g, b;

	r = (nColour & 0x7C00) >> 7;	// Red 
	r |= r >> 5;
	g = (nColour & 0x03E0) >> 2;	// Green
	g |= g >> 5;
	b = (nColour & 0x001F) << 3;	// Blue
	b |= b >> 5;

	if (enable_blending) return (r<<16)|(g<<8)|(b<<0);

	return BurnHighCol(r, g, b, 0);
}

static void pgm_prepare_sprite(INT32 wide, INT32 high, INT32 palt, INT32 boffset)
{
	UINT16* dest = pTempDraw;
	UINT8 * bdata = PGMSPRMaskROM;
	INT32 bdatasize = nPGMSPRMaskMaskLen;

	wide *= 16;
	palt *= 32;

	UINT32 aoffset = (pgm_mask_byte(boffset + 3) << 24) | (pgm_mask_byte(boffset + 2) << 16) | (pgm_mask_byte(boffset + 1) << 8) | (pgm_mask_byte(boffset));
	aoffset = (aoffset >> 2) * 3;

	boffset += 4;

#ifdef __PS3__
	UINT32 mask_cur_page = 0xffffffffu;
	const UINT8 *mask_page_ptr = NULL;
	UINT32 col_cur_page = 0xffffffffu;
	const UINT8 *col_page_ptr = NULL;
	#define PGM_PREP_MASK_BYTE(off) \
		(((((off) & (UINT32)nPGMSPRMaskMaskLen) >> PGM_PS3_MASK_PAGE_SHIFT) == mask_cur_page) \
			? mask_page_ptr[((off) & (UINT32)nPGMSPRMaskMaskLen) & (PGM_PS3_MASK_PAGE_SIZE - 1)] \
			: (mask_page_ptr = pgm_ps3_mask_page_ptr((off), &mask_cur_page))[((off) & (UINT32)nPGMSPRMaskMaskLen) & (PGM_PS3_MASK_PAGE_SIZE - 1)])
#endif
	for (INT32 ycnt = 0; ycnt < high; ycnt++)
	{
		for (INT32 xcnt = 0; xcnt < wide; xcnt+=8)
		{
			#ifdef __PS3__
			UINT8 mask = PGM_PREP_MASK_BYTE(boffset);
			if (mask == 0xff) {
				UINT64 *d64 = (UINT64 *)(dest + xcnt);
				d64[0] = 0x8000800080008000ULL;
				d64[1] = 0x8000800080008000ULL;
			} else {
				UINT8 colors[8];
				pgm_unpack8_cached(aoffset, col_cur_page, col_page_ptr, colors);
				if (mask == 0x00) {
					dest[xcnt + 0] = colors[0] + palt;
					dest[xcnt + 1] = colors[1] + palt;
					dest[xcnt + 2] = colors[2] + palt;
					dest[xcnt + 3] = colors[3] + palt;
					dest[xcnt + 4] = colors[4] + palt;
					dest[xcnt + 5] = colors[5] + palt;
					dest[xcnt + 6] = colors[6] + palt;
					dest[xcnt + 7] = colors[7] + palt;
					aoffset += 8;
				} else {
					aoffset += zoom_draw_table[mask](dest + xcnt, colors, palt);
				}
			}
#else
			aoffset += zoom_draw_table[pgm_mask_byte(boffset)](dest + xcnt, PGMSPRColROM + (aoffset & nPGMSPRColMaskLen), palt);
#endif

			boffset++;
		}

		dest += wide;
	}
#ifdef __PS3__
	#undef PGM_PREP_MASK_BYTE
#endif
}

template<INT32 FLIP, INT32 XGROW, bool CLIP>
static inline void draw_sprite_line_impl(INT32 wide16, UINT16* dest, UINT8 *pdest, UINT16* dest2, UINT8 *pdest2, INT32 xzoom, INT32 yoffset, INT32 xpos, INT32 prio)
{
	const UINT16 *src_row = pTempDraw + yoffset;
	INT32 xcntdraw = 0;

	for (INT32 xcnt = 0; xcnt < wide16; xcnt++)
	{
		INT32 xzoombit = (xzoom >> (xcnt & 0x1f)) & 1;
		if (xzoombit && !XGROW) continue;

		INT32 xoffset = FLIP ? (wide16 - xcnt - 1) : xcnt;
		UINT16 srcdat = src_row[xoffset];

		if (xzoombit && XGROW)
		{
			INT32 xdrawpos = xpos + xcntdraw;
			if (!(srcdat & 0x8000))
			{
				if (!CLIP || (xdrawpos >= 0 && xdrawpos < nScreenWidth)) {
					dest[xdrawpos] = srcdat;
					pdest[xdrawpos] = prio;
					if (dest2) { dest2[xdrawpos] = srcdat; pdest2[xdrawpos] = prio; }
				}
				INT32 xdrawpos1 = xdrawpos + 1;
				if (!CLIP || (xdrawpos1 >= 0 && xdrawpos1 < nScreenWidth)) {
					dest[xdrawpos1] = srcdat;
					pdest[xdrawpos1] = prio;
					if (dest2) { dest2[xdrawpos1] = srcdat; pdest2[xdrawpos1] = prio; }
				}
			}
			xcntdraw += 2;
			if (xdrawpos >= nScreenWidth) break;
		}
		else
		{
			INT32 xdrawpos = xpos + xcntdraw;
			if (!(srcdat & 0x8000))
			{
				if (!CLIP || (xdrawpos >= 0 && xdrawpos < nScreenWidth)) {
					dest[xdrawpos] = srcdat;
					pdest[xdrawpos] = prio;
					if (dest2) { dest2[xdrawpos] = srcdat; pdest2[xdrawpos] = prio; }
				}
			}
			xcntdraw++;
			if (xdrawpos == nScreenWidth) break;
		}
	}
}

static inline void draw_sprite_line(INT32 wide, UINT16* dest, UINT8 *pdest, UINT16* dest2, UINT8 *pdest2, INT32 xzoom, INT32 xgrow, INT32 yoffset, INT32 flip, INT32 xpos, INT32 prio)
{
	INT32 wide16 = wide * 16;
	INT32 max_w = xgrow ? (wide16 * 2) : wide16;
	bool need_clip = (xpos < 0 || xpos + max_w > nScreenWidth);
	INT32 f = flip & 1;

	if (!need_clip) {
		if (f) {
			if (xgrow) draw_sprite_line_impl<1, 1, false>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
			else       draw_sprite_line_impl<1, 0, false>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
		} else {
			if (xgrow) draw_sprite_line_impl<0, 1, false>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
			else       draw_sprite_line_impl<0, 0, false>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
		}
	} else {
		if (f) {
			if (xgrow) draw_sprite_line_impl<1, 1, true>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
			else       draw_sprite_line_impl<1, 0, true>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
		} else {
			if (xgrow) draw_sprite_line_impl<0, 1, true>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
			else       draw_sprite_line_impl<0, 0, true>(wide16, dest, pdest, dest2, pdest2, xzoom, yoffset, xpos, prio);
		}
	}
}

static void pgm_draw_sprite_nozoom(INT32 wide, INT32 high, INT32 palt, INT32 boffset, INT32 xpos, INT32 ypos, INT32 flipx, INT32 flipy, INT32 prio)
{
	UINT16 *dest = pTempScreen;
	UINT8 *pdest = SpritePrio;
	UINT8 * bdata = PGMSPRMaskROM;
	UINT8 * adata = PGMSPRColROM;
	INT32 bdatasize = nPGMSPRMaskMaskLen;
	INT32 adatasize = nPGMSPRColMaskLen;
	INT32 yoff, xoff;

	UINT16 msk;

	UINT32 aoffset = (pgm_mask_byte(boffset + 3) << 24) | (pgm_mask_byte(boffset + 2) << 16) | (pgm_mask_byte(boffset + 1) << 8) | (pgm_mask_byte(boffset));
	aoffset = (aoffset >> 2) * 3;
	aoffset &= adatasize;

	boffset += 4;
	wide <<= 4;

	palt <<= 5;

	sprite_draw_nozoom_function *drawsprite = nozoom_draw_table[flipx ? 1 : 0];

	UINT32 mask_cur_page = 0xffffffffu;
	const UINT8 *mask_page_ptr = NULL;
	UINT32 col_cur_page = 0xffffffffu;
	const UINT8 *col_page_ptr = NULL;
#ifdef __PS3__
	#define PGM_FAST_MASK_BYTE(off) \
		(((((off) & (UINT32)nPGMSPRMaskMaskLen) >> PGM_PS3_MASK_PAGE_SHIFT) == mask_cur_page) \
			? mask_page_ptr[((off) & (UINT32)nPGMSPRMaskMaskLen) & (PGM_PS3_MASK_PAGE_SIZE - 1)] \
			: (mask_page_ptr = pgm_ps3_mask_page_ptr((off), &mask_cur_page))[((off) & (UINT32)nPGMSPRMaskMaskLen) & (PGM_PS3_MASK_PAGE_SIZE - 1)])
#else
	#define PGM_FAST_MASK_BYTE(off) pgm_mask_byte(off)
#endif
	INT32 y0 = (ypos < 0) ? 0 : ypos;
	INT32 y1 = ypos + high - 1;
	if (y1 >= nScreenHeight) y1 = nScreenHeight - 1;
	if (y0 <= y1) {
		if (y0 < s_spr_cur_min_y) s_spr_cur_min_y = y0;
		if (y1 > s_spr_cur_max_y) s_spr_cur_max_y = y1;
	}

	for (INT32 ycnt = 0; ycnt < high; ycnt++) {
		if (flipy) {
			yoff = ypos + ((high-1) - ycnt);
			if (yoff < 0) break;
			if (yoff < nScreenHeight) {
				dest = pTempScreen + (yoff * nScreenWidth);
				pdest = SpritePrio + (yoff * nScreenWidth);
			}
		} else {
			yoff = ypos + ycnt;
			if (yoff >= nScreenHeight) break;
			if (yoff >= 0)  {
				dest = pTempScreen + (yoff * nScreenWidth);
				pdest = SpritePrio + (yoff * nScreenWidth);
			}
		}

		if (yoff >= 0 && yoff < nScreenHeight && xpos >= 0 && (xpos + wide) <= nScreenWidth)
		{
			for (INT32 xcnt = 0; xcnt < wide; xcnt+=8)
			{
				if (flipx) {
					xoff = xpos + ((wide - 8) - xcnt);
				} else {
					xoff = xpos + xcnt;
				}

				#ifdef __PS3__
				UINT8 mask = PGM_FAST_MASK_BYTE(boffset);
				if (mask != 0xff) {
					UINT8 colors[8];
					pgm_unpack8_cached(aoffset, col_cur_page, col_page_ptr, colors);
					if (mask == 0x00) {
						if (!flipx) {
							dest[xoff + 0] = colors[0] + palt; pdest[xoff + 0] = prio;
							dest[xoff + 1] = colors[1] + palt; pdest[xoff + 1] = prio;
							dest[xoff + 2] = colors[2] + palt; pdest[xoff + 2] = prio;
							dest[xoff + 3] = colors[3] + palt; pdest[xoff + 3] = prio;
							dest[xoff + 4] = colors[4] + palt; pdest[xoff + 4] = prio;
							dest[xoff + 5] = colors[5] + palt; pdest[xoff + 5] = prio;
							dest[xoff + 6] = colors[6] + palt; pdest[xoff + 6] = prio;
							dest[xoff + 7] = colors[7] + palt; pdest[xoff + 7] = prio;
						} else {
							dest[xoff + 7] = colors[0] + palt; pdest[xoff + 7] = prio;
							dest[xoff + 6] = colors[1] + palt; pdest[xoff + 6] = prio;
							dest[xoff + 5] = colors[2] + palt; pdest[xoff + 5] = prio;
							dest[xoff + 4] = colors[3] + palt; pdest[xoff + 4] = prio;
							dest[xoff + 3] = colors[4] + palt; pdest[xoff + 3] = prio;
							dest[xoff + 2] = colors[5] + palt; pdest[xoff + 2] = prio;
							dest[xoff + 1] = colors[6] + palt; pdest[xoff + 1] = prio;
							dest[xoff + 0] = colors[7] + palt; pdest[xoff + 0] = prio;
						}
						aoffset += 8;
					} else {
						aoffset += drawsprite[mask](dest + xoff, pdest + xoff, colors, palt, prio);
					}
				}
#else
				aoffset += drawsprite[pgm_mask_byte(boffset)](dest + xoff, pdest + xoff, PGMSPRColROM + (aoffset & nPGMSPRColMaskLen), palt, prio);
#endif
				boffset++;
			}
		} else {
			for (INT32 xcnt = 0; xcnt < wide; xcnt+=8)
			{
				msk = PGM_FAST_MASK_BYTE(boffset) ^ 0xff;
				boffset++;
				aoffset &= adatasize;

				if (yoff < 0 || yoff >= nScreenHeight || msk == 0) {
					aoffset += sprmsktab[msk];

					continue;
				}

				if (flipx) {
					xoff = xpos + (wide - xcnt) - 1;

					if (xoff < 0 || xoff >= nScreenWidth + 8) {
						aoffset += sprmsktab[msk];
						continue;
					}

					UINT8 colors[8];
#ifdef __PS3__
					pgm_unpack8_cached(aoffset, col_cur_page, col_page_ptr, colors);
#else
					pgm_sprite_colors8(aoffset, colors);
#endif
					if (xoff >= 7 && xoff < nScreenWidth) {
						INT32 xleft = xoff - 7;
						if (msk == 0xff) {
							dest[xleft + 7] = colors[0] + palt; pdest[xleft + 7] = prio;
							dest[xleft + 6] = colors[1] + palt; pdest[xleft + 6] = prio;
							dest[xleft + 5] = colors[2] + palt; pdest[xleft + 5] = prio;
							dest[xleft + 4] = colors[3] + palt; pdest[xleft + 4] = prio;
							dest[xleft + 3] = colors[4] + palt; pdest[xleft + 3] = prio;
							dest[xleft + 2] = colors[5] + palt; pdest[xleft + 2] = prio;
							dest[xleft + 1] = colors[6] + palt; pdest[xleft + 1] = prio;
							dest[xleft + 0] = colors[7] + palt; pdest[xleft + 0] = prio;
							aoffset += 8;
						} else {
							aoffset += drawsprite[msk ^ 0xff](dest + xleft, pdest + xleft, colors, palt, prio);
						}
						continue;
					}
					UINT32 ci = 0;
					for (INT32 x = 0; x < 8; x++, xoff--)
					{
						if (msk & 0x0001)
						{
							if (xoff >= 0 && xoff < nScreenWidth) {
								dest[xoff] = colors[ci] | palt;
								pdest[xoff] = prio;
							}
		
							ci++;
							aoffset++;
						}
		
						msk >>= 1;
						if (!msk) break;
					}
				} else {
					xoff = xpos + xcnt;

					if (xoff < -7 || xoff >= nScreenWidth) {
						aoffset += sprmsktab[msk];
						continue;
					}

					if (xoff >= 0 && xoff + 8 <= nScreenWidth) {
						UINT8 colors[8];
#ifdef __PS3__
						pgm_unpack8_cached(aoffset, col_cur_page, col_page_ptr, colors);
#else
						pgm_sprite_colors8(aoffset, colors);
#endif
						if (msk == 0xff) {
							dest[xoff + 0] = colors[0] + palt; pdest[xoff + 0] = prio;
							dest[xoff + 1] = colors[1] + palt; pdest[xoff + 1] = prio;
							dest[xoff + 2] = colors[2] + palt; pdest[xoff + 2] = prio;
							dest[xoff + 3] = colors[3] + palt; pdest[xoff + 3] = prio;
							dest[xoff + 4] = colors[4] + palt; pdest[xoff + 4] = prio;
							dest[xoff + 5] = colors[5] + palt; pdest[xoff + 5] = prio;
							dest[xoff + 6] = colors[6] + palt; pdest[xoff + 6] = prio;
							dest[xoff + 7] = colors[7] + palt; pdest[xoff + 7] = prio;
							aoffset += 8;
						} else {
							aoffset += drawsprite[msk ^ 0xff](dest + xoff, pdest + xoff, colors, palt, prio);
						}
						continue;
					}
					UINT8 colors[8];
#ifdef __PS3__
					pgm_unpack8_cached(aoffset, col_cur_page, col_page_ptr, colors);
#else
					pgm_sprite_colors8(aoffset, colors);
#endif
					UINT32 ci = 0;
					for (INT32 x = 0; x < 8; x++, xoff++)
					{
						if (msk & 0x0001)
						{
							if (xoff >= 0 && xoff < nScreenWidth) {
								dest[xoff] = colors[ci] | palt;
								pdest[xoff] = prio;
							}
		
							ci++;
							aoffset++;
						}
		
						msk >>= 1;
						if (!msk) break;
					}
				}
			}
		}
	}
	#undef PGM_FAST_MASK_BYTE
}

#ifdef DUMP_SPRITE_BITMAPS
static void pgm_dump_sprite(INT32 wide, INT32 high, INT32 palt, INT32 boffset, INT32 xpos, INT32 ypos, INT32 flipx, INT32 flipy, INT32 prio)
{
	if (nBurnBPP < 3) return;

	UINT32 *dest = pTempDraw32;
	UINT8 * bdata = PGMSPRMaskROM;
	UINT8 * adata = PGMSPRColROM;
	INT32 bdatasize = nPGMSPRMaskMaskLen;
	INT32 adatasize = nPGMSPRColMaskLen;
	INT32 yoff, xoff;

	UINT16 msk;

	UINT32 boffset_initial = boffset/2;

	UINT32 aoffset = (pgm_mask_byte(boffset + 3) << 24) | (pgm_mask_byte(boffset + 2) << 16) | (pgm_mask_byte(boffset + 1) << 8) | (pgm_mask_byte(boffset));
	aoffset = (aoffset >> 2) * 3;
	aoffset &= adatasize;

	xpos = 0;
	ypos = 0;

	boffset += 4;
	wide <<= 4;

	palt <<= 5;

	UINT32 tcolor = BurnHighCol(0xff,0,0xff,0);

	for (INT32 y = 0; y < high; y++) {
		for (INT32 x = 0; x < wide; x++) {
			dest[y*1024+x] = tcolor;
		}
	}

	for (INT32 ycnt = 0; ycnt < high; ycnt++) {
		if (flipy) {
			yoff = ypos + ((high-1) - ycnt);
			if (yoff < 0) break;
			if (yoff < 512) {
				dest = pTempDraw32 + (yoff * 1024);
			}
		} else {
			yoff = ypos + ycnt;
			if (yoff >= 512) break;
			if (yoff >= 0)  {
				dest = pTempDraw32 + (yoff * 1024);
			}
		}

		{
			for (INT32 xcnt = 0; xcnt < wide; xcnt+=8)
			{
				msk = PGM_FAST_MASK_BYTE(boffset) ^ 0xff;
				boffset++;
				aoffset &= adatasize;

				if (yoff < 0 || yoff >= 512 || msk == 0) {
					aoffset += sprmsktab[msk];

					continue;
				}

				if (flipx) {
					xoff = xpos + (wide - xcnt) - 1;

					if (xoff < -7 || xoff >= 1024+8) {
						aoffset += sprmsktab[msk];
						continue;
					}

					for (INT32 x = 0; x < 8; x++, xoff--)
					{
						if (msk & 0x0001)
						{
							if (xoff >= 0 && xoff < 1024) {
								dest[xoff] = RamCurPal[pgm_sprite_color(aoffset) | palt];
							}
		
							aoffset++;
						}
		
						msk >>= 1;
						if (!msk) break;
					}
				} else {
					xoff = xpos + xcnt;

					if (xoff < -7 || xoff >= 1024) {
						aoffset += sprmsktab[msk];
						continue;
					}

					for (INT32 x = 0; x < 8; x++, xoff++)
					{
						if (msk & 0x0001)
						{
							if (xoff >= 0 && xoff < 1024) {
								dest[xoff] = RamCurPal[pgm_sprite_color(aoffset) | palt];
							}
		
							aoffset++;
						}
		
						msk >>= 1;
						if (!msk) break;
					}
				}
			}
		}
	}

#define SET_FILE_SIZE(x)	\
	bmp_data[2] = (x);	\
	bmp_data[3] = (x)>>8;	\
	bmp_data[4] = (x)>>16

#define SET_BITMAP_SIZE(x)	\
	bmp_data[0x22] = (x);	\
	bmp_data[0x23] = (x)>>8;	\
	bmp_data[0x24] = (x)>>16

#define SET_BITMAP_WIDTH(x)	\
	bmp_data[0x12] = (x);	\
	bmp_data[0x13] = (x)>>8;	\
	bmp_data[0x14] = (x)>>16

#define SET_BITMAP_HEIGHT(x)	\
	bmp_data[0x16] = (x);	\
	bmp_data[0x17] = (x)>>8;	\
	bmp_data[0x18] = (x)>>16

	UINT8 bmp_data[0x36] = {
		0x42, 0x4D, 		// 'BM' (leave alone)
		0x00, 0x00, 0x00, 0x00, // file size
		0x00, 0x00, 0x00, 0x00, // padding
		0x36, 0x00, 0x00, 0x00, // offset to data (leave alone)
		0x28, 0x00, 0x00, 0x00, // windows mode (leave alone)
		0x00, 0x00, 0x00, 0x00, // bitmap width
		0x00, 0x00, 0x00, 0x00, // bitmap height
		0x01, 0x00,		// planes (1) always!
		0x20, 0x00, 		// bits per pixel (let's do 32 so no conversion!)
		0x00, 0x00, 0x00, 0x00, // compression (none)
		0x00, 0x00, 0x00, 0x00, // size of bitmap data
		0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00
	};

	SET_FILE_SIZE((wide*high*4)+54);
	SET_BITMAP_SIZE(wide*high*4);
	SET_BITMAP_WIDTH(wide);
	SET_BITMAP_HEIGHT(high);

	char output[256];
	sprintf (output, "blendbmp/%8.8x_%dx%d.bmp", boffset_initial,wide,high);
	FILE *fa;
	fa = fopen(output, "rb");
	if (fa) {
		fclose (fa);
		return;
	}
	fa = fopen(output, "wb");
	fwrite (bmp_data,0x36,1,fa);
	for (INT32 y = high-1; y >= 0; y--) { // bitmap format is flipped
		fwrite (pTempDraw32 + 1024 * y,wide*4,1,fa);
	}
	fclose (fa);
}
#endif

static void draw_sprite_new_zoomed(INT32 wide, INT32 high, INT32 xpos, INT32 ypos, INT32 palt, INT32 boffset, INT32 flip, UINT32 xzoom, INT32 xgrow, UINT32 yzoom, INT32 ygrow, INT32 prio )
{
	if (!wide) return;

#ifdef DUMP_SPRITE_BITMAPS
	pgm_dump_sprite(wide, high, palt, boffset, xpos, ypos, flip & 1, flip & 2, prio);
#endif

	if (yzoom == 0 && xzoom == 0) {
		if (xpos >= nScreenWidth || ypos >= nScreenHeight || xpos + wide * 16 <= 0 || ypos + high <= 0) return;
		pgm_draw_sprite_nozoom(wide, high, palt, boffset, xpos, ypos, flip & 1, flip & 2, prio);
		return;
	}

	if (xpos >= nScreenWidth || ypos >= nScreenHeight || xpos + wide * 32 <= 0 || ypos + high * 2 <= 0) return;

	INT32 ycnt;
	INT32 ydrawpos;
	UINT16 *dest;
	UINT8 *pdest;
	INT32 yoffset;
	INT32 ycntdraw;
	INT32 yzoombit;

	pgm_prepare_sprite(wide, high, palt, boffset);

	INT32 z_min_y = nScreenHeight;
	INT32 z_max_y = -1;
	ycnt = 0;
	ycntdraw = 0;
	while (ycnt < high)
	{
		yzoombit = (yzoom >> (ycnt&0x1f))&1;

		if (yzoombit == 1 && ygrow == 1) // double this line
		{
			ydrawpos = ypos + ycntdraw;
			if (!(flip&0x02)) yoffset = (ycnt*(wide*16));
			else yoffset = ( (high-ycnt-1)*(wide*16));

			bool y0_ok = (ydrawpos >= 0 && ydrawpos < nScreenHeight);
			bool y1_ok = (ydrawpos + 1 >= 0 && ydrawpos + 1 < nScreenHeight);
			if (y0_ok && y1_ok) {
				if (ydrawpos < z_min_y) z_min_y = ydrawpos;
				if (ydrawpos + 1 > z_max_y) z_max_y = ydrawpos + 1;
				dest = pTempScreen + ydrawpos * nScreenWidth;
				pdest = SpritePrio + ydrawpos * nScreenWidth;
				draw_sprite_line(wide, dest, pdest, dest + nScreenWidth, pdest + nScreenWidth, xzoom, xgrow, yoffset, flip, xpos, prio);
			} else if (y0_ok) {
				if (ydrawpos < z_min_y) z_min_y = ydrawpos;
				if (ydrawpos > z_max_y) z_max_y = ydrawpos;
				dest = pTempScreen + ydrawpos * nScreenWidth;
				pdest = SpritePrio + ydrawpos * nScreenWidth;
				draw_sprite_line(wide, dest, pdest, NULL, NULL, xzoom, xgrow, yoffset, flip, xpos, prio);
			} else if (y1_ok) {
				if (ydrawpos + 1 < z_min_y) z_min_y = ydrawpos + 1;
				if (ydrawpos + 1 > z_max_y) z_max_y = ydrawpos + 1;
				dest = pTempScreen + (ydrawpos + 1) * nScreenWidth;
				pdest = SpritePrio + (ydrawpos + 1) * nScreenWidth;
				draw_sprite_line(wide, dest, pdest, NULL, NULL, xzoom, xgrow, yoffset, flip, xpos, prio);
			}
			ycntdraw += 2;
			if (ydrawpos + 1 >= nScreenHeight) ycnt = high;
		}
		else if (yzoombit ==1 && ygrow == 0)
		{
			// skip this line
			// we should process anyway if we don't do the pre-decode...
		}
		else // normal line
		{
			ydrawpos = ypos + ycntdraw;

			if (!(flip&0x02)) yoffset = (ycnt*(wide*16));
			else yoffset = ( (high-ycnt-1)*(wide*16));
			if ((ydrawpos >= 0) && (ydrawpos < nScreenHeight))
			{
				if (ydrawpos < z_min_y) z_min_y = ydrawpos;
				if (ydrawpos > z_max_y) z_max_y = ydrawpos;
				dest = pTempScreen + ydrawpos * nScreenWidth;
				pdest = SpritePrio + ydrawpos * nScreenWidth;
				draw_sprite_line(wide, dest, pdest, NULL, NULL, xzoom, xgrow, yoffset, flip, xpos, prio);
			}
			ycntdraw++;

			if (ydrawpos == nScreenHeight) ycnt = high;
		}

		ycnt++;
	}
	if (z_min_y <= z_max_y) {
		if (z_min_y < s_spr_cur_min_y) s_spr_cur_min_y = z_min_y;
		if (z_max_y > s_spr_cur_max_y) s_spr_cur_max_y = z_max_y;
	}
}

static void pgm_drawsprites()
{
	UINT16 *source		= PGMSprBuf;
	UINT16 *finish		= PGMSprBuf + ((OldCodeMode) ? 0x0a00 : 0x1000)/2;
	UINT16 *zoomtable	= (OldCodeMode) ? &PGMVidReg[0x1000/2] : &PGMZoomRAM[0];
	
	while (source < finish)
	{
		const UINT16 s0 = BURN_ENDIAN_SWAP_INT16(source[0]);
		const UINT16 s1 = BURN_ENDIAN_SWAP_INT16(source[1]);
		const UINT16 s2 = BURN_ENDIAN_SWAP_INT16(source[2]);
		const UINT16 s3 = BURN_ENDIAN_SWAP_INT16(source[3]);
		const UINT16 s4 = BURN_ENDIAN_SWAP_INT16(source[4]);

		if (!OldCodeMode) {
			if ((s4 & 0x7fff) == 0) break;	// verified on hardware
		} else {
			if (s4 == 0) break;				// right?
		}

		INT32 xpos =  s0 & 0x07ff;
		INT32 ypos =  s1 & 0x03ff;
		INT32 xzom = (s0 & 0x7800) >> 11;
		INT32 xgrow= (s0 & 0x8000) >> 15;
		INT32 yzom = (s1 & 0x7800) >> 11;
		INT32 ygrow= (s1 & 0x8000) >> 15;
		INT32 palt = (s2 & 0x1f00) >> 8;
		INT32 flip = (s2 & 0x6000) >> 13;
		INT32 boff =((s2 & 0x007f) << 16) | (s3 & 0xffff);
		INT32 wide = (s4 & 0x7e00) >> 9;
		INT32 prio = (s2 & 0x0080) >> 7;
		INT32 high =  s4 & 0x01ff;

		if ((0 != nPGMSpriteBufferHack) || (OldCodeMode)) {
			if (s2 & 0x8000) boff += 0x800000; // Real hardware does not have this! Useful for some rom hacks.
		}

		if (xgrow) xzom = 0x10-xzom;
		if (ygrow) yzom = 0x10-yzom;

		UINT32 xzoom = (xzom & 0x10) ? 0 : ((BURN_ENDIAN_SWAP_INT16(zoomtable[xzom * 2]) << 16) | BURN_ENDIAN_SWAP_INT16(zoomtable[xzom * 2 + 1]));
		UINT32 yzoom = (yzom & 0x10) ? 0 : ((BURN_ENDIAN_SWAP_INT16(zoomtable[yzom * 2]) << 16) | BURN_ENDIAN_SWAP_INT16(zoomtable[yzom * 2 + 1]));

		if (xpos > 0x3ff) xpos -=0x800;
		if (ypos > 0x1ff) ypos -=0x400;

		if (enable_blending) {
			palt |= pSpriteBlendTable[boff] << 7;
		}

		draw_sprite_new_zoomed(wide, high, xpos, ypos, palt, boff * 2, flip, xzoom, xgrow, yzoom, ygrow, prio);

		source += (OldCodeMode) ? 5 : 8;
	}
}

static void copy_sprite_priority(INT32 prio, INT32 min_y, INT32 max_y)
{
	if (min_y > max_y) return;
	if (min_y < 0) min_y = 0;
	if (max_y >= nScreenHeight) max_y = nScreenHeight - 1;
	INT32 start_px = min_y * nScreenWidth;
	INT32 total_px = (max_y - min_y + 1) * nScreenWidth;
	UINT16 *src = pTempScreen + start_px;
	UINT8 *pri = SpritePrio + start_px;

	if (enable_blending) {
		UINT32 *dest = pTempDraw32 + start_px;
		INT32 blend_levels[16] = { 0x00, 0x1f, 0x2f, 0x3f, 0x4f, 0x5f, 0x6f, 0x7f, 0x8f, 0x9f, 0xaf, 0xbf, 0xcf, 0xdf, 0xef, 0xff };

		for (INT32 i = 0; i < total_px; i++)
		{
			if (pri[i] == prio) {
				if (src[i]&0xf000) {
					dest[i] = alpha_blend(dest[i], RamCurPal[src[i]&0xfff], blend_levels[src[i]/0x1000]);
				} else {
					dest[i] = RamCurPal[src[i]];
				}
			}
		}
	} else {
		UINT16 *dest = pTransDraw + start_px;
#if defined(__PSL1GHT__) && defined(WORDS_BIGENDIAN)
		if ((((uintptr_t)pri) & 7) == 0 && (total_px & 7) == 0) {
			const UINT64 broadcast = ((UINT64)(UINT8)prio) * 0x0101010101010101ULL;
			const UINT64 *pri64 = (const UINT64 *)pri;
			INT32 chunks = total_px >> 3;
			for (INT32 c = 0; c < chunks; c++) {
				UINT64 pw = pri64[c];
				if (pw == broadcast) {
					INT32 base = c << 3;
					if ((((uintptr_t)(dest + base)) & 7) == 0 && (((uintptr_t)(src + base)) & 7) == 0) {
						const UINT64 *s64 = (const UINT64 *)(src + base);
						UINT64 *d64 = (UINT64 *)(dest + base);
						d64[0] = s64[0];
						d64[1] = s64[1];
					} else {
						for (INT32 j = 0; j < 8; j++) dest[base + j] = src[base + j];
					}
					continue;
				}
				UINT64 w = pw ^ broadcast;
				if (((w - 0x0101010101010101ULL) & ~w & 0x8080808080808080ULL) == 0)
					continue;
				INT32 base = c << 3;
				for (INT32 j = 0; j < 8; j++) {
					if (pri[base + j] == prio) dest[base + j] = src[base + j];
				}
			}
		} else
#endif
		{
			for (INT32 i = 0; i < total_px; i++)
			{
				if (pri[i] == prio) {
					dest[i] = src[i];
				}
			}
		}
	}
}

static void draw_text()
{
	UINT16 *vram = (UINT16*)PGMTxtRAM;

	INT32 scrollx = ((OldCodeMode) ? ((INT16)BURN_ENDIAN_SWAP_INT16(PGMVidReg[0x6000 / 2])) : pgm_fg_scrollx) & 0x1ff;
	INT32 scrolly = ((OldCodeMode) ? ((INT16)BURN_ENDIAN_SWAP_INT16(PGMVidReg[0x5000 / 2])) : pgm_fg_scrolly) & 0x0ff;

	INT32 tx0 = (scrollx >> 3) & 0x3f;
	INT32 ty0 = (scrolly >> 3) & 0x1f;
	INT32 sx0 = -(scrollx & 7);
	INT32 sy0 = -(scrolly & 7);

	for (INT32 sy = sy0, ty = ty0; sy < nScreenHeight; sy += 8, ty = (ty + 1) & 0x1f)
	{
		INT32 row_base = ty << 6;
		for (INT32 sx = sx0, tx = tx0; sx < nScreenWidth; sx += 8, tx = (tx + 1) & 0x3f)
		{
			INT32 offs = row_base | tx;
			INT32 code = BURN_ENDIAN_SWAP_INT16(vram[offs * 2]);
			if (texttrans[code] == 0) continue; // transparent

			INT32 attr  = BURN_ENDIAN_SWAP_INT16(vram[offs * 2 + 1]);
			INT32 color = ((attr & 0x3e) >> 1) | 0x80;
			INT32 flipx =  (attr & 0x40);
			INT32 flipy =  (attr & 0x80);

			if (enable_blending)
			{
				UINT8 *gfx = PGMTileROM + (code * 0x40);
				INT32 flip = (flipx ? 0x07 : 0) | (flipy ? 0x38 : 0);
				UINT32 *pal = RamCurPal + color * 0x10;
				UINT32 *dst = pTempDraw32 + (sy * nScreenWidth) + sx;

				for (INT32 y = 0; y < 8; y++, dst += nScreenWidth) {
					if ((sy+y) >= 0 && (sy+y)<nScreenHeight) {
						for (INT32 x = 0; x < 8; x++) {
							INT32 pxl = gfx[((y*8)+x)^flip];

							if (pxl != 0xf) {
								if ((sx+x)>=0 && (sx+x)<nScreenWidth) {
									dst[x] = pal[pxl];
								}
							}
						}
					}
				}
			}
			else
			{
				if (sx < 0 || sy < 0 || sx >= nScreenWidth - 8 || sy >= nScreenHeight - 8)
				{
					if (texttrans[code] & 2) { // opaque
						if (flipy) {
							if (flipx) {
								Render8x8Tile_FlipXY_Clip(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							} else {
								Render8x8Tile_FlipY_Clip(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							}
						} else {
							if (flipx) {
								Render8x8Tile_FlipX_Clip(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							} else {
								Render8x8Tile_Clip(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							}
						}
					} else {
						if (flipy) {
							if (flipx) {
								Render8x8Tile_Mask_FlipXY_Clip(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							} else {
								Render8x8Tile_Mask_FlipY_Clip(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							}
						} else {
							if (flipx) {
								Render8x8Tile_Mask_FlipX_Clip(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							} else {
								Render8x8Tile_Mask_Clip(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							}
						}
					}
				}
				else
				{
					if (texttrans[code] & 2) { // opaque
						if (flipy) {
							if (flipx) {
								Render8x8Tile_FlipXY(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							} else {
								Render8x8Tile_FlipY(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							}
						} else {
							if (flipx) {
								Render8x8Tile_FlipX(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							} else {
								Render8x8Tile(pTransDraw, code, sx, sy, color, 4, 0, PGMTileROM);
							}
						}
					} else {
						if (flipy) {
							if (flipx) {
								Render8x8Tile_Mask_FlipXY(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							} else {
								Render8x8Tile_Mask_FlipY(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							}
						} else {
							if (flipx) {
								Render8x8Tile_Mask_FlipX(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							} else {
								Render8x8Tile_Mask(pTransDraw, code, sx, sy, color, 4, 15, 0, PGMTileROM);
							}
						}
					}
				}
			}
		}
	}
}

static inline INT32 pgm_bg_has_linescroll()
{
	const UINT16 *rs = PGMRowRAM;
	const UINT16 r0 = rs[0];
	for (INT32 i = 1; i < 224; i++) {
		if (rs[i] != r0) return 1;
	}
	return 0;
}

static bool pgm_bg_is_full_opaque(INT32 xscroll, INT32 yscroll)
{
	const UINT16 *vram = (const UINT16 *)PGMBgRAM;
	INT32 tx0 = (xscroll >> 5) & 0x3f;
	INT32 ty0 = (yscroll >> 5) & 0x0f;
	INT32 sx0 = -(xscroll & 0x1f);
	INT32 sy0 = -(yscroll & 0x1f);

	for (INT32 sy = sy0, ty = ty0; sy < nScreenHeight; sy += 32, ty = (ty + 1) & 0x0f) {
		INT32 row_base = ty << 6;
		for (INT32 sx = sx0, tx = tx0; sx < nScreenWidth; sx += 32, tx = (tx + 1) & 0x3f) {
			INT32 code = BURN_ENDIAN_SWAP_INT16(vram[(row_base | tx) * 2]);
			if (code >= nTileMask || !(tiletrans[code] & 2))
				return false;
		}
	}
	return true;
}

static void draw_background(INT32 has_linescroll)
{
	UINT16 *vram = (UINT16*)PGMBgRAM;

	UINT16 *rowscroll = PGMRowRAM;
	INT32 yscroll = ((OldCodeMode) ? ((INT16)BURN_ENDIAN_SWAP_INT16(PGMVidReg[0x2000 / 2])) : pgm_bg_scrolly);
	INT32 xscroll = ((OldCodeMode) ? ((INT16)BURN_ENDIAN_SWAP_INT16(PGMVidReg[0x3000 / 2])) : pgm_bg_scrollx);

	// check to see if we need to do line scroll
	INT32 t = (has_linescroll >= 0) ? has_linescroll : pgm_bg_has_linescroll();

	// no line scroll (fast): iterate only visible 15x8 tile window
	if (t == 0)
	{
		yscroll &= 0x1ff;
		xscroll &= 0x7ff;

		INT32 tx0 = (xscroll >> 5) & 0x3f;
		INT32 ty0 = (yscroll >> 5) & 0x0f;
		INT32 sx0 = -(xscroll & 0x1f);
		INT32 sy0 = -(yscroll & 0x1f);

		for (INT32 sy = sy0, ty = ty0; sy < nScreenHeight; sy += 32, ty = (ty + 1) & 0x0f)
		{
			INT32 row_base = ty << 6;
			for (INT32 sx = sx0, tx = tx0; sx < nScreenWidth; sx += 32, tx = (tx + 1) & 0x3f)
			{
				INT32 offs = row_base | tx;
				INT32 code = BURN_ENDIAN_SWAP_INT16(vram[offs * 2]);
				if (code >= nTileMask) continue;
				if (tiletrans[code] == 0) continue; // transparent
				INT32 attr  = BURN_ENDIAN_SWAP_INT16(vram[offs * 2 + 1]);
				INT32 color = ((attr & 0x3e) >> 1) | 0x20;
				INT32 flipy = attr & 0x80;
				INT32 flipx = attr & 0x40;
				INT32 renderCode = code;
				UINT8 *renderGfx = PGMTileROMExp;
#ifdef __PS3__
				renderCode = 0;
				renderGfx = pgm_bg_tile(code);
#endif

				if (enable_blending)
				{
					UINT8 *gfx =
#ifdef __PS3__
						renderGfx;
#else
						PGMTileROMExp + (code * 0x400);
#endif
					INT32 flip = (flipx ? 0x1f : 0) | (flipy ? 0x3e0 : 0);
					UINT32 *pal = RamCurPal + color * 0x20;
					UINT32 *dst = pTempDraw32 + (sy * nScreenWidth) + sx;

					for (INT32 y = 0; y < 32; y++, dst += nScreenWidth) {
						if ((sy+y) >= 0 && (sy+y)<nScreenHeight) {
							for (INT32 x = 0; x < 32; x++) {
								INT32 pxl = gfx[((y*32)+x)^flip];

								if (pxl != 0x1f) {
									if ((sx+x)>=0 && (sx+x)<nScreenWidth) {
										dst[x] = pal[pxl];
									}
								}
							}
						}
					}
				}
				else
				{
					if (sx < 0 || sy < 0 || sx >= nScreenWidth - 32 || sy >= nScreenHeight - 32)
					{
						if (tiletrans[code] & 2) { // opaque
							if (flipy) {
								if (flipx) {
									Render32x32Tile_FlipXY_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								} else {
									Render32x32Tile_FlipY_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								}
							} else {
								if (flipx) {
									Render32x32Tile_FlipX_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								} else {
									Render32x32Tile_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								}
							}
						} else {
							if (flipy) {
								if (flipx) {
									Render32x32Tile_Mask_FlipXY_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								} else {
									Render32x32Tile_Mask_FlipY_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								}
							} else {
								if (flipx) {
									Render32x32Tile_Mask_FlipX_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								} else {
									Render32x32Tile_Mask_Clip(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								}
							}
						}
					}
					else
					{
						if (tiletrans[code] & 2) { // opaque
							if (flipy) {
								if (flipx) {
									Render32x32Tile_FlipXY(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								} else {
									Render32x32Tile_FlipY(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								}
							} else {
								if (flipx) {
									Render32x32Tile_FlipX(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								} else {
									Render32x32Tile(pTransDraw, renderCode, sx, sy, color, 5, 0, renderGfx);
								}
							}
						} else {
							if (flipy) {
								if (flipx) {
									Render32x32Tile_Mask_FlipXY(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								} else {
									Render32x32Tile_Mask_FlipY(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								}
							} else {
								if (flipx) {
									Render32x32Tile_Mask_FlipX(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								} else {
									Render32x32Tile_Mask(pTransDraw, renderCode, sx, sy, color, 5, 0x1f, 0, renderGfx);
								}
							}
						}
					}
				}
			}
		}

		return;
	}

	// do line scroll (slow)
	for (INT32 y = 0; y < 224; y++)
	{
		INT32 scrollx = (xscroll + BURN_ENDIAN_SWAP_INT16(rowscroll[y])) & 0x7ff;
		INT32 scrolly = (yscroll + y) & 0x7ff;

		for (INT32 x = 0; x < 480; x+=32)
		{
			INT32 sx = x - (scrollx & 0x1f);
			if (sx >= nScreenWidth) break;

			INT32 offs = ((scrolly & 0x1e0) << 2) | (((scrollx + x) & 0x7e0) >> 4);

			INT32 code  = BURN_ENDIAN_SWAP_INT16(vram[offs]);
			if (code >= nTileMask) continue;
			if (tiletrans[code] == 0) continue;

			INT32 attr  = BURN_ENDIAN_SWAP_INT16(vram[offs + 1]);
			INT32 color = ((attr & 0x3e) << 4) | 0x400;
			INT32 flipx = ((attr & 0x40) >> 6) * 0x1f;
			INT32 flipy = ((attr & 0x80) >> 7) * 0x1f;

			UINT8 *src =
#ifdef __PS3__
				pgm_bg_tile(code) + (((scrolly ^ flipy) & 0x1f) << 5);
#else
				PGMTileROMExp + (code * 1024) + (((scrolly ^ flipy) & 0x1f) << 5);
#endif

			if (enable_blending)
			{
				UINT32 *dst = pTempDraw32 + (y * nScreenWidth);
				UINT32 *pal = RamCurPal + color;
	
				if (sx >= 0 && sx <= 415) {
					for (INT32 xx = 0; xx < 32; xx++, sx++) {
						INT32 pxl = src[xx^flipx];
		
						if (pxl != 0x1f) {
							dst[sx] = pal[pxl];
						}
					}
				} else {
					for (INT32 xx = 0; xx < 32; xx++, sx++) {
						if (sx < 0) continue;
						if (sx >= nScreenWidth) break;
		
						INT32 pxl = src[xx^flipx];
		
						if (pxl != 0x1f) {
							dst[sx] = pal[pxl];
						}
					}
				}
			} else {
				UINT16 *dst = pTransDraw + (y * nScreenWidth);

				if (sx >= 0 && sx <= 415) {
					UINT16 *d = dst + sx;
					if (tiletrans[code] & 2) { // fully opaque tile: branchless copy
						if (!flipx) {
							for (INT32 xx = 0; xx < 32; xx += 4) {
								d[xx + 0] = src[xx + 0] | color;
								d[xx + 1] = src[xx + 1] | color;
								d[xx + 2] = src[xx + 2] | color;
								d[xx + 3] = src[xx + 3] | color;
							}
						} else {
							for (INT32 xx = 0; xx < 32; xx += 4) {
								d[xx + 0] = src[31 - (xx + 0)] | color;
								d[xx + 1] = src[31 - (xx + 1)] | color;
								d[xx + 2] = src[31 - (xx + 2)] | color;
								d[xx + 3] = src[31 - (xx + 3)] | color;
							}
						}
					} else if (!flipx) {
						for (INT32 xx = 0; xx < 32; xx++) {
							UINT8 pxl = src[xx];
							if (pxl != 0x1f) d[xx] = pxl | color;
						}
					} else {
						for (INT32 xx = 0; xx < 32; xx++) {
							UINT8 pxl = src[31 - xx];
							if (pxl != 0x1f) d[xx] = pxl | color;
						}
					}
				} else {
					for (INT32 xx = 0; xx < 32; xx++, sx++) {
						if (sx < 0) continue;
						if (sx >= nScreenWidth) break;
		
						INT32 pxl = src[xx^flipx];
		
						if (pxl != 0x1f) {
							dst[sx] = pxl | color;
						}
					}
				}
			}
		}
	}
}

static void pgmBlendCopy()
{
	pBurnDrvPalette = RamCurPal;

	UINT32 *bmp = pTempDraw32;

	for (INT32 i = 0; i < nScreenWidth * nScreenHeight; i++) {
		PutPix(pBurnDraw + (i * nBurnBpp), BurnHighCol(bmp[i]>>16, (bmp[i]>>8)&0xff, bmp[i]&0xff, 0));
	}
}

INT32 pgmDraw()
{
	if (pTempDraw == NULL) {
		PS3_PGM_MEM_LABEL("PGMTempDraw");
		pTempDraw = (UINT16*)BurnMalloc(0x400 * 0x200 * sizeof(INT16));
		PS3_PGM_MEM_LABEL("PGMSpritePrio");
		SpritePrio = (UINT8*)BurnMalloc(nScreenWidth * nScreenHeight);
		PS3_PGM_MEM_LABEL("PGMTempScreen");
		pTempScreen = (UINT16*)BurnMalloc(nScreenWidth * nScreenHeight * sizeof(INT16));
		if (pTempDraw == NULL || SpritePrio == NULL || pTempScreen == NULL) {
			bprintf(PRINT_ERROR, _T("[FBNeo] PGM lazy draw-buffer allocation failed: draw=%p prio=%p screen=%p\n"), (void*)pTempDraw, (void*)SpritePrio, (void*)pTempScreen);
			return 1;
		}
		memset(pTempScreen, 0, nScreenWidth * nScreenHeight * sizeof(UINT16));
		memset(SpritePrio, 0xff, nScreenWidth * nScreenHeight);
		s_spr_prev_min_y = 0;
		s_spr_prev_max_y = -1;
#ifdef __PS3__
		bprintf(PRINT_IMPORTANT, _T("[FBNeo] PGM lazy draw buffers ready: draw=%p prio=%p screen=%p\n"), pTempDraw, SpritePrio, pTempScreen);
#endif
	}
	if (enable_blending) nPgmPalRecalc = 1; // force recalc.

	if (nPgmPalRecalc) {
		for (INT32 i = 0; i < 0x1200 / 2; i++) {
			RamCurPal[i] = CalcCol(BURN_ENDIAN_SWAP_INT16(PGMPalRAM[i]));
		}
		nPgmPalRecalc = 0;
	}
	
	INT32 nTemp = (OldCodeMode) ? 0x1200 : 0x2000;

	{
		// black / magenta
		RamCurPal[(nTemp+0)/2]	= (nBurnLayer & 1) ? RamCurPal[0x3ff] : BurnHighCol(0xff, 0, 0xff, 0);
		RamCurPal[(nTemp+2)/2]	= BurnHighCol(0xff,0x00,0xff,0);
	}

	INT32 bg_linescroll = -1;
	bool bg_full_opaque = false;
#ifndef DRAW_SPRITE_NUMBER
	if (!enable_blending && !OldCodeMode && (nBurnLayer & 1)) {
		bg_linescroll = pgm_bg_has_linescroll();
		if (bg_linescroll == 0) {
			bg_full_opaque = pgm_bg_is_full_opaque(pgm_bg_scrollx & 0x7ff, pgm_bg_scrolly & 0x1ff);
		}
	}
#endif

	// Fill in background color (0x2000/2) unless BG guarantees 100% opaque coverage,
	// and clear only the previous frame's dirty sprite rows in SpritePrio.
	{
		nTemp = (OldCodeMode) ? 0x0900 : 0x1000;
		INT32 total_px = nScreenWidth * nScreenHeight;
		if (enable_blending) {
			UINT32 fill32 = RamCurPal[nTemp];
			for (INT32 i = 0; i < total_px; i++) pTempDraw32[i] = fill32;
		}
		if (!bg_full_opaque) {
#if defined(__PSL1GHT__) && defined(WORDS_BIGENDIAN)
			if ((((uintptr_t)pTransDraw) & 7) == 0 && (total_px & 3) == 0) {
				UINT64 fill64 = (UINT64)(UINT16)nTemp;
				fill64 |= (fill64 << 16);
				fill64 |= (fill64 << 32);
				UINT64 *td64 = (UINT64 *)pTransDraw;
				INT32 q = total_px >> 2;
				for (INT32 i = 0; i < q; i++) td64[i] = fill64;
			} else
#endif
			{
				for (INT32 i = 0; i < total_px; i++) pTransDraw[i] = nTemp;
			}
		}
		if (s_spr_prev_min_y <= s_spr_prev_max_y) {
			INT32 y0 = s_spr_prev_min_y < 0 ? 0 : s_spr_prev_min_y;
			INT32 y1 = s_spr_prev_max_y >= nScreenHeight ? (nScreenHeight - 1) : s_spr_prev_max_y;
			if (y0 <= y1) {
				memset(SpritePrio + y0 * nScreenWidth, 0xff, (size_t)(y1 - y0 + 1) * (size_t)nScreenWidth);
			}
		}
	}

	s_spr_cur_min_y = nScreenHeight;
	s_spr_cur_max_y = -1;

#if defined(__PSL1GHT__) && PS3_KOV2_PROFILE
	UINT64 tb_draw0 = 0, tb_draw1 = 0, tb_draw2 = 0;
	if (g_kov2_prof_active) { __asm__ __volatile__("mftb %0" : "=r"(tb_draw0)); }
#endif
	pgm_drawsprites();
	s_spr_prev_min_y = s_spr_cur_min_y;
	s_spr_prev_max_y = s_spr_cur_max_y;
#if defined(__PSL1GHT__) && PS3_KOV2_PROFILE
	if (g_kov2_prof_active) { __asm__ __volatile__("mftb %0" : "=r"(tb_draw1)); g_kov2_prof_spr_tb += (tb_draw1 - tb_draw0); }
#endif

	if ((nSpriteEnable & 1) && !bg_full_opaque) copy_sprite_priority(1, s_spr_cur_min_y, s_spr_cur_max_y);

#ifdef DRAW_SPRITE_NUMBER
	pgm_drawsprites_fonts(1);
#endif

//	if ((pgm_video_control & 0x1000) == 0 && (nBurnLayer & 1)) draw_background();
	if (nBurnLayer & 1) {
		draw_background(bg_linescroll);
#if 0
		if (!OldCodeMode) {
			if ((pgm_video_control & 0x1000) == 0)
				draw_background(bg_linescroll);
		} else {draw_background(bg_linescroll);}
#endif
	}

//	if ((pgm_video_control & 0x2000) == 0 && (nSpriteEnable & 2)) copy_sprite_priority(0);
	if (nBurnLayer & 2) {
		if (!OldCodeMode) {
			if ((pgm_video_control & 0x2000) == 0)
				copy_sprite_priority(0, s_spr_cur_min_y, s_spr_cur_max_y);
		} else {copy_sprite_priority(0, s_spr_cur_min_y, s_spr_cur_max_y);}
	}

#ifdef DRAW_SPRITE_NUMBER
	pgm_drawsprites_fonts(0);
#endif

//	if ((pgm_video_control & 0x0800) == 0 && (nBurnLayer & 2)) draw_text();
	if (nBurnLayer & 2) {
		if (!OldCodeMode) {
			if ((pgm_video_control & 0x0800) == 0)
				draw_text();
		} else {draw_text();}
	}
#if defined(__PSL1GHT__) && PS3_KOV2_PROFILE
	if (g_kov2_prof_active) { __asm__ __volatile__("mftb %0" : "=r"(tb_draw2)); g_kov2_prof_bg_tb += (tb_draw2 - tb_draw1); }
#endif

	if (enable_blending) {
		pgmBlendCopy();
	} else {
#if defined(__PSL1GHT__) && defined(WORDS_BIGENDIAN)
		INT32 total_px = nScreenWidth * nScreenHeight;
		if (pBurnDraw != NULL && nBurnBpp == 2 && nBurnPitch == nScreenWidth * 2 &&
			(((uintptr_t)pBurnDraw) & 7) == 0 && (total_px & 3) == 0) {
			const UINT16 *src = pTransDraw;
			UINT64 *dst64 = (UINT64 *)pBurnDraw;
			const UINT32 *pal = RamCurPal;
			for (INT32 i = 0; i < total_px; i += 4) {
				UINT64 p0 = (UINT16)pal[src[i + 0]];
				UINT64 p1 = (UINT16)pal[src[i + 1]];
				UINT64 p2 = (UINT16)pal[src[i + 2]];
				UINT64 p3 = (UINT16)pal[src[i + 3]];
				dst64[i >> 2] = (p0 << 48) | (p1 << 32) | (p2 << 16) | p3;
			}
		} else
#endif
		{
			BurnTransferCopy(RamCurPal);
		}
	}
#if defined(__PSL1GHT__) && PS3_KOV2_PROFILE
	if (g_kov2_prof_active) { UINT64 tb_draw3; __asm__ __volatile__("mftb %0" : "=r"(tb_draw3)); g_kov2_prof_conv_tb += (tb_draw3 - tb_draw2); }
#endif

	return 0;
}

static void pgmBlendInit()
{
	enable_blending = 0;

	TCHAR filename[MAX_PATH];

	_stprintf(filename, _T("%s%s.bld"), szAppBlendPath, BurnDrvGetText(DRV_NAME));
	
	FILE *fa = _tfopen(filename, _T("rt"));

	if (fa == NULL) {
		bprintf (0, _T("can't find: %s\n"), filename);
		_stprintf(filename, _T("%s%s.bld"), szAppBlendPath, BurnDrvGetText(DRV_PARENT));

		fa = _tfopen(filename, _T("rt"));

		if (fa == NULL) {
			bprintf (0, _T("can't find: %s\n"), filename);
			return;
		}
	}

	if (pSpriteBlendTable == NULL) {
		pSpriteBlendTable = (UINT8*)BurnMalloc(0x800000);
		if (pSpriteBlendTable == NULL) {
		bprintf (0, _T("can't allocate blend table\n"));
			return;
		}
	}

	bprintf (PRINT_IMPORTANT, _T("Using sprite blending (.bld) table!\n"));

	char szLine[64];

	while (1)
	{
		if (fgets (szLine, 64, fa) == NULL) break;

		if (strncmp ("Game", szLine, 4) == 0) continue; 	// don't care
		if (strncmp ("Name", szLine, 4) == 0) continue; 	// don't care
		if (szLine[0] == ';') continue;				// comment (also don't care)

		INT32 single_entry = -1;
		UINT32 type,min,max,k;

		for (k = 0; k < strlen(szLine); k++) {
			if (szLine[k] == '-') { single_entry = k+1; break; }
		}

		if (single_entry < 0) {
			sscanf(szLine,"%x %x",&max,&type);
			min = max;
		} else {
			sscanf(szLine,"%x",&min);
			sscanf(szLine+single_entry,"%x %x",&max,&type);
		}

		for (k = min; k <= max && k < 0x800000; k++) {
			pSpriteBlendTable[k] = type&0xf;
		}
	}

	fclose (fa);

	enable_blending = 1;
}

void pgmInitDraw() // preprocess some things...
{
	GenericTilesInit();
#ifdef __PS3__
	PS3_PGM_MEM_LABEL("PGMBgTileCache");
	pgmBgTileCache = (UINT8*)BurnMalloc(PGM_BG_CACHE_TILES * 0x400);
	for (INT32 i = 0; i < PGM_BG_CACHE_TILES; i++) pgmBgTileTag[i] = -1;
#endif

	pTempDraw32 = NULL;
	pTempDraw = NULL;
	SpritePrio = NULL;
	pTempScreen = NULL;
	s_spr_prev_min_y = 0;
	s_spr_prev_max_y = -1;
	s_spr_cur_min_y  = 0;
	s_spr_cur_max_y  = -1;

	if (bBurnUseBlend) pgmBlendInit();
	if (enable_blending) {
		pTempDraw32 = (UINT32*)BurnMalloc(0x448 * 0x224 * 4);
		if (pTempDraw32 == NULL) enable_blending = 0;
	}
#ifdef __PS3__
	bprintf(PRINT_IMPORTANT, _T("[FBNeo] PGM draw buffers: blend=%d draw32=%p draw=%p prio=%p screen=%p\n"), enable_blending, pTempDraw32, pTempDraw, SpritePrio, pTempScreen);
#endif

	// Find transparent tiles so we can skip them
	{
		nTileMask = ((nPGMTileROMLen / 5) * 8) / 0x400; // also used to set max. tile

		// background tiles
		tiletrans = (UINT8*)BurnMalloc(nTileMask);
		memset (tiletrans, 0, nTileMask);
	
		for (INT32 i = 0; i < nTileMask; i++)
		{
			UINT8 *tile =
#ifdef __PS3__
				pgm_bg_tile(i);
#else
				PGMTileROMExp + (i << 10);
#endif
			INT32 has_trans = 0;
			for (INT32 j = 0; j < 0x400; j++)
			{
				if (tile[j] != 0x1f) {
					tiletrans[i] = 1;
				} else {
					has_trans = 1;
				}
			}
			if (!has_trans) tiletrans[i] |= 2;
		}

		// character tiles
		texttrans = (UINT8*)BurnMalloc(0x10000);
		memset (texttrans, 0, 0x10000);

		for (INT32 i = 0; i < 0x400000; i += 0x40)
		{
			INT32 has_trans = 0;
			for (INT32 j = 0; j < 0x40; j++)
			{
				if (PGMTileROM[i+j] != 0xf) {
					texttrans[i/0x40] = 1;
				} else {
					has_trans = 1;
				}
			}
			if (!has_trans) texttrans[i/0x40] |= 2;
		}
	}

	// set up table to count bits in sprite mask data
	// gives a good speedup in sprite drawing. ^^
	{
		memset (sprmsktab, 0, 0x100);
		for (INT32 i = 0; i < 0x100; i++) {
			for (INT32 j = 0; j < 8; j++) {
				if (i & (1 << j)) {
					sprmsktab[i]++;
				}
			}
		}
	}
}

void pgmExitDraw()
{
	nTileMask = 0;

	BurnFree (pTempDraw32);
	BurnFree (pTempDraw);
	BurnFree (tiletrans);
	BurnFree (texttrans);
	BurnFree (pTempScreen);
	BurnFree (SpritePrio);
#ifdef __PS3__
	BurnFree (pgmBgTileCache);
#endif

	if (pSpriteBlendTable) {
		BurnFree(pSpriteBlendTable);
	}

	enable_blending = 0;
	s_spr_prev_min_y = 0;
	s_spr_prev_max_y = -1;
	s_spr_cur_min_y  = 0;
	s_spr_cur_max_y  = -1;

	GenericTilesExit();
}
