#include "neogeo.h"

UINT8* NeoZoomROM;

UINT8* NeoSpriteROM[MAX_SLOT] = { NULL, NULL, };

UINT32 nNeoTileMask[MAX_SLOT];
INT32 nNeoMaxTile[MAX_SLOT];

static UINT8* NeoSpriteROMActive;
static UINT32 nNeoTileMaskActive;
static INT32 nNeoMaxTileActive;

static UINT8* NeoTileAttrib[MAX_SLOT] = { NULL, };
static UINT8* NeoTileAttribActive;

#if defined(__PS3__) && defined(__PSL1GHT__)
#define NEO_VRAM_PAGE_SHIFT 12
#define NEO_VRAM_PAGE_SIZE  (1u << NEO_VRAM_PAGE_SHIFT)
#define NEO_VRAM_CACHE_SETS 1024u

static UINT8* g_neo_vram_cache = NULL;
static UINT32* g_neo_vram_tags = NULL;
static UINT8* g_neo_vram_lru = NULL;
static INT32 g_neo_vram_cached_slot = -1;
static bool g_neo_vram_cache_active = false;

static void NeoSpriteVramCacheReset(void)
{
	if (g_neo_vram_tags) {
		memset(g_neo_vram_tags, 0xff, sizeof(UINT32) * NEO_VRAM_CACHE_SETS * 2);
	}
	if (g_neo_vram_lru) {
		memset(g_neo_vram_lru, 0, sizeof(UINT8) * NEO_VRAM_CACHE_SETS);
	}
}

static void NeoSpriteVramCacheActivate(INT32 nSlot)
{
	if (nSlot < 0 || nSlot >= MAX_SLOT || !g_neo_sprite_in_vram[nSlot] || !NeoSpriteROM[nSlot]) {
		g_neo_vram_cache_active = false;
		return;
	}
	if (!g_neo_vram_cache) {
		g_neo_vram_cache = (UINT8*)BurnMalloc(NEO_VRAM_CACHE_SETS * 2 * NEO_VRAM_PAGE_SIZE);
		g_neo_vram_tags  = (UINT32*)BurnMalloc(sizeof(UINT32) * NEO_VRAM_CACHE_SETS * 2);
		g_neo_vram_lru   = (UINT8*)BurnMalloc(sizeof(UINT8) * NEO_VRAM_CACHE_SETS);
		if (!g_neo_vram_cache || !g_neo_vram_tags || !g_neo_vram_lru) {
			BurnFree(g_neo_vram_cache);
			BurnFree(g_neo_vram_tags);
			BurnFree(g_neo_vram_lru);
			g_neo_vram_cache = NULL;
			g_neo_vram_tags  = NULL;
			g_neo_vram_lru   = NULL;
			g_neo_vram_cache_active = false;
			return;
		}
		g_neo_vram_cached_slot = -1;
	}
	if (g_neo_vram_cached_slot != nSlot) {
		NeoSpriteVramCacheReset();
		g_neo_vram_cached_slot = nSlot;
	}
	g_neo_vram_cache_active = true;
}

static void NeoSpriteVramCacheExit(void)
{
	g_neo_vram_cache_active = false;
	g_neo_vram_cached_slot = -1;
	BurnFree(g_neo_vram_cache);
	BurnFree(g_neo_vram_tags);
	BurnFree(g_neo_vram_lru);
	g_neo_vram_cache = NULL;
	g_neo_vram_tags  = NULL;
	g_neo_vram_lru   = NULL;
}

static inline UINT8* NeoSpriteVramGetTile(UINT32 byteOffset)
{
	UINT32 page = byteOffset >> NEO_VRAM_PAGE_SHIFT;
	UINT32 set  = page & (NEO_VRAM_CACHE_SETS - 1u);
	UINT32 idx0 = set << 1;
	UINT32 idx1 = idx0 | 1u;

	if (g_neo_vram_tags[idx0] == page) {
		g_neo_vram_lru[set] = 0;
		return g_neo_vram_cache + (idx0 << NEO_VRAM_PAGE_SHIFT) + (byteOffset & (NEO_VRAM_PAGE_SIZE - 1u));
	}
	if (g_neo_vram_tags[idx1] == page) {
		g_neo_vram_lru[set] = 1;
		return g_neo_vram_cache + (idx1 << NEO_VRAM_PAGE_SHIFT) + (byteOffset & (NEO_VRAM_PAGE_SIZE - 1u));
	}

	UINT32 way = (UINT32)g_neo_vram_lru[set] ^ 1u;
	g_neo_vram_lru[set] = (UINT8)way;
	UINT32 slotIdx = idx0 | way;
	g_neo_vram_tags[slotIdx] = page;
	UINT8* dst = g_neo_vram_cache + (slotIdx << NEO_VRAM_PAGE_SHIFT);
	memcpy(dst, NeoSpriteROMActive + (page << NEO_VRAM_PAGE_SHIFT), NEO_VRAM_PAGE_SIZE);
	return dst + (byteOffset & (NEO_VRAM_PAGE_SIZE - 1u));
}
#endif

INT32 nSliceStart, nSliceEnd, nSliceSize;
static INT32 nNeoEnforceSpriteLimit[MAX_SLOT] = { 0, };

static UINT32* pTileData;
static UINT32* pTilePalette;

static UINT16* pBank;

static INT32 nBankSize;
static INT32 nBankXPos, nBankYPos;
static INT32 nBankXZoom, nBankYZoom;

static INT32 nNeoSpriteFrame04, nNeoSpriteFrame08;

static INT32 nLastBPP = -1;

typedef void (*RenderBankFunction)();
static RenderBankFunction* RenderBank;

static const INT32 MAX_SPRITEBANK = 0x17d;
static const INT32 MAX_SPRITEBANK_LINE = 0x60;
static INT32 nMaxSpriteBank;

static UINT16 BankAttrib01, BankAttrib02, BankAttrib03;

static inline UINT32 alpha_blend(UINT32 d, UINT32 s, UINT32 p)
{
	INT32 a = 255 - p;

	return (((((s & 0xff00ff) * p) + ((d & 0xff00ff) * a)) & 0xff00ff00) +
		((((s & 0x00ff00) * p) + ((d & 0x00ff00) * a)) & 0x00ff0000)) >> 8;
}

void NeoSpriteCalcLimit()
{
	if (nNeoEnforceSpriteLimit[nNeoActiveSlot] == 0) {
		nMaxSpriteBank = MAX_SPRITEBANK; // no limit!
		return;
	}

	nMaxSpriteBank = 0;

	for (INT32 nYLine = 0; nYLine < 240; nYLine++) {
		INT32 nYCount = 0;
		for (INT32 nBank = 0; nBank < MAX_SPRITEBANK; nBank++) {
			BankAttrib02 = *((UINT16*)(NeoGraphicsRAM + 0x010400 + (nBank << 1)));

			if (~BankAttrib02 & 0x40) {
				nBankYPos = (0x0200 - (BankAttrib02 >> 7)) & 0x01FF;

				nBankSize  = BankAttrib02 & 0x3F;
			}

			if (nBankSize && (nBankSize >= 0x20 || ((nYLine - nBankYPos) & 0x1ff) < (nBankSize << 4))) {
				nYCount++;

				if (nBank >= nMaxSpriteBank) {
					nMaxSpriteBank = nBank + 1;
				}
				if (nYCount >= MAX_SPRITEBANK_LINE) {
					break;
				}
			}
		}
	}
}

// Include the tile rendering functions
#include "neo_sprite_func.h"

static UINT8 nSpriteDisableLut[0x200];

INT32 NeoRenderSprites()
{
	if (nLastBPP != nBurnBpp ) {
		nLastBPP = nBurnBpp;

		RenderBank = RenderBankNormal[nBurnBpp - 2];
	}

	if (!NeoSpriteROMActive || !(nBurnLayer & 1)) {
		return 0;
	}

//	UINT16 BankAttrib01, BankAttrib02, BankAttrib03;

	nNeoSpriteFrame04 = nNeoSpriteFrame & 3;
	nNeoSpriteFrame08 = nNeoSpriteFrame & 7;
	
	// ssrpg hack! - NeoCD/SDL
	INT32 nStart = 0;
	if (SekReadWord(0x108) == 0x0085) {
		UINT16 *vidram = (UINT16*)NeoGraphicsRAM;

	   	if ((vidram[0x8202] & 0x40) == 0 && (vidram[0x8203] & 0x40) != 0) {
			nStart = 3;

			while ((vidram[0x8200 + nStart] & 0x40) != 0) nStart++;

			if (nStart == 3) nStart = 0;
		}
	}

	if ((nSpriteEnable != 0xff) || (nBurnLayer & 0x04) == 0)
	{
		memset (nSpriteDisableLut, 0xff, sizeof(nSpriteDisableLut));

		INT32 nDisableSelect = 0;
		UINT16 *SizeAttribute = (UINT16*)(NeoGraphicsRAM + 0x010400);

		for (INT32 nBank = 0; nBank < nMaxSpriteBank; nBank++)
		{
			if (SizeAttribute[nBank] & 0x40) continue;

			if (SizeAttribute[nBank] & 0x3f)
			{
				INT32 nWidth = 1;

				for (INT32 nOffset = 1; nOffset < 0x20; nOffset++)
				{
					if (SizeAttribute[nBank+nOffset] & 0x40)
					{
						nWidth++;
					}
					else break;
				}

				if (nWidth >= 4)
				{
			//		bprintf (0, _T("Found: %d [%d]\n"), nBank, nDisableSelect);

					for (INT32 nOffset = 0; nOffset < nWidth; nOffset++) {
						nSpriteDisableLut[nBank + nOffset] = nDisableSelect;
					}

					nDisableSelect++;
				}
			}
		}
	}

	for (INT32 nBank = 0; nBank < nMaxSpriteBank; nBank++) {
		INT32 zBank = (nBank + nStart) % MAX_SPRITEBANK;
		BankAttrib01 = *((UINT16*)(NeoGraphicsRAM + 0x010000 + (zBank << 1)));
		BankAttrib02 = *((UINT16*)(NeoGraphicsRAM + 0x010400 + (zBank << 1)));
		BankAttrib03 = *((UINT16*)(NeoGraphicsRAM + 0x010800 + (zBank << 1)));

		pBank = (UINT16*)(NeoGraphicsRAM + (zBank << 7));

		if (BankAttrib02 & 0x40) {
			nBankXPos += nBankXZoom + 1;
		} else {
			nBankYPos = (0x0200 - (BankAttrib02 >> 7)) & 0x01FF;
			nBankXPos = (BankAttrib03 >> 7);
			if (nNeoScreenWidth == 304) {
				nBankXPos -= 8;
			}

			nBankYZoom = BankAttrib01 & 0xFF;
			nBankSize  = BankAttrib02 & 0x3F;

//			if (nBankSize > 0x10 && nSliceStart == 0x10) bprintf(PRINT_NORMAL, _T("bank: %04X, x: %04X, y: %04X, zoom: %02X, size: %02X.\n"), zBank, nBankXPos, nBankYPos, nBankYZoom, nBankSize);
		}

		if (nSpriteEnable != 0xff)
		{
			if (nSpriteDisableLut[nBank] < 8)
			{
				if ((nSpriteEnable & (1 << nSpriteDisableLut[nBank])) == 0)
				{
		//			bprintf (0, _T("Bank Type1 %d [%d] disabled\n"), nBank, nSpriteDisableLut[nBank]);
					continue;
				}
			}
		}

		if ((nBurnLayer & 0x04) == 0)
		{
			if (nSpriteDisableLut[nBank] == 0xff)
			{
		//		bprintf (0, _T("Bank Type2 %d [%d] disabled\n"), nBank, nSpriteDisableLut[nBank]);
				continue;
			}
		}

		if (nBankSize) {
			nBankXZoom = (BankAttrib01 >> 8) & 0x0F;
			if (nBankXPos >= 0x01E0) {
				nBankXPos -= 0x200;
			}

			if (nBankXPos >= 0 && nBankXPos < (nNeoScreenWidth - nBankXZoom - 1)) {
				RenderBank[nBankXZoom]();
			} else {
				if (nBankXPos >= -nBankXZoom && nBankXPos < nNeoScreenWidth) {
					RenderBank[nBankXZoom + 16]();
				}
			}
		}
	}

//	bprintf(PRINT_NORMAL, _T("\n"));

	return 0;
}

void NeoUpdateSprites(INT32 nOffset, INT32 nSize)
{
	if (!NeoSpriteROMActive) return;

	for (INT32 i = nOffset & ~127; i < nOffset + nSize; i += 128) {
		bool bTransparent = true;
		for (INT32 j = i; j < i + 128; j++) {
			if (NeoSpriteROMActive[j]) {
				bTransparent = false;
				break;
			}
		}
		if (bTransparent) {
			NeoTileAttribActive[i >> 7] = 1;
		} else {
			NeoTileAttribActive[i >> 7] = 0;
		}
	}
}

void NeoSetSpriteSlot(INT32 nSlot)
{
	NeoTileAttribActive = NeoTileAttrib[nSlot];
	NeoSpriteROMActive  = NeoSpriteROM[nSlot];
	nNeoTileMaskActive  = nNeoTileMask[nSlot];
	nNeoMaxTileActive   = nNeoMaxTile[nSlot];
#if defined(__PS3__) && defined(__PSL1GHT__)
	NeoSpriteVramCacheActivate(nSlot);
#endif
}

static void NeoBlendInit(INT32 nSlot)
{
	TCHAR filename[MAX_PATH];

	_stprintf(filename, _T("%s%s.bld"), szAppBlendPath, BurnDrvGetText(DRV_NAME));
	
	FILE *fa = _tfopen(filename, _T("rt"));

	if (fa == NULL) {
		_stprintf(filename, _T("%s%s.bld"), szAppBlendPath, BurnDrvGetText(DRV_PARENT));

		fa = _tfopen(filename, _T("rt"));

		if (fa == NULL) {
			return;
		}
	}

	bprintf (PRINT_IMPORTANT, _T("Using sprite blending (.bld) table!\n"));

	char szLine[64];

	INT32 table[4] = { 0, 0xff-0x3f, 0xff-0x7f, 0xff-0x7f }; // last one 7f?

	while (1)
	{
		if (fgets (szLine, 64, fa) == NULL) break;

		if (strncmp ("Game", szLine, 4) == 0) continue; 	// don't care
		if (strncmp ("Name", szLine, 4) == 0) continue; 	// don't care
		if (szLine[0] == ';') continue;				// comment (also don't care)

		INT32 type, single_entry = -1;
		UINT32 min,max,k;

		for (k = 0; k < strlen(szLine); k++) {
			if (szLine[k] == '-') { single_entry = k+1; break; }
		}

		if (single_entry < 0) {
			sscanf(szLine,"%x %d",&max,&type);
			min = max;
		} else {
			sscanf(szLine,"%x",&min);
			sscanf(szLine+single_entry,"%x %d",&max,&type);
		}

		for (k = min; k <= max; k++) {
			if (k < nNeoTileMask[nSlot] + 1 && NeoTileAttrib[nSlot][k] != 1) 	// ?
				NeoTileAttrib[nSlot][k] = table[type&3];
		}
	}

	fclose (fa);
}

INT32 NeoInitSprites(INT32 nSlot)
{
	// Create a table that indicates if a tile is transparent
	NeoTileAttrib[nSlot] = (UINT8*)BurnMalloc(nNeoTileMask[nSlot] + 1);

	for (INT32 baseTile = 0; baseTile < nNeoMaxTile[nSlot]; baseTile += 32) {
		INT32 count = nNeoMaxTile[nSlot] - baseTile;
		if (count > 32) count = 32;
#if defined(__PS3__) && defined(__PSL1GHT__)
		UINT8 chunk[4096];
		const UINT8* srcBase = g_neo_sprite_in_vram[nSlot]
			? (const UINT8*)memcpy(chunk, NeoSpriteROM[nSlot] + (baseTile << 7), (size_t)(count << 7))
			: (NeoSpriteROM[nSlot] + (baseTile << 7));
		for (INT32 t = 0; t < count; t++) {
			const UINT64* q = (const UINT64*)(srcBase + (t << 7));
			bool bTransparent = true;
			for (INT32 k = 0; k < 16; k++) {
				if (q[k]) {
					bTransparent = false;
					break;
				}
			}
			NeoTileAttrib[nSlot][baseTile + t] = bTransparent ? 1 : 0;
		}
#else
		for (INT32 t = 0; t < count; t++) {
			INT32 i = baseTile + t;
			bool bTransparent = true;
			for (INT32 j = i << 7; j < (i + 1) << 7; j++) {
				if (NeoSpriteROM[nSlot][j]) {
					bTransparent = false;
					break;
				}
			}
			NeoTileAttrib[nSlot][i] = bTransparent ? 1 : 0;
		}
#endif
	}
	for (UINT32 i = nNeoMaxTile[nSlot]; i < nNeoTileMask[nSlot] + 1; i++) {
		NeoTileAttrib[nSlot][i] = 1;
	}

	if (bBurnUseBlend) NeoBlendInit(nSlot);

	NeoTileAttribActive = NeoTileAttrib[nSlot];
	NeoSpriteROMActive  = NeoSpriteROM[nSlot];
	nNeoTileMaskActive  = nNeoTileMask[nSlot];
	nNeoMaxTileActive   = nNeoMaxTile[nSlot];
#if defined(__PS3__) && defined(__PSL1GHT__)
	NeoSpriteVramCacheActivate(nSlot);
#endif

	nNeoEnforceSpriteLimit[nSlot] = 0; // off by default

	if (!strcmp(BurnDrvGetTextA(DRV_NAME), "bstars") || !strcmp(BurnDrvGetTextA(DRV_NAME), "bstarsh")) {
		nNeoEnforceSpriteLimit[nSlot] = 1; // bstars needs this for proper homerun cutscene
	}

	return 0;
}

void NeoExitSprites(INT32 nSlot)
{
#if defined(__PS3__) && defined(__PSL1GHT__)
	if (g_neo_vram_cached_slot == nSlot || nSlot == 0) {
		NeoSpriteVramCacheExit();
	}
#endif
	BurnFree(NeoTileAttrib[nSlot]);
	NeoTileAttribActive = NULL;
}
