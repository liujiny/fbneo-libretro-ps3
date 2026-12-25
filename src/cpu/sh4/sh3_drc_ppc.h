// SH3 integer block recompiler for the Xbox 360's big-endian PowerPC CPU.
// Included by sh4.cpp: the interpreter remains the authority for slow paths.
// Generated leaf functions use only volatile r0/r3-r12, CR0 and XER. No calls,
// stack frames, nonvolatile registers, or floating point state are involved.
#ifndef FBNEO_SH3_DRC_PPC_H
#define FBNEO_SH3_DRC_PPC_H

#if defined(LSB_FIRST) || (!defined(_XBOX) && !defined(__powerpc__))
#error The SH3 PPC recompiler requires a 32-bit big-endian PowerPC ABI
#endif
#ifdef _XBOX
#include <ppcintrinsics.h>
#elif defined(__PS3__)
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <malloc.h>
#include <sys/memory.h>
#if defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
#include "sh3_drc_fastmem_ps3.h"
#endif
/* Cell PPU has no mmap(); JIT code is heap allocated and made visible to the
 * instruction fetch unit with the PowerPC cache sequence. */
static inline void ps3_dcbst(void *p) { __asm__ __volatile__("dcbst 0,%0" :: "r"(p) : "memory"); }
static inline void ps3_icbi(void *p)  { __asm__ __volatile__("icbi 0,%0" :: "r"(p) : "memory"); }
static inline void ps3_sync(void)     { __asm__ __volatile__("sync" ::: "memory"); }
static inline void ps3_isync(void)    { __asm__ __volatile__("isync" ::: "memory"); }
static void ps3_clear_cache(void *begin, void *end)
{
 char *p = (char*)((uintptr_t)begin & ~(uintptr_t)127);
 for (; p < (char*)end; p += 128) ps3_dcbst(p);
 ps3_sync();
 p = (char*)((uintptr_t)begin & ~(uintptr_t)127);
 for (; p < (char*)end; p += 128) ps3_icbi(p);
 ps3_sync();
 ps3_isync();
}

/* Bring-up diagnostics: capped appends to a file on the HDD. FBNeo redefines
 * FILE as RFILE, so this uses the POSIX descriptor API directly.
 * Disabled completely when PS3_QUIET_FRAME_LOGS is enabled to avoid HDD stalls. */
static void sh3_drc_log(const char *fmt, ...)
{
#if defined(PS3_QUIET_FRAME_LOGS) && PS3_QUIET_FRAME_LOGS
 (void)fmt;
 return;
#else
 static int budget = 4000;
 char buf[192];
 va_list ap;
 int n, fd;
 if (budget <= 0) return;
 --budget;
 va_start(ap, fmt);
 n = vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
 va_end(ap);
 if (n <= 0) return;
 if (n > (int)sizeof(buf) - 2) n = (int)sizeof(buf) - 2;
 buf[n++] = '\n';
 fd = open("/dev_hdd0/tmp/fbneo-drc.log", O_WRONLY | O_CREAT | O_APPEND, 0666);
 if (fd < 0) return;
 if (write(fd, buf, (size_t)n) < 0) { }
 close(fd);
#endif
}

/* Per-block tracing is opt-in: /dev_hdd0/tmp/fbneo-drc-trace. The counters
 * below always log, so the budget is not spent on block noise. */
static int sh3_drc_trace_on(void)
{
#if defined(PS3_QUIET_FRAME_LOGS) && PS3_QUIET_FRAME_LOGS
 return 0;
#else
 static int on = -1;
 if (on < 0)
 {
  int fd = open("/dev_hdd0/tmp/fbneo-drc-trace", O_RDONLY);
  on = (fd >= 0) ? 1 : 0;
  if (fd >= 0) close(fd);
 }
 return on;
#endif
}

/* PPC64 ELFv1 function pointers carry a descriptor; a JIT entry is a raw code
 * address, so it must be entered with an explicit bctrl instead of a C call. */
/* Probe target: a real compiled C function, reached through the same
 * trampoline as generated code. Returns a recognisable value. */
static int sh3_drc_cfunc_probe(struct Sh3PpcState *st)
{
 (void)st;
 return 7;
}

/* Probe target inside the executable text segment, writable at runtime if the
 * loader honours an RWX text segment: the arena would live here. */
static UINT32 sh3_drc_text_rw[2]
 __attribute__((section(".text.sh3rw"), used)) = { 0u, 0u };

/* Probe target placed in the executable text segment (read-only). */
static const UINT32 sh3_drc_text_probe[2]
 __attribute__((section(".text.sh3probe"), used)) = { 0x38600001u, 0x4e800020u };

#ifndef SALVIA_CV1K_STAMP_PROBE
#define SALVIA_CV1K_STAMP_PROBE 0
#endif

typedef char Sh3Ps3PtrIs8Bytes[(sizeof(void*) == 8) ? 1 : -1];

static int sh3_ppc_enter(void *code, struct Sh3PpcState *st)
{
 int ret;
 int icount_in = st ? st->icount : 0;
 __asm__ __volatile__(
   "mtctr %1\n\t"
   "mr 3,%2\n\t"
   "ld 24,%3(3)\n\t"
   "ld 4,%4(3)\n\t"
   "cmpdi 4,0\n\t"
   "bne 1f\n\t"
   "mr 4,24\n\t"
   "1:\n\t"
   "lwz 22,%5(3)\n\t"
#if SALVIA_CV1K_STAMP_PROBE
   "ld 20,%6(3)\n\t"
#endif
   "li 25,1\n\t"
   "bctrl\n\t"
   "mr %0,3\n\t"
   "stw 22,%5(%2)\n\t"
   : "=&r"(ret)
   : "r"(code), "b"(st),
     "i"(offsetof(struct Sh3PpcState, ram_base)),
     "i"(offsetof(struct Sh3PpcState, fastmem_base)),
     "i"(offsetof(struct Sh3PpcState, icount)),
     "i"(offsetof(struct Sh3PpcState, code_stamp))
   : "r0", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12",
     "r14", "r15", "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25",
     "lr", "ctr", "cr0", "xer", "memory");
 if (st) st->total += (icount_in - st->icount);
 return ret;
}

static inline int sh3_ppc_call(int (*entry)(struct Sh3PpcState*), struct Sh3PpcState *st, void *dyn_ic_base = NULL)
{
 int ret;
 int icount_in = st->icount;
 void *code = (void*)entry;
 __asm__ __volatile__(
   "mtctr %1\n\t"
   "mr 3,%2\n\t"
   "ld 24,%4(3)\n\t"
   "ld 4,%5(3)\n\t"
   "cmpdi 4,0\n\t"
   "bne 1f\n\t"
   "mr 4,24\n\t"
   "1:\n\t"
   "lwz 22,%6(3)\n\t"
#if SALVIA_CV1K_STAMP_PROBE
   "ld 20,%7(3)\n\t"
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
   "mr 23,%3\n\t"
#endif
   "li 25,1\n\t"
   "bctrl\n\t"
   "mr %0,3\n\t"
   "stw 22,%6(%2)\n\t"
   : "=&r"(ret)
   : "r"(code), "b"(st), "r"(dyn_ic_base),
     "i"(offsetof(struct Sh3PpcState, ram_base)),
     "i"(offsetof(struct Sh3PpcState, fastmem_base)),
     "i"(offsetof(struct Sh3PpcState, icount)),
     "i"(offsetof(struct Sh3PpcState, code_stamp))
   : "r0", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12",
     "r14", "r15", "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25",
     "lr", "ctr", "cr0", "xer", "memory");
 st->total += (icount_in - st->icount);
 return ret;
}

#else
#include <sys/mman.h>
#endif

// Arena size override, so the host differential harness can select an arena
// size from otherwise identical sources. Overflow runs the full reset in
// compile(), which discards every compiled block and makes the guest rebuild
// its whole native working set through the interpreter fallback.
//
// The 131072-entry table removes the set conflicts that made the arena fill
// up, so the measured knee is now 20 MiB: the host sweep recorded the same
// 43214 rebuilds and the same 17 MiB high-water mark at 20, 24, 32 and 64 MiB,
// while 16 MiB already regressed to 58511 rebuilds. On a 512 MiB console the
// arena is a static array in .bss, and the Xenos compositor still has to find
// room for its atlas, so the arena is pinned to the knee instead of the cap.
#ifndef SH3_PPC_CACHE_BYTES
#if defined(__PS3__)
#define SH3_PPC_CACHE_BYTES (8 * 1024 * 1024)
#else
#define SH3_PPC_CACHE_BYTES (32 * 1024 * 1024)
#endif
#endif

#if defined(__PS3__)
/* LV2 executes only the loaded image's text pages, and allows them to be
 * written at run time despite the R-E segment flags, so the code cache lives
 * in .text. Nothing in an RW segment (heap, sys_memory_allocate) is executable
 * on this firmware; PCSX3-ReARMed documents the same finding. */
static UINT32 sh3_drc_text_arena[SH3_PPC_CACHE_BYTES / 4]
 __attribute__((aligned(4096), section(".text"), used));
#endif

#if defined(__PS3__)
extern unsigned sh3_dbg_compiles, sh3_dbg_resets, sh3_dbg_invalidates;
#endif

// How many instructions past a delayed conditional's delay slot the fused
// fall-through may still absorb before the block ends. Absorbing the whole
// straight-line run duplicates that run into every predecessor: the console
// image measured +61% generated words, +55-80% budget-boundary interpreter
// steps and a worse tail for the -16.5% of entries the fusion removed. The
// 2026-10-10 console A/B re-ran the uncapped version against the 32 MiB arena
// (which does remove the arena pressure: 63.6% instead of 99.9%) and found the
// cost that survives it -- a fused block no longer fits the remaining slice
// budget, so the outer loop bails, interprets one instruction and re-enters:
// +73% chained dispatcher invocations per frame, worth more than the entries
// the fusion removes. This keeps the first few instructions, which is where
// the saved entries are. 0 restores the pre-fusion behaviour.
#ifndef SALVIA_CV1K_FUSE_CAP
#define SALVIA_CV1K_FUSE_CAP 3
#endif

// Number of block-table entries, four ways per set. The original 32768-entry
// table thrashing on set conflicts was measured as the dominant rebuild cause
// on CV1000; the override lets host differential tests size it from identical
// sources.
#ifndef SH3_PPC_TABLE_SIZE
#ifdef __PS3__
#define SH3_PPC_TABLE_SIZE 32768
#else
#define SH3_PPC_TABLE_SIZE 131072
#endif
#endif

// Arena sector size. The code arena is a ring of sectors and a block never
// straddles a sector boundary, so reusing a sector can be made safe by
// invalidating exactly the block-table slots that were compiled into it — a
// bounded cost — instead of discarding every compiled block in the cache.
// 1 MiB keeps the alignment waste (at most MAX_WORDS per sector) under 1% and
// the slot map that makes the invalidation cheap at TABLE_SIZE bytes.
#ifndef SH3_PPC_SECTOR_BYTES
#define SH3_PPC_SECTOR_BYTES (1024 * 1024)
#endif

namespace Sh3Ppc {
enum { CACHE_BYTES = SH3_PPC_CACHE_BYTES, TABLE_SIZE = SH3_PPC_TABLE_SIZE, WAYS = 4, CACHE_SETS = TABLE_SIZE / WAYS,
       CACHE_WORDS = CACHE_BYTES / 4, MAX_INSNS = 32, MAX_WORDS = 4096, HOST_REGS = 12 };
// One sector, or the whole arena when a test override makes it smaller.
enum { SECTOR_WORDS = (SH3_PPC_SECTOR_BYTES >= SH3_PPC_CACHE_BYTES) ? CACHE_WORDS : SH3_PPC_SECTOR_BYTES / 4,
       SECTOR_COUNT = (CACHE_WORDS + SECTOR_WORDS - 1) / SECTOR_WORDS };
// Host general registers used by the generated code: r3 is the state pointer,
// r4 keeps fastmem_base (if active) or registered ram_base (preloaded on PS3),
// r5..r10 and r14..r19 are the 12 cached guest register slots, r20 holds the
// resident code_stamp base, r21 carries the intra-block JIT T COPY bit across
// CR0 clobbers, r22 holds resident icount (committed once on exit to dispatcher
// with total fixup), r23 holds DYN_IC base, r24 holds host ram_base, r25 holds
// constant 1 for mark_store, and r11/r12/r0 are address/immediate scratch.
enum {
 RAM_BASE_REG = 4, STAMP_BASE_REG = 20, T_COPY_REG = 21,
 ICOUNT_REG = 22, DYN_IC_BASE_REG = 23, HOST_RAM_BASE_REG = 24, CONST_ONE_REG = 25
};
// Level 1 COLD SPLIT: 32 KiB bidirectional sub-windows inside each 1 MiB sector.
// Hot code grows upward from win_start (16 B aligned); cold exits + shared tail
// grow downward from win_end. 8160 words = 32,640 B < +32,764 B max bc +BD
// displacement (and 128 B aligned: 255 Cell PPE L1I lines).
enum { WIN_WORDS = 8160, MAX_COLD_WORDS = 2048 };
static const int SLOT_REG[HOST_REGS] = { 5, 6, 7, 8, 9, 10, 14, 15, 16, 17, 18, 19 };
static const signed char REG_TO_SLOT[32] = {
 -1, -1, -1, -1, -1,  0,  1,  2,  3,  4,  5, -1, -1, -1,
  6,  7,  8,  9, 10, 11, -1, -1, -1, -1, -1, -1, -1, -1,
 -1, -1, -1, -1
};
enum { G_SR = 16, G_MACL, G_MACH, G_PR, G_GBR };
#define SO(field) ((int)offsetof(Sh3PpcState, field))

#include "sh3_drc_block.h"
// Four tags share one cache line. Separate metadata keeps misses from
// touching four instruction snapshots. Round-robin eviction runs on misses.
struct Lookup { UINT32 tag[WAYS]; unsigned next; };
static Lookup *lookup;
static Block *blocks;
// Shadow dispatch record (docs/optimization/2026-10-10-cv1k-link-gate.md): one
// copy of a block's record per set index, keyed there by the pc it describes.
// The dispatcher writes it whenever it resolves a record the slow way and reads
// it at the head of the next entry to the same pc, so the fast path makes the
// same checks the slow path makes -- tag, fetch page, read map, snapshot
// comparison -- against a table a fraction of the record's size. Carrying the
// snapshot is what keeps this from needing a store-side signal: the copy never
// claims the bytes are unchanged, it compares them.
//
// The one thing a copy cannot see for itself is the arena handing the code's
// sector out again, which is the only way generated code is ever freed, so it
// carries the sector's generation from the moment it was taken.
// 0 disables the whole mechanism, fast path and bookkeeping.
#ifndef SALVIA_CV1K_SHADOW
#define SALVIA_CV1K_SHADOW 1
#endif
// Whether the fast path also fetches the copy that will answer the successor.
// The fetch is a hint and decides nothing, so this knob trades a few dispatch
// instructions for a hidden miss rather than any behaviour.
#ifndef SALVIA_CV1K_SHADOW_TOUCH
#define SALVIA_CV1K_SHADOW_TOUCH 1
#endif
#if SALVIA_CV1K_SHADOW
// One entry per set index, padded to the console's 128-byte cache line: then a
// whole copy is one line, one miss and one dcbt, where the record it replaces
// costs two record lines plus the set line. The padding is not decoration --
// every offset above it is inside the first line on purpose.
#if defined(__PS3__)
// On PS3 LP64, all user/heap/.text pointers fit in 32 bits (< 0xE0000000).
// Storing source/entry as UINT32 keeps Shadow at an exact 128-byte Cell cache line
// (down from 144 bytes, eliminating cross-line splits on every shadow hit).
struct Shadow {
 UINT32 pc;
 UINT32 source;
 UINT32 entry;
 UINT16 words, cycles;
 UINT8 check_read_map;
 UINT8 sector;
 UINT8 reason;
 UINT8 stores;
 UINT32 epoch;
 UINT32 next_pc;
 UINT16 original[MAX_INSNS + 1];
 UINT8 pad[128 - 28 - (MAX_INSNS + 1) * 2];
};
typedef char ShadowIsOneCacheLine[(sizeof(Shadow) == 128) ? 1 : -1];
static inline bool sh3_shadow_source_eq(const Shadow &s, const UINT16 *src) {
 return s.source == (UINT32)(uintptr_t)src;
}
static inline int (*sh3_shadow_entry(const Shadow &s))(Sh3PpcState*) {
 return (int (*)(Sh3PpcState*))(uintptr_t)s.entry;
}
static inline void sh3_shadow_set_ptrs(Shadow &s, const UINT16 *src, int (*ent)(Sh3PpcState*)) {
 s.source = (UINT32)(uintptr_t)src;
 s.entry  = (UINT32)(uintptr_t)ent;
}
#else
struct Shadow {
 UINT32 pc;
 const UINT16 *source;
 int (*entry)(Sh3PpcState*);
 UINT16 words, cycles;
 UINT8 check_read_map;
 UINT8 sector;
 UINT8 reason;
 UINT8 stores;
 UINT32 epoch;
 // The successor this pc was last seen to run into. Written after the call,
 // read only to prefetch the copy that will answer it, so a stale value costs
 // one fetch and nothing else -- the prefetch is a hint, not a validity test.
 UINT32 next_pc;
 UINT16 original[MAX_INSNS + 1];
 UINT8 pad[128 - 28 - (MAX_INSNS + 1) * 2];
};
// The 32-bit record must be one console cache line; the host fixture builds
// 64-bit and does not model that line.
typedef char ShadowIsOneCacheLine[(sizeof(void*) != 4 || sizeof(Shadow) == 128) ? 1 : -1];
static inline bool sh3_shadow_source_eq(const Shadow &s, const UINT16 *src) {
 return s.source == src;
}
static inline int (*sh3_shadow_entry(const Shadow &s))(Sh3PpcState*) {
 return s.entry;
}
static inline void sh3_shadow_set_ptrs(Shadow &s, const UINT16 *src, int (*ent)(Sh3PpcState*)) {
 s.source = src;
 s.entry  = ent;
}
#endif
static Shadow *shadow;
#if defined(_XBOX)
// dcbt r0,r3: inline prefetch using the XDK compiler intrinsic, avoiding naked function call/blr overhead.
static inline void sh3_touch_line(const void *line)
{
 __dcbt(0, line);
}
#elif defined(__GNUC__) && (defined(__powerpc__) || defined(__ppc__))
static inline void sh3_touch_line(const void *line)
{
 __asm__ volatile ("dcbt 0, %0" : : "r"(line));
}
#endif
// The generation of each arena sector: bumped every time the ring hands one
// out again, which is what drops the records and the code that named it.
static UINT32 sector_epoch[SECTOR_COUNT];
#endif
#if SALVIA_CV1K_LINK_PROBE
// One byte per lookup set, set by the dispatcher the first time a sampled
// lookup reads that set. A set is 20 bytes, so the count of touched sets at
// report time is the footprint the set array asks of the cache -- the lines a
// successor fast path would stop reading. Diagnostics only.
static UINT8 lookup_touched[CACHE_SETS];
#endif
#if SALVIA_CV1K_LINK_PROBE >= 2
// Gate probe for a block link (docs/optimization/2026-10-10-cv1k-link-gate.md).
// Two tables model where a link would live -- in the predecessor's block-table
// record, or in a compact table indexed by hash(pc) with collisions -- and a
// third pair of bitmaps measures the cache footprint each record layout asks
// for. Diagnostics only: no dispatcher decision reads any of this.
struct LinkProbe {
 UINT32 pc;
 // The fetch page is a host pointer, so it is compared at pointer width: the
 // host fixture builds 64-bit and the console 32-bit.
 uintptr_t page;
 unsigned slot, sector;
};
static LinkProbe lp_rec[TABLE_SIZE];
static LinkProbe lp_set[CACHE_SETS];
// The shadow-record model: the same table shape as lp_set but filled with the
// entry that is being resolved rather than with the successor of an earlier
// one, which is how a one-way copy of the record would behave.
static LinkProbe lp_shadow[CACHE_SETS];
// Every fill and every check below masks the set index with this, so a smaller
// table behaves exactly like a smaller table would: same eviction, same
// collisions. Sweeping it is what sizes the link table.
#ifndef SALVIA_CV1K_LINK_MASK
#define SALVIA_CV1K_LINK_MASK 32767u
#endif
enum { LP_SET_MASK = ((unsigned)SALVIA_CV1K_LINK_MASK < CACHE_SETS) ? (unsigned)SALVIA_CV1K_LINK_MASK : (unsigned)(CACHE_SETS-1) };
// Distinct 64-byte lines touched, keyed by the line each layout would put the
// record in. `HOT_BYTES` is the hot/snapshot split's hot part.
enum { LP_HOT_BYTES = 16, LP_HOT_LINES = (TABLE_SIZE * LP_HOT_BYTES) / 64,
       LP_REC_LINES = (TABLE_SIZE * 84 + 63) / 64, LP_SRC_LINES = 0x1000000 / 64 };
static UINT8 lp_hot_line[LP_HOT_LINES];
static UINT8 lp_rec_line[LP_REC_LINES];
static UINT8 lp_src_line[LP_SRC_LINES];
#endif
// Which arena sector each block-table slot was compiled into, or 0xFF when the
// slot holds no generated code. Sectors are reused in order, so reusing one
// only has to drop the slots that name it; without this map the cache would
// have to scan every record's embedded entry pointer on each reuse.
static UINT8 *slot_sector;
// How many guest stores the block in each slot emitted. A diagnostic array, not
// part of the dispatch contract: the dispatcher reads it only in work-sampled
// builds, and only to weigh the cost a store-side invalidation signal would add
// to every generated store.
static UINT8 *slot_stores;
static unsigned sh3_block_stores;
// Write stamps: one byte per 64-byte line of the registered RAM window,
// indexed by the line's byte offset inside that window (so the external
// aliases of CV1000's RAM, and the folded mirror of an 8 MiB backing in a
// 16 MiB span, all land on the one line they share). 0 means "no store has
// written this line since the dispatcher last proved the block that owns it
// still matches its source", and that is what lets the dispatcher skip the
// source comparison -- and, later, what can let a block jump straight into an
// already validated successor. Every writer that can change compiled bytes
// sets it: generated stores inline (five words, see Compiler::mark_store) and
// the interpreter's WB/WW/WL through stamp_mark(), which is also the DMAC's
// and the cheat path's write route. State loads, mapping changes and the
// arena's sector reuse drop the records they affect and clear the table.
#ifndef SALVIA_CV1K_STAMP_PROBE
#define SALVIA_CV1K_STAMP_PROBE 0
#endif
#if SALVIA_CV1K_STAMP_PROBE
// On PS3, CV1000 RAM is at most 16 MiB (2^18 64-byte lines = 256 KiB), which fits
// entirely inside the PPE's 512 KiB L2 cache instead of spending 8 MiB of XDR.
#if defined(__PS3__)
enum { STAMP_SHIFT = 6, STAMP_INDEX_BITS = 18, STAMP_LINES = 1u << STAMP_INDEX_BITS };
#else
enum { STAMP_SHIFT = 6, STAMP_INDEX_BITS = 23, STAMP_LINES = 1u << STAMP_INDEX_BITS };
#endif
static UINT8 *code_stamp;
#endif
// Chain probe. A dispatcher chain validates every block as it enters it, so as
// long as no guest store has run since the chain started, every block in the
// chain is still valid and a successor could be entered without revalidating.
// This flag is what a chain-scoped link would test: generated stores set it,
// the dispatcher clears it once per chain call and counts how many entries ran
// with it still clear. No stamps, no per-store index arithmetic: the address is
// a literal because the object is static and lives as long as the process.
#ifndef SALVIA_CV1K_CHAIN_PROBE
#define SALVIA_CV1K_CHAIN_PROBE 0
#endif
#if SALVIA_CV1K_CHAIN_PROBE
static UINT32 sh3_chain_dirty;
#endif
#if defined(__PS3__) && defined(__PSL1GHT__)
/* PSL1GHT uses LP64 (sizeof(void*) == 8), while PS3 LV2 user addresses always
 * fit in the low 31 bits (< 0x80000000). Pointer loads from Sh3PpcState and
 * MemMapR/W use load_ptr() (ld) and ldx with 8-byte stride. */
typedef char PointerAbiMustBe32Or64Ps3[(sizeof(void*) == 4 || sizeof(void*) == 8) ? 1 : -1];
#else
typedef char PointerAbiMustBe32Bits[(sizeof(void*) == 4) ? 1 : -1];
#endif
static UINT32 *code;
static unsigned used;
static unsigned cur_sector;
static unsigned win_start, win_hot, win_cold, win_end;
static bool failed;
#if SALVIA_CV1K_SHADOW
// The arena sector a compiled entry lives in. Entries always come out of the
// arena, so this is exact there; the fold only keeps the host fixtures, which
// hand the dispatcher synthetic entry pointers of their own, in range.
static unsigned arena_sector_of(int (*entry)(Sh3PpcState*))
{
 return (unsigned)((((uintptr_t)entry - (uintptr_t)code) / sizeof(UINT32) / SECTOR_WORDS) &
   (unsigned)(SECTOR_COUNT - 1));
}
#endif
// Board-declared data RAM. Registration verifies every page, including the
// optional read-handler mirror. Mapping/handler changes revoke this contract
// and flush generated code before any embedded host pointer can be reused.
struct RamWindow {
 UINT8 *base;
 UINT32 start, span, mask, watch;
 int span_bits, backing_bits;
};
static RamWindow ram_window;
/* Page tables are not used: the measured direct path is cheaper as arithmetic
 * on the in-order PPE, where an extra dependent load costs more than the four
 * integer ops it replaces (see the 2026-11-02 A/B in the handover docs).
 * The hook stays so mapping changes still have one place to reset state. */
static void rebuild_page_tables()
{
 sh3_ppc_state.drc_watch_ptr = 0;
}

#ifdef _XBOX
// The XEX's static data is executable, as used by the existing PPC cores.
// XPhysicalAlloc and the CRT heap must not be used for generated instructions.
static __declspec(align(128)) UINT32 xbox_code[CACHE_BYTES / 4];
static __declspec(naked) void invalidate_line(int offset, const void *base)
{
 __asm { icbi r3, r4 }
 __asm { blr }
}
#endif

static void sync_code(UINT32 *begin, UINT32 *end)
{
#ifdef _XBOX
 char *p = (char*)((uintptr_t)begin & ~(uintptr_t)127);
 for (; p < (char*)end; p += 128) __dcbst(0, p);
 __sync();
 p = (char*)((uintptr_t)begin & ~(uintptr_t)127);
 for (; p < (char*)end; p += 128) invalidate_line(0, p);
 __sync();
 __emit(0x4c00012c); // isync
#elif defined(__PS3__)
 ps3_clear_cache(begin, end);
#else
 __builtin___clear_cache((char*)begin, (char*)end);
#endif
}

#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
#include "sh3_drc_block_link.h"
#endif

static int reg_offset(int guest)
{
 if (guest < 16) return SO(r) + guest * 4;
 switch (guest) {
  case G_SR: return SO(sr); case G_MACL: return SO(macl);
  case G_MACH: return SO(mach); case G_PR: return SO(pr);
  default: return SO(gbr);
 }
}

// A cached guest register. Guest writes are stored straight through to the
// architectural register file, so a slot is always a *read* of what memory
// already holds: no exit or completion has to snapshot anything, and the
// generated block carries one store per guest write instead of one per dirty
// slot at every guard exit. Exits run on under 1% of block entries, so
// deferring the stores would only move them off the disassembled hot path,
// not out of the block; measured static output drops by about a tenth.
struct Slot { int guest, age; bool locked; };
struct BlockExit {
 UINT16 branches[8];
 int count, cycles;
 UINT32 pc, target;
 bool delay_slot, conditional;
 UINT8 delay_target_mode; // 0 = already in SO(pc), 1 = static `target`, 2 = dynamic in T_COPY_REG (r21)
 unsigned service_opcode;
};
struct CodeWriteCheck { UINT32 *compare; unsigned size; };
// Compile-time accounting of emitted words per phase. The emitter runs only on
// compilation, so counting here costs nothing at frame time and is available on
// both host and console. Averages per compiled block say where the generated
// code actually goes.
enum { CAT_BODY=0, CAT_MEMADDR, CAT_MEMGUARD, CAT_MEMACCESS, CAT_COMPLETE, CAT_EXIT, CAT_COUNT };
/* Diagnostic: dump the first blocks' generated code so a PPC disassembler can
 * be pointed at real output. Enabled by /dev_hdd0/tmp/fbneo-dump-blocks. */
static void sh3_dump_block(UINT32 pc, const UINT32 *code, int words)
{
#if defined(__PS3__) && (!defined(PS3_QUIET_FRAME_LOGS) || !PS3_QUIET_FRAME_LOGS)
 static int fd = -1;
 static unsigned n = 0;
 if (fd == -2 || n >= 60) return;
 if ((pc & 0xff000000u) != 0x0c000000u) return; // game code in RAM only
 if (fd < 0) {
  fd = open("/dev_hdd0/tmp/fbneo-dump-blocks", O_RDONLY);
  if (fd < 0) { fd = -2; return; }
  close(fd);
  fd = open("/dev_hdd0/tmp/fbneo-blocks.bin", O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0) { fd = -2; return; }
 }
 {
  UINT32 hdr[2]; hdr[0] = pc; hdr[1] = (UINT32)words;
  if (write(fd, hdr, sizeof(hdr)) == (ssize_t)sizeof(hdr))
   if (write(fd, code, (size_t)words * 4) == (ssize_t)((size_t)words * 4)) ++n;
 }
#else
 (void)pc; (void)code; (void)words;
#endif
}

static unsigned long long sh3_gen_words[CAT_COUNT];
static unsigned long long sh3_gen_blocks;
// Why the block that is being compiled ended. Buckets 0..5 are the classes the
// earlier histogram showed; 6 and 7 split the delayed conditionals by whether
// the block could instead have continued through the delay slot into the
// fall-through, which is what the emitter already does for non-delayed
// conditionals: the delay instruction must compile, must not modify T (the
// branch's condition is evaluated before the delay slot executes) and must not
// be one of the memory forms that add guard exits.
enum { END_WINDOW=0, END_JUMP_REL, END_JUMP_INDIRECT, END_BRANCH_DELAYED, END_SELF_LOOP, END_UNSUPPORTED,
       END_DELAYED_ELIGIBLE, END_DELAYED_INELIGIBLE, END_REASON_COUNT };
static unsigned sh3_block_end_reason;
extern unsigned sh3_dbg_end_reason[8];
extern unsigned sh3_dbg_total_blocks;
// Conservative "the delay slot cannot disturb the branch decision or add a
// guard exit" predicate: register moves, immediates, extracts, multiplies,
// PR/MACH/MACL/GBR transfers. Anything touching T (add/sub/logic/shift/negate/
// cmp/div/dt), any memory access (guards) and the control transfers stay out.
static bool delay_slot_eligible(UINT16 op)
{
 switch (op & 0xf00f) {
  case 0x6000: case 0x6001: case 0x6002: case 0x6003: return true; // MOV/MOV.B/MOV.W/MOV.L Rm,Rn
  case 0x6007: case 0x6008: case 0x6009: case 0x600a: case 0x600b: case 0x600c: case 0x600d: case 0x600e: case 0x600f: return true; // NOT/SWAP/NEGC/NEG/EXTU/EXTS
  case 0x0007: return true; // MUL.L
  case 0x0029: return true; // MOVT
  case 0x3005: case 0x300d: return true; // DMULU.L / DMULS.L
  case 0x300c: case 0x3008: return true; // ADD/SUB Rm,Rn
  case 0x2008: case 0x2009: case 0x200a: case 0x200b: case 0x200c: return true; // TST/AND/XOR/OR/CMPSTR Rm,Rn
  case 0x200e: case 0x200f: return true; // MULU.W/MULS.W Rm,Rn
  case 0x400c: case 0x400d: return true; // SHAD/SHLD Rm,Rn
 }
 switch (op & 0xf0ff) {
  case 0x0002: return true; // STC SR
  case 0x0012: case 0x401e: return true; // STC/LDC GBR
  case 0x000a: case 0x001a: case 0x002a: return true; // STS MACH/MACL/PR
  case 0x400a: case 0x401a: case 0x402a: return true; // LDS MACH/MACL/PR
  case 0x4000: case 0x4001: case 0x4004: case 0x4005: // SHLL/SHLR/ROTL/ROTR
  case 0x4008: case 0x4009: case 0x4018: case 0x4019: case 0x4028: case 0x4029: // SHLL2/SHLR2/SHLL8/SHLR8/SHLL16/SHLR16
  case 0x4020: case 0x4021: return true; // SHAL/SHAR
 }
 if (op == 0x0009) return true; // NOP
 if ((op & 0xf000) == 0x7000) return true; // ADD #imm,Rn
 if ((op & 0xf000) == 0xe000) return true; // MOV #imm,Rn
 return false;
}

// Static staging buffers for Level 1 COLD SPLIT (kept off PPU thread stack).
static UINT32 drc_hot_buf[MAX_WORDS];
static UINT32 drc_cold_buf[MAX_COLD_WORDS];

struct Compiler {
 UINT32 *hot_buf_ptr, *cold_buf_ptr;
 UINT32 *start, *out;
 unsigned hot_words_len;
 bool in_cold, overflowed;
 UINT32 pc, source_begin, block_pc;
 int cat;
 unsigned long long cat_words[CAT_COUNT];
 Slot slots[HOST_REGS];
 int clock, cycles, exit_count, write_check_count;
 // Highest cycle cost any native path through this block reaches. An
 // out-of-line taken edge (below) can cost more than the fall-through that
 // follows it, and the dispatcher admits the block on its worst path.
 int max_taken;
 // A watched read may need separate general, service and mirror guards.
 BlockExit exits[MAX_INSNS*3];
 UINT16 exit_off[MAX_INSNS*3];
 CodeWriteCheck write_checks[MAX_INSNS];
 bool ended, folded_slot, in_delay_slot;
 // Fused fall-through budget: instructions still allowed to be absorbed after
 // a delayed conditional, and whether a fusion is in progress at all.
 bool fuse_active; int fuse_left;
 // Every guard exit and the block's own completion end with the same
 // "publish pc/ppc, charge the guest cycles, return to the dispatcher"
 // sequence. Emit it once per block instead of once per exit: each caller
 // jumps to it with the pc value in r0, the cycles in r12 and the dispatcher
 // result code in r5, all of which are dead once the cached guest registers
 // have been written back. Exits are cold, so the extra branch costs nothing
 // on the hot path; what it removes is a large share of the emitted words.
 struct BranchRef { UINT16 off; UINT8 in_cold; };
 BranchRef tail_guard_pc_jump[MAX_INSNS*3+4], tail_guard_nopc_jump[MAX_INSNS*3+4];
 BranchRef tail_done_pc_jump[MAX_INSNS*3+4], tail_done_nopc_jump[MAX_INSNS*3+4], tail_done_ret1_jump[MAX_INSNS*3+4];
 int tail_guard_pc_jumps, tail_guard_nopc_jumps;
 int tail_done_pc_jumps, tail_done_nopc_jumps, tail_done_ret1_jumps;
 int tail_guard_pc_off, tail_guard_nopc_off;
 int tail_done_pc_off, tail_done_nopc_off, tail_done_ret1_off, tail_entry_off;
 int dyn_ic_off;
 bool fastmem_active;
 UINT8 delay_target_mode;
 UINT32 delay_static_target;
 enum TState { T_UNKNOWN = 0, T_ZERO, T_ONE, T_CR0, T_COPY };
 int t_state, t_cr0_bit;
 bool t_cr0_set, tcopy_arm;
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
 struct PendingFmSite { UINT16 hot_off; int exit_idx; UINT32 guest_pc; };
 PendingFmSite pending_fm[MAX_INSNS * 2];
 int pending_fm_count;
 UINT32 exit_addr[MAX_INSNS * 3];
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
 struct PendingLink { UINT16 patch_off; UINT8 in_cold; UINT8 bail_mode; UINT16 cost; UINT32 target_pc; };
 PendingLink pending_links[MAX_INSNS + 8];
 int pending_link_count;
 struct ConstExit { UINT16 patch_off; UINT8 in_cold; UINT8 bail_mode; UINT16 cost; UINT32 target_pc; UINT16 cold_off; };
 ConstExit const_exits[MAX_INSNS + 8];
 int const_exit_count;
#endif

 Compiler(UINT32 *hot_dest, UINT32 *cold_dest, UINT32 address, const UINT16 *source)
  : hot_buf_ptr(hot_dest), cold_buf_ptr(cold_dest), start(hot_dest), out(hot_dest),
    hot_words_len(0), in_cold(false), overflowed(false),
    pc(address), block_pc(address), clock(0), cycles(0), exit_count(0), write_check_count(0),
    max_taken(0), ended(false), folded_slot(false), in_delay_slot(false),
    fuse_active(false), fuse_left(0),
    tail_guard_pc_jumps(0), tail_guard_nopc_jumps(0),
    tail_done_pc_jumps(0), tail_done_nopc_jumps(0), tail_done_ret1_jumps(0),
    tail_guard_pc_off(-1), tail_guard_nopc_off(-1),
    tail_done_pc_off(-1), tail_done_nopc_off(-1), tail_done_ret1_off(-1), tail_entry_off(-1),
    dyn_ic_off(-1), fastmem_active(false), delay_target_mode(0u), delay_static_target(0u),
    t_state(T_UNKNOWN), t_cr0_bit(2), t_cr0_set(true), tcopy_arm(false)
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
  , pending_fm_count(0)
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  , pending_link_count(0), const_exit_count(0)
#endif
 {
  source_begin = (UINT32)(uintptr_t)source;
  cat = CAT_BODY;
  for (int i = 0; i < CAT_COUNT; i++) cat_words[i] = 0;
  for (int i = 0; i < HOST_REGS; i++) {
   slots[i].guest = -1; slots[i].age = 0;
   slots[i].locked = false;
  }
  // Keep fastmem_base (if active) or registered ram_base in r4 for the whole block.
  cat = CAT_MEMADDR;
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
  fastmem_active = (g_sh3_fm.ready != 0 && sh3_ppc_state.fastmem_base != NULL && ram_window.base != NULL);
  // On PS3, r4 (fastmem_base or ram_base), r20 (code_stamp), r22 (icount),
  // r23 (sh3_dyn_ic), r24 (ram_base), and r25 (const 1) are preloaded once by
  // sh3_ppc_call() and preserved across every static link & DYN_IC chain.
#elif defined(__PS3__)
  // On PS3 without fastmem, r4 (ram_base) is preloaded by sh3_ppc_call().
#else
  load_ptr(RAM_BASE_REG, SO(ram_base));
#endif
#if SALVIA_CV1K_STAMP_PROBE && !defined(__PS3__)
  load_ptr(STAMP_BASE_REG, SO(code_stamp));
#endif
  cat = CAT_BODY;
 }
 unsigned hot_used() const { return in_cold ? hot_words_len : (unsigned)(out - hot_buf_ptr); }
 unsigned cold_used() const { return in_cold ? (unsigned)(out - cold_buf_ptr) : 0u; }
 void emit(UINT32 x) {
  if (in_cold) {
   if (out >= cold_buf_ptr + MAX_COLD_WORDS) { overflowed = true; return; }
  } else {
   if (out >= hot_buf_ptr + MAX_WORDS) { overflowed = true; return; }
  }
  *out++ = x;
  ++cat_words[cat];
 }
 // Attribute every word emitted inside the scope to one phase.
 struct CatGuard {
  Compiler &c; int save;
  CatGuard(Compiler &owner, int k) : c(owner), save(owner.cat) { c.cat = k; }
  ~CatGuard() { c.cat = save; }
 };
 static UINT32 d(int op, int rt, int ra, int imm) {
  return ((UINT32)op << 26) | (rt << 21) | (ra << 16) | (imm & 0xffff);
 }
 static UINT32 x(int rt, int ra, int rb, int xo) {
  return 0x7c000000 | (rt << 21) | (ra << 16) | (rb << 11) | (xo << 1);
 }
 void load(int rt, int off) { emit(d(32, rt, 3, off)); }
 void load_ptr(int rt, int off) {
  if (sizeof(void*) == 8) emit(d(58, rt, 3, off & ~3)); // ld rt, off(r3)
  else emit(d(32, rt, 3, off));                        // lwz rt, off(r3)
 }
 void store(int rt, int off) { emit(d(36, rt, 3, off)); }
 void imm(int rt, UINT32 value) {
  if ((INT32)value >= -32768 && (INT32)value <= 32767) emit(d(14, rt, 0, value));
  else {
   emit(d(15, rt, 0, value >> 16));
   if (value & 0xffff) emit(d(24, rt, rt, value));
  }
 }
 void move(int dst, int src) { if (dst != src) emit(x(src, dst, src, 444)); }
 void addi(int dst, int src, int value) { emit(d(14, dst, src, value)); }
 void add(int dst, int a, int b) { emit(x(dst, a, b, 266)); }
 void sub(int dst, int a, int b) { emit(x(dst, b, a, 40)); }
 void logic(int dst, int a, int b, int xo) { emit(x(a, dst, b, xo)); }
 void rotate(int dst, int src, int sh, int mb, int me, bool insert = false) {
  emit(((UINT32)(insert ? 20 : 21) << 26) | (src << 21) | (dst << 16) |
       (sh << 11) | (mb << 6) | (me << 1));
 }
 void t_clobber_cr0() { if (t_state == T_CR0) t_state = T_UNKNOWN; }
 void cmp(int a, int b, bool uns = false) { t_clobber_cr0(); emit(x(0, a, b, uns ? 32 : 0)); }
 void cmpi(int a, int value, bool uns = false) { t_clobber_cr0(); emit(d(uns ? 10 : 11, 0, a, value)); }
 static bool mask8_contiguous(UINT32 m, int &mb, int &me) {
  if (!m || m > 255u) return false;
  UINT32 lsb = m & (0u - m);
  UINT32 top = m + lsb;
  if (top & (top - 1u)) return false;
  int lo_bit = 0, hi_bit = 0;
  while (((lsb >> lo_bit) & 1u) == 0u) ++lo_bit;
  while (((top >> (hi_bit + 1)) & 1u) == 0u) ++hi_bit;
  mb = 31 - hi_bit;
  me = 31 - lo_bit;
  return true;
 }
 static bool op_writes_t(UINT16 op) {
  if ((op & 0xff00) == 0xc800 || (op & 0xff00) == 0x8800) return true; // TST #imm, CMP/EQ #imm
  switch (op & 0xf00f) {
   case 0x600a: case 0x3004: case 0x2007: // NEGC, DIV1, DIV0S
   case 0x300e: // ADDC
   case 0x2008: case 0x200c: // TST, CMP/STR
   case 0x3000: case 0x3002: case 0x3003: case 0x3006: case 0x3007: // CMP/*
    return true;
   case 0x300a: // SUBC (n == m preserves SR.T)
    return ((op >> 8) & 15) != ((op >> 4) & 15);
  }
  switch (op & 0xf0ff) {
   case 0x4010: case 0x4011: case 0x4015: // DT, CMP/PZ, CMP/PL
   case 0x4024: case 0x4025: // ROTCL, ROTCR
   case 0x4000: case 0x4020: case 0x4001: case 0x4021: case 0x4004: case 0x4005: // SH*/ROT*
    return true;
  }
  return op == 0x0019 || op == 0x0008 || op == 0x0018; // DIV0U, CLRT, SETT
 }
 static bool op_preserves_cr0_no_t(UINT16 op) {
  if ((op & 0xf000) == 0xe000 || (op & 0xf000) == 0x7000) return true; // MOV #imm, ADD #imm
  if ((op & 0xff00) == 0xc700 || (op & 0xff00) == 0xc900 ||
      (op & 0xff00) == 0xca00 || (op & 0xff00) == 0xcb00) return true; // MOVA, AND/XOR/OR #imm
  switch (op & 0xf00f) {
   case 0x6003: case 0x6007: case 0x600b: case 0x600c: case 0x600d: case 0x600e: case 0x600f:
   case 0x6008: case 0x6009: case 0x300c: case 0x3008: case 0x2009: case 0x200a: case 0x200b:
   case 0x200d: case 0x3005: case 0x300d: case 0x0007: case 0x200e: case 0x200f:
    return true;
   case 0x300a: // SUBC Rn,Rn emits no cmp
    return ((op >> 8) & 15) == ((op >> 4) & 15);
  }
  switch (op & 0xf0ff) {
   case 0x0029: case 0x000a: case 0x001a: case 0x002a:
   case 0x400a: case 0x401a: case 0x402a: case 0x0002: case 0x0012: case 0x401e:
   case 0x4008: case 0x4018: case 0x4028: case 0x4009: case 0x4019: case 0x4029:
    return true;
  }
  return op == 0x0009 || op == 0x0028; // NOP, CLRMAC
 }
 static bool op_sets_cr0_for_t(UINT16 op) {
  if ((op & 0xff00) == 0xc800) return (op & 255u) != 0u; // TST #0 uses T_ONE
  if ((op & 0xff00) == 0x8800) return true; // CMP/EQ #imm
  switch (op & 0xf00f) {
   case 0x2008: case 0x200c: // TST, CMP/STR
   case 0x3000: case 0x3002: case 0x3003: case 0x3006: case 0x3007: // CMP/*
    return true;
  }
  switch (op & 0xf0ff) {
   case 0x4010: case 0x4011: case 0x4015: // DT, CMP/PZ, CMP/PL
    return true;
  }
  return false;
 }
 // Returns true if this T-writing op at `idx` feeds a later BT/BF/BT/S/BF/S
 // whose CR0 path is unavailable (either non-CR0 T producer or a CR0 clobber
 // intervenes), so copying r0 -> r21 avoids reloading/masking G_SR.
 static bool need_tcopy_after(const UINT16 *source, int idx, int available) {
  UINT16 wop = source[idx];
  if (!op_writes_t(wop)) return false;
  if (wop == 0x0008 || wop == 0x0018 || wop == 0x0019 || wop == 0xc800) return false; // T_ZERO/T_ONE
  if ((wop & 0xf00f) == 0x300a && ((wop >> 8) & 15) == ((wop >> 4) & 15)) return false; // SUBC Rn,Rn
  bool cr0_ok = op_sets_cr0_for_t(wop);
  for (int i = idx + 1; i < available; ++i) {
   UINT16 op = source[i];
   if ((op & 0xff00) == 0x8900 || (op & 0xff00) == 0x8b00 ||
       (op & 0xff00) == 0x8d00 || (op & 0xff00) == 0x8f00) {
    return !cr0_ok;
   }
   if (op_writes_t(op)) return false;
   if ((op & 0xf000) == 0xa000 || (op & 0xf000) == 0xb000 ||
       (op & 0xf0ff) == 0x0023 || (op & 0xf0ff) == 0x0003 ||
       (op & 0xf0ff) == 0x402b || (op & 0xf0ff) == 0x400b || op == 0x000b) {
    return false;
   }
   if (cr0_ok && !op_preserves_cr0_no_t(op)) cr0_ok = false;
  }
  return false;
 }
 UINT32 *branch(int bit, bool set) {
  UINT32 *p = out; emit(0x40000000 | ((set ? 12 : 4) << 21) | (bit << 16)); return p;
 }
 UINT32 *jump() { UINT32 *p = out; emit(0x48000000); return p; }
 void patch(UINT32 *p) { *p |= ((UINT32)((char*)out - (char*)p) & ((*p >> 26) == 18 ? 0x03fffffc : 0xfffc)); }
 void constant(int off, UINT32 value) { imm(0, value); store(0, off); }

 void unlock() { for (int i = 0; i < HOST_REGS; i++) slots[i].locked = false; }
 int reg(int guest, bool read = true) {
  int found = -1, oldest = 0x7fffffff;
  for (int i = 0; i < HOST_REGS; i++) {
   if (slots[i].guest == guest) { found = i; break; }
   if (!slots[i].locked && (slots[i].guest < 0 || slots[i].age < oldest)) {
    oldest = slots[i].guest < 0 ? -1 : slots[i].age; found = i;
   }
  }
  Slot &s = slots[found];
  int host = SLOT_REG[found];
  if (s.guest != guest) {
   s.guest = guest;
   if (read) load(host, reg_offset(guest));
  }
  s.age = ++clock; s.locked = true;
  return host;
 }
 // Called right after the value is produced in the slot register.
 void dirty(int host) { store(host, reg_offset(slots[REG_TO_SLOT[host]].guest)); }
 void charge(int count) {
#if defined(__PS3__)
  addi(ICOUNT_REG, ICOUNT_REG, -count);
#else
  load(11, SO(total)); addi(11, 11, count); store(11, SO(total));
  load(11, SO(icount)); addi(11, 11, -count); store(11, SO(icount));
#endif
 }
 void emit_const_link_exit(UINT32 target, int cost, UINT8 bail_mode) {
#if defined(__PS3__) && defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  if (const_exit_count < (MAX_INSNS + 8) && pending_link_count < (MAX_INSNS + 8) &&
      cost >= 0 && cost <= 32767) {
   UINT16 off = (UINT16)(in_cold ? (out - cold_buf_ptr) : (out - hot_buf_ptr));
   UINT8 ic = in_cold ? 1u : 0u;
   jump(); // 1-word branch: patched in finalize() -> cold_ce; patched on link -> link_stub
   ConstExit &ce = const_exits[const_exit_count++];
   ce.patch_off = off;
   ce.in_cold   = ic;
   ce.bail_mode = bail_mode;
   ce.cost      = (UINT16)cost;
   ce.target_pc = target;
   ce.cold_off  = 0;
   PendingLink &pl = pending_links[pending_link_count++];
   pl.patch_off = off;
   pl.in_cold   = ic;
   pl.bail_mode = bail_mode;
   pl.cost      = (UINT16)cost;
   pl.target_pc = target;
   return;
  }
#endif
  imm(0, target);
  imm(12, cost);
  tail_done_jump(bail_mode);
 }
 void finish(UINT32 next, int cost, int result, bool set_pc = true, bool linkable = false) {
  CatGuard catScope(*this, cat == CAT_EXIT ? CAT_EXIT : CAT_COMPLETE);
#if defined(__PS3__) && defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  if (linkable && set_pc && result == 1) {
   emit_const_link_exit(next, cost, SH3_LINK_BAIL_PC_PPC);
   return;
  }
#endif
  if (result == 1) {
   imm(0, next);
   imm(12, cost);
   tail_done_jump(set_pc ? 1u : 0u, next, linkable && set_pc, cost);
  } else {
   imm(0, next);
   imm(12, cost);
   imm(5, result);
   tail_guard_jump(set_pc);
  }
 }
 void tail_guard_jump(bool set_pc) {
  BranchRef ref;
  ref.off = (UINT16)(in_cold ? (out - cold_buf_ptr) : (out - hot_buf_ptr));
  ref.in_cold = in_cold ? 1u : 0u;
  jump();
  if (set_pc) {
   if (tail_guard_pc_jumps < MAX_INSNS*3+4) tail_guard_pc_jump[tail_guard_pc_jumps++] = ref;
   else overflowed = true;
  } else {
   if (tail_guard_nopc_jumps < MAX_INSNS*3+4) tail_guard_nopc_jump[tail_guard_nopc_jumps++] = ref;
   else overflowed = true;
  }
 }
 void tail_done_jump(UINT8 bail_mode, UINT32 link_target = 0, bool linkable = false, int cost = 0) {
  BranchRef ref;
  ref.off = (UINT16)(in_cold ? (out - cold_buf_ptr) : (out - hot_buf_ptr));
  ref.in_cold = in_cold ? 1u : 0u;
  jump();
  if (bail_mode == 1u) {
   if (tail_done_pc_jumps < MAX_INSNS*3+4) tail_done_pc_jump[tail_done_pc_jumps++] = ref;
   else overflowed = true;
  } else if (bail_mode == 0u) {
   if (tail_done_nopc_jumps < MAX_INSNS*3+4) tail_done_nopc_jump[tail_done_nopc_jumps++] = ref;
   else overflowed = true;
  } else {
   if (tail_done_ret1_jumps < MAX_INSNS*3+4) tail_done_ret1_jump[tail_done_ret1_jumps++] = ref;
   else overflowed = true;
  }
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  if (linkable && pending_link_count < (MAX_INSNS + 8)) {
   PendingLink &pl = pending_links[pending_link_count++];
   pl.patch_off = ref.off;
   pl.in_cold   = ref.in_cold;
   pl.bail_mode = bail_mode;
   pl.cost      = (UINT16)cost;
   pl.target_pc = link_target;
  }
#else
  (void)link_target; (void)linkable; (void)cost;
#endif
 }
 // Split guard/service tail (returns r5, skips last_block_entry) and completion
 // tail (hardcodes li r3,1 so completion exits drop `imm(5,1)`).
 void emit_tail() {
  CatGuard catScope(*this, CAT_EXIT);
  if (tail_guard_pc_jumps || tail_guard_nopc_jumps) {
   if (tail_guard_pc_jumps) {
    tail_guard_pc_off = (int)(out - cold_buf_ptr);
    store(0, SO(pc));
   }
   tail_guard_nopc_off = (int)(out - cold_buf_ptr);
   store(0, SO(ppc));
#if defined(__PS3__)
   sub(ICOUNT_REG, ICOUNT_REG, 12);
#else
   load(11, SO(total)); load(6, SO(icount));
   add(11, 11, 12); sub(6, 6, 12);
   store(11, SO(total)); store(6, SO(icount));
#endif
   move(3, 5);
   emit(0x4e800020); // blr
  }
  if (tail_done_pc_jumps || tail_done_nopc_jumps || tail_done_ret1_jumps) {
   if (tail_done_pc_jumps) {
    tail_done_pc_off = (int)(out - cold_buf_ptr);
    store(0, SO(pc));
   }
   if (tail_done_pc_jumps || tail_done_nopc_jumps) {
    tail_done_nopc_off = (int)(out - cold_buf_ptr);
    store(0, SO(ppc));
   }
   tail_done_ret1_off = (int)(out - cold_buf_ptr);
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
   // Cold unlinked completion back to dispatcher: record block hot_va for patching.
   tail_entry_off = (int)(out - cold_buf_ptr);
   emit(d(15, 11, 0, 0));
   emit(d(24, 11, 11, 0));
   store(11, SO(last_block_entry));
#endif
#if defined(__PS3__)
   sub(ICOUNT_REG, ICOUNT_REG, 12);
#else
   load(11, SO(total)); load(6, SO(icount));
   add(11, 11, 12); sub(6, 6, 12);
   store(11, SO(total)); store(6, SO(icount));
#endif
   imm(3, 1);
   emit(0x4e800020); // blr
  }
 }
 // Branch out of the straight-line fast path only when a guard fails.
 // All guards for one memory operation share an exit before that operation.
 int ensure_exit(unsigned service_opcode=0) {
  UINT8 dtm = in_delay_slot ? delay_target_mode : 0u;
  UINT32 dst = (in_delay_slot && dtm == 1u) ? delay_static_target : 0u;
  if (!exit_count || exits[exit_count-1].pc != pc || exits[exit_count-1].conditional ||
      exits[exit_count-1].service_opcode!=service_opcode || exits[exit_count-1].delay_slot!=in_delay_slot ||
      exits[exit_count-1].delay_target_mode != dtm || exits[exit_count-1].target != dst) {
   BlockExit &e = exits[exit_count++];
   e.count = 0; e.pc = pc; e.cycles = cycles;
   e.delay_slot = in_delay_slot;
   e.delay_target_mode = dtm;
   e.target = dst;
   e.conditional = false; e.service_opcode=service_opcode;
  }
  return exit_count - 1;
 }
 void guard(int bit, bool set, unsigned service_opcode=0) {
  CatGuard catScope(*this, CAT_MEMGUARD);
  int idx = ensure_exit(service_opcode);
  BlockExit &e = exits[idx];
  e.branches[e.count++] = (UINT16)(branch(bit, !set) - hot_buf_ptr);
 }
 // A distinct taken edge encodes the validated MOV.L in its return value.
 // Generated functions stay leaf functions; the dispatcher calls RL safely
 // through the normal C++ ABI, with all cached guest registers committed.
 void guard_watch(unsigned opcode) {
  guard(2,false,opcode); // equality with the watched longword
 }
 bool emit_exits() {
  if (in_cold) return !overflowed;
  hot_words_len = (unsigned)(out - hot_buf_ptr);
  in_cold = true;
  out = cold_buf_ptr;
  CatGuard catScope(*this, CAT_EXIT);
  for (int i = 0; i < exit_count; i++) {
   if (out - cold_buf_ptr + 20 > MAX_COLD_WORDS) { overflowed = true; return false; }
   BlockExit &e = exits[i];
   exit_off[i] = (UINT16)(out - cold_buf_ptr);
   if (e.conditional) {
    // pc carries the taken target, ppc keeps the fall-through address.
    imm(0,e.target); store(0,SO(pc));
    imm(0,e.pc); store(0,SO(ppc));
#if defined(__PS3__) && defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
    if (pending_link_count < (MAX_INSNS + 8) && e.cycles >= 0 && e.cycles <= 32767) {
     PendingLink &pl = pending_links[pending_link_count++];
     pl.patch_off = (UINT16)(out - cold_buf_ptr);
     pl.in_cold   = 1u;
     pl.bail_mode = SH3_LINK_BAIL_RET1;
     pl.cost      = (UINT16)e.cycles;
     pl.target_pc = e.target;
     emit(0x48000004u); // b .+4 unlinked; patched to `b link_stub` when linked
    }
    imm(12, e.cycles);
    tail_done_jump(2u);
#else
    imm(12,e.cycles);
    tail_done_jump(0u, e.target, true, e.cycles);
#endif
    continue;
   }
   // The branch has already committed its target (or deferred it to delay_target_mode)
   // and PR. Publish the pending slot only on this slow path.
   if (e.delay_slot) {
    if (e.delay_target_mode == 1u) constant(SO(pc), e.target);
    else if (e.delay_target_mode == 2u) store(T_COPY_REG, SO(pc));
    constant(SO(delay), e.pc);
   } else {
    imm(0, e.pc);
   }
   imm(12, e.cycles);
   imm(5, e.service_opcode ? (int)(2u|(e.service_opcode<<2)) : 0);
   tail_guard_jump(!e.delay_slot);
  }
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  for (int i = 0; i < const_exit_count; i++) {
   if (out - cold_buf_ptr + 8 > MAX_COLD_WORDS) { overflowed = true; return false; }
   ConstExit &ce = const_exits[i];
   ce.cold_off = (UINT16)(out - cold_buf_ptr);
   imm(0, ce.target_pc);
   imm(12, ce.cost);
   tail_done_jump(ce.bail_mode);
  }
#endif
  if (out - cold_buf_ptr + 24 > MAX_COLD_WORDS) { overflowed = true; return false; }
  emit_tail();
  return !overflowed;
 }
 bool patch_branch_refs(const BranchRef *refs, int n, int target_off,
                        UINT32 hot_va, UINT32 cold_va, unsigned hwords, unsigned cwords) {
  if (!n) return true;
  if (target_off < 0 || (unsigned)target_off >= cwords) return false;
  UINT32 tgt_va = cold_va + (UINT32)target_off * 4u;
  for (int i = 0; i < n; ++i) {
   BranchRef ref = refs[i];
   UINT32 *buf_ptr = ref.in_cold ? cold_buf_ptr : hot_buf_ptr;
   unsigned lim = ref.in_cold ? cwords : hwords;
   if (ref.off >= lim) return false;
   UINT32 site_va = (ref.in_cold ? cold_va : hot_va) + (UINT32)ref.off * 4u;
   INT64 disp = (INT64)tgt_va - (INT64)site_va;
   if (disp < -0x01fffffcLL || disp > 0x01fffffcLL || (disp & 3)) return false;
   buf_ptr[ref.off] = (buf_ptr[ref.off] & ~0x03fffffcu) | ((UINT32)disp & 0x03fffffcu);
  }
  return true;
 }
 // Relocate staged hot_buf/cold_buf into [hot_dst, hot_dst+hot_words) and
 // [cold_dst, cold_dst+cold_words), validating every cross-buffer bc (±32 KiB)
 // and unconditional b (±32 MiB) displacement before copying.
 bool finalize(UINT32 *hot_dst, UINT32 *cold_dst, UINT32 hot_va, UINT32 cold_va) {
  if (overflowed) return false;
  unsigned hwords = hot_used();
  unsigned cwords = cold_used();
  if (hwords > MAX_WORDS || cwords > MAX_COLD_WORDS) return false;
  if (tail_entry_off >= 0) {
   cold_buf_ptr[tail_entry_off]     = d(15, 11, 0, hot_va >> 16);
   cold_buf_ptr[tail_entry_off + 1] = d(24, 11, 11, hot_va & 0xffffu);
  }
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
  if (dyn_ic_off >= 0) {
   if (!sh3_dyn_ic_ready) return false;
   UINT32 site_va = hot_va + (UINT32)dyn_ic_off * 4u;
   INT64 rel = (INT64)(uintptr_t)sh3_dyn_ic_code - (INT64)site_va;
   if (rel < -0x01fffffcLL || rel > 0x01fffffcLL || (rel & 3)) return false;
   hot_buf_ptr[dyn_ic_off] = 0x48000000u | ((UINT32)rel & 0x03fffffcu);
  }
  for (int i = 0; i < const_exit_count; ++i) {
   const ConstExit &ce = const_exits[i];
   if (ce.cold_off >= cwords) return false;
   UINT32 *buf_ptr = ce.in_cold ? cold_buf_ptr : hot_buf_ptr;
   unsigned lim = ce.in_cold ? cwords : hwords;
   if (ce.patch_off >= lim) return false;
   UINT32 site_va = (ce.in_cold ? cold_va : hot_va) + (UINT32)ce.patch_off * 4u;
   UINT32 tgt_va  = cold_va + (UINT32)ce.cold_off * 4u;
   INT64 disp = (INT64)tgt_va - (INT64)site_va;
   if (disp < -0x01fffffcLL || disp > 0x01fffffcLL || (disp & 3)) return false;
   buf_ptr[ce.patch_off] = (buf_ptr[ce.patch_off] & ~0x03fffffcu) | ((UINT32)disp & 0x03fffffcu);
  }
#endif
  for (int i = 0; i < exit_count; ++i) {
   BlockExit &e = exits[i];
   if (exit_off[i] >= cwords) return false;
   UINT32 tgt_va = cold_va + (UINT32)exit_off[i] * 4u;
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
   exit_addr[i] = tgt_va;
#endif
   for (int j = 0; j < e.count; ++j) {
    UINT16 hoff = e.branches[j];
    if (hoff >= hwords) return false;
    UINT32 site_va = hot_va + (UINT32)hoff * 4u;
    INT64 disp = (INT64)tgt_va - (INT64)site_va;
    if (disp < -32768LL || disp > 32764LL || (disp & 3)) return false;
    hot_buf_ptr[hoff] = (hot_buf_ptr[hoff] & ~0xfffcu) | ((UINT32)disp & 0xfffcu);
   }
  }
  if (!patch_branch_refs(tail_guard_pc_jump, tail_guard_pc_jumps, tail_guard_pc_off, hot_va, cold_va, hwords, cwords)) return false;
  if (!patch_branch_refs(tail_guard_nopc_jump, tail_guard_nopc_jumps, tail_guard_nopc_off, hot_va, cold_va, hwords, cwords)) return false;
  if (!patch_branch_refs(tail_done_pc_jump, tail_done_pc_jumps, tail_done_pc_off, hot_va, cold_va, hwords, cwords)) return false;
  if (!patch_branch_refs(tail_done_nopc_jump, tail_done_nopc_jumps, tail_done_nopc_off, hot_va, cold_va, hwords, cwords)) return false;
  if (!patch_branch_refs(tail_done_ret1_jump, tail_done_ret1_jumps, tail_done_ret1_off, hot_va, cold_va, hwords, cwords)) return false;
  if (hwords && hot_dst) memcpy(hot_dst, hot_buf_ptr, (size_t)hwords * 4u);
  if (cwords && cold_dst) memcpy(cold_dst, cold_buf_ptr, (size_t)cwords * 4u);
  return true;
 }
 void protect_code(int words) {
  for (int i=0;i<write_check_count;i++) {
   CodeWriteCheck &w=write_checks[i];
   UINT32 begin=source_begin&~(w.size-1);
   UINT32 end=(source_begin+words*2+w.size-1)&~(w.size-1);
   *w.compare |= end-begin;
  }
 }
 void commit_t_from_r0(int sr, bool from_cr0) {
  rotate(sr, 0, 0, 31, 31, true); // rlwimi sr,r0,0,31,31
  if (tcopy_arm) {
   move(T_COPY_REG, 0);
   t_state = T_COPY;
  } else if (!from_cr0) {
   t_state = T_UNKNOWN;
  }
  dirty(sr);
 }
 void set_t(int value, bool from_cr0 = false) {
  int sr = reg(G_SR);
  // T is the low bit of G_SR. From r0 (a 0/1 produced by compare_t or a shift)
  // one rlwimi replaces the clear-then-OR pair; setting T outright is a single
  // OR; only clearing needs the masked move.
  if (value < 0) {
   commit_t_from_r0(sr, from_cr0);
   return;
  }
  if (value) { emit(d(24, sr, sr, 1)); t_state = T_ONE; }   // ori sr,sr,1
  else { rotate(sr, sr, 0, 0, 30); t_state = T_ZERO; }      // clear T, keep the rest
  dirty(sr);
 }
 void mfocrf_cr0(int rt) { emit(0x7c180026u | ((UINT32)rt << 21)); } // mfocrf rD,0x80
 void compare_t(int bit, bool set) {
  mfocrf_cr0(0);
  rotate(0, 0, bit + 1, 31, 31);
  if (!set) emit(d(26, 0, 0, 1)); // xori
  t_state = T_CR0;
  t_cr0_bit = bit;
  t_cr0_set = set;
  set_t(-1, true);
 }

 // C2: Fastmem/RAM store self-modifying-code check.
 // For ROM blocks on paths that already reject ROM writes, the store can never
 // overlap the executing block. For RAM blocks, compute (r12 - src) mod 2^32 via
 // addis+addi into dead scratch r11 (avoiding PowerPC r0-as-zero hazard in addi),
 // saving 1-2 instructions and 1 serial ALU cycle per store vs lis+ori+subf.
 void emit_code_write_check(int size, bool rom_protected) {
  if (rom_protected && (block_pc & 0x1fffffffu) < 0x00400000u) return;
  UINT32 src = source_begin & ~((UINT32)size - 1);
  UINT32 neg_src = (UINT32)(0u - src);
  INT16 lo = (INT16)(neg_src & 0xffffu);
  INT16 hi = (INT16)((neg_src - (UINT32)(INT32)lo) >> 16);
  emit(d(15, 11, 12, (int)hi));           // addis r11, r12, hi
  if (lo) emit(d(14, 11, 11, (int)lo));   // addi  r11, r11, lo
  CodeWriteCheck &w = write_checks[write_check_count++];
  w.compare = out; w.size = size;
  cmpi(11, 0, true);                      // cmplwi r11, len (patched by protect_code)
  guard(0, false, 0);                     // blt exit
 }

 // Effective guest address -> r11. Special base -1 = constant, -2 = G_GBR.
 void address(int base, int index, int disp, UINT32 absolute) {
  if (base == -1) imm(11, absolute);
  else {
   int b = reg(base == -2 ? G_GBR : base);
   if (index >= 0) { int ix = reg(index); add(11, b, ix); }
   else addi(11, b, disp);
  }
 }
 // True when r4 really holds the registered RAM window base. The driver field
 // is refreshed wherever the window is set; an out-of-sync pair falls back to
 // the immediate form rather than trusting the register.
 bool ram_base_registered() const {
  return ram_window.base && sh3_ppc_state.ram_base == ram_window.base;
 }
 // rD = ram_window.base + off, where off is an offset inside the window.
 void ram_address(int rd, UINT32 off) {
  imm(rd, (UINT32)(uintptr_t)ram_window.base + off);
 }
 // rD += ram_window.base, where rD currently holds an offset inside the window.
 // r4 keeps the registered base for the whole block; an out-of-sync registration
 // falls back to one load from the state instead of trusting the register.
 void ram_bias(int rd) {
#if defined(__PS3__)
  if (ram_base_registered()) add(rd, rd, HOST_RAM_BASE_REG);
  else { load_ptr(11, SO(ram_base)); add(rd, rd, 11); }
#else
  if (!fastmem_active && ram_base_registered()) add(rd, rd, RAM_BASE_REG);
  else { load_ptr(11, SO(ram_base)); add(rd, rd, 11); }
#endif
 }
#if SALVIA_CV1K_STAMP_PROBE
 // r12 holds the host address this store is about to write.
 // Mark the 64-byte guest line it lands on: the dispatcher looks up
 // the same lines for the bytes a block was compiled from, so "clean" means no
 // store has written them since it last validated that block.
 void mark_store() {
  if (fastmem_active && ram_window.backing_bits >= 23) {
   // Fastmem RAM base is 16 MiB-aligned (0x5C000000), so low backing_bits of r12
   // directly equal the RAM offset without subtracting ram_base.
   int idx_bits = ram_window.backing_bits - STAMP_SHIFT;
   if (idx_bits > STAMP_INDEX_BITS) idx_bits = STAMP_INDEX_BITS;
   rotate(0, 12, 32 - STAMP_SHIFT, 32 - idx_bits, 31);
  } else {
#if defined(__PS3__)
   if (ram_base_registered()) sub(0, 12, HOST_RAM_BASE_REG);
   else { load_ptr(0, SO(ram_base)); sub(0, 12, 0); }
#else
   load_ptr(0, SO(ram_base));
   sub(0, 12, 0);                                             // r0 = window offset
#endif
   rotate(0, 0, 32 - STAMP_SHIFT, 32 - STAMP_INDEX_BITS, 31);  // r0 = line index
  }
#if defined(__PS3__)
  emit(x(CONST_ONE_REG, STAMP_BASE_REG, 0, 215));             // stbx r25,r20,r0
#else
  imm(11, 1);
  emit(x(11, STAMP_BASE_REG, 0, 215));                        // stbx r11,r20,r0
#endif
 }
#endif
 // Returns true only when this 32-bit read can trigger CV1000's speedhack_read_long
 // cycle-burn side effect (Sh3GetPC(-1) in [hacky_idle_pc, hacky_idle_pc + 10]).
 // Conservative: returns true whenever watch metadata is absent, zero, or dynamic.
 bool needs_ram_watch() const {
  if (ram_window.watch == 0xffffffffu) return false;
  if (!sh3_idle_watch_pc) return true;
  const UINT32 wp = (*sh3_idle_watch_pc) & AM;
  if (!wp) return true;
  if (in_delay_slot) {
   if (delay_target_mode != 1u) return true;
   const UINT32 tgt = delay_static_target & AM;
   const UINT32 dpc = pc & AM;
   return (tgt >= wp && tgt <= wp + 10u) || (dpc >= wp && dpc <= wp + 10u);
  }
  const UINT32 obs_pc = (pc + 2u) & AM;
  return (obs_pc >= wp && obs_pc <= wp + 10u);
 }
 bool memory(bool write, int size, int value, int base, int index, int disp,
             UINT32 absolute, bool /*ea*/, bool pre, bool post, unsigned service_opcode=0) {
  CatGuard catScope(*this, CAT_MEMADDR);
  const RamWindow &ram=ram_window;
  const unsigned device_opcode=service_opcode;
  bool constant_ram=ram.base && base==-1 &&
   ((absolute&AM)&~(ram.span-1))==ram.start;
  bool direct=constant_ram || (ram.base && base!=-1 &&
   ((block_pc&AM)&~(ram.span-1))==ram.start);
  // A constant PC-relative operand needs no runtime address translation.
  // Keep real memory reads: literal data can change without changing code.
  if (constant_ram && ((absolute&(size-1)) ||
      (!write && size==4 && (absolute&AM)==ram.watch))) return false;
  // A load overwrites its destination. Its old value is needed only when
  // that same guest register supplies the address. Guard exits preserve an
  // uncached destination in architectural RAM; already dirty slots retain
  // their normal snapshots and flushes even when read is false.
  bool address_value=value==base || value==index || (base==-2 && value==G_GBR);
  int data = reg(value,write || address_value);
  if (constant_ram) {
   // A compile-time-bound RAM operand needs no runtime translation at all.
   ram_address(12,((absolute&AM)-ram.start)&ram.mask);
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
  } else if (fastmem_active && sh3_fastmem_has_room() && !sh3_fastmem_is_learned(pc) && pending_fm_count < (MAX_INSNS * 2)) {
   // 512MB sparse Fastmem fast path: hardware MMU resolves RAM/ROM & 8MB mirror;
   // unmapped MMIO holes trap once via syscall 327/58 and ACT_PATCH to BlockExit.
   address(base, index, disp, absolute);
   if (size > 1) {
    rotate(0, 11, 3, size == 2 ? 28 : 27, 31);
    cmpi(0, 6, true);
    guard(1, false, write ? 0 : device_opcode);
   } else {
    rotate(0, 11, 3, 29, 31);
    cmpi(0, 7, true);
    guard(0, true, write ? 0 : device_opcode);
   }
   rotate(12, 11, 0, 3, 31); // r12 = phys = r11 & 0x1fffffff
   if (write) {
    // Protect ROM (phys < 0x00400000) from guest writes without microcoded Rc=1 rlwinm.
    rotate(0, 11, 10, 25, 31); // rlwinm r0,r11,10,25,31
    cmpi(0, 0);                // cmpwi r0,0
    guard(2, false, 0);
    add(12, 12, RAM_BASE_REG); // r12 = fastmem_base + phys
    emit_code_write_check(size, true);
    {
     CatGuard accessScope(*this, CAT_MEMACCESS);
     int fm_exit = ensure_exit(0);
     UINT16 fault_off = (UINT16)(out - hot_buf_ptr);
     emit(d(size == 1 ? 38 : size == 2 ? 44 : 36, data, 12, 0));
     PendingFmSite &fs = pending_fm[pending_fm_count++];
     fs.hot_off = fault_off; fs.exit_idx = fm_exit; fs.guest_pc = pc;
#if SALVIA_CV1K_STAMP_PROBE
     if (ram_base_registered()) mark_store();
#endif
    }
   } else {
    if (size == 4 && needs_ram_watch()) {
     imm(0, ram.watch);
     cmp(12, 0);
     guard_watch(service_opcode);
    }
    add(12, 12, RAM_BASE_REG); // r12 = fastmem_base + phys
    {
     CatGuard accessScope(*this, CAT_MEMACCESS);
     int fm_exit = ensure_exit(device_opcode);
     UINT16 fault_off = (UINT16)(out - hot_buf_ptr);
     if (size == 2) emit(d(42, data, 12, 0));
     else emit(d(size == 1 ? 34 : 32, data, 12, 0));
     PendingFmSite &fs = pending_fm[pending_fm_count++];
     fs.hot_off = fault_off; fs.exit_idx = fm_exit; fs.guest_pc = pc;
     if (size == 1) emit(x(data, data, 0, 954));
     dirty(data);
    }
   }
   if (pre || (post && value != base)) {
    int b = reg(base); addi(b, b, pre ? -size : size); dirty(b);
   }
   return true;
#endif
  } else if (direct) {
   address(base,index,disp,absolute);
   // Match every external alias accepted by the interpreter, including
   // the uncached acxxxxxx addresses used heavily by CV1000. Internal
   // addresses >= e0000000 must never alias ordinary RAM. Word compares
   // and rotates also discard Xenon's upper 32 general-register bits.
   //
   // Bits 29..31 of the effective address are its area select and bits 0..1
   // its alignment. Rotating left by three places both fields next to each
   // other, so one five-bit (three-bit + 2-byte alignment) or four-bit
   // (three-bit + halfword alignment) extract is "<= 6" exactly when the
   // address is outside the internal area and aligned. That folds the
   // alignment guard into the area guard, saving a rotate, a compare and a
   // branch on every translated word and long access.
   if (size > 1) {
    rotate(0,11,3,size==2?28:27,31);
    cmpi(0,6,true); guard(1,false,device_opcode);
   } else {
    rotate(0,11,3,29,31); cmpi(0,7,true); guard(0,true,device_opcode);
   }
   if (write) {
    rotate(0,11,32-ram.span_bits,ram.span_bits+3,31);
    cmpi(0,ram.start>>ram.span_bits,true);
    UINT32 *not_ram = branch(2, false);
    const unsigned extract_bits=(ram.backing_bits && ram.backing_bits<ram.span_bits)?ram.backing_bits:ram.span_bits;
    rotate(12,11,0,32-extract_bits,31);
    ram_bias(12);
    emit_code_write_check(size, true);
    {
     CatGuard accessScope(*this, CAT_MEMACCESS);
     emit(d(size == 1 ? 38 : size == 2 ? 44 : 36, data, 12, 0));
#if SALVIA_CV1K_STAMP_PROBE
     if (ram_base_registered()) mark_store();
#endif
#if SALVIA_CV1K_CHAIN_PROBE
     if (ram_base_registered()) {
      imm(0, 1);
      imm(12, (UINT32)(uintptr_t)&sh3_chain_dirty);
      emit(d(38, 0, 12, 0)); // stb r0,0(r12)
     }
#endif
    }
    UINT32 *store_done = jump();

    patch(not_ram);
    rotate(0, 11, 0, 3, 31); // r0 = r11 & 0x1fffffff (physical address)
    imm(12, 0x04000100);
    sub(0, 0, 12); // r0 = physical - 0x04000100
    cmpi(0, 0x40, true);
    guard(0, true, device_opcode); // if >= 0x40 (outside Port registers), exit!
    imm(12, (UINT32)(uintptr_t)((UINT8*)::m_sh3internal_lower + 0x100));
    add(12, 12, 0); // r12 = host address in m_sh3internal_lower
    {
     CatGuard accessScope(*this, CAT_MEMACCESS);
     emit(d(size == 1 ? 38 : size == 2 ? 44 : 36, data, 12, 0));
    }
    patch(store_done);
   } else {
    rotate(0,11,32-ram.span_bits,ram.span_bits+3,31);
    cmpi(0,ram.start>>ram.span_bits,true); guard(2,true,device_opcode);
    const unsigned extract_bits=(ram.backing_bits && ram.backing_bits<ram.span_bits)?ram.backing_bits:ram.span_bits;
    rotate(12,11,0,32-extract_bits,31);
    if(size==4 && needs_ram_watch()) {
     UINT32 watch_off=(ram.watch-ram.start)&((1u<<extract_bits)-1);
     if(watch_off<=0xffff) { cmpi(12,(int)watch_off,true); guard(2,false,service_opcode); }
     else { imm(0,watch_off); cmp(12,0); guard_watch(service_opcode); }
    }
    ram_bias(12);
    {
     CatGuard accessScope(*this, CAT_MEMACCESS);
     if (size == 2) emit(d(42, data, 12, 0));
     else emit(d(size == 1 ? 34 : 32, data, 12, 0));
     if (size == 1) emit(x(data, data, 0, 954));
     dirty(data);
    }
   }
   if (pre || (post && value != base)) {
    int b = reg(base); addi(b, b, pre ? -size : size); dirty(b);
   }
   return true;
  } else {
   address(base, index, disp, absolute);
   // All address arithmetic is explicitly reduced to 32 bits for Xenon.
   rotate(11, 11, 0, 0, 31);
   if (size > 1) { rotate(0, 11, 0, size == 2 ? 31 : 30, 31); cmpi(0, 0); guard(2, true, device_opcode); }
   rotate(0, 11, 16, 16, 31); // r0 = (r11 >> 16) & 0xffff
   cmpi(0, 0xe000, true);
   UINT32 *not_p4 = branch(0, true); // if r0 < 0xe000, P0..P3
   cmpi(0, 0xf000, true);
   guard(2, true, device_opcode); // if not DrvCacheRAM, guard trips
   UINT32 *is_cache_ram = jump();
   patch(not_p4);
   rotate(11, 11, 0, 3, 31); // SH3 physical address mask (AM) for P0..P3
   patch(is_cache_ram);
   if (sizeof(void*) == 8) {
    rotate(0, 11, 19, 13, 28); // (address >> 16) * 8 (sizeof(void*))
    load_ptr(12, write ? SO(write_map) : SO(read_map));
    emit(x(12, 12, 0, 21)); // ldx map entry
   } else {
    rotate(0, 11, 18, 14, 29); // (address >> 16) * 4 (sizeof(void*))
    load_ptr(12, write ? SO(write_map) : SO(read_map));
    emit(x(12, 12, 0, 23)); // lwzx map entry
   }
   cmpi(12, SH3_MAXHANDLER, true);
   if (write) guard(0, false, device_opcode);
   else {
    UINT32 *mapped = branch(0, false);
    // CV1000 routes a busy RAM page through its idle-loop read handler.
    // The board can explicitly expose that RAM while keeping the watched
    // longword on its real handler. Explicitly registered device reads can
    // use the tagged service exit; other handlers still fall back normally.
    load(0, SO(mirror_handler)); cmp(12, 0); guard(2, true,device_opcode);
    rotate(0, 11, 0, 0, 15); load(12, SO(mirror_page)); cmp(0, 12); guard(2, true,device_opcode);
    if (size == 4 && needs_ram_watch()) { load(12, SO(mirror_watch)); cmp(11, 12); guard_watch(service_opcode); }
    load_ptr(12, SO(read_mirror)); cmpi(12, SH3_MAXHANDLER, true); guard(0, false, device_opcode);
    patch(mapped);
   }
   rotate(11, 11, 0, 16, 31);
   add(12, 12, 11);
  }
  if (write) {
   emit_code_write_check(size, false);
  }
  {
  CatGuard accessScope(*this, CAT_MEMACCESS);
  if (write) {
   emit(d(size == 1 ? 38 : size == 2 ? 44 : 36, data, 12, 0));
#if SALVIA_CV1K_STAMP_PROBE
   if (ram_base_registered()) mark_store();
#endif
#if SALVIA_CV1K_CHAIN_PROBE
   if (ram_base_registered()) {
    imm(0, 1);
    imm(12, (UINT32)(uintptr_t)&sh3_chain_dirty);
    emit(d(38, 0, 12, 0)); // stb r0,0(r12)
   }
#endif
  }
  else {
   // Every SH3 word load sign-extends, and lha is exactly that load, so the
   // halfword case needs one instruction instead of lhz plus extsh.
   if (size == 2) emit(d(42, data, 12, 0));
   else emit(d(size == 1 ? 34 : 32, data, 12, 0));
   if (size == 1) emit(x(data, data, 0, 954));
   dirty(data);
  }
  if (pre || (post && value != base)) {
   int b = reg(base); addi(b, b, pre ? -size : size); dirty(b);
  }
  }
  return true;
 }

 bool instruction(UINT16 op) {
  int n = (op >> 8) & 15, m = (op >> 4) & 15, lo = op & 15;
  int a, b, dst;
  unlock();
  // Transfers, with every alignment/MMIO/self-modification guard preceding
  // architectural changes (including predecrement, T and effective address).
  if ((op & 0xf000) == 0x1000) return memory(true,4,m,n,-1,lo*4,0,true,false,false,op);
  if ((op & 0xf000) == 0x5000) return memory(false,4,n,m,-1,lo*4,0,true,false,false,op);
  if ((op & 0xf000) == 0x9000) return memory(false,2,n,-1,-1,0,pc+4+(op&255)*2,true,false,false,op);
  if ((op & 0xf000) == 0xd000) return memory(false,4,n,-1,-1,0,((pc+4)&~3u)+(op&255)*4,true,false,false,op);
  if ((op & 0xf000) == 0x2000 && (lo <= 2 || (lo >= 4 && lo <= 6))) {
   int size = 1 << (lo & 3); bool pre = (lo & 4) != 0;
   return memory(true,size,m,n,-1,pre?-size:0,0,!pre,pre,false,op);
  }
  if ((op & 0xf000) == 0x6000 && (lo <= 2 || (lo >= 4 && lo <= 6))) {
   bool post = (lo & 4) != 0;
   return memory(false,1<<(lo&3),n,m,-1,0,0,!post,false,post,op);
  }
  if ((op & 0xf000) == 0 && ((lo >= 4 && lo <= 6) || (lo >= 12 && lo <= 14))) {
   bool wr = lo < 8;
   return memory(wr,1<<(lo&3),wr?m:n,wr?n:m,0,0,0,true,false,false,op);
  }
  if ((op & 0xff00) == 0x8000 || (op & 0xff00) == 0x8100 ||
      (op & 0xff00) == 0x8400 || (op & 0xff00) == 0x8500) {
   int size = (op & 0x100) ? 2 : 1;
   return memory(!(op&0x400),size,0,m,-1,lo*size,0,true,false,false,op);
  }
  if ((op & 0xf000) == 0xc000 && (n <= 2 || (n >= 4 && n <= 6))) {
   int size = 1 << (n & 3);
   return memory(!(n&4),size,0,-2,-1,(op&255)*size,0,true,false,false,op);
  }
  if ((op & 0xf0ff) == 0x4002 || (op & 0xf0ff) == 0x4012 || (op & 0xf0ff) == 0x4022 ||
      (op & 0xf0ff) == 0x4006 || (op & 0xf0ff) == 0x4016 || (op & 0xf0ff) == 0x4026) {
   int special=(op&0xf0)==0?G_MACH:(op&0xf0)==0x10?G_MACL:G_PR;
   bool wr=(op&15)==2;
   return memory(wr,4,special,n,-1,wr?-4:0,0,true,wr,!wr,op);
  }
  if ((op & 0xf0ff) == 0x4013 || (op & 0xf0ff) == 0x4017) {
   // STC.L GBR,@-Rn / LDC.L @Rn+,GBR. Reuse the checked memory
   // transfer, including EA and stack updates only after its guards.
   // These control transfers cost 2 / 3 guest cycles respectively.
   bool wr=(op&15)==3;
   if(!memory(wr,4,G_GBR,n,-1,wr?-4:0,0,true,wr,!wr,op))return false;
   cycles+=wr?1:2;
   return true;
  }
  if ((op & 0xf000) == 0xe000) { dst=reg(n,false); imm(dst,(INT32)(INT8)op); dirty(dst); return true; }
  if ((op & 0xf000) == 0x7000) { dst=reg(n); addi(dst,dst,(INT8)op); dirty(dst); return true; }
  if ((op & 0xff00) == 0xc700) {
   UINT32 ea = ((pc+4)&~3u)+(op&255)*4;
   dst=reg(0,false); imm(dst,ea); dirty(dst); return true;
  }
  if ((op & 0xff00) >= 0xc800 && (op & 0xff00) <= 0xcb00) {
   dst=reg(0);
   switch (n) {
    case 8: {
     UINT32 mask = op & 255u;
     int mb = 0, me = 0;
     if (!mask) { set_t(1); }
     else {
      if (mask8_contiguous(mask, mb, me)) rotate(0, dst, 0, mb, me);
      else { imm(0, mask); logic(0, dst, 0, 28); }
      cmpi(0, 0);
      compare_t(2, true);
     }
     break;
    }
    case 9: {
     UINT32 mask = op & 255u;
     int mb = 0, me = 0;
     if (!mask) imm(dst, 0);
     else if (mask8_contiguous(mask, mb, me)) rotate(dst, dst, 0, mb, me);
     else { imm(0, mask); logic(dst, dst, 0, 28); }
     dirty(dst);
     break;
    }
    case 10: emit(d(26,dst,dst,op&255)); dirty(dst); break;
    case 11: emit(d(24,dst,dst,op&255)); dirty(dst); cycles+=2; break;
   }
   return true;
  }
  if ((op & 0xff00) == 0x8800) { a=reg(0); cmpi(a,(INT8)op); compare_t(2,true); return true; }

  switch (op & 0xf00f) {
   case 0x6003: a=reg(m); dst=reg(n,false); move(dst,a); dirty(dst); return true;
   case 0x6007: a=reg(m); dst=reg(n,false); logic(dst,a,a,124); dirty(dst); return true; // nor
   case 0x600a: { // NEGC Rm, Rn: Rn = -Rm - T, T = (Rm != 0) | T
    a=reg(m); dst=reg(n,false); int sr=reg(G_SR);
    rotate(11,sr,0,31,31);
    cmpi(a,0);
    mfocrf_cr0(0);
    rotate(0,0,3,31,31);
    emit(d(26,0,0,1));
    logic(0,0,11,444);
    emit(x(12,a,0,104));
    sub(dst,12,11);
    dirty(dst);
    commit_t_from_r0(sr, false);
    return true;
   }
   case 0x600b: a=reg(m); dst=reg(n,false); emit(x(dst,a,0,104)); dirty(dst); return true;
   case 0x600c: case 0x600d: case 0x600e: case 0x600f:
    a=reg(m); dst=reg(n,false);
    if (lo<14) rotate(dst,a,0,lo==12?24:16,31);
    else emit(x(a,dst,0,lo==14?954:922));
    dirty(dst); return true;
   case 0x6008: // SWAP.B preserves the upper half
    a=reg(m); dst=reg(n,false); rotate(0,a,24,24,31);
    move(dst,a); rotate(dst,a,8,16,23,true); rotate(dst,0,0,24,31,true);
    dirty(dst); return true;
   case 0x6009: a=reg(m); dst=reg(n,false); rotate(dst,a,16,0,31); dirty(dst); return true;
   case 0x3004: { // DIV1: use word comparisons, never Xenon's 64-bit CA flag.
    a=reg(n); b=reg(m); int sr=reg(G_SR);
    rotate(12,sr,24,31,31); rotate(0,sr,23,31,31); logic(12,12,0,316);
    cmpi(12,0); // old Q xor M selects addition vs subtraction
    rotate(11,a,1,31,31); // previous sign of Rn
    rotate(0,sr,0,31,31); rotate(a,a,1,0,30); logic(a,a,0,444);
    move(0,a); // shifted value, before the add/sub (also handles n == m)
    UINT32 *do_add=branch(2,false);
    sub(a,a,b); cmp(a,0,true); mfocrf_cr0(0); rotate(0,0,2,31,31); // borrow
    UINT32 *done=jump(); patch(do_add);
    add(a,a,b); cmp(a,0,true); mfocrf_cr0(0); rotate(0,0,1,31,31); // carry
    patch(done);
    logic(11,11,0,316); // sign xor carry/borrow
    rotate(0,sr,23,31,31); logic(0,0,11,316); rotate(sr,0,8,23,23,true); // Q
    emit(d(26,11,0,1));
    dirty(a);
    commit_t_from_r0(sr, false); // T = Q == M
    return true;
   }
   case 0x2007: { // DIV0S
    a=reg(n); b=reg(m); int sr=reg(G_SR);
    rotate(11,a,1,31,31); rotate(12,b,1,31,31);
    rotate(sr,11,8,23,23,true); rotate(sr,12,9,22,22,true);
    logic(0,11,12,316);
    commit_t_from_r0(sr, false);
    return true;
   }
   case 0x300a: case 0x300e: { // SUBC / ADDC: explicit 32-bit borrow/carry
    if(lo==10 && n==m) {
     // Rn-Rn-T = -T; the outgoing borrow equals the incoming T. Preserve
     // SR and avoid reading the overwritten Rn, even in a dirty slot.
     int sr=reg(G_SR); dst=reg(n,false);
     rotate(0,sr,0,31,31); emit(x(dst,0,0,104)); dirty(dst);
     return true;
    }
    a=reg(n); b=reg(m); int sr=reg(G_SR);
    rotate(11,sr,0,31,31); move(12,a); // incoming T and original Rn
    if(lo==14)add(a,a,b);else sub(a,a,b);
    // cmplw compares only the low word, including when Xenon's add/sub
    // leaves a nonzero upper half. Do not use its 64-bit XER CA flag.
    cmp(a,12,true); mfocrf_cr0(0);
    rotate(0,0,lo==14?1:2,31,31); // first carry (LT) / borrow (GT)
    move(12,a); // intermediate word, before applying incoming T
    if(lo==14)add(a,a,11);else sub(a,a,11);
    cmp(a,12,true); mfocrf_cr0(11); // mfocrf r11,0x80
    rotate(11,11,lo==14?1:2,31,31);
    logic(0,0,11,444);
    dirty(a);
    commit_t_from_r0(sr, false);
    return true;
   }
   case 0x300c: case 0x3008:
    a=reg(n); b=reg(m); if (lo==12) add(a,a,b); else sub(a,a,b); dirty(a); return true;
   case 0x2009: case 0x200a: case 0x200b:
    a=reg(n); b=reg(m); logic(a,a,b,lo==9?28:lo==10?316:444); dirty(a); return true;
   case 0x2008:
    // On 64-bit Cell PPU (MSR.SF=1), `and.` tests all 64 bits and breaks whenever
    // cached slot registers carry sign-extended or carry-polluted upper 32 bits
    // (from lha/extsb/extsh/addi/add/sub/neg/nor/sraw). Use `and` + 32-bit `cmpwi`.
    a=reg(n); b=reg(m); logic(0,a,b,28); cmpi(0,0); compare_t(2,true); return true;
   case 0x3000: case 0x3002: case 0x3003: case 0x3006: case 0x3007:
    a=reg(n); b=reg(m); cmp(a,b,lo==2||lo==6);
    compare_t(lo==0?2:lo==2||lo==3?0:1,lo!=2&&lo!=3); return true;
   case 0x200c: { // CMP/STR Rm, Rn: T = (any byte of Rn ^ Rm == 0)
    a = reg(n); b = reg(m);
    emit(x(a, 0, b, 316));        // xor r0, a, b (r0 = a ^ b)
    imm(12, 0x01010101);          // r12 = 0x01010101
    sub(11, 0, 12);               // subf r11, r12, r0: r11 = r0 - 0x01010101
    emit(x(11, 11, 0, 60));       // andc r11, r11, r0: r11 = r11 & ~r0
    imm(12, 0x80808080);          // r12 = 0x80808080 (sign-extended on 64-bit PPU)
    logic(12, 11, 12, 28);        // and r12, r11, r12
    cmpi(12, 0);                  // cmpwi r12, 0 (strictly 32-bit zero test)
    compare_t(2, false);          // T = (CR0_EQ == 0)
    return true;
   }
   case 0x200d:
    a=reg(n); b=reg(m); rotate(0,b,16,0,15); rotate(a,a,16,16,31); logic(a,a,0,444); dirty(a); return true;
   case 0x3005: case 0x300d: { // DMULU.L / DMULS.L, exact 32x32 -> 64
    a=reg(n); b=reg(m);
    int low=reg(G_MACL,false), high=reg(G_MACH,false);
    // Word multiply instructions select the low 32 operand bits on Xenon;
    // no 64-bit carry flag or sign extension of cached GPRs is assumed.
    emit(x(high,a,b,lo==13?75:11)); // mulhw / mulhwu
    emit(x(low,a,b,235)); // mullw
    dirty(high); dirty(low); cycles++; // one extra cycle, plus base cycle
    return true;
   }
   case 0x0007: case 0x200e: case 0x200f:
    a=reg(n); b=reg(m); dst=reg(G_MACL,false);
    if (lo==7) { emit(x(dst,a,b,235)); cycles++; }
    else {
     if (lo==14) { rotate(11,a,0,16,31); rotate(12,b,0,16,31); }
     else { emit(x(a,11,0,922)); emit(x(b,12,0,922)); }
     emit(x(dst,11,12,235));
    }
    dirty(dst); return true;
   case 0x400c: case 0x400d: // SHAD / SHLD
    a=reg(n); b=reg(m); cmpi(b,0); {
     UINT32 *right=branch(0,true);
     rotate(0,b,0,27,31); emit(x(a,a,0,24));
     UINT32 *done=jump(); patch(right);
     // The SH3's negative multiples of 32 mean shift by 32, not by zero.
     logic(0,b,b,124); rotate(0,0,0,27,31);
     imm(12,1); add(0,0,12); // addi cannot use r0 as a source
     emit(x(a,a,0,lo==12?792:536)); patch(done);
    } dirty(a); return true;
  }
  switch (op & 0xf0ff) {
   case 0x0029: a=reg(G_SR); dst=reg(n,false); rotate(dst,a,0,31,31); dirty(dst); return true;
   case 0x000a: case 0x001a: case 0x002a:
    a=reg((op&0xf0)==0?G_MACH:(op&0xf0)==0x10?G_MACL:G_PR); dst=reg(n,false); move(dst,a); dirty(dst); return true;
   case 0x400a: case 0x401a: case 0x402a:
    a=reg(n); dst=reg((op&0xf0)==0?G_MACH:(op&0xf0)==0x10?G_MACL:G_PR,false); move(dst,a); dirty(dst); return true;
   case 0x0002: // STC G_SR,Rn
    a=reg(G_SR); dst=reg(n,false); move(dst,a); dirty(dst); return true;
   case 0x0012: // STC G_GBR,Rn
    a=reg(G_GBR); dst=reg(n,false); move(dst,a); dirty(dst); return true;
   case 0x401e: a=reg(n); dst=reg(G_GBR,false); move(dst,a); dirty(dst); return true;
   case 0x4010: a=reg(n); addi(a,a,-1); dirty(a); cmpi(a,0); compare_t(2,true); return true;
   case 0x4011: case 0x4015:
    a=reg(n); cmpi(a,0); compare_t((op&255)==0x11?0:1,(op&255)==0x15); return true;
   case 0x4008: case 0x4018: case 0x4028: case 0x4009: case 0x4019: case 0x4029:
    a=reg(n); { int count=(op&0xf0)==0?2:(op&0xf0)==0x10?8:16;
     if (lo==8) rotate(a,a,count,0,31-count); else rotate(a,a,32-count,count,31);
    } dirty(a); return true;
   case 0x4024: case 0x4025: { // ROTCL / ROTCR
    a=reg(n); int sr=reg(G_SR);
    if(lo==4) {
     rotate(0,a,1,31,31); rotate(11,sr,0,31,31);
     rotate(a,a,1,0,30); logic(a,a,11,444);
    } else {
     rotate(0,a,0,31,31); rotate(11,sr,31,0,0);
     rotate(a,a,31,1,31); logic(a,a,11,444);
    }
    dirty(a);
    commit_t_from_r0(sr, false);
    return true;
   }
   case 0x4000: case 0x4020: case 0x4001: case 0x4021: case 0x4004: case 0x4005:
    a=reg(n); rotate(0,a,(lo==0||lo==4)?1:0,31,31); set_t(-1);
    if ((op&255)==0x21) emit(x(a,a,1,824)); // srawi
    else if (lo==0) rotate(a,a,1,0,30);
    else if (lo==1) rotate(a,a,31,1,31);
    else rotate(a,a,lo==4?1:31,0,31);
    dirty(a); return true;
  }
  switch (op) {
   case 0x0009: return true;
   case 0x0019: a=reg(G_SR); imm(0,~(UINT32)(M|Q|T)); logic(a,a,0,28); dirty(a); t_state=T_ZERO; return true;
   case 0x0008: set_t(0); return true;
   case 0x0018: set_t(1); return true;
   case 0x0028: a=reg(G_MACH,false); imm(a,0); dirty(a); b=reg(G_MACL,false); imm(b,0); dirty(b); return true;
  }
  return false;
 }

 bool delay_instruction(int op, UINT8 target_mode = 0u, UINT32 static_target = 0u) {
  if (op < 0) return false;
  // DT peeks at the next opcode for the interpreter's idle shortcut.
  // Control/system ops are not in instruction().
  if ((op&0xf0ff)==0x4010) return false;
  pc += 2;
  in_delay_slot = true;
  delay_target_mode = target_mode;
  delay_static_target = static_target;
  tcopy_arm = false;
  bool ok = instruction((UINT16)op);
  in_delay_slot = false;
  delay_target_mode = 0u;
  delay_static_target = 0u;
  pc -= 2;
  if (ok) cycles++;
  return ok;
 }

 void finish_delay(bool loop, UINT32 link_target = 0, bool linkable = false,
                   bool indirect_ic = false, bool static_target = false, bool dyn_in_r21 = false) {
  CatGuard catScope(*this, cat == CAT_EXIT ? CAT_EXIT : CAT_COMPLETE);
  if (!loop) {
#if defined(__PS3__) && defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
   if (static_target && linkable) {
    // Constantized static delayed-branch exit: 1 single `b` in hot code!
    // No SO(pc) store, no SO(pc) reload (eliminates 15-cycle store-load stall), no imm(5,1).
    emit_const_link_exit(link_target, cycles, SH3_LINK_BAIL_PC_PPC);
    return;
   }
#endif
   if (static_target) {
    imm(0, link_target);
   } else if (dyn_in_r21) {
    move(0, T_COPY_REG);
   } else {
    load(0, SO(pc));
   }
   imm(12, cycles);
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
   if (indirect_ic && sh3_dyn_ic_ready && code) {
    INT64 d0 = (INT64)(uintptr_t)sh3_dyn_ic_code - (INT64)(uintptr_t)code;
    INT64 d1 = (INT64)(uintptr_t)sh3_dyn_ic_code - (INT64)(uintptr_t)(code + CACHE_WORDS);
    if (d0 >= -0x01fffffcLL && d0 <= 0x01fffffcLL &&
        d1 >= -0x01fffffcLL && d1 <= 0x01fffffcLL) {
     // Placeholder resolved against exact hot_va in finalize().
     dyn_ic_off = (int)(out - hot_buf_ptr);
     emit(0x48000000u);
     return;
    }
   }
#else
   (void)indirect_ic;
#endif
   tail_done_jump((static_target || dyn_in_r21) ? 1u : 0u, link_target, linkable, cycles);
   return;
  }
  charge(cycles);
#if defined(__PS3__)
  cmpi(ICOUNT_REG,cycles);
#else
  // charge() leaves the remaining budget in r11 for the loop-back test.
  cmpi(11,cycles);
#endif
  UINT32 *done=branch(0,true);
  emit(0x48000000 | ((UINT32)((char*)start-(char*)out)&0x03fffffc));
  patch(done);
  // A completed slot leaves PC at the target, and PPC at that same value.
  if (static_target) {
   imm(0, link_target); store(0, SO(pc)); store(0, SO(ppc));
  } else if (dyn_in_r21) {
   store(T_COPY_REG, SO(pc)); store(T_COPY_REG, SO(ppc));
  } else {
   load(0, SO(pc)); store(0, SO(ppc));
  }
  imm(3,1); emit(0x4e800020);
 }

 bool control(UINT16 op, int slot) {
  int n=(op>>8)&15;
  if ((op&0xff00)==0x8900 || (op&0xff00)==0x8b00 ||
      (op&0xff00)==0x8d00 || (op&0xff00)==0x8f00) {
   unlock();
   bool delayed=(op&0x400)!=0, on_t=(op&0x200)==0;
   UINT32 target=pc+4+(INT8)op*2;
   bool is_known = (t_state == T_ZERO || t_state == T_ONE);
   bool will_take = is_known && ((t_state == T_ONE) == on_t);
   if (is_known && !will_take) {
    if (!delayed && target != block_pc) {
     cycles++;
     return true;
    }
    if (delayed && target != block_pc) {
     cycles++;
     fuse_active = true; fuse_left = SALVIA_CV1K_FUSE_CAP;
     return true;
    }
    bool loop = target == block_pc && (!delayed || slot == 0x0009);
    folded_slot = loop && delayed;
    finish(pc + (folded_slot ? 4 : 2), cycles + (folded_slot ? 2 : 1), 1, true, true);
    ended = true;
    return true;
   }
   UINT32 *taken = NULL;
   if (is_known && will_take) {
    if (delayed && target != block_pc) {
     cycles += 2;
     tcopy_arm = false; t_state = on_t ? T_ONE : T_ZERO;
     folded_slot = delay_instruction(slot, 1u, target);
     if (folded_slot) finish_delay(false, target, true, false, true);
     else { constant(SO(pc), target); constant(SO(delay), pc + 2); finish(pc + 2, cycles, 1, false); }
     ended = true;
     return true;
    }
    if (!(target == block_pc && (!delayed || slot == 0x0009))) taken = jump();
   } else if (t_state == T_CR0) {
    taken = branch(t_cr0_bit, on_t == t_cr0_set);
   } else if (t_state == T_COPY) {
    cmpi(T_COPY_REG, 0);
    taken = branch(2, !on_t);
   } else {
    int sr=reg(G_SR); rotate(0,sr,0,31,31); cmpi(0,0);
    taken = branch(2, !on_t);
   }
   if (!delayed && target!=block_pc) {
    // Continue the not-taken path in this block. Only the taken edge needs
    // a register snapshot and an exit; no dispatcher round trip is needed
    // for the common fallthrough case. Both paths keep their exact costs.
    BlockExit &e=exits[exit_count++];
    e.branches[0]=(UINT16)(taken - hot_buf_ptr); e.count=1; e.pc=pc+2; e.target=target;
    e.cycles=cycles+3; e.delay_slot=false; e.delay_target_mode=0u; e.conditional=true; e.service_opcode=0;
    cycles++;
    tcopy_arm = false; t_state = on_t ? T_ZERO : T_ONE;
    return true;
   }
   if (delayed && target!=block_pc) {
    // A delayed conditional whose condition is false is a no-op: BFS/BTS only
    // touch the pending slot and PC inside their taken branch, so the
    // interpreter runs straight on at pc+2 with m_delay still zero.
    UINT32 *not_taken=jump();
    patch(taken);
    {
     Slot saved[HOST_REGS]; memcpy(saved,slots,sizeof(slots)); const int saved_clock=clock;
     const int branch_cycles=cycles;
     cycles=branch_cycles+2;
     tcopy_arm = false; t_state = on_t ? T_ONE : T_ZERO;
     if (delay_instruction(slot, 1u, target)) finish_delay(false, target, true, false, true);
     else { constant(SO(pc),target); constant(SO(delay),pc+2); finish(pc+2,cycles,1,false); }
     if(cycles>max_taken) max_taken=cycles;
     memcpy(slots,saved,sizeof(slots)); clock=saved_clock;
     cycles=branch_cycles+1;
    }
    patch(not_taken);
    tcopy_arm = false; t_state = on_t ? T_ZERO : T_ONE;
    // Continue for at most SALVIA_CV1K_FUSE_CAP more instructions, starting
    // with the delay instruction itself.
    fuse_active=true; fuse_left=SALVIA_CV1K_FUSE_CAP;
    return true;
   }
   bool loop=target==block_pc && (!delayed || slot==0x0009);
   folded_slot=loop && delayed;
   if (!(is_known && will_take && loop))
    finish(pc+(folded_slot?4:2),cycles+(folded_slot?2:1),1,true,true);
   if (taken) patch(taken);
   if(loop) {
    int cost=cycles+3;
    CatGuard catScope(*this, CAT_COMPLETE);
    charge(cost);
#if defined(__PS3__)
    cmpi(ICOUNT_REG,cost);
#else
    // charge leaves the remaining budget in r11.
    cmpi(11,cost);
#endif
    UINT32 *done=branch(0,true);
    emit(0x48000000 | ((UINT32)((char*)start-(char*)out)&0x03fffffc));
    patch(done);
    constant(SO(pc),target);
    constant(SO(ppc),delayed?target:pc+2);
    imm(3,1); emit(0x4e800020);
    cycles=cost;
   } else {
    cycles+=delayed?2:3;
    tcopy_arm = false; t_state = on_t ? T_ONE : T_ZERO;
    folded_slot=delayed && delay_instruction(slot, 1u, target);
    if (folded_slot) finish_delay(target==block_pc, target, target!=block_pc, false, true);
    else {
     constant(SO(pc),target);
     if (delayed) constant(SO(delay),pc+2);
     finish(pc+2,cycles,1,false);
    }
   }
   ended=true; return true;
  }
  bool relative=(op&0xf000)==0xa000||(op&0xf000)==0xb000;
  bool regrel=(op&0xf0ff)==0x0023||(op&0xf0ff)==0x0003;
  bool regabs=(op&0xf0ff)==0x402b||(op&0xf0ff)==0x400b;
  if (relative || regrel || regabs || op==0x000b) {
   // Preserve the interpreter's BRA/NOP idle-loop cycle shortcut.
   if ((op&0xffff)==0xaffe) return false;
   unlock();
   bool call=(op&0xf000)==0xb000||(op&0xf0ff)==0x0003||(op&0xf0ff)==0x400b;
   tcopy_arm = false; t_state = T_UNKNOWN;
   if (relative) {
    INT32 disp=(INT32)(op&0xfff); if(disp&0x800)disp-=0x1000;
    UINT32 rel_target = pc+4+disp*2;
    if(call) { int pr=reg(G_PR,false); imm(pr,pc+4); dirty(pr); }
    cycles+=2;
    folded_slot=delay_instruction(slot, 1u, rel_target);
    if (folded_slot) finish_delay(false, rel_target, true, false, true);
    else { constant(SO(pc), rel_target); constant(SO(delay), pc+2); finish(pc+2, cycles, 1, false); }
   } else {
    // Keep dynamic target live in T_COPY_REG (r21) across delay slot:
    // eliminates both `stw SO(pc)` and `lwz SO(pc)` store-to-load forwarding stall!
    if (op==0x000b) { int pr=reg(G_PR); move(T_COPY_REG, pr); }
    else { int a=reg(n); if(regrel) { imm(T_COPY_REG, pc+4); add(T_COPY_REG, T_COPY_REG, a); } else move(T_COPY_REG, a); }
    if(call) { int pr=reg(G_PR,false); imm(pr,pc+4); dirty(pr); }
    cycles+=((op&0xf0ff)==0x402b)?1:2;
    folded_slot=delay_instruction(slot, 2u, 0u);
    if (folded_slot) finish_delay(false, 0u, false, true, false, true);
    else { store(T_COPY_REG, SO(pc)); constant(SO(delay), pc+2); finish(pc+2, cycles, 1, false); }
   }
   ended=true; return true;
  }
  return false;
 }
};

static bool allocate();
static inline void arena_reset_state();

// Allocate the block cache now. On PS3 it has to happen before the driver takes
// its big buffers (VRAM), otherwise calloc fails and the DRC silently degrades to
// the interpreter for the whole session.
bool Sh3DrcPreallocate()
{
 if (allocate()) return true;
 sh3_drc_log("preallocate failed blocks=%p lookup=%p slot_sector=%p slot_stores=%p",
  (void*)blocks, (void*)lookup, (void*)slot_sector, (void*)slot_stores);
 return false;
}

static bool allocate()
{
 if (failed) return false;
 if (blocks) return true;
 blocks=(Block*)calloc(TABLE_SIZE,sizeof(Block));
 lookup=(Lookup*)calloc(CACHE_SETS,sizeof(Lookup));
 slot_sector=(UINT8*)malloc(TABLE_SIZE);
 if(slot_sector)memset(slot_sector,0xFF,TABLE_SIZE); // no slot has code yet
 slot_stores=(UINT8*)calloc(TABLE_SIZE,1);
#if SALVIA_CV1K_SHADOW
#if defined(__PS3__)
 shadow=(Shadow*)memalign(128, CACHE_SETS*sizeof(Shadow));
 if (shadow) memset(shadow, 0, CACHE_SETS*sizeof(Shadow));
#else
 shadow=(Shadow*)calloc(CACHE_SETS,sizeof(Shadow));
#endif
#endif
#if SALVIA_CV1K_STAMP_PROBE
 code_stamp=(UINT8*)calloc(STAMP_LINES,1);
#endif
#ifdef _XBOX
 code=xbox_code;
#elif defined(__PS3__)
 code=sh3_drc_text_arena;
#else
 code=(UINT32*)mmap(NULL,CACHE_BYTES,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 if(code==MAP_FAILED)code=NULL;
#endif
 if(!blocks || !lookup || !slot_sector || !slot_stores || !code
#if SALVIA_CV1K_SHADOW
    || !shadow
#endif
#if SALVIA_CV1K_STAMP_PROBE
    || !code_stamp
#endif
    ) {
  free(blocks); blocks=NULL; free(lookup); lookup=NULL;
  free(slot_sector); slot_sector=NULL;
  free(slot_stores); slot_stores=NULL;
#if SALVIA_CV1K_SHADOW
  free(shadow); shadow=NULL;
#endif
#if SALVIA_CV1K_STAMP_PROBE
  free(code_stamp); code_stamp=NULL;
#endif
#if defined(__PS3__)
  code=NULL; /* static .text arena, not heap */
#elif !defined(_XBOX)
  if(code)munmap(code,CACHE_BYTES);
#endif
  code=NULL; failed=true; return false;
 }
 arena_reset_state();
 sh3_ppc_state.read_map=MemMapR;
 sh3_ppc_state.write_map=MemMapW;
 rebuild_page_tables();
#if SALVIA_CV1K_STAMP_PROBE
 sh3_ppc_state.code_stamp=code_stamp;
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
 sh3_link_init();
#endif
 return true;
}

#if SALVIA_CV1K_STAMP_PROBE
// Every interpreted write that reaches RAM passes through WB/WW/WL, so this is
// the only hook those three need; it also covers the DMAC, which writes through
// them, and the cheat path, which routes to WB. The index is the window offset
// of the write, computed exactly as the generated stores compute it, so both
// paths set the same byte for the same guest line. An address outside the
// window folds onto some line inside the table, which only costs the dispatcher
// a comparison it did not have to make.
static void stamp_mark(UINT32 addr)
{
 if(code_stamp) code_stamp[((((addr&AM)-ram_window.start)&ram_window.mask)>>STAMP_SHIFT)&((UINT32)STAMP_LINES-1)]=1;
}
#endif

// Drop every block-table slot whose code lived in this sector. The slot keeps
// its lookup tag until the next compile rewrites that record; a cleared record
// is simply an entry the dispatcher has to compile again, which is what a
// reused sector needs. The pass is over the slot map, not over the records, so
// it is a 128 KiB scan rather than an 11 MiB one.
static void arena_reuse_sector(unsigned sector)
{
 if(!slot_sector || !blocks || !lookup) return;
 // Handing this sector out again is the only way generated code is freed, so
 // every shadow record that named code in it stops answering from here.
#if SALVIA_CV1K_SHADOW
 if(sector < (unsigned)SECTOR_COUNT) ++sector_epoch[sector];
#endif
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
 sh3_fastmem_invalidate_sector((uint8_t)sector);
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
 sh3_link_invalidate_sector((UINT8)sector);
#endif
 unsigned cleared=0;
 for(unsigned i=0;i<TABLE_SIZE;i++) {
  // Only the low five bits are the sector; the top three carry the block-end
  // reason recorded by arena_note_slot().
  if((slot_sector[i]&0x1Fu)!=(UINT8)sector) continue;
  slot_sector[i]=0xFF;
  if(slot_stores) slot_stores[i]=0;
  lookup[i/WAYS].tag[i%WAYS]=0;
  memset(&blocks[i],0,sizeof(Block));
  ++cleared;
 }
 if(cleared) {
  ++sh3_drc_work.arena_evictions;
  sh3_drc_work.arena_evicted_slots+=cleared;
 }
}

// Called by the dispatcher for the table slot it just filled.
static void arena_note_slot(unsigned slot,const Block &block)
{
 if(!slot_sector || !block.entry || slot>=TABLE_SIZE) return;
 slot_sector[slot]=(UINT8)((((UINT32*)block.entry-code)/SECTOR_WORDS) | (sh3_block_end_reason<<5));
 ++sh3_dbg_end_reason[sh3_block_end_reason < END_REASON_COUNT ? sh3_block_end_reason : 0];
 ++sh3_dbg_total_blocks;
 if(slot_stores) slot_stores[slot]=(UINT8)(sh3_block_stores>255?255:sh3_block_stores);
}

static inline unsigned sector_end_of(unsigned sector)
{
 unsigned base = sector * (unsigned)SECTOR_WORDS;
 unsigned lim = base + (unsigned)SECTOR_WORDS;
 return (lim < (unsigned)CACHE_WORDS) ? lim : (unsigned)CACHE_WORDS;
}

static inline void arena_open_window(unsigned sector, unsigned start_word)
{
 unsigned send = sector_end_of(sector);
 unsigned wend = start_word + WIN_WORDS;
 if (wend > send) wend = send;
 cur_sector = sector;
 win_start = start_word;
 win_hot = start_word;
 win_end = wend;
 win_cold = wend;
}

static inline void arena_reset_state()
{
 used = 0;
 arena_open_window(0, 0);
}

static bool arena_alloc_block(unsigned hot_words, unsigned cold_words,
                              unsigned &hot_off, unsigned &cold_off)
{
 unsigned hot_aligned = (hot_words + 3u) & ~3u; // 16-byte hot block alignment
 unsigned need = hot_aligned + cold_words;
 if (win_cold >= win_hot && need <= (win_cold - win_hot)) {
  hot_off = win_hot;
  cold_off = win_cold - cold_words;
  win_hot += hot_aligned;
  win_cold = cold_off;
  used = win_hot;
  return true;
 }
 unsigned send = sector_end_of(cur_sector);
 if (win_end + need <= send) {
  arena_open_window(cur_sector, win_end);
  hot_off = win_hot;
  cold_off = win_cold - cold_words;
  win_hot += hot_aligned;
  win_cold = cold_off;
  used = win_hot;
  return true;
 }
 unsigned next_sector = (cur_sector + 1u) % (unsigned)SECTOR_COUNT;
 arena_reuse_sector(next_sector);
 arena_open_window(next_sector, next_sector * SECTOR_WORDS);
 if (win_cold >= win_hot && need <= (win_cold - win_hot)) {
  hot_off = win_hot;
  cold_off = win_cold - cold_words;
  win_hot += hot_aligned;
  win_cold = cold_off;
  used = win_hot;
  return true;
 }
 return false;
}

static void compile(Block &block, UINT32 pc, const UINT16 *source)
{
# if defined(__PS3__)
 ++sh3_dbg_compiles;
# endif
 Compiler c(drc_hot_buf, drc_cold_buf, pc, source);
 int available=(int)((4096-((uintptr_t)source&4095))/2);
 int guest_available=(int)((SH3_PAGE_SIZE-(pc&SH3_PAGEM))/2);
 if(available>guest_available)available=guest_available;
 if(available>MAX_INSNS)available=MAX_INSNS;
 int count=0, validate=0; bool check_read=false;
 for(;count<available;count++) {
  // Fused fall-through budget exhausted: end the block here, which is the
  // ordinary sequential completion, so the dispatcher picks the run up again at
  // this PC. Everything past the cap is compiled once as its own block instead
  // of being duplicated into every predecessor.
  if(c.fuse_active && c.fuse_left==0) { sh3_block_end_reason=END_WINDOW; break; }
  if(c.exit_count>MAX_INSNS*3-3 || c.write_check_count>=MAX_INSNS-1 || c.hot_used()>MAX_WORDS-256 || c.exit_count*10+32>MAX_COLD_WORDS) { sh3_block_end_reason=END_WINDOW; break; } // reserve the largest instruction and exit
  UINT16 op=source[count];
  if((op&0xf0ff)==0x4010) {
   // DT reads the following opcode for the existing busy-loop hack. Do not
   // fold a handler read, or translate the hack itself. Include lookahead in
   // validation even when DT ends the block.
   bool busy_loop = (count+1<available) && (
     source[count+1]==0x8bfd ||
     (source[count+1]==0x8ffd && count+2<available && source[count+2]==0x0009) ||
     (source[count+1]==0x8ffc && count+2<available && source[count+2]==0x0009));
   if(count+1>=available || busy_loop) {
    int loop_words = (busy_loop && source[count+1] != 0x8bfd) ? 3 : 2;
    if (count + loop_words > available) loop_words = available - count;
    validate = count + loop_words;
    check_read = true;
    sh3_block_end_reason = END_WINDOW;
    break;
   }
   /* A plain DT only decrements a register and sets T; it does not read memory,
    * so the block does not depend on the read map. Marking it here made every
    * DT-containing block rebuild on each dispatch, because CV1000 RAM pages carry
    * a read handler and MemMapR never equals MemMapF. */
   validate=count+2;
  }
  c.pc=pc+count*2;
  if(c.control(op,count+1<available ? source[count+1] : -1)) {
   if(c.ended) {
    // Bucket the branch that ended the block. Branch targets that are
    // PC-relative (BRA/BSR and the /S conditionals) are what a fusion pass
    // could continue into; register-indirect transfers are not.
    bool cond=(op&0xff00)==0x8900||(op&0xff00)==0x8b00||(op&0xff00)==0x8d00||(op&0xff00)==0x8f00;
    bool indirect=(op&0xf0ff)==0x0023||(op&0xf0ff)==0x0003||(op&0xf0ff)==0x402b||(op&0xf0ff)==0x400b||op==0x000b;
    if (cond) {
     bool delayed=(op&0x400)!=0;
     // A delayed conditional whose delay slot is usable could continue the
     // fall-through in this block instead of ending it; record whether this
     // one could have.
     bool usable=delayed && count+1<available && delay_slot_eligible(source[count+1]);
     sh3_block_end_reason = usable ? END_DELAYED_ELIGIBLE
                          : (delayed ? END_DELAYED_INELIGIBLE : END_SELF_LOOP);
    } else {
     sh3_block_end_reason = indirect ? END_JUMP_INDIRECT : END_JUMP_REL;
    }
    count+=c.folded_slot?2:1; break;
   }
   continue;
  }
  c.tcopy_arm = Compiler::need_tcopy_after(source, count, available);
  if(!c.instruction(op)) { sh3_block_end_reason=END_UNSUPPORTED; break; }
  c.cycles++;
  if(c.fuse_active && c.fuse_left>0) --c.fuse_left;
 }
 if(count>=available) sh3_block_end_reason=END_WINDOW;
 // A taken conditional near the end can cost more than the fallthrough.
 // Reserve enough budget for every native path before entering the block.
 int max_cycles=c.cycles;
 for(int i=0;i<c.exit_count;i++)
  if(c.exits[i].cycles>max_cycles)max_cycles=c.exits[i].cycles;
 if(c.max_taken>max_cycles)max_cycles=c.max_taken;
 if(!c.ended)c.finish(pc+count*2,c.cycles,1,true,true);
 block.pc=pc; block.source=source;
 block.words=(UINT16)(validate>count?validate:count);
 // Keep unsupported first opcodes in the lookup table without generating
 // useless native calls. Validate the opcode so later code changes work.
 if(!block.words)block.words=1;
 c.protect_code(block.words);
 sh3_block_stores=(unsigned)c.write_check_count;
 memcpy(block.original,source,block.words*2);
 block.cycles=(UINT16)max_cycles; block.check_read_map=check_read;
 block.entry=NULL;
 if(count) {
  bool emit_ok = c.emit_exits();
  unsigned hot_words = c.hot_used();
  unsigned cold_words = c.cold_used();
  unsigned hot_off = 0, cold_off = 0;
  unsigned saved_sector = cur_sector, saved_start = win_start, saved_hot = win_hot, saved_cold = win_cold, saved_end = win_end;
  if(emit_ok && arena_alloc_block(hot_words, cold_words, hot_off, cold_off)) {
   UINT32 *hot_va = code + hot_off;
   UINT32 *cold_va = code + cold_off;
   if(c.finalize(hot_va, cold_va, (UINT32)(uintptr_t)hot_va, (UINT32)(uintptr_t)cold_va)) {
    ++sh3_gen_blocks;
    for(int i=0;i<CAT_COUNT;i++)sh3_gen_words[i]+=c.cat_words[i];
    sh3_dump_block(pc, hot_va, (int)hot_words);
    block.entry=(int (*)(Sh3PpcState*))hot_va;
    if (sh3_drc_trace_on())
     sh3_drc_log("compile pc=%08x words=%u sec=%u hot=%u@%u cold=%u@%u",
                 pc, (unsigned)block.words, cur_sector, hot_words, hot_off, cold_words, cold_off);
#if !defined(PS3_QUIET_FRAME_LOGS) || !PS3_QUIET_FRAME_LOGS
    {
     static int first_block = 1;
     if (first_block)
     {
      unsigned k;
      int fd;
      first_block = 0;
      fd = open("/dev_hdd0/tmp/fbneo-drc-words.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd >= 0)
      {
       char line[16];
       for (k = 0; k < hot_words && k < 600u; k++)
       {
        int len = snprintf(line, sizeof(line), "%08x\n", (unsigned)hot_va[k]);
        if (len > 0 && write(fd, line, (size_t)len) < 0) break;
       }
       close(fd);
      }
     }
    }
#endif
    sync_code(hot_va, hot_va + hot_words);
    if (cold_words) sync_code(cold_va, cold_va + cold_words);
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
    bool patched_overflow = false;
    for (int i = 0; i < c.pending_fm_count; ++i) {
     const Compiler::PendingFmSite &fs = c.pending_fm[i];
     UINT32 *insn_ptr = hot_va + fs.hot_off;
     uint32_t fpc = (uint32_t)(uintptr_t)insn_ptr;
     uint32_t cpc = c.exit_addr[fs.exit_idx];
     if (!sh3_fastmem_register_site(fpc, cpc, fs.guest_pc, (uint8_t)cur_sector)) {
      /* Fail-safe: never leave an unregistered fastmem insn in .text! */
      int32_t rel = (int32_t)(cpc - fpc);
      *insn_ptr = 0x48000000u | ((uint32_t)rel & 0x03fffffcu);
      patched_overflow = true;
     }
    }
    if (patched_overflow) sync_code(hot_va, hot_va + hot_words);
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
    for (int i = 0; i < c.pending_link_count; ++i) {
     const Compiler::PendingLink &pl = c.pending_links[i];
     UINT32 *psite = (pl.in_cold ? cold_va : hot_va) + pl.patch_off;
     sh3_link_register_exit(hot_va, pl.target_pc, psite, (UINT8)cur_sector, pl.bail_mode, pl.cost);
    }
#endif
    if (win_end > sh3_drc_work.arena_peak) sh3_drc_work.arena_peak = win_end;
   } else if (cur_sector == saved_sector && win_start == saved_start) {
    win_hot = saved_hot; win_cold = saved_cold; win_end = saved_end; used = saved_hot;
   }
  }
 }
}
#undef SO
} // namespace Sh3Ppc

static bool sh3_drc_enabled=true;
void Sh3SetDrc(INT32 enabled) { sh3_drc_enabled=enabled!=0; }
static void sh3_drc_invalidate_ram()
{
# if defined(__PS3__)
 ++sh3_dbg_invalidates;
# endif
 if(Sh3Ppc::ram_window.base) {
  Sh3Ppc::ram_window.base=NULL;
  sh3_ppc_state.ram_base=NULL;
  sh3_ppc_state.fastmem_base=NULL;
  Sh3Ppc::rebuild_page_tables();
  sh3_drc_reset();
 }
}
static void sh3_drc_mapping_changed(UINT32 start, UINT32 end, INT32 type)
{
 const Sh3Ppc::RamWindow &ram=Sh3Ppc::ram_window;
 if(ram.base && (type&(MAP_READ|MAP_WRITE)) &&
    start<ram.start+ram.span && end>=ram.start)sh3_drc_invalidate_ram();
}
void Sh3SetDrcIdleWatch(const UINT32* idle_ram, const UINT32* idle_pc)
{
 sh3_idle_watch_ram=idle_ram; sh3_idle_watch_pc=idle_pc;
 // Compile-time watch pruning depends on the registered idle_pc range.
 if (Sh3Ppc::blocks) sh3_drc_reset();
}
void Sh3SetDrcDeviceRead(INT32 slot, UINT32 address, INT32 handler)
{
 if(slot<0 || slot>=2)return;
 Sh3DrcDeviceRead &read=sh3_device_reads[slot];
 read.address=0; read.handler=0; read.callback=NULL;
 if(handler>=0 && handler<SH3_MAXHANDLER && address<=AM && !(address&3)) {
  UINT8 *pr = MemMapR[(address&AM) >> SH3_SHIFT];
  if((uintptr_t)pr < SH3_MAXHANDLER) handler = (INT32)(uintptr_t)pr;
  read.address=address; read.handler=handler; read.callback=ReadLong[handler];
 }
 // Tagged exits depend on registration at compile time, not just execution.
 sh3_drc_reset();
}
void Sh3SetDrcReadMirror(UINT8* ram, UINT32 page, UINT32 watched, INT32 handler)
{
 Sh3SetDrcIdleWatch(NULL,NULL);
 sh3_drc_invalidate_ram();
 sh3_ppc_state.read_mirror=ram;
 sh3_ppc_state.mirror_page=page;
 sh3_ppc_state.mirror_watch=watched;
 sh3_ppc_state.mirror_handler=handler;
}
INT32 Sh3SetDrcRam(UINT8* ram, UINT32 start, UINT32 span, UINT32 backing_size)
{
 using namespace Sh3Ppc;
 sh3_drc_invalidate_ram();
 if(!ram)return 0;
 if(((uintptr_t)ram&3) || span<SH3_PAGE_SIZE || span>0x1000000 || (span&(span-1)) ||
    backing_size<SH3_PAGE_SIZE || backing_size>span || (backing_size&(backing_size-1)) ||
    (start&(span-1)) || start>0x20000000u-span)return 1;
 UINT32 watch=0xffffffffu;
 for(UINT32 off=0;off<span;off+=SH3_PAGE_SIZE) {
  UINT32 page=(start+off)>>SH3_SHIFT;
  UINT8 *expected=ram+(off&(backing_size-1));
  if(MemMapW[page]!=expected)return 1;
  if(MemMapR[page]!=expected) {
   if(MemMapR[page]!=(UINT8*)(uintptr_t)sh3_ppc_state.mirror_handler ||
      sh3_ppc_state.read_mirror!=expected || sh3_ppc_state.mirror_page!=start+off)return 1;
   if((sh3_ppc_state.mirror_watch&~SH3_PAGEM)==start+off)
    watch=sh3_ppc_state.mirror_watch;
  }
 }
 ram_window.base=ram; ram_window.start=start; ram_window.span=span;
 sh3_ppc_state.ram_base=ram;
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
 sh3_ppc_state.fastmem_base = (g_sh3_fm.ready && ram == g_sh3_fm.ram_ptr) ? (UINT8*)(uintptr_t)g_sh3_fm.win : NULL;
#else
 sh3_ppc_state.fastmem_base = NULL;
#endif
 ram_window.mask=backing_size-1; ram_window.watch=watch;
 ram_window.span_bits=ram_window.backing_bits=0;
 while((1u<<ram_window.span_bits)<span)ram_window.span_bits++;
 while((1u<<ram_window.backing_bits)<backing_size)ram_window.backing_bits++;
 rebuild_page_tables();
 sh3_drc_reset();
 return 0;
}
static void sh3_drc_reset()
{
# if defined(__PS3__)
 ++sh3_dbg_resets;
# endif
 if(Sh3Ppc::blocks)memset(Sh3Ppc::blocks,0,Sh3Ppc::TABLE_SIZE*sizeof(Sh3Ppc::Block));
 if(Sh3Ppc::lookup)memset(Sh3Ppc::lookup,0,Sh3Ppc::CACHE_SETS*sizeof(Sh3Ppc::Lookup));
 if(Sh3Ppc::slot_sector)memset(Sh3Ppc::slot_sector,0xFF,Sh3Ppc::TABLE_SIZE);
 if(Sh3Ppc::slot_stores)memset(Sh3Ppc::slot_stores,0,Sh3Ppc::TABLE_SIZE);
#if SALVIA_CV1K_SHADOW
 // Every record is gone, so every copy of one is too, and the sector
 // generations start over with the arena.
 if(Sh3Ppc::shadow)memset(Sh3Ppc::shadow,0,Sh3Ppc::CACHE_SETS*sizeof(Sh3Ppc::Shadow));
 memset(&Sh3Ppc::sector_epoch[0],0,sizeof(Sh3Ppc::sector_epoch));
#endif
#if SALVIA_CV1K_STAMP_PROBE
 if(Sh3Ppc::code_stamp)memset(Sh3Ppc::code_stamp,0,Sh3Ppc::STAMP_LINES);
#endif
#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3
 sh3_fastmem_clear_sites();
#endif
#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
 Sh3Ppc::sh3_link_reset();
#endif
#if SALVIA_CV1K_LINK_PROBE
 memset(&Sh3Ppc::lookup_touched[0],0,sizeof(Sh3Ppc::lookup_touched));
#endif
#if SALVIA_CV1K_LINK_PROBE >= 2
 // Every record is gone, so every recorded link points at code the dispatcher
 // has just abandoned; start the tables and the footprint bitmaps over.
 memset(&Sh3Ppc::lp_rec[0],0,sizeof(Sh3Ppc::lp_rec));
 memset(&Sh3Ppc::lp_set[0],0,sizeof(Sh3Ppc::lp_set));
 memset(&Sh3Ppc::lp_shadow[0],0,sizeof(Sh3Ppc::lp_shadow));
 memset(&Sh3Ppc::lp_hot_line[0],0,sizeof(Sh3Ppc::lp_hot_line));
 memset(&Sh3Ppc::lp_rec_line[0],0,sizeof(Sh3Ppc::lp_rec_line));
 memset(&Sh3Ppc::lp_src_line[0],0,sizeof(Sh3Ppc::lp_src_line));
#endif
 Sh3Ppc::arena_reset_state();
}
static void sh3_drc_exit()
{
 free(Sh3Ppc::blocks); Sh3Ppc::blocks=NULL;
 free(Sh3Ppc::lookup); Sh3Ppc::lookup=NULL;
 free(Sh3Ppc::slot_sector); Sh3Ppc::slot_sector=NULL;
 free(Sh3Ppc::slot_stores); Sh3Ppc::slot_stores=NULL;
#if SALVIA_CV1K_SHADOW
 free(Sh3Ppc::shadow); Sh3Ppc::shadow=NULL;
#endif
#if SALVIA_CV1K_STAMP_PROBE
 free(Sh3Ppc::code_stamp); Sh3Ppc::code_stamp=NULL;
 sh3_ppc_state.code_stamp=NULL;
#endif
#ifndef _XBOX
#if defined(__PS3__)
 Sh3Ppc::code=NULL; /* static .text arena, not heap */
#else
 if(Sh3Ppc::code)munmap(Sh3Ppc::code,Sh3Ppc::CACHE_BYTES);
#endif
#endif
 Sh3Ppc::code=NULL; Sh3Ppc::arena_reset_state(); Sh3Ppc::failed=false;
 sh3_drc_enabled=true;
 memset(sh3_device_reads,0,sizeof(sh3_device_reads));
 Sh3SetDrcReadMirror(NULL,0,0,0);
}
#include "sh3_drc_dispatch.h"

#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK
extern "C" void sh3_drc_link_get_stats(uint32_t *links_created, uint32_t *links_unlinked,
                                       uint32_t *stamp_clean, uint32_t *stamp_dirty,
                                       uint32_t *dyn_ic_fills)
{
 if (links_created)  *links_created  = Sh3Ppc::sh3_stat_links_created;
 if (links_unlinked) *links_unlinked = Sh3Ppc::sh3_stat_links_unlinked;
 if (stamp_clean)    *stamp_clean    = Sh3Ppc::sh3_stat_stamp_clean;
 if (stamp_dirty)    *stamp_dirty    = Sh3Ppc::sh3_stat_stamp_dirty;
 if (dyn_ic_fills)   *dyn_ic_fills   = Sh3Ppc::sh3_stat_dyn_ic_fills;
}
#endif

// Preserve the one-block entry for the existing instruction differential tests.
static bool sh3_drc_run() { return sh3_drc_dispatch<false>(); }
#endif
