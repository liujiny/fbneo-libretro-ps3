// pgm2_run.cpp - PGM2 (IGS036) platform CPU / memory / I/O emulation
//
// Hardware reference (from MAME pgm2.cpp):
//   CPU:   ARM946E-S (IGS036) @ ~100 MHz
//   Video: IGS037 sprite/tilemap chip
//   Sound: YMZ774-S (embedded)
//
// Memory map (verified from MAME pgm2_state::pgm2_map):
//   0x00000000-0x00003FFF  Internal boot ROM (16 KB)
//   0x02000000-0x0200FFFF  Battery-backed SRAM (64 KB)
//   0x10000000-0x10FFFFFF  External Flash ROM (up to 16 MB)
//   0x20000000-0x2007FFFF  Main RAM (512 KB)
//   0x30000000-0x30001FFF  Sprite OAM / move RAM (8 KB, matches MAME pgm2_map)
//   0x30020000-0x30021FFF  BG videoram (8 KB, matches MAME pgm2_map)
//   0x30040000-0x30045FFF  FG (text) videoram (24 KB)
//   0x30060000-0x30063FFF  Sprite palette (16 KB, 32-bit xRGB888)
//   0x30080000-0x30081FFF  BG palette (8 KB, 32-bit xRGB888)
//   0x300A0000-0x300A07FF  TX/FG palette (2 KB, 32-bit xRGB888)
//   0x300C0000-0x300C01FF  Sprite zoom table (512 B)
//   0x300E0000-0x300E03FF  Line scroll RAM
//   0x30100000-0x301000FF  Shared RAM (MCU)
//   0x30120000-0x3012003F  Video registers (bgscroll, fgscroll, vidmode…)
//   0x40000000-0x40000003  YMZ774 I/O
//   0x03900000-0x03900003  INPUTS0 (32-bit, 4 players + coins)
//   0x03A00000-0x03A00003  INPUTS1 (32-bit, starts + service)
//
// DIP / IRQ:
//   VBLANK → IRQ 12 via ARM AIC (simulated as ARM7_IRQ_LINE)

#include "pgm2.h"
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
#include "ps3_benchmark.h"
#endif
#include "pgm2_crypt.h"
#include <stdarg.h>
#include <stdio.h>
#include <time.h>
#if defined(__PSL1GHT__)
#include <sys/systime.h>
#include <ppu-lv2.h>
#include <sys/file.h>
#include <sys/thread.h>
#include <lv2/thread.h>
#include <sys/sem.h>
#include <sys/mutex.h>
#include <lv2/sysfs.h>
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <rsx/nv40.h>
#include <malloc.h>
extern "C" gcmContextData *ps3_rsx_ensure_context(void);
extern "C" void ps3_rsx_ctx_lock(void);
extern "C" void ps3_rsx_ctx_unlock(void);
extern "C" s32 rsxContextCallback(gcmContextData *context, u32 count);
extern "C" void ps3_rsx_show_loading_progress(const char *title, const char *detail, int percent) __attribute__((weak));
extern "C" int  ps3_rsx_is_video_initialized(void) __attribute__((weak));
static uint32_t pgm2_psl1ght_avail_kib();
#endif

// ---------------------------------------------------------------------------
// PGM2 Logging System
// ---------------------------------------------------------------------------
#define PGM2_LOG_ENABLED 0

// Unified category logging macro
#if PGM2_LOG_ENABLED
    #define PGM2_LOG(category, format, ...) bprintf(PRINT_NORMAL, _T("[PGM2][%s] " format _T("\n")), _T(category), ##__VA_ARGS__)
#else
    #define PGM2_LOG(category, format, ...) ((void)0)
#endif

// Logging categories
#define PGM2_LOG_SYS     "SYS"
#define PGM2_LOG_CARD    "CARD"
#define PGM2_LOG_BOOT    "BOOT"
#define PGM2_LOG_AIC     "AIC"
#define PGM2_LOG_MCU     "MCU"
#define PGM2_LOG_PIO     "PIO"
#define PGM2_LOG_MODULE  "MODULE"
#define PGM2_LOG_FRAME   "FRAME"
#define PGM2_LOG_DIAG    "DIAG"

// ---------------------------------------------------------------------------
// Public memory areas
// ---------------------------------------------------------------------------
UINT8 *Pgm2IntROM        = NULL;
INT32  Pgm2IntROMLen     = 0;
UINT8 *Pgm2ArmROM        = NULL;
UINT8 *Pgm2ArmRAM        = NULL;
UINT8 *Pgm2SprROM        = NULL;
UINT8 *Pgm2TileROM       = NULL;
UINT8 *Pgm2SndROM        = NULL;
UINT8 *Pgm2PalRAM        = NULL;
UINT8 *Pgm2VidRAM        = NULL;
UINT8 *Pgm2SharedRAM     = NULL;
UINT8 *Pgm2ExtRAM        = NULL;
UINT8 *Pgm2Cards[4]      = {NULL, NULL, NULL, NULL};

INT32  Pgm2ArmROMLen  = 0;
INT32  Pgm2BgROMLen   = 0;
INT32  Pgm2SprROMLen  = 0;
INT32  Pgm2TileROMLen = 0;
INT32  Pgm2SndROMLen  = 0;

UINT8  Pgm2Input[10]      = { 0 };					// [0-3]=P1, [4-6]=P2/P3, [7-9]=DipA-DipC
UINT8  Pgm2InputPort0[32] = { 0 };
UINT8  Pgm2InputPort1[32] = { 0 };
UINT8  Pgm2Dip[3]         = { 0xff, 0x00, 0x00 };	// [0]=DipA, [1]=DipB(Region), [2]=DipC(Cardless)
UINT8  Pgm2Reset           = 0;

static ClearOpposite<4, UINT8> Pgm2ClearOpposite;

INT32  Pgm2RomPreDecrypted          = 0;	// 1 = original ROM is pre-decrypted (persists across reset)

// Region hack address - some games need this set before reset
static UINT32 Pgm2RegionHackAddress = 0;

// Encryption support (runtime decryption via internal boot ROM)
static UINT8 *Pgm2ArmROMEncrypted = NULL;     // encrypted backup for reset
static INT32  Pgm2HasDecrypted = 0;            // prevents double decryption
static INT32  Pgm2HasDecrypted_Cached = 0;     // prevents double decryption
static UINT8  Pgm2EncryptTable[0x100] = {0};  // captured from writes to 0xFFFFFC00
static INT32  Pgm2EncWriteCount = 0;
static INT32  Pgm2VideoRegLogCount = 0;
static INT32  Pgm2SharedLogCount = 0;
static INT32  Pgm2McuReadLogCount = 0;
static INT32  Pgm2PostDecryptFrameCount = 0;
INT32  Pgm2RtcFrameCounter = 0;
static UINT32 Pgm2IntRomOriginal3C44 = 0;     // original instruction at 0x3C44 before NOP patch
static UINT32 Pgm2IntRomOriginal27F0 = 0;     // original instruction at 0x27F0 before delay patch
static UINT32 Pgm2IntRomOriginal27FC = 0;     // original instruction at 0x27FC before delay patch
static INT32  Pgm2IntRomNeedRestore = 0;       // 1 = need to restore all patches after boot passes them
static INT32  Pgm2ArmROMFileLen = 0;          // actual ROM file size (e.g. 0x800000)
static INT32  Pgm2CardRomIndex = -1;
static INT32  Pgm2SramRomIndex = 10;
static INT32  Pgm2ArmRomIndex = 1;
static INT32  Pgm2PerSlotCardIndex[4] = {-1, -1, -1, -1};
static INT32  Pgm2CardLogCount = 0;

static const INT32 PGM2_NUM_CARD_SLOTS = 4;
static const INT32 PGM2_CARD_SIZE = 0x108;
static const INT32 PGM2_CARD_DATA_SIZE = 0x100;
static bool Pgm2CardAuthenticated[4] = {false, false, false, false};
INT32  Pgm2MaxCardSlots = 0;
INT32  Pgm2ActiveCardSlot = 0;
bool   Pgm2CardInserted[4] = {false, false, false, false};

// Speed hack variables
static UINT32 Pgm2SpeedHackAddr[2]  = { 0, 0 };
static UINT32 Pgm2SpeedHackPC[2][4] = {0};

// RAM/ROM board (ddpdojt) — 2MB of writable RAM at 0x10000000, ROM at 0x10200000
UINT8 *Pgm2RomBoardRAM     = NULL;
INT32  Pgm2RomBoardRAMSize = 0;
static INT32  Pgm2DecryptWordOffset = 0;

// Sprite layout offsets (set by ROM loader, used by pgm2_draw.cpp)
INT32  Pgm2MaskROMOffset  = 0;   // byte offset in SprROM where mask data starts
INT32  Pgm2MaskROMLen     = 0;   // total mask data bytes
INT32  Pgm2ColourROMOffset = 0;  // byte offset in SprROM where colour data starts

// KOV3 module support
static INT32  Pgm2HasKov3Module = 0;
static INT32  Pgm2HasDecryptedKov3Module = 0;
static INT32  Pgm2HasDecryptedKov3Module_Cached = 0;
static const UINT8 *Pgm2ModuleKey = NULL;
static const UINT8 *Pgm2ModuleSum = NULL;
static UINT32 Pgm2ModuleAddrXor = 0;
static UINT16 Pgm2ModuleDataXor = 0;
static INT32  Pgm2ModuleClkCnt = 0;
static INT32  Pgm2ModulePrevState = 0;
static INT32  Pgm2ModuleInLatch = 0;
static INT32  Pgm2ModuleOutLatch = 0;
static UINT8  Pgm2ModuleRcvBuf[10] = {0};
static UINT8  Pgm2ModuleSendBuf[10] = {0};
static INT32  Pgm2ModuleSumRead = 0;
static UINT32 Pgm2PioOutData = 0;

static INT32 nCyclesExtra;
static INT32 Pgm2ArmRomModified = 0;

#if PS3_PGM2_FILE_CACHE
UINT8 *Pgm2BgPageCache = NULL;
INT32  Pgm2BgPageTag[PGM2_PS3_BG_CACHE_PAGES];
UINT8  Pgm2BgSetLru[PGM2_PS3_BG_CACHE_PAGES >> 2];
INT32  nPgm2BgFileCacheActive = 0;

UINT8 *Pgm2MaskPageCache = NULL;
INT32  Pgm2MaskPageTag[PGM2_PS3_MASK_CACHE_PAGES];
UINT8  Pgm2MaskSetLru[PGM2_PS3_MASK_CACHE_PAGES >> 2];
INT32  nPgm2MaskFileCacheActive = 0;

UINT8 *Pgm2ColPageCache = NULL;
INT32  Pgm2ColPageTag[PGM2_PS3_COL_CACHE_PAGES];
UINT8  Pgm2ColSetLru[PGM2_PS3_COL_CACHE_PAGES >> 2];
INT32  nPgm2ColFileCacheActive = 0;

UINT8 *Pgm2SndPageCache = NULL;
INT32  Pgm2SndPageTag[PGM2_PS3_SND_CACHE_PAGES];
UINT8  Pgm2SndSetLru[PGM2_PS3_SND_CACHE_PAGES >> 2];
INT32  nPgm2SndFileCacheActive = 0;
UINT8 *Pgm2SndHdrBuf    = NULL;
UINT32 Pgm2SndHdrLen    = 0;
UINT8 *Pgm2SndTailBuf   = NULL;
UINT32 Pgm2SndTailStart = 0;
UINT32 Pgm2SndTailLen   = 0;

#if defined(__PSL1GHT__)
typedef s32 pgm2_cache_fh_t;
#define PGM2_CACHE_FH_INVALID (-1)
static inline bool pgm2_cache_fh_valid(pgm2_cache_fh_t fh) { return fh >= 0; }
static inline pgm2_cache_fh_t pgm2_cache_fh_open(const char *path)
{
    s32 fd = -1;
    return (sysLv2FsOpen(path, SYS_O_RDONLY, &fd, 0, NULL, 0) == 0) ? fd : -1;
}
static inline pgm2_cache_fh_t pgm2_cache_fh_create(const char *path)
{
    s32 fd = -1;
    return (sysLv2FsOpen(path, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, 0666, NULL, 0) == 0) ? fd : -1;
}
static inline void pgm2_cache_fh_close(pgm2_cache_fh_t &fh)
{
    if (fh >= 0) { sysLv2FsClose(fh); fh = -1; }
}
static inline bool pgm2_cache_fh_seek(pgm2_cache_fh_t fh, uint64_t off)
{
    if (fh < 0) return false;
    u64 pos = 0;
    return sysLv2FsLSeek64(fh, (s64)off, SEEK_SET, &pos) == 0;
}
static inline size_t pgm2_cache_fh_read_seq(pgm2_cache_fh_t fh, void *dst, size_t want)
{
    if (fh < 0) return 0;
    UINT8 *p = (UINT8 *)dst;
    size_t done = 0;
    while (done < want) {
        u64 got = 0;
        if (sysLv2FsRead(fh, p + done, (u64)(want - done), &got) != 0 || got == 0)
            break;
        done += (size_t)got;
    }
    return done;
}
static inline bool pgm2_cache_fh_write_all(pgm2_cache_fh_t fh, const void *src, size_t len)
{
    if (fh < 0) return false;
    const UINT8 *p = (const UINT8 *)src;
    size_t done = 0;
    while (done < len) {
        u64 wrote = 0;
        if (sysLv2FsWrite(fh, p + done, (u64)(len - done), &wrote) != 0 || wrote == 0)
            return false;
        done += (size_t)wrote;
    }
    return true;
}
static inline size_t pgm2_cache_fh_read_at(pgm2_cache_fh_t fh, uint64_t off, void *dst, size_t want)
{
    if (!pgm2_cache_fh_seek(fh, off)) return 0;
    return pgm2_cache_fh_read_seq(fh, dst, want);
}
#else
typedef FILE *pgm2_cache_fh_t;
#define PGM2_CACHE_FH_INVALID NULL
static inline bool pgm2_cache_fh_valid(pgm2_cache_fh_t fh) { return fh != NULL; }
static inline pgm2_cache_fh_t pgm2_cache_fh_open(const char *path) { return fopen(path, "rb"); }
static inline pgm2_cache_fh_t pgm2_cache_fh_create(const char *path) { return fopen(path, "wb"); }
static inline void pgm2_cache_fh_close(pgm2_cache_fh_t &fh) { if (fh) { fclose(fh); fh = NULL; } }
static inline bool pgm2_cache_fh_seek(pgm2_cache_fh_t fh, uint64_t off) { return fh && fseek(fh, (long)off, SEEK_SET) == 0; }
static inline size_t pgm2_cache_fh_read_seq(pgm2_cache_fh_t fh, void *dst, size_t want) { return fh ? fread(dst, 1, want, fh) : 0; }
static inline bool pgm2_cache_fh_write_all(pgm2_cache_fh_t fh, const void *src, size_t len) { return fh && fwrite(src, 1, len, fh) == len; }
static inline size_t pgm2_cache_fh_read_at(pgm2_cache_fh_t fh, uint64_t off, void *dst, size_t want)
{
    if (!pgm2_cache_fh_seek(fh, off)) return 0;
    return pgm2_cache_fh_read_seq(fh, dst, want);
}
#endif

static char g_pgm2_prog_title[96];

static void pgm2_progress_begin()
{
#if defined(__PSL1GHT__)
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    snprintf(g_pgm2_prog_title, sizeof(g_pgm2_prog_title), "PGM2 Cache: %s",
        (drv && drv[0]) ? drv : "Loading");
    if (ps3_rsx_show_loading_progress)
        ps3_rsx_show_loading_progress(g_pgm2_prog_title, "Preparing ROMs...", 0);
#endif
}

static void pgm2_progress_report(const char *detail, int percent)
{
#if defined(__PSL1GHT__)
    if (ps3_rsx_show_loading_progress)
        ps3_rsx_show_loading_progress(g_pgm2_prog_title[0] ? g_pgm2_prog_title : "PGM2 Cache",
            detail, percent);
#else
    (void)detail; (void)percent;
#endif
}

static void pgm2_progress_end()
{
#if defined(__PSL1GHT__)
    if (ps3_rsx_show_loading_progress)
        ps3_rsx_show_loading_progress(NULL, NULL, -1);
    g_pgm2_prog_title[0] = '\0';
#endif
}

enum {
    PGM2_VRAM_PACK_RAW  = 0,
    PGM2_VRAM_PACK_6BPP = 1, /* COL: 4 pixels -> 3 bytes (12288 B/page) */
    PGM2_VRAM_PACK_7BPP = 2  /* BG:  8 pixels -> 7 bytes (14336 B/page) */
};

struct Pgm2VramBacking {
    UINT8  *vram;           /* RSX VRAM allocation (128B aligned) */
    UINT32  local_offset;   /* gcmAddressToOffset(vram) for hardware M2MF DMA */
    UINT32  active_pages;   /* pages stored in VRAM after trailing trim or sparse compaction */
    UINT32  total_pages;    /* total logical 16 KiB pages */
    UINT32  vram_bytes;     /* actual RSX VRAM bytes allocated */
    UINT32  page_stride;    /* 16384 (raw), 12288 (6bpp COL), or 14336 (7bpp BG) */
    UINT8   pack_mode;      /* PGM2_VRAM_PACK_* */
    UINT8   has_tail_tpl;   /* 1 = pages >= active_pages match tail_tpl (or zero) */
    UINT8   tail_is_zero;   /* 1 = tail_tpl is all zero bytes */
    UINT8   partial_prefix; /* 1 = only [0..active_pages-1] resident in VRAM; >= active_pages falls back to HDD */
    UINT8  *tail_tpl;       /* 16 KiB template when has_tail_tpl && !tail_is_zero */
    UINT16 *sparse_map;     /* NULL = dense; non-NULL: [total_pages] -> compact VRAM page or 0xFFFF=zero */
};

static pgm2_cache_fh_t g_pgm2_bg_cache_file = PGM2_CACHE_FH_INVALID;
static pgm2_cache_fh_t g_pgm2_mask_cache_file = PGM2_CACHE_FH_INVALID;
static pgm2_cache_fh_t g_pgm2_col_cache_file = PGM2_CACHE_FH_INVALID;
static pgm2_cache_fh_t g_pgm2_snd_cache_file = PGM2_CACHE_FH_INVALID;
static Pgm2VramBacking g_pgm2_bg_vram   = {0};
static Pgm2VramBacking g_pgm2_mask_vram = {0};
static Pgm2VramBacking g_pgm2_col_vram  = {0};
static Pgm2VramBacking g_pgm2_snd_vram  = {0};
static UINT32 g_pgm2_vram_misses = 0, g_pgm2_hdd_misses = 0;
static UINT32 g_pgm2_vram_dma_xfers = 0, g_pgm2_vram_cpu_xfers = 0, g_pgm2_vram_tail_hits = 0;
static UINT32 g_pgm2_bg_cache_len = 0;
static UINT32 g_pgm2_mask_cache_len = 0;
static UINT32 g_pgm2_col_cache_len = 0;
static UINT32 g_pgm2_snd_cache_len = 0;
static UINT32 g_pgm2_bg_misses = 0, g_pgm2_bg_errors = 0;
static UINT32 g_pgm2_mask_misses = 0, g_pgm2_mask_errors = 0;
static UINT32 g_pgm2_col_misses = 0, g_pgm2_col_errors = 0;
static UINT32 g_pgm2_snd_misses = 0, g_pgm2_snd_errors = 0;
static char   g_pgm2_arm_bak_path[256] = {0};

#if defined(__PSL1GHT__)
static UINT8 *s_pgm2_dma_host = NULL;
static UINT32 s_pgm2_dma_host_offset = 0;
static UINT32 s_pgm2_dma_seq = 1;
static bool   s_pgm2_dma_ready = false;

static void pgm2_vram_dma_init()
{
    if (s_pgm2_dma_ready || s_pgm2_dma_host) return;
    if (!ps3_rsx_ensure_context()) return;
    void *mbuf = memalign(1024u * 1024u, 1024u * 1024u);
    if (!mbuf) return;
    u32 io_off = 0;
    if (gcmMapMainMemory(mbuf, 1024u * 1024u, &io_off) == 0) {
        s_pgm2_dma_host = (UINT8 *)mbuf;
        s_pgm2_dma_host_offset = (UINT32)io_off;
        s_pgm2_dma_ready = true;
        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 VRAM DMA: 1MiB bounce buffer mapped (io_off=0x%x)\n"),
            (unsigned)io_off);
    } else {
        free(mbuf);
    }
}

static void pgm2_vram_dma_exit()
{
    if (!s_pgm2_dma_host) return;
    s_pgm2_dma_ready = false;
    ps3_rsx_ctx_lock();
    gcmContextData *ctx = ps3_rsx_ensure_context();
    if (ctx) {
        volatile uint32_t *lbl = (volatile uint32_t *)gcmGetLabelAddress(241);
        if (lbl) {
            const uint32_t seq = ++s_pgm2_dma_seq;
            rsxSetWriteBackendLabel(ctx, 241, seq);
            rsxFlushBuffer(ctx);
            for (unsigned spin = 0; spin < 500000u && *lbl != seq; ++spin)
                __asm__ volatile("or 1,1,1" ::: "memory");
            __asm__ volatile("or 2,2,2" ::: "memory");
        }
    }
    s32 rc = gcmUnmapIoAddress(s_pgm2_dma_host_offset);
    ps3_rsx_ctx_unlock();
    if (rc == 0) {
        free(s_pgm2_dma_host);
        s_pgm2_dma_host = NULL;
        s_pgm2_dma_host_offset = 0;
    }
}

static bool pgm2_vram_dma_read_split(UINT8 *dst0, UINT8 *dst1, UINT32 local_off, UINT32 bytes0, UINT32 bytes1)
{
    const UINT32 total = bytes0 + bytes1;
    if (!s_pgm2_dma_ready || !s_pgm2_dma_host || total == 0 || total > 65536u)
        return false;
    gcmContextData *ctx = ps3_rsx_ensure_context();
    if (!ctx) return false;
    volatile uint32_t *lbl = (volatile uint32_t *)gcmGetLabelAddress(241);
    if (!lbl) return false;

    ps3_rsx_ctx_lock();
    const uint32_t seq = ++s_pgm2_dma_seq;
    rsxSetTransferDataMode(ctx, GCM_TRANSFER_LOCAL_TO_MAIN);
    if (((uintptr_t)ctx->current + 13u * sizeof(u32)) > (uintptr_t)ctx->end) {
        if (rsxContextCallback(ctx, 13u) != 0) {
            ps3_rsx_ctx_unlock();
            return false;
        }
    }
    u32 *cmd = (u32 *)(uintptr_t)ctx->current;
    cmd[0] = (8u << 18) | (1u << 13) | NV_MEMORY_TO_MEMORY_FORMAT_OFFSET_IN;
    cmd[1] = local_off;
    cmd[2] = s_pgm2_dma_host_offset + 4096u;
    cmd[3] = 0u; /* PITCH_IN: contiguous */
    cmd[4] = 0u; /* PITCH_OUT: contiguous */
    cmd[5] = total;
    cmd[6] = 1u;
    cmd[7] = (1u << 8) | 1u; /* FORMAT: outbytes=1, inbytes=1 */
    cmd[8] = 0u; /* BUF_NOTIFY */
    ctx->current = cmd + 9;
    rsxSetWriteBackendLabel(ctx, 241, seq);
    rsxFlushBuffer(ctx);

    bool ok = false;
    for (unsigned spin = 0; spin < 2000000u; ++spin) {
        if (*lbl == seq) {
            __asm__ volatile("or 2,2,2" ::: "memory");
            __asm__ volatile("lwsync" ::: "memory");
            ok = true;
            break;
        }
        __asm__ volatile("or 1,1,1" ::: "memory");
    }
    if (ok) {
        if (bytes0) memcpy(dst0, s_pgm2_dma_host + 4096u, bytes0);
        if (bytes1) memcpy(dst1, s_pgm2_dma_host + 4096u + bytes0, bytes1);
        g_pgm2_vram_dma_xfers++;
    } else {
        __asm__ volatile("or 2,2,2" ::: "memory");
    }
    ps3_rsx_ctx_unlock();
    return ok;
}

static bool pgm2_vram_dma_read(UINT8 *dst, UINT32 local_off, UINT32 bytes)
{
    return pgm2_vram_dma_read_split(dst, NULL, local_off, bytes, 0u);
}
#endif

static inline void pgm2_pack_6bpp(UINT8 *dst, const UINT8 *src, UINT32 src_bytes)
{
    const UINT32 quads = src_bytes >> 2;
    for (UINT32 i = 0; i < quads; i++, src += 4, dst += 3) {
        const UINT32 p0 = src[0] & 0x3Fu;
        const UINT32 p1 = src[1] & 0x3Fu;
        const UINT32 p2 = src[2] & 0x3Fu;
        const UINT32 p3 = src[3] & 0x3Fu;
        dst[0] = (UINT8)(p0 | ((p1 & 0x03u) << 6));
        dst[1] = (UINT8)((p1 >> 2) | ((p2 & 0x0Fu) << 4));
        dst[2] = (UINT8)((p2 >> 4) | (p3 << 2));
    }
}

/* Forward in-place 6bpp -> 8bpp unpack: src == dst + 4096u (12288B -> 16384B).
 * Proof: write upper bound at i is 4*i+3; next read lower bound is 4096+3*(i+1);
 * gap = 4096 - i >= 1 for all i in [0..4095], and s0/s1/s2 are read before write. */
static inline void pgm2_unpack_6bpp_inplace(UINT8 *dst, const UINT8 *src, UINT32 dst_bytes)
{
    const UINT32 quads = dst_bytes >> 2;
    for (UINT32 i = 0; i < quads; i++, src += 3, dst += 4) {
        const UINT32 s0 = src[0];
        const UINT32 s1 = src[1];
        const UINT32 s2 = src[2];
        dst[0] = (UINT8)(s0 & 0x3Fu);
        dst[1] = (UINT8)((s0 >> 6) | ((s1 & 0x0Fu) << 2));
        dst[2] = (UINT8)((s1 >> 4) | ((s2 & 0x03u) << 4));
        dst[3] = (UINT8)(s2 >> 2);
    }
}

static inline void pgm2_pack_7bpp(UINT8 *dst, const UINT8 *src, UINT32 src_bytes)
{
    const UINT32 octets = src_bytes >> 3;
    for (UINT32 i = 0; i < octets; i++, src += 8, dst += 7) {
        const UINT32 p0 = src[0] & 0x7Fu;
        const UINT32 p1 = src[1] & 0x7Fu;
        const UINT32 p2 = src[2] & 0x7Fu;
        const UINT32 p3 = src[3] & 0x7Fu;
        const UINT32 p4 = src[4] & 0x7Fu;
        const UINT32 p5 = src[5] & 0x7Fu;
        const UINT32 p6 = src[6] & 0x7Fu;
        const UINT32 p7 = src[7] & 0x7Fu;
        dst[0] = (UINT8)(p0 | (p1 << 7));
        dst[1] = (UINT8)((p1 >> 1) | (p2 << 6));
        dst[2] = (UINT8)((p2 >> 2) | (p3 << 5));
        dst[3] = (UINT8)((p3 >> 3) | (p4 << 4));
        dst[4] = (UINT8)((p4 >> 4) | (p5 << 3));
        dst[5] = (UINT8)((p5 >> 5) | (p6 << 2));
        dst[6] = (UINT8)((p6 >> 6) | (p7 << 1));
    }
}

/* Forward in-place 7bpp -> 8bpp unpack: src == dst + 2048u (14336B -> 16384B).
 * Proof: write upper bound at i is 8*i+7; next read lower bound is 2048+7*(i+1);
 * gap = 2048 - i >= 1 for all i in [0..2047], and s0..s6 are read before write. */
static inline void pgm2_unpack_7bpp_inplace(UINT8 *dst, const UINT8 *src, UINT32 dst_bytes)
{
    const UINT32 octets = dst_bytes >> 3;
    for (UINT32 i = 0; i < octets; i++, src += 7, dst += 8) {
        const UINT32 s0 = src[0];
        const UINT32 s1 = src[1];
        const UINT32 s2 = src[2];
        const UINT32 s3 = src[3];
        const UINT32 s4 = src[4];
        const UINT32 s5 = src[5];
        const UINT32 s6 = src[6];
        dst[0] = (UINT8)(s0 & 0x7Fu);
        dst[1] = (UINT8)(((s0 >> 7) | (s1 << 1)) & 0x7Fu);
        dst[2] = (UINT8)(((s1 >> 6) | (s2 << 2)) & 0x7Fu);
        dst[3] = (UINT8)(((s2 >> 5) | (s3 << 3)) & 0x7Fu);
        dst[4] = (UINT8)(((s3 >> 4) | (s4 << 4)) & 0x7Fu);
        dst[5] = (UINT8)(((s4 >> 3) | (s5 << 5)) & 0x7Fu);
        dst[6] = (UINT8)(((s5 >> 2) | (s6 << 6)) & 0x7Fu);
        dst[7] = (UINT8)(s6 >> 1);
    }
}

static void pgm2_copy_vram_cpu(UINT8 *dst, const UINT8 *src, UINT32 copy_len)
{
    if ((((uintptr_t)dst | (uintptr_t)src) & 7u) == 0 && (copy_len & 63u) == 0) {
        const UINT64 *s = (const UINT64 *)src;
        UINT64 *d = (UINT64 *)dst;
        UINT32 n64 = copy_len >> 6;
        for (UINT32 i = 0; i < n64; i++, s += 8, d += 8) {
            UINT64 a0 = s[0], a1 = s[1], a2 = s[2], a3 = s[3];
            UINT64 a4 = s[4], a5 = s[5], a6 = s[6], a7 = s[7];
            d[0] = a0; d[1] = a1; d[2] = a2; d[3] = a3;
            d[4] = a4; d[5] = a5; d[6] = a6; d[7] = a7;
        }
    } else {
        memcpy(dst, src, copy_len);
    }
}

static void pgm2_fetch_vram_page(UINT8 *dst, const Pgm2VramBacking *vb, UINT32 page)
{
    if (page >= vb->total_pages) {
        memset(dst, 0, PGM2_PS3_PAGE_SIZE);
        return;
    }
    if (vb->sparse_map != NULL) {
        UINT16 mapped = vb->sparse_map[page];
        if (mapped == 0xFFFFu) {
            g_pgm2_vram_tail_hits++;
            memset(dst, 0, PGM2_PS3_PAGE_SIZE);
            return;
        }
        page = (UINT32)mapped;
    } else if (page >= vb->active_pages && vb->has_tail_tpl) {
        g_pgm2_vram_tail_hits++;
        if (vb->tail_is_zero)
            memset(dst, 0, PGM2_PS3_PAGE_SIZE);
        else
            memcpy(dst, vb->tail_tpl, PGM2_PS3_PAGE_SIZE);
        return;
    }
    const UINT32 vram_off = page * vb->page_stride;
    if (vram_off >= vb->vram_bytes) {
        memset(dst, 0, PGM2_PS3_PAGE_SIZE);
        return;
    }
    UINT32 copy_len = vb->page_stride;
    if (vram_off + copy_len > vb->vram_bytes)
        copy_len = vb->vram_bytes - vram_off;

    UINT8 *raw_dst = (vb->pack_mode == PGM2_VRAM_PACK_6BPP) ? (dst + 4096u)
                   : (vb->pack_mode == PGM2_VRAM_PACK_7BPP) ? (dst + 2048u)
                   : dst;
#if defined(__PSL1GHT__)
    if (!pgm2_vram_dma_read(raw_dst, vb->local_offset + vram_off, copy_len))
#endif
    {
        pgm2_copy_vram_cpu(raw_dst, vb->vram + vram_off, copy_len);
        g_pgm2_vram_cpu_xfers++;
    }
    if (vb->pack_mode == PGM2_VRAM_PACK_6BPP) {
        pgm2_unpack_6bpp_inplace(dst, raw_dst, PGM2_PS3_PAGE_SIZE);
    } else if (vb->pack_mode == PGM2_VRAM_PACK_7BPP) {
        pgm2_unpack_7bpp_inplace(dst, raw_dst, PGM2_PS3_PAGE_SIZE);
    } else if (copy_len < PGM2_PS3_PAGE_SIZE) {
        memset(dst + copy_len, 0, PGM2_PS3_PAGE_SIZE - copy_len);
    }
}

#if defined(__PSL1GHT__)
static void pgm2FreeVramBacking(Pgm2VramBacking *vb)
{
    if (!vb) return;
    if (vb->vram)       { rsxFree(vb->vram); vb->vram = NULL; }
    if (vb->tail_tpl)   { free(vb->tail_tpl); vb->tail_tpl = NULL; }
    if (vb->sparse_map) { free(vb->sparse_map); vb->sparse_map = NULL; }
    memset(vb, 0, sizeof(*vb));
}

static inline bool pgm2_page_is_zero(const UINT8 *pg)
{
    const UINT64 *q = (const UINT64 *)pg;
    const UINT32 cnt = PGM2_PS3_PAGE_SIZE >> 3;
    for (UINT32 i = 0; i < cnt; ++i) {
        if (q[i] != 0ULL) return false;
    }
    return true;
}

static const char *pgm2CacheDir();

struct Pgm2VmapHeader {
    UINT32 magic;       /* 0x564D4150 'VMAP' */
    UINT32 version;     /* 1 */
    UINT32 totalLen;
    UINT32 totalPages;
    UINT32 activePages;
    UINT32 vramBytes;
    UINT32 pageStride;
    UINT8  packMode;
    UINT8  hasTailTpl;
    UINT8  tailIsZero;
    UINT8  hasSparseMap;
};

static void pgm2BuildVmapPath(char *out, size_t outSz, const char *tag)
{
    const char *dir = pgm2CacheDir();
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    const char *drvTag = (drv && drv[0]) ? drv : "game";
    snprintf(out, outSz, "%s/fbneo-pgm2-%s-%s.cache.vmap", dir, drvTag, tag);
}

static bool pgm2LoadVmap(const char *vmapPath, UINT32 totalLen, UINT32 totalPages,
    UINT8 packMode, UINT32 pageStride,
    UINT32 *outActivePages, UINT32 *outVramBytes,
    bool *outHasTailTpl, bool *outTailIsZero, UINT8 **outTailTpl,
    UINT16 **outSparseMap, UINT32 *outSparseActive)
{
    FILE *vf = fopen(vmapPath, "rb");
    if (!vf) return false;
    Pgm2VmapHeader hdr;
    if (fread(&hdr, 1, sizeof(hdr), vf) != sizeof(hdr) ||
        hdr.magic != 0x564D4150u || hdr.version != 1u ||
        hdr.totalLen != totalLen || hdr.totalPages != totalPages ||
        hdr.packMode != packMode || hdr.pageStride != pageStride ||
        hdr.activePages > totalPages)
    {
        fclose(vf);
        return false;
    }

    UINT8 *tailTpl = NULL;
    UINT16 *sparseMap = NULL;
    bool ok = true;

    if (hdr.hasTailTpl && !hdr.tailIsZero) {
        tailTpl = (UINT8 *)memalign(128, PGM2_PS3_PAGE_SIZE);
        if (!tailTpl || fread(tailTpl, 1, PGM2_PS3_PAGE_SIZE, vf) != PGM2_PS3_PAGE_SIZE)
            ok = false;
    }
    if (ok && hdr.hasSparseMap) {
        if (hdr.vramBytes != hdr.activePages * pageStride || hdr.activePages > 65534u) {
            ok = false;
        } else {
            sparseMap = (UINT16 *)malloc((size_t)totalPages * sizeof(UINT16));
            if (!sparseMap || fread(sparseMap, sizeof(UINT16), totalPages, vf) != totalPages) {
                ok = false;
            } else {
                for (UINT32 p = 0; p < totalPages; ++p) {
                    if (sparseMap[p] != 0xFFFFu && sparseMap[p] >= hdr.activePages) {
                        ok = false;
                        break;
                    }
                }
            }
        }
    }
    fclose(vf);
    if (!ok) {
        if (tailTpl) free(tailTpl);
        if (sparseMap) free(sparseMap);
        return false;
    }

    *outActivePages  = hdr.hasSparseMap ? totalPages : hdr.activePages;
    *outSparseActive = hdr.activePages;
    *outVramBytes    = hdr.vramBytes;
    *outHasTailTpl   = (hdr.hasTailTpl != 0);
    *outTailIsZero   = (hdr.tailIsZero != 0);
    *outTailTpl      = tailTpl;
    *outSparseMap    = sparseMap;
    return true;
}

static void pgm2SaveVmap(const char *vmapPath, UINT32 totalLen, UINT32 totalPages,
    UINT32 activePages, UINT32 vramBytes, UINT32 pageStride, UINT8 packMode,
    bool hasTailTpl, bool tailIsZero, const UINT8 *tailTpl, const UINT16 *sparseMap)
{
    Pgm2VmapHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic        = 0x564D4150u;
    hdr.version      = 1u;
    hdr.totalLen     = totalLen;
    hdr.totalPages   = totalPages;
    hdr.activePages  = activePages;
    hdr.vramBytes    = vramBytes;
    hdr.pageStride   = pageStride;
    hdr.packMode     = packMode;
    hdr.hasTailTpl   = hasTailTpl ? 1u : 0u;
    hdr.tailIsZero   = tailIsZero ? 1u : 0u;
    hdr.hasSparseMap = (sparseMap != NULL) ? 1u : 0u;

    FILE *vf = fopen(vmapPath, "wb");
    if (!vf) return;
    bool ok = (fwrite(&hdr, 1, sizeof(hdr), vf) == sizeof(hdr));
    if (ok && hasTailTpl && !tailIsZero && tailTpl)
        ok = (fwrite(tailTpl, 1, PGM2_PS3_PAGE_SIZE, vf) == PGM2_PS3_PAGE_SIZE);
    if (ok && sparseMap)
        ok = (fwrite(sparseMap, sizeof(UINT16), totalPages, vf) == totalPages);
    fclose(vf);
    if (!ok) remove(vmapPath);
}

static bool pgm2TryLoadVramBacking(const char *tag, pgm2_cache_fh_t fd, UINT32 totalLen,
    UINT8 packMode, Pgm2VramBacking *outVb, bool allowPartialPrefix = false)
{
    memset(outVb, 0, sizeof(*outVb));
    if (!pgm2_cache_fh_valid(fd) || totalLen == 0) return false;
    if (!ps3_rsx_ensure_context()) return false;
    pgm2_vram_dma_init();

    const UINT32 pageSz = PGM2_PS3_PAGE_SIZE;
    const UINT32 fullPages = totalLen >> PGM2_PS3_PAGE_SHIFT;
    const UINT32 totalPages = (totalLen + pageSz - 1u) >> PGM2_PS3_PAGE_SHIFT;
    const UINT32 batchMaxPgs = 64u; /* 1 MiB sequential I/O chunks */
    const UINT32 chunkSz = batchMaxPgs * pageSz;
    UINT8 *scratch = (UINT8 *)memalign(128, chunkSz);
    if (!scratch) return false;

    const UINT32 pageStride = (packMode == PGM2_VRAM_PACK_6BPP) ? ((pageSz * 3u) >> 2)
                            : (packMode == PGM2_VRAM_PACK_7BPP) ? ((pageSz * 7u) >> 3)
                            : pageSz; /* 12288, 14336, or 16384 */

    char vmapPath[280];
    char progMsg[96];
    pgm2BuildVmapPath(vmapPath, sizeof(vmapPath), tag);

    UINT32 activePages = totalPages;
    UINT32 sparseActive = totalPages;
    UINT32 vramBytes = 0;
    UINT8 *tailTpl = NULL;
    UINT16 *sparseMap = NULL;
    bool hasTailTpl = false;
    bool tailIsZero = false;

    bool vmapHit = pgm2LoadVmap(vmapPath, totalLen, totalPages, packMode, pageStride,
        &activePages, &vramBytes, &hasTailTpl, &tailIsZero, &tailTpl, &sparseMap, &sparseActive);

    if (!vmapHit) {
        /* Step 1: Backward scan for trailing repeating 16 KiB pages (all-zero or identical
         * decoded padding such as KOV3 MASK's trailing 31.12 MiB). */
        activePages = totalPages;
        if (fullPages >= 2u && (fullPages << PGM2_PS3_PAGE_SHIFT) == totalLen) {
            UINT8 *lastPg = (UINT8 *)memalign(128, pageSz);
            if (lastPg) {
                if (pgm2_cache_fh_read_at(fd, (uint64_t)(fullPages - 1u) << PGM2_PS3_PAGE_SHIFT, lastPg, pageSz) == pageSz) {
                    UINT32 cur = fullPages - 1u;
                    while (cur > 0u) {
                        UINT32 batchPgs = (cur > batchMaxPgs) ? batchMaxPgs : cur;
                        UINT32 startPg = cur - batchPgs;
                        size_t want = (size_t)batchPgs << PGM2_PS3_PAGE_SHIFT;
                        if (pgm2_cache_fh_read_at(fd, (uint64_t)startPg << PGM2_PS3_PAGE_SHIFT, scratch, want) != want)
                            break;
                        bool diffFound = false;
                        for (INT32 k = (INT32)batchPgs - 1; k >= 0; --k) {
                            if (memcmp(scratch + ((size_t)k << PGM2_PS3_PAGE_SHIFT), lastPg, pageSz) != 0) {
                                cur = startPg + (UINT32)k + 1u;
                                diffFound = true;
                                break;
                            }
                        }
                        if (diffFound) break;
                        cur = startPg;
                    }
                    if (fullPages - cur >= 2u) {
                        activePages = cur;
                        hasTailTpl = true;
                        tailIsZero = true;
                        const UINT64 *q = (const UINT64 *)lastPg;
                        for (UINT32 i = 0; i < (pageSz >> 3); ++i) {
                            if (q[i] != 0ULL) { tailIsZero = false; break; }
                        }
                        if (!tailIsZero) {
                            tailTpl = lastPg;
                            lastPg = NULL;
                        }
                    }
                }
                if (lastPg) free(lastPg);
            }
        }

        vramBytes = (packMode != PGM2_VRAM_PACK_RAW)
            ? (activePages * pageStride)
            : ((activePages == totalPages) ? totalLen : (activePages * pageSz));

        /* Step 1b: For large 6bpp COL regions (>128 MiB packed, e.g. kof98umh/kof98umhd with
         * an unpopulated 128 MiB spa1/spb1 gap), build a sparse zero-page map so only non-zero
         * pages occupy RSX VRAM (112.5 MiB instead of 210+ MiB). */
        sparseActive = activePages;
        if (packMode == PGM2_VRAM_PACK_6BPP && vramBytes > 128u * 1024u * 1024u
            && (fullPages << PGM2_PS3_PAGE_SHIFT) == totalLen && totalPages <= 65534u) {
            sparseMap = (UINT16 *)malloc((size_t)totalPages * sizeof(UINT16));
            if (sparseMap) {
                for (UINT32 p = 0; p < totalPages; ++p) sparseMap[p] = 0xFFFFu;
                UINT32 nzCount = 0;
                bool scanOk = pgm2_cache_fh_seek(fd, 0);
                snprintf(progMsg, sizeof(progMsg), "Indexing %s pages (0/%u MB)...", tag, (unsigned)(totalLen >> 20));
                pgm2_progress_report(progMsg, 0);
                for (UINT32 p = 0; scanOk && p < activePages; p += batchMaxPgs) {
                    UINT32 batchPgs = activePages - p;
                    if (batchPgs > batchMaxPgs) batchPgs = batchMaxPgs;
                    size_t want = (size_t)batchPgs << PGM2_PS3_PAGE_SHIFT;
                    if (pgm2_cache_fh_read_seq(fd, scratch, want) != want) {
                        scanOk = false;
                        break;
                    }
                    for (UINT32 k = 0; k < batchPgs; ++k) {
                        const UINT8 *pgPtr = scratch + ((size_t)k << PGM2_PS3_PAGE_SHIFT);
                        if (!pgm2_page_is_zero(pgPtr)) {
                            if (nzCount >= 0xFFFFu) { scanOk = false; break; }
                            sparseMap[p + k] = (UINT16)nzCount++;
                        }
                    }
                    UINT32 donePgs = p + batchPgs;
                    snprintf(progMsg, sizeof(progMsg), "Indexing %s pages (%u/%u MB)...",
                        tag, (unsigned)((donePgs * pageSz) >> 20), (unsigned)((activePages * pageSz) >> 20));
                    pgm2_progress_report(progMsg, (int)((donePgs * 100ULL) / (activePages ? activePages : 1u)));
                }
                if (scanOk && hasTailTpl && !tailIsZero) scanOk = false;
                if (scanOk && nzCount < activePages) {
                    sparseActive = nzCount;
                    vramBytes = nzCount * pageStride;
                    if (tailTpl) { free(tailTpl); tailTpl = NULL; }
                    hasTailTpl = false;
                    tailIsZero = false;
                } else {
                    free(sparseMap);
                    sparseMap = NULL;
                }
            }
        }

        pgm2SaveVmap(vmapPath, totalLen, totalPages,
            sparseMap ? sparseActive : activePages,
            vramBytes, pageStride, packMode,
            hasTailTpl, tailIsZero, tailTpl, sparseMap);
    }

    /* Step 2: Allocate VRAM first, then verify RSX headroom guard and release it.
     * Allocating vram BEFORE guard avoids carving a 36 MiB hole between consecutive
     * regions (e.g. col 112.5 MiB + mask 58.7 MiB = 171.2 MiB fit contiguously).
     * - Video already initialized (menu launch): 6 MiB guard for runtime textures/fonts.
     * - Cross-core exitspawn (before rsx_init): 36 MiB guard (+ ~8 MiB early FB freed
     *   in rsx_init = ~44 MiB total) for 1080p depth + display + menu buffers. */
    UINT8 *vram = NULL;
    u32 local_off = 0;
    bool partialPrefix = false;
    if (vramBytes > 0) {
        const bool videoReady = (ps3_rsx_is_video_initialized != NULL)
            ? (ps3_rsx_is_video_initialized() != 0) : false;
        const UINT32 guardMB = videoReady ? 6u : 36u;
        const UINT32 guardBytes = guardMB * 1024u * 1024u;
        vram = (UINT8 *)rsxMemalign(128, vramBytes);
        if (vram) {
            void *guard = rsxMemalign(128, guardBytes);
            if (guard) {
                rsxFree(guard);
            } else {
                rsxFree(vram);
                vram = NULL;
                bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 VRAM(%s): guard(%uMB) unavailable after alloc(%uKB), keeping HDD\n"),
                    tag, (unsigned)guardMB, (unsigned)(vramBytes >> 10));
            }
        }
        if (!vram && allowPartialPrefix && packMode == PGM2_VRAM_PACK_RAW && !sparseMap) {
            static const UINT32 kPrefixMB[] = { 40u, 32u, 24u, 16u, 12u, 8u };
            for (UINT32 pi = 0; pi < sizeof(kPrefixMB) / sizeof(kPrefixMB[0]); ++pi) {
                UINT32 tryBytes = kPrefixMB[pi] * 1024u * 1024u;
                if (tryBytes >= vramBytes) continue;
                UINT8 *cand = (UINT8 *)rsxMemalign(128, tryBytes);
                if (cand) {
                    void *guard = rsxMemalign(128, guardBytes);
                    if (guard) {
                        rsxFree(guard);
                        vram = cand;
                        vramBytes = tryBytes;
                        activePages = tryBytes >> PGM2_PS3_PAGE_SHIFT;
                        if (tailTpl) { free(tailTpl); tailTpl = NULL; }
                        hasTailTpl = false;
                        tailIsZero = false;
                        partialPrefix = true;
                        break;
                    }
                    rsxFree(cand);
                }
            }
        }
        if (!vram) {
            bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 VRAM(%s): alloc(%uKB) skipped, keeping HDD\n"),
                tag, (unsigned)(vramBytes >> 10));
            free(scratch);
            if (tailTpl) free(tailTpl);
            if (sparseMap) free(sparseMap);
            return false;
        }
        if (gcmAddressToOffset(vram, &local_off) != 0) {
            rsxFree(vram);
            free(scratch);
            if (tailTpl) free(tailTpl);
            if (sparseMap) free(sparseMap);
            return false;
        }
    }

    /* Step 3: Stream activePages into RSX VRAM (1 MiB sequential I/O + packing on the fly). */
    const uint64_t t0 = (uint64_t)sysGetSystemTime();
    const UINT32 packBufBytes = (packMode == PGM2_VRAM_PACK_6BPP) ? ((chunkSz * 3u) >> 2)
                              : (packMode == PGM2_VRAM_PACK_7BPP) ? ((chunkSz * 7u) >> 3)
                              : 0u;
    UINT8 *packBuf = (packBufBytes > 0) ? (UINT8 *)memalign(128, packBufBytes) : NULL;
    bool ok = (packMode == PGM2_VRAM_PACK_RAW || packBuf != NULL);
    const UINT32 totalVramMB = (vramBytes + (1u << 19)) >> 20;
    snprintf(progMsg, sizeof(progMsg), "Loading %s to VRAM (0/%u MB)...", tag, (unsigned)totalVramMB);
    pgm2_progress_report(progMsg, 0);

    if (sparseMap != NULL) {
        uint64_t curPos = ~(uint64_t)0;
        UINT32 copiedPgs = 0;
        for (UINT32 p = 0; ok && p < activePages; p += batchMaxPgs) {
            UINT32 batchPgs = activePages - p;
            if (batchPgs > batchMaxPgs) batchPgs = batchMaxPgs;
            UINT32 nzInBatch = 0;
            bool allContig = (sparseMap[p] != 0xFFFFu);
            UINT16 baseMapped = sparseMap[p];
            for (UINT32 k = 0; k < batchPgs; ++k) {
                UINT16 m = sparseMap[p + k];
                if (m != 0xFFFFu) nzInBatch++;
                if (allContig && m != (UINT16)(baseMapped + k)) allContig = false;
            }
            if (nzInBatch == 0u) continue; /* skip large zero gaps without touching HDD */
            uint64_t wantOff = (uint64_t)p << PGM2_PS3_PAGE_SHIFT;
            size_t want = (size_t)batchPgs << PGM2_PS3_PAGE_SHIFT;
            if (curPos != wantOff) {
                if (!pgm2_cache_fh_seek(fd, wantOff)) { ok = false; break; }
                curPos = wantOff;
            }
            if (pgm2_cache_fh_read_seq(fd, scratch, want) != want) {
                ok = false;
                break;
            }
            curPos += want;
            if (allContig) {
                const UINT32 packedLen = (UINT32)((want * 3u) >> 2);
                pgm2_pack_6bpp(packBuf, scratch, (UINT32)want);
                memcpy(vram + ((size_t)baseMapped * pageStride), packBuf, packedLen);
            } else {
                for (UINT32 k = 0; k < batchPgs; ++k) {
                    UINT16 mapped = sparseMap[p + k];
                    if (mapped == 0xFFFFu) continue;
                    const UINT8 *pgSrc = scratch + ((size_t)k << PGM2_PS3_PAGE_SHIFT);
                    pgm2_pack_6bpp(packBuf, pgSrc, pageSz);
                    memcpy(vram + ((size_t)mapped * pageStride), packBuf, pageStride);
                }
            }
            copiedPgs += nzInBatch;
            UINT32 doneMB = (UINT32)(((uint64_t)copiedPgs * pageStride) >> 20);
            snprintf(progMsg, sizeof(progMsg), "Loading %s to VRAM (%u/%u MB)...",
                tag, (unsigned)doneMB, (unsigned)totalVramMB);
            pgm2_progress_report(progMsg,
                (int)((copiedPgs * 100ULL) / (sparseActive ? sparseActive : 1u)));
        }
    } else {
        const UINT32 readBytes = (activePages == totalPages) ? totalLen : (activePages * pageSz);
        UINT32 vramPos = 0;
        if (ok && readBytes > 0 && !pgm2_cache_fh_seek(fd, 0))
            ok = false;
        for (UINT32 off = 0; ok && off < readBytes; off += chunkSz) {
            UINT32 want = readBytes - off;
            if (want > chunkSz) want = chunkSz;
            if (pgm2_cache_fh_read_seq(fd, scratch, want) != want) {
                ok = false;
                break;
            }
            if (packMode == PGM2_VRAM_PACK_6BPP) {
                const UINT32 packedLen = (want * 3u) >> 2;
                pgm2_pack_6bpp(packBuf, scratch, want);
                memcpy(vram + vramPos, packBuf, packedLen);
                vramPos += packedLen;
            } else if (packMode == PGM2_VRAM_PACK_7BPP) {
                const UINT32 packedLen = (want * 7u) >> 3;
                pgm2_pack_7bpp(packBuf, scratch, want);
                memcpy(vram + vramPos, packBuf, packedLen);
                vramPos += packedLen;
            } else {
                memcpy(vram + vramPos, scratch, want);
                vramPos += want;
            }
            snprintf(progMsg, sizeof(progMsg), "Loading %s to VRAM (%u/%u MB)...",
                tag, (unsigned)(vramPos >> 20), (unsigned)totalVramMB);
            pgm2_progress_report(progMsg,
                (int)(((uint64_t)(off + want) * 100ULL) / (readBytes ? readBytes : 1u)));
        }
    }
    if (packBuf) free(packBuf);
    free(scratch);

    if (!ok) {
        if (vram) rsxFree(vram);
        if (tailTpl) free(tailTpl);
        if (sparseMap) free(sparseMap);
        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 VRAM(%s): read failed, keeping HDD\n"), tag);
        return false;
    }

    const uint64_t dt_ms = ((uint64_t)sysGetSystemTime() - t0) / 1000u;
    outVb->vram         = vram;
    outVb->local_offset = (UINT32)local_off;
    outVb->active_pages = sparseMap ? sparseActive : activePages;
    outVb->total_pages  = totalPages;
    outVb->vram_bytes   = vramBytes;
    outVb->page_stride  = pageStride;
    outVb->pack_mode    = packMode;
    outVb->has_tail_tpl   = hasTailTpl ? 1u : 0u;
    outVb->tail_is_zero   = tailIsZero ? 1u : 0u;
    outVb->partial_prefix = partialPrefix ? 1u : 0u;
    outVb->tail_tpl       = tailTpl;
    outVb->sparse_map     = sparseMap;
    bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 VRAM(%s): loaded %.2fMB (%s %u/%u pgs%s, vmap=%d) in %llums dma=%d\n"),
        tag, (double)vramBytes / 1048576.0,
        partialPrefix ? "prefix" : (sparseMap ? "sparse" : "trimmed"),
        outVb->active_pages, totalPages,
        (packMode == PGM2_VRAM_PACK_6BPP) ? ", 6bpp" : (packMode == PGM2_VRAM_PACK_7BPP ? ", 7bpp" : ""),
        vmapHit ? 1 : 0,
        (unsigned long long)dt_ms, s_pgm2_dma_ready ? 1 : 0);
    return true;
}
#endif

static const char *pgm2CacheDir()
{
#ifdef __PS3__
    return "/dev_hdd0/tmp";
#else
    const char *env = getenv("PGM2_CACHE_DIR");
    return (env && env[0]) ? env : "/tmp";
#endif
}

static UINT8  s_pgm2_ra_spr[8 * PGM2_PS3_PAGE_SIZE];
static UINT8  s_pgm2_ra_snd[4 * PGM2_PS3_PAGE_SIZE]; /* 64 KiB low-latency sync SND miss */

static UINT32 g_pgm2_snd_bg_hits = 0;
static UINT32 g_pgm2_snd_bg_keepalives = 0;

#if defined(__PSL1GHT__)
/* Lightweight background PPU thread for HDD-backed PGM2 SND streaming (e.g. kof98umh):
 * - Prefetches 448 KiB (28 pages) ahead into a double-buffered staging area using its own
 *   LV2 file descriptor so main-thread mutex holds stay < 1 us (never across disk I/O).
 * - Issues a tiny rotating 4 KiB keepalive read every 3.5s of disk inactivity so PS3's
 *   internal 2.5" SATA HDD never parks its heads (~320 ms wake stall eliminated). */
static const UINT32 PGM2_SND_BG_PAGES = 28u; /* 448 KiB */
static const u64    PGM2_SND_KEEPALIVE_US = 3500000ULL;

static sys_ppu_thread_t s_snd_bg_thread;
static sys_mutex_t      s_snd_bg_mtx;
static sys_sem_t        s_snd_bg_sem;
static pgm2_cache_fh_t  s_snd_bg_fd = PGM2_CACHE_FH_INVALID;
static UINT8           *s_snd_bg_ready_buf = NULL;
static UINT8           *s_snd_bg_io_buf    = NULL;
static UINT32           s_snd_bg_total_len = 0;
static UINT32           s_snd_bg_limit_pgs = 0;
static UINT32           s_snd_bg_ready_start = 0;
static UINT32           s_snd_bg_ready_count = 0;
static UINT32           s_snd_bg_req_start = 0;
static UINT32           s_snd_bg_req_count = 0;
static bool             s_snd_bg_req_valid = false;
static u64              s_snd_bg_last_io_us = 0;
static volatile int     s_snd_bg_stopping = 0;
static bool             s_snd_bg_ready = false;

static void pgm2_snd_bg_entry(void *)
{
    UINT8 ka_buf[4096] __attribute__((aligned(128)));
    UINT32 ka_off = 0;
    for (;;) {
        sysSemWait(s_snd_bg_sem, PGM2_SND_KEEPALIVE_US);
        while (sysSemTryWait(s_snd_bg_sem) == 0) {}

        if (s_snd_bg_stopping) break;

        bool do_req = false;
        UINT32 req_start = 0, req_count = 0;
        u64 last_io = 0;

        sysMutexLock(s_snd_bg_mtx, 0);
        if (s_snd_bg_stopping) {
            sysMutexUnlock(s_snd_bg_mtx);
            break;
        }
        if (s_snd_bg_req_valid) {
            do_req = true;
            req_start = s_snd_bg_req_start;
            req_count = s_snd_bg_req_count;
            s_snd_bg_req_valid = false;
        }
        last_io = s_snd_bg_last_io_us;
        sysMutexUnlock(s_snd_bg_mtx);

        if (do_req && req_count > 0 && req_start < s_snd_bg_limit_pgs && pgm2_cache_fh_valid(s_snd_bg_fd)) {
            if (req_start + req_count > s_snd_bg_limit_pgs)
                req_count = s_snd_bg_limit_pgs - req_start;
            if (req_count > PGM2_SND_BG_PAGES)
                req_count = PGM2_SND_BG_PAGES;
            uint64_t off = (uint64_t)req_start << PGM2_PS3_PAGE_SHIFT;
            size_t want = (size_t)req_count << PGM2_PS3_PAGE_SHIFT;
            if (off < (uint64_t)s_snd_bg_total_len) {
                if (off + (uint64_t)want > (uint64_t)s_snd_bg_total_len)
                    want = (size_t)((uint64_t)s_snd_bg_total_len - off);
                size_t got = pgm2_cache_fh_read_at(s_snd_bg_fd, off, s_snd_bg_io_buf, want);
                if (got > 0 && !s_snd_bg_stopping) {
                    const size_t fullBytes = (size_t)req_count << PGM2_PS3_PAGE_SHIFT;
                    if (got < fullBytes)
                        memset(s_snd_bg_io_buf + got, 0, fullBytes - got);
                    const u64 now_us = (u64)sysGetSystemTime();
                    sysMutexLock(s_snd_bg_mtx, 0);
                    UINT8 *tmp = s_snd_bg_ready_buf;
                    s_snd_bg_ready_buf   = s_snd_bg_io_buf;
                    s_snd_bg_io_buf      = tmp;
                    s_snd_bg_ready_start = req_start;
                    s_snd_bg_ready_count = req_count;
                    s_snd_bg_last_io_us  = now_us;
                    sysMutexUnlock(s_snd_bg_mtx);
                }
            }
            continue;
        }

        const u64 now_us = (u64)sysGetSystemTime();
        if (!s_snd_bg_stopping && pgm2_cache_fh_valid(s_snd_bg_fd) && s_snd_bg_total_len >= 4096u
            && (now_us >= last_io) && ((now_us - last_io) >= PGM2_SND_KEEPALIVE_US))
        {
            if (ka_off + 4096u > s_snd_bg_total_len) ka_off = 0;
            pgm2_cache_fh_read_at(s_snd_bg_fd, (uint64_t)ka_off, ka_buf, 4096u);
            ka_off += 4u * 1024u * 1024u;
            if (ka_off + 4096u > s_snd_bg_total_len) ka_off = 0;
            g_pgm2_snd_bg_keepalives++;
            sysMutexLock(s_snd_bg_mtx, 0);
            s_snd_bg_last_io_us = (u64)sysGetSystemTime();
            sysMutexUnlock(s_snd_bg_mtx);
        }
    }
    sysThreadExit(0);
}

static void pgm2_snd_bg_init(const char *cachePath, UINT32 totalLen, UINT32 limitBytes)
{
    if (s_snd_bg_ready || !cachePath || !cachePath[0] || totalLen == 0) return;
    const size_t bufBytes = (size_t)PGM2_SND_BG_PAGES * PGM2_PS3_PAGE_SIZE;
    s_snd_bg_fd = pgm2_cache_fh_open(cachePath);
    if (!pgm2_cache_fh_valid(s_snd_bg_fd)) return;

    s_snd_bg_ready_buf = (UINT8 *)memalign(128, bufBytes);
    s_snd_bg_io_buf    = (UINT8 *)memalign(128, bufBytes);
    if (!s_snd_bg_ready_buf || !s_snd_bg_io_buf) {
        if (s_snd_bg_ready_buf) { free(s_snd_bg_ready_buf); s_snd_bg_ready_buf = NULL; }
        if (s_snd_bg_io_buf)    { free(s_snd_bg_io_buf);    s_snd_bg_io_buf = NULL; }
        pgm2_cache_fh_close(s_snd_bg_fd);
        return;
    }

    sys_mutex_attr_t mattr;
    sysMutexAttrInitialize(mattr);
    mattr.attr_protocol = SYS_MUTEX_PROTOCOL_PRIO_INHERIT;
    if (sysMutexCreate(&s_snd_bg_mtx, &mattr) != 0) {
        free(s_snd_bg_ready_buf); s_snd_bg_ready_buf = NULL;
        free(s_snd_bg_io_buf);    s_snd_bg_io_buf = NULL;
        pgm2_cache_fh_close(s_snd_bg_fd);
        return;
    }

    sys_sem_attr_t sattr;
    memset(&sattr, 0, sizeof(sattr));
    sattr.attr_protocol = SYS_SEM_ATTR_PROTOCOL;
    sattr.attr_pshared  = SYS_SEM_ATTR_PSHARED;
    if (sysSemCreate(&s_snd_bg_sem, &sattr, 0, 64) != 0) {
        sysMutexDestroy(s_snd_bg_mtx);
        free(s_snd_bg_ready_buf); s_snd_bg_ready_buf = NULL;
        free(s_snd_bg_io_buf);    s_snd_bg_io_buf = NULL;
        pgm2_cache_fh_close(s_snd_bg_fd);
        return;
    }

    s_snd_bg_total_len   = totalLen;
    s_snd_bg_limit_pgs   = (limitBytes + PGM2_PS3_PAGE_SIZE - 1u) >> PGM2_PS3_PAGE_SHIFT;
    s_snd_bg_ready_start = 0;
    s_snd_bg_ready_count = 0;
    s_snd_bg_req_start   = 0;
    s_snd_bg_req_count   = 0;
    s_snd_bg_req_valid   = false;
    s_snd_bg_last_io_us  = (u64)sysGetSystemTime();
    s_snd_bg_stopping    = 0;

    sys_ppu_thread_t cur;
    s32 prio = 1001;
    if (!sysThreadGetId(&cur)) sysThreadGetPriority(cur, &prio);
    if (sysThreadCreate(&s_snd_bg_thread, pgm2_snd_bg_entry, NULL, prio + 10, 64 * 1024, THREAD_JOINABLE, (char *)"pgm2_snd_bg") != 0) {
        sysSemDestroy(s_snd_bg_sem);
        sysMutexDestroy(s_snd_bg_mtx);
        free(s_snd_bg_ready_buf); s_snd_bg_ready_buf = NULL;
        free(s_snd_bg_io_buf);    s_snd_bg_io_buf = NULL;
        pgm2_cache_fh_close(s_snd_bg_fd);
        return;
    }
    s_snd_bg_ready = true;
    bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 SND bg-prefetch + anti-park thread ready (limit=%uMB, stage=%uKBx2)\n"),
        (unsigned)(limitBytes >> 20), (unsigned)(bufBytes >> 10));
}

static void pgm2_snd_bg_exit()
{
    if (!s_snd_bg_ready) return;
    sysMutexLock(s_snd_bg_mtx, 0);
    s_snd_bg_stopping = 1;
    s_snd_bg_req_valid = false;
    s_snd_bg_ready_count = 0;
    sysMutexUnlock(s_snd_bg_mtx);
    sysSemPost(s_snd_bg_sem, 1);
    u64 res = 0;
    sysThreadJoin(s_snd_bg_thread, &res);
    sysSemDestroy(s_snd_bg_sem);
    sysMutexDestroy(s_snd_bg_mtx);
    pgm2_cache_fh_close(s_snd_bg_fd);
    if (s_snd_bg_ready_buf) { free(s_snd_bg_ready_buf); s_snd_bg_ready_buf = NULL; }
    if (s_snd_bg_io_buf)    { free(s_snd_bg_io_buf);    s_snd_bg_io_buf = NULL; }
    s_snd_bg_ready = false;
    s_snd_bg_stopping = 0;
}

static inline void pgm2_snd_bg_request_locked(UINT32 next_page)
{
    if (next_page < s_snd_bg_limit_pgs) {
        UINT32 cnt = s_snd_bg_limit_pgs - next_page;
        if (cnt > PGM2_SND_BG_PAGES) cnt = PGM2_SND_BG_PAGES;
        s_snd_bg_req_start = next_page;
        s_snd_bg_req_count = cnt;
        s_snd_bg_req_valid = true;
    }
}
#endif

static inline UINT32 pgm2_plru_victim(UINT8 v)
{
    return (!(v & 1u)) ? ((v & 2u) ? 1u : 0u) : ((v & 4u) ? 3u : 2u);
}

static inline void pgm2_plru_promote(UINT8 *set_lru, UINT32 set, UINT32 way)
{
    UINT8 v = set_lru[set];
    if (way == 0u)      v = (UINT8)((v & ~0x3u) | 0x3u);
    else if (way == 1u) v = (UINT8)((v & ~0x3u) | 0x1u);
    else if (way == 2u) v = (UINT8)((v & ~0x5u) | 0x4u);
    else                v = (UINT8)(v & ~0x5u);
    set_lru[set] = v;
}

static void pgm2_fetch_vram_2pages_raw(UINT8 *dst0, UINT8 *dst1, const Pgm2VramBacking *vb, UINT32 page, UINT8 *ra_buf)
{
    const UINT32 vram_off = page * PGM2_PS3_PAGE_SIZE;
    (void)ra_buf;
#if defined(__PSL1GHT__)
    if (pgm2_vram_dma_read_split(dst0, dst1, vb->local_offset + vram_off, PGM2_PS3_PAGE_SIZE, PGM2_PS3_PAGE_SIZE)) {
        return;
    }
#endif
    pgm2_copy_vram_cpu(dst0, vb->vram + vram_off, PGM2_PS3_PAGE_SIZE);
    pgm2_copy_vram_cpu(dst1, vb->vram + vram_off + PGM2_PS3_PAGE_SIZE, PGM2_PS3_PAGE_SIZE);
    g_pgm2_vram_cpu_xfers += 2u;
}

static UINT32 pgm2CacheMissCommon(pgm2_cache_fh_t fp, const Pgm2VramBacking *vramBacking, UINT8 *cacheBuf, INT32 *tags, UINT8 *set_lru,
    UINT32 numSlots, UINT32 page, UINT32 totalLen, UINT32 &misses, UINT32 &errors, UINT8 *ra_buf)
{
    UINT32 set_mask = (numSlots >> 2) - 1u;
    UINT32 set = page & set_mask;
    UINT32 base = set << 2;
    for (UINT32 w = 0; w < 4u; ++w) {
        if (tags[base + w] == (INT32)page) {
            pgm2_plru_promote(set_lru, set, w);
            return base + w;
        }
    }

    misses++;

    // Fast RSX VRAM backing path: hardware M2MF DMA (~0.01 ms/page) + tail/sparse shortcut (0 HDD seeks).
    // For partial_prefix VRAM backing (e.g. kof98umh SND), pages < active_pages hit VRAM while upper pages stream from HDD.
    const bool useVram = (vramBacking != NULL) && (vramBacking->partial_prefix
        ? (vramBacking->vram != NULL && page < vramBacking->active_pages)
        : (vramBacking->vram != NULL || vramBacking->has_tail_tpl || vramBacking->sparse_map != NULL));
    if (useVram) {
        if (ra_buf != NULL) g_pgm2_vram_misses++;
        UINT32 w = 4u;
        for (UINT32 i = 0; i < 4u; ++i) {
            if (tags[base + i] < 0) { w = i; break; }
        }
        if (w == 4u) w = pgm2_plru_victim(set_lru[set]);
        UINT32 slot = base + w;
        UINT8 *dst = cacheBuf + (slot << PGM2_PS3_PAGE_SHIFT);

        /* Sequential 2-page (32 KiB) batch M2MF DMA prefetch for audio (snd) streams:
         * halves snd_miss and RSX mutex acquisitions vs single-page fetches, using LIP
         * insertion for page+1 so speculative neighbors never evict hot ways. */
        if (vramBacking == &g_pgm2_snd_vram && ra_buf != NULL
            && vramBacking->vram != NULL
            && vramBacking->sparse_map == NULL
            && vramBacking->pack_mode == PGM2_VRAM_PACK_RAW
            && vramBacking->page_stride == PGM2_PS3_PAGE_SIZE
            && (page + 1u) < vramBacking->active_pages
            && ((page + 2u) * PGM2_PS3_PAGE_SIZE) <= vramBacking->vram_bytes)
        {
            const UINT32 next_page = page + 1u;
            const UINT32 nset = next_page & set_mask;
            const UINT32 nbase = nset << 2;
            bool next_present = false;
            UINT32 nempty = 4u;
            for (UINT32 i = 0; i < 4u; ++i) {
                if (tags[nbase + i] == (INT32)next_page) { next_present = true; break; }
                if (nempty == 4u && tags[nbase + i] < 0) nempty = i;
            }
            if (!next_present && nset != set) {
                const UINT32 nw = (nempty < 4u) ? nempty : pgm2_plru_victim(set_lru[nset]);
                const UINT32 nslot = nbase + nw;
                UINT8 *ndst = cacheBuf + (nslot << PGM2_PS3_PAGE_SHIFT);
                pgm2_fetch_vram_2pages_raw(dst, ndst, vramBacking, page, ra_buf);
                tags[slot] = (INT32)page;
                pgm2_plru_promote(set_lru, set, w);
                tags[nslot] = (INT32)next_page;
                /* LIP: leave speculative next_page at victim position (no promote) */
                return slot;
            }
        }

        pgm2_fetch_vram_page(dst, vramBacking, page);
        tags[slot] = (INT32)page;
        pgm2_plru_promote(set_lru, set, w);
        return slot;
    }

#if defined(__PSL1GHT__)
    /* Fast check of background SND prefetch staging buffer (< 1 us mutex, 0 HDD I/O on hit). */
    if (ra_buf == s_pgm2_ra_snd && s_snd_bg_ready) {
        sysMutexLock(s_snd_bg_mtx, 0);
        if (s_snd_bg_ready_count > 0 && page >= s_snd_bg_ready_start
            && page < s_snd_bg_ready_start + s_snd_bg_ready_count)
        {
            const UINT32 start_idx = page - s_snd_bg_ready_start;
            const UINT32 avail_pgs = s_snd_bg_ready_count - start_idx;
            const UINT32 next_pg   = s_snd_bg_ready_start + s_snd_bg_ready_count;
            UINT32 req_slot = 0;
            for (UINT32 i = 0; i < avail_pgs; ++i) {
                UINT32 sp = page + i;
                if ((sp << PGM2_PS3_PAGE_SHIFT) >= totalLen) break;
                UINT32 sset = sp & set_mask;
                UINT32 sb = sset << 2;
                UINT32 found = 4u, empty_w = 4u;
                for (UINT32 w = 0; w < 4u; ++w) {
                    if (tags[sb + w] == (INT32)sp) { found = w; break; }
                    if (empty_w == 4u && tags[sb + w] < 0) empty_w = w;
                }
                UINT32 sslot;
                if (found < 4u) {
                    sslot = sb + found;
                    if (sp == page) pgm2_plru_promote(set_lru, sset, found);
                } else {
                    UINT32 w = (empty_w < 4u) ? empty_w : pgm2_plru_victim(set_lru[sset]);
                    sslot = sb + w;
                    memcpy(cacheBuf + (sslot << PGM2_PS3_PAGE_SHIFT),
                        s_snd_bg_ready_buf + ((start_idx + i) << PGM2_PS3_PAGE_SHIFT),
                        PGM2_PS3_PAGE_SIZE);
                    tags[sslot] = (INT32)sp;
                    if (sp == page) pgm2_plru_promote(set_lru, sset, w);
                }
                if (sp == page) req_slot = sslot;
            }
            s_snd_bg_ready_count = 0;
            g_pgm2_snd_bg_hits++;
            pgm2_snd_bg_request_locked(next_pg);
            sysMutexUnlock(s_snd_bg_mtx);
            sysSemPost(s_snd_bg_sem, 1);
            return req_slot;
        }
        sysMutexUnlock(s_snd_bg_mtx);
    }
#endif

    if (ra_buf != NULL) g_pgm2_hdd_misses++;

    // Read-ahead: 128 KiB aligned for sprites; 64 KiB forward (page..page+3) for HDD audio
    // streams so BGM starts/seeks complete in ~3-6 ms while the background thread prefetches +448 KiB.
    if (ra_buf != NULL && pgm2_cache_fh_valid(fp)) {
        const bool is_snd_ra = (ra_buf == s_pgm2_ra_snd);
        const UINT32 ra_pages = is_snd_ra ? 4u : 8u;
        const UINT32 base_page = is_snd_ra ? page : (page & ~(ra_pages - 1u));
        uint64_t ra_off = (uint64_t)base_page << PGM2_PS3_PAGE_SHIFT;
        if (ra_off < (uint64_t)totalLen) {
            size_t want = (size_t)ra_pages * PGM2_PS3_PAGE_SIZE;
            if (ra_off + (uint64_t)want > (uint64_t)totalLen)
                want = (size_t)((uint64_t)totalLen - ra_off);
            size_t got = pgm2_cache_fh_read_at(fp, ra_off, ra_buf, want);
            if (got > 0) {
                if (got < (size_t)ra_pages * PGM2_PS3_PAGE_SIZE)
                    memset(ra_buf + got, 0, (size_t)ra_pages * PGM2_PS3_PAGE_SIZE - got);

                UINT32 req_slot = 0;
                for (UINT32 i = 0; i < ra_pages; i++) {
                    UINT32 sp = base_page + i;
                    if ((sp << PGM2_PS3_PAGE_SHIFT) >= totalLen) break;
                    UINT32 sset = sp & set_mask;
                    UINT32 sb = sset << 2;
                    UINT32 found = 4u;
                    UINT32 empty_w = 4u;
                    for (UINT32 w = 0; w < 4u; ++w) {
                        if (tags[sb + w] == (INT32)sp) { found = w; break; }
                        if (empty_w == 4u && tags[sb + w] < 0) empty_w = w;
                    }
                    UINT32 sslot;
                    if (found < 4u) {
                        sslot = sb + found;
                        if (sp == page) pgm2_plru_promote(set_lru, sset, found);
                    } else {
                        UINT32 w = (empty_w < 4u) ? empty_w : pgm2_plru_victim(set_lru[sset]);
                        sslot = sb + w;
                        memcpy(cacheBuf + (sslot << PGM2_PS3_PAGE_SHIFT), ra_buf + (i << PGM2_PS3_PAGE_SHIFT), PGM2_PS3_PAGE_SIZE);
                        tags[sslot] = (INT32)sp;
                        // Promote only the demanded page to MRU; speculative neighbors stay at LRU victim!
                        if (sp == page) pgm2_plru_promote(set_lru, sset, w);
                    }
                    if (sp == page) req_slot = sslot;
                }
#if defined(__PSL1GHT__)
                if (is_snd_ra && s_snd_bg_ready) {
                    const u64 now_us = (u64)sysGetSystemTime();
                    sysMutexLock(s_snd_bg_mtx, 0);
                    s_snd_bg_last_io_us = now_us;
                    pgm2_snd_bg_request_locked(base_page + ra_pages);
                    sysMutexUnlock(s_snd_bg_mtx);
                    sysSemPost(s_snd_bg_sem, 1);
                }
#endif
                return req_slot;
            }
        }
    }

    UINT32 w = 4u;
    for (UINT32 i = 0; i < 4u; ++i) {
        if (tags[base + i] < 0) { w = i; break; }
    }
    if (w == 4u) w = pgm2_plru_victim(set_lru[set]);
    UINT32 slot = base + w;

    UINT8 *dst = cacheBuf + (slot << PGM2_PS3_PAGE_SHIFT);
    uint64_t file_offset = (uint64_t)page << PGM2_PS3_PAGE_SHIFT;

    if (!pgm2_cache_fh_valid(fp) || file_offset >= (uint64_t)totalLen) {
        memset(dst, 0, PGM2_PS3_PAGE_SIZE);
        errors++;
        tags[slot] = (INT32)page;
        pgm2_plru_promote(set_lru, set, w);
        return slot;
    }

    size_t want = PGM2_PS3_PAGE_SIZE;
    if (file_offset + (uint64_t)want > (uint64_t)totalLen)
        want = (size_t)((uint64_t)totalLen - file_offset);
    size_t got = pgm2_cache_fh_read_at(fp, file_offset, dst, want);
    if (got < PGM2_PS3_PAGE_SIZE) {
        memset(dst + got, 0, PGM2_PS3_PAGE_SIZE - got);
        if (got < want) errors++;
    }
    tags[slot] = (INT32)page;
    pgm2_plru_promote(set_lru, set, w);
    return slot;
}

// --- KOV3 Stage 1 warmup page lists (pre-loaded on cache init to avoid cold-start HDD seeks) ---
#if PS3_PGM2_FILE_CACHE
static const UINT32 s_warm_bg[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 15, 16, 17, 18, 19, 20, 21,
    22, 23, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
    45, 46, 47, 63, 82, 84, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97,
};
static const UINT32 s_warm_mask[] = {
    0, 1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    23, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
    42, 43, 46, 48, 50, 69, 70, 73, 74, 78, 79, 84, 156, 158, 161, 173,
    175, 178, 179, 180, 183, 184, 185, 186, 187, 188, 199, 200, 203, 204, 205, 207,
    208, 239, 241, 657, 660, 667, 668, 690, 692, 693, 695, 696, 704, 705, 707, 708,
    709, 716, 717, 718, 736, 737, 738, 739, 740, 741, 742, 743, 781, 782, 783, 784,
    857, 858, 859, 860, 861, 862, 863, 864, 865, 866, 867, 868, 869, 870, 871, 873,
    898, 899, 900, 901, 902, 1984, 1989, 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008, 2012,
    2013, 2015, 2016,
};
static const UINT32 s_warm_col[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 19, 20,
    21, 22, 23, 34, 35, 36, 37, 38, 39, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 54, 55, 56, 57, 59, 60, 61, 62, 63, 64, 65, 66,
    67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82,
    107, 108, 117, 118, 127, 195, 220, 483, 492, 503, 540, 541, 546, 547, 549, 554,
    555, 556, 557, 558, 559, 560, 597, 598, 599, 605, 606, 607, 613, 616, 691, 693,
    698, 699, 3331, 3336, 3356, 3357, 3416, 3426, 3433, 3434, 3442, 3443, 3444, 3456, 3457, 3458,
    3460, 3461, 3469, 3470, 3473, 3478, 3510, 3511, 3512, 3513, 3514, 3515, 3592, 3593, 3594, 3595,
    3596, 3597, 3598, 3599, 3605, 3606, 3607, 3608, 3609, 3610, 3611, 3612, 3613, 3614, 3615, 3616,
    3617, 3765, 3766, 3767, 3768, 3769, 3772, 3773, 3774, 3775, 3776, 3777, 3779, 4149, 4150, 4151,
    4152, 4153, 4154, 4156, 4159, 4160, 4161, 4162, 4163, 4164, 4165, 4166, 4168, 4169, 4170, 4171,
    4172, 4173, 4176, 4178, 4179, 4180, 4181, 4182, 4183, 4184, 4188, 4252, 4253, 4254, 4255, 4256,
    4257, 7406, 7411, 7419, 7420, 7455, 7456, 7457, 7460, 7461, 7462, 7463, 7464, 7467, 7468, 7475,
    7476, 7478, 7479, 7480, 7484, 7485, 7486, 7487, 7488,
};
static const UINT32 s_warm_snd[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 67, 68, 74, 75, 87, 276, 277, 278, 286, 292, 505, 531, 532,
    579, 581, 582, 583, 587, 588, 598, 600, 631, 644, 645, 646, 647, 648, 649, 680,
    681, 682, 683, 684, 685, 688, 696, 697, 698, 773, 774, 778, 779, 780, 781, 782,
    783, 784, 785, 786, 787, 788, 789, 790, 791, 792, 793, 794, 795, 796, 797, 798,
    799, 800, 801, 802, 803, 804, 805, 806, 807, 808, 809, 810, 811, 812, 813, 814,
    815, 816, 817, 818, 819, 820, 824, 828, 832, 836, 840, 844, 848, 852, 856, 860,
    864, 868, 872, 876, 879, 880, 881, 882, 883, 884, 885, 886, 887, 888, 889, 890,
    891, 892, 893, 894, 895, 896, 897, 898, 899, 900, 901, 902, 903, 904, 905, 906,
    907, 908, 909, 910, 911, 912, 913, 914, 915, 916, 917, 918, 919, 920, 1906, 1907,
    1910, 1913, 1914, 1921, 1922, 1924, 1939, 1940, 1942, 1943, 1944, 1950, 1951, 1996, 2012, 2020,
    2021, 2051, 2139, 2147, 2148,
};

static void pgm2WarmupCache(pgm2_cache_fh_t fp, const Pgm2VramBacking *vramBacking, UINT8 *buf, INT32 *tags, UINT8 *set_lru, UINT32 numSlots,
    UINT32 totalLen, const UINT32 *pages, UINT32 nPages)
{
    if (!buf || totalLen == 0) return;
    UINT32 dummy_misses = 0, dummy_errors = 0;
    for (UINT32 i = 0; i < nPages; i++) {
        if ((pages[i] << PGM2_PS3_PAGE_SHIFT) >= totalLen) continue;
        pgm2CacheMissCommon(fp, vramBacking, buf, tags, set_lru, numSlots, pages[i], totalLen, dummy_misses, dummy_errors, NULL);
    }
}
#endif // PS3_PGM2_FILE_CACHE

UINT32 pgm2_ps3_bg_cache_miss(UINT32 page)
{
    return pgm2CacheMissCommon(g_pgm2_bg_cache_file, &g_pgm2_bg_vram, Pgm2BgPageCache, Pgm2BgPageTag, Pgm2BgSetLru,
        PGM2_PS3_BG_CACHE_PAGES, page, g_pgm2_bg_cache_len, g_pgm2_bg_misses, g_pgm2_bg_errors, s_pgm2_ra_spr);
}

UINT32 pgm2_ps3_mask_cache_miss(UINT32 page)
{
    return pgm2CacheMissCommon(g_pgm2_mask_cache_file, &g_pgm2_mask_vram, Pgm2MaskPageCache, Pgm2MaskPageTag, Pgm2MaskSetLru,
        PGM2_PS3_MASK_CACHE_PAGES, page, g_pgm2_mask_cache_len, g_pgm2_mask_misses, g_pgm2_mask_errors, s_pgm2_ra_spr);
}

UINT32 pgm2_ps3_col_cache_miss(UINT32 page)
{
    return pgm2CacheMissCommon(g_pgm2_col_cache_file, &g_pgm2_col_vram, Pgm2ColPageCache, Pgm2ColPageTag, Pgm2ColSetLru,
        PGM2_PS3_COL_CACHE_PAGES, page, g_pgm2_col_cache_len, g_pgm2_col_misses, g_pgm2_col_errors, s_pgm2_ra_spr);
}

UINT32 pgm2_ps3_snd_cache_miss(UINT32 page)
{
    return pgm2CacheMissCommon(g_pgm2_snd_cache_file, &g_pgm2_snd_vram, Pgm2SndPageCache, Pgm2SndPageTag, Pgm2SndSetLru,
        PGM2_PS3_SND_CACHE_PAGES, page, g_pgm2_snd_cache_len, g_pgm2_snd_misses, g_pgm2_snd_errors, s_pgm2_ra_snd);
}

struct Pgm2CacheMeta {
    UINT32 magic;
    UINT32 version;
    char   drv[32];
    INT32  idx0;
    INT32  idx1;
    UINT32 crc0;
    UINT32 len0;
    UINT32 crc1;
    UINT32 len1;
    UINT32 outLen;
    INT32  mode;
};

struct Pgm2CacheMetaV2 {
    UINT32 magic;
    UINT32 version; /* 2 = two-segment cache (e.g. kof98umh SND wave0+wave1, COL spa0/b0 + gap + spa2/b2) */
    char   drv[32];
    INT32  idx0, idx1, idx2, idx3;
    UINT32 crc0, len0, crc1, len1;
    UINT32 crc2, len2, crc3, len3;
    UINT32 seg1Len, seg2Off, seg2Len, outLen;
    INT32  mode;
};

static bool pgm2ExtractRomToFile(INT32 romIdx, UINT32 expectedLen, const char *tmpPath,
    const char *progLabel = NULL, int pctStart = 0, int pctSpan = 0)
{
    const UINT32 chunkSize = 1024u * 1024u; /* 1 MiB LV2 writes */
    pgm2_cache_fh_t out = pgm2_cache_fh_create(tmpPath);
    if (!pgm2_cache_fh_valid(out)) return false;

    if (!bDoIpsPatch && BurnExtLoadRomChunk != NULL) {
        UINT8 *chunk = (UINT8 *)BurnMalloc(chunkSize);
        if (chunk) {
            bool ok = true;
            for (UINT32 off = 0; off < expectedLen; off += chunkSize) {
                UINT32 want = expectedLen - off;
                if (want > chunkSize) want = chunkSize;
                INT32 loaded = 0;
                if (BurnExtLoadRomChunk(chunk, &loaded, romIdx, off, want) != 0 || (UINT32)loaded != want) {
                    ok = false;
                    break;
                }
                if (!pgm2_cache_fh_write_all(out, chunk, want)) {
                    ok = false;
                    break;
                }
                if (progLabel && pctSpan > 0 && expectedLen > 0) {
                    int pct = pctStart + (int)(((uint64_t)(off + want) * (uint64_t)pctSpan) / expectedLen);
                    pgm2_progress_report(progLabel, pct);
                }
            }
            BurnFree(chunk);
            pgm2_cache_fh_close(out);
            if (ok) return true;
            out = pgm2_cache_fh_create(tmpPath);
            if (!pgm2_cache_fh_valid(out)) return false;
        }
    }

    if (!BurnExtLoadRom) { pgm2_cache_fh_close(out); return false; }
    UINT8 *full = (UINT8 *)BurnMalloc(expectedLen);
    if (!full) { pgm2_cache_fh_close(out); return false; }
    INT32 wrote = 0;
    bool ok = (BurnExtLoadRom(full, &wrote, romIdx) == 0) && pgm2_cache_fh_write_all(out, full, expectedLen);
    BurnFree(full);
    pgm2_cache_fh_close(out);
    if (!ok) remove(tmpPath);
    return ok;
}

static bool pgm2MetaMatches(const char *metaPath, const char *cachePath, const Pgm2CacheMeta &want)
{
    FILE *mf = fopen(metaPath, "rb");
    if (!mf) return false;
    Pgm2CacheMeta got;
    size_t n = fread(&got, 1, sizeof(got), mf);
    fclose(mf);
    if (n != sizeof(got) || memcmp(&got, &want, sizeof(got)) != 0) return false;

    FILE *cf = fopen(cachePath, "rb");
    if (!cf) return false;
    if (fseek(cf, 0, SEEK_END) != 0) { fclose(cf); return false; }
    long sz = ftell(cf);
    fclose(cf);
    return sz == (long)want.outLen;
}

static void pgm2SwapEndian32Chunk(UINT8 *buf, UINT32 len)
{
    UINT32 *p = (UINT32 *)buf;
    UINT32 count = len >> 2;
    for (UINT32 i = 0; i < count; i++) {
        UINT32 v = p[i];
        p[i] = ((v & 0xff000000u) >> 24) | ((v & 0x00ff0000u) >> 8) |
               ((v & 0x0000ff00u) << 8)  | ((v & 0x000000ffu) << 24);
    }
}

static void pgm2SwapBytes16Chunk(UINT8 *buf, UINT32 len)
{
    UINT32 i = 0;
    if (((uintptr_t)buf & 3u) == 0) {
        UINT32 *p32 = (UINT32 *)buf;
        UINT32 count = len >> 2;
        for (UINT32 k = 0; k < count; k++) {
            UINT32 v = p32[k];
            p32[k] = ((v & 0x00ff00ffu) << 8) | ((v & 0xff00ff00u) >> 8);
        }
        i = count << 2;
    }
    for (; i + 1 < len; i += 2) {
        UINT8 t = buf[i];
        buf[i] = buf[i + 1];
        buf[i + 1] = t;
    }
}

static void pgm2Interleave16Chunk(UINT8 *outBuf, const UINT8 *buf0, const UINT8 *buf1, UINT32 stepIn)
{
    const UINT16 *s0 = (const UINT16 *)buf0;
    const UINT16 *s1 = (const UINT16 *)buf1;
    UINT16 *dst = (UINT16 *)outBuf;
    UINT32 n16 = stepIn >> 1;
    UINT32 k = 0;
    for (; k + 3 < n16; k += 4) {
        dst[(k << 1) + 0] = s0[k + 0]; dst[(k << 1) + 1] = s1[k + 0];
        dst[(k << 1) + 2] = s0[k + 1]; dst[(k << 1) + 3] = s1[k + 1];
        dst[(k << 1) + 4] = s0[k + 2]; dst[(k << 1) + 5] = s1[k + 2];
        dst[(k << 1) + 6] = s0[k + 3]; dst[(k << 1) + 7] = s1[k + 3];
    }
    for (; k < n16; k++) {
        dst[(k << 1) + 0] = s0[k];
        dst[(k << 1) + 1] = s1[k];
    }
}

static void pgm2DecodeCacheChunk(UINT8 *outBuf, UINT32 stepOut, UINT32 absOffset, int mode)
{
    if (mode == 1) {
        pgm2_iga_mask_decode_chunk((UINT16 *)outBuf, (INT32)stepOut, 0x0000, absOffset >> 2);
    } else if (mode == 2) {
        pgm2_sprite_colour_decode_chunk((UINT16 *)outBuf, (INT32)stepOut);
    } else if (mode == 3) {
        pgm2SwapEndian32Chunk(outBuf, stepOut);
    } else if (mode == 4) {
        pgm2SwapBytes16Chunk(outBuf, stepOut);
    }
}

static bool pgm2WriteCacheSegment(
    pgm2_cache_fh_t fout, const char *cachePath, const char *tag,
    INT32 idx0, INT32 idx1, UINT32 romLen0, UINT32 romLen1,
    UINT32 segLen, UINT32 baseOffset, int mode,
    UINT32 progTotalBytes, UINT32 progBaseBytes)
{
    char tmp0[272], tmp1[272], progMsg[96];
    snprintf(tmp0, sizeof(tmp0), "%s.tmp0", cachePath);
    snprintf(tmp1, sizeof(tmp1), "%s.tmp1", cachePath);

    const UINT32 totalMB = (progTotalBytes + (1u << 19)) >> 20;
    const bool canChunk = (!bDoIpsPatch && BurnExtLoadRomChunk != NULL);

    /* Fast path A: Single ROM segment -> stream directly from ZIP into .cache (zero .tmp0 I/O!) */
    if (idx1 < 0) {
        const UINT32 outChunk = 1024u * 1024u;
        UINT8 *outBuf = (UINT8 *)BurnMalloc(outChunk);
        if (!outBuf) return false;

        bool streamedOk = false;
        if (canChunk && segLen == romLen0) {
            streamedOk = true;
            UINT32 written = 0;
            while (written < segLen) {
                UINT32 stepOut = segLen - written;
                if (stepOut > outChunk) stepOut = outChunk;
                INT32 loaded = 0;
                if (BurnExtLoadRomChunk(outBuf, &loaded, idx0, written, stepOut) != 0 || (UINT32)loaded != stepOut) {
                    streamedOk = false;
                    break;
                }
                pgm2DecodeCacheChunk(outBuf, stepOut, baseOffset + written, mode);
                if (!pgm2_cache_fh_write_all(fout, outBuf, stepOut)) {
                    BurnFree(outBuf);
                    return false;
                }
                written += stepOut;
                UINT32 curBytes = progBaseBytes + written;
                snprintf(progMsg, sizeof(progMsg), "Building %s cache (%u/%u MB)...",
                    tag, (unsigned)(curBytes >> 20), (unsigned)totalMB);
                pgm2_progress_report(progMsg,
                    (int)(((uint64_t)curBytes * 100ULL) / (progTotalBytes ? progTotalBytes : 1u)));
            }
        }
        if (streamedOk) {
            BurnFree(outBuf);
            return true;
        }

        /* Fallback (e.g. 7z or IPS): rewind output and extract idx0 via tmp0 */
        if (!pgm2_cache_fh_seek(fout, baseOffset)) { BurnFree(outBuf); return false; }
        snprintf(progMsg, sizeof(progMsg), "Extracting %s ROM...", tag);
        if (!pgm2ExtractRomToFile(idx0, romLen0, tmp0, progMsg, 0, 50)) {
            BurnFree(outBuf);
            remove(tmp0);
            return false;
        }
        pgm2_cache_fh_t f0 = pgm2_cache_fh_open(tmp0);
        bool ok = pgm2_cache_fh_valid(f0);
        UINT32 written = 0;
        while (ok && written < segLen) {
            UINT32 stepOut = segLen - written;
            if (stepOut > outChunk) stepOut = outChunk;
            if (pgm2_cache_fh_read_seq(f0, outBuf, stepOut) != stepOut) { ok = false; break; }
            pgm2DecodeCacheChunk(outBuf, stepOut, baseOffset + written, mode);
            if (!pgm2_cache_fh_write_all(fout, outBuf, stepOut)) { ok = false; break; }
            written += stepOut;
            UINT32 curBytes = progBaseBytes + written;
            snprintf(progMsg, sizeof(progMsg), "Building %s cache (%u/%u MB)...",
                tag, (unsigned)(curBytes >> 20), (unsigned)totalMB);
            pgm2_progress_report(progMsg,
                (int)(((uint64_t)curBytes * 100ULL) / (progTotalBytes ? progTotalBytes : 1u)));
        }
        pgm2_cache_fh_close(f0);
        BurnFree(outBuf);
        remove(tmp0);
        return ok;
    }

    /* Fast path B: Dual interleaved ROMs -> extract idx0 to tmp0 (1 MiB LV2),
     * then stream idx1 directly from ZIP while interleaving & decoding (eliminates tmp1 I/O!). */
    const int pBase = (int)(((uint64_t)progBaseBytes * 100ULL) / (progTotalBytes ? progTotalBytes : 1u));
    const int pSeg  = (int)(((uint64_t)segLen * 100ULL) / (progTotalBytes ? progTotalBytes : 1u));
    const int pExt  = (pSeg > 2) ? (pSeg / 3) : 1;
    snprintf(progMsg, sizeof(progMsg), "Extracting %s part A (%u MB)...", tag, (unsigned)(romLen0 >> 20));
    pgm2_progress_report(progMsg, pBase);
    if (!pgm2ExtractRomToFile(idx0, romLen0, tmp0, progMsg, pBase, pExt)) {
        remove(tmp0);
        return false;
    }

    const UINT32 inChunk = 512u * 1024u;
    const UINT32 outChunk = inChunk * 2u; /* 1 MiB output writes */
    UINT8 *buf0 = (UINT8 *)BurnMalloc(inChunk);
    UINT8 *buf1 = (UINT8 *)BurnMalloc(inChunk);
    UINT8 *outBuf = (UINT8 *)BurnMalloc(outChunk);
    pgm2_cache_fh_t f0 = pgm2_cache_fh_open(tmp0);
    pgm2_cache_fh_t f1 = PGM2_CACHE_FH_INVALID;
    bool streamIdx1 = (canChunk && (segLen >> 1) == romLen1);

    if (!streamIdx1) {
        snprintf(progMsg, sizeof(progMsg), "Extracting %s part B (%u MB)...", tag, (unsigned)(romLen1 >> 20));
        if (!pgm2ExtractRomToFile(idx1, romLen1, tmp1)) {
            pgm2_cache_fh_close(f0);
            if (outBuf) BurnFree(outBuf);
            if (buf1) BurnFree(buf1);
            if (buf0) BurnFree(buf0);
            remove(tmp0); remove(tmp1);
            return false;
        }
        f1 = pgm2_cache_fh_open(tmp1);
    }

    bool ok = (buf0 && buf1 && outBuf && pgm2_cache_fh_valid(f0) && (streamIdx1 || pgm2_cache_fh_valid(f1)));
    UINT32 written = 0;
    while (ok && written < segLen) {
        UINT32 stepOut = segLen - written;
        if (stepOut > outChunk) stepOut = outChunk;
        UINT32 stepIn = stepOut >> 1;

        if (pgm2_cache_fh_read_seq(f0, buf0, stepIn) != stepIn) { ok = false; break; }

        if (streamIdx1) {
            INT32 loaded = 0;
            if (BurnExtLoadRomChunk(buf1, &loaded, idx1, written >> 1, stepIn) != 0 || (UINT32)loaded != stepIn) {
                if (written == 0u) {
                    /* Seamless fallback (e.g. 7z archive): extract idx1 to tmp1 */
                    streamIdx1 = false;
                    if (!pgm2ExtractRomToFile(idx1, romLen1, tmp1)) { ok = false; break; }
                    f1 = pgm2_cache_fh_open(tmp1);
                    if (!pgm2_cache_fh_valid(f1) || pgm2_cache_fh_read_seq(f1, buf1, stepIn) != stepIn) {
                        ok = false; break;
                    }
                } else {
                    ok = false; break;
                }
            }
        } else {
            if (pgm2_cache_fh_read_seq(f1, buf1, stepIn) != stepIn) { ok = false; break; }
        }

        pgm2Interleave16Chunk(outBuf, buf0, buf1, stepIn);
        pgm2DecodeCacheChunk(outBuf, stepOut, baseOffset + written, mode);
        if (!pgm2_cache_fh_write_all(fout, outBuf, stepOut)) { ok = false; break; }
        written += stepOut;

        UINT32 curBytes = progBaseBytes + written;
        int pct = pBase + pExt + (int)(((uint64_t)written * (uint64_t)(pSeg > pExt ? (pSeg - pExt) : 1)) / (segLen ? segLen : 1u));
        if (pct > 100) pct = 100;
        snprintf(progMsg, sizeof(progMsg), "Building %s cache (%u/%u MB)...",
            tag, (unsigned)(curBytes >> 20), (unsigned)totalMB);
        pgm2_progress_report(progMsg, pct);
    }

    pgm2_cache_fh_close(f0);
    pgm2_cache_fh_close(f1);
    if (outBuf) BurnFree(outBuf);
    if (buf1) BurnFree(buf1);
    if (buf0) BurnFree(buf0);
    remove(tmp0);
    remove(tmp1);
    return ok;
}

/* mode: 0=BG raw, 1=Mask IGA u12+u16 decode, 2=Colour decode, 3=Mask 32-bit swap, 4=SND 16-bit swap */
static bool pgm2BuildAndOpenRegionCache(
    const char *tag, const char *memLabel,
    INT32 idx0, INT32 idx1, UINT32 outLen, int mode,
    pgm2_cache_fh_t *outFp, UINT8 **outCacheBuf, INT32 *tags, UINT8 *set_lru, UINT32 numSlots,
    INT32 *outActive, UINT32 *outCachedLen)
{
    if (outLen == 0 || idx0 < 0) {
        *outActive = 0;
        *outCachedLen = 0;
        return true;
    }

    struct BurnRomInfo ri0, ri1;
    memset(&ri0, 0, sizeof(ri0));
    memset(&ri1, 0, sizeof(ri1));
    if (BurnDrvGetRomInfo(&ri0, idx0) != 0 || ri0.nLen == 0) return false;
    if (idx1 >= 0 && (BurnDrvGetRomInfo(&ri1, idx1) != 0 || ri1.nLen == 0)) return false;

    char cachePath[256], metaPath[272], vmapPath[280];
    const char *dir = pgm2CacheDir();
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    const char *drvTag = (drv && drv[0]) ? drv : "game";
    snprintf(cachePath, sizeof(cachePath), "%s/fbneo-pgm2-%s-%s.cache", dir, drvTag, tag);
    snprintf(metaPath, sizeof(metaPath), "%s.meta", cachePath);
    snprintf(vmapPath, sizeof(vmapPath), "%s.vmap", cachePath);

    Pgm2CacheMeta meta;
    memset(&meta, 0, sizeof(meta));
    meta.magic = 0x50474D32u;
    meta.version = 1;
    if (drv) strncpy(meta.drv, drv, sizeof(meta.drv) - 1);
    meta.idx0 = idx0; meta.idx1 = idx1;
    meta.crc0 = ri0.nCrc; meta.len0 = ri0.nLen;
    meta.crc1 = (idx1 >= 0) ? ri1.nCrc : 0u;
    meta.len1 = (idx1 >= 0) ? ri1.nLen : 0u;
    meta.outLen = outLen;
    meta.mode = mode;

    if (!pgm2MetaMatches(metaPath, cachePath, meta)) {
        remove(metaPath);
        remove(vmapPath);
        remove(cachePath);
        pgm2_cache_fh_t fout = pgm2_cache_fh_create(cachePath);
        if (!pgm2_cache_fh_valid(fout)) return false;

        bool ok = pgm2WriteCacheSegment(fout, cachePath, tag,
            idx0, idx1, ri0.nLen, ri1.nLen, outLen, 0u, mode, outLen, 0u);
        pgm2_cache_fh_close(fout);
        if (!ok) { remove(cachePath); return false; }

        FILE *mf = fopen(metaPath, "wb");
        if (mf) { fwrite(&meta, 1, sizeof(meta), mf); fclose(mf); }
    }

    *outFp = pgm2_cache_fh_open(cachePath);
    if (!pgm2_cache_fh_valid(*outFp)) return false;
    PGM2_MEM_LABEL(memLabel);
    *outCacheBuf = (UINT8 *)BurnMalloc(numSlots * PGM2_PS3_PAGE_SIZE);
    if (!*outCacheBuf) {
        pgm2_cache_fh_close(*outFp);
        return false;
    }
    memset(*outCacheBuf, 0, numSlots * PGM2_PS3_PAGE_SIZE);
    for (UINT32 i = 0; i < numSlots; i++) tags[i] = -1;
    memset(set_lru, 0, numSlots >> 2);
    *outCachedLen = outLen;
    *outActive = 1;
    return true;
}

static bool pgm2MetaV2Matches(const char *metaPath, const char *cachePath, const Pgm2CacheMetaV2 &want)
{
    FILE *mf = fopen(metaPath, "rb");
    if (!mf) return false;
    Pgm2CacheMetaV2 got;
    size_t n = fread(&got, 1, sizeof(got), mf);
    fclose(mf);
    if (n != sizeof(got) || memcmp(&got, &want, sizeof(got)) != 0) return false;

    FILE *cf = fopen(cachePath, "rb");
    if (!cf) return false;
    if (fseek(cf, 0, SEEK_END) != 0) { fclose(cf); return false; }
    long sz = ftell(cf);
    fclose(cf);
    return sz == (long)want.outLen;
}

static bool pgm2BuildAndOpenMultiSegCache(
    const char *tag, const char *memLabel,
    INT32 idx0, INT32 idx1, UINT32 seg1Len,
    INT32 idx2, INT32 idx3, UINT32 seg2Off, UINT32 seg2Len,
    UINT32 outLen, int mode,
    pgm2_cache_fh_t *outFp, UINT8 **outCacheBuf, INT32 *tags, UINT8 *set_lru, UINT32 numSlots,
    INT32 *outActive, UINT32 *outCachedLen)
{
    if (outLen == 0 || idx0 < 0 || idx2 < 0 || seg2Off < seg1Len || seg2Off + seg2Len > outLen) {
        *outActive = 0;
        *outCachedLen = 0;
        return false;
    }

    struct BurnRomInfo ri0, ri1, ri2, ri3;
    memset(&ri0, 0, sizeof(ri0)); memset(&ri1, 0, sizeof(ri1));
    memset(&ri2, 0, sizeof(ri2)); memset(&ri3, 0, sizeof(ri3));
    if (BurnDrvGetRomInfo(&ri0, idx0) != 0 || ri0.nLen == 0) return false;
    if (idx1 >= 0 && (BurnDrvGetRomInfo(&ri1, idx1) != 0 || ri1.nLen == 0)) return false;
    if (BurnDrvGetRomInfo(&ri2, idx2) != 0 || ri2.nLen == 0) return false;
    if (idx3 >= 0 && (BurnDrvGetRomInfo(&ri3, idx3) != 0 || ri3.nLen == 0)) return false;

    char cachePath[256], metaPath[272], vmapPath[280], progMsg[96];
    const char *dir = pgm2CacheDir();
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    const char *drvTag = (drv && drv[0]) ? drv : "game";
    snprintf(cachePath, sizeof(cachePath), "%s/fbneo-pgm2-%s-%s.cache", dir, drvTag, tag);
    snprintf(metaPath, sizeof(metaPath), "%s.meta", cachePath);
    snprintf(vmapPath, sizeof(vmapPath), "%s.vmap", cachePath);

    Pgm2CacheMetaV2 meta;
    memset(&meta, 0, sizeof(meta));
    meta.magic = 0x50474D32u;
    meta.version = 2;
    if (drv) strncpy(meta.drv, drv, sizeof(meta.drv) - 1);
    meta.idx0 = idx0; meta.idx1 = idx1; meta.idx2 = idx2; meta.idx3 = idx3;
    meta.crc0 = ri0.nCrc; meta.len0 = ri0.nLen;
    meta.crc1 = (idx1 >= 0) ? ri1.nCrc : 0u; meta.len1 = (idx1 >= 0) ? ri1.nLen : 0u;
    meta.crc2 = ri2.nCrc; meta.len2 = ri2.nLen;
    meta.crc3 = (idx3 >= 0) ? ri3.nCrc : 0u; meta.len3 = (idx3 >= 0) ? ri3.nLen : 0u;
    meta.seg1Len = seg1Len;
    meta.seg2Off = seg2Off;
    meta.seg2Len = seg2Len;
    meta.outLen = outLen;
    meta.mode = mode;

    if (!pgm2MetaV2Matches(metaPath, cachePath, meta)) {
        remove(metaPath);
        remove(vmapPath);
        remove(cachePath);
        pgm2_cache_fh_t fout = pgm2_cache_fh_create(cachePath);
        if (!pgm2_cache_fh_valid(fout)) return false;

        bool ok = pgm2WriteCacheSegment(fout, cachePath, tag,
            idx0, idx1, ri0.nLen, ri1.nLen, seg1Len, 0u, mode, outLen, 0u);
        if (ok && seg2Off > seg1Len) {
            const UINT32 zChunk = 1024u * 1024u;
            UINT8 *zBuf = (UINT8 *)BurnMalloc(zChunk);
            if (!zBuf) {
                ok = false;
            } else {
                memset(zBuf, 0, zChunk);
                UINT32 gap = seg2Off - seg1Len;
                UINT32 pos = seg1Len;
                while (ok && gap > 0u) {
                    UINT32 step = (gap > zChunk) ? zChunk : gap;
                    if (!pgm2_cache_fh_write_all(fout, zBuf, step)) ok = false;
                    gap -= step;
                    pos += step;
                    snprintf(progMsg, sizeof(progMsg), "Building %s cache (%u/%u MB)...",
                        tag, (unsigned)(pos >> 20), (unsigned)(outLen >> 20));
                    pgm2_progress_report(progMsg, (int)(((uint64_t)pos * 100ULL) / outLen));
                }
                BurnFree(zBuf);
            }
        }
        if (ok) {
            ok = pgm2WriteCacheSegment(fout, cachePath, tag,
                idx2, idx3, ri2.nLen, ri3.nLen, seg2Len, seg2Off, mode, outLen, seg2Off);
        }
        if (ok && seg2Off + seg2Len < outLen) {
            const UINT32 zChunk = 1024u * 1024u;
            UINT8 *zBuf = (UINT8 *)BurnMalloc(zChunk);
            if (!zBuf) {
                ok = false;
            } else {
                memset(zBuf, 0, zChunk);
                UINT32 tail = outLen - (seg2Off + seg2Len);
                UINT32 pos = seg2Off + seg2Len;
                while (ok && tail > 0u) {
                    UINT32 step = (tail > zChunk) ? zChunk : tail;
                    if (!pgm2_cache_fh_write_all(fout, zBuf, step)) ok = false;
                    tail -= step;
                    pos += step;
                    snprintf(progMsg, sizeof(progMsg), "Building %s cache (%u/%u MB)...",
                        tag, (unsigned)(pos >> 20), (unsigned)(outLen >> 20));
                    pgm2_progress_report(progMsg, (int)(((uint64_t)pos * 100ULL) / outLen));
                }
                BurnFree(zBuf);
            }
        }
        pgm2_cache_fh_close(fout);
        if (!ok) { remove(cachePath); return false; }

        FILE *mf = fopen(metaPath, "wb");
        if (mf) { fwrite(&meta, 1, sizeof(meta), mf); fclose(mf); }
    }

    *outFp = pgm2_cache_fh_open(cachePath);
    if (!pgm2_cache_fh_valid(*outFp)) return false;
    PGM2_MEM_LABEL(memLabel);
    *outCacheBuf = (UINT8 *)BurnMalloc(numSlots * PGM2_PS3_PAGE_SIZE);
    if (!*outCacheBuf) {
        pgm2_cache_fh_close(*outFp);
        return false;
    }
    memset(*outCacheBuf, 0, numSlots * PGM2_PS3_PAGE_SIZE);
    for (UINT32 i = 0; i < numSlots; i++) tags[i] = -1;
    memset(set_lru, 0, numSlots >> 2);
    *outCachedLen = outLen;
    *outActive = 1;
    return true;
}

static void pgm2Ps3SprCacheExit()
{
    if (nPgm2BgFileCacheActive || nPgm2MaskFileCacheActive || nPgm2ColFileCacheActive || nPgm2SndFileCacheActive) {
        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 cache stats: bg_miss=%u mask_miss=%u col_miss=%u snd_miss=%u (vram=%u hdd=%u) errs=%u/%u/%u/%u\n"),
            g_pgm2_bg_misses, g_pgm2_mask_misses, g_pgm2_col_misses, g_pgm2_snd_misses,
            g_pgm2_vram_misses, g_pgm2_hdd_misses,
            g_pgm2_bg_errors, g_pgm2_mask_errors, g_pgm2_col_errors, g_pgm2_snd_errors);
    }
#if defined(__PSL1GHT__)
    pgm2_snd_bg_exit();
#endif
    nPgm2BgFileCacheActive = nPgm2MaskFileCacheActive = nPgm2ColFileCacheActive = nPgm2SndFileCacheActive = 0;
    if (Pgm2SndTailBuf) { free(Pgm2SndTailBuf); Pgm2SndTailBuf = NULL; }
    Pgm2SndTailStart = Pgm2SndTailLen = 0;
    if (Pgm2SndHdrBuf) { free(Pgm2SndHdrBuf); Pgm2SndHdrBuf = NULL; }
    Pgm2SndHdrLen = 0;
    if (Pgm2BgPageCache) { BurnFree(Pgm2BgPageCache); Pgm2BgPageCache = NULL; }
    if (Pgm2MaskPageCache) { BurnFree(Pgm2MaskPageCache); Pgm2MaskPageCache = NULL; }
    if (Pgm2ColPageCache) { BurnFree(Pgm2ColPageCache); Pgm2ColPageCache = NULL; }
    if (Pgm2SndPageCache) { BurnFree(Pgm2SndPageCache); Pgm2SndPageCache = NULL; }
#if defined(__PSL1GHT__)
    pgm2_vram_dma_exit();
    pgm2FreeVramBacking(&g_pgm2_col_vram);
    pgm2FreeVramBacking(&g_pgm2_mask_vram);
    pgm2FreeVramBacking(&g_pgm2_bg_vram);
    pgm2FreeVramBacking(&g_pgm2_snd_vram);
#endif
    pgm2_cache_fh_close(g_pgm2_bg_cache_file);
    pgm2_cache_fh_close(g_pgm2_mask_cache_file);
    pgm2_cache_fh_close(g_pgm2_col_cache_file);
    pgm2_cache_fh_close(g_pgm2_snd_cache_file);
    if (g_pgm2_arm_bak_path[0]) { remove(g_pgm2_arm_bak_path); g_pgm2_arm_bak_path[0] = '\0'; }
}
#endif

bool pgm2TryLoadSprCaches(
    INT32 bgIdx0,   INT32 bgIdx1,   INT32 bgLen,
    INT32 maskIdx0, INT32 maskIdx1, INT32 maskLen,
    INT32 colIdx0,  INT32 colIdx1,  INT32 colLen,
    bool maskSwapEndian32Only)
{
#if PS3_PGM2_FILE_CACHE
    g_pgm2_bg_misses = g_pgm2_bg_errors = 0;
    g_pgm2_mask_misses = g_pgm2_mask_errors = 0;
    g_pgm2_col_misses = g_pgm2_col_errors = 0;
    g_pgm2_vram_misses = g_pgm2_hdd_misses = 0;

    bool ok = pgm2BuildAndOpenRegionCache("col", "PGM2ColPageCache",
        colIdx0, colIdx1, (UINT32)colLen, maskSwapEndian32Only ? 0 : 2,
        &g_pgm2_col_cache_file, &Pgm2ColPageCache, Pgm2ColPageTag, Pgm2ColSetLru,
        PGM2_PS3_COL_CACHE_PAGES, &nPgm2ColFileCacheActive, &g_pgm2_col_cache_len);
    if (ok) ok = pgm2BuildAndOpenRegionCache("mask", "PGM2MaskPageCache",
        maskIdx0, maskIdx1, (UINT32)maskLen, maskSwapEndian32Only ? 3 : 1,
        &g_pgm2_mask_cache_file, &Pgm2MaskPageCache, Pgm2MaskPageTag, Pgm2MaskSetLru,
        PGM2_PS3_MASK_CACHE_PAGES, &nPgm2MaskFileCacheActive, &g_pgm2_mask_cache_len);
    if (ok) ok = pgm2BuildAndOpenRegionCache("bg", "PGM2BgPageCache",
        bgIdx0, bgIdx1, (UINT32)bgLen, 0,
        &g_pgm2_bg_cache_file, &Pgm2BgPageCache, Pgm2BgPageTag, Pgm2BgSetLru,
        PGM2_PS3_BG_CACHE_PAGES, &nPgm2BgFileCacheActive, &g_pgm2_bg_cache_len);
    if (!ok) {
        pgm2Ps3SprCacheExit();
        return false;
    }
#if defined(__PSL1GHT__)
    /* Load COL (6bpp packed + tail-trimmed), MASK (tail-trimmed), and BG (7bpp packed + tail-trimmed)
     * into RSX VRAM; close HDD file descriptors once resident to guarantee 0 HDD seeks. */
    if (pgm2TryLoadVramBacking("col", g_pgm2_col_cache_file, g_pgm2_col_cache_len, PGM2_VRAM_PACK_6BPP, &g_pgm2_col_vram)) {
        pgm2_cache_fh_close(g_pgm2_col_cache_file);
    }
    if (pgm2TryLoadVramBacking("mask", g_pgm2_mask_cache_file, g_pgm2_mask_cache_len, PGM2_VRAM_PACK_RAW, &g_pgm2_mask_vram)) {
        pgm2_cache_fh_close(g_pgm2_mask_cache_file);
    }
    if (pgm2TryLoadVramBacking("bg", g_pgm2_bg_cache_file, g_pgm2_bg_cache_len, PGM2_VRAM_PACK_7BPP, &g_pgm2_bg_vram)) {
        pgm2_cache_fh_close(g_pgm2_bg_cache_file);
    }
#endif
    Pgm2SprROM = NULL;
    bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 caches active: bg=%dMB(vram=%d) mask=%dMB(vram=%d) col=%dMB(vram=%d) (cache RAM=%uMB, 4-way PLRU)\n"),
        bgLen >> 20, g_pgm2_bg_vram.vram ? 1 : 0,
        maskLen >> 20, g_pgm2_mask_vram.vram ? 1 : 0,
        colLen >> 20, g_pgm2_col_vram.vram ? 1 : 0,
        (unsigned)(((PGM2_PS3_BG_CACHE_PAGES + PGM2_PS3_MASK_CACHE_PAGES + PGM2_PS3_COL_CACHE_PAGES) * PGM2_PS3_PAGE_SIZE) >> 20));
    // Pre-warm caches with KOV3 Stage 1 page access list only for kov3*
    const char *warm_drv = BurnDrvGetTextA(DRV_NAME);
    if (warm_drv && strncmp(warm_drv, "kov3", 4) == 0) {
        pgm2WarmupCache(g_pgm2_bg_cache_file,   &g_pgm2_bg_vram,   Pgm2BgPageCache,   Pgm2BgPageTag,   Pgm2BgSetLru,
            PGM2_PS3_BG_CACHE_PAGES,   g_pgm2_bg_cache_len,   s_warm_bg,   sizeof(s_warm_bg)/sizeof(s_warm_bg[0]));
        pgm2WarmupCache(g_pgm2_mask_cache_file, &g_pgm2_mask_vram, Pgm2MaskPageCache, Pgm2MaskPageTag, Pgm2MaskSetLru,
            PGM2_PS3_MASK_CACHE_PAGES, g_pgm2_mask_cache_len, s_warm_mask, sizeof(s_warm_mask)/sizeof(s_warm_mask[0]));
        pgm2WarmupCache(g_pgm2_col_cache_file,  &g_pgm2_col_vram,  Pgm2ColPageCache,  Pgm2ColPageTag,  Pgm2ColSetLru,
            PGM2_PS3_COL_CACHE_PAGES,  g_pgm2_col_cache_len,  s_warm_col,  sizeof(s_warm_col)/sizeof(s_warm_col[0]));
        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 spr cache pre-warmed: bg=%d mask=%d col=%d pages\n"),
            (int)(sizeof(s_warm_bg)/sizeof(s_warm_bg[0])),
            (int)(sizeof(s_warm_mask)/sizeof(s_warm_mask[0])),
            (int)(sizeof(s_warm_col)/sizeof(s_warm_col[0])));
    }
    g_pgm2_vram_dma_xfers = 0;
    g_pgm2_vram_cpu_xfers = 0;
    g_pgm2_vram_tail_hits = 0;
    return true;
#else
    (void)bgIdx0; (void)bgIdx1; (void)bgLen;
    (void)maskIdx0; (void)maskIdx1; (void)maskLen;
    (void)colIdx0; (void)colIdx1; (void)colLen;
    (void)maskSwapEndian32Only;
    return false;
#endif
}

bool pgm2TryLoadSprCachesMultiCol(
    INT32 bgIdx0,   INT32 bgIdx1,   INT32 bgLen,
    INT32 maskIdx0, INT32 maskIdx1, INT32 maskLen,
    INT32 col0Idx0, INT32 col0Idx1, INT32 col0Len,
    INT32 col2Idx0, INT32 col2Idx1, INT32 col2Off, INT32 col2Len,
    INT32 colTotalLen,
    bool maskSwapEndian32Only)
{
#if PS3_PGM2_FILE_CACHE
    g_pgm2_bg_misses = g_pgm2_bg_errors = 0;
    g_pgm2_mask_misses = g_pgm2_mask_errors = 0;
    g_pgm2_col_misses = g_pgm2_col_errors = 0;
    g_pgm2_vram_misses = g_pgm2_hdd_misses = 0;

    bool ok = pgm2BuildAndOpenMultiSegCache("col", "PGM2ColPageCache",
        col0Idx0, col0Idx1, (UINT32)col0Len,
        col2Idx0, col2Idx1, (UINT32)col2Off, (UINT32)col2Len,
        (UINT32)colTotalLen, maskSwapEndian32Only ? 0 : 2,
        &g_pgm2_col_cache_file, &Pgm2ColPageCache, Pgm2ColPageTag, Pgm2ColSetLru,
        PGM2_PS3_COL_CACHE_PAGES, &nPgm2ColFileCacheActive, &g_pgm2_col_cache_len);
    if (ok) ok = pgm2BuildAndOpenRegionCache("mask", "PGM2MaskPageCache",
        maskIdx0, maskIdx1, (UINT32)maskLen, maskSwapEndian32Only ? 3 : 1,
        &g_pgm2_mask_cache_file, &Pgm2MaskPageCache, Pgm2MaskPageTag, Pgm2MaskSetLru,
        PGM2_PS3_MASK_CACHE_PAGES, &nPgm2MaskFileCacheActive, &g_pgm2_mask_cache_len);
    if (ok) ok = pgm2BuildAndOpenRegionCache("bg", "PGM2BgPageCache",
        bgIdx0, bgIdx1, (UINT32)bgLen, 0,
        &g_pgm2_bg_cache_file, &Pgm2BgPageCache, Pgm2BgPageTag, Pgm2BgSetLru,
        PGM2_PS3_BG_CACHE_PAGES, &nPgm2BgFileCacheActive, &g_pgm2_bg_cache_len);
    if (!ok) {
        pgm2Ps3SprCacheExit();
        return false;
    }
#if defined(__PSL1GHT__)
    if (pgm2TryLoadVramBacking("col", g_pgm2_col_cache_file, g_pgm2_col_cache_len, PGM2_VRAM_PACK_6BPP, &g_pgm2_col_vram)) {
        pgm2_cache_fh_close(g_pgm2_col_cache_file);
    }
    if (pgm2TryLoadVramBacking("mask", g_pgm2_mask_cache_file, g_pgm2_mask_cache_len, PGM2_VRAM_PACK_RAW, &g_pgm2_mask_vram)) {
        pgm2_cache_fh_close(g_pgm2_mask_cache_file);
    }
    if (pgm2TryLoadVramBacking("bg", g_pgm2_bg_cache_file, g_pgm2_bg_cache_len, PGM2_VRAM_PACK_7BPP, &g_pgm2_bg_vram)) {
        pgm2_cache_fh_close(g_pgm2_bg_cache_file);
    }
#endif
    Pgm2SprROM = NULL;
    bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 multi-col caches active: bg=%dMB(vram=%d) mask=%dMB(vram=%d) col=%dMB(vram=%d)\n"),
        bgLen >> 20, g_pgm2_bg_vram.vram ? 1 : 0,
        maskLen >> 20, g_pgm2_mask_vram.vram ? 1 : 0,
        colTotalLen >> 20, g_pgm2_col_vram.vram ? 1 : 0);
    g_pgm2_vram_dma_xfers = 0;
    g_pgm2_vram_cpu_xfers = 0;
    g_pgm2_vram_tail_hits = 0;
    return true;
#else
    (void)bgIdx0; (void)bgIdx1; (void)bgLen;
    (void)maskIdx0; (void)maskIdx1; (void)maskLen;
    (void)col0Idx0; (void)col0Idx1; (void)col0Len;
    (void)col2Idx0; (void)col2Idx1; (void)col2Off; (void)col2Len;
    (void)colTotalLen; (void)maskSwapEndian32Only;
    return false;
#endif
}

bool pgm2TryLoadSndCache(INT32 sndIdx, INT32 sndLen, bool rawNoSwap, INT32 sndIdx1)
{
#if PS3_PGM2_FILE_CACHE
    g_pgm2_snd_misses = g_pgm2_snd_errors = 0;
    g_pgm2_snd_bg_hits = g_pgm2_snd_bg_keepalives = 0;
    bool ok = false;
    if (sndIdx1 >= 0) {
        UINT32 halfLen = (UINT32)sndLen >> 1;
        ok = pgm2BuildAndOpenMultiSegCache("snd", "PGM2SndPageCache",
            sndIdx, -1, halfLen,
            sndIdx1, -1, halfLen, (UINT32)sndLen - halfLen,
            (UINT32)sndLen, rawNoSwap ? 0 : 4,
            &g_pgm2_snd_cache_file, &Pgm2SndPageCache, Pgm2SndPageTag, Pgm2SndSetLru,
            PGM2_PS3_SND_CACHE_PAGES, &nPgm2SndFileCacheActive, &g_pgm2_snd_cache_len);
    } else {
        ok = pgm2BuildAndOpenRegionCache("snd", "PGM2SndPageCache",
            sndIdx, -1, (UINT32)sndLen, rawNoSwap ? 0 : 4,
            &g_pgm2_snd_cache_file, &Pgm2SndPageCache, Pgm2SndPageTag, Pgm2SndSetLru,
            PGM2_PS3_SND_CACHE_PAGES, &nPgm2SndFileCacheActive, &g_pgm2_snd_cache_len);
    }
    if (ok) {
#if defined(__PSL1GHT__)
        if (pgm2TryLoadVramBacking("snd", g_pgm2_snd_cache_file, g_pgm2_snd_cache_len, PGM2_VRAM_PACK_RAW, &g_pgm2_snd_vram, false)) {
            if (!g_pgm2_snd_vram.partial_prefix)
                pgm2_cache_fh_close(g_pgm2_snd_cache_file);
        } else if (pgm2_cache_fh_valid(g_pgm2_snd_cache_file)) {
            /* SND stays HDD-backed (e.g. kof98umh 128 MiB):
             * 1) Pin the 64 KiB YMZ774 phrase/sequence header table in XDR so register writes
             *    never stall ARM9 on HDD reads.
             * 2) For >64 MiB SND caches, pin the trailing 16 MiB SFX/voice hot-zone in XDR
             *    (when >=28 MiB XDR is free) so combat sound effects/voices have 0 HDD seeks.
             * 3) Start the background PPU prefetch (+448 KiB) & anti-head-park thread. */
            const UINT32 hdrLen = (g_pgm2_snd_cache_len < 65536u) ? g_pgm2_snd_cache_len : 65536u;
            if (hdrLen > 0) {
                UINT8 *hb = (UINT8 *)memalign(128, hdrLen);
                if (hb) {
                    if (pgm2_cache_fh_read_at(g_pgm2_snd_cache_file, 0, hb, hdrLen) == hdrLen) {
                        Pgm2SndHdrBuf = hb;
                        Pgm2SndHdrLen = hdrLen;
                    } else {
                        free(hb);
                    }
                }
            }
            const UINT32 tailWant = 16u * 1024u * 1024u;
            if (g_pgm2_snd_cache_len > 64u * 1024u * 1024u && pgm2_psl1ght_avail_kib() >= 28u * 1024u) {
                UINT8 *tb = (UINT8 *)memalign(128, tailWant);
                if (tb) {
                    const UINT32 tailStart = g_pgm2_snd_cache_len - tailWant;
                    char progMsg[96];
                    bool tok = pgm2_cache_fh_seek(g_pgm2_snd_cache_file, (uint64_t)tailStart);
                    UINT32 done = 0;
                    const UINT32 stepSz = 1024u * 1024u;
                    snprintf(progMsg, sizeof(progMsg), "Loading snd SFX to RAM (0/%u MB)...", (unsigned)(tailWant >> 20));
                    pgm2_progress_report(progMsg, 0);
                    while (tok && done < tailWant) {
                        UINT32 want = tailWant - done;
                        if (want > stepSz) want = stepSz;
                        if (pgm2_cache_fh_read_seq(g_pgm2_snd_cache_file, tb + done, want) != want) {
                            tok = false;
                            break;
                        }
                        done += want;
                        snprintf(progMsg, sizeof(progMsg), "Loading snd SFX to RAM (%u/%u MB)...",
                            (unsigned)(done >> 20), (unsigned)(tailWant >> 20));
                        pgm2_progress_report(progMsg, (int)((done * 100ULL) / tailWant));
                    }
                    if (tok) {
                        Pgm2SndTailBuf   = tb;
                        Pgm2SndTailStart = tailStart;
                        Pgm2SndTailLen   = tailWant;
                        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 SND tail hot-zone pinned: [0x%08X..0x%08X] (16 MiB XDR, avail=%u KiB)\n"),
                            tailStart, g_pgm2_snd_cache_len, pgm2_psl1ght_avail_kib());
                    } else {
                        free(tb);
                    }
                }
            }
            char sndCachePath[256];
            const char *dir = pgm2CacheDir();
            const char *drv = BurnDrvGetTextA(DRV_NAME);
            const char *drvTag = (drv && drv[0]) ? drv : "game";
            snprintf(sndCachePath, sizeof(sndCachePath), "%s/fbneo-pgm2-%s-snd.cache", dir, drvTag);
            pgm2_snd_bg_init(sndCachePath, g_pgm2_snd_cache_len,
                Pgm2SndTailBuf ? Pgm2SndTailStart : g_pgm2_snd_cache_len);
        }
#endif
        Pgm2SndROM = NULL;
        bprintf(PRINT_IMPORTANT, _T("[FBNeo] PS3 PGM2 snd cache active: snd=%dMB(vram=%d) (cache RAM=%uMB, 4-way PLRU)\n"),
            sndLen >> 20, g_pgm2_snd_vram.vram ? 1 : 0,
            (unsigned)((PGM2_PS3_SND_CACHE_PAGES * PGM2_PS3_PAGE_SIZE) >> 20));
        // Pre-warm snd cache with KOV3 Stage 1 page list only for kov3*
        const char *warm_drv = BurnDrvGetTextA(DRV_NAME);
        if (warm_drv && strncmp(warm_drv, "kov3", 4) == 0) {
            pgm2WarmupCache(g_pgm2_snd_cache_file, &g_pgm2_snd_vram, Pgm2SndPageCache, Pgm2SndPageTag, Pgm2SndSetLru,
                PGM2_PS3_SND_CACHE_PAGES, g_pgm2_snd_cache_len, s_warm_snd, sizeof(s_warm_snd)/sizeof(s_warm_snd[0]));
        }
    }
    return ok;
#else
    (void)sndIdx; (void)sndLen; (void)rawNoSwap; (void)sndIdx1;
    return false;
#endif
}

// Per-game refresh rate (default 59.08 Hz; kof98umh uses 59.19 Hz per MAME pgm2_lores)
static double Pgm2RefreshRate = 59.08;

// Callbacks (set by game-specific driver)
void (*pPgm2InitCallback)()                          = NULL;
void (*pPgm2ResetCallback)()                         = NULL;
INT32 (*pPgm2ScanCallback)(INT32 nAction, INT32 *)   = NULL;

void pgm2SetStorageRomIndices(INT32 cardRomIndex, INT32 sramRomIndex)
{
    Pgm2CardRomIndex = cardRomIndex;
    Pgm2SramRomIndex = sramRomIndex;
}

void pgm2SetArmRomIndex(INT32 armRomIndex)
{
    Pgm2ArmRomIndex = armRomIndex;
}

void pgm2SetCardRomIndex(INT32 slot, INT32 index)
{
    if (slot >= 0 && slot < 4) Pgm2PerSlotCardIndex[slot] = index;
}

void pgm2SetMaxCardSlots(INT32 count)
{
    Pgm2MaxCardSlots = count;
}

INT32 pgm2GetCardRomTemplate(UINT8* buffer, INT32 maxSize)
{
    if (Pgm2CardRomIndex < 0 || !buffer || maxSize < PGM2_CARD_SIZE) return 0;
    struct BurnRomInfo ri;
    memset(&ri, 0, sizeof(ri));
    if (BurnDrvGetRomInfo(&ri, Pgm2CardRomIndex) != 0 || ri.nLen <= 0) return 0;
    memset(buffer, 0xFF, maxSize);
    BurnLoadRom(buffer, Pgm2CardRomIndex, 1);
    // Ensure security area defaults for short ROMs
    if ((INT32)ri.nLen <= PGM2_CARD_DATA_SIZE) {
        buffer[PGM2_CARD_DATA_SIZE + 4] = 0x07;  // sec[0] = 3 auth attempts
    }
    return PGM2_CARD_SIZE;
}

void pgm2SetSpeedhack(UINT32 id, UINT32 addr, UINT32 pc1, UINT32 pc2, UINT32 pc3, UINT32 pc4)
{
    Pgm2SpeedHackAddr[id] = addr & ~3;
    Pgm2SpeedHackPC[id][0] = pc1;
    Pgm2SpeedHackPC[id][1] = pc2;
    Pgm2SpeedHackPC[id][2] = pc3;
    Pgm2SpeedHackPC[id][3] = pc4;
}

void pgm2SetRegionHack(UINT32 address)
{
    Pgm2RegionHackAddress = address;
}

void pgm2EnableKov3Module(const UINT8 *key, const UINT8 *sum, UINT32 addrXor, UINT16 dataXor)
{
    Pgm2HasKov3Module = 1;
    Pgm2ModuleKey = key;
    Pgm2ModuleSum = sum;
    Pgm2ModuleAddrXor = addrXor;
    Pgm2ModuleDataXor = dataXor;
}

void pgm2DisableKov3Module()
{
    Pgm2HasKov3Module = 0;
    Pgm2ModuleKey = NULL;
    Pgm2ModuleSum = NULL;
    Pgm2ModuleAddrXor = 0;
    Pgm2ModuleDataXor = 0;
}

void pgm2SetRamRomBoard(INT32 ramSize)
{
    Pgm2RomBoardRAMSize = ramSize;
    // ROM starts at word offset ramSize/2 within the combined program space.
    // MAME: decrypter_rom(mainrom, mainrom_bytes, romboard_ram.bytes())
    Pgm2DecryptWordOffset = ramSize / 2;
}

void pgm2SetRefreshRate(double hz)
{
    Pgm2RefreshRate = hz;
}

static UINT32 pgm2RtcRead()
{
    // MAME exposes the IGS036 RTTC as elapsed machine time in seconds.
    return (UINT32)(Pgm2RtcFrameCounter / Pgm2RefreshRate);
}

// ---------------------------------------------------------------------------
// KOV3 module (FPGA serial + special ROM read/write)
// ---------------------------------------------------------------------------
static void pgm2DecryptKov3Module(UINT32 addrXor, UINT16 dataXor)
{
    if (!Pgm2ArmROM || Pgm2ArmROMLen <= 0) return;
    UINT16 *rom = (UINT16*)Pgm2ArmROM;
    INT32 nWords = Pgm2ArmROMLen / 2;

    // MAME algorithm: address scramble + unconditional data XOR
    // i ^ addrXor is an involution, so decrypt in-place with 0 extra allocation
    // (avoids a 16 MiB temporary BurnMalloc that overflows PS3 user memory).
    const UINT16 dx = BURN_ENDIAN_SWAP_INT16(dataXor);
    for (INT32 i = 0; i < nWords; i++) {
        INT32 j = i ^ (INT32)addrXor;
        if (i < j) {
            UINT16 a = rom[i] ^ dx;
            UINT16 b = rom[j] ^ dx;
            rom[i] = b;
            rom[j] = a;
        } else if (i == j) {
            rom[i] ^= dx;
        }
    }

	Pgm2HasDecryptedKov3Module = 1;
	Pgm2HasDecryptedKov3Module_Cached = 1;
	Pgm2ArmRomModified = 1;
    PGM2_LOG(PGM2_LOG_MODULE, "kov3 module decrypted addrXor=%06X dataXor=%04X", addrXor, dataXor);
}

static void pgm2ModuleDataW(INT32 state)
{
    Pgm2ModuleInLatch = state ? 1 : 0;
}

static void pgm2ModuleClkW(INT32 state)
{
    if (Pgm2ModulePrevState != state && !state) {
        if (Pgm2ModuleClkCnt < 80) {
            INT32 offs = Pgm2ModuleClkCnt / 8;
            INT32 bit = (Pgm2ModuleClkCnt & 7) ^ 7;
            Pgm2ModuleRcvBuf[offs] &= ~(1 << bit);
            Pgm2ModuleRcvBuf[offs] |= (UINT8)(Pgm2ModuleInLatch << bit);
            Pgm2ModuleClkCnt++;
            if (Pgm2ModuleClkCnt >= 80 && Pgm2ModuleKey) {
                switch (Pgm2ModuleRcvBuf[0]) {
                case 0x0d: // init/status check
                    Pgm2ModuleSendBuf[0] = Pgm2ModuleSendBuf[1] = Pgm2ModuleSendBuf[2] = Pgm2ModuleSendBuf[3] = 0xa3;
                    Pgm2ModuleSendBuf[4] = Pgm2ModuleSendBuf[5] = Pgm2ModuleSendBuf[6] = Pgm2ModuleSendBuf[7] = 0x6d;
                    PGM2_LOG(PGM2_LOG_MODULE, "FPGA command 0x0d (init) -> A3A3A3A36D6D6D6D");
                    break;
                case 0x25: // get key
                    for (INT32 i = 0; i < 8; i++)
                        Pgm2ModuleSendBuf[i] = Pgm2ModuleKey[i ^ 3] ^ Pgm2ModuleRcvBuf[i + 1];
                    PGM2_LOG(PGM2_LOG_MODULE, "FPGA command 0x25 (get key) -> %02X %02X %02X %02X %02X %02X %02X %02X",
                        Pgm2ModuleSendBuf[0], Pgm2ModuleSendBuf[1], Pgm2ModuleSendBuf[2], Pgm2ModuleSendBuf[3],
                        Pgm2ModuleSendBuf[4], Pgm2ModuleSendBuf[5], Pgm2ModuleSendBuf[6], Pgm2ModuleSendBuf[7]);
                    break;
                default:
                    PGM2_LOG(PGM2_LOG_MODULE, "unknown FPGA command %02X", Pgm2ModuleRcvBuf[0]);
                    break;
                }
                Pgm2ModuleSendBuf[8] = 0;
                for (INT32 i = 0; i < 8; i++)
                    Pgm2ModuleSendBuf[8] += Pgm2ModuleSendBuf[i];
            }
        } else {
            INT32 offs = (Pgm2ModuleClkCnt - 80) / 8;
            INT32 bit = (Pgm2ModuleClkCnt & 7) ^ 7;
            Pgm2ModuleOutLatch = (Pgm2ModuleSendBuf[offs] >> bit) & 1;
            Pgm2ModuleClkCnt++;
            if (Pgm2ModuleClkCnt >= 152)
                Pgm2ModuleClkCnt = 0;
        }
    }
    Pgm2ModulePrevState = state;
}

static UINT16 pgm2ModuleRomR(UINT32 offset)
{
    if (Pgm2ModuleSumRead && offset > 0 && offset < 5) {
        if (offset == 4) Pgm2ModuleSumRead = 0;
        UINT32 offs = ((offset - 1) * 2) ^ 2;
        return (UINT16)((Pgm2ModuleSum[offs] ^ Pgm2ModuleKey[offs]) |
                        ((Pgm2ModuleSum[offs + 1] ^ Pgm2ModuleKey[offs + 1]) << 8));
    }
    if (!Pgm2ArmROM) return 0;
    return BURN_ENDIAN_SWAP_INT16(((UINT16*)Pgm2ArmROM)[offset]);
}

static void pgm2ModuleRomW(UINT32 offset, UINT16 data)
{
    if (!Pgm2ModuleKey) return;
    UINT16 dec_val = (UINT16)(((Pgm2ModuleKey[0] | (Pgm2ModuleKey[1] << 8) | (Pgm2ModuleKey[2] << 16)) >> 6) & 0xffff);
    if (data == dec_val) {
        pgm2DecryptKov3Module(Pgm2ModuleAddrXor, Pgm2ModuleDataXor);
    } else {
        switch (data) {
        case 0x00c2:
            Pgm2ModuleSumRead = 1;
            break;
        case 0x0084:
            break;
        default:
            break;
        }
    }
}

static inline bool pgm2CardPresent(UINT8 slot)
{
    return (slot & 3) < PGM2_NUM_CARD_SLOTS && Pgm2Cards[slot & 3] != NULL && Pgm2CardInserted[slot & 3];
}

static inline UINT8 pgm2CardReadData(UINT8 slot, UINT32 offset)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= PGM2_CARD_DATA_SIZE) return 0xff;
    return Pgm2Cards[s][offset];
}

static inline void pgm2CardWriteData(UINT8 slot, UINT32 offset, UINT8 data)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= PGM2_CARD_DATA_SIZE) return;
    if (!Pgm2CardAuthenticated[s]) return;
    if (offset < 0x20) {
        UINT8 protByte = Pgm2Cards[s][PGM2_CARD_DATA_SIZE + (offset >> 3)];
        if (!(protByte & (1 << (offset & 7)))) return;
    }
    Pgm2Cards[s][offset] = data;
}

static inline UINT8 pgm2CardReadProt(UINT8 slot, UINT32 offset)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= 4) return 0xff;
    return Pgm2Cards[s][PGM2_CARD_DATA_SIZE + offset];
}

static inline void pgm2CardWriteProt(UINT8 slot, UINT32 offset, UINT8 data)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= 4) return;
    if (!Pgm2CardAuthenticated[s]) return;
    Pgm2Cards[s][PGM2_CARD_DATA_SIZE + offset] &= data;
}

static inline UINT8 pgm2CardReadSec(UINT8 slot, UINT32 offset)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= 4) return 0xff;
    if (!Pgm2CardAuthenticated[s]) return 0xff;
    return Pgm2Cards[s][PGM2_CARD_DATA_SIZE + 4 + offset];
}

static inline void pgm2CardWriteSec(UINT8 slot, UINT32 offset, UINT8 data)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s] || offset >= 4) return;
    if (!Pgm2CardAuthenticated[s]) return;
    Pgm2Cards[s][PGM2_CARD_DATA_SIZE + 4 + offset] = data;
}

static void pgm2CardAuth(UINT8 slot, UINT8 p1, UINT8 p2, UINT8 p3)
{
    UINT8 s = slot & 3;
    if (!Pgm2Cards[s]) return;
    UINT8 *sec = Pgm2Cards[s] + PGM2_CARD_DATA_SIZE + 4;
    if (sec[0] & 7) {
        if (sec[1] == p1 && sec[2] == p2 && sec[3] == p3) {
            Pgm2CardAuthenticated[s] = true;
            sec[0] = 7;
        } else {
            Pgm2CardAuthenticated[s] = false;
            sec[0] >>= 1;
        }
    }
}

static void pgm2DoDecrypt(const char* source)
{
    if (Pgm2HasDecrypted) return;  // prevent double decryption (MAME: m_has_decrypted)

    // Log full 256-byte encryption key for debugging
    PGM2_LOG(PGM2_LOG_SYS, "decrypt trigger %s romLen=0x%X fileLen=0x%X", source, Pgm2ArmROMLen, Pgm2ArmROMFileLen);
    for (int row = 0; row < 256; row += 16) {
        PGM2_LOG(PGM2_LOG_SYS, "  key[%02X]: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
            row,
            Pgm2EncryptTable[row+0],  Pgm2EncryptTable[row+1],  Pgm2EncryptTable[row+2],  Pgm2EncryptTable[row+3],
            Pgm2EncryptTable[row+4],  Pgm2EncryptTable[row+5],  Pgm2EncryptTable[row+6],  Pgm2EncryptTable[row+7],
            Pgm2EncryptTable[row+8],  Pgm2EncryptTable[row+9],  Pgm2EncryptTable[row+10], Pgm2EncryptTable[row+11],
            Pgm2EncryptTable[row+12], Pgm2EncryptTable[row+13], Pgm2EncryptTable[row+14], Pgm2EncryptTable[row+15]);
    }

    // MAME encryption_do_w: decrypt ROM (and ROM-board RAM if present).
    // For RAM/ROM board (ddpdojt), the MCU copies encrypted data from ROM
    // (0x10200000) to RAM (0x10000000) before triggering decrypt, so both
    // buffers need decrypting.  MAME decrypts RAM at offset 0 and ROM at
    // offset = ramSize/2 (word index within the combined program space).
    if (Pgm2RomBoardRAM && Pgm2RomBoardRAMSize > 0) {
        PGM2_LOG(PGM2_LOG_SYS, "decrypting RAM board %d bytes (0x%X) offset=0", Pgm2RomBoardRAMSize, Pgm2RomBoardRAMSize);
        pgm2_igs036_decrypt(Pgm2RomBoardRAM, Pgm2RomBoardRAMSize, Pgm2EncryptTable, 0);
    }
    if (Pgm2ArmROM && Pgm2ArmROMLen > 0) {
        // Decrypt only the actual ROM file size, matching MAME's m_mainrom.bytes()
        INT32 decryptLen = (Pgm2ArmROMFileLen > 0) ? Pgm2ArmROMFileLen : Pgm2ArmROMLen;
        PGM2_LOG(PGM2_LOG_SYS, "decrypting ROM %d bytes (0x%X) offset=%d", decryptLen, decryptLen, Pgm2DecryptWordOffset);
        pgm2_igs036_decrypt(Pgm2ArmROM, decryptLen, Pgm2EncryptTable, Pgm2DecryptWordOffset);
    }

    Pgm2PostDecryptFrameCount = 0;
    Pgm2VideoRegLogCount = 0;
    Pgm2SharedLogCount = 0;
    Pgm2McuReadLogCount = 0;
    Pgm2CardLogCount = 0;

    // Boot ROM verification bypass — dynamic pattern scanner.
    //
    // The internal boot ROM has a sequence: BL<verify>, BL<init>, B<continue>
    // at game-specific addresses. The verify function loops forever without
    // full CP15 MPU emulation. We scan the ROM for this BL,BL,B pattern
    // and NOP only the first BL (verify), keeping BL<init> (AIC setup) and
    // B<continue> (mode/stack setup, jump to external ROM) intact.
    //
    // orleg2 example: 0x3C44=BL(verify), 0x3C48=BL(init), 0x3C4C=B(continue)
    // kov2nl etc.: different addresses (0x3C44 area is zeros in their ROMs)
    if (0 && Pgm2IntROM && Pgm2IntROMLen >= 0x100) {
        INT32 patchAddr = -1;
        // Scan the ROM for pattern: BL(xxx), BL(xxx), B(xxx) — three consecutive words
        // BL encoding: 0xEB______ (condition AL=0xE, opcode=101, L=1)
        // B  encoding: 0xEA______ (condition AL=0xE, opcode=101, L=0)
        for (INT32 off = 0x20; off < Pgm2IntROMLen - 12; off += 4) {
            UINT32 w0 = *(UINT32*)(Pgm2IntROM + off);
            UINT32 w1 = *(UINT32*)(Pgm2IntROM + off + 4);
            UINT32 w2 = *(UINT32*)(Pgm2IntROM + off + 8);
            if ((w0 & 0xFF000000) == 0xEB000000 &&  // BL (verify)
                (w1 & 0xFF000000) == 0xEB000000 &&  // BL (init)
                (w2 & 0xFF000000) == 0xEA000000) {  // B  (continue)
                patchAddr = off;
                break;
            }
        }
        {
            if (patchAddr >= 0) {
                Pgm2IntRomOriginal3C44 = *(UINT32*)(Pgm2IntROM + patchAddr);
                *(UINT32*)(Pgm2IntROM + patchAddr) = 0xE1A00000; // NOP verify BL
                PGM2_LOG(PGM2_LOG_BOOT, "Patched verify BL at 0x%04X (was %08X) -> NOP", patchAddr, Pgm2IntRomOriginal3C44);
                PGM2_LOG(PGM2_LOG_BOOT, "  init BL at 0x%04X: %08X", patchAddr + 4, *(UINT32*)(Pgm2IntROM + patchAddr + 4));
                PGM2_LOG(PGM2_LOG_BOOT, "  cont B  at 0x%04X: %08X", patchAddr + 8, *(UINT32*)(Pgm2IntROM + patchAddr + 8));
            } else {
                PGM2_LOG(PGM2_LOG_BOOT, "No BL,BL,B pattern found in internal ROM — no verify patch applied");
            }
            // Dump exception vectors
            PGM2_LOG(PGM2_LOG_BOOT, "Exception vectors:");
            for (int i = 0; i < 0x20; i += 4) {
                UINT32 instr = *(UINT32*)(Pgm2IntROM + i);
                PGM2_LOG(PGM2_LOG_BOOT, "  0x%04X: %08X", i, instr);
            }
            // Dump code around 0xE0-0xFF (potential reset/abort handler)
            PGM2_LOG(PGM2_LOG_BOOT, "IntROM 0xE0-0xFF:");
            for (int i = 0xE0; i < 0x100 && i < Pgm2IntROMLen; i += 4) {
                UINT32 instr = *(UINT32*)(Pgm2IntROM + i);
                PGM2_LOG(PGM2_LOG_BOOT, "  0x%04X: %08X", i, instr);
            }
        }
    }

	Pgm2HasDecrypted = 1;
	Pgm2HasDecrypted_Cached = 1;
	Pgm2ArmRomModified = 1;
}

// ---------------------------------------------------------------------------
// Decrypted ROM detection heuristic
// ---------------------------------------------------------------------------
static INT32 pgm2IsArmBranch(UINT32 opcode)
{
	if (((opcode >> 28) & 0xf) != 0xe) return 0;
	if (((opcode >> 25) & 0x7) != 0x5) return 0;
	return 1;
}

static INT32 pgm2ArmBranchTarget(UINT32 opcode, INT32 pcOffset)
{
	INT32 offset = (INT32)(opcode & 0x00ffffff);
	if (offset & 0x00800000) offset |= ~0x00ffffff;
	return (offset + 2 + pcOffset) * 4;
}

// Check if a 32-bit ARM opcode is permitted by PGM2 crypto hardware
static INT32 pgm2IsArmInstructionValid(UINT32 opcode)
{
	// Extract 4-bit condition code (bits 28–31)
	UINT32 cond = (opcode >> 28) & 0xf;
	if (cond == 0xf) {
		// Special unconditional instruction group (cond=0xF)
		// Only allowed if top nibble of bits 24–27 equals 0xF
		if (((opcode >> 24) & 0xf) == 0xf)
			return 1;
		return 0;
	}

	// Get ARM instruction group identifier (bits 25–27)
	UINT32 opcode27_25 = (opcode >> 25) & 0x7;
    if (opcode27_25 == 0x0) {
		// Data processing / immediate instruction class
		UINT32 opcode24_21 = (opcode >> 21) & 0xf;
		// Block undefined/reserved opcodes 0x6 and 0x7 in this group
		if (opcode24_21 == 0x6 || opcode24_21 == 0x7)
			return 0;
		return 1;
    }

	// All other ARM instruction groups (0x1 ~ 0x6) are fully permitted
	if (opcode27_25 == 0x1) return 1;
	if (opcode27_25 == 0x2) return 1;
	if (opcode27_25 == 0x3) return 1;
	if (opcode27_25 == 0x4) return 1;
	if (opcode27_25 == 0x5) return 1;
	if (opcode27_25 == 0x6) return 1;

	// Fallback: any remaining opcode group is allowed
	return 1;
}

static INT32 pgm2IsRomDecrypted()
{
	UINT8 *checkRom      = NULL;
	INT32 checkRomLen    = 0;
	const TCHAR *romName = _T("ARM ROM");

	if (Pgm2RomBoardRAM && Pgm2RomBoardRAMSize > 0x100) {
		checkRom    = Pgm2RomBoardRAM;
		checkRomLen = Pgm2RomBoardRAMSize;
		romName     = _T("Board ROM");
	} else if (Pgm2ArmROM && Pgm2ArmROMLen > 0x100) {
		checkRom    = Pgm2ArmROM;
		checkRomLen = (Pgm2ArmROMFileLen > 0 && Pgm2ArmROMFileLen < Pgm2ArmROMLen) ? Pgm2ArmROMFileLen : Pgm2ArmROMLen;
		romName     = _T("ARM ROM");
	} else {
		return 0;
	}

	if (checkRomLen > 0x1000) checkRomLen = 0x1000;

	UINT32 firstInstr = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(checkRom + 0));
    
	if ((firstInstr & 0xffff0000) == 0xe92d0000) {
		return 1;
	}
    
	if ((firstInstr & 0xfffffff0) == 0xe59ff010 || (firstInstr & 0xfffffff0) == 0xe51ff010) {
		return 1;
    }

	return 0;
}

// ---------------------------------------------------------------------------
// Boot ROM patching for decrypted ROMs
//
// Finds the "BL<verify>, BL<init>, B<continue>" sequence in the internal
// boot ROM and NOPs out the verify BL. The verify function checks ROM
// integrity and would hang/fail on pre-decrypted ROMs. The init BL (AIC
// setup) and continue B (jump to external ROM) are preserved.
//
// This is the same pattern scanner already present in pgm2DoDecrypt()
// (currently under if(0)), enabled here only for decrypted ROM detection.
// ---------------------------------------------------------------------------
static void pgm2PatchBootRomForDecrypted()
{
	if (!Pgm2IntROM || Pgm2IntROMLen < 0x100) {
 //		bprintf(0, _T("PGM2: boot ROM patch: fail - no IntROM or too small\n"));
		return;
    }

	// Scan and patch all BL,BL,B verify patterns in boot ROM
	INT32 patchedCount = 0;
	for (INT32 off = 0x20; off < Pgm2IntROMLen - 12; off += 4) {
		UINT32 w0 = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2IntROM + off + 0));
		UINT32 w1 = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2IntROM + off + 4));
		UINT32 w2 = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2IntROM + off + 8));
		if ((w0 & 0xff000000) == 0xeb000000 &&
			(w1 & 0xff000000) == 0xeb000000 &&
			(w2 & 0xff000000) == 0xea000000) {
			bprintf(0, _T("PGM2: boot ROM verify pattern #%d at 0x%04X: %08X %08X %08X\n"),
				patchedCount + 1, off, w0, w1, w2);
			UINT32 original = w0;
			*(UINT32*)(Pgm2IntROM + off) = BURN_ENDIAN_SWAP_INT32(0xe1a00000);		// MOV R0, R0 (NOP)
			bprintf(0, _T("PGM2: boot ROM patch: patched verify BL at 0x%04X (was %08X) -> NOP\n"),
				off, original);
			patchedCount++;
		}
	}

	if (patchedCount > 0) {
		bprintf(0, _T("PGM2: boot ROM patch: SUCCESS - patched %d verify BL(s)\n"),
				patchedCount);
		Pgm2IntRomNeedRestore = 1;
	} else {
		bprintf(0, _T("PGM2: boot ROM patch: FAILED - no BL,BL,B verify pattern found in boot ROM\n"));
	}
}

// ---------------------------------------------------------------------------
// Video RAM layout (sub-regions within Pgm2VidRAM 0x130000 bytes total)
// Offsets are relative to Pgm2VidRAM base pointer.
// ---------------------------------------------------------------------------
// 0x00000 - 0x01FFF  Sprite OAM    (0x30000000 - 0x30001FFF, 8KB matches MAME)
// 0x20000 - 0x21FFF  BG videoram  (0x30020000 - 0x30021FFF, 8KB matches MAME)
// 0x40000 - 0x45FFF  FG videoram (0x30040000 - 0x30045FFF)
// 0x60000 - 0x63FFF  Sprite palette 32-bit xRGB888 (0x30060000)
// 0x80000 - 0x81FFF  BG palette   (0x30080000)
// 0xA0000 - 0xA07FF  TX palette   (0x300A0000)
// 0xC0000 - 0xC01FF  Sprite zoom table (0x300C0000)
// 0xE0000 - 0xE03FF  Line RAM     (0x300E0000)
// 0x100000- 0x1000FF Shared RAM   (0x30100000)
// 0x120000- 0x12003F Video regs   (0x30120000)
#define PGM2_VIDRAM_SIZE   0x130000

// Handy sub-pointers (set after allocation)
UINT8  *Pgm2SpOAM      = NULL;  // sprite OAM at vidram+0x00000
UINT8  *Pgm2BgVRAM     = NULL;  // BG  vidram+0x20000
UINT8  *Pgm2FgVRAM     = NULL;  // FG  vidram+0x40000
UINT32 *Pgm2SpPal      = NULL;  // sprite palette vidram+0x60000
UINT32 *Pgm2BgPal      = NULL;  // bg palette     vidram+0x80000
UINT32 *Pgm2TxPal      = NULL;  // tx palette     vidram+0xA0000
UINT32 *Pgm2SpZoom     = NULL;  // sprite zoom    vidram+0xC0000
UINT8  *Pgm2LineRAM    = NULL;  // line scroll    vidram+0xE0000
UINT8  *Pgm2SharedRAM2 = NULL;  // MCU shared     vidram+0x100000
UINT32 *Pgm2VideoRegs  = NULL;  // video regs     vidram+0x120000
// bgscroll  = VideoRegs[0] (0x30120000)
// fgscroll  = VideoRegs[2] (0x30120008)
// vidmode   = VideoRegs[3] (0x3012000C)

// Minimal MCU HLE state (mapped at 0x03600000-0x036bffff).
static UINT32 Pgm2McuRegs[8] = { 0 };
static UINT32 Pgm2McuResult0 = 0;
static UINT32 Pgm2McuResult1 = 0;
static UINT8  Pgm2McuLastCmd = 0;
static UINT8  Pgm2ShareBank  = 0;
static UINT8  Pgm2McuIrq3    = 0;
static INT32  Pgm2McuDoneCountdown = 0;

// ---------------------------------------------------------------------------
// ARM AIC (Advanced Interrupt Controller) — AT91 compatible
// Aligned with MAME's atmel_arm_aic device implementation.
// Mapped at 0xFFFFF000-0xFFFFF14B (31-bit: 0x7FFFF000-0x7FFFF14B)
// ---------------------------------------------------------------------------
static UINT32 Pgm2AicSmr[32]   = {0};   // Source Mode Registers   (0x00-0x7C)
static UINT32 Pgm2AicSvr[32]   = {0};   // Source Vector Registers (0x80-0xFC)
static UINT32 Pgm2AicPending   = 0;     // Pending interrupt bitmask
static UINT32 Pgm2AicEnabled   = 0;     // Enabled interrupt bitmask
static UINT32 Pgm2AicSpuIvr    = 0;     // Spurious Interrupt Vector
static UINT32 Pgm2AicFastIrqs  = 1;     // Fast-forcing (FIQ) bitmask (source 0 default)
static UINT32 Pgm2AicDebug     = 0;     // Debug Control Register
static INT32  Pgm2AicStatus    = 0;     // AIC_ISR: source number of current IRQ
static UINT32 Pgm2AicCoreStatus = 0;    // AIC_CISR: bit1=nIRQ, bit0=nFIQ
static INT32  Pgm2AicLevelStack[9] = {-1,0,0,0,0,0,0,0,0}; // Priority nesting stack (sentinel=-1, matches MAME)
static INT32  Pgm2AicLvlIdx    = 0;     // Current stack index

static inline void pgm2AicSetLines()
{
    Arm9SetIRQLine(ARM7_IRQ_LINE, (Pgm2AicCoreStatus & ~Pgm2AicDebug & 2) ? CPU_IRQSTATUS_ACK : CPU_IRQSTATUS_NONE);
}

// Get current interrupt priority level from stack
static inline INT32 pgm2AicGetLevel()
{
    return Pgm2AicLevelStack[Pgm2AicLvlIdx];
}

// Push a new priority level onto the stack
static inline void pgm2AicPushLevel(INT32 level)
{
    if (Pgm2AicLvlIdx < 8) {
        Pgm2AicLvlIdx++;
        Pgm2AicLevelStack[Pgm2AicLvlIdx] = level;
    }
}

// Pop the top priority level from the stack
static inline void pgm2AicPopLevel()
{
    if (Pgm2AicLvlIdx > 0)
        Pgm2AicLvlIdx--;
}

// Count leading zeros (for finding highest-numbered set bit)
static inline INT32 pgm2Clz32(UINT32 x)
{
    if (x == 0) return 32;
    INT32 n = 0;
    if ((x & 0xFFFF0000) == 0) { n += 16; x <<= 16; }
    if ((x & 0xFF000000) == 0) { n +=  8; x <<=  8; }
    if ((x & 0xF0000000) == 0) { n +=  4; x <<=  4; }
    if ((x & 0xC0000000) == 0) { n +=  2; x <<=  2; }
    if ((x & 0x80000000) == 0) { n +=  1; }
    return n;
}

// Re-evaluate whether the CPU IRQ/FIQ lines should be asserted.
// Matches MAME's arm_aic_device::check_irqs() / set_lines().
static void pgm2AicCheckIrqs()
{
    Pgm2AicCoreStatus = 0;

    // Normal IRQ: only assert if there's a pending interrupt with priority
    // strictly greater than the current nesting level (matches MAME).
    UINT32 mask = Pgm2AicPending & Pgm2AicEnabled & ~Pgm2AicFastIrqs;
    if (mask) {
        INT32 pri = pgm2AicGetLevel();
        UINT32 tmp = mask;
        while (tmp) {
            INT32 idx = 31 - pgm2Clz32(tmp);
            if ((INT32)(Pgm2AicSmr[idx] & 7) > pri) {
                Pgm2AicCoreStatus |= 2;
                break;
            }
            tmp ^= (1u << idx);
        }
    }

    // FIQ check (not used by PGM2, but kept for completeness)
    if (Pgm2AicPending & Pgm2AicEnabled & Pgm2AicFastIrqs)
        Pgm2AicCoreStatus |= 1;

    pgm2AicSetLines();
}

static void pgm2AicSetIrq(int source, int state)
{
    if (source < 0 || source > 31) return;

    // Debug: trace all IRQ3 transitions (MCU interrupt)
    if (source == 3) {
        static INT32 irq3TraceCount = 0;
        if (irq3TraceCount < 200) {
            UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
            PGM2_LOG(PGM2_LOG_SYS, "IRQ3 %s pending=%08X enabled=%08X coreStatus=%X pc=%08X mcuStatus=%08X countdown=%d",
                state ? "ASSERT" : "CLEAR", Pgm2AicPending, Pgm2AicEnabled, Pgm2AicCoreStatus, pc,
                Pgm2McuRegs[3], Pgm2McuDoneCountdown);
            irq3TraceCount++;
        }
    }

    if (state) {
        Pgm2AicPending |= (1u << source);
    } else {
        // Level-triggered sources: clear pending on CLEAR_LINE
        // (MAME: only clears if SMR bit 6 set, i.e. level-sensitive)
        if (Pgm2AicSmr[source] & 0x40)
            Pgm2AicPending &= ~(1u << source);
    }
    pgm2AicCheckIrqs();
}

static UINT32 pgm2AicRead(UINT32 offset)
{
    if (offset < 0x80) return Pgm2AicSmr[offset / 4];
    if (offset < 0x100) return Pgm2AicSvr[(offset - 0x80) / 4];

    switch (offset) {
        case 0x100: // AIC_IVR — Interrupt Vector Register (has side effects!)
        {
            UINT32 mask = Pgm2AicPending & Pgm2AicEnabled & ~Pgm2AicFastIrqs;
            UINT32 result = Pgm2AicSpuIvr;
            INT32 midx = -1;
            if (mask) {
                // Find highest-priority pending interrupt (>= current level)
                INT32 pri = pgm2AicGetLevel();
                UINT32 tmp = mask;
                while (tmp) {
                    INT32 idx = 31 - pgm2Clz32(tmp);
                    if ((INT32)(Pgm2AicSmr[idx] & 7) >= pri) {
                        midx = idx;
                        pri = Pgm2AicSmr[idx] & 7;
                    }
                    tmp ^= (1u << idx);
                }
                if (midx > 0) {
                    Pgm2AicStatus = midx;
                    result = Pgm2AicSvr[midx];
                    // Push current priority level (nesting)
                    pgm2AicPushLevel(Pgm2AicSmr[midx] & 7);
                    // Edge-triggered: auto-clear pending on IVR read
                    if (Pgm2AicSmr[midx] & 0x20)
                        Pgm2AicPending ^= (1u << midx);
                }
            }
            // IVR trace
            {
                static INT32 ivrLogCount = 0;
                if (ivrLogCount < 60) {
                    UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                    UINT32 cpsr = Arm9DbgGetCPSR();
                    UINT32 sp = Arm9DbgGetRegister(eR13);
                    UINT32 lr = Arm9DbgGetRegister(eR14);
                    UINT32 spsr = Arm9DbgGetRegister(eSPSR_IRQ);
                    UINT32 sp_irq = Arm9DbgGetRegister(eR13_IRQ);
                    PGM2_LOG(PGM2_LOG_AIC, "IVR read pc=%08X result=%08X midx=%d mask=%08X lvl=%d frame=%d cpsr=%08X sp=%08X lr=%08X sp_irq=%08X spsr_irq=%08X",
                        pc, result, midx, mask, pgm2AicGetLevel(), Pgm2RtcFrameCounter, cpsr, sp, lr, sp_irq, spsr);
                    ivrLogCount++;
                }
            }
            Pgm2AicCoreStatus &= ~2;
            // Match MAME: only update IRQ line here, do NOT re-evaluate (set_lines, not check_irqs)
            pgm2AicSetLines();
            return result;
        }
        case 0x104: // AIC_FVR
        {
            UINT32 fmask = Pgm2AicPending & Pgm2AicEnabled & Pgm2AicFastIrqs;
            return fmask ? Pgm2AicSvr[0] : Pgm2AicSpuIvr;
        }
        case 0x108: return (UINT32)Pgm2AicStatus; // AIC_ISR
        case 0x10C: return Pgm2AicPending;  // AIC_IPR
        case 0x110: return Pgm2AicEnabled;  // AIC_IMR
        case 0x114: return Pgm2AicCoreStatus; // AIC_CISR
        case 0x148: return Pgm2AicFastIrqs; // AIC_FFSR
        default: return 0;
    }
}

static void pgm2AicWrite(UINT32 offset, UINT32 data)
{

    if (offset < 0x80) { Pgm2AicSmr[offset / 4] = data; return; }
    if (offset < 0x100) { Pgm2AicSvr[(offset - 0x80) / 4] = data; return; }

    switch (offset) {
        case 0x120: // AIC_IECR
        {
            UINT32 newBits = data & ~Pgm2AicEnabled;
            Pgm2AicEnabled |= data;
            if (newBits) {
                PGM2_LOG(PGM2_LOG_AIC, "IECR enable new=%08X total=%08X frame=%d", newBits, Pgm2AicEnabled, Pgm2RtcFrameCounter);
            }
            break;
        }
        case 0x124: // AIC_IDCR
        {
            Pgm2AicEnabled &= ~data;
            if (data == 0xFFFFFFFF) {
                UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                UINT32 cpsr = Arm9DbgGetCPSR();
                UINT32 lr = Arm9DbgGetRegister(eR14);
                UINT32 sp = Arm9DbgGetRegister(eR13);
                static INT32 idcrLogCount = 0;
                if (idcrLogCount < 20) {
                    PGM2_LOG(PGM2_LOG_AIC, "IDCR=FFFFFFFF DISABLE ALL pc=%08X cpsr=%08X mode=%02X lr=%08X sp=%08X frame=%d",
                        pc, cpsr, cpsr & 0x1F, lr, sp, Pgm2RtcFrameCounter);
                    idcrLogCount++;
                }
            }
            break;
        }
        case 0x128: // AIC_ICCR
        {
            static INT32 iccrLogCount = 0;
            if (iccrLogCount < 60) {
                UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                PGM2_LOG(PGM2_LOG_AIC, "ICCR data=%08X pc=%08X lvl=%d frame=%d",
                        data, pc, pgm2AicGetLevel(), Pgm2RtcFrameCounter);
                iccrLogCount++;
            }
            Pgm2AicPending &= ~data;
            break;
        }
        case 0x12C: Pgm2AicPending |= data; break;           // AIC_ISCR
        case 0x130: // AIC_EOICR
        {
            static INT32 eoicrLogCount = 0;
            if (eoicrLogCount < 60) {
                UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                PGM2_LOG(PGM2_LOG_AIC, "EOICR pc=%08X lvl=%d->%d frame=%d",
                    pc, pgm2AicGetLevel(), Pgm2AicLvlIdx > 0 ? Pgm2AicLevelStack[Pgm2AicLvlIdx - 1] : -1, Pgm2RtcFrameCounter);
                eoicrLogCount++;
            }
            Pgm2AicStatus = 0;
            pgm2AicPopLevel();
            break;
        }
        case 0x134: Pgm2AicSpuIvr = data; break;             // AIC_SPU
        case 0x138: Pgm2AicDebug = data; break;               // AIC_DCR
        case 0x140: Pgm2AicFastIrqs |= data; break;          // AIC_FFER
        case 0x144: Pgm2AicFastIrqs &= ~data;
                    Pgm2AicFastIrqs |= 1; break;             // AIC_FFDR (source 0 always fast)
    }
    pgm2AicCheckIrqs();
}

static inline UINT8 pgm2SharedReadByte(UINT32 addr)
{
    UINT32 lo = addr - 0x30100000;
    if (lo > 0xff) return 0xff;

    // MAME maps this through umask32(0x00ff00ff): only byte lanes 0/2
    // reach the 8-bit shared RAM handler.  Masked lanes read as zero.
    if (lo & 1) return 0x00;

    UINT32 offs = (lo >> 1) & 0x7f;
    return Pgm2SharedRAM2[offs + ((Pgm2ShareBank & 1) * 0x80)];
}

static inline void pgm2SharedWriteByte(UINT32 addr, UINT8 data)
{
    UINT32 lo = addr - 0x30100000;
    if (lo > 0xff) return;
    if (lo & 1) return;

    UINT32 offs = (lo >> 1) & 0x7f;
    Pgm2SharedRAM2[offs + ((Pgm2ShareBank & 1) * 0x80)] = data;
}

static void pgm2McuCommand(bool isCommand)
{
    if (isCommand) {
        UINT8 cmd = (UINT8)(Pgm2McuRegs[0] & 0xff);
        UINT8 arg1 = (UINT8)((Pgm2McuRegs[0] >> 8) & 0xff);
        UINT8 arg2 = (UINT8)((Pgm2McuRegs[0] >> 16) & 0xff);
        UINT8 arg3 = (UINT8)((Pgm2McuRegs[0] >> 24) & 0xff);
        UINT32 status = 0x00f70000; // accepted

        // MCU diagnostic
        PGM2_LOG(PGM2_LOG_MCU, "CMD cmd=%02X arg=%02X,%02X,%02X reg0=%08X reg1=%08X frame=%d",
            cmd, arg1, arg2, arg3, Pgm2McuRegs[0], Pgm2McuRegs[1], Pgm2RtcFrameCounter);


        PGM2_LOG(PGM2_LOG_SYS, "MCU cmd=%02X reg0=%08X reg1=%08X sharebank=%u", cmd, Pgm2McuRegs[0], Pgm2McuRegs[1], Pgm2ShareBank & 1);

        Pgm2McuLastCmd = cmd;
        // DO NOT set Pgm2McuResult0/1 here — MAME sets them per-command.
        // F6 (get-result) must read results from the PREVIOUS command.

        switch (cmd)
        {
            case 0xf6: // return previously prepared result data
                // MAME: writes FULL result0 to reg[3], result1 to reg[4],
                // clears last_cmd so ACK is a no-op.
                Pgm2McuRegs[3] = Pgm2McuResult0;
                Pgm2McuRegs[4] = Pgm2McuResult1;
                Pgm2McuLastCmd = 0;
                break;

            case 0xe0: // startup/self-test echo
                Pgm2McuResult0 = Pgm2McuRegs[0];
                Pgm2McuResult1 = Pgm2McuRegs[1];
                break;

            case 0xe1: // shared RAM fill helper used by boot code
                // MCU sees the opposite bank while CPU accesses the selected one.
                if (Pgm2SharedRAM2 && arg2 == 2) {
                    memset(Pgm2SharedRAM2 + ((~Pgm2ShareBank & 1) * 0x80), arg3, 0x80);
                }
                Pgm2McuResult0 = cmd;
                Pgm2McuResult1 = 0;
                break;

            case 0xc0: // insert card / check card presence
            case 0xc1: // check ready/busy
                if ((Pgm2Dip[2] & 1) && (0xc0 == cmd)) {  // Cardless mode
                    if (!pgm2CardPresent(arg1 & 3)) {
                        status = 0x00f70000;
                    }
                    Pgm2McuResult0 = cmd;
                    break;
                }
                if (!pgm2CardPresent(arg1)) {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD cmd=%02X slot=%d present=%d"), cmd, arg1 & 3, pgm2CardPresent(arg1) ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc2: // read card data to shared RAM
                for (INT32 i = 0; i < arg3; i++) {
                    if (!pgm2CardPresent(arg1)) {
                        status = 0x00f40000;
                        break;
                    }
                    Pgm2SharedRAM2[i + ((~Pgm2ShareBank & 1) * 0x80)] = pgm2CardReadData(arg1, arg2 + i);
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD read slot=%d offset=%02X len=%d first=%02X"), arg1 & 3, arg2, arg3, arg3 > 0 ? pgm2CardReadData(arg1, arg2) : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc3: // save shared RAM to card data
                for (INT32 i = 0; i < arg3; i++) {
                    if (!pgm2CardPresent(arg1)) {
                        status = 0x00f40000;
                        break;
                    }
                    pgm2CardWriteData(arg1, arg2 + i, Pgm2SharedRAM2[i + ((~Pgm2ShareBank & 1) * 0x80)]);
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD write slot=%d offset=%02X len=%d auth=%d"), arg1 & 3, arg2, arg3, Pgm2CardAuthenticated[arg1 & 3] ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc4: // read security bytes 1..3
                if (pgm2CardPresent(arg1)) {
                    Pgm2McuResult1 = pgm2CardReadSec(arg1, 1) | (pgm2CardReadSec(arg1, 2) << 8) | (pgm2CardReadSec(arg1, 3) << 16);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD read_sec slot=%d result=%06X auth=%d"), arg1 & 3, Pgm2McuResult1 & 0xFFFFFF, Pgm2CardAuthenticated[arg1 & 3] ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc5: // write security byte
                if (pgm2CardPresent(arg1)) {
                    pgm2CardWriteSec(arg1, arg2 & 3, arg3);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD write_sec slot=%d idx=%d val=%02X auth=%d"), arg1 & 3, arg2 & 3, arg3, Pgm2CardAuthenticated[arg1 & 3] ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc6: // write protection byte
                if (pgm2CardPresent(arg1)) {
                    pgm2CardWriteProt(arg1, arg2 & 3, arg3);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD write_prot slot=%d idx=%d val=%02X auth=%d"), arg1 & 3, arg2 & 3, arg3, Pgm2CardAuthenticated[arg1 & 3] ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc7: // read protection bytes
                if (pgm2CardPresent(arg1)) {
                    Pgm2McuResult1 = pgm2CardReadProt(arg1, 0) | (pgm2CardReadProt(arg1, 1) << 8) | (pgm2CardReadProt(arg1, 2) << 16) | (pgm2CardReadProt(arg1, 3) << 24);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD read_prot slot=%d result=%08X"), arg1 & 3, Pgm2McuResult1);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc8: // write one card data byte
                if (pgm2CardPresent(arg1)) {
                    pgm2CardWriteData(arg1, arg2, arg3);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD write_byte slot=%d offset=%02X val=%02X auth=%d"), arg1 & 3, arg2, arg3, Pgm2CardAuthenticated[arg1 & 3] ? 1 : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            case 0xc9: // card authentication (SLE4442 PSC verification)
                if (pgm2CardPresent(arg1)) {
                    pgm2CardAuth(arg1, arg2, arg3, Pgm2McuRegs[1] & 0xff);
                } else {
                    status = 0x00f40000;
                }
                if (Pgm2CardLogCount < 200) {
                    UINT8 s = arg1 & 3;
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD auth slot=%d psc=%02X,%02X,%02X result=%d sec0=%02X"), s, arg2, arg3, Pgm2McuRegs[1] & 0xff,
                        Pgm2CardAuthenticated[s] ? 1 : 0,
                        Pgm2Cards[s] ? Pgm2Cards[s][PGM2_CARD_DATA_SIZE + 4] : 0);
                    Pgm2CardLogCount++;
                }
                Pgm2McuResult0 = cmd;
                break;

            default:
                // Match MAME: unknown commands report error status (0xF4).
                status = 0x00f40000;
                break;
        }

        // Status is exposed in bits [23:16].
        Pgm2McuRegs[3] = (Pgm2McuRegs[3] & 0xff00ffff) | status;

        // MAME defers IRQ3 via a 1ms timer (mcu_timer → mcu_interrupt).
        // We approximate the delay with a scanline countdown; IRQ3 is
        // asserted only when the countdown expires (in pgm2Frame), NOT
        // immediately — the game must have time to finish setting up AIC
        // SVR vectors before the first MCU interrupt fires.
        Pgm2McuDoneCountdown = 16;
        Arm9RunEnd();
    } else {
        // ACK: MAME sets status F2 and starts another short timer (100μs),
        // then clears IRQ3 immediately on the ACK write.
        if (Pgm2McuLastCmd) {
            Pgm2McuRegs[3] = (Pgm2McuRegs[3] & 0xff00ffff) | 0x00f20000;
            Pgm2McuLastCmd = 0;
            // Start a short countdown for phase-2 IRQ (results ready)
            Pgm2McuDoneCountdown = 2;
            Arm9RunEnd();
        }
        Pgm2McuIrq3 = 0;
        pgm2AicSetIrq(3, 0);
        PGM2_LOG(PGM2_LOG_MCU, "MCU ack/done status=%08X result0=%08X result1=%08X", Pgm2McuRegs[3], Pgm2McuResult0, Pgm2McuResult1);
    }
}

static inline UINT32 pgm2McuRead(INT32 reg)
{
    if (Pgm2McuReadLogCount < 24) {
        PGM2_LOG(PGM2_LOG_MCU, "MCU reg%d read=%08X", reg & 7, Pgm2McuRegs[reg & 7]);
        Pgm2McuReadLogCount++;
    }
    return Pgm2McuRegs[reg & 7];
}

static inline void pgm2McuWrite(INT32 reg, UINT32 data)
{
    reg &= 7;
    Pgm2McuRegs[reg] = data;

    if (reg == 2 || reg == 5) {
        PGM2_LOG(PGM2_LOG_MCU, "MCU reg%d write=%08X reg0=%08X reg1=%08X reg3=%08X", reg, data, Pgm2McuRegs[0], Pgm2McuRegs[1], Pgm2McuRegs[3]);
    }

    if (reg == 2 && data) {
        pgm2McuCommand(true);
    }

    if (reg == 5 && data) {
        pgm2McuCommand(false);
        Pgm2McuRegs[5] = 0;
    }
}

static void pgm2SetVidSubPtrs()
{
    Pgm2SpOAM      = Pgm2VidRAM + 0x00000;
    Pgm2BgVRAM     = Pgm2VidRAM + 0x20000;
    Pgm2FgVRAM     = Pgm2VidRAM + 0x40000;
    Pgm2SpPal      = (UINT32*)(Pgm2VidRAM + 0x60000);
    Pgm2BgPal      = (UINT32*)(Pgm2VidRAM + 0x80000);
    Pgm2TxPal      = (UINT32*)(Pgm2VidRAM + 0xA0000);
    Pgm2SpZoom     = (UINT32*)(Pgm2VidRAM + 0xC0000);
    Pgm2LineRAM    = Pgm2VidRAM + 0xE0000;
    Pgm2SharedRAM2 = Pgm2VidRAM + 0x100000;
    Pgm2VideoRegs  = (UINT32*)(Pgm2VidRAM + 0x120000);
}


static void checkSpeedhack(UINT32 addr, UINT32 v)
{
	// Speed hack: detect busy-loop reads and eat remaining cycles
	if ( (Pgm2SpeedHackAddr[0] && (addr & ~3) == Pgm2SpeedHackAddr[0]) ||
		 (Pgm2SpeedHackAddr[1] && (addr & ~3) == Pgm2SpeedHackAddr[1]) )
	{
		UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
		bool pcMatch = false;
		int shId = 0;
		for (UINT32 id = 0; id < 2; id++) {
			for (UINT32 i = 0; i < 4; i++) {
				if (Pgm2SpeedHackPC[id][i] && pc == Pgm2SpeedHackPC[id][i]) {
					pcMatch = true;
					shId = id;
					break;
				}
			}
		}
		if (pcMatch && (addr & 0x7fffc) <= 0x7FFF8) {
			UINT32 next = 0;
			if (shId == 0) {
				next = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2ArmRAM + (addr & 0x7fffc) + 4));
			} else {
				// shId 1, used by ddpdojt (masked to second byte & inverted)
				next = !(BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2ArmRAM + (addr & 0x7fffc))) & 0x00ff0000);
			}

			if ((v == 0 || shId == 1) && next == 0) {
				Arm9BurnUntilInterrupt();
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Memory helpers — match MAME pgm2_map() address ranges
// ---------------------------------------------------------------------------
static inline UINT32 pgm2ReadLongDirect(UINT32 addr)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31

    // External Flash ROM 0x10000000-0x10FFFFFF (pgm2_rom_map)
    if (addr >= 0x10000000 && addr <= 0x10FFFFFF) {
        UINT32 off = addr - 0x10000000;
        UINT32 b0 = (off + 0 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 0] : 0;
        UINT32 b1 = (off + 1 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 1] : 0;
        UINT32 b2 = (off + 2 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 2] : 0;
        UINT32 b3 = (off + 3 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 3] : 0;
        
        return b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
    }

    // Main RAM 0x20000000-0x2007FFFF
    if (addr >= 0x20000000 && addr <= 0x2007FFFF) {
        UINT32 v = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2ArmRAM + (addr - 0x20000000)));
		checkSpeedhack(addr, v);
		return v;
    }

    // Sprite OAM 0x30000000-0x30001FFF (8KB, matches MAME pgm2_map)
    if (addr >= 0x30000000 && addr <= 0x30001FFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2SpOAM + (addr - 0x30000000)));
    }

    // BG videoram 0x30020000-0x30021FFF (8KB, matches MAME pgm2_map)
    if (addr >= 0x30020000 && addr <= 0x30021FFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2BgVRAM + (addr - 0x30020000)));
    }

    // FG videoram 0x30040000-0x30045FFF
    if (addr >= 0x30040000 && addr <= 0x30045FFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2FgVRAM + (addr - 0x30040000)));
    }

    // Sprite palette 0x30060000-0x30063FFF
    if (addr >= 0x30060000 && addr <= 0x30063FFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)((UINT8*)Pgm2SpPal + (addr - 0x30060000)));
    }

    // BG palette 0x30080000-0x30081FFF
    if (addr >= 0x30080000 && addr <= 0x30081FFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)((UINT8*)Pgm2BgPal + (addr - 0x30080000)));
    }

    // TX palette 0x300A0000-0x300A07FF
    if (addr >= 0x300A0000 && addr <= 0x300A07FF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)((UINT8*)Pgm2TxPal + (addr - 0x300A0000)));
    }

    // Sprite zoom 0x300C0000-0x300C01FF
    if (addr >= 0x300C0000 && addr <= 0x300C01FF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)((UINT8*)Pgm2SpZoom + (addr - 0x300C0000)));
    }

    // Line RAM 0x300E0000-0x300E03FF (mirrored)
    if (addr >= 0x300E0000 && addr <= 0x300EFFFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2LineRAM + ((addr - 0x300E0000) & 0x3FF)));
    }

    // Shared RAM 0x30100000-0x301000FF (banked, byte-lane masked)
    if (addr >= 0x30100000 && addr <= 0x301000FF)
    {
        UINT32 val = (UINT32)pgm2SharedReadByte((addr & ~3) + 0)
             | ((UINT32)pgm2SharedReadByte((addr & ~3) + 1) << 8)
             | ((UINT32)pgm2SharedReadByte((addr & ~3) + 2) << 16)
             | ((UINT32)pgm2SharedReadByte((addr & ~3) + 3) << 24);
#if PGM2_LOG_ENABLED
        if (Pgm2SharedLogCount < 24) {
            PGM2_LOG(PGM2_LOG_SYS, "shared read addr=%08X val=%08X bank=%u", addr & ~3, val, Pgm2ShareBank & 1);
            Pgm2SharedLogCount++;
        }
#endif
        return val;
    }

    // Video regs 0x30120000-0x3012003F
    if (addr >= 0x30120000 && addr <= 0x3012003F)
    {
        UINT32 val = BURN_ENDIAN_SWAP_INT32(*(UINT32*)((UINT8*)Pgm2VideoRegs + (addr - 0x30120000)));
#if PGM2_LOG_ENABLED
        if (Pgm2VideoRegLogCount < 24) {
            PGM2_LOG(PGM2_LOG_SYS, "vreg read addr=%08X off=%02X val=%08X", addr, addr - 0x30120000, val);
            Pgm2VideoRegLogCount++;
        }
#endif
        return val;
    }

    // YMZ774 0x40000000-0x40000003
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        UINT8 b0 = ymz774_read(0);
        UINT8 b1 = ymz774_read(1);
        UINT8 b2 = ymz774_read(2);
        UINT8 b3 = ymz774_read(3);
        return b0 | ((UINT32)b1 << 8) | ((UINT32)b2 << 16) | ((UINT32)b3 << 24);
    }

    // unk_startup_r 0x4000000C (MAME: pgm2_state::unk_startup_r)
    if (addr >= 0x4000000C && addr <= 0x4000000F) {
        return 0x00000180;
    }

    // INPUTS0 0x03900000
    if (addr >= 0x03900000 && addr <= 0x03900003) {
        // 4 players, each 8 bits, packed in 32-bit register (active low)
        return ~((UINT32)Pgm2Input[0] | ((UINT32)Pgm2Input[1] << 8) |
                 ((UINT32)Pgm2Input[2] << 16) | ((UINT32)Pgm2Input[3] << 24));
    }

    // INPUTS1 0x03A00000 (starts, coins, service)
    if (addr >= 0x03A00000 && addr <= 0x03A00003) {
        return ~((UINT32)Pgm2Input[4] | ((UINT32)Pgm2Input[5] << 8) |
                 ((UINT32)Pgm2Input[6] << 16) | ((UINT32)Pgm2Input[7] << 24));
    }

    // SRAM (battery) 0x02000000-0x0200FFFF
    if (addr >= 0x02000000 && addr <= 0x0200FFFF) {
        return BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2ExtRAM + (addr - 0x02000000)));
    }

    // MPU MCU registers: 128KB per register, reg = byte_offset >> 17
    // MAME: (word_offset >> 15) & 7, equivalent to (byte_offset >> 17) & 7
    if (addr >= 0x03600000 && addr <= 0x036BFFFF)
    {
        return pgm2McuRead((addr - 0x03600000) >> 17);
    }

    // Real Time Timer. MAME returns machine().time().seconds().
    // Advance this from emulated frame time so timeout loops can progress.
    if (addr == 0x7FFFFD28)
    {
        return pgm2RtcRead();
    }

    // IGS036 internal peripherals (high addresses, bit 31 masked by ARM9 to 0x7Fxxxxxx)
    // Encryption table reads 0xFFFFFC00-0xFFFFFCFF => 0x7FFFFC00-0x7FFFFCFF
    if (addr >= 0x7FFFFC00 && addr <= 0x7FFFFCFF) {
        UINT32 off = addr - 0x7FFFFC00;
        return (UINT32)Pgm2EncryptTable[(off + 0) & 0xFF]
             | ((UINT32)Pgm2EncryptTable[(off + 1) & 0xFF] << 8)
             | ((UINT32)Pgm2EncryptTable[(off + 2) & 0xFF] << 16)
             | ((UINT32)Pgm2EncryptTable[(off + 3) & 0xFF] << 24);
    }
    // unk_startup_r at 0xfffffa0c is observed by the ARM core as 0x7ffffa0c.
    if (addr == 0x7FFFFA0C) {
        return 0x00000180;
    }

    // AIC and other internal peripheral ranges
    if (addr >= 0x7FFFFA00 && addr <= 0x7FFFFA0B) {
        return 0;
    }
    if (addr >= 0x7FFFF000 && addr <= 0x7FFFF14B)
    {
        return pgm2AicRead(addr - 0x7FFFF000);
    }
    // PIO read (kov3 module GPIO)
    if (addr == 0x7FFFF43C && Pgm2HasKov3Module) {
#if PGM2_LOG_ENABLED
        static INT32 pioRdLogCount = 0;
        if (pioRdLogCount < 50) {
            UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
            PGM2_LOG(PGM2_LOG_PIO, "READ PDSR addr=%08X pc=%08X frame=%d outLatch=%d",
                addr, pc, Pgm2RtcFrameCounter, Pgm2ModuleOutLatch);
            pioRdLogCount++;
        }
#endif
        return (UINT32)(Pgm2ModuleOutLatch ? (1 << 8) : 0);
    }
    if (addr >= 0x7FFFF000 && addr <= 0x7FFFFFFF)
    {
        return 0;
    }

    // Log unmapped reads in the video/peripheral range during boot
#if PGM2_LOG_ENABLED
    if (Pgm2HasDecrypted && addr >= 0x30000000 && addr <= 0x30FFFFFF) {
        static INT32 unmapLogCount = 0;
        if (unmapLogCount < 50) {
            UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
            PGM2_LOG(PGM2_LOG_SYS, "UNMAPPED READ addr=%08X pc=%08X", addr, pc);
            unmapLogCount++;
        }
    }
#endif

    return 0x00000000;
}

static UINT8 pgm2ReadByte(UINT32 addr)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31

    // YMZ774 0x40000000-0x40000003 (byte access)
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        return ymz774_read(addr & 3);
    }

    // KOV3 module ROM read intercept (first 16 bytes)
    if (Pgm2HasKov3Module && addr >= 0x10000000 && addr <= 0x1000000F) {
        UINT32 halfOff = (addr - 0x10000000) >> 1;
        UINT16 w = pgm2ModuleRomR(halfOff);
        return (addr & 1) ? (UINT8)(w >> 8) : (UINT8)(w & 0xFF);
    }
    if (addr >= 0x10000000 && addr <= 0x10FFFFFF) {
        UINT32 off = addr - 0x10000000;
        UINT8 v = (off < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off] : 0;
        return v;
    }

    UINT32 word = pgm2ReadLongDirect(addr & ~3);
    return (word >> ((addr & 3) * 8)) & 0xFF;
}

static UINT16 pgm2ReadWord(UINT32 addr)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31

    // YMZ774 0x40000000-0x40000003 (word access)
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        UINT32 off = addr & 3;
        return ymz774_read(off) | ((UINT16)ymz774_read(off + 1) << 8);
    }

    // KOV3 module ROM read intercept (first 16 bytes)
    if (Pgm2HasKov3Module && addr >= 0x10000000 && addr <= 0x1000000F) {
        UINT32 offset = (addr - 0x10000000) >> 1;
        return pgm2ModuleRomR(offset);
    }

    if (addr >= 0x10000000 && addr <= 0x10FFFFFF) {
        UINT32 off = addr - 0x10000000;
        UINT32 b0 = (off + 0 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 0] : 0;
        UINT32 b1 = (off + 1 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 1] : 0;
        return (UINT16)(b0 | (b1 << 8));
    }

    UINT32 word = pgm2ReadLongDirect(addr & ~3);
    return (word >> ((addr & 2) * 8)) & 0xFFFF;
}

static UINT32 pgm2ReadLong(UINT32 addr)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31
    // KOV3 module ROM read intercept (first 16 bytes, 32-bit composed from two 16-bit reads)
    if (Pgm2HasKov3Module && addr >= 0x10000000 && addr <= 0x1000000F) {
        UINT32 halfOff = (addr - 0x10000000) >> 1;
        UINT16 lo = pgm2ModuleRomR(halfOff);
        UINT16 hi = pgm2ModuleRomR(halfOff + 1);
        return (UINT32)lo | ((UINT32)hi << 16);
    }
    if (addr >= 0x10000000 && addr <= 0x10FFFFFF) {
        UINT32 off = addr - 0x10000000;
        UINT32 b0 = (off + 0 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 0] : 0;
        UINT32 b1 = (off + 1 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 1] : 0;
        UINT32 b2 = (off + 2 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 2] : 0;
        UINT32 b3 = (off + 3 < (UINT32)Pgm2ArmROMLen) ? Pgm2ArmROM[off + 3] : 0;
        return b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
    }

    return pgm2ReadLongDirect(addr);
}

static void pgm2WriteLongDirect(UINT32 addr, UINT32 data)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31
    UINT32 d = BURN_ENDIAN_SWAP_INT32(data);

    // KOV3 module ROM write intercept (split 32-bit into two 16-bit writes)
    if (Pgm2HasKov3Module && addr >= 0x10000000 && addr <= 0x107FFFFF) {
        {
            static INT32 modRomWrLogCount = 0;
            if (modRomWrLogCount < 20) {
                UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                PGM2_LOG(PGM2_LOG_MODULE, "ROM_WRITE addr=%08X data=%08X pc=%08X frame=%d",
                    addr, data, pc, Pgm2RtcFrameCounter);
                modRomWrLogCount++;
            }
        }
        UINT32 halfOff = (addr - 0x10000000) >> 1;
        pgm2ModuleRomW(halfOff, (UINT16)(data & 0xFFFF));
        pgm2ModuleRomW(halfOff + 1, (UINT16)((data >> 16) & 0xFFFF));
        return;
    }

    // Main RAM
    if (addr >= 0x20000000 && addr <= 0x2007FFFF) {
        *(UINT32*)(Pgm2ArmRAM + (addr - 0x20000000)) = d;
        return;
    }
    // Sprite OAM
    if (addr >= 0x30000000 && addr <= 0x30001FFF) {
        *(UINT32*)(Pgm2SpOAM + (addr - 0x30000000)) = d;
        return;
    }
    // BG videoram (8KB, matches MAME pgm2_map)
    if (addr >= 0x30020000 && addr <= 0x30021FFF) {
        *(UINT32*)(Pgm2BgVRAM + (addr - 0x30020000)) = d;
        return;
    }
    // FG videoram
    if (addr >= 0x30040000 && addr <= 0x30045FFF) {
        *(UINT32*)(Pgm2FgVRAM + (addr - 0x30040000)) = d;
        return;
    }
    // Sprite palette
    if (addr >= 0x30060000 && addr <= 0x30063FFF) {
        *(UINT32*)((UINT8*)Pgm2SpPal + (addr - 0x30060000)) = d;
        return;
    }
    // BG palette
    if (addr >= 0x30080000 && addr <= 0x30081FFF) {
        *(UINT32*)((UINT8*)Pgm2BgPal + (addr - 0x30080000)) = d;
        return;
    }
    // TX palette
    if (addr >= 0x300A0000 && addr <= 0x300A07FF) {
        *(UINT32*)((UINT8*)Pgm2TxPal + (addr - 0x300A0000)) = d;
        return;
    }
    // Sprite zoom table
    if (addr >= 0x300C0000 && addr <= 0x300C01FF) {
        *(UINT32*)((UINT8*)Pgm2SpZoom + (addr - 0x300C0000)) = d;
        return;
    }
    // Line RAM
    if (addr >= 0x300E0000 && addr <= 0x300EFFFF) {
        *(UINT32*)(Pgm2LineRAM + ((addr - 0x300E0000) & 0x3FF)) = d;
        return;
    }
    // Shared RAM (banked, byte-lane masked)
    if (addr >= 0x30100000 && addr <= 0x301000FF) {
        if (Pgm2SharedLogCount < 24) {
            PGM2_LOG(PGM2_LOG_SYS, "shared write addr=%08X data=%08X bank=%u", addr & ~3, data, Pgm2ShareBank & 1);
            Pgm2SharedLogCount++;
        }
        pgm2SharedWriteByte(addr + 0, (UINT8)(data >> 0));
        pgm2SharedWriteByte(addr + 1, (UINT8)(data >> 8));
        pgm2SharedWriteByte(addr + 2, (UINT8)(data >> 16));
        pgm2SharedWriteByte(addr + 3, (UINT8)(data >> 24));
        return;
    }
    // Video regs
    if (addr >= 0x30120000 && addr <= 0x3012003F) {
        if (Pgm2VideoRegLogCount < 48) {
            PGM2_LOG(PGM2_LOG_SYS, "vreg write addr=%08X off=%02X data=%08X", addr, addr - 0x30120000, data);
            Pgm2VideoRegLogCount++;
        }

        // 0x30120018 = vbl ack
        if ((addr & ~3) == 0x30120018) {
            pgm2AicSetIrq(12, 0);
        }

        // 0x30120032 = shared RAM bank select
        if ((addr & ~3) == 0x30120030) {
            // Can arrive from 8/16/32-bit paths; keep whichever half carries bit0.
            if (data & 0xffff0000) Pgm2ShareBank = (UINT8)((data >> 16) & 1);
            else                   Pgm2ShareBank = (UINT8)(data & 1);
        }

        *(UINT32*)((UINT8*)Pgm2VideoRegs + (addr - 0x30120000)) = d;
        return;
    }
    // YMZ774
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        ymz770_write(0, (UINT8)(data));
        ymz770_write(1, (UINT8)(data >> 8));
        ymz770_write(2, (UINT8)(data >> 16));
        ymz770_write(3, (UINT8)(data >> 24));
        return;
    }
    // SRAM
    if (addr >= 0x02000000 && addr <= 0x0200FFFF) {
        *(UINT32*)(Pgm2ExtRAM + (addr - 0x02000000)) = d;
        return;
    }
    // MPU MCU registers: 128KB per register, reg = byte_offset >> 17
    if (addr >= 0x03600000 && addr <= 0x036BFFFF)
    {
        pgm2McuWrite((addr - 0x03600000) >> 17, data);
        return;
    }
    // Encryption table writes 0xFFFFFC00-0xFFFFFCFF => 0x7FFFFC00-0x7FFFFCFF
    if (addr >= 0x7FFFFC00 && addr <= 0x7FFFFCFF) {
        UINT32 off = addr - 0x7FFFFC00;
        // Store 4 bytes little-endian (ARM9 byte order)
        Pgm2EncryptTable[(off + 0) & 0xFF] = (UINT8)(data);
        Pgm2EncryptTable[(off + 1) & 0xFF] = (UINT8)(data >> 8);
        Pgm2EncryptTable[(off + 2) & 0xFF] = (UINT8)(data >> 16);
        Pgm2EncryptTable[(off + 3) & 0xFF] = (UINT8)(data >> 24);
        if (Pgm2EncWriteCount < 16) {
            PGM2_LOG(PGM2_LOG_SYS, "enc write32 off=%02X data=%08X", off, data);
        }
        Pgm2EncWriteCount++;
        return;
    }
    // encryption_do_w: write to 0xFFFFFA08 => 0x7FFFFA08 triggers ROM decryption
    if (addr >= 0x7FFFFA00 && addr <= 0x7FFFFA0F) {
        if (addr == 0x7FFFFA08 && Pgm2ArmROM && Pgm2ArmROMLen > 0) {
            pgm2DoDecrypt("32-bit");
        }
        return;
    }
    // AIC registers
    if (addr >= 0x7FFFF000 && addr <= 0x7FFFF14B) {
        {
            static INT32 aicWriteLogCount = 0;
            if (aicWriteLogCount < 500) {
                UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
                PGM2_LOG(PGM2_LOG_AIC, "WRITE32 addr=%08X off=%03X data=%08X pc=%08X frame=%d",
                    addr, addr - 0x7FFFF000, data, pc, Pgm2RtcFrameCounter);
                aicWriteLogCount++;
            }
        }
        pgm2AicWrite(addr - 0x7FFFF000, data);
        return;
    }
    // PIO SODR/CODR (kov3 module GPIO) — also log any PIO-range writes for diag
    if (addr >= 0x7FFFF400 && addr <= 0x7FFFF5FF) {
        static INT32 pioLogCount = 0;
        if (pioLogCount < 100) {
            UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
            PGM2_LOG(PGM2_LOG_PIO, "WRITE addr=%08X data=%08X pc=%08X frame=%d hasModule=%d",
                addr, data, pc, Pgm2RtcFrameCounter, Pgm2HasKov3Module);
            pioLogCount++;
        }
    }
    if (Pgm2HasKov3Module && (addr == 0x7FFFF430 || addr == 0x7FFFF434)) {
        if (addr == 0x7FFFF430) {
            Pgm2PioOutData |= data;
        } else {
            Pgm2PioOutData &= ~data;
        }
        pgm2ModuleDataW((Pgm2PioOutData & 0x100) ? 1 : 0);
        pgm2ModuleClkW((Pgm2PioOutData & 0x200) ? 1 : 0);
        return;
    }
    // All other IGS036 peripherals — silently ignore
    // Log unmapped writes in the video/peripheral range during boot
    if (Pgm2HasDecrypted && addr >= 0x30000000 && addr <= 0x30FFFFFF) {
        static INT32 unmapWrLogCount = 0;
        if (unmapWrLogCount < 50) {
            UINT32 pc = Arm9DbgGetPC() & 0x7fffffff;
            PGM2_LOG(PGM2_LOG_SYS, "UNMAPPED WRITE addr=%08X data=%08X pc=%08X", addr, data, pc);
            unmapWrLogCount++;
        }
    }
}

static void pgm2WriteByte(UINT32 addr, UINT8 data)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31

    // YMZ774 0x40000000-0x40000003 (byte access — avoid RMW corruption)
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        ymz770_write(addr & 3, data);
        return;
    }

    // Encryption table is byte-addressable. Do not route through 32-bit RMW.
    if (addr >= 0x7FFFFC00 && addr <= 0x7FFFFCFF) {
        Pgm2EncryptTable[addr - 0x7FFFFC00] = data;
        if (Pgm2EncWriteCount < 16) {
            PGM2_LOG(PGM2_LOG_SYS, "enc write8 off=%02X data=%02X", addr - 0x7FFFFC00, data);
        }
        Pgm2EncWriteCount++;
        return;
    }

    // Decrypt trigger is edge-sensitive on exact register write.
    if (addr == 0x7FFFFA08) {
        pgm2DoDecrypt("8-bit");
        return;
    }
    if (addr >= 0x7FFFFA00 && addr <= 0x7FFFFA0F) {
        return;
    }

    if (addr >= 0x30100000 && addr <= 0x301000FF) {
        pgm2SharedWriteByte(addr, data);
        return;
    }

    // MCU register windows are 32-bit registers; combine byte writes directly
    // to match MAME's COMBINE_DATA behavior for partial accesses.
    if (addr >= 0x03600000 && addr <= 0x036BFFFF) {
        INT32 reg = (addr - 0x03600000) >> 17;
        UINT32 shift = (addr & 3) * 8;
        UINT32 cur = pgm2McuRead(reg);
        UINT32 val = (cur & ~(0xFFu << shift)) | ((UINT32)data << shift);
        pgm2McuWrite(reg, val);
        return;
    }

    UINT32 aligned = addr & ~3;
    UINT32 shift   = (addr & 3) * 8;
    UINT32 old     = pgm2ReadLongDirect(aligned);
    UINT32 mask    = 0xFF << shift;
    pgm2WriteLongDirect(aligned, (old & ~mask) | ((UINT32)data << shift));
}

static void pgm2WriteWord(UINT32 addr, UINT16 data)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31

    // YMZ774 0x40000000-0x40000003 (word access — avoid RMW corruption)
    if (addr >= 0x40000000 && addr <= 0x40000003) {
        UINT32 off = addr & 3;
        ymz770_write(off, (UINT8)(data));
        ymz770_write(off + 1, (UINT8)(data >> 8));
        return;
    }

    // KOV3 module ROM write intercept
    if (Pgm2HasKov3Module && addr >= 0x10000000 && addr <= 0x107FFFFF) {
        pgm2ModuleRomW((addr - 0x10000000) >> 1, data);
        return;
    }

    // Encryption table is byte-addressable. Preserve 16-bit semantics.
    if (addr >= 0x7FFFFC00 && addr <= 0x7FFFFCFF) {
        UINT32 off = addr - 0x7FFFFC00;
        if (off < 0x100) Pgm2EncryptTable[off] = (UINT8)(data >> 0);
        if (off + 1 < 0x100) Pgm2EncryptTable[off + 1] = (UINT8)(data >> 8);
        if (Pgm2EncWriteCount < 16) {
            PGM2_LOG(PGM2_LOG_SYS, "enc write16 off=%02X data=%04X", off, data);
        }
        Pgm2EncWriteCount++;
        return;
    }

    if (addr == 0x7FFFFA08) {
        pgm2DoDecrypt("16-bit");
        return;
    }
    if (addr >= 0x7FFFFA00 && addr <= 0x7FFFFA0F) {
        return;
    }

    if (addr == 0x30120032) {
        Pgm2ShareBank = (UINT8)(data & 1);
    }

    // MCU register windows are 32-bit registers; combine halfword writes
    // directly to avoid endian conversion artifacts in generic RMW path.
    if (addr >= 0x03600000 && addr <= 0x036BFFFF) {
        INT32 reg = (addr - 0x03600000) >> 17;
        UINT32 shift = (addr & 2) * 8;
        UINT32 cur = pgm2McuRead(reg);
        UINT32 val = (cur & ~(0xFFFFu << shift)) | ((UINT32)data << shift);
        pgm2McuWrite(reg, val);
        return;
    }

    UINT32 aligned = addr & ~3;
    UINT32 shift   = (addr & 2) * 8;
    UINT32 old     = pgm2ReadLongDirect(aligned);
    UINT32 mask    = 0xFFFF << shift;
    pgm2WriteLongDirect(aligned, (old & ~mask) | ((UINT32)data << shift));
}

static void pgm2WriteLong(UINT32 addr, UINT32 data)
{
    addr &= 0x7FFFFFFF; // IGS036 uses 31-bit address bus; mask bit 31
    pgm2WriteLongDirect(addr, data);
}

// ---------------------------------------------------------------------------
// Arm9TotalCycles wrapper for YMZ timing
// ---------------------------------------------------------------------------
static INT32 pgm2CpuCycles()
{
    return Arm9TotalCycles();
}

#if defined(__PSL1GHT__)
static void pgm2_perf_reset();
#endif

// ---------------------------------------------------------------------------
// pgm2Init  -- called by game-specific driver after loading ROMs + callbacks
// ---------------------------------------------------------------------------
INT32 pgm2Init()
{
//	bprintf(0, _T("PGM2: pgm2Init() start, Pgm2RomPreDecrypted=%d\n"), Pgm2RomPreDecrypted);
    BurnSetRefreshRate(Pgm2RefreshRate);
    PGM2_LOG(PGM2_LOG_SYS, "==== PGM2 init ====");
    // Main RAM 0x20000000 - 512 KB
    Pgm2ArmRAM    = (UINT8*)BurnMalloc(0x80000);
    if (Pgm2ArmRAM) memset(Pgm2ArmRAM, 0, 0x80000);

    // Video RAM block (all 0x30xxxxxx sub-regions packed)
    Pgm2VidRAM    = (UINT8*)BurnMalloc(PGM2_VIDRAM_SIZE);
    if (Pgm2VidRAM) memset(Pgm2VidRAM, 0, PGM2_VIDRAM_SIZE);

    // Battery SRAM 0x02000000 - 64 KB
    Pgm2ExtRAM    = (UINT8*)BurnMalloc(0x10000);
    if (Pgm2ExtRAM) memset(Pgm2ExtRAM, 0, 0x10000);

    if (Pgm2CardRomIndex >= 0) {
        if (Pgm2MaxCardSlots <= 0) Pgm2MaxCardSlots = 4; // default: 4 slots
        for (int i = 0; i < PGM2_NUM_CARD_SLOTS; i++) {
            Pgm2Cards[i] = (UINT8*)BurnMalloc(PGM2_CARD_SIZE);
            if (Pgm2Cards[i]) memset(Pgm2Cards[i], 0xff, PGM2_CARD_SIZE);
            Pgm2CardAuthenticated[i] = false;
            Pgm2CardInserted[i] = false;  // cards start not-inserted; user must create/select+insert
        }
    }

    // RAM/ROM board (ddpdojt): writable RAM before ROM
    if (Pgm2RomBoardRAMSize > 0) {
        Pgm2RomBoardRAM = (UINT8*)BurnMalloc(Pgm2RomBoardRAMSize);
        if (Pgm2RomBoardRAM) memset(Pgm2RomBoardRAM, 0, Pgm2RomBoardRAMSize);
    }

    // Legacy pointers no longer used but keep non-NULL for safety
    Pgm2PalRAM    = NULL;   // palette data now inside VidRAM sub-regions
    Pgm2SharedRAM = NULL;   // shared MCU RAM inside VidRAM

    if (!Pgm2ArmRAM || !Pgm2VidRAM || !Pgm2ExtRAM || (Pgm2CardRomIndex >= 0 && !Pgm2Cards[0]))
        return 1;

    // Set up sub-pointers into the VidRAM block
    pgm2SetVidSubPtrs();

    memset(Pgm2McuRegs, 0, sizeof(Pgm2McuRegs));
    Pgm2McuResult0 = 0;
    Pgm2McuResult1 = 0;
    Pgm2McuLastCmd = 0;
    Pgm2ShareBank = 0;
    Pgm2McuIrq3 = 0;
    Pgm2McuDoneCountdown = 0;
    Pgm2EncWriteCount = 0;
    Pgm2VideoRegLogCount = 0;
    Pgm2SharedLogCount = 0;
    Pgm2McuReadLogCount = 0;
    Pgm2CardLogCount = 0;
    Pgm2PostDecryptFrameCount = 0;
    Pgm2RtcFrameCounter = 0;
    Pgm2IntRomOriginal3C44 = 0;
    Pgm2IntRomOriginal27F0 = 0;
    Pgm2IntRomOriginal27FC = 0;
    Pgm2IntRomNeedRestore = 0;

    // AIC state
    memset(Pgm2AicSmr, 0, sizeof(Pgm2AicSmr));
    memset(Pgm2AicSvr, 0, sizeof(Pgm2AicSvr));
    memset(Pgm2AicLevelStack, 0, sizeof(Pgm2AicLevelStack));
    Pgm2AicLevelStack[0] = -1;  // sentinel: any priority > -1
    Pgm2AicLvlIdx = 0;
    Pgm2AicPending = 0;
    Pgm2AicEnabled = 0;
    Pgm2AicSpuIvr = 0;
    Pgm2AicFastIrqs = 1;  // source 0 defaults to FIQ
    Pgm2AicDebug = 0;
    Pgm2AicStatus = 0;
    Pgm2AicCoreStatus = 0;

    // Game-specific ROM load + decrypt callback
//	bprintf(0, _T("PGM2: before pPgm2InitCallback, Pgm2RomPreDecrypted=%d\n"), Pgm2RomPreDecrypted);
#if PS3_PGM2_FILE_CACHE
    pgm2_progress_begin();
#endif
    if (pPgm2InitCallback)
        pPgm2InitCallback();
#if PS3_PGM2_FILE_CACHE
    pgm2_progress_end();
#endif
//	bprintf(0, _T("PGM2: after pPgm2InitCallback, Pgm2RomPreDecrypted=%d\n"), Pgm2RomPreDecrypted);

    // Detect actual ROM file size for correct decrypt length and MAP_ROM range
    Pgm2ArmROMFileLen = Pgm2ArmROMLen;  // default to buffer size
    if (Pgm2ArmROM && Pgm2ArmROMLen > 0) {
        struct BurnRomInfo armri;
        memset(&armri, 0, sizeof(armri));
        if (BurnDrvGetRomInfo(&armri, Pgm2ArmRomIndex) == 0 && armri.nLen > 0) {
            Pgm2ArmROMFileLen = armri.nLen;
            PGM2_LOG(PGM2_LOG_SYS, "arm rom file size=%d (0x%X) buffer=%d (0x%X)", armri.nLen, armri.nLen, Pgm2ArmROMLen, Pgm2ArmROMLen);
            // Fill unloaded tail with 0x00 to match MAME's ROM_REGION default zero-fill.
            // Module XOR operates on the full buffer; fill value matters for correct XOR results.
            if (armri.nLen < Pgm2ArmROMLen) {
                memset(Pgm2ArmROM + armri.nLen, 0x00, Pgm2ArmROMLen - armri.nLen);
            }
        }
    }

    if (Pgm2Cards[0] && Pgm2CardRomIndex >= 0) {
        // Load per-slot card ROMs first
        for (int i = 0; i < PGM2_NUM_CARD_SLOTS; i++) {
            if (Pgm2PerSlotCardIndex[i] >= 0) {
                struct BurnRomInfo ri;
                memset(&ri, 0, sizeof(ri));
                if (BurnDrvGetRomInfo(&ri, Pgm2PerSlotCardIndex[i]) == 0 && ri.nLen == PGM2_CARD_SIZE) {
                    if (BurnLoadRom(Pgm2Cards[i], Pgm2PerSlotCardIndex[i], 1) == 0) {
                        PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: loaded slot %d from rom index=%d len=%d"), i, Pgm2PerSlotCardIndex[i], ri.nLen);
                    }
                }
            }
        }
        // Load slot 0 template (if not already loaded per-slot)
        if (Pgm2PerSlotCardIndex[0] < 0) {
            struct BurnRomInfo ri;
            memset(&ri, 0, sizeof(ri));
            if (BurnDrvGetRomInfo(&ri, Pgm2CardRomIndex) == 0 && ri.nLen == PGM2_CARD_SIZE) {
                if (BurnLoadRom(Pgm2Cards[0], Pgm2CardRomIndex, 1) == 0) {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: loaded default card rom index=%d len=%d"), Pgm2CardRomIndex, ri.nLen);
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: data[0..7]=%02X %02X %02X %02X %02X %02X %02X %02X"),
                        Pgm2Cards[0][0], Pgm2Cards[0][1], Pgm2Cards[0][2], Pgm2Cards[0][3],
                        Pgm2Cards[0][4], Pgm2Cards[0][5], Pgm2Cards[0][6], Pgm2Cards[0][7]);
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: prot=%02X %02X %02X %02X sec=%02X %02X %02X %02X"),
                        Pgm2Cards[0][0x100], Pgm2Cards[0][0x101], Pgm2Cards[0][0x102], Pgm2Cards[0][0x103],
                        Pgm2Cards[0][0x104], Pgm2Cards[0][0x105], Pgm2Cards[0][0x106], Pgm2Cards[0][0x107]);
                } else {
                    PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: default card rom index=%d not present, keeping blank card"), Pgm2CardRomIndex);
                    Pgm2Cards[0][PGM2_CARD_DATA_SIZE + 4] = 0x07;
                }
            } else {
                PGM2_LOG(PGM2_LOG_CARD, _T("CARD init: no default card configured for rom index=%d riLen=%d, keeping blank card"), Pgm2CardRomIndex, ri.nLen);
                Pgm2Cards[0][PGM2_CARD_DATA_SIZE + 4] = 0x07;
            }
        }
        // Copy slot 0 template only to slots that weren't loaded per-slot
        for (int i = 1; i < PGM2_NUM_CARD_SLOTS; i++) {
            if (Pgm2PerSlotCardIndex[i] < 0 && Pgm2Cards[i]) {
                memcpy(Pgm2Cards[i], Pgm2Cards[0], PGM2_CARD_SIZE);
            }
        }
    }

    if (Pgm2ExtRAM && Pgm2SramRomIndex >= 0) {
        struct BurnRomInfo ri;
        memset(&ri, 0, sizeof(ri));
        if (BurnDrvGetRomInfo(&ri, Pgm2SramRomIndex) == 0 && ri.nLen > 0 && ri.nLen <= 0x10000) {
            if (BurnLoadRom(Pgm2ExtRAM, Pgm2SramRomIndex, 1) == 0) {
                PGM2_LOG(PGM2_LOG_SYS, "loaded optional sram rom index=%d len=%d", Pgm2SramRomIndex, ri.nLen);
            } else {
                PGM2_LOG(PGM2_LOG_SYS, "optional sram rom index=%d not present, using zero-filled sram", Pgm2SramRomIndex);
            }
        }
    }

    // KOV3 module XOR is NOT applied at init time.
    // On real hardware, the FPGA starts locked; the boot ROM checks the ORIGINAL
    // ROM data for integrity. The boot ROM then triggers IGS036 decrypt, and
    // later the game code writes dec_val to unlock the module XOR.
    // This matches MAME's machine_reset flow (m_has_decrypted_kov3_module = false).

    // Save encrypted backup of ARM9 ROM for reset (internal boot ROM re-decrypts on each reset)
    Pgm2ArmRomModified = 0;
    if (Pgm2ArmROM && Pgm2ArmROMLen > 0) {
#if PS3_PGM2_FILE_CACHE
        snprintf(g_pgm2_arm_bak_path, sizeof(g_pgm2_arm_bak_path), "%s/fbneo-pgm2-armrom.bak", pgm2CacheDir());
        FILE *bak = fopen(g_pgm2_arm_bak_path, "wb");
        if (bak) {
            if (fwrite(Pgm2ArmROM, 1, (size_t)Pgm2ArmROMLen, bak) == (size_t)Pgm2ArmROMLen) {
                fclose(bak);
                Pgm2ArmROMEncrypted = NULL;
            } else {
                fclose(bak);
                remove(g_pgm2_arm_bak_path);
                g_pgm2_arm_bak_path[0] = '\0';
            }
        }
        if (!g_pgm2_arm_bak_path[0]) {
            Pgm2ArmROMEncrypted = (UINT8*)BurnMalloc(Pgm2ArmROMLen);
            if (Pgm2ArmROMEncrypted) memcpy(Pgm2ArmROMEncrypted, Pgm2ArmROM, Pgm2ArmROMLen);
        }
#else
        Pgm2ArmROMEncrypted = (UINT8*)BurnMalloc(Pgm2ArmROMLen);
        if (Pgm2ArmROMEncrypted)
            memcpy(Pgm2ArmROMEncrypted, Pgm2ArmROM, Pgm2ArmROMLen);
#endif
    }

    Pgm2HasDecrypted = 0;
	Pgm2HasDecrypted_Cached = 0;

	if (Pgm2RomPreDecrypted || pgm2IsRomDecrypted()) {
		Pgm2RomPreDecrypted     = 1;
		Pgm2HasDecrypted        = 1;
		Pgm2HasDecrypted_Cached = 1;
		if (Pgm2HasKov3Module) {
			Pgm2HasDecryptedKov3Module        = 1;
			Pgm2HasDecryptedKov3Module_Cached = 1;
		}
		pgm2PatchBootRomForDecrypted();
	} else {
		Pgm2RomPreDecrypted = 0;
	}

    // Initialize KOV3 module clock counter to 151 (matches MAME machine_reset).
    // This skips the false clock pulse that occurs during GPIO initialization.
    if (Pgm2HasKov3Module) 
	{
        Pgm2ModuleClkCnt = 151;
    }

    // Patch the internal boot ROM delay loop at 0x27F0-0x27FC.
    // The delay function spins R0 down to zero. Some callers enter at 0x27F0,
    // others at 0x27F4 (bypassing the first instruction).
    // Patch both the entry NOP and the BNE branch to guarantee immediate exit.
    if (Pgm2IntROM && Pgm2IntROMLen > 0x2800) {
        UINT32 insn0 = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2IntROM + 0x27F0));
        UINT32 insn3 = BURN_ENDIAN_SWAP_INT32(*(UINT32*)(Pgm2IntROM + 0x27FC));
        if (insn0 == 0xE1A00000) {  // Verify entry is NOP
            Pgm2IntRomOriginal27F0 = insn0;
            *(UINT32*)(Pgm2IntROM + 0x27F0) = BURN_ENDIAN_SWAP_INT32(0xE3A00000);  // MOV R0, #0
            PGM2_LOG(PGM2_LOG_SYS, "patched delay entry at 0x27F0: NOP -> MOV R0, #0");
        }
        if (insn3 == 0x1AFFFFFC) {  // Verify BNE 0x27F4
            Pgm2IntRomOriginal27FC = insn3;
            *(UINT32*)(Pgm2IntROM + 0x27FC) = BURN_ENDIAN_SWAP_INT32(0xE1A00000);  // NOP
            PGM2_LOG(PGM2_LOG_SYS, "patched delay branch at 0x27FC: BNE -> NOP");
        }
    }

    // Init ARM9 CPU
    Arm9Init(0);
    Arm9Open(0);

    // Map internal boot ROM at 0x00000000 (ARM9 reset vector)
    if (Pgm2IntROM && Pgm2IntROMLen > 0) {
        Arm9MapMemory(Pgm2IntROM, 0x00000000, (UINT32)(Pgm2IntROMLen - 1), MAP_ROM);
        // Dump exception vector table for debugging
        if (Pgm2IntROMLen >= 0x20) {
            PGM2_LOG(PGM2_LOG_SYS, "exception vectors: [00]=%08X [04]=%08X [08]=%08X [0C]=%08X [10]=%08X [14]=%08X [18]=%08X [1C]=%08X",
                *(UINT32*)(Pgm2IntROM + 0x00), *(UINT32*)(Pgm2IntROM + 0x04),
                *(UINT32*)(Pgm2IntROM + 0x08), *(UINT32*)(Pgm2IntROM + 0x0C),
                *(UINT32*)(Pgm2IntROM + 0x10), *(UINT32*)(Pgm2IntROM + 0x14),
                *(UINT32*)(Pgm2IntROM + 0x18), *(UINT32*)(Pgm2IntROM + 0x1C));
        }
    }
    // External Flash ROM at 0x10000000 — map full 16MB buffer as MAP_ROM.
    // MAME: map(0x10000000, 0x10ffffff).rom().region("mainrom", 0)  (full 16MB region)
    // The full buffer (not just the ROM file portion) must be mapped because module XOR
    // operates on the entire buffer and the boot ROM may read from the upper region.
    if (Pgm2ArmROM && Pgm2ArmROMLen > 0) {
        UINT32 romEnd = 0x10000000 + (UINT32)Pgm2ArmROMLen - 1;
        if (romEnd > 0x10FFFFFF) romEnd = 0x10FFFFFF;

        if (Pgm2HasKov3Module) {
            // For KOV3: the first page (0x10000000-0x10000FFF) must NOT be mapped
            // for READ, so that data reads go through the handler where pgm2ModuleRomR
            // can intercept checksum reads (offsets 1-4). Map it as FETCH only.
            // MAME: map(0x10000000, 0x107fffff).r(module_rom_r).w(module_rom_w)
            //   — both reads AND writes go through handlers in MAME.
            Arm9MapMemory(Pgm2ArmROM, 0x10000000, 0x10000FFF, (1 << 2)); // FETCH only
            Arm9MapMemory(Pgm2ArmROM + 0x1000, 0x10001000, romEnd, MAP_ROM);
            PGM2_LOG(PGM2_LOG_SYS, "mapped ext ROM: 0x10000000-0x10000FFF FETCH-only, 0x10001000-0x%08X MAP_ROM", romEnd);
        } else if (Pgm2RomBoardRAMSize > 0 && Pgm2RomBoardRAM) {
            // RAM/ROM board (ddpdojt): writable RAM at 0x10000000, ROM at 0x10000000+ramSize
            UINT32 ramEnd = 0x10000000 + (UINT32)Pgm2RomBoardRAMSize - 1;
            UINT32 romStart = 0x10000000 + (UINT32)Pgm2RomBoardRAMSize;
            UINT32 romMapEnd = romStart + (UINT32)Pgm2ArmROMLen - 1;
            if (romMapEnd > 0x10FFFFFF) romMapEnd = 0x10FFFFFF;
            Arm9MapMemory(Pgm2RomBoardRAM, 0x10000000, ramEnd, MAP_RAM);
            Arm9MapMemory(Pgm2ArmROM, romStart, romMapEnd, MAP_ROM);
            PGM2_LOG(PGM2_LOG_SYS, "mapped RAM/ROM board: RAM 0x10000000-0x%08X, ROM 0x%08X-0x%08X", ramEnd, romStart, romMapEnd);
        } else {
            Arm9MapMemory(Pgm2ArmROM, 0x10000000, romEnd, MAP_ROM);
            PGM2_LOG(PGM2_LOG_SYS, "mapped ext ROM at 0x10000000-0x%08X as MAP_ROM (buffer=%08X)", romEnd, Pgm2ArmROMLen);
        }
	}

    // Map main RAM at 0x20000000.
	Arm9MapMemory(Pgm2ArmRAM, 0x20000000, 0x2007FFFF, MAP_RAM);

    // Reads from directly mapped pages bypass pgm2ReadLongDirect, so the
    // speedhack page must remain read-unmapped or the busy-loop interception
    // never triggers.
	for (INT32 id = 0; id < 2; id++) {
		if (Pgm2SpeedHackAddr[id] >= 0x20000000 && Pgm2SpeedHackAddr[id] <= 0x2007FFFF) {
			const UINT32 hackPageStart = Pgm2SpeedHackAddr[id] & ~0xFFF;
			const UINT32 hackPageEnd = hackPageStart + 0xFFF;
			// Un-map speedhack page in the ArmRAM for handler callback
			Arm9UnmapMemory(hackPageStart, hackPageEnd, MAP_READ);
			bprintf(0, _T("speedhack[%d] active addr = %08X - %08x\n"), id, hackPageStart, hackPageEnd);
		}
	}

	// Map SRAM at 0x02000000
    Arm9MapMemory(Pgm2ExtRAM, 0x02000000, 0x0200FFFF, MAP_RAM);

    // Map video RAM directly for performance (boot ROM fills FG videoram extensively)
    Arm9MapMemory(Pgm2SpOAM,  0x30000000, 0x30001FFF, MAP_RAM);  // Sprite OAM 8KB
    Arm9MapMemory(Pgm2BgVRAM, 0x30020000, 0x30021FFF, MAP_RAM);  // BG videoram 8KB
    Arm9MapMemory(Pgm2FgVRAM, 0x30040000, 0x30045FFF, MAP_RAM);  // FG videoram 24KB
    Arm9MapMemory((UINT8*)Pgm2SpPal, 0x30060000, 0x30063FFF, MAP_RAM); // Sprite palette 16KB
    Arm9MapMemory((UINT8*)Pgm2BgPal, 0x30080000, 0x30081FFF, MAP_RAM); // BG palette 8KB

    // All other I/O goes through callbacks
    Arm9SetReadByteHandler(pgm2ReadByte);
    Arm9SetReadWordHandler(pgm2ReadWord);
    Arm9SetReadLongHandler(pgm2ReadLong);
    Arm9SetWriteByteHandler(pgm2WriteByte);
    Arm9SetWriteWordHandler(pgm2WriteWord);
    Arm9SetWriteLongHandler(pgm2WriteLong);

    Arm9Reset();
    Arm9Close();

    // Init YMZ774 sound
    if ((Pgm2SndROM || nPgm2SndFileCacheActive) && Pgm2SndROMLen > 0) {
#if PS3_PGM2_FILE_CACHE
        if (!Pgm2SndROM && nPgm2SndFileCacheActive) {
            extern UINT8 (*g_mpeg_audio_read_byte_cb)(UINT32 offset);
            g_mpeg_audio_read_byte_cb = pgm2_ps3_snd_read8;
        }
#endif
        ymz774_init(Pgm2SndROM, Pgm2SndROMLen);
        ymz770_set_buffered(pgm2CpuCycles, 100000000);
    }

    // Init video
    pgm2InitDraw();

    pgm2DoReset();

#if defined(__PSL1GHT__)
    pgm2_perf_reset();
#endif

    return 0;
}

#if defined(__PS3__) && defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
static UINT32 kov3_fnv1a_32(const UINT8 *buf, UINT32 len)
{
    UINT32 h = 0x811c9dc5u;
    for (UINT32 i = 0; i < len; ++i) {
        h ^= (UINT32)buf[i];
        h *= 0x01000193u;
    }
    return h;
}

static const char *s_kov3_rec_cached_drv = NULL;
static const UINT8 *s_kov3_rec_cached_int = NULL;
static const UINT8 *s_kov3_rec_cached_arm = NULL;
static INT32 s_kov3_rec_cached_dec = -1;
static INT32 s_kov3_rec_cached_mod = -1;
static INT32 s_kov3_rec_cached_rst = -1;
static int s_kov3_rec_int_ok = 0;
static int s_kov3_rec_ext_ok = 0;

static void kov3_arm9_rec_cache_invalidate()
{
    s_kov3_rec_cached_drv = NULL;
    s_kov3_rec_cached_int = NULL;
    s_kov3_rec_cached_arm = NULL;
    s_kov3_rec_cached_dec = -1;
    s_kov3_rec_cached_mod = -1;
    s_kov3_rec_cached_rst = -1;
    s_kov3_rec_int_ok = 0;
    s_kov3_rec_ext_ok = 0;
}

extern "C" void kov3_arm9_vm_ptrs(UINT8 **int_rom, UINT8 **arm_rom, UINT8 **arm_ram, UINT8 **vid_ram, UINT8 **ext_ram, int *int_rom_ready, int *ext_rom_ready)
{
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    const INT32 dec = (Pgm2HasDecrypted != 0) ? 1 : 0;
    const INT32 mod = (Pgm2HasDecryptedKov3Module != 0) ? 1 : 0;
    const INT32 rst = (Pgm2IntRomNeedRestore != 0) ? 1 : 0;

    if (__builtin_expect(
            drv != s_kov3_rec_cached_drv ||
            Pgm2IntROM != s_kov3_rec_cached_int ||
            Pgm2ArmROM != s_kov3_rec_cached_arm ||
            dec != s_kov3_rec_cached_dec ||
            mod != s_kov3_rec_cached_mod ||
            rst != s_kov3_rec_cached_rst, 0)) {
        const int is_kov3_v104 = (drv && (strcmp(drv, "kov3") == 0 || strcmp(drv, "kov3d") == 0)) ? 1 : 0;
        int int_ok = 0;
        int ext_ok = 0;
        if (is_kov3_v104) {
            if (!rst && Pgm2IntROM && Pgm2IntROMLen >= 0x4000) {
                int_ok = (kov3_fnv1a_32(Pgm2IntROM, 0x4000u) == 0x749e4d6bu) ? 1 : 0;
            }
            if (dec && mod && Pgm2ArmROM && Pgm2ArmROMLen >= 0x104000) {
                ext_ok = (kov3_fnv1a_32(Pgm2ArmROM + 0x000000u, 0x8000u) == 0x602768a2u &&
                          kov3_fnv1a_32(Pgm2ArmROM + 0x010000u, 0x8000u) == 0x16369e00u &&
                          kov3_fnv1a_32(Pgm2ArmROM + 0x100000u, 0x4000u) == 0x0807d91bu) ? 1 : 0;
            }
        }
        s_kov3_rec_cached_drv = drv;
        s_kov3_rec_cached_int = Pgm2IntROM;
        s_kov3_rec_cached_arm = Pgm2ArmROM;
        s_kov3_rec_cached_dec = dec;
        s_kov3_rec_cached_mod = mod;
        s_kov3_rec_cached_rst = rst;
        s_kov3_rec_int_ok = int_ok;
        s_kov3_rec_ext_ok = ext_ok;
    }

    *int_rom = Pgm2IntROM;
    *arm_rom = Pgm2ArmROM;
    *arm_ram = Pgm2ArmRAM;
    *vid_ram = Pgm2VidRAM;
    *ext_ram = Pgm2ExtRAM;
    *int_rom_ready = s_kov3_rec_int_ok;
    *ext_rom_ready = s_kov3_rec_ext_ok;
}
#endif

#if defined(__PSL1GHT__)
static uint64_t s_pgm2_perf_frames = 0;
static uint64_t s_pgm2_perf_tot_us = 0;
static uint64_t s_pgm2_perf_arm9_us = 0;
static uint64_t s_pgm2_perf_draw_us = 0;
static uint64_t s_pgm2_perf_snd_us = 0;
static uint64_t s_pgm2_perf_max_us = 0;
static uint32_t s_pgm2_perf_slow = 0;
static uint32_t s_pgm2_perf_slow_arm9 = 0;
static uint32_t s_pgm2_perf_slow_draw = 0;
static uint32_t s_pgm2_perf_slow_snd = 0;
static uint32_t s_pgm2_perf_init_avail_kib = 0;

// Real wall-clock, active-frame, and worst-120-frame sliding window stats (excluding >500ms decrypt/menu spikes)
static uint64_t s_pgm2_perf_prev_wall_us = 0;
static uint64_t s_pgm2_perf_wall_frames = 0;
static uint64_t s_pgm2_perf_wall_us = 0;
static uint32_t s_pgm2_perf_slow_wall = 0;
static uint64_t s_pgm2_perf_act_frames = 0;
static uint64_t s_pgm2_perf_act_tot_us = 0;
static uint64_t s_pgm2_perf_act_arm9_us = 0;
static uint64_t s_pgm2_perf_act_draw_us = 0;
static uint64_t s_pgm2_perf_act_snd_us = 0;
static uint32_t s_pgm2_win_core[120];
static uint32_t s_pgm2_win_wall[120];
static uint32_t s_pgm2_win_pos = 0;
static uint32_t s_pgm2_win_cnt = 0;
static uint64_t s_pgm2_win_core_sum = 0;
static uint64_t s_pgm2_win_wall_sum = 0;
static uint64_t s_pgm2_worst120_core_us = 0;
static uint64_t s_pgm2_worst120_wall_us = 0;

#if defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
extern "C" {
extern uint64_t g_kov3_rec_cyc;
extern uint64_t g_kov3_fb_cyc;
extern uint64_t g_kov3_rec_calls;
extern uint64_t g_kov3_fb_entries;
extern void kov3_arm9_reset_fb_pcs(void);
extern int kov3_arm9_get_top_fb_pcs(uint32_t *out_pcs, uint32_t *out_hits, int max_n);
}
#endif

static uint32_t pgm2_psl1ght_avail_kib()
{
    struct { uint32_t total; uint32_t avail; } mi = { 0, 0 };
    lv2syscall1(352, (uint64_t)(uintptr_t)&mi);
    return mi.avail >> 10;
}

extern uint32_t g_arm9_spin_burns;
extern uint64_t g_arm9_coal_iters;

static void pgm2_perf_reset()
{
    g_arm9_spin_burns = 0;
    g_arm9_coal_iters = 0;
    s_pgm2_perf_frames = 0;
    s_pgm2_perf_tot_us = 0;
    s_pgm2_perf_arm9_us = 0;
    s_pgm2_perf_draw_us = 0;
    s_pgm2_perf_snd_us = 0;
    s_pgm2_perf_max_us = 0;
    s_pgm2_perf_slow = 0;
    s_pgm2_perf_slow_arm9 = 0;
    s_pgm2_perf_slow_draw = 0;
    s_pgm2_perf_slow_snd = 0;
    s_pgm2_perf_prev_wall_us = 0;
    s_pgm2_perf_wall_frames = 0;
    s_pgm2_perf_wall_us = 0;
    s_pgm2_perf_slow_wall = 0;
    s_pgm2_perf_act_frames = 0;
    s_pgm2_perf_act_tot_us = 0;
    s_pgm2_perf_act_arm9_us = 0;
    s_pgm2_perf_act_draw_us = 0;
    s_pgm2_perf_act_snd_us = 0;
    s_pgm2_win_pos = 0;
    s_pgm2_win_cnt = 0;
    s_pgm2_win_core_sum = 0;
    s_pgm2_win_wall_sum = 0;
    s_pgm2_worst120_core_us = 0;
    s_pgm2_worst120_wall_us = 0;
    s_pgm2_perf_init_avail_kib = pgm2_psl1ght_avail_kib();
    pgm2_worker_reset_stats();
#if defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
    g_kov3_rec_cyc = 0;
    g_kov3_fb_cyc = 0;
    g_kov3_rec_calls = 0;
    g_kov3_fb_entries = 0;
    kov3_arm9_reset_fb_pcs();
#endif
}

static void pgm2_perf_dump_on_exit()
{
    if (s_pgm2_perf_frames == 0) return;
    const char *drv = BurnDrvGetTextA(DRV_NAME);
    const uint32_t exit_avail_kib = pgm2_psl1ght_avail_kib();
    const double n = (double)s_pgm2_perf_frames;
    const double tot_ms  = (double)s_pgm2_perf_tot_us  / (n * 1000.0);
    const double arm9_ms = (double)s_pgm2_perf_arm9_us / (n * 1000.0);
    const double draw_ms = (double)s_pgm2_perf_draw_us / (n * 1000.0);
    const double snd_ms  = (double)s_pgm2_perf_snd_us  / (n * 1000.0);
    const double max_ms  = (double)s_pgm2_perf_max_us  / 1000.0;
    const double fps_est = (tot_ms > 0.001) ? (1000.0 / tot_ms) : 0.0;

    const double wn = (s_pgm2_perf_wall_frames > 0) ? (double)s_pgm2_perf_wall_frames : 1.0;
    const double wall_ms = (double)s_pgm2_perf_wall_us / (wn * 1000.0);
    const double wall_fps = (wall_ms > 0.001) ? (1000.0 / wall_ms) : 0.0;

    const double an = (s_pgm2_perf_act_frames > 0) ? (double)s_pgm2_perf_act_frames : 1.0;
    const double act_ms = (double)s_pgm2_perf_act_tot_us / (an * 1000.0);
    const double act_arm9_ms = (double)s_pgm2_perf_act_arm9_us / (an * 1000.0);
    const double act_draw_ms = (double)s_pgm2_perf_act_draw_us / (an * 1000.0);
    const double act_snd_ms = (double)s_pgm2_perf_act_snd_us / (an * 1000.0);

    const double w120_core_ms = (double)s_pgm2_worst120_core_us / (120.0 * 1000.0);
    const double w120_core_fps = (w120_core_ms > 0.001) ? (1000.0 / w120_core_ms) : 0.0;
    const double w120_wall_ms = (double)s_pgm2_worst120_wall_us / (120.0 * 1000.0);
    const double w120_wall_fps = (w120_wall_ms > 0.001) ? (1000.0 / w120_wall_ms) : 0.0;

    uint64_t wk_frames = 0, wk_tot_us = 0, wk_max_us = 0, wk_wait_us = 0;
    uint32_t wk_slow = 0;
    pgm2_worker_get_stats(&wk_frames, &wk_tot_us, &wk_max_us, &wk_slow, &wk_wait_us);
    const double wk_ms = (wk_frames > 0) ? ((double)wk_tot_us / ((double)wk_frames * 1000.0)) : 0.0;
    const double wk_max_ms = (double)wk_max_us / 1000.0;
    const double wk_wait_ms = (wk_frames > 0) ? ((double)wk_wait_us / ((double)wk_frames * 1000.0)) : 0.0;

#if defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
    const uint64_t rec_cyc = g_kov3_rec_cyc;
    const uint64_t fb_cyc  = g_kov3_fb_cyc;
    const uint64_t tot_cyc = rec_cyc + fb_cyc;
    const double rec_pct   = (tot_cyc > 0) ? (100.0 * (double)rec_cyc / (double)tot_cyc) : 0.0;
    const uint64_t rec_calls = g_kov3_rec_calls;
    const uint64_t fb_entries = g_kov3_fb_entries;
    const int int_ok = s_kov3_rec_int_ok;
    const int ext_ok = s_kov3_rec_ext_ok;
    uint32_t top_pcs[12] = {0}, top_hits[12] = {0};
    int top_n = kov3_arm9_get_top_fb_pcs(top_pcs, top_hits, 12);
#else
    const double rec_pct = 0.0;
    const uint64_t rec_calls = 0, fb_entries = 0;
    const int int_ok = 0, ext_ok = 0;
    uint32_t top_pcs[12] = {0}, top_hits[12] = {0};
    int top_n = 0;
#endif
    const unsigned cache_mb =
#if PS3_PGM2_FILE_CACHE
        (unsigned)(((PGM2_PS3_BG_CACHE_PAGES + PGM2_PS3_MASK_CACHE_PAGES + PGM2_PS3_COL_CACHE_PAGES + PGM2_PS3_SND_CACHE_PAGES) * PGM2_PS3_PAGE_SIZE) >> 20);
#else
        0u;
#endif
    const unsigned bg_m =
#if PS3_PGM2_FILE_CACHE
        g_pgm2_bg_misses;
#else
        0u;
#endif
    const unsigned mk_m =
#if PS3_PGM2_FILE_CACHE
        g_pgm2_mask_misses;
#else
        0u;
#endif
    const unsigned cl_m =
#if PS3_PGM2_FILE_CACHE
        g_pgm2_col_misses;
#else
        0u;
#endif
    const unsigned sn_m =
#if PS3_PGM2_FILE_CACHE
        g_pgm2_snd_misses;
#else
        0u;
#endif
    bprintf(PRINT_IMPORTANT,
        _T("[FBNeo] PGM2 perf(%s): frames=%llu wall=%.2fms(%.1fFPS) act=%llu/%.2fms w120_core=%.1fFPS w120_wall=%.1fFPS wk=%.2fms(wait=%.2f) slow=%u(a9=%u dr=%u wk=%u wl=%u) rec=%.1f%% miss=%u/%u/%u/%u xdr=%u->%u\n"),
        drv ? drv : "?", (unsigned long long)s_pgm2_perf_frames, wall_ms, wall_fps,
        (unsigned long long)s_pgm2_perf_act_frames, act_ms, w120_core_fps, w120_wall_fps,
        wk_ms, wk_wait_ms, s_pgm2_perf_slow, s_pgm2_perf_slow_arm9, s_pgm2_perf_slow_draw,
        wk_slow, s_pgm2_perf_slow_wall, rec_pct, bg_m, mk_m, cl_m, sn_m,
        s_pgm2_perf_init_avail_kib, exit_avail_kib);

    FILE *pf = fopen("/dev_hdd0/tmp/kov3_perf.txt", "wb");
    if (pf) {
        fprintf(pf,
            "drv=%s\nframes=%llu\ntot_ms=%.3f\nest_fps=%.2f\narm9_ms=%.3f\ndraw_ms=%.3f\nsnd_ms=%.3f\nmax_ms=%.3f\n"
            "wall_frames=%llu\nwall_ms=%.3f\nwall_fps=%.2f\nslow_wall=%u\n"
            "active_frames=%llu\nactive_ms=%.3f\nactive_arm9_ms=%.3f\nactive_draw_ms=%.3f\nactive_snd_ms=%.3f\n"
            "worst120_core_ms=%.3f\nworst120_core_fps=%.2f\nworst120_wall_ms=%.3f\nworst120_wall_fps=%.2f\n"
            "slow_frames=%u\nslow_arm9=%u\nslow_draw=%u\nslow_snd=%u\n"
            "worker=%d\nworker_ms=%.3f\nworker_max_ms=%.3f\nworker_wait_ms=%.3f\nslow_worker=%u\n"
            "cache_mb=%u\nvram_col=%d\nvram_mask=%d\nvram_bg=%d\nvram_snd=%d\nvram_mb=%.2f\nvram_dma=%d\nvram_dma_xfers=%u\nvram_cpu_xfers=%u\nvram_tail_hits=%u\nvram_misses=%u\nhdd_misses=%u\n"
            "rec_int=%d\nrec_ext=%d\nrec_pct=%.2f\nrec_calls=%llu\nfb_entries=%llu\n"
            "bg_miss=%u\nmask_miss=%u\ncol_miss=%u\nsnd_miss=%u\n"
            "init_avail_xdr_kib=%u\nexit_avail_xdr_kib=%u\n",
            drv ? drv : "?", (unsigned long long)s_pgm2_perf_frames, tot_ms, fps_est,
            arm9_ms, draw_ms, snd_ms, max_ms,
            (unsigned long long)s_pgm2_perf_wall_frames, wall_ms, wall_fps, s_pgm2_perf_slow_wall,
            (unsigned long long)s_pgm2_perf_act_frames, act_ms, act_arm9_ms, act_draw_ms, act_snd_ms,
            w120_core_ms, w120_core_fps, w120_wall_ms, w120_wall_fps,
            s_pgm2_perf_slow, s_pgm2_perf_slow_arm9, s_pgm2_perf_slow_draw, s_pgm2_perf_slow_snd,
            pgm2_worker_is_ready(), wk_ms, wk_max_ms, wk_wait_ms, wk_slow,
            cache_mb,
#if PS3_PGM2_FILE_CACHE
            g_pgm2_col_vram.vram ? 1 : 0, g_pgm2_mask_vram.vram ? 1 : 0,
            g_pgm2_bg_vram.vram ? 1 : 0, g_pgm2_snd_vram.vram ? 1 : 0,
            (double)(g_pgm2_col_vram.vram_bytes + g_pgm2_mask_vram.vram_bytes + g_pgm2_bg_vram.vram_bytes + g_pgm2_snd_vram.vram_bytes) / 1048576.0,
#if defined(__PSL1GHT__)
            s_pgm2_dma_ready ? 1 : 0,
#else
            0,
#endif
            g_pgm2_vram_dma_xfers, g_pgm2_vram_cpu_xfers, g_pgm2_vram_tail_hits,
            g_pgm2_vram_misses, g_pgm2_hdd_misses,
#else
            0, 0, 0, 0, 0.0, 0, 0u, 0u, 0u, 0u, 0u,
#endif
            int_ok, ext_ok, rec_pct,
            (unsigned long long)rec_calls, (unsigned long long)fb_entries,
            bg_m, mk_m, cl_m, sn_m,
            s_pgm2_perf_init_avail_kib, exit_avail_kib);
        if (top_n > 0) {
            fprintf(pf, "top_fb_pcs=");
            for (int i = 0; i < top_n; ++i) {
                fprintf(pf, "%s%08X:%u", (i ? "," : ""), top_pcs[i], top_hits[i]);
            }
            fprintf(pf, "\n");
        }
        fprintf(pf, "spin_burns=%u\ncoal_iters=%llu\nsnd_tail_mb=%.2f\nsnd_bg_hits=%u\nsnd_bg_keepalives=%u\n",
            g_arm9_spin_burns, (unsigned long long)g_arm9_coal_iters,
#if PS3_PGM2_FILE_CACHE
            (double)Pgm2SndTailLen / 1048576.0, g_pgm2_snd_bg_hits, g_pgm2_snd_bg_keepalives
#else
            0.0, 0u, 0u
#endif
        );
        fclose(pf);
    }
}
#endif

// ---------------------------------------------------------------------------
// Pack per-bit input arrays into byte registers for hardware read
static void pgm2MakeInputs()
{
    memset(Pgm2Input, 0, sizeof(Pgm2Input));
    for (INT32 i = 0; i < 32; i++) {
        Pgm2Input[i / 8] |= (Pgm2InputPort0[i] & 1) << (i & 7);
    }
    for (INT32 i = 0; i < 24; i++) {
        Pgm2Input[4 + i / 8] |= (Pgm2InputPort1[i] & 1) << (i & 7);
    }

#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
    if (g_ps3_bench.active && g_ps3_bench.cfg.auto_action) {
        extern unsigned g_ps3_bench_cur_frame;
        const unsigned f = g_ps3_bench_cur_frame;
        if (f >= 1800 && (f % 180) < 10) Pgm2Input[5] |= (1u << 6); // P1 Coin
        if (f >= 1860 && (f % 90) < 10)  Pgm2Input[5] |= (1u << 2); // P1 Start
        if (f >= 1900) {
            if ((f % 16) < 6) Pgm2Input[0] |= (1u << 4); // P1 Btn1 (attack / confirm)
            if ((f % 180) < 4) Pgm2Input[0] |= (1u << 5); // P1 Btn2 (jump)
            if ((f % 240) < 160) Pgm2Input[0] |= (1u << 3); // Right
            else Pgm2Input[0] |= (1u << 2); // Left
        }
    }
#endif

	Pgm2ClearOpposite.check(0, Pgm2Input[0], 0x01, 0x02, 0x04, 0x08, nSocd[0]);
	Pgm2ClearOpposite.check(1, Pgm2Input[1], 0x04, 0x08, 0x10, 0x20, nSocd[1]);
	Pgm2ClearOpposite.check(2, Pgm2Input[2], 0x10, 0x20, 0x40, 0x80, nSocd[2]);
	Pgm2ClearOpposite.check(3, Pgm2Input[4], 0x01, 0x02, 0x04, 0x08, nSocd[3]);

    // DIP switches: pre-invert because the read handler applies ~ to the
    // whole 32-bit value.  ~(~Pgm2Dip[0]) restores the correct polarity.
    Pgm2Input[7] = ~Pgm2Dip[0];
    // Dip B (Region switch) and Dip C (Cardless mode)
    Pgm2Input[8] = Pgm2Dip[1];
    Pgm2Input[9] = Pgm2Dip[2];
}

INT32 pgm2DoReset()
{
	pgm2MakeInputs();

	if (Pgm2ArmROM) {
		if (Pgm2ArmROMEncrypted) {
			memcpy(Pgm2ArmROM, Pgm2ArmROMEncrypted, Pgm2ArmROMLen);
#if PS3_PGM2_FILE_CACHE
		} else if (Pgm2ArmRomModified && g_pgm2_arm_bak_path[0]) {
			FILE *bak = fopen(g_pgm2_arm_bak_path, "rb");
			if (bak) {
				size_t got = fread(Pgm2ArmROM, 1, (size_t)Pgm2ArmROMLen, bak);
				fclose(bak);
				(void)got;
			}
#endif
		}
		Pgm2ArmRomModified = 0;
	}

	Pgm2HasDecryptedKov3Module = 0;
	Pgm2HasDecryptedKov3Module_Cached = 0;
	Pgm2HasDecrypted = 0;
	Pgm2HasDecrypted_Cached = 0;

	if (Pgm2RomPreDecrypted) {
		Pgm2HasDecrypted        = 1;
		Pgm2HasDecrypted_Cached = 1;
		if (Pgm2HasKov3Module) {
			Pgm2HasDecryptedKov3Module        = 1;
			Pgm2HasDecryptedKov3Module_Cached = 1;
			// Re-apply IntROM patches for KOV3 module on each reset
			if (Pgm2IntROM && Pgm2IntROMLen > 0x2a94) {
				*(UINT32*)(Pgm2IntROM + 0x2a8c) = BURN_ENDIAN_SWAP_INT32(0x00000000);
				*(UINT32*)(Pgm2IntROM + 0x2a90) = BURN_ENDIAN_SWAP_INT32(0x00000000);
			}
		}
	}
	Pgm2ModuleClkCnt = 151; // MAME: prevents false clock pulse during GPIO init
	Pgm2ModulePrevState = 0;
	Pgm2ModuleInLatch = 0;
	Pgm2ModuleOutLatch = 0;
	Pgm2ModuleSumRead = 0;
	Pgm2PioOutData = 0;
	memset(Pgm2ModuleRcvBuf, 0, sizeof(Pgm2ModuleRcvBuf));
	memset(Pgm2ModuleSendBuf, 0, sizeof(Pgm2ModuleSendBuf));
	// Apply region hack before reset (to internal boot ROM)
	if (Pgm2RegionHackAddress && Pgm2IntROM && Pgm2RegionHackAddress < (UINT32)Pgm2IntROMLen) {
		Pgm2IntROM[Pgm2RegionHackAddress] = Pgm2Input[8];
//		bprintf(0, _T("PGM2: region hack applied at 0x%08X (IntROM) = 0x%02X\n"), Pgm2RegionHackAddress, Pgm2Input[8]);
	}
#if defined(__PS3__) && defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
	kov3_arm9_rec_cache_invalidate();
#endif
	Arm9Open(0);
	Arm9Reset();
	Arm9Close();
	ymz770_reset();
	Pgm2Reset = 0;
	Pgm2RtcFrameCounter = 0;
	nCyclesExtra = 0;
	if(pPgm2ResetCallback)
		pPgm2ResetCallback();
	Pgm2ClearOpposite.reset();
	HiscoreReset();
	return 0;
}
#ifdef __PS3__
extern "C" void ps3_benchmark_shutdown(void);
#endif
INT32 pgm2Exit()
{
#ifdef __PS3__
    ps3_benchmark_shutdown();
#endif
#if defined(__PSL1GHT__)
    pgm2_perf_dump_on_exit();
#endif
//	bprintf(0, _T("PGM2: pgm2Exit() start, Pgm2RomPreDecrypted=%d\n"), Pgm2RomPreDecrypted);
    Arm9Open(0);
    Arm9Exit();

    ymz770_exit();
    pgm2ExitDraw();
#if PS3_PGM2_FILE_CACHE
    pgm2Ps3SprCacheExit();
#endif

    BurnFree(Pgm2IntROM);   Pgm2IntROM  = NULL;
    BurnFree(Pgm2ArmROM);   Pgm2ArmROM  = NULL;
    BurnFree(Pgm2ArmROMEncrypted); Pgm2ArmROMEncrypted = NULL;
    BurnFree(Pgm2ArmRAM);   Pgm2ArmRAM  = NULL;
    BurnFree(Pgm2SprROM);   Pgm2SprROM  = NULL;
    BurnFree(Pgm2TileROM);  Pgm2TileROM = NULL;
    BurnFree(Pgm2SndROM);   Pgm2SndROM  = NULL;
    BurnFree(Pgm2VidRAM);   Pgm2VidRAM  = NULL;
    BurnFree(Pgm2ExtRAM);   Pgm2ExtRAM  = NULL;
    for (int i = 0; i < PGM2_NUM_CARD_SLOTS; i++) {
        BurnFree(Pgm2Cards[i]); Pgm2Cards[i] = NULL;
    }
    BurnFree(Pgm2RomBoardRAM); Pgm2RomBoardRAM = NULL;
    // Pgm2PalRAM / Pgm2SharedRAM point inside VidRAM, already freed above
    Pgm2PalRAM    = NULL;
    Pgm2SharedRAM = NULL;

    // Clear sub-pointers
    Pgm2SpOAM = Pgm2BgVRAM = Pgm2FgVRAM = Pgm2LineRAM = Pgm2SharedRAM2 = NULL;
    Pgm2SpPal = Pgm2BgPal = Pgm2TxPal = Pgm2SpZoom = Pgm2VideoRegs = NULL;

    PGM2_LOG(PGM2_LOG_SYS, "==== PGM2 exit ====");

    pPgm2InitCallback = NULL;
    pPgm2ResetCallback = NULL;
    pPgm2ScanCallback = NULL;
    Pgm2ArmRomIndex = 1;
    Pgm2CardRomIndex = -1;
    for (int i = 0; i < 4; i++) Pgm2PerSlotCardIndex[i] = -1;
    memset(Pgm2CardAuthenticated, 0, sizeof(Pgm2CardAuthenticated));
    Pgm2SramRomIndex = 10;
    Pgm2MaxCardSlots = 0;
    Pgm2ActiveCardSlot = 0;

    // Reset speed hack
    Pgm2SpeedHackAddr[0] = Pgm2SpeedHackAddr[1] = 0;
    memset(Pgm2SpeedHackPC, 0, sizeof(Pgm2SpeedHackPC));

    // Reset RAM/ROM board
    Pgm2RomBoardRAMSize = 0;
    Pgm2DecryptWordOffset = 0;
    Pgm2RefreshRate = 59.08;  // reset to default

    // Reset sprite layout
    Pgm2MaskROMOffset = 0;
    Pgm2MaskROMLen = 0;
    Pgm2ColourROMOffset = 0;

    // Reset kov3 module state
    Pgm2HasKov3Module = 0;
	Pgm2HasDecryptedKov3Module = 0;
	Pgm2HasDecryptedKov3Module_Cached = 0;
	Pgm2HasDecrypted        = 0;
	Pgm2HasDecrypted_Cached = 0;
	Pgm2RomPreDecrypted     = 0;
    Pgm2ModuleKey = NULL;
    Pgm2ModuleSum = NULL;
    Pgm2ModuleAddrXor = 0;
    Pgm2ModuleDataXor = 0;
    Pgm2ModuleClkCnt = 0;
    Pgm2ModulePrevState = 0;
    Pgm2ModuleInLatch = 0;
    Pgm2ModuleOutLatch = 0;
    Pgm2ModuleSumRead = 0;
    Pgm2PioOutData = 0;
    memset(Pgm2ModuleRcvBuf, 0, sizeof(Pgm2ModuleRcvBuf));
    memset(Pgm2ModuleSendBuf, 0, sizeof(Pgm2ModuleSendBuf));
#if defined(__PS3__) && defined(KOV3_ARM9_STATIC_REC) && KOV3_ARM9_STATIC_REC
    kov3_arm9_rec_cache_invalidate();
#endif

    return 0;
}

// pgm2Frame
// ---------------------------------------------------------------------------
INT32 pgm2Frame()
{
#if defined(__PSL1GHT__)
    const uint64_t t_frame0 = (uint64_t)sysGetSystemTime();
#endif
    if (Pgm2Reset) 
	{
        pgm2DoReset();
    }

    pgm2MakeInputs();

    Pgm2RtcFrameCounter++;

    // Boot PC diagnostic: log to file so we can see output even if game crashes
    // Log first 10 frames, then every 100th frame, plus detect key transitions
    if (PGM2_LOG_ENABLED)
    {
        static UINT32 prevPcRegion = 0xFFFFFFFF;
        Arm9Open(0);
        UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
        UINT32 cpsr = Arm9DbgGetCPSR();
        UINT32 lr = Arm9DbgGetRegister(eR14);
        UINT32 pcRegion = pc >> 24; // 0=intROM, 0x10=extROM, 0x20=RAM, etc.
        bool logThis = (Pgm2RtcFrameCounter <= 10) ||
                       (Pgm2RtcFrameCounter % 100 == 0) ||
                       (pcRegion != prevPcRegion) ||
                       (pc >= 0x3C40 && pc <= 0x3C50) ||
                       (pc >= 0x3760 && pc <= 0x3770);
        if (logThis) {
            UINT32 sp_irq = Arm9DbgGetRegister(eR13_IRQ);
            UINT32 lr_irq = Arm9DbgGetRegister(eR14_IRQ);
            UINT32 sp_svc = Arm9DbgGetRegister(eR13_SVC);
            PGM2_LOG(PGM2_LOG_FRAME, "frame %d START pc=%08X cpsr=%08X lr=%08X aicEn=%08X aicPend=%08X lvl=%d sp_irq=%08X lr_irq=%08X sp_svc=%08X",
                Pgm2RtcFrameCounter, pc, cpsr, lr,
                Pgm2AicEnabled, Pgm2AicPending, pgm2AicGetLevel(),
                sp_irq, lr_irq, sp_svc);
        }
        prevPcRegion = pcRegion;
        Arm9Close();
    }

    // 100 MHz ARM9 / Pgm2RefreshRate fps / 264 total lines (224 active + 40 vblank)
    static const INT32 PGM2_TOTAL_LINES  = 264;
    static const INT32 PGM2_VBLANK_START = 224;
	static const INT32 PGM2_CPU_HZ       = 100000000;
	INT32 nCyclesTotal[1] = { (INT32)((double)PGM2_CPU_HZ / (double)Pgm2RefreshRate) };
	INT32 nCyclesDone[1] = { nCyclesExtra };
    Arm9Open(0);
    Arm9NewFrame();

#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
    ps3_bench_phase_begin(0);
#endif
#if defined(__PSL1GHT__)
    const uint64_t t_arm0 = (uint64_t)sysGetSystemTime();
#endif
    // Event-driven slicing: only 2 slices/frame when no MCU timer is pending (0..223 + 224..263),
    // breaking early via Arm9RunEnd() if an MCU command starts Pgm2McuDoneCountdown mid-slice.
    Pgm2AicPending &= ~(1u << 12);
    pgm2AicCheckIrqs();
    INT32 line = 0;
    while (line < PGM2_TOTAL_LINES) {
        INT32 target_line = (line < PGM2_VBLANK_START) ? PGM2_VBLANK_START : PGM2_TOTAL_LINES;
        if (Pgm2McuDoneCountdown > 0 && line + Pgm2McuDoneCountdown < target_line) {
            target_line = line + Pgm2McuDoneCountdown;
        }
        INT32 nTarget = (INT32)((INT64)nCyclesTotal[0] * target_line / PGM2_TOTAL_LINES);
        INT32 nTodo = nTarget - nCyclesDone[0];
        INT32 prevMcu = Pgm2McuDoneCountdown;
        if (nTodo > 0) {
            nCyclesDone[0] += Arm9Run(nTodo);
        }
        INT32 new_line = (INT32)((INT64)nCyclesDone[0] * PGM2_TOTAL_LINES / nCyclesTotal[0]);
        if (new_line > target_line) new_line = target_line;
        if (new_line <= line) {
            new_line = (prevMcu == 0 && Pgm2McuDoneCountdown > 0) ? line : target_line;
        }
        INT32 elapsed_lines = new_line - line;
        if (prevMcu > 0 && elapsed_lines > 0) {
            Pgm2McuDoneCountdown -= elapsed_lines;
            if (Pgm2McuDoneCountdown <= 0) {
                Pgm2McuDoneCountdown = 0;
                Pgm2McuIrq3 = 1;
                pgm2AicSetIrq(3, 1);
                PGM2_LOG(PGM2_LOG_MCU, "IRQ3 fire frame=%d status=%08X", Pgm2RtcFrameCounter, Pgm2McuRegs[3]);
                PGM2_LOG(PGM2_LOG_SYS, "MCU timer-fire IRQ3 assert status=%08X result0=%08X result1=%08X", Pgm2McuRegs[3], Pgm2McuResult0, Pgm2McuResult1);
            }
        }
        if (line < PGM2_VBLANK_START && new_line >= PGM2_VBLANK_START) {
            pgm2SnapshotOam();
            pgm2SnapshotScroll();
            pgm2AicSetIrq(12, 1);
        }
        line = new_line;
    }
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
    ps3_bench_phase_end(0);
#endif

    if (Pgm2HasDecrypted) 
	{
        Pgm2PostDecryptFrameCount++;
    }

    // Boot diagnostic: frame completed
    {
        UINT32 pc = Arm9DbgGetPC() & 0x7FFFFFFF;
        bool logThis = (Pgm2RtcFrameCounter <= 10) ||
                       (Pgm2RtcFrameCounter % 100 == 0);
        if (logThis) {
            PGM2_LOG(PGM2_LOG_FRAME, "frame %d END pc=%08X", Pgm2RtcFrameCounter, pc);
        }
        // One-time video memory check
        if (Pgm2RtcFrameCounter == 500 || Pgm2RtcFrameCounter == 1500 || Pgm2RtcFrameCounter == 3000) {
            // Check sprite OAM for non-zero
            INT32 sprNonZero = 0;
            for (INT32 j = 0; j < 0x2000; j += 4) {
                if (*(UINT32*)(Pgm2SpOAM + j) != 0) sprNonZero++;
            }
            // Check BG VRAM for non-zero
            INT32 bgNonZero = 0;
            for (INT32 j = 0; j < 0x2000; j += 4) {
                if (*(UINT32*)(Pgm2BgVRAM + j) != 0) bgNonZero++;
            }
            // Check FG VRAM for non-zero
            INT32 fgNonZero = 0;
            for (INT32 j = 0; j < 0x6000; j += 4) {
                if (*(UINT32*)(Pgm2FgVRAM + j) != 0) fgNonZero++;
            }
            // Check sprite palette
            INT32 spPalNonZero = 0;
            for (INT32 j = 0; j < 0x4000; j += 4) {
                if (*(UINT32*)((UINT8*)Pgm2SpPal + j) != 0) spPalNonZero++;
            }
            // Check main RAM usage
            INT32 ramNonZero = 0;
            for (INT32 j = 0; j < 0x80000; j += 4) {
                if (*(UINT32*)(Pgm2ArmRAM + j) != 0) ramNonZero++;
            }
            // Video regs
            UINT32 *vr = (UINT32*)Pgm2VideoRegs;
            PGM2_LOG(PGM2_LOG_DIAG, "frame %d: sprOAM_nz=%d bgVRAM_nz=%d fgVRAM_nz=%d spPal_nz=%d mainRAM_nz=%d",
                Pgm2RtcFrameCounter, sprNonZero, bgNonZero, fgNonZero, spPalNonZero, ramNonZero);
            PGM2_LOG(PGM2_LOG_DIAG, "videoRegs: %08X %08X %08X %08X %08X %08X %08X %08X",
                vr[0], vr[1], vr[2], vr[3], vr[4], vr[5], vr[6], vr[7]);
            PGM2_LOG(PGM2_LOG_DIAG, "videoRegs+: %08X %08X %08X %08X %08X %08X %08X %08X",
                vr[8], vr[9], vr[10], vr[11], vr[12], vr[13], vr[14], vr[15]);
        }
    }

    Arm9Close();
#if defined(__PSL1GHT__)
    const uint64_t t_arm1 = (uint64_t)sysGetSystemTime();
#endif

	nCyclesExtra = nCyclesDone[0] - nCyclesTotal[0];

    // Render after all scanlines (using snapshotted OAM from vblank start)
#if defined(__PSL1GHT__)
    uint64_t t_draw_us = 0, t_snd_us = 0;
#endif
    if (pBurnDraw) {
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        ps3_bench_phase_begin(2);
#endif
#if defined(__PSL1GHT__)
        const uint64_t td0 = (uint64_t)sysGetSystemTime();
#endif
        pgm2DoDraw();
#if defined(__PSL1GHT__)
        t_draw_us = (uint64_t)sysGetSystemTime() - td0;
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        ps3_bench_phase_end(2);
#endif
    }

    // Update audio
    if (pBurnSoundOut) {
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        ps3_bench_phase_begin(1);
#endif
#if defined(__PSL1GHT__)
        const uint64_t ts0 = (uint64_t)sysGetSystemTime();
#endif
        ymz770_update(pBurnSoundOut, nBurnSoundLen);
#if defined(__PSL1GHT__)
        t_snd_us = (uint64_t)sysGetSystemTime() - ts0;
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        ps3_bench_phase_end(1);
#endif
    }

#if defined(__PSL1GHT__)
    {
        const uint64_t t_now = (uint64_t)sysGetSystemTime();
        const uint64_t dt = t_now - t_frame0;
        const uint64_t arm9_dt = t_arm1 - t_arm0;
        s_pgm2_perf_frames++;
        s_pgm2_perf_tot_us += dt;
        s_pgm2_perf_arm9_us += arm9_dt;
        s_pgm2_perf_draw_us += t_draw_us;
        s_pgm2_perf_snd_us += t_snd_us;
        if (dt > s_pgm2_perf_max_us) s_pgm2_perf_max_us = dt;
        if (dt > 17241u) s_pgm2_perf_slow++;
        if (arm9_dt > 14000u) s_pgm2_perf_slow_arm9++;
        if (t_draw_us > 10000u) s_pgm2_perf_slow_draw++;
        if (t_snd_us > 4000u) s_pgm2_perf_slow_snd++;
        uint64_t wdt = 0;
        if (s_pgm2_perf_prev_wall_us != 0 && t_frame0 > s_pgm2_perf_prev_wall_us) {
            wdt = t_frame0 - s_pgm2_perf_prev_wall_us;
        }
        s_pgm2_perf_prev_wall_us = t_frame0;

        // Exclude one-time decrypt / menu-pause spikes (>500ms) from wall & sliding-120 stats
        if (wdt > 0 && wdt < 500000u && dt < 500000u) {
            s_pgm2_perf_wall_frames++;
            s_pgm2_perf_wall_us += wdt;
            if (wdt > 18000u) s_pgm2_perf_slow_wall++;

            if (dt > 4000u) {
                s_pgm2_perf_act_frames++;
                s_pgm2_perf_act_tot_us += dt;
                s_pgm2_perf_act_arm9_us += arm9_dt;
                s_pgm2_perf_act_draw_us += t_draw_us;
                s_pgm2_perf_act_snd_us += t_snd_us;
            }

            if (s_pgm2_win_cnt >= 120u) {
                s_pgm2_win_core_sum -= s_pgm2_win_core[s_pgm2_win_pos];
                s_pgm2_win_wall_sum -= s_pgm2_win_wall[s_pgm2_win_pos];
            } else {
                s_pgm2_win_cnt++;
            }
            s_pgm2_win_core[s_pgm2_win_pos] = (uint32_t)dt;
            s_pgm2_win_wall[s_pgm2_win_pos] = (uint32_t)wdt;
            s_pgm2_win_core_sum += dt;
            s_pgm2_win_wall_sum += wdt;
            s_pgm2_win_pos++;
            if (s_pgm2_win_pos >= 120u) s_pgm2_win_pos = 0;

            if (s_pgm2_win_cnt == 120u) {
                if (s_pgm2_win_core_sum > s_pgm2_worst120_core_us)
                    s_pgm2_worst120_core_us = s_pgm2_win_core_sum;
                if (s_pgm2_win_wall_sum > s_pgm2_worst120_wall_us)
                    s_pgm2_worst120_wall_us = s_pgm2_win_wall_sum;
            }
        }
    }
#endif

    return 0;
}

// ---------------------------------------------------------------------------
// pgm2Scan - state save/load
// ---------------------------------------------------------------------------
INT32 pgm2Scan(INT32 nAction, INT32 *pnMin)
{
    struct BurnArea ba;

    if (pnMin) *pnMin = 0x029702;

    if (nAction & ACB_MEMORY_RAM) {
        memset(&ba, 0, sizeof(ba));

        ba.Data   = Pgm2ArmRAM;
        ba.nLen   = 0x80000;
        ba.szName = "Main RAM";
        BurnAcb(&ba);

        ba.Data   = Pgm2VidRAM;
        ba.nLen   = PGM2_VIDRAM_SIZE;
        ba.szName = "Video RAM";
        BurnAcb(&ba);

        ba.Data   = Pgm2ExtRAM;
        ba.nLen   = 0x10000;
        ba.szName = "Battery SRAM";
        BurnAcb(&ba);

        if (Pgm2RomBoardRAM && Pgm2RomBoardRAMSize > 0) {
            ba.Data   = Pgm2RomBoardRAM;
            ba.nLen   = Pgm2RomBoardRAMSize;
            ba.szName = "ROM Board RAM";
            BurnAcb(&ba);
        }
    }

    // Auto-save/load Battery SRAM (battery-backed, persists on real hardware)
    if (nAction & ACB_NVRAM) {
        memset(&ba, 0, sizeof(ba));
        ba.Data   = Pgm2ExtRAM;
        ba.nLen   = 0x10000;
        ba.szName = "Battery SRAM NV";
        BurnAcb(&ba);
    }

    // Auto-save/load IC card data via NVRAM mechanism (4 slots)
    if ((nAction & ACB_NVRAM) && Pgm2CardRomIndex >= 0) {
        char* cardNames[4] = {
            (char*)"IC Card P1", (char*)"IC Card P2", (char*)"IC Card P3", (char*)"IC Card P4"
        };
        for (int i = 0; i < PGM2_NUM_CARD_SLOTS; i++) {
            if (Pgm2Cards[i]) {
                memset(&ba, 0, sizeof(ba));
                ba.Data   = Pgm2Cards[i];
                ba.nLen   = PGM2_CARD_SIZE;
                ba.szName = cardNames[i];
                BurnAcb(&ba);
            }
        }
    }

    if ((nAction & ACB_MEMCARD) && Pgm2CardRomIndex >= 0) {
        INT32 slot = Pgm2ActiveCardSlot;
        if (slot < 0 || slot >= PGM2_NUM_CARD_SLOTS) slot = 0;

        // Handle card insertion/ejection actions for active slot
        if (nAction & ACB_MEMCARD_ACTION) {
            if (nAction & ACB_WRITE) {
                if (!Pgm2Cards[slot]) {
                    Pgm2Cards[slot] = (UINT8*)BurnMalloc(PGM2_CARD_SIZE);
                }
                Pgm2CardAuthenticated[slot] = false;
                Pgm2CardInserted[slot] = true;  // mark card as present
            }
            if (nAction & ACB_READ) {
                Pgm2CardAuthenticated[slot] = false;
                Pgm2CardInserted[slot] = false;  // mark card as ejected
            }
        }

        // Report active slot card area (for MemCardGetSize and menu operations)
        memset(&ba, 0, sizeof(ba));
        if (Pgm2Cards[slot]) {
            ba.Data = Pgm2Cards[slot];
        }
        ba.nLen   = PGM2_CARD_SIZE;
        ba.szName = "PGM2 IC Card";
        BurnAcb(&ba);

        // Fix blank cards after insert
        if ((nAction & ACB_MEMCARD_ACTION) && (nAction & ACB_WRITE) && Pgm2Cards[slot]) {
            bool allZero = true;
            for (int i = 0; i < PGM2_CARD_SIZE; i++) {
                if (Pgm2Cards[slot][i] != 0) { allZero = false; break; }
            }
            if (allZero) {
                memset(Pgm2Cards[slot], 0xFF, PGM2_CARD_SIZE);
                Pgm2Cards[slot][PGM2_CARD_DATA_SIZE + 4] = 0x07;
            }
        }
    }

    if (nAction & ACB_DRIVER_DATA) {
        Arm9Open(0);
        Arm9Scan(nAction);
        Arm9Close();

        ymz770_scan(nAction, pnMin);

        SCAN_VAR(Pgm2RtcFrameCounter);

        SCAN_VAR(Pgm2McuRegs);
        SCAN_VAR(Pgm2McuResult0);
        SCAN_VAR(Pgm2McuResult1);
        SCAN_VAR(Pgm2McuLastCmd);
        SCAN_VAR(Pgm2ShareBank);
        SCAN_VAR(Pgm2McuIrq3);
        SCAN_VAR(Pgm2McuDoneCountdown);
        SCAN_VAR(Pgm2CardAuthenticated);
        SCAN_VAR(Pgm2CardInserted);

        SCAN_VAR(Pgm2AicSmr);
        SCAN_VAR(Pgm2AicSvr);
        SCAN_VAR(Pgm2AicPending);
        SCAN_VAR(Pgm2AicEnabled);
        SCAN_VAR(Pgm2AicSpuIvr);
        SCAN_VAR(Pgm2AicFastIrqs);
        SCAN_VAR(Pgm2AicDebug);
        SCAN_VAR(Pgm2AicStatus);
        SCAN_VAR(Pgm2AicCoreStatus);
        SCAN_VAR(Pgm2AicLevelStack);
        SCAN_VAR(Pgm2AicLvlIdx);

        SCAN_VAR(Pgm2HasDecrypted); // do _not_ scan "Pgm2HasDecrypted_Cached" - internal cached value!
        SCAN_VAR(Pgm2EncryptTable);

		if (Pgm2HasKov3Module)
		{
            SCAN_VAR(Pgm2HasDecryptedKov3Module); // do _not_ scan "Pgm2HasDecryptedKov3Module_Cached" - internal cached value!
            SCAN_VAR(Pgm2ModuleClkCnt);
            SCAN_VAR(Pgm2ModulePrevState);
            SCAN_VAR(Pgm2ModuleInLatch);
            SCAN_VAR(Pgm2ModuleOutLatch);
            SCAN_VAR(Pgm2ModuleRcvBuf);
            SCAN_VAR(Pgm2ModuleSendBuf);
            SCAN_VAR(Pgm2ModuleSumRead);
            SCAN_VAR(Pgm2PioOutData);
		}

		Pgm2ClearOpposite.scan();

		SCAN_VAR(nCyclesExtra);
    }

	// After loading a savestate, restore encrypted ROM and re-decrypt if
	// Decryption values in state do not match internal cached value
	if (nAction & ACB_WRITE) {
		const bool pgm2_decr_check = Pgm2HasDecrypted != Pgm2HasDecrypted_Cached;
		const bool kov3_decr_check = Pgm2HasKov3Module && (Pgm2HasDecryptedKov3Module != Pgm2HasDecryptedKov3Module_Cached);
		if (pgm2_decr_check || kov3_decr_check) {
			Pgm2HasDecrypted_Cached = 0;
			Pgm2HasDecryptedKov3Module_Cached = 0;

			if (Pgm2ArmROMEncrypted && Pgm2ArmROM)
				memcpy(Pgm2ArmROM, Pgm2ArmROMEncrypted, Pgm2ArmROMLen);
			if (Pgm2HasDecryptedKov3Module) {
				pgm2DecryptKov3Module(Pgm2ModuleAddrXor, Pgm2ModuleDataXor);
				Pgm2HasDecryptedKov3Module_Cached = 1;
			}
			if (Pgm2HasDecrypted) {
				if (Pgm2ArmROM && Pgm2ArmROMLen > 0) {
					INT32 decryptLen = (Pgm2ArmROMFileLen > 0) ? Pgm2ArmROMFileLen : Pgm2ArmROMLen;
					pgm2_igs036_decrypt(Pgm2ArmROM, decryptLen, Pgm2EncryptTable, Pgm2DecryptWordOffset);
					Pgm2HasDecrypted_Cached = 1;
				}
			}
		}
    }

    if (pPgm2ScanCallback)
        pPgm2ScanCallback(nAction, pnMin);

    pgm2ScanDraw(nAction);

    return 0;
}
