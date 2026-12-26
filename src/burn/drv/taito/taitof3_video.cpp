// see tait_f3.cpp for credits

#include "tiles_generic.h"
#include "taitof3_video.h"
#include "taito.h"

UINT32 sprite_lag;
UINT32 extended_layers;

UINT8 *TaitoF3CtrlRAM;
UINT8 *TaitoF3PfRAM;
UINT8 *TaitoF3LineRAM;

void (*pPaletteUpdateCallback)(UINT16) = NULL;
UINT8 TaitoF3PalRecalc;

static INT32 s_rgb565_fast = 0;

UINT16 *bitmap_layer[10];
UINT8 *bitmap_flags[10];
INT32 bitmap_width[8];
UINT32 *output_bitmap;

UINT8 *tile_opaque_sp;
UINT8 *tile_opaque_pf[8];
UINT8 *dirty_tiles;
UINT8 dirty_tile_count[10];
UINT8 vram_char_dirty[256];
UINT8 pivot_char_dirty[2048];
static UINT16 s_vram_prev[4096];
static INT32 s_vram_last_flip = -1;
static UINT16 s_pix_prev[2048];
static INT32 s_pix_last_flip = -1;
static INT32 s_pix_last_yoffs = -1;

void TaitoF3MarkVramDirty()
{
	memset(vram_char_dirty, 1, sizeof(vram_char_dirty));
	memset(pivot_char_dirty, 1, sizeof(pivot_char_dirty));
	s_vram_last_flip = -1;
	s_pix_last_flip = -1;
	s_pix_last_yoffs = -1;
}

static INT32 flipscreen = 0;
// set each frame
static UINT32 sprite_pen_mask;
static UINT32 sprite_pri_usage;
static INT32 sprite_extra_planes = 0;

struct taitof3_tempsprite
{
	INT32 code, color;
	INT32 flipx, flipy;
	INT32 x, y;
	INT32 zoomx, zoomy;
	INT32 pri;
	INT32 rampos;
};

static struct taitof3_tempsprite *m_spritelist;
static const struct taitof3_tempsprite *m_sprite_end;

void TaitoF3VideoReset()
{
	flipscreen = 0;

	sprite_pen_mask = 0;
	sprite_pri_usage = 0;
	sprite_extra_planes = 0;
}


static INT32 min_x = 0;
static INT32 max_x = 512;
static INT32 min_y = 0;
static INT32 max_y = 256;


static INT32 m_width_mask=0x3ff;
static INT32 m_twidth_mask=0x7f;
static INT32 m_twidth_mask_bit=7;

#define ORIENTATION_FLIP_Y	1

struct F3AlphaOp {
	INT16 alpha;
	UINT8 op;     /* 0=ret0, 1=ret1, 2=copy+ret1, 3=blend_s, 4=blend_d */
	UINT8 pdest;  /* 0 or 0x10/0x20/0x40/0x80 */
};
static F3AlphaOp m_alpha_op[6][16];

static INT32 m_f3_alpha_level_2as;
static INT32 m_f3_alpha_level_2ad;
static INT32 m_f3_alpha_level_3as;
static INT32 m_f3_alpha_level_3ad;
static INT32 m_f3_alpha_level_2bs;
static INT32 m_f3_alpha_level_2bd;
static INT32 m_f3_alpha_level_3bs;
static INT32 m_f3_alpha_level_3bd;
static INT32 m_alpha_level_last;

static INT32 m_alpha_s_1_1;
static INT32 m_alpha_s_1_2;
static INT32 m_alpha_s_1_4;
static INT32 m_alpha_s_1_5;
static INT32 m_alpha_s_1_6;
static INT32 m_alpha_s_1_8;
static INT32 m_alpha_s_1_9;
static INT32 m_alpha_s_1_a;
static INT32 m_alpha_s_2a_0;
static INT32 m_alpha_s_2a_4;
static INT32 m_alpha_s_2a_8;
static INT32 m_alpha_s_2b_0;
static INT32 m_alpha_s_2b_4;
static INT32 m_alpha_s_2b_8;
static INT32 m_alpha_s_3a_0;
static INT32 m_alpha_s_3a_1;
static INT32 m_alpha_s_3a_2;
static INT32 m_alpha_s_3b_0;
static INT32 m_alpha_s_3b_1;
static INT32 m_alpha_s_3b_2;
static UINT32 m_dval;
static UINT8 m_pval;
static UINT8 m_tval;
static UINT8 m_pdest_2a;
static UINT8 m_pdest_2b;
static INT32 m_tr_2a;
static INT32 m_tr_2b;
static UINT8 m_pdest_3a;
static UINT8 m_pdest_3b;
static INT32 m_tr_3a;
static INT32 m_tr_3b;

#define BYTE4_XOR_LE(x)	x


struct f3_playfield_line_inf
{
	INT32 alpha_mode[256];
	INT32 pri[256];

	/* use for draw_scanlines */
	UINT16 *src[256],*src_s[256],*src_e[256];
	UINT8 *tsrc[256],*tsrc_s[256];
	INT32 x_count[256];
	UINT32 x_zoom[256];
	UINT32 clip_in[256];
	UINT32 clip_ex[256];
	UINT16 pal_add[256];
};

struct f3_spritealpha_line_inf
{
	UINT16 alpha_level[256];
	UINT16 spri[256];
	UINT16 sprite_alpha[256];
	UINT32 sprite_clip_in[256];
	UINT32 sprite_clip_ex[256];
	INT16 clip_l[4][256];
	INT16 clip_r[4][256];
};


static struct f3_playfield_line_inf m_pf_line_inf[5];
static struct f3_spritealpha_line_inf m_sa_line_inf[1];


static void clear_f3_stuff()
{
	memset(&m_pf_line_inf, 0, sizeof(m_pf_line_inf));
	memset(&m_sa_line_inf, 0, sizeof(m_sa_line_inf));
}


static INT32 (*m_dpix_n[8][16])(UINT32 s_pix);
static INT32 (**m_dpix_lp[5])(UINT32 s_pix);
static INT32 (**m_dpix_sp[9])(UINT32 s_pix);


static void draw_pf_layer(INT32 layer)
{
	INT32 offset = (layer * (0x1000 << extended_layers));

	UINT16 *ram = (UINT16*)(TaitoF3PfRAM + offset);

	INT32 width = extended_layers ? 1024 : 512;
	INT32 wide = width / 16;

	// was this layer written at all? skip!
	if (extended_layers) {
		if (dirty_tile_count[layer*2+0] == 0 && dirty_tile_count[layer*2+1] == 0) {
			return;
		}
		dirty_tile_count[layer*2+0] = dirty_tile_count[layer*2+1] = 0;
	} else {
		if (dirty_tile_count[layer] == 0) {
			return;
		}
		dirty_tile_count[layer] = 0;
	}

	for (INT32 offs = 0; offs < wide * 32; offs++)
	{
		if (dirty_tiles[((offs * 4) + offset) / 4] == 0) continue;
		dirty_tiles[((offs * 4) + offset) / 4] = 0;

		INT32 sx = (offs % wide) * 16;
		INT32 sy = (offs / wide) * 16;

		UINT16 tile = BURN_ENDIAN_SWAP_INT16(ram[offs * 2 + 0]);
		UINT16 code = (BURN_ENDIAN_SWAP_INT16(ram[offs * 2 + 1]) & 0xffff) % TaitoCharModulo;

		UINT8 category = (tile >> 9) & 1;

		INT32 explane = (tile >> 10) & 3;
		INT32 flipx   = (tile >> 14) & 1;
		INT32 flipy   = (tile >> 15) & 1;
		INT32 color   = ((tile & 0x1ff) & (~explane)) << 4;

		INT32 penmask = (explane << 4) | 0x0f;

		if (flipscreen) {
			sx = (width - 16) - sx;
			sy = (512 - 16) - sy;
			flipy ^= 1;
			flipx ^= 1;
		}

		{
			INT32 flip = (flipy * 0xf0) + (flipx * 0x0f);

			UINT8 *gfx = TaitoChars + (code * 0x100);
			UINT16 *dst = bitmap_layer[layer] + (sy * width) + sx;
			UINT8 *flagptr = bitmap_flags[layer] + (sy * width) + sx;

			for (INT32 y = 0; y < 16; y++, sy++, dst += width, flagptr += width)
			{
				for (INT32 x = 0; x < 16; x++)
				{
					INT32 pxl = gfx[((y*16)+x)^flip] & penmask;

					dst[x] = pxl + color;

					if (pxl == 0) {
						flagptr[x] = category;
					} else {
						flagptr[x] = category | 0x10;
					}
				}
			}
		}
	}
}

static void draw_vram_layer()
{
	INT32 flip_changed = (flipscreen != s_vram_last_flip);
	UINT8 flags = dirty_tile_count[8];
	if (!flags && !flip_changed) {
		return;
	}
	dirty_tile_count[8] = 0;
	s_vram_last_flip = flipscreen;

	UINT16 *ram = (UINT16*)TaitoVideoRam;
	INT32 check_chars = (flags & 2) != 0;

	for (INT32 offs = 0; offs < 64 * 64; offs++)
	{
		UINT16 raw = ram[offs];
		INT32 tile = BURN_ENDIAN_SWAP_INT16(raw) & 0xffff;
		INT32 code = tile & 0x00ff;

		if (!flip_changed && !(check_chars && vram_char_dirty[code]) && raw == s_vram_prev[offs]) {
			continue;
		}
		s_vram_prev[offs] = raw;

		INT32 sx = (offs & 0x3f) * 8;
		INT32 sy = (offs / 0x40) * 8;

		INT32 flipx = tile & 0x0100;
		INT32 flipy = tile & 0x8000;

		if (flipscreen) {
			sx = (512 - 8) - sx;
			sy = (512 - 8) - sy;
			flipx ^= 0x100;
			flipy ^= 0x8000;
		}

		INT32 color = ((tile >> 9) & 0x3f) * 16;

		{
			UINT8 *gfx = TaitoCharsB + (code * 8 * 8);
			INT32 flip = ((flipy ? 0x38 : 0) | (flipx ? 7 : 0));

			UINT16 *dst = bitmap_layer[8] + (sy * 512) + sx;
			UINT8 *flagptr = bitmap_flags[8] + (sy * 512) + sx;

			for (INT32 y = 0; y < 8; y++)
			{
				const UINT8 *g = gfx + ((y * 8) ^ (flip & 0x38));
				if (flip & 7) {
					for (INT32 x = 0; x < 8; x++) {
						INT32 pxl = g[x ^ 7];
						dst[x] = pxl + color;
						flagptr[x] = pxl ? 0x10 : 0;
					}
				} else {
					for (INT32 x = 0; x < 8; x++) {
						INT32 pxl = g[x];
						dst[x] = pxl + color;
						flagptr[x] = pxl ? 0x10 : 0;
					}
				}

				dst += 512;
				flagptr += 512;
			}
		}
	}

	if (check_chars) {
		memset(vram_char_dirty, 0, sizeof(vram_char_dirty));
	}
}

static void draw_pixel_layer()
{
	UINT16 y_offs = BURN_ENDIAN_SWAP_INT16(*((UINT16*)(TaitoF3CtrlRAM + 0x1a))) & 0x1ff;
	if (flipscreen) y_offs += 0x100;

	INT32 full_dirty = (flipscreen != s_pix_last_flip) || ((INT32)y_offs != s_pix_last_yoffs);
	UINT8 flags = dirty_tile_count[9];
	if (!flags && !full_dirty) {
		return;
	}
	dirty_tile_count[9] = 0;
	s_pix_last_flip = flipscreen;
	s_pix_last_yoffs = (INT32)y_offs;

	UINT16 *ram = (UINT16*)TaitoVideoRam;
	INT32 check_pivot = (flags & 2) != 0;

	for (INT32 offs = 0; offs < 64 * 32; offs++)
	{
		INT32 col_off = ((offs & 0x1f) * 0x40) + ((offs & 0xfe0) >> 5);

		if ((((offs & 0x1f) * 8 + y_offs) & 0x1ff) > 0xff)
			col_off += 0x800;

		UINT16 raw = ram[col_off];
		if (!full_dirty && !(check_pivot && pivot_char_dirty[offs]) && raw == s_pix_prev[offs]) {
			continue;
		}
		s_pix_prev[offs] = raw;

		INT32 sx = (offs / 0x20) * 8;
		INT32 sy = (offs & 0x1f) * 8;

		INT32 tile = BURN_ENDIAN_SWAP_INT16(raw);
		INT32 code = offs;

		INT32 flipx = tile & 0x0100;
		INT32 flipy = tile & 0x8000;
		INT32 color = ((tile >> 9) & 0x3f) * 16;

		if (flipscreen)
		{
			flipx ^= 0x0100;
			flipy ^= 0x8000;
			sy = (256 - 8) - sy;
			sx = (512 - 8) - sx;
		}

		{
			UINT8 *gfx = TaitoCharsPivot + (code * 8 * 8);
			INT32 flip = ((flipy ? 0x38 : 0) | (flipx ? 7 : 0));

			UINT16 *dst = bitmap_layer[9] + (sy * 512) + sx;
			UINT8 *flagptr = bitmap_flags[9] + (sy * 512) + sx;

			for (INT32 y = 0; y < 8; y++)
			{
				const UINT8 *g = gfx + ((y * 8) ^ (flip & 0x38));
				if (flip & 7) {
					for (INT32 x = 0; x < 8; x++) {
						INT32 pxl = g[x ^ 7];
						dst[x] = pxl + color;
						flagptr[x] = pxl ? 0x10 : 0;
					}
				} else {
					for (INT32 x = 0; x < 8; x++) {
						INT32 pxl = g[x];
						dst[x] = pxl + color;
						flagptr[x] = pxl ? 0x10 : 0;
					}
				}

				dst += 512;
				flagptr += 512;
			}
		}
	}

	if (check_pivot) {
		memset(pivot_char_dirty, 0, sizeof(pivot_char_dirty));
	}
}


#define PSET_T					\
	c = *source & sprite_pen_mask;	\
	if(c)						\
	{							\
		p=*pri;					\
		if(!p || p==0xff)		\
		{						\
			*dest = pal[c];		\
			*pri = pri_dst;		\
		}						\
	}

#define PSET_O					\
	p=*pri;						\
	if(!p || p==0xff)			\
	{							\
		*dest = pal[(*source & sprite_pen_mask)];	\
		*pri = pri_dst;			\
	}

#define NEXT_P					\
	source += dx;				\
	dest++;						\
	pri++;

static void f3_drawgfx(
		INT32 code,
		INT32 color,
		INT32 flipx,INT32 flipy,
		INT32 sx,INT32 sy,
		UINT8 pri_dst)
{
	pri_dst=1<<pri_dst;

	/* KW 991012 -- Added code to force clip to bitmap boundary */
//	myclip = clip;
//	myclip &= dest_bmp.cliprect();

	{
		const UINT32 *pal = TaitoPalette + (0x1000 + ((color & 0xff) << 4));
		const UINT8 *code_base = TaitoSpritesA + (code * 0x100);

		{
			/* compute sprite increment per screen pixel */
			INT32 dx = 1;
			INT32 dy = 1;

			INT32 ex = sx+16;
			INT32 ey = sy+16;

			INT32 x_index_base;
			INT32 y_index;

			if( flipx )
			{
				x_index_base = 15;
				dx = -1;
			}
			else
			{
				x_index_base = 0;
			}

			if( flipy )
			{
				y_index = 15;
				dy = -1;
			}
			else
			{
				y_index = 0;
			}

			if(sx < min_x)
			{ /* clip left */
				INT32 pixels = min_x-sx;
				sx += pixels;
				x_index_base += pixels*dx;
			}
			if( sy < min_y )
			{ /* clip top */
				INT32 pixels = min_y-sy;
				sy += pixels;
				y_index += pixels*dy;
			}
			/* NS 980211 - fixed incorrect clipping */
			if( ex > max_x+1 )
			{ /* clip right */
				INT32 pixels = ex-max_x-1;
				ex -= pixels;
			}
			if( ey > max_y+1 )
			{ /* clip bottom */
				INT32 pixels = ey-max_y-1;
				ey -= pixels;
			}

			if( ex>sx && ey>sy)
			{ /* skip if inner loop doesn't draw anything */
				{
					INT32 y=ey-sy;
					INT32 x=(ex-sx-1)|(tile_opaque_sp[code]<<4);
					const UINT8 *source0 = code_base + y_index * 16 + x_index_base;
					UINT32 *dest0 = output_bitmap + sy * 512 + sx;
					UINT8 *pri0   = TaitoPriorityMap + sy * 1024 + sx;

					INT32 yadv = 512;
					INT32 yadvp = 1024;

					dy=dy*16;

					while(1)
					{
						const UINT8 *source = source0;
						UINT32 *dest = dest0;
						UINT8 *pri = pri0;

						switch(x)
						{
							INT32 c;
							UINT8 p;
							case 31: PSET_O NEXT_P
							case 30: PSET_O NEXT_P
							case 29: PSET_O NEXT_P
							case 28: PSET_O NEXT_P
							case 27: PSET_O NEXT_P
							case 26: PSET_O NEXT_P
							case 25: PSET_O NEXT_P
							case 24: PSET_O NEXT_P
							case 23: PSET_O NEXT_P
							case 22: PSET_O NEXT_P
							case 21: PSET_O NEXT_P
							case 20: PSET_O NEXT_P
							case 19: PSET_O NEXT_P
							case 18: PSET_O NEXT_P
							case 17: PSET_O NEXT_P
							case 16: PSET_O break;

							case 15: PSET_T NEXT_P
							case 14: PSET_T NEXT_P
							case 13: PSET_T NEXT_P
							case 12: PSET_T NEXT_P
							case 11: PSET_T NEXT_P
							case 10: PSET_T NEXT_P
							case  9: PSET_T NEXT_P
							case  8: PSET_T NEXT_P
							case  7: PSET_T NEXT_P
							case  6: PSET_T NEXT_P
							case  5: PSET_T NEXT_P
							case  4: PSET_T NEXT_P
							case  3: PSET_T NEXT_P
							case  2: PSET_T NEXT_P
							case  1: PSET_T NEXT_P
							case  0: PSET_T
						}

						if(!(--y)) break;
						source0 += dy;
						dest0+=yadv;
						pri0+=yadvp;
					}
				}
			}
		}
	}
}
#undef PSET_T
#undef PSET_O
#undef NEXT_P


static void f3_drawgfxzoom(
		INT32 code,
		INT32 color,
		INT32 flipx,INT32 flipy,
		INT32 sx,INT32 sy,
		INT32 scalex, INT32 scaley,
		UINT8 pri_dst)
{
	pri_dst=1<<pri_dst;

	/* KW 991012 -- Added code to force clip to bitmap boundary */
//	myclip = clip;
//	myclip &= dest_bmp.cliprect();


	{
		const UINT32 *pal = TaitoPalette + (0x1000 + ((color & 0xff) << 4));
		const UINT8 *code_base = TaitoSpritesA + code * 0x100;

		{
			/* compute sprite increment per screen pixel */
			INT32 dx = (16<<16)/scalex;
			INT32 dy = (16<<16)/scaley;

			INT32 ex = sx+scalex;
			INT32 ey = sy+scaley;

			INT32 x_index_base;
			INT32 y_index;

			if( flipx )
			{
				x_index_base = (scalex-1)*dx;
				dx = -dx;
			}
			else
			{
				x_index_base = 0;
			}

			if( flipy )
			{
				y_index = (scaley-1)*dy;
				dy = -dy;
			}
			else
			{
				y_index = 0;
			}

			if(sx < min_x)
			{ /* clip left */
				INT32 pixels = min_x-sx;
				sx += pixels;
				x_index_base += pixels*dx;
			}
			if( sy < min_y )
			{ /* clip top */
				INT32 pixels = min_y-sy;
				sy += pixels;
				y_index += pixels*dy;
			}
			/* NS 980211 - fixed incorrect clipping */
			if( ex > max_x+1 )
			{ /* clip right */
				INT32 pixels = ex-max_x-1;
				ex -= pixels;
			}
			if( ey > max_y+1 )
			{ /* clip bottom */
				INT32 pixels = ey-max_y-1;
				ey -= pixels;
			}

			if( ex>sx )
			{ /* skip if inner loop doesn't draw anything */
				{
					INT32 y;
					for( y=sy; y<ey; y++ )
					{
						const UINT8 *source = code_base + (y_index>>16) * 16;
						UINT32 *dest = output_bitmap + y * 512;
						UINT8 *pri = TaitoPriorityMap + y * 1024;

						INT32 x, x_index = x_index_base;
						for( x=sx; x<ex; x++ )
						{
							INT32 c = source[x_index>>16] & sprite_pen_mask;
							if(c)
							{
								UINT8 p=pri[x];
								if (p == 0 || p == 0xff)
								{
									dest[x] = pal[c];
									pri[x] = pri_dst;
								}
							}
							x_index += dx;
						}
						y_index += dy;
					}
				}
			}
		}
	}
}


#define CALC_ZOOM(p)	{										\
	p##_addition = 0x100 - block_zoom_##p + p##_addition_left;	\
	p##_addition_left = p##_addition & 0xf;						\
	p##_addition = p##_addition >> 4;							\
	/*zoom##p = p##_addition << 12;*/							\
}

static void get_sprite_info(UINT16 *spriteram16_ptr)
{
#define DARIUSG_KLUDGE

	INT32 offs,spritecont,flipx,flipy,/*old_x,*/color,x,y;
	INT32 sprite,global_x=0,global_y=0,subglobal_x=0,subglobal_y=0;
	INT32 block_x=0, block_y=0;
	INT32 last_color=0,last_x=0,last_y=0,block_zoom_x=0,block_zoom_y=0;
	INT32 this_x,this_y;
	INT32 y_addition=16, x_addition=16;
	INT32 multi=0;
	INT32 sprite_top;

	INT32 x_addition_left = 8, y_addition_left = 8;

	struct taitof3_tempsprite *sprite_ptr = m_spritelist;

	INT32 total_sprites=0;
	INT32 jumpcnt = 0;

	color=0;
	flipx=flipy=0;
	//old_x=0;
	y=x=0;

	sprite_top=0x2000;
	for (offs = 0; offs < sprite_top && (total_sprites < 0x400); offs += 8)
	{
		const INT32 current_offs=offs; /* Offs can change during loop, current_offs cannot */

		/* Check if the sprite list jump command bit is set */
		if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+6+0])) & 0x8000) {
			UINT32 jump = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+6+0]))&0x3ff;

			INT32 new_offs=((offs&0x4000)|((jump<<4)/2));
			if (new_offs==offs || jumpcnt > 250)
				break;
			offs=new_offs - 8;
			jumpcnt++;
		}

		/* Check if special command bit is set */
		if (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1]) & 0x8000) {
			UINT32 cntrl=(BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+4+1]))&0xffff;
			flipscreen=cntrl&0x2000;

			/*  cntrl&0x1000 = disabled?  (From F2 driver, doesn't seem used anywhere)
			    cntrl&0x0010 = ???
			    cntrl&0x0020 = ???
			*/

			sprite_extra_planes = (cntrl & 0x0300) >> 8;   // 0 = 4bpp, 1 = 5bpp, 2 = unused?, 3 = 6bpp
			sprite_pen_mask = (sprite_extra_planes << 4) | 0x0f;

			/* Sprite bank select */
			if (cntrl&1) {
				offs=offs|0x4000;
				sprite_top=sprite_top|0x4000;
			}
		}

		/* Set global sprite scroll */
		if (((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xf000) == 0xa000) {
			global_x = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xfff;
			if (global_x >= 0x800) global_x -= 0x1000;
			global_y = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1]) & 0xfff;
			if (global_y >= 0x800) global_y -= 0x1000;
		}

		/* And sub-global sprite scroll */
		if (((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xf000) == 0x5000) {
			subglobal_x = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xfff;
			if (subglobal_x >= 0x800) subglobal_x -= 0x1000;
			subglobal_y = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1]) & 0xfff;
			if (subglobal_y >= 0x800) subglobal_y -= 0x1000;
		}

		if (((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xf000) == 0xb000) {
			subglobal_x = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])) & 0xfff;
			if (subglobal_x >= 0x800) subglobal_x -= 0x1000;
			subglobal_y = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1]) & 0xfff;
			if (subglobal_y >= 0x800) subglobal_y -= 0x1000;
			global_y=subglobal_y;
			global_x=subglobal_x;
		}

		/* A real sprite to process! */
		sprite = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+0+0])) | ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+4+1])&1)<<16);
		spritecont = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+4+0])>>8;

/* These games either don't set the XY control bits properly (68020 bug?), or
    have some different mode from the others */
#ifdef DARIUSG_KLUDGE
		if (f3_game==DARIUSG || f3_game==GEKIRIDO || f3_game==CLEOPATR || f3_game==RECALH)
			multi=spritecont&0xf0;
#endif

		/* Check if this sprite is part of a continued block */
		if (multi) {
			/* Bit 0x4 is 'use previous colour' for this block part */
			if (spritecont&0x4) color=last_color;
			else color=(BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+4+0]))&0xff;

#ifdef DARIUSG_KLUDGE
			if (f3_game==DARIUSG || f3_game==GEKIRIDO || f3_game==CLEOPATR || f3_game==RECALH) {
				/* Adjust X Position */
				if ((spritecont & 0x40) == 0) {
					if (spritecont & 0x4) {
						x = block_x;
					} else {
						this_x = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]);
						if (this_x&0x800) this_x= 0 - (0x800 - (this_x&0x7ff)); else this_x&=0x7ff;

						if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x8000) {
							this_x+=0;
						} else if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x4000) {
							/* Ignore subglobal (but apply global) */
							this_x+=global_x;
						} else { /* Apply both scroll offsets */
							this_x+=global_x+subglobal_x;
						}

						x = block_x = this_x;
					}
					x_addition_left = 8;
					CALC_ZOOM(x)
				}
				else if ((spritecont & 0x80) != 0) {
					x = last_x+x_addition;
					CALC_ZOOM(x)
				}

				/* Adjust Y Position */
				if ((spritecont & 0x10) == 0) {
					if (spritecont & 0x4) {
						y = block_y;
					} else {
						this_y = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1])&0xffff;
						if (this_y&0x800) this_y= 0 - (0x800 - (this_y&0x7ff)); else this_y&=0x7ff;

						if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x8000) {
							this_y+=0;
						} else if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x4000) {
							/* Ignore subglobal (but apply global) */
							this_y+=global_y;
						} else { /* Apply both scroll offsets */
							this_y+=global_y+subglobal_y;
						}

						y = block_y = this_y;
					}
					y_addition_left = 8;
					CALC_ZOOM(y)
				}
				else if ((spritecont & 0x20) != 0) {
					y = last_y+y_addition;
					CALC_ZOOM(y)
				}
			} else
#endif
			{
				/* Adjust X Position */
				if ((spritecont & 0x40) == 0) {
					x = block_x;
					x_addition_left = 8;
					CALC_ZOOM(x)
				}
				else if ((spritecont & 0x80) != 0) {
					x = last_x+x_addition;
					CALC_ZOOM(x)
				}
				/* Adjust Y Position */
				if ((spritecont & 0x10) == 0) {
					y = block_y;
					y_addition_left = 8;
					CALC_ZOOM(y)
				}
				else if ((spritecont & 0x20) != 0) {
					y = last_y+y_addition;
					CALC_ZOOM(y)
				}
				/* Both zero = reread block latch? */
			}
		}
		/* Else this sprite is the possible start of a block */
		else {
			color = (BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+4+0]))&0xff;
			last_color=color;

			/* Sprite positioning */
			this_y = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+1])&0xffff;
			this_x = BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0])&0xffff;
			if (this_y&0x800) this_y= 0 - (0x800 - (this_y&0x7ff)); else this_y&=0x7ff;
			if (this_x&0x800) this_x= 0 - (0x800 - (this_x&0x7ff)); else this_x&=0x7ff;

			/* Ignore both scroll offsets for this block */
			if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x8000) {
				this_x+=0;
				this_y+=0;
			} else if ((BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+2+0]))&0x4000) {
				/* Ignore subglobal (but apply global) */
				this_x+=global_x;
				this_y+=global_y;
			} else { /* Apply both scroll offsets */
				this_x+=global_x+subglobal_x;
				this_y+=global_y+subglobal_y;
			}

			block_y = y = this_y;
			block_x = x = this_x;

			block_zoom_x=BURN_ENDIAN_SWAP_INT16(spriteram16_ptr[current_offs+0+1]);
			block_zoom_y=(block_zoom_x>>8)&0xff;
			block_zoom_x&=0xff;

			x_addition_left = 8;
			CALC_ZOOM(x)

			y_addition_left = 8;
			CALC_ZOOM(y)
		}

		/* These features are common to sprite and block parts */
		flipx = spritecont&0x1;
		flipy = spritecont&0x2;
		multi = spritecont&0x8;
		last_x=x;
		last_y=y;

		if (!sprite) continue;
		if (!x_addition || !y_addition) continue;

		if (flipscreen)
		{
			INT32 tx,ty;

			tx = 512-x_addition-x;
			ty = y; //256-y_addition-y;

			if (tx+x_addition<=min_x || tx>max_x || ty+y_addition<=min_y || ty>max_y) continue;
			sprite_ptr->x = tx;
			sprite_ptr->y = ty;
			sprite_ptr->flipx = !flipx;
			sprite_ptr->flipy = flipy;
		}
		else
		{
			if (x+x_addition<=min_x || x>max_x || y+y_addition<=min_y || y>max_y) continue;
			sprite_ptr->x = x;
			sprite_ptr->y = y;
			sprite_ptr->flipx = flipx;
			sprite_ptr->flipy = flipy;
		}

		sprite_ptr->code = sprite % TaitoSpriteAModulo;
		sprite_ptr->color = color;
		sprite_ptr->zoomx = x_addition;
		sprite_ptr->zoomy = y_addition;
		sprite_ptr->pri = (color & 0xc0) >> 6;
		sprite_ptr->rampos = current_offs & 0x1fff;
		//bprintf(0, _T("%X, "), current_offs);
		sprite_ptr++;
		total_sprites++;
	}

	if (f3_game == GSEEKER && TaitoDip[0] & 1)
	{ // gseeker st.5 boss spriteram overflow corruption fix.
		if (total_sprites > 1) {
			sprite_ptr--;
			INT32 i = 0x1ff8;
			while ((sprite_ptr->rampos == i || sprite_ptr->rampos >= i-0x400) && sprite_ptr != m_spritelist) {
				i -= 8;
				sprite_ptr--;
			}
			//bprintf(0, _T("last good: %X."), sprite_ptr->rampos);
			if (sprite_ptr != m_spritelist) sprite_ptr++; // always one empty sprite at the end.
		}
	}

	//bprintf(0, _T("\n"));
	if (jumpcnt>150) bprintf(0, _T("Sprite Jumps: %d. \n"), jumpcnt);
	m_sprite_end = sprite_ptr;
}
#undef CALC_ZOOM


static void draw_sprites()
{
	const struct taitof3_tempsprite *sprite_ptr;
	sprite_ptr = m_sprite_end;
	sprite_pri_usage=0;

	// if sprites use more than 4bpp, the bottom bits of the color code must be masked out.
	// This fixes (at least) stage 1 battle ships and attract mode explosions in Ray Force.

	while (sprite_ptr != m_spritelist)
	{
		INT32 pri;
		sprite_ptr--;

		pri=sprite_ptr->pri;
		sprite_pri_usage|=1<<pri;

		if(sprite_ptr->zoomx==16 && sprite_ptr->zoomy==16)
			f3_drawgfx(
					sprite_ptr->code,
					sprite_ptr->color & (~sprite_extra_planes),
					sprite_ptr->flipx,sprite_ptr->flipy,
					sprite_ptr->x,sprite_ptr->y,
					pri);
		else
			f3_drawgfxzoom(
					sprite_ptr->code,
					sprite_ptr->color & (~sprite_extra_planes),
					sprite_ptr->flipx,sprite_ptr->flipy,
					sprite_ptr->x,sprite_ptr->y,
					sprite_ptr->zoomx,sprite_ptr->zoomy,
					pri);
	}
}


/*============================================================================*/

#define SET_ALPHA_LEVEL(d,s)            \
{                                       \
	INT32 level = s;                      \
	if(level == 0) level = -1;          \
	d = level+1;                        \
}

static INT32 m_alpha_1_lut[16];

static inline void f3_alpha_set_level()
{
//  SET_ALPHA_LEVEL(m_alpha_s_1_1, m_f3_alpha_level_2ad)
	SET_ALPHA_LEVEL(m_alpha_s_1_1, 255-m_f3_alpha_level_2as)
//  SET_ALPHA_LEVEL(m_alpha_s_1_2, m_f3_alpha_level_2bd)
	SET_ALPHA_LEVEL(m_alpha_s_1_2, 255-m_f3_alpha_level_2bs)
	SET_ALPHA_LEVEL(m_alpha_s_1_4, m_f3_alpha_level_3ad)
//  SET_ALPHA_LEVEL(m_alpha_s_1_5, m_f3_alpha_level_3ad*m_f3_alpha_level_2ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_1_5, m_f3_alpha_level_3ad*(255-m_f3_alpha_level_2as)/255)
//  SET_ALPHA_LEVEL(m_alpha_s_1_6, m_f3_alpha_level_3ad*m_f3_alpha_level_2bd/255)
	SET_ALPHA_LEVEL(m_alpha_s_1_6, m_f3_alpha_level_3ad*(255-m_f3_alpha_level_2bs)/255)
	SET_ALPHA_LEVEL(m_alpha_s_1_8, m_f3_alpha_level_3bd)
//  SET_ALPHA_LEVEL(m_alpha_s_1_9, m_f3_alpha_level_3bd*m_f3_alpha_level_2ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_1_9, m_f3_alpha_level_3bd*(255-m_f3_alpha_level_2as)/255)
//  SET_ALPHA_LEVEL(m_alpha_s_1_a, m_f3_alpha_level_3bd*m_f3_alpha_level_2bd/255)
	SET_ALPHA_LEVEL(m_alpha_s_1_a, m_f3_alpha_level_3bd*(255-m_f3_alpha_level_2bs)/255)

	SET_ALPHA_LEVEL(m_alpha_s_2a_0, m_f3_alpha_level_2as)
	SET_ALPHA_LEVEL(m_alpha_s_2a_4, m_f3_alpha_level_2as*m_f3_alpha_level_3ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_2a_8, m_f3_alpha_level_2as*m_f3_alpha_level_3bd/255)

	SET_ALPHA_LEVEL(m_alpha_s_2b_0, m_f3_alpha_level_2bs)
	SET_ALPHA_LEVEL(m_alpha_s_2b_4, m_f3_alpha_level_2bs*m_f3_alpha_level_3ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_2b_8, m_f3_alpha_level_2bs*m_f3_alpha_level_3bd/255)

	SET_ALPHA_LEVEL(m_alpha_s_3a_0, m_f3_alpha_level_3as)
	SET_ALPHA_LEVEL(m_alpha_s_3a_1, m_f3_alpha_level_3as*m_f3_alpha_level_2ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_3a_2, m_f3_alpha_level_3as*m_f3_alpha_level_2bd/255)

	SET_ALPHA_LEVEL(m_alpha_s_3b_0, m_f3_alpha_level_3bs)
	SET_ALPHA_LEVEL(m_alpha_s_3b_1, m_f3_alpha_level_3bs*m_f3_alpha_level_2ad/255)
	SET_ALPHA_LEVEL(m_alpha_s_3b_2, m_f3_alpha_level_3bs*m_f3_alpha_level_2bd/255)

	m_alpha_1_lut[0]  = -1;
	m_alpha_1_lut[1]  = m_alpha_s_1_1;
	m_alpha_1_lut[2]  = m_alpha_s_1_2;
	m_alpha_1_lut[3]  = -1;
	m_alpha_1_lut[4]  = m_alpha_s_1_4;
	m_alpha_1_lut[5]  = m_alpha_s_1_5;
	m_alpha_1_lut[6]  = m_alpha_s_1_6;
	m_alpha_1_lut[7]  = -1;
	m_alpha_1_lut[8]  = m_alpha_s_1_8;
	m_alpha_1_lut[9]  = m_alpha_s_1_9;
	m_alpha_1_lut[10] = m_alpha_s_1_a;
	m_alpha_1_lut[11] = -1;
	m_alpha_1_lut[12] = -1;
	m_alpha_1_lut[13] = -1;
	m_alpha_1_lut[14] = -1;
	m_alpha_1_lut[15] = -1;

	m_pdest_2a = m_f3_alpha_level_2ad ? 0x10 : 0;
	m_pdest_2b = m_f3_alpha_level_2bd ? 0x20 : 0;
	m_tr_2a = (m_f3_alpha_level_2as == 0 && m_f3_alpha_level_2ad == 255) ? -1 : 0;
	m_tr_2b = (m_f3_alpha_level_2bs == 0 && m_f3_alpha_level_2bd == 255) ? -1 : 1;
	m_pdest_3a = m_f3_alpha_level_3ad ? 0x40 : 0;
	m_pdest_3b = m_f3_alpha_level_3bd ? 0x80 : 0;
	m_tr_3a = (m_f3_alpha_level_3as == 0 && m_f3_alpha_level_3ad == 255) ? -1 : 0;
	m_tr_3b = (m_f3_alpha_level_3bs == 0 && m_f3_alpha_level_3bd == 255) ? -1 : 1;

	memset(m_alpha_op, 0, sizeof(m_alpha_op));
	for (INT32 p = 0; p < 16; p++) {
		m_alpha_op[0][p].op = 2; /* copy + ret1 */
		if (p == 0) {
			m_alpha_op[1][p].op = 2;
		} else if (m_alpha_1_lut[p] >= 0) {
			m_alpha_op[1][p].alpha = (INT16)m_alpha_1_lut[p];
			m_alpha_op[1][p].op = 4;
		} else {
			m_alpha_op[1][p].op = 1;
		}
	}
	/* mode 2 = 2a */
	m_alpha_op[2][0].alpha = (INT16)m_alpha_s_2a_0; m_alpha_op[2][0].op = 3; m_alpha_op[2][0].pdest = m_pdest_2a;
	m_alpha_op[2][4].alpha = (INT16)m_alpha_s_2a_4; m_alpha_op[2][4].op = 4; m_alpha_op[2][4].pdest = m_pdest_2a;
	m_alpha_op[2][8].alpha = (INT16)m_alpha_s_2a_8; m_alpha_op[2][8].op = 4; m_alpha_op[2][8].pdest = m_pdest_2a;
	/* mode 4 = 2b */
	m_alpha_op[4][0].alpha = (INT16)m_alpha_s_2b_0; m_alpha_op[4][0].op = 3; m_alpha_op[4][0].pdest = m_pdest_2b;
	m_alpha_op[4][4].alpha = (INT16)m_alpha_s_2b_4; m_alpha_op[4][4].op = 4; m_alpha_op[4][4].pdest = m_pdest_2b;
	m_alpha_op[4][8].alpha = (INT16)m_alpha_s_2b_8; m_alpha_op[4][8].op = 4; m_alpha_op[4][8].pdest = m_pdest_2b;
	/* mode 3 = 3a */
	m_alpha_op[3][0].alpha = (INT16)m_alpha_s_3a_0; m_alpha_op[3][0].op = 3; m_alpha_op[3][0].pdest = m_pdest_3a;
	m_alpha_op[3][1].alpha = (INT16)m_alpha_s_3a_1; m_alpha_op[3][1].op = 4; m_alpha_op[3][1].pdest = m_pdest_3a;
	m_alpha_op[3][2].alpha = (INT16)m_alpha_s_3a_2; m_alpha_op[3][2].op = 4; m_alpha_op[3][2].pdest = m_pdest_3a;
	/* mode 5 = 3b */
	m_alpha_op[5][0].alpha = (INT16)m_alpha_s_3b_0; m_alpha_op[5][0].op = 3; m_alpha_op[5][0].pdest = m_pdest_3b;
	m_alpha_op[5][1].alpha = (INT16)m_alpha_s_3b_1; m_alpha_op[5][1].op = 4; m_alpha_op[5][1].pdest = m_pdest_3b;
	m_alpha_op[5][2].alpha = (INT16)m_alpha_s_3b_2; m_alpha_op[5][2].op = 4; m_alpha_op[5][2].pdest = m_pdest_3b;
}
#undef SET_ALPHA_LEVEL

#define COLOR1 BYTE4_XOR_LE(0)
#define COLOR2 BYTE4_XOR_LE(1)
#define COLOR3 BYTE4_XOR_LE(2)

static inline void f3_alpha_blend32_s(INT32 alphas, UINT32 s)
{
	UINT32 r = ((UINT32)(alphas * (INT32)((s >> 16) & 0xff)) >> 8) & 0xff;
	UINT32 g = ((UINT32)(alphas * (INT32)((s >>  8) & 0xff)) >> 8) & 0xff;
	UINT32 b = ((UINT32)(alphas * (INT32)( s        & 0xff)) >> 8) & 0xff;
	m_dval = (r << 16) | (g << 8) | b;
}

static inline void f3_alpha_blend32_d(INT32 alphas, UINT32 s)
{
	UINT32 d = m_dval;
	UINT32 r = ((d >> 16) & 0xff) + (((UINT32)(alphas * (INT32)((s >> 16) & 0xff)) >> 8) & 0xff);
	UINT32 g = ((d >>  8) & 0xff) + (((UINT32)(alphas * (INT32)((s >>  8) & 0xff)) >> 8) & 0xff);
	UINT32 b = ( d        & 0xff) + (((UINT32)(alphas * (INT32)( s        & 0xff)) >> 8) & 0xff);
	if (r > 255u) r = 255u;
	if (g > 255u) g = 255u;
	if (b > 255u) b = 255u;
	m_dval = (r << 16) | (g << 8) | b;
}

/*============================================================================*/

static inline void f3_alpha_blend_1_1(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_1,s);}
static inline void f3_alpha_blend_1_2(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_2,s);}
static inline void f3_alpha_blend_1_4(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_4,s);}
static inline void f3_alpha_blend_1_5(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_5,s);}
static inline void f3_alpha_blend_1_6(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_6,s);}
static inline void f3_alpha_blend_1_8(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_8,s);}
static inline void f3_alpha_blend_1_9(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_9,s);}
static inline void f3_alpha_blend_1_a(UINT32 s){f3_alpha_blend32_d(m_alpha_s_1_a,s);}

static inline void f3_alpha_blend_2a_0(UINT32 s){f3_alpha_blend32_s(m_alpha_s_2a_0,s);}
static inline void f3_alpha_blend_2a_4(UINT32 s){f3_alpha_blend32_d(m_alpha_s_2a_4,s);}
static inline void f3_alpha_blend_2a_8(UINT32 s){f3_alpha_blend32_d(m_alpha_s_2a_8,s);}

static inline void f3_alpha_blend_2b_0(UINT32 s){f3_alpha_blend32_s(m_alpha_s_2b_0,s);}
static inline void f3_alpha_blend_2b_4(UINT32 s){f3_alpha_blend32_d(m_alpha_s_2b_4,s);}
static inline void f3_alpha_blend_2b_8(UINT32 s){f3_alpha_blend32_d(m_alpha_s_2b_8,s);}

static inline void f3_alpha_blend_3a_0(UINT32 s){f3_alpha_blend32_s(m_alpha_s_3a_0,s);}
static inline void f3_alpha_blend_3a_1(UINT32 s){f3_alpha_blend32_d(m_alpha_s_3a_1,s);}
static inline void f3_alpha_blend_3a_2(UINT32 s){f3_alpha_blend32_d(m_alpha_s_3a_2,s);}

static inline void f3_alpha_blend_3b_0(UINT32 s){f3_alpha_blend32_s(m_alpha_s_3b_0,s);}
static inline void f3_alpha_blend_3b_1(UINT32 s){f3_alpha_blend32_d(m_alpha_s_3b_1,s);}
static inline void f3_alpha_blend_3b_2(UINT32 s){f3_alpha_blend32_d(m_alpha_s_3b_2,s);}

/*============================================================================*/

static INT32 dpix_1_noalpha(UINT32 s_pix) {m_dval = s_pix; return 1;}
static INT32 dpix_ret1(UINT32 /*s_pix*/) {return 1;}
static INT32 dpix_ret0(UINT32 /*s_pix*/) {return 0;}
static INT32 dpix_1_1(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_1(s_pix); return 1;}
static INT32 dpix_1_2(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_2(s_pix); return 1;}
static INT32 dpix_1_4(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_4(s_pix); return 1;}
static INT32 dpix_1_5(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_5(s_pix); return 1;}
static INT32 dpix_1_6(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_6(s_pix); return 1;}
static INT32 dpix_1_8(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_8(s_pix); return 1;}
static INT32 dpix_1_9(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_9(s_pix); return 1;}
static INT32 dpix_1_a(UINT32 s_pix) {if(s_pix) f3_alpha_blend_1_a(s_pix); return 1;}

static INT32 dpix_2a_0(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2a_0(s_pix);
	else      m_dval = 0;
	if(m_pdest_2a) {m_pval |= m_pdest_2a;return 0;}
	return 1;
}
static INT32 dpix_2a_4(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2a_4(s_pix);
	if(m_pdest_2a) {m_pval |= m_pdest_2a;return 0;}
	return 1;
}
static INT32 dpix_2a_8(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2a_8(s_pix);
	if(m_pdest_2a) {m_pval |= m_pdest_2a;return 0;}
	return 1;
}

static INT32 dpix_3a_0(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3a_0(s_pix);
	else      m_dval = 0;
	if(m_pdest_3a) {m_pval |= m_pdest_3a;return 0;}
	return 1;
}
static INT32 dpix_3a_1(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3a_1(s_pix);
	if(m_pdest_3a) {m_pval |= m_pdest_3a;return 0;}
	return 1;
}
static INT32 dpix_3a_2(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3a_2(s_pix);
	if(m_pdest_3a) {m_pval |= m_pdest_3a;return 0;}
	return 1;
}

static INT32 dpix_2b_0(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2b_0(s_pix);
	else      m_dval = 0;
	if(m_pdest_2b) {m_pval |= m_pdest_2b;return 0;}
	return 1;
}
static INT32 dpix_2b_4(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2b_4(s_pix);
	if(m_pdest_2b) {m_pval |= m_pdest_2b;return 0;}
	return 1;
}
static INT32 dpix_2b_8(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_2b_8(s_pix);
	if(m_pdest_2b) {m_pval |= m_pdest_2b;return 0;}
	return 1;
}

static INT32 dpix_3b_0(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3b_0(s_pix);
	else      m_dval = 0;
	if(m_pdest_3b) {m_pval |= m_pdest_3b;return 0;}
	return 1;
}
static INT32 dpix_3b_1(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3b_1(s_pix);
	if(m_pdest_3b) {m_pval |= m_pdest_3b;return 0;}
	return 1;
}
static INT32 dpix_3b_2(UINT32 s_pix)
{
	if(s_pix) f3_alpha_blend_3b_2(s_pix);
	if(m_pdest_3b) {m_pval |= m_pdest_3b;return 0;}
	return 1;
}

static INT32 dpix_2_0(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_2b)     {f3_alpha_blend_2b_0(s_pix);if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {f3_alpha_blend_2a_0(s_pix);if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_2b)     {m_dval = 0;if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {m_dval = 0;if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	return 0;
}
static INT32 dpix_2_4(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_2b)     {f3_alpha_blend_2b_4(s_pix);if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {f3_alpha_blend_2a_4(s_pix);if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_2b)     {if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	return 0;
}
static INT32 dpix_2_8(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_2b)     {f3_alpha_blend_2b_8(s_pix);if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {f3_alpha_blend_2a_8(s_pix);if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_2b)     {if(m_pdest_2b) m_pval |= m_pdest_2b;else return 1;}
		else if(tr2==m_tr_2a)    {if(m_pdest_2a) m_pval |= m_pdest_2a;else return 1;}
	}
	return 0;
}

static INT32 dpix_3_0(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_3b)     {f3_alpha_blend_3b_0(s_pix);if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {f3_alpha_blend_3a_0(s_pix);if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_3b)     {m_dval = 0;if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {m_dval = 0;if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	return 0;
}
static INT32 dpix_3_1(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_3b)     {f3_alpha_blend_3b_1(s_pix);if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {f3_alpha_blend_3a_1(s_pix);if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_3b)     {if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	return 0;
}
static INT32 dpix_3_2(UINT32 s_pix)
{
	UINT8 tr2=m_tval&1;
	if(s_pix)
	{
		if(tr2==m_tr_3b)     {f3_alpha_blend_3b_2(s_pix);if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {f3_alpha_blend_3a_2(s_pix);if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	else
	{
		if(tr2==m_tr_3b)     {if(m_pdest_3b) m_pval |= m_pdest_3b;else return 1;}
		else if(tr2==m_tr_3a)    {if(m_pdest_3a) m_pval |= m_pdest_3a;else return 1;}
	}
	return 0;
}

static inline void dpix_1_sprite(UINT32 s_pix)
{
	if(s_pix)
	{
		UINT8 p1 = m_pval&0xf0;
		if     (p1==0x10)   f3_alpha_blend_1_1(s_pix);
		else if(p1==0x20)   f3_alpha_blend_1_2(s_pix);
		else if(p1==0x40)   f3_alpha_blend_1_4(s_pix);
		else if(p1==0x50)   f3_alpha_blend_1_5(s_pix);
		else if(p1==0x60)   f3_alpha_blend_1_6(s_pix);
		else if(p1==0x80)   f3_alpha_blend_1_8(s_pix);
		else if(p1==0x90)   f3_alpha_blend_1_9(s_pix);
		else if(p1==0xa0)   f3_alpha_blend_1_a(s_pix);
	}
}

static inline void dpix_bg(UINT32 bgcolor)
{
	UINT8 p1 = m_pval&0xf0;
	if(!p1)         m_dval = bgcolor;
	else if(p1==0x10)   f3_alpha_blend_1_1(bgcolor);
	else if(p1==0x20)   f3_alpha_blend_1_2(bgcolor);
	else if(p1==0x40)   f3_alpha_blend_1_4(bgcolor);
	else if(p1==0x50)   f3_alpha_blend_1_5(bgcolor);
	else if(p1==0x60)   f3_alpha_blend_1_6(bgcolor);
	else if(p1==0x80)   f3_alpha_blend_1_8(bgcolor);
	else if(p1==0x90)   f3_alpha_blend_1_9(bgcolor);
	else if(p1==0xa0)   f3_alpha_blend_1_a(bgcolor);
}

/******************************************************************************/

static INT32 alpha_blend_inited = 0;

static void init_alpha_blend_func()
{
	alpha_blend_inited = 1;

	m_dpix_n[0][0x0]=&dpix_1_noalpha;
	m_dpix_n[0][0x1]=&dpix_1_noalpha;
	m_dpix_n[0][0x2]=&dpix_1_noalpha;
	m_dpix_n[0][0x3]=&dpix_1_noalpha;
	m_dpix_n[0][0x4]=&dpix_1_noalpha;
	m_dpix_n[0][0x5]=&dpix_1_noalpha;
	m_dpix_n[0][0x6]=&dpix_1_noalpha;
	m_dpix_n[0][0x7]=&dpix_1_noalpha;
	m_dpix_n[0][0x8]=&dpix_1_noalpha;
	m_dpix_n[0][0x9]=&dpix_1_noalpha;
	m_dpix_n[0][0xa]=&dpix_1_noalpha;
	m_dpix_n[0][0xb]=&dpix_1_noalpha;
	m_dpix_n[0][0xc]=&dpix_1_noalpha;
	m_dpix_n[0][0xd]=&dpix_1_noalpha;
	m_dpix_n[0][0xe]=&dpix_1_noalpha;
	m_dpix_n[0][0xf]=&dpix_1_noalpha;

	m_dpix_n[1][0x0]=&dpix_1_noalpha;
	m_dpix_n[1][0x1]=&dpix_1_1;
	m_dpix_n[1][0x2]=&dpix_1_2;
	m_dpix_n[1][0x3]=&dpix_ret1;
	m_dpix_n[1][0x4]=&dpix_1_4;
	m_dpix_n[1][0x5]=&dpix_1_5;
	m_dpix_n[1][0x6]=&dpix_1_6;
	m_dpix_n[1][0x7]=&dpix_ret1;
	m_dpix_n[1][0x8]=&dpix_1_8;
	m_dpix_n[1][0x9]=&dpix_1_9;
	m_dpix_n[1][0xa]=&dpix_1_a;
	m_dpix_n[1][0xb]=&dpix_ret1;
	m_dpix_n[1][0xc]=&dpix_ret1;
	m_dpix_n[1][0xd]=&dpix_ret1;
	m_dpix_n[1][0xe]=&dpix_ret1;
	m_dpix_n[1][0xf]=&dpix_ret1;

	m_dpix_n[2][0x0]=&dpix_2a_0;
	m_dpix_n[2][0x1]=&dpix_ret0;
	m_dpix_n[2][0x2]=&dpix_ret0;
	m_dpix_n[2][0x3]=&dpix_ret0;
	m_dpix_n[2][0x4]=&dpix_2a_4;
	m_dpix_n[2][0x5]=&dpix_ret0;
	m_dpix_n[2][0x6]=&dpix_ret0;
	m_dpix_n[2][0x7]=&dpix_ret0;
	m_dpix_n[2][0x8]=&dpix_2a_8;
	m_dpix_n[2][0x9]=&dpix_ret0;
	m_dpix_n[2][0xa]=&dpix_ret0;
	m_dpix_n[2][0xb]=&dpix_ret0;
	m_dpix_n[2][0xc]=&dpix_ret0;
	m_dpix_n[2][0xd]=&dpix_ret0;
	m_dpix_n[2][0xe]=&dpix_ret0;
	m_dpix_n[2][0xf]=&dpix_ret0;

	m_dpix_n[3][0x0]=&dpix_3a_0;
	m_dpix_n[3][0x1]=&dpix_3a_1;
	m_dpix_n[3][0x2]=&dpix_3a_2;
	m_dpix_n[3][0x3]=&dpix_ret0;
	m_dpix_n[3][0x4]=&dpix_ret0;
	m_dpix_n[3][0x5]=&dpix_ret0;
	m_dpix_n[3][0x6]=&dpix_ret0;
	m_dpix_n[3][0x7]=&dpix_ret0;
	m_dpix_n[3][0x8]=&dpix_ret0;
	m_dpix_n[3][0x9]=&dpix_ret0;
	m_dpix_n[3][0xa]=&dpix_ret0;
	m_dpix_n[3][0xb]=&dpix_ret0;
	m_dpix_n[3][0xc]=&dpix_ret0;
	m_dpix_n[3][0xd]=&dpix_ret0;
	m_dpix_n[3][0xe]=&dpix_ret0;
	m_dpix_n[3][0xf]=&dpix_ret0;

	m_dpix_n[4][0x0]=&dpix_2b_0;
	m_dpix_n[4][0x1]=&dpix_ret0;
	m_dpix_n[4][0x2]=&dpix_ret0;
	m_dpix_n[4][0x3]=&dpix_ret0;
	m_dpix_n[4][0x4]=&dpix_2b_4;
	m_dpix_n[4][0x5]=&dpix_ret0;
	m_dpix_n[4][0x6]=&dpix_ret0;
	m_dpix_n[4][0x7]=&dpix_ret0;
	m_dpix_n[4][0x8]=&dpix_2b_8;
	m_dpix_n[4][0x9]=&dpix_ret0;
	m_dpix_n[4][0xa]=&dpix_ret0;
	m_dpix_n[4][0xb]=&dpix_ret0;
	m_dpix_n[4][0xc]=&dpix_ret0;
	m_dpix_n[4][0xd]=&dpix_ret0;
	m_dpix_n[4][0xe]=&dpix_ret0;
	m_dpix_n[4][0xf]=&dpix_ret0;

	m_dpix_n[5][0x0]=&dpix_3b_0;
	m_dpix_n[5][0x1]=&dpix_3b_1;
	m_dpix_n[5][0x2]=&dpix_3b_2;
	m_dpix_n[5][0x3]=&dpix_ret0;
	m_dpix_n[5][0x4]=&dpix_ret0;
	m_dpix_n[5][0x5]=&dpix_ret0;
	m_dpix_n[5][0x6]=&dpix_ret0;
	m_dpix_n[5][0x7]=&dpix_ret0;
	m_dpix_n[5][0x8]=&dpix_ret0;
	m_dpix_n[5][0x9]=&dpix_ret0;
	m_dpix_n[5][0xa]=&dpix_ret0;
	m_dpix_n[5][0xb]=&dpix_ret0;
	m_dpix_n[5][0xc]=&dpix_ret0;
	m_dpix_n[5][0xd]=&dpix_ret0;
	m_dpix_n[5][0xe]=&dpix_ret0;
	m_dpix_n[5][0xf]=&dpix_ret0;

	m_dpix_n[6][0x0]=&dpix_2_0;
	m_dpix_n[6][0x1]=&dpix_ret0;
	m_dpix_n[6][0x2]=&dpix_ret0;
	m_dpix_n[6][0x3]=&dpix_ret0;
	m_dpix_n[6][0x4]=&dpix_2_4;
	m_dpix_n[6][0x5]=&dpix_ret0;
	m_dpix_n[6][0x6]=&dpix_ret0;
	m_dpix_n[6][0x7]=&dpix_ret0;
	m_dpix_n[6][0x8]=&dpix_2_8;
	m_dpix_n[6][0x9]=&dpix_ret0;
	m_dpix_n[6][0xa]=&dpix_ret0;
	m_dpix_n[6][0xb]=&dpix_ret0;
	m_dpix_n[6][0xc]=&dpix_ret0;
	m_dpix_n[6][0xd]=&dpix_ret0;
	m_dpix_n[6][0xe]=&dpix_ret0;
	m_dpix_n[6][0xf]=&dpix_ret0;

	m_dpix_n[7][0x0]=&dpix_3_0;
	m_dpix_n[7][0x1]=&dpix_3_1;
	m_dpix_n[7][0x2]=&dpix_3_2;
	m_dpix_n[7][0x3]=&dpix_ret0;
	m_dpix_n[7][0x4]=&dpix_ret0;
	m_dpix_n[7][0x5]=&dpix_ret0;
	m_dpix_n[7][0x6]=&dpix_ret0;
	m_dpix_n[7][0x7]=&dpix_ret0;
	m_dpix_n[7][0x8]=&dpix_ret0;
	m_dpix_n[7][0x9]=&dpix_ret0;
	m_dpix_n[7][0xa]=&dpix_ret0;
	m_dpix_n[7][0xb]=&dpix_ret0;
	m_dpix_n[7][0xc]=&dpix_ret0;
	m_dpix_n[7][0xd]=&dpix_ret0;
	m_dpix_n[7][0xe]=&dpix_ret0;
	m_dpix_n[7][0xf]=&dpix_ret0;

	f3_alpha_set_level();
}

static inline __attribute__((always_inline)) void f3_alpha_blend32_s_loc(INT32 alphas, UINT32 s, UINT32 &dval)
{
	UINT32 a = (UINT32)alphas;
	UINT32 rb = (((s & 0x00ff00ffu) * a) >> 8) & 0x00ff00ffu;
	UINT32 g  = (((s & 0x0000ff00u) * a) >> 8) & 0x0000ff00u;
	dval = rb | g;
}

static inline __attribute__((always_inline)) void f3_alpha_blend32_d_loc(INT32 alphas, UINT32 s, UINT32 &dval)
{
	UINT32 a = (UINT32)alphas;
	UINT32 d = dval;
	UINT32 rb = (d & 0x00ff00ffu) + ((((s & 0x00ff00ffu) * a) >> 8) & 0x00ff00ffu);
	UINT32 g  = (d & 0x0000ff00u) + ((((s & 0x0000ff00u) * a) >> 8) & 0x0000ff00u);
	UINT32 sat_rb = ((rb & 0x01000100u) >> 8) * 0xffu;
	UINT32 sat_g  = ((g  & 0x00010000u) >> 8) * 0xffu;
	dval = ((rb | sat_rb) & 0x00ff00ffu) | ((g | sat_g) & 0x0000ff00u);
}

static inline __attribute__((always_inline)) void dpix_1_sprite_loc(UINT32 s_pix, UINT8 pval, UINT32 &dval)
{
	if (s_pix) {
		INT32 a = m_alpha_1_lut[pval >> 4];
		if (a >= 0) f3_alpha_blend32_d_loc(a, s_pix, dval);
	}
}

static inline __attribute__((always_inline)) void dpix_bg_loc(UINT32 bgcolor, UINT8 pval, UINT32 &dval)
{
	UINT8 p = pval >> 4;
	if (!p) dval = bgcolor;
	else {
		INT32 a = m_alpha_1_lut[p];
		if (a >= 0) f3_alpha_blend32_d_loc(a, bgcolor, dval);
	}
}

static inline __attribute__((always_inline)) INT32 f3_dpix_eval(UINT8 mode, UINT32 s_pix, UINT8 tval, UINT8 &pval, UINT32 &dval)
{
	if (mode >= 6) {
		UINT8 tr2 = tval & 1;
		if (mode == 6) {
			if (tr2 == m_tr_2b) mode = 4;
			else if (tr2 == m_tr_2a) mode = 2;
			else return 0;
		} else {
			if (tr2 == m_tr_3b) mode = 5;
			else if (tr2 == m_tr_3a) mode = 3;
			else return 0;
		}
	}
	const F3AlphaOp e = m_alpha_op[mode][pval >> 4];
	if (e.op <= 2) {
		if (e.op == 2) dval = s_pix;
		return e.op != 0;
	}
	if (e.op == 3) {
		if (s_pix) f3_alpha_blend32_s_loc(e.alpha, s_pix, dval);
		else dval = 0;
	} else {
		if (s_pix) f3_alpha_blend32_d_loc(e.alpha, s_pix, dval);
	}
	if (e.pdest) { pval |= e.pdest; return 0; }
	return 1;
}

/******************************************************************************/

#define GET_PIXMAP_POINTER(pf_num) \
{ \
	const struct f3_playfield_line_inf *line_tmp=line_t[pf_num]; \
	m_src##pf_num=line_tmp->src[y]; \
	m_src_s##pf_num=line_tmp->src_s[y]; \
	m_src_e##pf_num=line_tmp->src_e[y]; \
	m_tsrc##pf_num=line_tmp->tsrc[y]; \
	m_tsrc_s##pf_num=line_tmp->tsrc_s[y]; \
	m_x_count##pf_num=line_tmp->x_count[y]; \
	m_x_zoom##pf_num=line_tmp->x_zoom[y]; \
	m_clip_al##pf_num=line_tmp->clip_in[y]&0xffff; \
	m_clip_ar##pf_num=line_tmp->clip_in[y]>>16; \
	m_clip_bl##pf_num=line_tmp->clip_ex[y]&0xffff; \
	m_clip_br##pf_num=line_tmp->clip_ex[y]>>16; \
	m_pal_add[pf_num] = line_tmp->pal_add[y]; \
}

#define CULC_PIXMAP_POINTER(pf_num) \
{ \
	m_x_count##pf_num += m_x_zoom##pf_num; \
	if(m_x_count##pf_num>>16) \
	{ \
		m_x_count##pf_num &= 0xffff; \
		m_src##pf_num++; \
		m_tsrc##pf_num++; \
		if(m_src##pf_num==m_src_e##pf_num) {m_src##pf_num=m_src_s##pf_num; m_tsrc##pf_num=m_tsrc_s##pf_num;} \
	} \
}

#define UPDATE_PIXMAP_SP(pf_num)	\
if(cx>=clip_als && cx<clip_ars-1 && !(cx>=clip_bls && cx<clip_brs)) \
	{ \
		sprite_pri=sprite[pf_num]&m_pval; \
		if(sprite_pri) \
		{ \
			if(sprite[pf_num]&0x100) break; \
			if(!m_dpix_sp[sprite_pri]) \
			{ \
				if(!(m_pval&0xf0)) break; \
				else {dpix_1_sprite(*dsti);*dsti=m_dval;break;} \
			} \
			if((*m_dpix_sp[sprite_pri][m_pval>>4])(*dsti)) {*dsti=m_dval;break;} \
		} \
	}

#define UPDATE_PIXMAP_LP(pf_num) \
	if (cx>=m_clip_al##pf_num && cx<m_clip_ar##pf_num-1 && !(cx>=m_clip_bl##pf_num && cx<m_clip_br##pf_num)) 	\
	{ \
		m_tval=*m_tsrc##pf_num; \
		if(m_tval&0xf0) \
			if((*m_dpix_lp[pf_num][m_pval>>4])(clut[(*m_src##pf_num + m_pal_add[pf_num]) & 0x1fff])) {*dsti=m_dval;break;} \
	}


struct F3UnitLayers {
	const UINT16 *ss[5];
	const UINT8  *tss[5];
	UINT32 x0[5];
	UINT32 xc0[5];
	UINT32 xz[5];
	UINT32 mk[5];
	INT32  pa[5];
	UINT8  lm[5];
	INT32  sp[6];
};

static __attribute__((noinline)) void f3_span_opaque(
	UINT32 *dsti, const UINT8 *dstp, const UINT32 *clut, UINT32 bgcolor,
	INT32 xs, INT32 xe, INT32 n_layers, const F3UnitLayers *L)
{
#define F3_OP_STEP(k) \
	if (pval & sp##k) continue; \
	{ UINT32 idx = (x0_##k + (UINT32)cx) & mk_##k; \
	  if (tss_##k[idx] & 0xf0) { dsti[cx] = clut[(ss_##k[idx] + pa_##k) & 0x1fff]; continue; } }

	switch (n_layers) {
		case 5: {
			const UINT16 *ss_0 = L->ss[0], *ss_1 = L->ss[1], *ss_2 = L->ss[2], *ss_3 = L->ss[3], *ss_4 = L->ss[4];
			const UINT8  *tss_0 = L->tss[0], *tss_1 = L->tss[1], *tss_2 = L->tss[2], *tss_3 = L->tss[3], *tss_4 = L->tss[4];
			const UINT32 x0_0 = L->x0[0], x0_1 = L->x0[1], x0_2 = L->x0[2], x0_3 = L->x0[3], x0_4 = L->x0[4];
			const UINT32 mk_0 = L->mk[0], mk_1 = L->mk[1], mk_2 = L->mk[2], mk_3 = L->mk[3], mk_4 = L->mk[4];
			const INT32  pa_0 = L->pa[0], pa_1 = L->pa[1], pa_2 = L->pa[2], pa_3 = L->pa[3], pa_4 = L->pa[4];
			const UINT8  sp0 = (UINT8)L->sp[0], sp1 = (UINT8)L->sp[1], sp2 = (UINT8)L->sp[2], sp3 = (UINT8)L->sp[3], sp4 = (UINT8)L->sp[4], sp5 = (UINT8)L->sp[5];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval == 0xff) continue;
				F3_OP_STEP(0) F3_OP_STEP(1) F3_OP_STEP(2) F3_OP_STEP(3) F3_OP_STEP(4)
				if (!(pval & sp5)) dsti[cx] = bgcolor;
			}
			break;
		}
		case 4: {
			const UINT16 *ss_0 = L->ss[0], *ss_1 = L->ss[1], *ss_2 = L->ss[2], *ss_3 = L->ss[3];
			const UINT8  *tss_0 = L->tss[0], *tss_1 = L->tss[1], *tss_2 = L->tss[2], *tss_3 = L->tss[3];
			const UINT32 x0_0 = L->x0[0], x0_1 = L->x0[1], x0_2 = L->x0[2], x0_3 = L->x0[3];
			const UINT32 mk_0 = L->mk[0], mk_1 = L->mk[1], mk_2 = L->mk[2], mk_3 = L->mk[3];
			const INT32  pa_0 = L->pa[0], pa_1 = L->pa[1], pa_2 = L->pa[2], pa_3 = L->pa[3];
			const UINT8  sp0 = (UINT8)L->sp[0], sp1 = (UINT8)L->sp[1], sp2 = (UINT8)L->sp[2], sp3 = (UINT8)L->sp[3], sp4 = (UINT8)L->sp[4];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval == 0xff) continue;
				F3_OP_STEP(0) F3_OP_STEP(1) F3_OP_STEP(2) F3_OP_STEP(3)
				if (!(pval & sp4)) dsti[cx] = bgcolor;
			}
			break;
		}
		case 3: {
			const UINT16 *ss_0 = L->ss[0], *ss_1 = L->ss[1], *ss_2 = L->ss[2];
			const UINT8  *tss_0 = L->tss[0], *tss_1 = L->tss[1], *tss_2 = L->tss[2];
			const UINT32 x0_0 = L->x0[0], x0_1 = L->x0[1], x0_2 = L->x0[2];
			const UINT32 mk_0 = L->mk[0], mk_1 = L->mk[1], mk_2 = L->mk[2];
			const INT32  pa_0 = L->pa[0], pa_1 = L->pa[1], pa_2 = L->pa[2];
			const UINT8  sp0 = (UINT8)L->sp[0], sp1 = (UINT8)L->sp[1], sp2 = (UINT8)L->sp[2], sp3 = (UINT8)L->sp[3];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval == 0xff) continue;
				F3_OP_STEP(0) F3_OP_STEP(1) F3_OP_STEP(2)
				if (!(pval & sp3)) dsti[cx] = bgcolor;
			}
			break;
		}
		case 2: {
			const UINT16 *ss_0 = L->ss[0], *ss_1 = L->ss[1];
			const UINT8  *tss_0 = L->tss[0], *tss_1 = L->tss[1];
			const UINT32 x0_0 = L->x0[0], x0_1 = L->x0[1];
			const UINT32 mk_0 = L->mk[0], mk_1 = L->mk[1];
			const INT32  pa_0 = L->pa[0], pa_1 = L->pa[1];
			const UINT8  sp0 = (UINT8)L->sp[0], sp1 = (UINT8)L->sp[1], sp2 = (UINT8)L->sp[2];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval == 0xff) continue;
				F3_OP_STEP(0) F3_OP_STEP(1)
				if (!(pval & sp2)) dsti[cx] = bgcolor;
			}
			break;
		}
		case 1: {
			const UINT16 *ss_0 = L->ss[0];
			const UINT8  *tss_0 = L->tss[0];
			const UINT32 x0_0 = L->x0[0];
			const UINT32 mk_0 = L->mk[0];
			const INT32  pa_0 = L->pa[0];
			const UINT8  sp0 = (UINT8)L->sp[0], sp1 = (UINT8)L->sp[1];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval == 0xff) continue;
				F3_OP_STEP(0)
				if (!(pval & sp1)) dsti[cx] = bgcolor;
			}
			break;
		}
		default: {
			const UINT8 sp0 = (UINT8)L->sp[0];
			for (INT32 cx = xs; cx < xe; cx++) {
				UINT8 pval = dstp[cx];
				if (pval != 0xff && !(pval & sp0)) dsti[cx] = bgcolor;
			}
			break;
		}
	}
#undef F3_OP_STEP
}

static __attribute__((noinline)) void f3_span_zoom_opaque(
	UINT32 *dsti, const UINT8 *dstp, const UINT32 *clut, UINT32 bgcolor,
	INT32 xs, INT32 xe, INT32 n_layers, const F3UnitLayers *L)
{
	const UINT8 sp_last = (UINT8)L->sp[n_layers];
	for (INT32 cx = xs; cx < xe; cx++) {
		UINT8 pval = dstp[cx];
		if (pval == 0xff) continue;
		INT32 done = 0;
		for (INT32 k = 0; k < n_layers; k++) {
			if (pval & (UINT8)L->sp[k]) { done = 1; break; }
			UINT32 idx = (L->x0[k] + ((L->xc0[k] + (UINT32)cx * L->xz[k]) >> 16)) & L->mk[k];
			if (L->tss[k][idx] & 0xf0) {
				dsti[cx] = clut[(L->ss[k][idx] + L->pa[k]) & 0x1fff];
				done = 1; break;
			}
		}
		if (!done && !(pval & sp_last)) dsti[cx] = bgcolor;
	}
}

static __attribute__((noinline)) void f3_span_alpha(
	UINT32 *dsti, const UINT8 *dstp, const UINT32 *clut, UINT32 bgcolor,
	INT32 xs, INT32 xe, INT32 n_layers, const F3UnitLayers *L, const UINT8 *sp_mode, INT32 unit_zoom)
{
	const INT32 sp_last = L->sp[n_layers];
	if (unit_zoom) {
		for (INT32 cx = xs; cx < xe; cx++)
		{
			UINT8 pval = dstp[cx];
			if (pval == 0xff) continue;
			const UINT8 sp_bits = pval & 0x0fu;
			UINT32 dval = 0;
			INT32 done = 0;

			for (INT32 k = 0; k < n_layers; k++) {
				if (sp_bits) {
					INT32 spk = L->sp[k];
					UINT8 sp_pri = (UINT8)(spk & sp_bits);
					if (sp_pri) {
						if (spk & 0x100) { done = 1; break; }
						UINT8 sm = sp_mode[sp_pri];
						if (sm == 0xff) {
							if (!(pval & 0xf0)) { done = 1; break; }
							dpix_1_sprite_loc(dsti[cx], pval, dval);
							dsti[cx] = dval;
							done = 1; break;
						}
						if (f3_dpix_eval(sm, dsti[cx], 0, pval, dval)) { dsti[cx] = dval; done = 1; break; }
					}
				}
				UINT8 lm = L->lm[k];
				if (lm != 0xff) {
					UINT32 idx = (L->x0[k] + (UINT32)cx) & L->mk[k];
					UINT8 tv = L->tss[k][idx];
					if (tv & 0xf0) {
						UINT32 spix = clut[(L->ss[k][idx] + L->pa[k]) & 0x1fff];
						if (lm == 0 || (lm == 1 && !(pval & 0xf0))) { dsti[cx] = spix; done = 1; break; }
						if (f3_dpix_eval(lm, spix, tv, pval, dval)) { dsti[cx] = dval; done = 1; break; }
					}
				}
			}

			if (!done) {
				if (sp_bits) {
					UINT8 sp_pri = (UINT8)(sp_last & sp_bits);
					if (sp_pri) {
						if (sp_last & 0x100) continue;
						UINT8 sm = sp_mode[sp_pri];
						if (sm == 0xff) {
							if (!(pval & 0xf0)) continue;
							dpix_1_sprite_loc(dsti[cx], pval, dval);
							dsti[cx] = dval;
							continue;
						}
						if (f3_dpix_eval(sm, dsti[cx], 0, pval, dval)) { dsti[cx] = dval; continue; }
					}
				}
				if (!bgcolor) {
					if (!(pval & 0xf0)) { dsti[cx] = 0; continue; }
				} else {
					dpix_bg_loc(bgcolor, pval, dval);
				}
				dsti[cx] = dval;
			}
		}
	} else {
		for (INT32 cx = xs; cx < xe; cx++)
		{
			UINT8 pval = dstp[cx];
			if (pval == 0xff) continue;
			const UINT8 sp_bits = pval & 0x0fu;
			UINT32 dval = 0;
			INT32 done = 0;

			for (INT32 k = 0; k < n_layers; k++) {
				if (sp_bits) {
					INT32 spk = L->sp[k];
					UINT8 sp_pri = (UINT8)(spk & sp_bits);
					if (sp_pri) {
						if (spk & 0x100) { done = 1; break; }
						UINT8 sm = sp_mode[sp_pri];
						if (sm == 0xff) {
							if (!(pval & 0xf0)) { done = 1; break; }
							dpix_1_sprite_loc(dsti[cx], pval, dval);
							dsti[cx] = dval;
							done = 1; break;
						}
						if (f3_dpix_eval(sm, dsti[cx], 0, pval, dval)) { dsti[cx] = dval; done = 1; break; }
					}
				}
				UINT8 lm = L->lm[k];
				if (lm != 0xff) {
					UINT32 idx = (L->x0[k] + ((L->xc0[k] + (UINT32)cx * L->xz[k]) >> 16)) & L->mk[k];
					UINT8 tv = L->tss[k][idx];
					if (tv & 0xf0) {
						UINT32 spix = clut[(L->ss[k][idx] + L->pa[k]) & 0x1fff];
						if (lm == 0 || (lm == 1 && !(pval & 0xf0))) { dsti[cx] = spix; done = 1; break; }
						if (f3_dpix_eval(lm, spix, tv, pval, dval)) { dsti[cx] = dval; done = 1; break; }
					}
				}
			}

			if (!done) {
				if (sp_bits) {
					UINT8 sp_pri = (UINT8)(sp_last & sp_bits);
					if (sp_pri) {
						if (sp_last & 0x100) continue;
						UINT8 sm = sp_mode[sp_pri];
						if (sm == 0xff) {
							if (!(pval & 0xf0)) continue;
							dpix_1_sprite_loc(dsti[cx], pval, dval);
							dsti[cx] = dval;
							continue;
						}
						if (f3_dpix_eval(sm, dsti[cx], 0, pval, dval)) { dsti[cx] = dval; continue; }
					}
				}
				if (!bgcolor) {
					if (!(pval & 0xf0)) { dsti[cx] = 0; continue; }
				} else {
					dpix_bg_loc(bgcolor, pval, dval);
				}
				dsti[cx] = dval;
			}
		}
	}
}

static inline void f3_add_edge(INT32 *edges, INT32 &ne, INT32 v, INT32 xsize)
{
	if (v <= 0 || v >= xsize) return;
	for (INT32 i = 0; i < ne; i++) {
		if (edges[i] == v) return;
	}
	edges[ne++] = v;
}

static __attribute__((noinline)) void f3_line_clipped_span(
	UINT32 *dsti, const UINT8 *dstp, const UINT32 *clut, UINT32 bgcolor,
	INT32 xsize, INT32 n_layers, INT32 alpha, INT32 unit_zoom, const F3UnitLayers *L, const UINT8 *sp_mode,
	UINT16 clip_als, UINT16 clip_ars, UINT16 clip_bls, UINT16 clip_brs,
	const UINT16 *cal, const UINT16 *car, const UINT16 *cbl, const UINT16 *cbr)
{
	if (n_layers < 0 || n_layers > 5) return;
	INT32 edges[32];
	INT32 ne = 0;
	edges[ne++] = 0;
	edges[ne++] = xsize;
	f3_add_edge(edges, ne, (INT32)clip_als, xsize);
	f3_add_edge(edges, ne, (INT32)clip_ars - 1, xsize);
	f3_add_edge(edges, ne, (INT32)clip_bls, xsize);
	f3_add_edge(edges, ne, (INT32)clip_brs, xsize);
	for (INT32 k = 0; k < n_layers; k++) {
		f3_add_edge(edges, ne, (INT32)cal[k], xsize);
		f3_add_edge(edges, ne, (INT32)car[k] - 1, xsize);
		f3_add_edge(edges, ne, (INT32)cbl[k], xsize);
		f3_add_edge(edges, ne, (INT32)cbr[k], xsize);
	}
	for (INT32 i = 1; i < ne; i++) {
		INT32 key = edges[i], j = i - 1;
		while (j >= 0 && edges[j] > key) { edges[j + 1] = edges[j]; j--; }
		edges[j + 1] = key;
	}

	for (INT32 e = 0; e < ne - 1; e++) {
		INT32 xs = edges[e], xe = edges[e + 1];
		INT32 sp_ok = (xs >= (INT32)clip_als && xs < (INT32)clip_ars - 1 && !(xs >= (INT32)clip_bls && xs < (INT32)clip_brs));

		if (!alpha) {
			F3UnitLayers S;
			INT32 out = 0;
			INT32 span_unit = 1;
			S.sp[0] = sp_ok ? L->sp[0] : 0;
			for (INT32 k = 0; k < n_layers; k++) {
				INT32 vis = (xs >= (INT32)cal[k] && xs < (INT32)car[k] - 1 && !(xs >= (INT32)cbl[k] && xs < (INT32)cbr[k]));
				if (vis) {
					S.ss[out]  = L->ss[k];
					S.tss[out] = L->tss[k];
					S.x0[out]  = L->x0[k];
					S.xc0[out] = L->xc0[k];
					S.xz[out]  = L->xz[k];
					S.mk[out]  = L->mk[k];
					S.pa[out]  = L->pa[k];
					if (S.xz[out] != 0x10000u) span_unit = 0;
					out++;
					S.sp[out] = sp_ok ? L->sp[k + 1] : 0;
				} else {
					if (sp_ok) S.sp[out] |= L->sp[k + 1];
				}
			}
			if (span_unit) f3_span_opaque(dsti, dstp, clut, bgcolor, xs, xe, out, &S);
			else           f3_span_zoom_opaque(dsti, dstp, clut, bgcolor, xs, xe, out, &S);
		} else {
			F3UnitLayers S = *L;
			INT32 span_unit = unit_zoom;
			if (!sp_ok) {
				for (INT32 k = 0; k <= n_layers; k++) S.sp[k] = 0;
			}
			for (INT32 k = 0; k < n_layers; k++) {
				INT32 vis = (xs >= (INT32)cal[k] && xs < (INT32)car[k] - 1 && !(xs >= (INT32)cbl[k] && xs < (INT32)cbr[k]));
				if (!vis) S.lm[k] = 0xff;
			}
			f3_span_alpha(dsti, dstp, clut, bgcolor, xs, xe, n_layers, &S, sp_mode, span_unit);
		}
	}
}

static void draw_scanlines(INT32 xsize,INT16 *draw_line_num,
							const struct f3_playfield_line_inf **line_t,
							const INT32 *sprite,
							UINT32 orient,
							INT32 skip_layer_num,
							INT32 alpha,
							const UINT8 lp_mode[5],
							const UINT8 sp_mode[16])
{
	const UINT32 *clut = TaitoPalette;
	const UINT32 bgcolor = clut[0];
	const INT32 x = 46;
	const INT32 n_layers = 5 - skip_layer_num;

	INT32 yadv = 512;
	INT32 yadvp = 1024;
	INT32 i = 0, y = draw_line_num[0];
	INT32 ty = y;

#if 1
	if (orient & ORIENTATION_FLIP_Y)
	{
		ty = 512 - 1 - ty;
		yadv = -yadv;
		yadvp = -yadvp;
	}
#endif

	UINT8 *dstp0 = TaitoPriorityMap + (ty * 1024) + x;
	UINT32 *dsti0 = output_bitmap + (ty * 512) + x;

	while (1)
	{
		UINT16 clip_als = m_sa_line_inf[0].sprite_clip_in[y] & 0xffff;
		UINT16 clip_ars = m_sa_line_inf[0].sprite_clip_in[y] >> 16;
		UINT16 clip_bls = m_sa_line_inf[0].sprite_clip_ex[y] & 0xffff;
		UINT16 clip_brs = m_sa_line_inf[0].sprite_clip_ex[y] >> 16;

		INT32 no_clip = (clip_als == 0 && (INT32)clip_ars > xsize && (clip_bls >= clip_brs || (INT32)clip_bls >= xsize));
		INT32 unit_zoom = 1;

		F3UnitLayers L;
		UINT16 cal[5] = {0}, car[5] = {0}, cbl[5] = {0}, cbr[5] = {0};

		for (INT32 k = 0; k < n_layers; k++) {
			INT32 src_k = skip_layer_num + k;
			const struct f3_playfield_line_inf *lt = line_t[src_k];
			UINT16 *s_k  = lt->src[y];
			UINT16 *ss_k = lt->src_s[y];
			UINT16 *se_k = lt->src_e[y];
			cal[k] = lt->clip_in[y] & 0xffff;
			car[k] = lt->clip_in[y] >> 16;
			cbl[k] = lt->clip_ex[y] & 0xffff;
			cbr[k] = lt->clip_ex[y] >> 16;

			UINT32 span = (UINT32)(se_k - ss_k);
			L.ss[k]  = ss_k;
			L.tss[k] = lt->tsrc_s[y];
			L.x0[k]  = (UINT32)(s_k - ss_k);
			L.xc0[k] = lt->x_count[y] & 0xffffu;
			L.xz[k]  = lt->x_zoom[y];
			L.mk[k]  = span - 1u;
			L.pa[k]  = lt->pal_add[y];
			L.lm[k]  = lp_mode[src_k];
			L.sp[k]  = sprite[src_k];

			if (L.xz[k] != 0x10000u) unit_zoom = 0;
			if (cal[k] != 0 || (INT32)car[k] <= xsize || (cbl[k] < cbr[k] && (INT32)cbl[k] < xsize)) no_clip = 0;
		}
		L.sp[n_layers] = sprite[5];

		if (no_clip) {
			if (!alpha) {
				if (unit_zoom) {
					f3_span_opaque(dsti0, dstp0, clut, bgcolor, 0, xsize, n_layers, &L);
				} else {
					f3_span_zoom_opaque(dsti0, dstp0, clut, bgcolor, 0, xsize, n_layers, &L);
				}
			} else {
				f3_span_alpha(dsti0, dstp0, clut, bgcolor, 0, xsize, n_layers, &L, sp_mode, unit_zoom);
			}
		} else {
			f3_line_clipped_span(dsti0, dstp0, clut, bgcolor, xsize, n_layers, alpha, unit_zoom, &L, sp_mode,
				clip_als, clip_ars, clip_bls, clip_brs, cal, car, cbl, cbr);
		}

		i++;
		if (draw_line_num[i] < 0) break;
		if (draw_line_num[i] == y + 1)
		{
			dsti0 += yadv;
			dstp0 += yadvp;
			y++;
		}
		else
		{
			dsti0 += (draw_line_num[i] - y) * yadv;
			dstp0 += (draw_line_num[i] - y) * yadvp;
			y = draw_line_num[i];
		}
	}
}
#undef GET_PIXMAP_POINTER
#undef CULC_PIXMAP_POINTER

static void visible_tile_check(
						struct f3_playfield_line_inf *line_t,
						INT32 line,
						UINT32 x_index_fx,UINT32 y_index,
						UINT16 *f3_pf_data_n)
{
	UINT16 *pf_base;
	INT32 i,trans_all,tile_index,tile_num;
	INT32 alpha_type,alpha_mode;
	INT32 opaque_all;
	INT32 total_elements;

	alpha_mode=line_t->alpha_mode[line];
	if(!alpha_mode) return;

	total_elements = TaitoCharModulo; // iq_132

	tile_index=x_index_fx>>16;
	tile_num=(((line_t->x_zoom[line]*320+(x_index_fx & 0xffff)+0xffff)>>16)+(tile_index%16)+15)/16;
	tile_index/=16;

	if (flipscreen)
	{
		pf_base=f3_pf_data_n+((31-(y_index/16))<<m_twidth_mask_bit);
		tile_index=(m_twidth_mask-tile_index)-tile_num+1;
	}
	else pf_base=f3_pf_data_n+((y_index/16)<<m_twidth_mask_bit);

	trans_all=1;
	opaque_all=1;
	alpha_type=0;
	for(i=0;i<tile_num;i++)
	{
		UINT32 tile=(BURN_ENDIAN_SWAP_INT16(pf_base[(tile_index*2+0)&m_twidth_mask])<<16)|(BURN_ENDIAN_SWAP_INT16(pf_base[(tile_index*2+1)&m_twidth_mask]));
		UINT8  extra_planes = (tile>>(16+10)) & 3;
		if(tile&0xffff)
		{
			trans_all=0;
			if(opaque_all)
			{
				UINT32 tcode = tile & 0xffffu;
				if (tcode >= (UINT32)total_elements) tcode %= (UINT32)total_elements;
				if(tile_opaque_pf[extra_planes][tcode]!=1) opaque_all=0;
			}

			if(alpha_mode==1)
			{
				if(!opaque_all) return;
			}
			else
			{
				if(alpha_type!=3)
				{
					if((tile>>(16+9))&1) alpha_type|=2;
					else                 alpha_type|=1;
				}
				else if(!opaque_all) break;
			}
		}
		else if(opaque_all) opaque_all=0;

		tile_index++;
	}

	if(trans_all)   {line_t->alpha_mode[line]=0;return;}

	if(alpha_mode>1)
	{
		line_t->alpha_mode[line]|=alpha_type<<4;
	}

	if(opaque_all)
		line_t->alpha_mode[line]|=0x80;
}

#define min(a,b) (((a)<(b))?(a):(b))
#define max(a,b) (((a)>(b))?(a):(b))

#define calc_clip(p) { \
	clipl = max(sa_line->clip_l[p][y], clipl); \
	clipr = min(sa_line->clip_r[p][y], clipr); \
	};

#define calc_clip_inv(p) { \
	clipl = min(sa_line->clip_l[p][y], clipl); \
	clipr = max(sa_line->clip_r[p][y], clipr); \
	};

static void calculate_clip(INT32 y, UINT16 pri, UINT32 *clip_in, UINT32 *clip_ex, INT32 *line_enable)
{
	const f3_spritealpha_line_inf *sa_line = &m_sa_line_inf[0];

	/* landmakr and quizhuhu use clip planes 2 and 3,
	   commandw enables all clip planes.
	   only up to 2 valid clips ever used in existing games? */
	UINT16 normal_planes = (pri >> 8) & (pri >> 4);
	UINT16 invert_planes = (pri >> 8) & ~(pri >> 4);
	// when bit 0x1000 set, invert bit ON is normal clip, OFF is inverted
	if (pri & 0x1000) {
		UINT16 temp = normal_planes;
		normal_planes = invert_planes;
		invert_planes = temp;
	}

	INT16 clipl = 0, clipr = 0x7fff;

	if (normal_planes & 0x01) { calc_clip(0); };
	if (normal_planes & 0x02) { calc_clip(1); };
	if (normal_planes & 0x04) { calc_clip(2); };
	if (normal_planes & 0x08) { calc_clip(3); };
	if (clipl > clipr)
		*line_enable = 0;
	else
		*clip_in = clipl | (clipr << 16);

	// reset temp clip sides for the inverted/excluded window
	clipl = 0x7fff; clipr = 0;
	if (invert_planes & 0x01) { calc_clip_inv(0); };
	if (invert_planes & 0x02) { calc_clip_inv(1); };
	if (invert_planes & 0x04) { calc_clip_inv(2); };
	if (invert_planes & 0x08) { calc_clip_inv(3); };
	if (clipl > clipr)
		*clip_ex = 0;
	else
		*clip_ex = clipl | (clipr << 16);
}

#undef min
#undef max
#undef calc_clip
#undef calc_clip_inv

static void get_line_ram_info(INT32 which_map, INT32 sx, INT32 sy, INT32 pos, UINT16 *f3_pf_data_n)
{
	UINT16 *m_f3_line_ram = (UINT16*)TaitoF3LineRAM;
	struct f3_playfield_line_inf *line_t=&m_pf_line_inf[pos];

	INT32 y,y_start,y_end,y_inc;
	INT32 line_base,zoom_base,col_base,pri_base,pal_add_base,inc;

	INT32 line_enable;
	INT32 colscroll=0,x_offset=0,line_zoom=0;
	UINT32 _y_zoom[256];
	UINT16 pri=0, pal_add = 0;
	INT32 bit_select=1<<pos;

	INT32 _colscroll[256];
	UINT32 _x_offset[256];
	INT32 y_index_fx;

	sx+=((46<<16));

	if (flipscreen)
	{
		line_base=0xa1fe + (pos*0x200);
		zoom_base=0x81fe;// + (pos*0x200);
		col_base =0x41fe + (pos*0x200);
		pri_base =0xb1fe + (pos*0x200);
		pal_add_base = 0x91fe + (pos << 9);
		inc=-2;
		y_start=255;
		y_end=-1;
		y_inc=-1;

		if (extended_layers)    sx=-sx+(((188-512)&0xffff)<<16); else sx=-sx+(188<<16); /* Adjust for flipped scroll position */
		y_index_fx=-sy-(256<<16); /* Adjust for flipped scroll position */
	}
	else
	{
		line_base=0xa000 + (pos*0x200);
		zoom_base=0x8000;// + (pos*0x200);
		col_base =0x4000 + (pos*0x200);
		pri_base =0xb000 + (pos*0x200);
		pal_add_base = 0x9000 + (pos << 9);
		inc=2;
		y_start=0;
		y_end=256;
		y_inc=1;

		y_index_fx=sy;
	}

	UINT16* pfdata = f3_pf_data_n;
	y=y_start;

	while(y!=y_end)
	{
		/* The zoom, column and row values can latch according to control ram */
		{
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x600+(y)])&bit_select)
				x_offset=(BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[line_base/2])&0xffff)<<10;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x700+(y)])&bit_select)
				pri=BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[pri_base/2])&0xffff;

			// Zoom for playfields 1 & 3 is interleaved, as is the latch select
			switch (pos)
			{
				case 0:
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&bit_select)
						line_zoom=BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x000)/2])&0xffff;
					break;
				case 1:
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&0x2)
						line_zoom=((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x200)/2])&0xffff)&0xff00) | (line_zoom&0x00ff);
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&0x8)
						line_zoom=((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x600)/2])&0xffff)&0x00ff) | (line_zoom&0xff00);
					break;
				case 2:
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&bit_select)
						line_zoom=BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x400)/2])&0xffff;
					break;
				case 3:
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&0x8)
						line_zoom=((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x600)/2])&0xffff)&0xff00) | (line_zoom&0x00ff);
					if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x400+(y)])&0x2)
						line_zoom=((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(zoom_base+0x200)/2])&0xffff)&0x00ff) | (line_zoom&0xff00);
					break;
				default:
					break;
			}

			// Column scroll only affects playfields 2 & 3
			if (pos>=2 && BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x000+(y)])&bit_select)
				colscroll=(BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[col_base/2])>> 0)&0x3ff;

			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x500 + y]) & bit_select)
				pal_add = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[pal_add_base / 2]) & 0x1ff) * 16;
		}

		if (!pri || (!flipscreen && y<24) || (flipscreen && y>231) ||
			(pri&0xc000)==0xc000 || !(pri&0x2000)/**/)
			line_enable=0;
		else if(pri&0x4000) //alpha1
			line_enable=2;
		else if(pri&0x8000) //alpha2
			line_enable=3;
		else if((pri&0x3000) && (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x6230/2]) != 0)  && (pos == 2) &&
				(((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x6200/2) + (y)]) >> 4) & 0xf) != 0xb) &&
				(BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x6200/2) + (y)]) != 0x7777) && (f3_game == EACTION2))
		{
			line_enable=0x22;
		}
		else
			line_enable=1;

		_colscroll[y]=colscroll;
		_x_offset[y]=(x_offset&0xffff0000) - (x_offset&0x0000ffff);
		_y_zoom[y] = (line_zoom&0xff) << 9;

		/* Evaluate clipping */
		if (pri & 0x0f00)
		{
			//fast path todo - remove line enable
			calculate_clip(y, pri & 0x1ff0, &line_t->clip_in[y], &line_t->clip_ex[y], &line_enable);
		}
		else
		{
			/* No clipping */
			line_t->clip_in[y] = 0x7fff0000;
			line_t->clip_ex[y] = 0;
		}

		line_t->x_zoom[y]=0x10000 - (line_zoom&0xff00);
		line_t->alpha_mode[y]=line_enable;
		line_t->pri[y]=pri;
		line_t->pal_add[y] = pal_add;

		zoom_base+=inc;
		line_base+=inc;
		col_base +=inc;
		pri_base +=inc;
		pal_add_base += inc;
		y +=y_inc;
	}

	// ignore the first zoom value from ram and use the default
	_y_zoom[y_start] = 0;
	line_t->x_zoom[y_start] = 0x10000;

	INT32 which_map_orig = which_map;

	UINT8 *pmap = bitmap_flags[which_map];
	//UINT16 * tm = bitmap_layer[which_map];
	UINT16 * tmap = bitmap_layer[which_map];
	INT32 map_width = bitmap_width[which_map];

	UINT32 vtc_prev_row = 0xffffffffu, vtc_prev_x = 0, vtc_prev_z = 0;
	UINT16 *vtc_prev_pf = NULL;
	UINT8 vtc_prev_in = 0, vtc_prev_out = 0;

	y=y_start;
	while(y!=y_end)
	{
		UINT32 x_index_fx;
		UINT32 y_index;

		/* lines with 0x0200 set in column scroll look up in alternate tilemaps
		   playfield 3 2000 -> 4000, playfield 4 3000 -> 5000 (non-extended only?)
		   used by kaiserkn (high scores), kirameki, football games (crowd, goals)

		   there's some seemingly unrelated issue with the timing of y scrolling,
		   causing the pitch to scroll ahead of crowd areas
		*/
		INT32 cs = _colscroll[y];

		if (cs&0x200)
		{
			if (extended_layers == 0)
			{
				if (which_map == 2 || which_map == 3) {
					which_map += 2; // morph 2 -> 4, 3 -> 5
					tmap = bitmap_layer[which_map];
					pmap = bitmap_flags[which_map];
					map_width = bitmap_width[which_map];

					UINT16 *ram = (UINT16*)(TaitoF3PfRAM + (which_map * (0x1000 << extended_layers)));

					f3_pf_data_n = ram;
				}
			}
		}
		else
		{
			which_map = which_map_orig;
			tmap = bitmap_layer[which_map];
			pmap = bitmap_flags[which_map];
			map_width = bitmap_width[which_map];
			f3_pf_data_n = pfdata;
		}

		/* set pixmap pointer */
		UINT16 *srcbitmap = tmap;
		UINT8 *flagsbitmap = pmap;

		if(line_t->alpha_mode[y]!=0)
		{
			UINT16 *src_s;
			UINT8 *tsrc_s;

			x_index_fx = (sx+_x_offset[y]-(10*0x10000)+(10*line_t->x_zoom[y]))&((m_width_mask<<16)|0xffff);
			y_index = ((y_index_fx>>16)+_colscroll[y])&0x1ff;

			/* check tile status (memoized across consecutive scanlines in the same 16-px tile row) */
			{
				UINT32 trow = y_index >> 4;
				UINT8 in_am = line_t->alpha_mode[y];
				if (trow == vtc_prev_row && x_index_fx == vtc_prev_x && line_t->x_zoom[y] == vtc_prev_z &&
				    f3_pf_data_n == vtc_prev_pf && in_am == vtc_prev_in) {
					line_t->alpha_mode[y] = vtc_prev_out;
				} else {
					visible_tile_check(line_t,y,x_index_fx,y_index,f3_pf_data_n);
					vtc_prev_row = trow;
					vtc_prev_x = x_index_fx;
					vtc_prev_z = line_t->x_zoom[y];
					vtc_prev_pf = f3_pf_data_n;
					vtc_prev_in = in_am;
					vtc_prev_out = line_t->alpha_mode[y];
				}
			}

			if ((pos == 1) && ((((BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x6200/2) + (y)])) >> 4) & 0xf) > 0xb)  && (f3_game==EACTION2)) line_t->alpha_mode[y] = 0x22;  //from shmupmame

			/* If clipping enabled for this line have to disable 'all opaque' optimisation */
			if (line_t->clip_in[y] != 0x7fff0000 || line_t->clip_ex[y] != 0)
				line_t->alpha_mode[y]&=~0x80;

			/* set pixmap index */
			line_t->x_count[y]=x_index_fx & 0xffff; // Fractional part
			line_t->src_s[y]=src_s=srcbitmap + (y_index * map_width);
			line_t->src_e[y]=&src_s[m_width_mask+1];
			line_t->src[y]=&src_s[x_index_fx>>16];

			line_t->tsrc_s[y]=tsrc_s=flagsbitmap + (y_index * map_width);
			line_t->tsrc[y]=&tsrc_s[x_index_fx>>16];
		}

		y_index_fx += _y_zoom[y];
		y +=y_inc;
	}
}

static void get_vram_info(INT32 sx, INT32 sy)
{
	UINT16 *m_f3_line_ram = (UINT16*)TaitoF3LineRAM;

	const struct f3_spritealpha_line_inf *sprite_alpha_line_t=&m_sa_line_inf[0];
	struct f3_playfield_line_inf *line_t=&m_pf_line_inf[4];

	INT32 y,y_start,y_end,y_inc;
	INT32 pri_base,inc;

	INT32 line_enable;

	UINT16 pri=0;

	const INT32 vram_width_mask=0x1ff;

	if (flipscreen)
	{
		pri_base =0x73fe;
		inc=-2;
		y_start=255;
		y_end=-1;
		y_inc=-1;
	}
	else
	{
		pri_base =0x7200;
		inc=2;
		y_start=0;
		y_end=256;
		y_inc=1;
	}

	y=y_start;
	while(y!=y_end)
	{
		/* The zoom, column and row values can latch according to control ram */
		{
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x0600/2)+(y)])&0x2)
				pri=(BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[pri_base/2])&0xffff);
		}

		if (!pri || (!flipscreen && y<24) || (flipscreen && y>231) ||
			(pri&0xc000)==0xc000 || !(pri&0x2000)/**/)
			line_enable=0;
		else if(pri&0x4000) //alpha1
			line_enable=2;
		else if(pri&0x8000) //alpha2
			line_enable=3;
		else
			line_enable=1;

		if ((f3_game == ARABIANM || f3_game == GSEEKER) && line_enable)
		{ // force opaque vram & pixel kludge: fixes arabianm missing cutscene text, gseeker missing continue screen april.21&28.2017_dink
			line_enable = 1;
		}

		line_t->pri[y]=pri;

		/* Evaluate clipping */
		if (pri & 0x0f00)
		{
			//fast path todo - remove line enable
			calculate_clip(y, pri & 0x1ff0, &line_t->clip_in[y], &line_t->clip_ex[y], &line_enable);
		}
		else
		{
			/* No clipping */
			line_t->clip_in[y] = 0x7fff0000;
			line_t->clip_ex[y] = 0;
		}

		line_t->x_zoom[y]=0x10000;
		line_t->alpha_mode[y]=line_enable;
		if (line_t->alpha_mode[y]>1)
			line_t->alpha_mode[y]|=0x10;

		pri_base +=inc;
		y +=y_inc;
	}

	sx&=0x1ff;

	/* set pixmap pointer */
	UINT16 *srcbitmap_pixel = bitmap_layer[9];
	UINT8 *flagsbitmap_pixel = bitmap_flags[9];
	UINT16 *srcbitmap_vram = bitmap_layer[8];
	UINT8 *flagsbitmap_vram = bitmap_flags[8];

	y=y_start;
	while(y!=y_end)
	{
		if(line_t->alpha_mode[y]!=0)
		{
			UINT16 *src_s;
			UINT8 *tsrc_s;

			// These bits in control ram indicate whether the line is taken from
			// the VRAM tilemap layer or pixel layer.
			const INT32 usePixelLayer=((sprite_alpha_line_t->sprite_alpha[y]&0xa000)==0xa000);

			/* set pixmap index */
			line_t->x_count[y]=0xffff;
			if (usePixelLayer)
				line_t->src_s[y]=src_s=srcbitmap_pixel + (sy&0xff) * 512;
			else
				line_t->src_s[y]=src_s=srcbitmap_vram + (sy&0x1ff) * 512;
			line_t->src_e[y]=&src_s[vram_width_mask+1];
			line_t->src[y]=&src_s[sx];

			if (usePixelLayer)
				line_t->tsrc_s[y]=tsrc_s=flagsbitmap_pixel + (sy&0xff) * 512;
			else
				line_t->tsrc_s[y]=tsrc_s=flagsbitmap_vram + (sy&0x1ff) * 512;
			line_t->tsrc[y]=&tsrc_s[sx];
		}

		sy++;
		y += y_inc;
	}
}


static void scanline_draw()
{
	INT32 i,j,y,ys,ye;
	INT32 y_start,y_end,y_start_next,y_end_next;
	UINT8 draw_line[256];
	INT16 draw_line_num[256];

	UINT32 rot=0;

	if (flipscreen)
	{
		rot=0;//ORIENTATION_FLIP_Y;
		ys=0;
		ye=232;
	}
	else
	{
		ys=24;
		ye=256;
	}

	y_start=ys;
	y_end=ye;
	memset(draw_line,0,256);

	while(1)
	{
		INT32 pos;
		INT32 pri[5],alpha_mode[5],alpha_mode_flag[5],alpha_level;
		UINT16 sprite_alpha;
		UINT8 sprite_alpha_check;
		UINT8 sprite_alpha_all_2a;
		INT32 spri;
		INT32 alpha;
		INT32 layer_tmp[5];
		struct f3_playfield_line_inf *pf_line_inf = m_pf_line_inf;
		struct f3_spritealpha_line_inf *sa_line_inf = m_sa_line_inf;
		INT32 count_skip_layer=0;
		INT32 sprite[6]={0,0,0,0,0,0};
		const struct f3_playfield_line_inf *line_t[5];


		/* find same status of scanlines */
		pri[0]=pf_line_inf[0].pri[y_start];
		pri[1]=pf_line_inf[1].pri[y_start];
		pri[2]=pf_line_inf[2].pri[y_start];
		pri[3]=pf_line_inf[3].pri[y_start];
		pri[4]=pf_line_inf[4].pri[y_start];
		alpha_mode[0]=pf_line_inf[0].alpha_mode[y_start];
		alpha_mode[1]=pf_line_inf[1].alpha_mode[y_start];
		alpha_mode[2]=pf_line_inf[2].alpha_mode[y_start];
		alpha_mode[3]=pf_line_inf[3].alpha_mode[y_start];
		alpha_mode[4]=pf_line_inf[4].alpha_mode[y_start];
		alpha_level=sa_line_inf[0].alpha_level[y_start];
		spri=sa_line_inf[0].spri[y_start];
		sprite_alpha=sa_line_inf[0].sprite_alpha[y_start];

		draw_line[y_start]=1;
		draw_line_num[i=0]=y_start;
		y_start_next=-1;
		y_end_next=-1;
		for(y=y_start+1;y<y_end;y++)
		{
			if(!draw_line[y])
			{
				if(pri[0]!=pf_line_inf[0].pri[y]) y_end_next=y+1;
				else if(pri[1]!=pf_line_inf[1].pri[y]) y_end_next=y+1;
				else if(pri[2]!=pf_line_inf[2].pri[y]) y_end_next=y+1;
				else if(pri[3]!=pf_line_inf[3].pri[y]) y_end_next=y+1;
				else if(pri[4]!=pf_line_inf[4].pri[y]) y_end_next=y+1;
				else if(alpha_mode[0]!=pf_line_inf[0].alpha_mode[y]) y_end_next=y+1;
				else if(alpha_mode[1]!=pf_line_inf[1].alpha_mode[y]) y_end_next=y+1;
				else if(alpha_mode[2]!=pf_line_inf[2].alpha_mode[y]) y_end_next=y+1;
				else if(alpha_mode[3]!=pf_line_inf[3].alpha_mode[y]) y_end_next=y+1;
				else if(alpha_mode[4]!=pf_line_inf[4].alpha_mode[y]) y_end_next=y+1;
				else if(alpha_level!=sa_line_inf[0].alpha_level[y]) y_end_next=y+1;
				else if(spri!=sa_line_inf[0].spri[y]) y_end_next=y+1;
				else if(sprite_alpha!=sa_line_inf[0].sprite_alpha[y]) y_end_next=y+1;
				else
				{
					draw_line[y]=1;
					draw_line_num[++i]=y;
					continue;
				}

				if(y_start_next<0) y_start_next=y;
			}
		}
		y_end=y_end_next;
		y_start=y_start_next;
		draw_line_num[++i]=-1;

		/* alpha blend */
		alpha_mode_flag[0]=alpha_mode[0]&~3;
		alpha_mode_flag[1]=alpha_mode[1]&~3;
		alpha_mode_flag[2]=alpha_mode[2]&~3;
		alpha_mode_flag[3]=alpha_mode[3]&~3;
		alpha_mode_flag[4]=alpha_mode[4]&~3;
		alpha_mode[0]&=3;
		alpha_mode[1]&=3;
		alpha_mode[2]&=3;
		alpha_mode[3]&=3;
		alpha_mode[4]&=3;
		if( alpha_mode[0]>1 ||
			alpha_mode[1]>1 ||
			alpha_mode[2]>1 ||
			alpha_mode[3]>1 ||
			alpha_mode[4]>1 ||
			(sprite_alpha&0xff) != 0xff  )
		{
			/* set alpha level */
			if(alpha_level!=m_alpha_level_last)
			{
				INT32 al_s,al_d;
				INT32 a=alpha_level;
				INT32 b=(a>>8)&0xf;
				INT32 c=(a>>4)&0xf;
				INT32 d=(a>>0)&0xf;
				a>>=12;

				/* b000 7000 */
				al_s = ( (15-d)*256) / 8;
				al_d = ( (15-b)*256) / 8;
				if(al_s>255) al_s = 255;
				if(al_d>255) al_d = 255;
				m_f3_alpha_level_3as = al_s;
				m_f3_alpha_level_3ad = al_d;
				m_f3_alpha_level_2as = al_d;
				m_f3_alpha_level_2ad = al_s;

				al_s = ( (15-c)*256) / 8;
				al_d = ( (15-a)*256) / 8;
				if(al_s>255) al_s = 255;
				if(al_d>255) al_d = 255;
				m_f3_alpha_level_3bs = al_s;
				m_f3_alpha_level_3bd = al_d;
				m_f3_alpha_level_2bs = al_d;
				m_f3_alpha_level_2bd = al_s;

				f3_alpha_set_level();
				m_alpha_level_last=alpha_level;
			}

			/* set sprite alpha mode */
			sprite_alpha_check=0;
			sprite_alpha_all_2a=1;
			m_dpix_sp[1]=NULL;
			m_dpix_sp[2]=NULL;
			m_dpix_sp[4]=NULL;
			m_dpix_sp[8]=NULL;
			for(i=0;i<4;i++)    /* i = sprite priority offset */
			{
				UINT8 sprite_alpha_mode=(sprite_alpha>>(i*2))&3;
				UINT8 sftbit=1<<i;
				if(sprite_pri_usage&sftbit)
				{
					if(sprite_alpha_mode==1)
					{
						if(m_f3_alpha_level_2as==0 && m_f3_alpha_level_2ad==255)
							sprite_pri_usage&=~sftbit;  // Disable sprite priority block
						else
						{
							m_dpix_sp[sftbit]=m_dpix_n[2];
							sprite_alpha_check|=sftbit;
						}
					}
					else if(sprite_alpha_mode==2)
					{
						if(sprite_alpha&0xff00)
						{
							if(m_f3_alpha_level_3as==0 && m_f3_alpha_level_3ad==255) sprite_pri_usage&=~sftbit;
							else
							{
								m_dpix_sp[sftbit]=m_dpix_n[3];
								sprite_alpha_check|=sftbit;
								sprite_alpha_all_2a=0;
							}
						}
						else
						{
							if(m_f3_alpha_level_3bs==0 && m_f3_alpha_level_3bd==255) sprite_pri_usage&=~sftbit;
							else
							{
								m_dpix_sp[sftbit]=m_dpix_n[5];
								sprite_alpha_check|=sftbit;
								sprite_alpha_all_2a=0;
							}
						}
					}
				}
			}


			/* check alpha level */
			for(i=0;i<5;i++)    /* i = playfield num (pos) */
			{
				INT32 alpha_type = (alpha_mode_flag[i]>>4)&3;

				if(alpha_mode[i]==2)
				{
					if(alpha_type==1)
					{
						//if (m_f3_alpha_level_2as==0   && m_f3_alpha_level_2ad==255 && f3_game == GSEEKER) {
						//	alpha_mode[i]=3; alpha_mode_flag[i] |= 0x80;} /* will display continue screen in gseeker (mt 00026) */
						//else
						if     (m_f3_alpha_level_2as==0   && m_f3_alpha_level_2ad==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_2as==255 && m_f3_alpha_level_2ad==0  ) alpha_mode[i]=1;
					}
					else if(alpha_type==2)
					{
						if     (m_f3_alpha_level_2bs==0   && m_f3_alpha_level_2bd==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_2as==255 && m_f3_alpha_level_2ad==0 &&
								m_f3_alpha_level_2bs==255 && m_f3_alpha_level_2bd==0  ) alpha_mode[i]=1;
					}
					else if(alpha_type==3)
					{
						if     (m_f3_alpha_level_2as==0   && m_f3_alpha_level_2ad==255 &&
								m_f3_alpha_level_2bs==0   && m_f3_alpha_level_2bd==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_2as==255 && m_f3_alpha_level_2ad==0   &&
								m_f3_alpha_level_2bs==255 && m_f3_alpha_level_2bd==0  ) alpha_mode[i]=1;
					}
				}
				else if(alpha_mode[i]==3)
				{
					if(alpha_type==1)
					{
						if     (m_f3_alpha_level_3as==0   && m_f3_alpha_level_3ad==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_3as==255 && m_f3_alpha_level_3ad==0  ) alpha_mode[i]=1;
					}
					else if(alpha_type==2)
					{
						if     (m_f3_alpha_level_3bs==0   && m_f3_alpha_level_3bd==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_3as==255 && m_f3_alpha_level_3ad==0 &&
								m_f3_alpha_level_3bs==255 && m_f3_alpha_level_3bd==0  ) alpha_mode[i]=1;
					}
					else if(alpha_type==3)
					{
						if     (m_f3_alpha_level_3as==0   && m_f3_alpha_level_3ad==255 &&
								m_f3_alpha_level_3bs==0   && m_f3_alpha_level_3bd==255) alpha_mode[i]=0;
						else if(m_f3_alpha_level_3as==255 && m_f3_alpha_level_3ad==0   &&
								m_f3_alpha_level_3bs==255 && m_f3_alpha_level_3bd==0  ) alpha_mode[i]=1;
					}
				}
			}

			if (    (alpha_mode[0]==1 || alpha_mode[0]==2 || !alpha_mode[0]) &&
					(alpha_mode[1]==1 || alpha_mode[1]==2 || !alpha_mode[1]) &&
					(alpha_mode[2]==1 || alpha_mode[2]==2 || !alpha_mode[2]) &&
					(alpha_mode[3]==1 || alpha_mode[3]==2 || !alpha_mode[3]) &&
					(alpha_mode[4]==1 || alpha_mode[4]==2 || !alpha_mode[4]) &&
					sprite_alpha_all_2a                     )
			{
				INT32 alpha_type = (alpha_mode_flag[0] | alpha_mode_flag[1] | alpha_mode_flag[2] | alpha_mode_flag[3])&0x30;
				if(     (alpha_type==0x10 && m_f3_alpha_level_2as==255) ||
						(alpha_type==0x20 && m_f3_alpha_level_2as==255 && m_f3_alpha_level_2bs==255) ||
						(alpha_type==0x30 && m_f3_alpha_level_2as==255 && m_f3_alpha_level_2bs==255)  )
				{
					if(alpha_mode[0]>1) alpha_mode[0]=1;
					if(alpha_mode[1]>1) alpha_mode[1]=1;
					if(alpha_mode[2]>1) alpha_mode[2]=1;
					if(alpha_mode[3]>1) alpha_mode[3]=1;
					if(alpha_mode[4]>1) alpha_mode[4]=1;
					sprite_alpha_check=0;
					m_dpix_sp[1]=NULL;
					m_dpix_sp[2]=NULL;
					m_dpix_sp[4]=NULL;
					m_dpix_sp[8]=NULL;
				}
			}
		}
		else
		{
			sprite_alpha_check=0;
			m_dpix_sp[1]=NULL;
			m_dpix_sp[2]=NULL;
			m_dpix_sp[4]=NULL;
			m_dpix_sp[8]=NULL;
		}



		/* set scanline priority */
		{
			INT32 pri_max_opa=-1;
			for(i=0;i<5;i++)    /* i = playfield num (pos) */
			{
				INT32 p0=pri[i];
				INT32 pri_sl1=p0&0x0f;

				layer_tmp[i]=i + (pri_sl1<<3);

				if(!alpha_mode[i])
				{
					layer_tmp[i]|=0x80;
					count_skip_layer++;
				}
				else if(alpha_mode[i]==1 && (alpha_mode_flag[i]&0x80))
				{
					if(layer_tmp[i]>pri_max_opa) pri_max_opa=layer_tmp[i];
				}
			}

			if(pri_max_opa!=-1)
			{
				if(pri_max_opa>layer_tmp[0]) {layer_tmp[0]|=0x80;count_skip_layer++;}
				if(pri_max_opa>layer_tmp[1]) {layer_tmp[1]|=0x80;count_skip_layer++;}
				if(pri_max_opa>layer_tmp[2]) {layer_tmp[2]|=0x80;count_skip_layer++;}
				if(pri_max_opa>layer_tmp[3]) {layer_tmp[3]|=0x80;count_skip_layer++;}
				if(pri_max_opa>layer_tmp[4]) {layer_tmp[4]|=0x80;count_skip_layer++;}
			}
		}


		/* sort layer_tmp */
		for(i=0;i<4;i++)
		{
			for(j=i+1;j<5;j++)
			{
				if(layer_tmp[i]<layer_tmp[j])
				{
					INT32 temp = layer_tmp[i];
					layer_tmp[i] = layer_tmp[j];
					layer_tmp[j] = temp;
				}
			}
		}


		/* check sprite & layer priority */
		{
			INT32 l0,l1,l2,l3,l4;
			INT32 pri_sp[5];

			l0=layer_tmp[0]>>3;
			l1=layer_tmp[1]>>3;
			l2=layer_tmp[2]>>3;
			l3=layer_tmp[3]>>3;
			l4=layer_tmp[4]>>3;

			pri_sp[0]=spri&0xf;
			pri_sp[1]=(spri>>4)&0xf;
			pri_sp[2]=(spri>>8)&0xf;
			pri_sp[3]=spri>>12;

			for(i=0;i<4;i++)    /* i = sprite priority offset */
			{
				INT32 sp,sflg=1<<i;
				if(!(sprite_pri_usage & sflg)) continue;
				sp=pri_sp[i];

				/*
				    sprite priority==playfield priority
				        GSEEKER (plane leaving hangar) --> sprite
				        BUBSYMPH (title)       ---> sprite
				        DARIUSG (ZONE V' BOSS) ---> playfield
				*/

				if (f3_game == BUBSYMPH ) sp++;        //BUBSYMPH (title)
				if (f3_game == GSEEKER ) sp++;     //GSEEKER (plane leaving hangar)

						if(       sp>l0) sprite[0]|=sflg;
				else if(sp<=l0 && sp>l1) sprite[1]|=sflg;
				else if(sp<=l1 && sp>l2) sprite[2]|=sflg;
				else if(sp<=l2 && sp>l3) sprite[3]|=sflg;
				else if(sp<=l3 && sp>l4) sprite[4]|=sflg;
				else if(sp<=l4         ) sprite[5]|=sflg;
			}
		}


		/* draw scanlines */
		UINT8 lp_mode[5] = { 0, 0, 0, 0, 0 };
		UINT8 sp_mode[16];
		memset(sp_mode, 0xff, sizeof(sp_mode));
		for (INT32 sbit = 1; sbit <= 8; sbit <<= 1) {
			if (m_dpix_sp[sbit] == m_dpix_n[2]) sp_mode[sbit] = 2;
			else if (m_dpix_sp[sbit] == m_dpix_n[3]) sp_mode[sbit] = 3;
			else if (m_dpix_sp[sbit] == m_dpix_n[5]) sp_mode[sbit] = 5;
		}

		alpha=0;
		for(i=count_skip_layer;i<5;i++)
		{
			pos=layer_tmp[i]&7;
			line_t[i]=&pf_line_inf[pos];

			if(sprite[i]&sprite_alpha_check) alpha=1;
			else if(!alpha) sprite[i]|=0x100;

			if(alpha_mode[pos]>1)
			{
				INT32 alpha_type=(((alpha_mode_flag[pos]>>4)&3)-1)*2;
				UINT8 mode = (UINT8)(alpha_mode[pos]+alpha_type);
				m_dpix_lp[i]=m_dpix_n[mode];
				lp_mode[i]=mode;
				alpha=1;
			}
			else
			{
				if(alpha) { m_dpix_lp[i]=m_dpix_n[1]; lp_mode[i]=1; }
				else      { m_dpix_lp[i]=m_dpix_n[0]; lp_mode[i]=0; }
			}
		}
		if(sprite[5]&sprite_alpha_check) alpha=1;
		else if(!alpha) sprite[5]|=0x100;

		draw_scanlines(320,draw_line_num,line_t,sprite,rot,count_skip_layer,alpha,lp_mode,sp_mode);
		if(y_start<0) break;
	}
}


static void get_spritealphaclip_info()
{
	UINT16 *m_f3_line_ram = (UINT16*)TaitoF3LineRAM;
	struct f3_spritealpha_line_inf *line_t=&m_sa_line_inf[0];

	INT32 y,y_end,y_inc;

	INT32 spri_base,clip_base_low,clip_base_high,inc;

	UINT16 spri=0;
	UINT16 sprite_clip=0;
	UINT16 clip0_low=0, clip0_high=0, clip1_low=0;
	UINT16 clip2_low = 0, clip2_high = 0, clip3_low = 0;
	INT32 alpha_level=0;
	UINT16 sprite_alpha=0;

	if (flipscreen)
	{
		spri_base=0x77fe;
		clip_base_low=0x51fe;
		clip_base_high=0x45fe;
		inc=-2;
		y=255;
		y_end=-1;
		y_inc=-1;

	}
	else
	{
		spri_base=0x7600;
		clip_base_low=0x5000;
		clip_base_high=0x4400;
		inc=2;
		y=0;
		y_end=256;
		y_inc=1;
	}

	while(y!=y_end)
	{
		/* The zoom, column and row values can latch according to control ram */
		{
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x100 + y]) & 1) // 5000 control playfield 1
				clip0_low = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[clip_base_low / 2]) >> 0) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x000 + y]) & 4) // 4000 control
				clip0_high = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[clip_base_high / 2]) >> 0) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x100 + y]) & 2) // 5000 control playfield 2
				clip1_low = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(clip_base_low + 0x200) / 2]) >> 0) & 0xffff;

			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x100 + y]) & 4) // 5000 control playfield 3
				clip2_low = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(clip_base_low + 0x400) / 2]) >> 0) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x000 + y]) & 8) // 4000 control
				clip2_high = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(clip_base_high + 0x200) / 2]) >> 0) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[0x100 + y]) & 8) // 5000 control playfield 4
				clip3_low = (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(clip_base_low + 0x600) / 2]) >> 0) & 0xffff;

			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x0600 / 2) + y]) & 0x8)
				spri = BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[spri_base / 2]) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x0600 / 2) + y]) & 0x4)
				sprite_clip = BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(spri_base-0x200) / 2]) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x0400 / 2) + y]) & 0x1)
				sprite_alpha = BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(spri_base-0x1600) / 2]) & 0xffff;
			if (BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(0x0400 / 2) + y]) & 0x2)
				alpha_level = BURN_ENDIAN_SWAP_INT16(m_f3_line_ram[(spri_base-0x1400) / 2]) & 0xffff;
		}


		line_t->alpha_level[y]=alpha_level;
		line_t->spri[y]=spri;
		line_t->sprite_alpha[y]=sprite_alpha;
		line_t->clip_l[0][y] = ((clip0_low & 0xff) | ((clip0_high & 0x1000) >> 4)) - 47;
		line_t->clip_r[0][y] = (((clip0_low & 0xff00) >> 8) | ((clip0_high & 0x2000) >> 5)) - 48;
		line_t->clip_l[1][y] = ((clip1_low & 0xff) | ((clip0_high & 0x4000) >> 6)) - 47;
		line_t->clip_r[1][y] = (((clip1_low & 0xff00) >> 8) | ((clip0_high & 0x8000) >> 7)) - 48;
		line_t->clip_l[2][y] = ((clip2_low & 0xff) | ((clip2_high & 0x1000) >> 4)) - 47;
		line_t->clip_r[2][y] = (((clip2_low & 0xff00) >> 8) | ((clip2_high & 0x2000) >> 5)) - 48;
		line_t->clip_l[3][y] = ((clip3_low & 0xff) | ((clip2_high & 0x4000) >> 6)) - 47;
		line_t->clip_r[3][y] = (((clip3_low & 0xff00) >> 8) | ((clip2_high & 0x8000) >> 7)) - 48;
		if (line_t->clip_l[0][y] < 0) line_t->clip_l[0][y] = 0;
		if (line_t->clip_r[0][y] < 0) line_t->clip_r[0][y] = 0;
		if (line_t->clip_l[1][y] < 0) line_t->clip_l[1][y] = 0;
		if (line_t->clip_r[1][y] < 0) line_t->clip_r[1][y] = 0;
		if (line_t->clip_l[2][y] < 0) line_t->clip_l[2][y] = 0;
		if (line_t->clip_r[2][y] < 0) line_t->clip_r[2][y] = 0;
		if (line_t->clip_l[3][y] < 0) line_t->clip_l[3][y] = 0;
		if (line_t->clip_r[3][y] < 0) line_t->clip_r[3][y] = 0;

		/* Evaluate sprite clipping */
		if (sprite_clip & 0xf0)
		{
			int line_enable = 1;
			calculate_clip(y, ((sprite_clip & 0x1ff) << 4), &line_t->sprite_clip_in[y], &line_t->sprite_clip_ex[y], &line_enable);
			if (line_enable == 0)
				line_t->sprite_clip_in[y] = 0x7fff7fff;
		}
		else
		{
			line_t->sprite_clip_in[y] = 0x7fff0000;
			line_t->sprite_clip_ex[y] = 0;
		}

		spri_base+=inc;
		clip_base_low+=inc;
		clip_base_high+=inc;
		y +=y_inc;
	}
}

void TaitoF3VideoInit()
{
	clear_f3_stuff();
	m_f3_alpha_level_2as=127;
	m_f3_alpha_level_2ad=127;
	m_f3_alpha_level_3as=127;
	m_f3_alpha_level_3ad=127;
	m_f3_alpha_level_2bs=127;
	m_f3_alpha_level_2bd=127;
	m_f3_alpha_level_3bs=127;
	m_f3_alpha_level_3bd=127;
	m_alpha_level_last = -1;

	m_pdest_2a = 0x10;
	m_pdest_2b = 0x20;
	m_tr_2a = 0;
	m_tr_2b = 1;
	m_pdest_3a = 0x40;
	m_pdest_3b = 0x80;
	m_tr_3a = 0;
	m_tr_3b = 1;

	m_width_mask=(extended_layers) ? 0x3ff : 0x1ff;
	m_twidth_mask=(extended_layers) ? 0x7f : 0x3f;
	m_twidth_mask_bit=(extended_layers) ? 7 : 6;

	m_spritelist = (struct taitof3_tempsprite*)BurnMalloc(0x400 * sizeof(struct taitof3_tempsprite));
	m_sprite_end = m_spritelist;


	init_alpha_blend_func();
}

static void pal16_check_init()
{
	s_rgb565_fast = (nBurnBpp == 2 &&
		BurnHighCol(0xff, 0, 0, 0) == 0xf800u &&
		BurnHighCol(0, 0xff, 0, 0) == 0x07e0u &&
		BurnHighCol(0, 0, 0xff, 0) == 0x001fu);
}

void TaitoF3VideoExit()
{
	BurnFree (m_spritelist);
}

void TaitoF3DrawCommon(INT32 scanline_start)
{
	if (TaitoF3PalRecalc) {
		pal16_check_init();

		for (INT32 i = 0; i < 0x8000; i+=4) {
			pPaletteUpdateCallback(i);
		}
		TaitoF3PalRecalc = 0;
	}

	UINT16 *m_f3_control_0 = (UINT16*)TaitoF3CtrlRAM;
	UINT16 *m_f3_control_1 = (UINT16*)(TaitoF3CtrlRAM + 0x10);

	UINT32 sy_fix[5],sx_fix[5];

	/* Setup scroll */
	sy_fix[0]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[4])&0xffff)<< 9) + (1<<16);
	sy_fix[1]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[5])&0xffff)<< 9) + (1<<16);
	sy_fix[2]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[6])&0xffff)<< 9) + (1<<16);
	sy_fix[3]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[7])&0xffff)<< 9) + (1<<16);
	sx_fix[0]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[0])&0xffc0)<<10) - (6<<16);
	sx_fix[1]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[1])&0xffc0)<<10) - (10<<16);
	sx_fix[2]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[2])&0xffc0)<<10) - (14<<16);
	sx_fix[3]=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[3])&0xffc0)<<10) - (18<<16);
	sx_fix[4]=-(BURN_ENDIAN_SWAP_INT16(m_f3_control_1[4]))+41;
	sy_fix[4]=-(BURN_ENDIAN_SWAP_INT16(m_f3_control_1[5])&0x1ff);

	sx_fix[0]-=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[0])&0x003f)<<10)+0x0400-0x10000;
	sx_fix[1]-=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[1])&0x003f)<<10)+0x0400-0x10000;
	sx_fix[2]-=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[2])&0x003f)<<10)+0x0400-0x10000;
	sx_fix[3]-=((BURN_ENDIAN_SWAP_INT16(m_f3_control_0[3])&0x003f)<<10)+0x0400-0x10000;

	if (flipscreen)
	{
		sy_fix[0]= 0x3000000-sy_fix[0];
		sy_fix[1]= 0x3000000-sy_fix[1];
		sy_fix[2]= 0x3000000-sy_fix[2];
		sy_fix[3]= 0x3000000-sy_fix[3];

		sx_fix[0]=-0x1a00000-sx_fix[0];
		sx_fix[1]=-0x1a00000-sx_fix[1];
		sx_fix[2]=-0x1a00000-sx_fix[2];
		sx_fix[3]=-0x1a00000-sx_fix[3];

		sx_fix[4]=-sx_fix[4] + 75;
		sy_fix[4]=-sy_fix[4];
	}

	{
		INT32 y_lo = flipscreen ? 0 : 24;
		INT32 y_hi = flipscreen ? 232 : 256;
		min_x = 46;
		max_x = 46 + nScreenWidth - 1;
		min_y = y_lo;
		max_y = y_hi - 1;
		for (INT32 y = y_lo; y < y_hi; y++) {
			memset(TaitoPriorityMap + y * 1024 + 46, 0, (size_t)nScreenWidth);
			memset(output_bitmap + y * 512 + 46, 0, (size_t)nScreenWidth * sizeof(UINT32));
		}
	}

	switch (sprite_lag) {
		case 2: get_sprite_info((UINT16*)TaitoSpriteRamDelayed2); break;
		case 1: get_sprite_info((UINT16*)TaitoSpriteRamDelayed); break;
		default: get_sprite_info((UINT16*)TaitoSpriteRam); break;
	}

	if (nSpriteEnable & 1) draw_sprites();

	get_spritealphaclip_info();

	for (INT32 i = 0; i < (8 >> extended_layers); i++) {
		if (nBurnLayer & 1) draw_pf_layer(i);
	}

	if (nBurnLayer & 2) draw_pixel_layer();
	if (nBurnLayer & 4) draw_vram_layer();

	{
		get_line_ram_info(0,sx_fix[0],sy_fix[0],0,(UINT16*)(TaitoF3PfRAM + (extended_layers ? 0x0000 : 0x0000)));
		get_line_ram_info(1,sx_fix[1],sy_fix[1],1,(UINT16*)(TaitoF3PfRAM + (extended_layers ? 0x2000 : 0x1000)));
		get_line_ram_info(2,sx_fix[2],sy_fix[2],2,(UINT16*)(TaitoF3PfRAM + (extended_layers ? 0x4000 : 0x2000)));
		get_line_ram_info(3,sx_fix[3],sy_fix[3],3,(UINT16*)(TaitoF3PfRAM + (extended_layers ? 0x6000 : 0x3000)));
		get_vram_info(sx_fix[4],sy_fix[4]);
		if (nBurnLayer & 8) scanline_draw();
	}

	// copy video to draw surface
	{
		INT32 src_step = flipscreen ? -512 : 512;
		UINT32 *src;
		if (flipscreen) {
			scanline_start = (scanline_start == 0x1234) ? 1 : 0; // super-kludge for gunlock. -dink
			src = output_bitmap + ((nScreenHeight + scanline_start - 1) * 512) + 46;
		} else {
			src = output_bitmap + (scanline_start * 512) + 46;
		}
		UINT8 *dst = pBurnDraw;

		if (nBurnBpp == 2) {
			if (s_rgb565_fast) {
				for (INT32 y = 0; y < nScreenHeight; y++) {
					UINT16 *dst16 = (UINT16 *)dst;
					INT32 x = 0;
					for (; x <= nScreenWidth - 4; x += 4) {
						UINT32 c0 = src[x + 0];
						UINT32 c1 = src[x + 1];
						UINT32 c2 = src[x + 2];
						UINT32 c3 = src[x + 3];
						dst16[x + 0] = (UINT16)(((c0 >> 8) & 0xf800u) | ((c0 >> 5) & 0x07e0u) | ((c0 >> 3) & 0x001fu));
						dst16[x + 1] = (UINT16)(((c1 >> 8) & 0xf800u) | ((c1 >> 5) & 0x07e0u) | ((c1 >> 3) & 0x001fu));
						dst16[x + 2] = (UINT16)(((c2 >> 8) & 0xf800u) | ((c2 >> 5) & 0x07e0u) | ((c2 >> 3) & 0x001fu));
						dst16[x + 3] = (UINT16)(((c3 >> 8) & 0xf800u) | ((c3 >> 5) & 0x07e0u) | ((c3 >> 3) & 0x001fu));
					}
					for (; x < nScreenWidth; x++) {
						UINT32 c0 = src[x];
						dst16[x] = (UINT16)(((c0 >> 8) & 0xf800u) | ((c0 >> 5) & 0x07e0u) | ((c0 >> 3) & 0x001fu));
					}
					dst += nScreenWidth * 2;
					src += src_step;
				}
			} else {
				for (INT32 y = 0; y < nScreenHeight; y++) {
					for (INT32 x = 0; x < nScreenWidth; x++, dst += 2) {
						UINT32 c = src[x];
						PutPix(dst, BurnHighCol((c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff, 0));
					}
					src += src_step;
				}
			}
		} else if (nBurnBpp == 4) {
			for (INT32 y = 0; y < nScreenHeight; y++) {
				UINT32 *dst32 = (UINT32 *)dst;
				for (INT32 x = 0; x < nScreenWidth; x += 4) {
					dst32[x + 0] = src[x + 0];
					dst32[x + 1] = src[x + 1];
					dst32[x + 2] = src[x + 2];
					dst32[x + 3] = src[x + 3];
				}
				dst += nScreenWidth * 4;
				src += src_step;
			}
		} else {
			for (INT32 y = 0; y < nScreenHeight; y++) {
				for (INT32 x = 0; x < nScreenWidth; x++, dst += nBurnBpp) {
					PutPix(dst, src[x]);
				}
				src += src_step;
			}
		}
	}
}
