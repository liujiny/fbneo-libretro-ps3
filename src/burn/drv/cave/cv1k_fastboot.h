// Optional startup RAM diagnostic bypass for three verified CV1000 sets.
// The program is decompressed into RAM by the game before this can be applied.
// Leave the loader, RAM initialization, flash loading and service tests intact.
#ifndef FBNEO_CV1K_FASTBOOT_H
#define FBNEO_CV1K_FASTBOOT_H

#ifdef __PS3__
#include "ps3_memory_pool.h"
#endif

#if defined(SH3_STATIC_REC) && !defined(SH3_STATIC_HASH_DISPATCH)
typedef void (*Sh3BlockFn)(void *);
extern Sh3BlockFn g_ram_blocks[];
#endif

struct Cv1kBootPatch {
	const char *name;
	UINT32 crc, entry, caller, literal;
	int layout; // 0: DFK context, 1: SDOJ context
};

static const Cv1kBootPatch cv1k_boot_patches[] = {
	{"dfkbl",   0x8092ca9d, 0x2314f0, 0x231350, 0x2314a0, 0},
	{"ddpdfk",  0x9976d699, 0x22fe20, 0x22fc80, 0x22fdd0, 0},
	{"ddpsdoj", 0xe2a4411c, 0x21e850, 0x21e6a0, 0x21e804, 1}
};
static const Cv1kBootPatch *cv1k_boot_pending;
static unsigned cv1k_boot_checks;

static void cv1k_boot_prepare()
{
	cv1k_boot_pending = NULL; cv1k_boot_checks = 0;
	if (DrvDips[3] & 0x40) return;
	BurnRomInfo rom; BurnDrvGetRomInfo(&rom, 0);
	for (unsigned i = 0; i < sizeof(cv1k_boot_patches) / sizeof(cv1k_boot_patches[0]); ++i) {
		const Cv1kBootPatch &p = cv1k_boot_patches[i];
		if (rom.nCrc == p.crc && !strcmp(BurnDrvGetTextA(DRV_NAME), p.name)) {
			cv1k_boot_pending = &p; break;
		}
	}
}

static bool cv1k_boot_words(UINT32 offset, const UINT16 *words, unsigned count)
{
	const UINT16 *ram = (const UINT16 *)(DrvMainRAM + offset);
	for (unsigned i = 0; i < count; ++i) if (ram[i] != words[i]) return false;
	return true;
}

static void cv1k_boot_step()
{
	if (!cv1k_boot_pending) return;
	if ((DrvDips[3] & 0x40) || ++cv1k_boot_checks > 960) { cv1k_boot_pending = NULL; return; }
	const Cv1kBootPatch &p = *cv1k_boot_pending;
	static const UINT16 entry[] = {0x2f86,0x2f96,0x2fa6,0xe900,0x2fb6,0x6a43,0x2fc6,0x2fd6,0x2fe6};
	static const UINT16 caller[2][16] = {
		{0xd853,0x480b,0x54e6,0x2008,0x8bea,0x53e6,0x5036,0x2008,0x8be6,0x5237,0x2228,0x8be3,0x5834,0x2888,0x8908,0x78ff},
		{0xdb58,0x4b0b,0x64d3,0x2008,0x8bd8,0x5cd8,0x2cc8,0x8bd5,0x50d9,0x2008,0x8bd2,0x58d6,0x2888,0x8909,0x78ff,0xafcd}
	};
	UINT16 target[] = {(UINT16)((0x0c000000 + p.entry) >> 16), (UINT16)p.entry};
	if (!cv1k_boot_words(p.entry, entry, sizeof(entry) / sizeof(entry[0]))) return;
	if (p.caller != 0 && !cv1k_boot_words(p.caller, caller[p.layout], 16)) return;
	if (p.literal != 0 && !cv1k_boot_words(p.literal, target, 2)) return;
	// Return "finished", mark the diagnostic phase complete, clear only its
	// post-test display timer. This callback's writes otherwise only test and
	// restore RAM; it performs no required memory allocation or initialization.
	UINT16 *code = (UINT16 *)(DrvMainRAM + p.entry);
	code[0] = 0xe003;                         // mov #3,r0
	code[1] = p.layout ? 0x1405 : 0x1403;      // mov.l r0,@(phase,r4)
	code[2] = 0xe000;                         // mov #0,r0 (finished)
	code[3] = p.layout ? 0x1406 : 0x1404;      // mov.l r0,@(timer,r4)
	code[4] = 0x000b; code[5] = 0x0009;      // rts; nop
	bprintf(0, _T("CV1000: %s startup RAM test skipped (verified %06x)\n"), p.name, p.entry);
#ifdef __PS3__
	ps3_mem_diag_print("[CV1K] %s startup RAM test skipped (verified %06x)\n", p.name, p.entry);
#endif
#if defined(SH3_STATIC_REC) && !defined(SH3_STATIC_HASH_DISPATCH)
	g_ram_blocks[(p.entry) >> 1] = 0;
#endif
	cv1k_boot_pending = NULL;
}

#ifdef SH3_STATIC_REC
extern "C" {
void Sh3SetFastbootState(uint32_t pc, uint32_t r15, uint32_t sr, uint32_t vbr, uint32_t gbr);
void Sh3SetFastbootPR(uint32_t pr);
void Sh3SetFastbootFullState(
    uint32_t pc, uint32_t pr, uint32_t sr, uint32_t vbr, uint32_t gbr,
    uint32_t mach, uint32_t macl,
    const uint32_t *r, const uint32_t *r_bank);
void sh3_lower_write_b(UINT32 a, UINT8 d);
void sh3_lower_write_w(UINT32 a, UINT16 d);
void sh3_lower_write_l(UINT32 a, UINT32 d);
void sh3_upper_write_b(UINT32 a, UINT8 d);
void sh3_upper_write_w(UINT32 a, UINT16 d);
void sh3_upper_write_l(UINT32 a, UINT32 d);
}

static int cv1k_fastboot_preload_ram()
{
	const char *paths[] = {
		"/dev_hdd0/tmp/ddpdfk_ram_init.bin",
		"/dev_hdd0/game/SSNE10001/USRDIR/ddpdfk_ram_init.bin",
		"/dev_hdd0/game/CAVE00001/USRDIR/ddpdfk_ram_init.bin",
		"/dev_hdd0/ROMS/ddpdfk_ram_init.bin",
		"roms/ddpdfk/ddpdfk_ram_init.bin",
		NULL
	};
	FILE *f = NULL;
	const char *found_path = NULL;
	for (int i = 0; paths[i]; ++i) {
		const char mode[] = {'r', 'b', 0};
		f = fopen(paths[i], mode);
		if (f) {
			found_path = paths[i];
			break;
		}
	}
	if (!f) {
		bprintf(0, _T("[FASTBOOT] ddpdfk_ram_init.bin not found, running normal boot\n"));
		return 0;
	}

	size_t n = fread(DrvMainRAM, 1, 0x1000000, f);
	fclose(f);
	bprintf(0, _T("[FASTBOOT] Loaded %u bytes from %s into DrvMainRAM\n"), (unsigned)n, found_path);
	if (n < 0x800000) return 0;

	// Apply verified RAM diagnostic bypass patch at 0x22fe20
	UINT16 *code = (UINT16 *)(DrvMainRAM + 0x22fe20);
	code[0] = 0xe003; // mov #3, r0
	code[1] = 0x1403; // mov.l r0, @(phase, r4)
	code[2] = 0xe000; // mov #0, r0
	code[3] = 0x1404; // mov.l r0, @(timer, r4)
	code[4] = 0x000b; // rts
	code[5] = 0x0009; // nop
	bprintf(0, _T("[FASTBOOT] Applied RAM test bypass patch at DrvMainRAM+0x22fe20\n"));

	// Restore exception vector stubs into DrvMainRAM
	if (DrvMainROM) {
		memcpy(DrvMainRAM + 0x100, DrvMainROM + 0x1dc, 16);
		memcpy(DrvMainRAM + 0x400, DrvMainROM + 0x1ec, 16);
		memcpy(DrvMainRAM + 0x600, DrvMainROM + 0x1fc, 20);
		bprintf(0, _T("[FASTBOOT] Restored exception vectors at 0x100, 0x400, 0x600\n"));
	}

	// Initialize EPIC12 blitter (ROM boot does mov.l 0, @0xb8000010)
	epic12_blitter_write(0x08, 0);
	epic12_blitter_write(0x14, 0);
	epic12_blitter_write(0x18, 0);
	epic12_blitter_write(0x40, 0);
	epic12_blitter_write(0x44, 0);
	bprintf(0, _T("[FASTBOOT] Initialized EPIC12 blitter\n"));

	// Zero work area at 0x1de02c (ROM boot does jsr 0x0c1de164)
	memset(DrvMainRAM + 0x1de02c, 0, 0x4e * 4);

	// Cancel any pending boot step since RAM is already loaded and patched
	cv1k_boot_pending = NULL;

	// Synchronize full SH-3 hardware register state configured during Bootloader:
	Sh3Open(0);

	// SH-3 Upper on-chip registers (WTCSR, WTCNT, INTC, Standby, CCR)
	sh3_upper_write_w(0xffffff86, 0xa500);
	sh3_upper_write_w(0xffffff86, 0xa507);
	sh3_upper_write_w(0xffffff84, 0x5a00);
	sh3_upper_write_w(0xffffff80, 0x0112);

	sh3_upper_write_w(0xffffff60, 0xc008);
	sh3_upper_write_w(0xffffff62, 0x39f0);
	sh3_upper_write_w(0xffffff64, 0x9551);
	sh3_upper_write_w(0xffffff66, 0xfdd7);
	sh3_upper_write_w(0xffffff68, 0x543c);

	sh3_upper_write_w(0xffffff72, 0xa560);
	sh3_upper_write_w(0xffffff70, 0xa500);
	sh3_upper_write_w(0xffffff6e, 0xa510);
	sh3_upper_write_w(0xffffe880, 0xa510);

	sh3_upper_write_l(0xffffffec, 1); // CCR

	// SH-3 Lower on-chip registers (BCR, Ports)
	sh3_lower_write_w(0x04000010, 0x2000); // BCR1
	sh3_lower_write_w(0x04000016, 0x0430); // BCR2
	sh3_lower_write_w(0x04000060, 0x0001); // DMAOR DME=1

	sh3_lower_write_w(0x04000104, 0xaaaa); // PCCR
	sh3_lower_write_w(0x04000106, 0xaaaa); // PDCR
	sh3_lower_write_w(0x04000114, 0xaaaa); // PLCR
	sh3_lower_write_w(0x04000110, 0xa544); // PJCR
	sh3_lower_write_w(0x04000108, 0x1944); // PECR
	sh3_lower_write_b(0x04000128, 0x19);   // PEDR
	sh3_lower_write_w(0x0400010a, 0x0009); // PFCR
	sh3_lower_write_w(0x0400010c, 0x0000); // PGCR
	sh3_lower_write_w(0x0400010e, 0x0000); // PHCR
	sh3_lower_write_w(0x04000116, 0x0000); // SCPCR

	// Set CPU registers to fastboot entry point:
	// PC = 0x0C1E3C70
	// R15 = 0x0D000000
	// SR = 0x40000000 (MD=1, RB=0, BL=0, IMASK=0)
	// VBR = 0x8C000000
	// GBR = 0xFFFFFF00 (ROM initializes GBR to 0xFFFFFF00 at 0x000a)
	Sh3SetFastbootState(0x0C1E3C70, 0x0D000000, 0x40000000, 0x8C000000, 0xFFFFFF00);
	Sh3Close();

	return 1;
}

static int cv1k_fastboot_preload_ram_mmpork()
{
	const char *paths[] = {
		"/dev_hdd0/tmp/mmpork_ram_init.bin",
		"/dev_hdd0/game/CAVE00002/USRDIR/mmpork_ram_init.bin",
		"/dev_hdd0/game/SSNE10001/USRDIR/mmpork_ram_init.bin",
		"/dev_hdd0/ROMS/mmpork_ram_init.bin",
		"roms/mmpork/mmpork_ram_init.bin",
		NULL
	};
	FILE *f = NULL;
	const char *found_path = NULL;
	for (int i = 0; paths[i]; ++i) {
		const char mode[] = {'r', 'b', 0};
		f = fopen(paths[i], mode);
		if (f) {
			found_path = paths[i];
			break;
		}
	}
	if (!f) {
		bprintf(0, _T("[FASTBOOT] mmpork_ram_init.bin not found, running normal boot\n"));
#ifdef __PS3__
		ps3_mem_diag_print("[FASTBOOT] mmpork_ram_init.bin not found, running normal boot\n");
#endif
		return 0;
	}

	size_t max_bytes = 0x800000; // Muchi Muchi Pork is Type A/B/C with 8MB DrvMainRAM (0x800000)
	size_t n = fread(DrvMainRAM, 1, max_bytes, f);
	fclose(f);
	bprintf(0, _T("[FASTBOOT] Loaded %u bytes from %s into DrvMainRAM\n"), (unsigned)n, found_path);
#ifdef __PS3__
	ps3_mem_diag_print("[FASTBOOT] Loaded %u bytes from %s into DrvMainRAM\n", (unsigned)n, found_path);
#endif
	if (n < 0x400000) return 0;

	// Cancel any pending boot step since RAM is already loaded
	cv1k_boot_pending = NULL;

	// Initialize EPIC12 blitter (ROM boot does mov.l 0, @0xb8000010)
	epic12_blitter_write(0x08, 0);
	epic12_blitter_write(0x14, 0);
	epic12_blitter_write(0x18, 0);
	epic12_blitter_write(0x40, 0);
	epic12_blitter_write(0x44, 0);

	// Synchronize full SH-3 hardware register state:
	Sh3Open(0);

	// SH-3 Upper on-chip registers (WTCSR, WTCNT, INTC, Standby, CCR)
	sh3_upper_write_w(0xffffff86, 0xa500);
	sh3_upper_write_w(0xffffff86, 0xa507);
	sh3_upper_write_w(0xffffff84, 0x5a00);
	sh3_upper_write_w(0xffffff80, 0x0112);

	sh3_upper_write_w(0xffffff60, 0xc008);
	sh3_upper_write_w(0xffffff62, 0x39f0);
	sh3_upper_write_w(0xffffff64, 0x9551);
	sh3_upper_write_w(0xffffff66, 0xfdd7);
	sh3_upper_write_w(0xffffff68, 0x543c);

	sh3_upper_write_w(0xffffff72, 0xa560);
	sh3_upper_write_w(0xffffff70, 0xa500);
	sh3_upper_write_w(0xffffff6e, 0xa510);
	sh3_upper_write_w(0xffffe880, 0xa510);

	sh3_upper_write_l(0xffffffec, 1); // CCR

	// SH-3 Lower on-chip registers (BCR, Ports)
	sh3_lower_write_w(0x04000010, 0x2000); // BCR1
	sh3_lower_write_w(0x04000016, 0x0430); // BCR2
	sh3_lower_write_w(0x04000060, 0x0001); // DMAOR DME=1

	sh3_lower_write_w(0x04000104, 0xaaaa); // PCCR
	sh3_lower_write_w(0x04000106, 0xaaaa); // PDCR
	sh3_lower_write_w(0x04000114, 0xaaaa); // PLCR
	sh3_lower_write_w(0x04000110, 0xa544); // PJCR
	sh3_lower_write_w(0x04000108, 0x1944); // PECR
	sh3_lower_write_b(0x04000128, 0x19);   // PEDR
	sh3_lower_write_w(0x0400010a, 0x0009); // PFCR
	sh3_lower_write_w(0x0400010c, 0x0000); // PGCR
	sh3_lower_write_w(0x0400010e, 0x0000); // PHCR
	sh3_lower_write_w(0x04000116, 0x0000); // SCPCR

	// Set CPU registers to fastboot entry point:
	// PC = 0x0c0603d0 (True C main() of Muchi Muchi Pork!)
	// R15 = 0x0c800000 (8MB RAM top)
	// SR = 0x40000000 (MD=1, RB=0, BL=0, IMASK=0)
	// VBR = 0x8c000000
	// GBR = 0xffffff00
	Sh3SetFastbootState(0x0c0603d0, 0x0c800000, 0x40000000, 0x8c000000, 0xffffff00);
	Sh3Close();
	return 1;
}

static int cv1k_fastboot_preload_ram_ibara()
{
	const char *paths[] = {
		"/dev_hdd0/tmp/ibara_ram_init.bin",
		"/dev_hdd0/game/CAVE00003/USRDIR/ibara_ram_init.bin",
		"/dev_hdd0/game/SSNE10001/USRDIR/ibara_ram_init.bin",
		"/dev_hdd0/ROMS/ibara_ram_init.bin",
		"roms/ibara/ibara_ram_init.bin",
		NULL
	};
	FILE *f = NULL;
	const char *found_path = NULL;
	for (int i = 0; paths[i]; i++) {
		f = fopen(paths[i], "rb");
		if (f) {
			found_path = paths[i];
			break;
		}
	}
	if (!f) {
		bprintf(0, _T("[FASTBOOT] ibara_ram_init.bin not found, running normal boot\n"));
#ifdef __PS3__
		ps3_mem_diag_print("[FASTBOOT] ibara_ram_init.bin not found, running normal boot\n");
#endif
		return 0;
	}

	size_t max_bytes = 0x800000; /* ibara uses Type A/B/C 8MB DrvMainRAM */
	size_t n = fread(DrvMainRAM, 1, max_bytes, f);
	fclose(f);
	bprintf(0, _T("[FASTBOOT] Loaded %u bytes from %s into DrvMainRAM\n"), (unsigned)n, found_path);
#ifdef __PS3__
	ps3_mem_diag_print("[FASTBOOT] Loaded %u bytes from %s into DrvMainRAM\n", (unsigned)n, found_path);
#endif
	if (n < 0x400000) return 0;

	/* Initialize EPIC12 blitter regs cleanly (matches ibara_program.bin) */
	epic12_blitter_write(0x08, 0);
	epic12_blitter_write(0x10, 0);
	epic12_blitter_write(0x14, 0);
	epic12_blitter_write(0x18, 0);
	epic12_blitter_write(0x40, 0);
	epic12_blitter_write(0x44, 0);

	/* Program SH3 hardware registers matching ibara_program.bin (0x0000..0x0080) */
	Sh3Open(0);
	sh3_upper_write_w(0xffffff86, 0xa500);
	sh3_upper_write_w(0xffffff86, 0xa507);
	sh3_upper_write_w(0xffffff84, 0x5a00);
	sh3_upper_write_w(0xffffff80, 0x0112);
	sh3_upper_write_w(0xffffff60, 0xc008);
	sh3_upper_write_w(0xffffff62, 0x39f0);
	sh3_upper_write_w(0xffffff64, 0x9551);
	sh3_upper_write_w(0xffffff66, 0xfdd7);
	sh3_upper_write_w(0xffffff68, 0x543c);
	sh3_upper_write_w(0xffffff72, 0xa560);
	sh3_upper_write_w(0xffffff70, 0xa500);
	sh3_upper_write_w(0xffffff6e, 0xa510);
	sh3_upper_write_w(0xffffe880, 0x0000);
	sh3_upper_write_l(0xffffffec, 1); /* CCR */

	sh3_lower_write_w(0x04000010, 0x8000); /* ICR1 IRL mode */
	sh3_lower_write_w(0x04000104, 0xaaaa); /* PCCR */
	sh3_lower_write_w(0x04000106, 0xaaaa); /* PDCR */
	sh3_lower_write_w(0x04000114, 0xaaaa); /* PLCR */
	sh3_lower_write_w(0x04000110, 0xa544); /* PJCR */
	sh3_lower_write_w(0x04000108, 0x1944); /* PECR */
	sh3_lower_write_b(0x04000128, 0x19);   /* PEDR |= 0x10 */
	sh3_lower_write_w(0x0400010a, 0x0009); /* PFCR */
	sh3_lower_write_w(0x0400010c, 0x0000); /* PGCR */
	sh3_lower_write_w(0x0400010e, 0x0000); /* PHCR */
	sh3_lower_write_w(0x04000116, 0x0000); /* SCPCR */

	/* Set SH3 CPU post-decompression entrypoint (0x0c04eb20, PR=0x000000e8, SR=0x700000f1) */
	Sh3SetFastbootState(0x0c04eb20, 0x0c800000, 0x700000f1, 0x8c000000, 0xffffff00);
	Sh3SetFastbootPR(0x000000e8);
	Sh3Close();
	return 1;
}
#endif
#endif
