// TC0480SCP
// Based on MAME sources by Nicola Salmoria

#include "tiles_generic.h"
#include "taito_ic.h"

UINT8 *TC0480SCPRam = NULL;
static UINT8 *TC0480SCPChars;
UINT16 TC0480SCPCtrl[0x18];
static INT32 BgScrollX[4];
static INT32 BgScrollY[4];
static INT32 CharScrollX;
static INT32 CharScrollY;
static INT32 TC0480SCPTilesNum;
static INT32 TC0480SCPPriReg;
static INT32 TC0480SCPXOffset;
static INT32 TC0480SCPYOffset;
static INT32 TC0480SCPTextXOffset;
static INT32 TC0480SCPTextYOffset;
static UINT16 *pTC0480SCPTempDraw = NULL;
static INT32 TC0480SCPColBase;
static INT32 TC0480SCPDblWidth;
static UINT8 *TC0480SCPPriMap = NULL;
static INT32 TC0480SCPYVisOffset;
static UINT8 s_tc0480_char_shadow[0x2000];
static UINT8 s_tc0480_char_nz[256];
static INT32 s_tc0480_char_valid = 0;

static const UINT16 TC0480SCPBgPriLookup[8] =
{
	0x0123,
	0x1230,
	0x2301,
	0x3012,
	0x3210,
	0x2103,
	0x1032,
	0x0321
};

#define PLOTPIXEL(x, po) pPixel[x] = nPalette | pTileData[x] | po;
#define PLOTPIXEL_FLIPX(x, a, po) pPixel[x] = nPalette | pTileData[a] | po;
#define PLOTPIXEL_MASK(x, mc, po) if (pTileData[x] != mc) {pPixel[x] = nPalette | pTileData[x] | po;}
#define PLOTPIXEL_MASK_FLIPX(x, a, mc, po) if (pTileData[a] != mc) {pPixel[x] = nPalette | pTileData[a] | po;}
#define CLIPPIXEL(x, sx, mx, a) if ((sx + x) >= 0 && (sx + x) < mx) { a; };

static void RenderTile(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + (StartY * TileMapWidth) + StartX;

	for (INT32 y = 0; y < 16; y++, pPixel += TileMapWidth, pTileData += 16) {
		PLOTPIXEL( 0, nPaletteOffset);
		PLOTPIXEL( 1, nPaletteOffset);
		PLOTPIXEL( 2, nPaletteOffset);
		PLOTPIXEL( 3, nPaletteOffset);
		PLOTPIXEL( 4, nPaletteOffset);
		PLOTPIXEL( 5, nPaletteOffset);
		PLOTPIXEL( 6, nPaletteOffset);
		PLOTPIXEL( 7, nPaletteOffset);
		PLOTPIXEL( 8, nPaletteOffset);
		PLOTPIXEL( 9, nPaletteOffset);
		PLOTPIXEL(10, nPaletteOffset);
		PLOTPIXEL(11, nPaletteOffset);
		PLOTPIXEL(12, nPaletteOffset);
		PLOTPIXEL(13, nPaletteOffset);
		PLOTPIXEL(14, nPaletteOffset);
		PLOTPIXEL(15, nPaletteOffset);
	}
}

static void RenderTile_FlipX(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + (StartY * TileMapWidth) + StartX;

	for (INT32 y = 0; y < 16; y++, pPixel += TileMapWidth, pTileData += 16) {
		PLOTPIXEL_FLIPX(15,  0, nPaletteOffset);
		PLOTPIXEL_FLIPX(14,  1, nPaletteOffset);
		PLOTPIXEL_FLIPX(13,  2, nPaletteOffset);
		PLOTPIXEL_FLIPX(12,  3, nPaletteOffset);
		PLOTPIXEL_FLIPX(11,  4, nPaletteOffset);
		PLOTPIXEL_FLIPX(10,  5, nPaletteOffset);
		PLOTPIXEL_FLIPX( 9,  6, nPaletteOffset);
		PLOTPIXEL_FLIPX( 8,  7, nPaletteOffset);
		PLOTPIXEL_FLIPX( 7,  8, nPaletteOffset);
		PLOTPIXEL_FLIPX( 6,  9, nPaletteOffset);
		PLOTPIXEL_FLIPX( 5, 10, nPaletteOffset);
		PLOTPIXEL_FLIPX( 4, 11, nPaletteOffset);
		PLOTPIXEL_FLIPX( 3, 12, nPaletteOffset);
		PLOTPIXEL_FLIPX( 2, 13, nPaletteOffset);
		PLOTPIXEL_FLIPX( 1, 14, nPaletteOffset);
		PLOTPIXEL_FLIPX( 0, 15, nPaletteOffset);
	}
}

static void RenderTile_FlipY(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + ((StartY + 15) * TileMapWidth) + StartX;

	for (INT32 y = 15; y >= 0; y--, pPixel -= TileMapWidth, pTileData += 16) {
		PLOTPIXEL( 0, nPaletteOffset);
		PLOTPIXEL( 1, nPaletteOffset);
		PLOTPIXEL( 2, nPaletteOffset);
		PLOTPIXEL( 3, nPaletteOffset);
		PLOTPIXEL( 4, nPaletteOffset);
		PLOTPIXEL( 5, nPaletteOffset);
		PLOTPIXEL( 6, nPaletteOffset);
		PLOTPIXEL( 7, nPaletteOffset);
		PLOTPIXEL( 8, nPaletteOffset);
		PLOTPIXEL( 9, nPaletteOffset);
		PLOTPIXEL(10, nPaletteOffset);
		PLOTPIXEL(11, nPaletteOffset);
		PLOTPIXEL(12, nPaletteOffset);
		PLOTPIXEL(13, nPaletteOffset);
		PLOTPIXEL(14, nPaletteOffset);
		PLOTPIXEL(15, nPaletteOffset);
	}
}

static void RenderTile_FlipXY(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + ((StartY + 15) * TileMapWidth) + StartX;

	for (INT32 y = 15; y >= 0; y--, pPixel -= TileMapWidth, pTileData += 16) {
		PLOTPIXEL_FLIPX(15,  0, nPaletteOffset);
		PLOTPIXEL_FLIPX(14,  1, nPaletteOffset);
		PLOTPIXEL_FLIPX(13,  2, nPaletteOffset);
		PLOTPIXEL_FLIPX(12,  3, nPaletteOffset);
		PLOTPIXEL_FLIPX(11,  4, nPaletteOffset);
		PLOTPIXEL_FLIPX(10,  5, nPaletteOffset);
		PLOTPIXEL_FLIPX( 9,  6, nPaletteOffset);
		PLOTPIXEL_FLIPX( 8,  7, nPaletteOffset);
		PLOTPIXEL_FLIPX( 7,  8, nPaletteOffset);
		PLOTPIXEL_FLIPX( 6,  9, nPaletteOffset);
		PLOTPIXEL_FLIPX( 5, 10, nPaletteOffset);
		PLOTPIXEL_FLIPX( 4, 11, nPaletteOffset);
		PLOTPIXEL_FLIPX( 3, 12, nPaletteOffset);
		PLOTPIXEL_FLIPX( 2, 13, nPaletteOffset);
		PLOTPIXEL_FLIPX( 1, 14, nPaletteOffset);
		PLOTPIXEL_FLIPX( 0, 15, nPaletteOffset);
	}
}

static void RenderTile_Mask(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nMaskColour, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;
	
	UINT16* pPixel = pDestDraw + (StartY * TileMapWidth) + StartX;

	for (INT32 y = 0; y < 16; y++, pPixel += TileMapWidth, pTileData += 16) {
		PLOTPIXEL_MASK( 0, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 1, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 2, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 3, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 4, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 5, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 6, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 7, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 8, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 9, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(10, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(11, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(12, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(13, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(14, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(15, nMaskColour, nPaletteOffset);
	}
}

static void RenderTile_Mask_FlipX(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nMaskColour, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + (StartY * TileMapWidth) + StartX;

	for (INT32 y = 0; y < 16; y++, pPixel += TileMapWidth, pTileData += 16) {
		PLOTPIXEL_MASK_FLIPX(15,  0, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(14,  1, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(13,  2, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(12,  3, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(11,  4, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(10,  5, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 9,  6, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 8,  7, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 7,  8, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 6,  9, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 5, 10, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 4, 11, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 3, 12, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 2, 13, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 1, 14, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 0, 15, nMaskColour, nPaletteOffset);
	}
}

static void RenderTile_Mask_FlipY(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nMaskColour, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + ((StartY + 15) * TileMapWidth) + StartX;

	for (INT32 y = 15; y >= 0; y--, pPixel -= TileMapWidth, pTileData += 16) {
		PLOTPIXEL_MASK( 0, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 1, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 2, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 3, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 4, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 5, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 6, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 7, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 8, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK( 9, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(10, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(11, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(12, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(13, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(14, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK(15, nMaskColour, nPaletteOffset);
	}
}

static void RenderTile_Mask_FlipXY(UINT16* pDestDraw, INT32 nTileNumber, INT32 StartX, INT32 StartY, INT32 nTilePalette, INT32 nColourDepth, INT32 nMaskColour, INT32 nPaletteOffset, UINT8 *pTile)
{
	UINT32 nPalette = nTilePalette << nColourDepth;
	pTileData = pTile + (nTileNumber << 8);
	
	INT32 TileMapWidth = 512;
	if (TC0480SCPDblWidth) TileMapWidth = 1024;

	UINT16* pPixel = pDestDraw + ((StartY + 15) * TileMapWidth) + StartX;

	for (INT32 y = 15; y >= 0; y--, pPixel -= TileMapWidth, pTileData += 16) {
		PLOTPIXEL_MASK_FLIPX(15,  0, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(14,  1, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(13,  2, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(12,  3, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(11,  4, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX(10,  5, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 9,  6, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 8,  7, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 7,  8, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 6,  9, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 5, 10, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 4, 11, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 3, 12, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 2, 13, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 1, 14, nMaskColour, nPaletteOffset);
		PLOTPIXEL_MASK_FLIPX( 0, 15, nMaskColour, nPaletteOffset);
	}
}

#undef PLOTPIXEL
#undef PLOTPIXEL_FLIPX
#undef PLOTPIXEL_MASK
#undef CLIPPIXEL

void TC0480SCPCtrlWordWrite(INT32 Offset, UINT16 Data)
{
	INT32 Flip = TC0480SCPPriReg & 0x40;

	TC0480SCPCtrl[Offset] = Data;

	switch (Offset) {
		case 0x00:  {
			if (!Flip)  Data = -Data;
			BgScrollX[0] = Data;
			break;
		}

		case 0x01: {
			Data += 4;
			if (!Flip)  Data = -Data;
			BgScrollX[1] = Data;
			break;
		}

		case 0x02: {
			Data += 8;
			if (!Flip)  Data = -Data;
			BgScrollX[2] = Data;
			break;
		}

		case 0x03: {
			Data += 12;
			if (!Flip)  Data = -Data;
			BgScrollX[3] = Data;
			break;
		}

		case 0x04: {
			if (Flip)  Data = -Data;
			BgScrollY[0] = Data;
			break;
		}

		case 0x05: {
			if (Flip)  Data = -Data;
			BgScrollY[1] = Data;
			break;
		}

		case 0x06: {
			if (Flip)  Data = -Data;
			BgScrollY[2] = Data;
			break;
		}

		case 0x07: {
			if (Flip)  Data = -Data;
			BgScrollY[3] = Data;
			break;
		}

		case 0x08:   // bg0 zoom
		case 0x09:   // bg1 zoom
		case 0x0a:   // bg2 zoom
		case 0x0b: {  // bg3 zoom
			break;
		}

		case 0x0c: {
			if (!Flip) Data -= TC0480SCPTextXOffset;
			if (Flip) Data += TC0480SCPTextXOffset;
			CharScrollX = -Data;
			break;
		}

		case 0x0d: {
			if (!Flip) Data -= TC0480SCPTextYOffset + TC0480SCPYVisOffset;
			if (Flip) Data += TC0480SCPTextYOffset + TC0480SCPYVisOffset;
			CharScrollY = -Data;
			break;
		}

		case 0x0f: {
			TC0480SCPPriReg = Data;
			TC0480SCPDblWidth = (TC0480SCPPriReg & 0x80) >> 7;
			if (Data & 0x40) bprintf(PRINT_NORMAL, _T("Flip\n"));
			break;
		}
	}
}

static inline void DrawScanLine(INT32 y, const UINT16 *src, INT32 Transparent, INT32 Prio)
{
	INT32 minx = 0, maxx = nScreenWidth, miny = 0, maxy = nScreenHeight; 
	GenericTilesGetClip(&minx, &maxx, &miny, &maxy);

	if (y < miny || y >= maxy) return;

	UINT16 *pPixel = pTransDraw + (y * nScreenWidth) + minx;
	INT32 Length = maxx - minx;

	src += minx;

	if (TC0480SCPPriMap) {
		UINT8 *pPrio = TC0480SCPPriMap + (y * nScreenWidth) + minx;
		if (Transparent) {
			while (Length--) {
				UINT16 sPixel = *src++;
				if (sPixel < 0x7fff) {
					*pPixel = sPixel;
					*pPrio = Prio;
				}
				pPixel++;
				pPrio++;
			}
		} else {
			while (Length--) {
				*pPixel++ = *src++;
				*pPrio++ = Prio;
			}
		}
	} else { // no-priority buffer version
		if (Transparent) {
			while (Length--) {
				UINT16 sPixel = *src++;
				if (sPixel < 0x7fff) {
					*pPixel = sPixel;
				}
				pPixel++;
			}
		} else {
			while (Length--) {
				*pPixel++ = *src++;
			}
		}
	}
}

static void TC0480SCPRenderScanlineDirect(
	INT32 y, INT32 minx, INT32 maxx, INT32 ySrcIndex, INT32 xIndex, INT32 xStep,
	INT32 Columns, INT32 WidthMask, const UINT16 *VideoRam, const UINT8 *pSrc,
	INT32 Opaque, UINT8 Prio)
{
	const INT32 my = (ySrcIndex >> 4) & 31;
	const INT32 ty_raw = ySrcIndex & 15;
	const UINT16 *vrow = VideoRam + (my * Columns * 2);
	const INT32 tileMask = TC0480SCPTilesNum - 1;
	const INT32 colBase = TC0480SCPColBase;

	UINT16 *pPixel = pTransDraw + (y * nScreenWidth) + minx;
	UINT8 *pPrio = TC0480SCPPriMap ? (TC0480SCPPriMap + (y * nScreenWidth) + minx) : NULL;
	INT32 rem = maxx - minx;
	xIndex += minx * xStep;

	if (xStep == 0x10000) {
		INT32 sx_px = (xIndex >> 16) & WidthMask;
		while (rem > 0) {
			const INT32 mx = sx_px >> 4;
			const INT32 tx0 = sx_px & 15;
			INT32 span = 16 - tx0;
			if (span > rem) span = rem;

			const UINT16 Attr = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2]);
			const INT32 Code = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2 + 1]) & tileMask;
			const UINT16 pal = (UINT16)(((Attr & 0xff) + colBase) << 4);
			const INT32 xFlip = (Attr >> 14) & 1;
			const INT32 yFlip = (Attr >> 15) & 1;
			const UINT8 *trow = pSrc + (Code << 8) + ((yFlip ? (15 - ty_raw) : ty_raw) << 4);

			if (Opaque) {
				if (!xFlip) {
					const UINT8 *s = trow + tx0;
					for (INT32 i = 0; i < span; i++) pPixel[i] = pal | s[i];
				} else {
					const UINT8 *s = trow + (15 - tx0);
					for (INT32 i = 0; i < span; i++) pPixel[i] = pal | s[-i];
				}
				if (pPrio) {
					for (INT32 i = 0; i < span; i++) pPrio[i] = Prio;
				}
			} else {
				if (pPrio) {
					if (!xFlip) {
						const UINT8 *s = trow + tx0;
						for (INT32 i = 0; i < span; i++) {
							UINT8 px = s[i];
							if (px & 0x0f) { pPixel[i] = pal | px; pPrio[i] = Prio; }
						}
					} else {
						const UINT8 *s = trow + (15 - tx0);
						for (INT32 i = 0; i < span; i++) {
							UINT8 px = s[-i];
							if (px & 0x0f) { pPixel[i] = pal | px; pPrio[i] = Prio; }
						}
					}
				} else {
					if (!xFlip) {
						const UINT8 *s = trow + tx0;
						for (INT32 i = 0; i < span; i++) {
							UINT8 px = s[i];
							if (px & 0x0f) pPixel[i] = pal | px;
						}
					} else {
						const UINT8 *s = trow + (15 - tx0);
						for (INT32 i = 0; i < span; i++) {
							UINT8 px = s[-i];
							if (px & 0x0f) pPixel[i] = pal | px;
						}
					}
				}
			}

			sx_px = (sx_px + span) & WidthMask;
			pPixel += span;
			if (pPrio) pPrio += span;
			rem -= span;
		}
		return;
	}

	/* General zoomed scanline path: cache decoded tile row while mx stays constant */
	INT32 last_mx = -1;
	UINT16 pal = 0;
	INT32 xFlip = 0;
	const UINT8 *trow = pSrc;

	if (Opaque) {
		if (pPrio) {
			for (INT32 i = 0; i < rem; i++) {
				const INT32 sx_px = (xIndex >> 16) & WidthMask;
				const INT32 mx = sx_px >> 4;
				if (mx != last_mx) {
					last_mx = mx;
					const UINT16 Attr = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2]);
					const INT32 Code = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2 + 1]) & tileMask;
					pal = (UINT16)(((Attr & 0xff) + colBase) << 4);
					xFlip = (Attr >> 14) & 1;
					const INT32 yFlip = (Attr >> 15) & 1;
					trow = pSrc + (Code << 8) + ((yFlip ? (15 - ty_raw) : ty_raw) << 4);
				}
				const INT32 tx = sx_px & 15;
				pPixel[i] = pal | trow[xFlip ? (15 - tx) : tx];
				pPrio[i] = Prio;
				xIndex += xStep;
			}
		} else {
			for (INT32 i = 0; i < rem; i++) {
				const INT32 sx_px = (xIndex >> 16) & WidthMask;
				const INT32 mx = sx_px >> 4;
				if (mx != last_mx) {
					last_mx = mx;
					const UINT16 Attr = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2]);
					const INT32 Code = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2 + 1]) & tileMask;
					pal = (UINT16)(((Attr & 0xff) + colBase) << 4);
					xFlip = (Attr >> 14) & 1;
					const INT32 yFlip = (Attr >> 15) & 1;
					trow = pSrc + (Code << 8) + ((yFlip ? (15 - ty_raw) : ty_raw) << 4);
				}
				const INT32 tx = sx_px & 15;
				pPixel[i] = pal | trow[xFlip ? (15 - tx) : tx];
				xIndex += xStep;
			}
		}
	} else {
		if (pPrio) {
			for (INT32 i = 0; i < rem; i++) {
				const INT32 sx_px = (xIndex >> 16) & WidthMask;
				const INT32 mx = sx_px >> 4;
				if (mx != last_mx) {
					last_mx = mx;
					const UINT16 Attr = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2]);
					const INT32 Code = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2 + 1]) & tileMask;
					pal = (UINT16)(((Attr & 0xff) + colBase) << 4);
					xFlip = (Attr >> 14) & 1;
					const INT32 yFlip = (Attr >> 15) & 1;
					trow = pSrc + (Code << 8) + ((yFlip ? (15 - ty_raw) : ty_raw) << 4);
				}
				const INT32 tx = sx_px & 15;
				const UINT8 px = trow[xFlip ? (15 - tx) : tx];
				if (px & 0x0f) {
					pPixel[i] = pal | px;
					pPrio[i] = Prio;
				}
				xIndex += xStep;
			}
		} else {
			for (INT32 i = 0; i < rem; i++) {
				const INT32 sx_px = (xIndex >> 16) & WidthMask;
				const INT32 mx = sx_px >> 4;
				if (mx != last_mx) {
					last_mx = mx;
					const UINT16 Attr = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2]);
					const INT32 Code = BURN_ENDIAN_SWAP_INT16(vrow[mx * 2 + 1]) & tileMask;
					pal = (UINT16)(((Attr & 0xff) + colBase) << 4);
					xFlip = (Attr >> 14) & 1;
					const INT32 yFlip = (Attr >> 15) & 1;
					trow = pSrc + (Code << 8) + ((yFlip ? (15 - ty_raw) : ty_raw) << 4);
				}
				const INT32 tx = sx_px & 15;
				const UINT8 px = trow[xFlip ? (15 - tx) : tx];
				if (px & 0x0f) {
					pPixel[i] = pal | px;
				}
				xIndex += xStep;
			}
		}
	}
}

static void TC0480SCPRenderLayer01(INT32 Layer, INT32 Opaque, UINT8 *pSrc, UINT32 Prio)
{
	INT32 minx = 0, maxx = nScreenWidth, miny = 0, maxy = nScreenHeight;
	GenericTilesGetClip(&minx, &maxx, &miny, &maxy);
	if (minx < 0) minx = 0;
	if (maxx > nScreenWidth) maxx = nScreenWidth;
	if (miny < 0) miny = 0;
	if (maxy > nScreenHeight) maxy = nScreenHeight;
	if (minx >= maxx || miny >= maxy) return;

	UINT16 *VideoRam = (UINT16*)TC0480SCPRam + 0x0000;
	UINT16 *ScrollRam = (UINT16*)TC0480SCPRam + 0x2000;

	if (TC0480SCPDblWidth) {
		VideoRam = (UINT16*)TC0480SCPRam + 0x0000;
		ScrollRam = (UINT16*)TC0480SCPRam + 0x4000;
	}

	if (Layer == 1) {
		VideoRam = (UINT16*)TC0480SCPRam + 0x0800;
		ScrollRam = (UINT16*)TC0480SCPRam + 0x2200;

		if (TC0480SCPDblWidth) {
			VideoRam = (UINT16*)TC0480SCPRam + 0x1000;
			ScrollRam = (UINT16*)TC0480SCPRam + 0x4200;
		}
	}

	INT32 Columns = 32;
	INT32 WidthMask = 0x1ff;
	if (TC0480SCPDblWidth) {
		Columns = 64;
		WidthMask = 0x3ff;
	}

	INT32 xZoom = 0x10000 - (TC0480SCPCtrl[0x08 + Layer] & 0xff00);
	INT32 yZoom = 0x10000 - (((TC0480SCPCtrl[0x08 + Layer] & 0xff) - 0x7f) * 512);

	INT32 sx = ((BgScrollX[Layer] + 15 + Layer * 4) << 16) + ((255 - (TC0480SCPCtrl[0x10 + Layer] & 0xff)) << 8);
	sx += (-TC0480SCPXOffset - 15 - Layer * 4) * xZoom;

	INT32 yIndex = (BgScrollY[Layer] << 16) + ((TC0480SCPCtrl[0x14 + Layer] & 0xff) << 8);
	yIndex -= (-TC0480SCPYOffset - TC0480SCPYVisOffset) * yZoom;
	yIndex += miny * yZoom;

	for (INT32 y = miny; y < maxy; y++) {
		INT32 ySrcIndex = (yIndex >> 16) & 0x1ff;
		INT32 RowIndex = ySrcIndex;
		INT32 xIndex = sx - ((BURN_ENDIAN_SWAP_INT16(ScrollRam[RowIndex]) << 16)) - ((BURN_ENDIAN_SWAP_INT16(ScrollRam[RowIndex + 0x800]) << 8) & 0xffff);

		TC0480SCPRenderScanlineDirect(y, minx, maxx, ySrcIndex, xIndex, xZoom, Columns, WidthMask, VideoRam, pSrc, Opaque, (UINT8)Prio);

		yIndex += yZoom;
	}
}

static void TC0480SCPRenderLayer23(INT32 Layer, INT32 Opaque, UINT8 *pSrc, INT32 Prio)
{
	INT32 minx = 0, maxx = nScreenWidth, miny = 0, maxy = nScreenHeight;
	GenericTilesGetClip(&minx, &maxx, &miny, &maxy);
	if (minx < 0) minx = 0;
	if (maxx > nScreenWidth) maxx = nScreenWidth;
	if (miny < 0) miny = 0;
	if (maxy > nScreenHeight) maxy = nScreenHeight;
	if (minx >= maxx || miny >= maxy) return;

	INT32 xZoom = 0x10000 - (TC0480SCPCtrl[0x08 + Layer] & 0xff00);
	INT32 yZoom = 0x10000 - (((TC0480SCPCtrl[0x08 + Layer] & 0xff) - 0x7f) * 512);

	UINT16 *VideoRam = (UINT16*)TC0480SCPRam + 0x1000;
	UINT16 *ScrollRam = (UINT16*)TC0480SCPRam + 0x2400;
	UINT16 *RowZoomRam = (UINT16*)TC0480SCPRam + 0x3000;
	UINT16 *ColumnRam = (UINT16*)TC0480SCPRam + 0x3400;

	if (TC0480SCPDblWidth) {
		VideoRam = (UINT16*)TC0480SCPRam + 0x2000;
		ScrollRam = (UINT16*)TC0480SCPRam + 0x4400;
		RowZoomRam = (UINT16*)TC0480SCPRam + 0x5000;
		ColumnRam = (UINT16*)TC0480SCPRam + 0x5400;
	}

	if (Layer == 3) {
		VideoRam = (UINT16*)TC0480SCPRam + 0x1800;
		ScrollRam = (UINT16*)TC0480SCPRam + 0x2600;
		RowZoomRam = (UINT16*)TC0480SCPRam + 0x3200;
		ColumnRam = (UINT16*)TC0480SCPRam + 0x3600;

		if (TC0480SCPDblWidth) {
			VideoRam = (UINT16*)TC0480SCPRam + 0x3000;
			ScrollRam = (UINT16*)TC0480SCPRam + 0x4600;
			RowZoomRam = (UINT16*)TC0480SCPRam + 0x5200;
			ColumnRam = (UINT16*)TC0480SCPRam + 0x5600;
		}
	}

	INT32 Columns = 32;
	INT32 WidthMask = 0x1ff;
	if (TC0480SCPDblWidth) {
		Columns = 64;
		WidthMask = 0x3ff;
	}

	INT32 sx = ((BgScrollX[Layer] + 15 + Layer * 4) << 16) + ((255 - (TC0480SCPCtrl[0x10 + Layer] & 0xff)) << 8);
	sx += (-TC0480SCPXOffset - 15 - Layer * 4) * xZoom;

	INT32 yIndex = (BgScrollY[Layer] << 16) + ((TC0480SCPCtrl[0x14 + Layer] & 0xff) << 8);
	yIndex -= (-TC0480SCPYOffset - TC0480SCPYVisOffset) * yZoom;
	yIndex += miny * yZoom;

	const INT32 useRowZoom = (TC0480SCPPriReg & (Layer - 1));

	for (INT32 y = miny; y < maxy; y++) {
		INT32 ySrcIndex = ((yIndex >> 16) + BURN_ENDIAN_SWAP_INT16(ColumnRam[(y + TC0480SCPYOffset + TC0480SCPYVisOffset) & 0x1ff])) & 0x1ff;
		INT32 RowIndex = ySrcIndex;
		INT32 RowZoom = useRowZoom ? BURN_ENDIAN_SWAP_INT16(RowZoomRam[RowIndex]) : 0;

		INT32 xIndex = sx - ((BURN_ENDIAN_SWAP_INT16(ScrollRam[RowIndex]) << 16)) - ((BURN_ENDIAN_SWAP_INT16(ScrollRam[RowIndex + 0x800]) << 8) & 0xffff);
		xIndex -= (-TC0480SCPXOffset - 0x1f + Layer * 4) * ((RowZoom & 0xff) << 8);

		INT32 xStep = xZoom;
		if (RowZoom) {
			if (!(RowZoom & 0xff00)) {
				xStep -= ((RowZoom * 256) & 0xffff);
			} else {
				xStep -= (((RowZoom & 0xff) * 256) & 0xffff);
			}
		}

		TC0480SCPRenderScanlineDirect(y, minx, maxx, ySrcIndex, xIndex, xStep, Columns, WidthMask, VideoRam, pSrc, Opaque, (UINT8)Prio);

		yIndex += yZoom;
	}
}

void TC0480SCPTilemapRender(INT32 Layer, INT32 Opaque, UINT8 *pSrc)
{
	switch (Layer) {
		case 0: {
			TC0480SCPRenderLayer01(0, Opaque, pSrc, 0);
			break;
		}
		
		case 1: {
			TC0480SCPRenderLayer01(1, Opaque, pSrc, 0);
			break;
		}
		
		case 2: {
			TC0480SCPRenderLayer23(2, Opaque, pSrc, 0);
			break;
		}
		
		case 3: {
			TC0480SCPRenderLayer23(3, Opaque, pSrc, 0);
			break;
		}
	}
}

void TC0480SCPTilemapRenderPrio(INT32 Layer, INT32 Opaque, INT32 Prio, UINT8 *pSrc)
{
	switch (Layer) {
		case 0: {
			TC0480SCPRenderLayer01(0, Opaque, pSrc, Prio);
			break;
		}
		
		case 1: {
			TC0480SCPRenderLayer01(1, Opaque, pSrc, Prio);
			break;
		}
		
		case 2: {
			TC0480SCPRenderLayer23(2, Opaque, pSrc, Prio);
			break;
		}
		
		case 3: {
			TC0480SCPRenderLayer23(3, Opaque, pSrc, Prio);
			break;
		}
	}
}

static INT32 TC0480SCPPlaneOffsets[4] = { 0, 1, 2, 3 };
static INT32 TC0480SCPXOffsets[8]     = { 4, 0, 12, 8, 20, 16, 28, 24 };
static INT32 TC0480SCPYOffsets[8]     = { 0, 32, 64, 96, 128, 160, 192, 224 };

void TC0480SCPRenderCharLayer(INT32 Prio)
{
	INT32 mx, my, Attr, Code, Colour, x, y, TileIndex = 0, Flip, xFlip, yFlip;
	INT32 minx = 0, maxx = nScreenWidth, miny = 0, maxy = nScreenHeight;
	GenericTilesGetClip(&minx, &maxx, &miny, &maxy);

	UINT16 *VideoRam = (UINT16*)TC0480SCPRam + 0x6000;
	UINT16 *CharRam = (UINT16*)TC0480SCPRam + 0x7000;

	if (!s_tc0480_char_valid || memcmp(s_tc0480_char_shadow, CharRam, 0x2000) != 0) {
		memcpy(s_tc0480_char_shadow, CharRam, 0x2000);
		GfxDecode(256, 4, 8, 8, TC0480SCPPlaneOffsets, TC0480SCPXOffsets, TC0480SCPYOffsets, 0x100, (UINT8*)CharRam, TC0480SCPChars);
		for (INT32 c = 0; c < 256; c++) {
			const UINT32 *p = (const UINT32 *)(TC0480SCPChars + (c << 6));
			UINT32 acc = 0;
			for (INT32 k = 0; k < 16; k++) acc |= p[k];
			s_tc0480_char_nz[c] = (acc != 0) ? 1 : 0;
		}
		s_tc0480_char_valid = 1;
	}

	const INT32 scx = CharScrollX & 0x1ff;
	const INT32 scy = CharScrollY & 0x1ff;

	for (my = 0; my < 64; my++) {
		y = 8 * my - scy;
		if (y < -8) y += 512;
		if (y >= maxy || y + 8 <= miny) {
			TileIndex += 64;
			continue;
		}
		for (mx = 0; mx < 64; mx++, TileIndex++) {
			x = 8 * mx - scx;
			if (x < -8) x += 512;
			if (x >= maxx || x + 8 <= minx) continue;

			Attr = BURN_ENDIAN_SWAP_INT16(VideoRam[TileIndex]);
			Code = Attr & 0xff;
			if (!s_tc0480_char_nz[Code]) continue;

			Colour = ((Attr & 0x3f00) >> 8) + TC0480SCPColBase;
			Flip = (Attr & 0xc000) >> 14;
			xFlip = (Flip >> 0) & 0x01;
			yFlip = (Flip >> 1) & 0x01;

			if (Prio != -1) {
				Draw8x8PrioMaskTile(pTransDraw, Code, x, y, xFlip, yFlip, Colour, 4, 0, 0, Prio, TC0480SCPChars);
			} else {
				Draw8x8MaskTile(pTransDraw, Code, x, y, xFlip, yFlip, Colour, 4, 0, 0, TC0480SCPChars);
			}
		}
	}
}

void TC0480SCPReset()
{
	memset(TC0480SCPChars, 0, 256 * 8 * 8);
	s_tc0480_char_valid = 0;
	memset(TC0480SCPCtrl, 0, sizeof(TC0480SCPCtrl));
	memset(TC0480SCPRam, 0, 0x10000);
	BgScrollX[0] = BgScrollX[1] = BgScrollX[2] = BgScrollX[3] = 0;
	BgScrollY[0] = BgScrollY[1] = BgScrollY[2] = BgScrollY[3] = 0;
	CharScrollX = 0;
	CharScrollY = 0;
	TC0480SCPPriReg = 0;
	TC0480SCPDblWidth = 0;
}

void TC0480SCPSetPriMap(UINT8 *PriMap)
{
	TC0480SCPPriMap = PriMap;
}

INT32 TC0480SCPGetBgPriority()
{
	return TC0480SCPBgPriLookup[(TC0480SCPPriReg & 0x1c) >> 2];
}

INT32 TC0480SCPGetBgPriReg()
{
	return TC0480SCPPriReg;
}

void TC0480SCPInit(INT32 nNumTiles, INT32 Pixels, INT32 xOffset, INT32 yOffset, INT32 xTextOffset, INT32 yTextOffset, INT32 VisYOffset)
{
	TC0480SCPRam = (UINT8*)BurnMalloc(0x10000);
	memset(TC0480SCPRam, 0, 0x10000);
	TC0480SCPChars = (UINT8*)BurnMalloc(256 * 8 * 8);
	memset(TC0480SCPChars, 0, 256 * 8 * 8);
	
	TC0480SCPTilesNum = nNumTiles;
	
	TC0480SCPXOffset = -(xOffset + Pixels);
	TC0480SCPYOffset = yOffset;
	TC0480SCPTextXOffset = xTextOffset - TC0480SCPXOffset + 3;
	TC0480SCPTextYOffset = yTextOffset + TC0480SCPYOffset;
	
	pTC0480SCPTempDraw = (UINT16*)BurnMalloc(1024 * 512 * sizeof(UINT16));
	memset(pTC0480SCPTempDraw, 0, 1024 * 512 * sizeof(UINT16));
	
	TC0480SCPColBase = 0;
	TC0480SCPYVisOffset = VisYOffset;
	s_tc0480_char_valid = 0;
	
	TaitoIC_TC0480SCPInUse = 1;
}

void TC0480SCPSetColourBase(INT32 Base)
{
	TC0480SCPColBase = Base;
}

void TC0480SCPExit()
{
	BurnFree(TC0480SCPRam);
	BurnFree(TC0480SCPChars);
	BurnFree(pTC0480SCPTempDraw);
	
	memset(TC0480SCPCtrl, 0, sizeof(TC0480SCPCtrl));
	BgScrollX[0] = BgScrollX[1] = BgScrollX[2] = BgScrollX[3] = 0;
	BgScrollY[0] = BgScrollY[1] = BgScrollY[2] = BgScrollY[3] = 0;
	CharScrollX = 0;
	CharScrollY = 0;
	TC0480SCPPriReg = 0;
	TC0480SCPDblWidth = 0;
	
	TC0480SCPTilesNum = 0;
	TC0480SCPXOffset = 0;
	TC0480SCPYOffset = 0;
	TC0480SCPTextXOffset = 0;
	TC0480SCPTextYOffset = 0;
	TC0480SCPColBase = 0;
	TC0480SCPYVisOffset = 0;

	TC0480SCPPriMap = NULL;
	s_tc0480_char_valid = 0;
}

void TC0480SCPScan(INT32 nAction)
{
	struct BurnArea ba;
	
	if (nAction & ACB_MEMORY_RAM) {
		memset(&ba, 0, sizeof(ba));
		ba.Data	  = TC0480SCPRam;
		ba.nLen	  = 0x10000;
		ba.szName = "TC0480SCP Ram";
		BurnAcb(&ba);
		if (nAction & ACB_WRITE) s_tc0480_char_valid = 0;
	}
	
	if (nAction & ACB_DRIVER_DATA) {
		SCAN_VAR(TC0480SCPCtrl);
		SCAN_VAR(BgScrollX);
		SCAN_VAR(BgScrollY);
		SCAN_VAR(CharScrollX);
		SCAN_VAR(CharScrollY);
		SCAN_VAR(TC0480SCPPriReg);
	}
}
