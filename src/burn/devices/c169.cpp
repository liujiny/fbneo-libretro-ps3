// Based on MAME sources by Phil Stroffolino

#include "tiles_generic.h"
#include "c169.h"

static UINT32 size;
static INT32 color;
static INT32 priority;

static INT32 left;
static INT32 top;
static INT32 incxx;
static INT32 incxy;
static INT32 incyx;
static INT32 incyy;

static INT32 startx=0;
static INT32 starty=0;

static INT32 clip_min_y;
static INT32 clip_max_y;
static INT32 clip_min_x;
static INT32 clip_max_x;

static INT32 global_priority = 0;

static UINT8 *roz_ram;
static UINT8 *roz_ctrl;
static UINT16 *roz_bitmap;
static INT32 roz_tiled_mode = 0;
static UINT8 *roz_gfx_rom = NULL;
static UINT32 roz_gfx_tiles = 0;
static UINT8 *roz_mask_rom = NULL;
static UINT32 roz_mask_tiles = 0;
static UINT32 roz_mask_nz_bits[2048];
static void (*roz_tile_cb)(INT32 *tile, INT32 *mask_tile, INT32 which) = NULL;
static const UINT8 *roz_nb2_bank = NULL;
static INT32 roz_nb2_bank_mode = 0; // 0 = callback, 1 = machbrkr/outfxiesja, 2 = outfxies

void c169_roz_init(UINT8 *ram, UINT8 *control, UINT16 *bitmap)
{
	roz_ram = ram;
	roz_ctrl = control;
	roz_bitmap = bitmap;
	roz_tiled_mode = 0;
	roz_gfx_rom = NULL;
	roz_gfx_tiles = 0;
	roz_mask_rom = NULL;
	roz_mask_tiles = 0;
	roz_tile_cb = NULL;
	roz_nb2_bank = NULL;
	roz_nb2_bank_mode = 0;
}

void c169_roz_set_nb2_bank(const UINT8 *roz_bank, INT32 mode)
{
	roz_nb2_bank = roz_bank;
	roz_nb2_bank_mode = mode;
}

void c169_roz_init_tiled(UINT8 *ram, UINT8 *control,
	UINT8 *gfx_rom, UINT32 gfx_size,
	UINT8 *mask_rom, UINT32 mask_size,
	void (*tile_cb)(INT32 *tile, INT32 *mask_tile, INT32 which))
{
	roz_ram = ram;
	roz_ctrl = control;
	roz_bitmap = NULL;
	roz_tiled_mode = 1;
	roz_gfx_rom = gfx_rom;
	roz_gfx_tiles = gfx_size >> 8;
	roz_mask_rom = mask_rom;
	roz_mask_tiles = mask_size >> 5;
	roz_tile_cb = tile_cb;
	roz_nb2_bank = NULL;
	roz_nb2_bank_mode = 0;

	memset(roz_mask_nz_bits, 0, sizeof(roz_mask_nz_bits));
	if (mask_rom && roz_mask_tiles)
	{
		UINT32 n = roz_mask_tiles;
		if (n > 65536u) n = 65536u;
		for (UINT32 t = 0; t < n; t++)
		{
			const UINT32 *p = (const UINT32 *)(mask_rom + (t << 5));
			if (p[0] | p[1] | p[2] | p[3] | p[4] | p[5] | p[6] | p[7])
				roz_mask_nz_bits[t >> 5] |= (1u << (t & 31));
		}
	}
}

static void c169_roz_unpack_params(const UINT16 *source)
{
	const INT32 xoffset = 36, yoffset = 3;

	UINT16 temp = BURN_ENDIAN_SWAP_INT16(source[1]);
	size = 512 << ((temp & 0x0300) >> 8);
	color = (temp & 0x000f) * 256;
	priority = (temp & 0x00f0) >> 4;

	temp = BURN_ENDIAN_SWAP_INT16(source[2]);
	left = (temp & 0x7000) >> 3;
	if (temp & 0x8000) temp |= 0xf000; else temp &= 0x0fff; // sign extend
	incxx = (INT16)temp;

	temp = BURN_ENDIAN_SWAP_INT16(source[3]);
	top = (temp&0x7000)>>3;
	if (temp & 0x8000) temp |= 0xf000; else temp &= 0x0fff; // sign extend
	incxy = (INT16)temp;

	temp = BURN_ENDIAN_SWAP_INT16(source[4]);
	if (temp & 0x8000) temp |= 0xf000; else temp &= 0x0fff; // sign extend
	incyx = (INT16)temp;

	temp = BURN_ENDIAN_SWAP_INT16(source[5]);
	if (temp & 0x8000) temp |= 0xf000; else temp &= 0x0fff; // sign extend
	incyy = (INT16)temp;

	startx = (INT16)BURN_ENDIAN_SWAP_INT16(source[6]);
	starty = (INT16)BURN_ENDIAN_SWAP_INT16(source[7]);
	startx <<= 4;
	starty <<= 4;

	startx += xoffset * incxx + yoffset * incyx;
	starty += xoffset * incxy + yoffset * incyy;

	startx <<= 8;
	starty <<= 8;
	incxx <<= 8;
	incxy <<= 8;
	incyx <<= 8;
	incyy <<= 8;
}

static void c169_roz_draw_helper(const UINT8 *bank_override)
{
	UINT32 size_mask = size - 1;
	UINT32 hstartx = startx + clip_min_x * incxx + clip_min_y * incyx;
	UINT32 hstarty = starty + clip_min_x * incxy + clip_min_y * incyy;
	INT32 sx = clip_min_x;
	INT32 sy = clip_min_y;

	if (roz_tiled_mode)
	{
		const UINT16 *ram16 = (const UINT16*)roz_ram;
		const UINT32 color_base = 0x1800 + color;
		const INT32 bmode = roz_nb2_bank_mode;
		const UINT8 *bank_ptr = bank_override ? bank_override : roz_nb2_bank;
		UINT32 bank_lut[8];
		if (bmode && bank_ptr)
		{
			for (INT32 b = 0; b < 8; b++)
				bank_lut[b] = ((UINT32)bank_ptr[b ^ 1]) << 11;
		}
		else
		{
			for (INT32 b = 0; b < 8; b++)
				bank_lut[b] = (UINT32)b << 11;
		}

		/* Fast path for non-rotated ROZ (zoomed text, scanline ground): ypos is constant per scanline */
		if (incxy == 0)
		{
			while (sy <= clip_max_y)
			{
				INT32 x = sx;
				UINT32 cx = hstartx;
				UINT32 ypos = (((hstarty >> 16) & size_mask) + top) & 0xfff;
				UINT32 py = ypos & 15;
				INT32 ofst_y = (ypos & 0xff0) << 3;
				UINT32 py_gfx_off = py << 4;
				UINT32 py_msk_off = py << 1;
				UINT16 *dest = pTransDraw + (sy * nScreenWidth) + sx;

				while (x <= clip_max_x)
				{
					UINT32 xpos = (((cx >> 16) & size_mask) + left) & 0xfff;
					UINT32 tile_x = xpos >> 4;
					INT32 ofst = ((xpos & 0x800) << 4) | ofst_y | (tile_x & 0x7f);
					INT32 raw = BURN_ENDIAN_SWAP_INT16(ram16[ofst]) & 0x3fff;
					INT32 code, code_mask;

					if (bmode == 1)
					{
						code = code_mask = (raw & 0x7ff) | (INT32)bank_lut[(raw >> 11) & 7];
					}
					else if (bmode == 2)
					{
						code_mask = (raw & 0x7ff) | (INT32)bank_lut[(raw >> 11) & 7];
						code = (code_mask & 0x7ffaf) | ((code_mask & 0x40) >> 2) | ((code_mask & 0x10) << 2);
					}
					else
					{
						code = code_mask = raw;
						if (roz_tile_cb)
							roz_tile_cb(&code, &code_mask, 0);
					}

					UINT16 row_mask16 = 0;
					const UINT8 *row_gfx = NULL;
					if ((UINT32)code < roz_gfx_tiles && (UINT32)code_mask < roz_mask_tiles &&
						((UINT32)code_mask >= 65536u || (roz_mask_nz_bits[(UINT32)code_mask >> 5] & (1u << ((UINT32)code_mask & 31)))))
					{
						const UINT8 *m = roz_mask_rom + ((UINT32)code_mask << 5) + py_msk_off;
						row_mask16 = (UINT16)(((UINT16)m[0] << 8) | m[1]);
						if (row_mask16)
							row_gfx = roz_gfx_rom + ((UINT32)code << 8) + py_gfx_off;
					}

					if (!row_mask16)
					{
						do {
							cx += incxx;
							x++;
							dest++;
						} while (x <= clip_max_x && (((((cx >> 16) & size_mask) + left) & 0xfff) >> 4) == tile_x);
					}
					else if (row_mask16 == 0xffff)
					{
						do {
							*dest = (UINT16)(row_gfx[xpos & 15] + color_base);
							cx += incxx;
							x++;
							dest++;
							xpos = (((cx >> 16) & size_mask) + left) & 0xfff;
						} while (x <= clip_max_x && (xpos >> 4) == tile_x);
					}
					else
					{
						do {
							UINT32 px = xpos & 15;
							if (row_mask16 & (0x8000u >> px))
								*dest = (UINT16)(row_gfx[px] + color_base);
							cx += incxx;
							x++;
							dest++;
							xpos = (((cx >> 16) & size_mask) + left) & 0xfff;
						} while (x <= clip_max_x && (xpos >> 4) == tile_x);
					}
				}
				hstartx += incyx;
				hstarty += incyy;
				sy++;
			}
			return;
		}

		INT32 last_ofst = -1;
		const UINT8 *tile_gfx = NULL;
		const UINT8 *tile_msk = NULL;

		while (sy <= clip_max_y)
		{
			INT32 x = sx;
			UINT32 cx = hstartx;
			UINT32 cy = hstarty;
			UINT16 *dest = pTransDraw + (sy * nScreenWidth) + sx;
			while (x <= clip_max_x)
			{
				UINT32 xpos = (((cx >> 16) & size_mask) + left) & 0xfff;
				UINT32 ypos = (((cy >> 16) & size_mask) + top) & 0xfff;
				INT32 ofst = ((xpos & 0x800) << 4) | ((ypos & 0xff0) << 3) | ((xpos >> 4) & 0x7f);
				if (ofst != last_ofst)
				{
					INT32 raw = BURN_ENDIAN_SWAP_INT16(ram16[ofst]) & 0x3fff;
					INT32 code, code_mask;
					if (bmode == 1)
					{
						code = code_mask = (raw & 0x7ff) | (INT32)bank_lut[(raw >> 11) & 7];
					}
					else if (bmode == 2)
					{
						code_mask = (raw & 0x7ff) | (INT32)bank_lut[(raw >> 11) & 7];
						code = (code_mask & 0x7ffaf) | ((code_mask & 0x40) >> 2) | ((code_mask & 0x10) << 2);
					}
					else
					{
						code = code_mask = raw;
						if (roz_tile_cb)
							roz_tile_cb(&code, &code_mask, 0);
					}

					if ((UINT32)code < roz_gfx_tiles && (UINT32)code_mask < roz_mask_tiles &&
						((UINT32)code_mask >= 65536u || (roz_mask_nz_bits[(UINT32)code_mask >> 5] & (1u << ((UINT32)code_mask & 31)))))
					{
						tile_gfx = roz_gfx_rom + ((UINT32)code << 8);
						tile_msk = roz_mask_rom + ((UINT32)code_mask << 5);
					}
					else
					{
						tile_gfx = NULL;
						tile_msk = NULL;
					}
					last_ofst = ofst;
				}
				if (tile_msk)
				{
					UINT32 px = xpos & 15;
					UINT32 py = ypos & 15;
					if (tile_msk[(py << 1) + (px >> 3)] & (0x80 >> (px & 7)))
					{
						*dest = (UINT16)(tile_gfx[(py << 4) + px] + color_base);
					}
				}
				cx += incxx;
				cy += incxy;
				x++;
				dest++;
			}
			hstartx += incyx;
			hstarty += incyy;
			sy++;
		}
		return;
	}

	UINT16 *srcbitmap = roz_bitmap;
	while (sy <= clip_max_y)
	{
		INT32 x = sx;
		UINT32 cx = hstartx;
		UINT32 cy = hstarty;
		UINT16 *dest = pTransDraw + (sy * nScreenWidth) + sx;
		UINT8 *prio = pPrioDraw + (sy * nScreenWidth) + sx;
		while (x <= clip_max_x)
		{
			UINT32 xpos = (((cx >> 16) & size_mask) + left) & 0xfff;
			UINT32 ypos = (((cy >> 16) & size_mask) + top) & 0xfff;
			INT32 pxl = BURN_ENDIAN_SWAP_INT16(srcbitmap[(ypos * 0x1000) + xpos]);
			if ((pxl & 0x8000) == 0) {
				*dest = pxl + color;
				*prio = global_priority;
			}
			cx += incxx;
			cy += incxy;
			x++;
			dest++;
			prio++;
		}
		hstartx += incyx;
		hstarty += incyy;
		sy++;
	}
}

static void c169_roz_draw_scanline(INT32 line, INT32 pri, const UINT8 *bank_override)
{
	if (line >= clip_min_y && line <= clip_max_y) // namco's clipping is 1 less for max_*
	{
		INT32 row = line >> 3;
		INT32 offs = (row << 8) + ((line & 7) << 4) + 0xe080;
		const UINT16 *source = (const UINT16*)(roz_ram + offs);
		UINT16 attrs = BURN_ENDIAN_SWAP_INT16(source[1]);

		if ((attrs & 0x8000) == 0 && ((attrs & 0x00f0) >> 4) == pri)
		{
			INT32 saved_min_y = clip_min_y;
			INT32 saved_max_y = clip_max_y;
			clip_min_y = line;
			clip_max_y = line;
			c169_roz_unpack_params(source);
			c169_roz_draw_helper(bank_override);
			clip_min_y = saved_min_y;
			clip_max_y = saved_max_y;
		}
	}
}

UINT16 c169_roz_get_line_pri_mask(INT32 line)
{
	return c169_roz_get_band_pri_mask(line, line, NULL);
}

UINT16 c169_roz_get_band_pri_mask(INT32 y0, INT32 y1, const UINT8 *ctrl_override)
{
	const UINT16 *source = (const UINT16*)(ctrl_override ? ctrl_override : roz_ctrl);
	INT32 mode = BURN_ENDIAN_SWAP_INT16(source[0]);
	UINT16 mask = 0;

	for (INT32 which = 1; which >= 0; which--)
	{
		UINT16 attrs = BURN_ENDIAN_SWAP_INT16(source[1 + (which * 8)]);
		if ((attrs & 0x8000) == 0)
		{
			if (which == 1 && mode == 0x8000)
			{
				INT32 l0 = (y0 < 0) ? 0 : y0;
				for (INT32 line = l0; line <= y1; line++)
				{
					INT32 row = line >> 3;
					INT32 offs = (row << 8) + ((line & 7) << 4) + 0xe080;
					const UINT16 *ls = (const UINT16*)(roz_ram + offs);
					UINT16 lattrs = BURN_ENDIAN_SWAP_INT16(ls[1]);
					if ((lattrs & 0x8000) == 0)
						mask |= (UINT16)(1u << ((lattrs & 0x00f0) >> 4));
				}
			}
			else
			{
				mask |= (UINT16)(1u << ((attrs & 0x00f0) >> 4));
			}
		}
	}
	return mask;
}

void c169_roz_draw_band(INT32 pri, INT32 y0, INT32 y1, const UINT8 *ctrl_override, const UINT8 *bank_override)
{
	GenericTilesGetClip(&clip_min_x, &clip_max_x, &clip_min_y, &clip_max_y);

	if (y0 > clip_min_y) clip_min_y = y0;
	if (y1 < clip_max_y) clip_max_y = y1;
	if (clip_min_y > clip_max_y) return;

	const UINT16 *source = (const UINT16*)(ctrl_override ? ctrl_override : roz_ctrl);
	INT32 mode = BURN_ENDIAN_SWAP_INT16(source[0]); // 0x8000 or 0x1000
	global_priority = pri;

	for (INT32 which = 1; which >= 0; which--)
	{
		UINT16 attrs = BURN_ENDIAN_SWAP_INT16(source[1 + (which * 8)]);
		if ((attrs & 0x8000) == 0)
		{
			if (which == 1 && mode == 0x8000)
			{
				for (INT32 scanline = clip_min_y; scanline <= clip_max_y; scanline++)
					c169_roz_draw_scanline(scanline, pri, bank_override);
			}
			else if (((attrs & 0x00f0) >> 4) == pri)
			{
				c169_roz_unpack_params(source + (which * 8));
				c169_roz_draw_helper(bank_override);
			}
		}
	}
}

void c169_roz_draw(INT32 pri, INT32 line)
{
	GenericTilesGetClip(&clip_min_x, &clip_max_x, &clip_min_y, &clip_max_y);

	if (line != -1) {
		if (line >= clip_min_y && line <= clip_max_y) {
			clip_min_y = line;
			clip_max_y = line;
		} else {
			return; // nothing to draw due to clipping
		}
	}

	c169_roz_draw_band(pri, clip_min_y, clip_max_y, NULL, NULL);
}

