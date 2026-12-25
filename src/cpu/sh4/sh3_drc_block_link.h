/* Static Block Linking + Sector-Epoch Unlinking for SH-3 PPC DRC.
 * Included inside namespace Sh3Ppc when SH3_DRC_BLOCK_LINK is enabled.
 *
 * Design:
 * - Zero change to sizeof(Block) == 84 or sizeof(Shadow) == 128.
 * - Each static block exit (`b shared_tail`) is recorded in an open-addressed table
 *   keyed by (src_entry, target_pc).
 * - On the first transition A -> B observed by the dispatcher, a tiny 12-16 word
 *   PPC32 stub is emitted into `sh3_link_stub_arena` (.text):
 *     1) Charge Block A cycles (total += r12, icount -= r12)
 *     2) 32-bit signed `cmpwi r6, 0; ble .bail` (MSR.SF=1 safe on Cell PPU)
 *     3) If Block B is in RAM: check Block B's 1-2 64B `code_stamp` bytes == 0;
 *        if dirty, `.bail` back to dispatcher to revalidate/recompile.
 *     4) Commit total/icount and direct `b target_entry_B`.
 * - Block A's `b shared_tail` is patched in-place to `b stub` + I-cache sync.
 * - On `arena_reuse_sector(S)`, all incoming edges targeting sector S are cleanly
 *   restored to their original `b shared_tail` instruction + I-cache sync.
 */
#ifndef FBNEO_SH3_DRC_BLOCK_LINK_H
#define FBNEO_SH3_DRC_BLOCK_LINK_H

#if defined(SH3_DRC_BLOCK_LINK) && SH3_DRC_BLOCK_LINK

#ifndef SH3_LINK_STUB_BYTES
#define SH3_LINK_STUB_BYTES (3072 * 1024) /* 3.0 MiB in .text (~40000 live stubs) */
#endif
#define SH3_LINK_STUB_WORDS (SH3_LINK_STUB_BYTES / 4)
#define SH3_LINK_SITE_CAP   32768u
#define SH3_LINK_SITE_MASK  (SH3_LINK_SITE_CAP - 1u)

#if defined(__PS3__)
static UINT32 sh3_link_stub_arena[SH3_LINK_STUB_WORDS]
    __attribute__((aligned(4096), section(".text"), used));
/* 4-word shared cold bail routine in .text (eliminates per-stub store/return bloat):
 *   [0] stw r0, SO(pc)(r3)   (bail_mode == 1: LINK_BAIL_PC_PPC)
 *   [1] stw r0, SO(ppc)(r3)  (bail_mode == 0: LINK_BAIL_PPC_ONLY)
 *   [2] li  r3, 1            (bail_mode == 2: LINK_BAIL_RET1_ONLY)
 *   [3] blr
 */
static UINT32 sh3_link_shared_bail[8]
    __attribute__((aligned(32), section(".text"), used));
#else
static UINT32 *sh3_link_stub_arena = NULL;
#endif
static UINT32 sh3_link_stub_used = 0;

enum {
    SH3_LINK_BAIL_PPC_ONLY = 0,
    SH3_LINK_BAIL_PC_PPC   = 1,
    SH3_LINK_BAIL_RET1     = 2
};

#if defined(__PS3__)
struct Sh3LinkSite {
    UINT32 src_entry;   /* 0 = empty (32-bit .text addr on PS3) */
    UINT32 target_pc;
    UINT32 patch_site;  /* Address of `b cold_exit` in Block A */
    UINT32 orig_insn;   /* Original `b cold_exit` word */
    UINT16 cost;        /* Compile-time block cycle cost (embedded in stub `addi r22,r22,-cost`) */
    UINT8  src_sector;
    UINT8  dst_sector;
    UINT8  bail_mode;   /* SH3_LINK_BAIL_* */
    UINT8  linked;      /* 1 = patched to stub */
    UINT16 pad;
};
typedef char Sh3LinkSiteIs24Bytes[(sizeof(Sh3LinkSite) == 24) ? 1 : -1];
static inline UINT32 sh3_ls_pack(UINT32 *p)   { return (UINT32)(uintptr_t)p; }
static inline UINT32 *sh3_ls_unpack(UINT32 v) { return (UINT32*)(uintptr_t)v; }
#else
struct Sh3LinkSite {
    UINT32 *src_entry;  /* 0 = empty */
    UINT32  target_pc;
    UINT32 *patch_site; /* Address of `b shared_tail` in Block A */
    UINT32  orig_insn;  /* Original `b shared_tail` word */
    UINT16  cost;
    UINT8   src_sector;
    UINT8   dst_sector;
    UINT8   bail_mode;
    UINT8   linked;     /* 1 = patched to stub */
};
static inline UINT32 *sh3_ls_pack(UINT32 *p)   { return p; }
static inline UINT32 *sh3_ls_unpack(UINT32 *p) { return p; }
#endif

static Sh3LinkSite sh3_link_sites[SH3_LINK_SITE_CAP];
static UINT32 sh3_stat_links_created  = 0;
static UINT32 sh3_stat_links_unlinked = 0;
static UINT32 sh3_stat_stamp_clean    = 0;
static UINT32 sh3_stat_stamp_dirty    = 0;
static UINT32 sh3_stat_dyn_ic_fills   = 0;

/* Direct-mapped Dynamic Indirect Jump Cache (DYN_IC) for RTS / JSR @Rn / JMP @Rn / BSRF / BRAF.
 * 8192 x 16B = 128 KiB (fits inside Cell PPE 512 KiB L2 alongside 256 KiB code_stamp).
 * Shared 32-word (128B = 1 single I-cache line) trampoline in .text avoids any per-site bloat. */
#define SH3_DYN_IC_BITS 13u
#define SH3_DYN_IC_SIZE (1u << SH3_DYN_IC_BITS)
#define SH3_DYN_IC_MASK (SH3_DYN_IC_SIZE - 1u)

struct Sh3DynIcEntry {
    UINT32 pc;          /* +0:  full 32-bit guest PC (0xFFFFFFFF = empty) */
    UINT32 entry;       /* +4:  32-bit host .text entry */
    UINT32 stamp_addr1; /* +8:  pointer to code_stamp byte 1 (or &sh3_dyn_ic_zero) */
    UINT32 stamp_addr2; /* +12: pointer to code_stamp byte 2 (or &sh3_dyn_ic_zero) */
};
typedef char Sh3DynIcEntryIs16Bytes[(sizeof(Sh3DynIcEntry) == 16) ? 1 : -1];

static Sh3DynIcEntry sh3_dyn_ic[SH3_DYN_IC_SIZE] __attribute__((aligned(128)));
static UINT8 sh3_dyn_ic_sector[SH3_DYN_IC_SIZE];
static const UINT8 sh3_dyn_ic_zero = 0;

#if defined(__PS3__)
static UINT32 sh3_dyn_ic_code[64]
    __attribute__((aligned(128), section(".text"), used));
#else
static UINT32 *sh3_dyn_ic_code = NULL;
#endif
static bool sh3_dyn_ic_ready = false;

static inline UINT32 sh3_dyn_ic_index(UINT32 pc) {
    return ((pc >> 1) ^ (pc >> 14)) & SH3_DYN_IC_MASK;
}

static void sh3_dyn_ic_reset(void) {
    memset(sh3_dyn_ic, 0xFF, sizeof(sh3_dyn_ic));
    memset(sh3_dyn_ic_sector, 0xFF, sizeof(sh3_dyn_ic_sector));
}

static void sh3_dyn_ic_invalidate_sector(UINT8 sector) {
    for (UINT32 i = 0; i < SH3_DYN_IC_SIZE; ++i) {
        if (sh3_dyn_ic_sector[i] == sector) {
            sh3_dyn_ic[i].pc = 0xFFFFFFFFu;
            sh3_dyn_ic_sector[i] = 0xFFu;
        }
    }
}

static inline void sh3_dyn_ic_invalidate_pc(UINT32 pc) {
    UINT32 idx = sh3_dyn_ic_index(pc);
    if (sh3_dyn_ic[idx].pc == pc) {
        sh3_dyn_ic[idx].pc = 0xFFFFFFFFu;
        sh3_dyn_ic_sector[idx] = 0xFFu;
    }
}

static inline void sh3_dyn_ic_populate(UINT32 pc, UINT32 *entry, UINT8 sector,
                                       UINT32 stamp_addr1, UINT32 stamp_addr2) {
    if (!sh3_dyn_ic_ready || !entry) return;
    UINT32 entry_u32 = (UINT32)(uintptr_t)entry;
    UINT32 idx = sh3_dyn_ic_index(pc);
    Sh3DynIcEntry &e = sh3_dyn_ic[idx];
    if (e.pc == pc && e.entry == entry_u32 &&
        e.stamp_addr1 == stamp_addr1 && e.stamp_addr2 == stamp_addr2) {
        return;
    }
    e.pc          = pc;
    e.entry       = entry_u32;
    e.stamp_addr1 = stamp_addr1;
    e.stamp_addr2 = stamp_addr2;
    sh3_dyn_ic_sector[idx] = sector;
    sh3_stat_dyn_ic_fills++;
}

static void sh3_link_init(void) {
    sh3_dyn_ic_reset();
    if (sh3_dyn_ic_ready) return;
#if !defined(__PS3__)
    if (!sh3_dyn_ic_code) return;
#endif
    uintptr_t table_base = (uintptr_t)&sh3_dyn_ic[0];
    if (table_base >= 0x80000000u) return; /* lis sign-extension safety on 64-bit Cell PPU */

    UINT32 *p = sh3_dyn_ic_code;
    #define DIC_D(op, rt, ra, im) (((UINT32)(op) << 26) | ((UINT32)(rt) << 21) | ((UINT32)(ra) << 16) | ((UINT32)(im) & 0xffffu))
    #define DIC_X(rt, ra, rb, xo) (0x7c000000u | ((UINT32)(rt) << 21) | ((UINT32)(ra) << 16) | ((UINT32)(rb) << 11) | ((UINT32)(xo) << 1))
    #define DIC_RLW(ra, rs, sh, mb, me) ((21u << 26) | ((UINT32)(rs) << 21) | ((UINT32)(ra) << 16) | ((UINT32)(sh) << 11) | ((UINT32)(mb) << 6) | ((UINT32)(me) << 1))

    /* 1. Charge Block A cycles & 32-bit signed budget check (MSR.SF=1 safe) */
#if defined(__PS3__)
    *p++ = DIC_X(22, 12, 22,  40);                           /* subf r22, r12, r22 (icount -= cost) */
    *p++ = DIC_D(11,  0, 22,   0);                           /* cmpwi r22, 0 */
    UINT32 *br_budget = p++;                                 /* ble .bail */

    /* 2. Hash target PC (r0) -> &sh3_dyn_ic[((pc>>1)^(pc>>14)) & 0x1FFF] using pinned r23 */
    *p++ = DIC_RLW(7, 0, 19, 13, 31);                        /* srwi r7, r0, 13 */
    *p++ = DIC_X(7, 7, 0, 316);                              /* xor  r7, r7, r0 */
    *p++ = DIC_RLW(7, 7, 3, 15, 27);                         /* rlwinm r7, r7, 3, 15, 27 (*16) */
    *p++ = DIC_X(7, 23, 7, 266);                             /* add r7, r23, r7 */
#else
    *p++ = DIC_D(32, 11, 3, offsetof(Sh3PpcState, total));   /* lwz r11, SO(total)(r3) */
    *p++ = DIC_D(32,  6, 3, offsetof(Sh3PpcState, icount));  /* lwz r6,  SO(icount)(r3) */
    *p++ = DIC_X(11, 11, 12, 266);                           /* add r11, r11, r12 */
    *p++ = DIC_X( 6, 12,  6,  40);                           /* subf r6, r12, r6 */
    *p++ = DIC_D(11,  0,  6,   0);                           /* cmpwi r6, 0 */
    UINT32 *br_budget = p++;                                 /* ble .bail */

    /* 2. Hash target PC (r0) -> &sh3_dyn_ic[((pc>>1)^(pc>>14)) & 0x1FFF] */
    *p++ = DIC_RLW(7, 0, 19, 13, 31);                        /* srwi r7, r0, 13 */
    *p++ = DIC_X(7, 7, 0, 316);                              /* xor  r7, r7, r0 */
    *p++ = DIC_RLW(7, 7, 3, 15, 27);                         /* rlwinm r7, r7, 3, 15, 27 (*16) */
    *p++ = DIC_D(15, 8, 0, (UINT32)(table_base >> 16));      /* lis r8, table@h */
    *p++ = DIC_D(24, 8, 8, (UINT32)(table_base & 0xffffu));  /* ori r8, r8, table@l */
    *p++ = DIC_X(7, 8, 7, 266);                              /* add r7, r8, r7 */
#endif

    /* 3. Tag match (32-bit word compare) */
    *p++ = DIC_D(32, 8, 7, 0);                               /* lwz r8, 0(r7) (slot.pc) */
    *p++ = DIC_X(0, 8, 0, 0);                                /* cmpw r8, r0 */
    UINT32 *br_tag = p++;                                    /* bne .bail */

    /* 4. Load entry & 2 write-stamp pointers (all within same 16B slot), check stamps */
    *p++ = DIC_D(32,  5, 7,  4);                             /* lwz r5,  4(r7) (entry) */
    *p++ = DIC_D(32,  9, 7,  8);                             /* lwz r9,  8(r7) (stamp1) */
    *p++ = DIC_D(32, 10, 7, 12);                             /* lwz r10, 12(r7) (stamp2) */
    *p++ = 0x7ca903a6u;                                      /* mtctr r5 (hoisted before loads) */
    *p++ = DIC_D(34,  8, 9,  0);                             /* lbz r8,  0(r9) */
    *p++ = DIC_D(34,  9, 10, 0);                             /* lbz r9,  0(r10) */
    *p++ = DIC_X(8, 8, 9, 444);                              /* or  r8, r8, r9 */
    *p++ = DIC_D(11,  0, 8,  0);                             /* cmpwi r8, 0 */
    UINT32 *br_dirty = p++;                                  /* bne .bail */

    /* 5. HOT HIT: jump directly via CTR (lr & r22 intact; total fixed up on exit) */
#if !defined(__PS3__)
    *p++ = DIC_D(36, 11, 3, offsetof(Sh3PpcState, total));   /* stw r11, SO(total)(r3) */
    *p++ = DIC_D(36,  6, 3, offsetof(Sh3PpcState, icount));  /* stw r6,  SO(icount)(r3) */
#endif
    *p++ = 0x4e800420u;                                      /* bctr */

    /* 6. Cold bail: publish pc & ppc and return 1 to C++ dispatcher */
    UINT32 *bail = p;
    *br_budget = 0x40810000u | ((UINT32)((char *)bail - (char *)br_budget) & 0xfffcu);
    *br_tag    = 0x40820000u | ((UINT32)((char *)bail - (char *)br_tag) & 0xfffcu);
    *br_dirty  = 0x40820000u | ((UINT32)((char *)bail - (char *)br_dirty) & 0xfffcu);
#if defined(__PS3__)
    *p++ = DIC_D(36,  0, 3, offsetof(Sh3PpcState, pc));      /* stw r0,  SO(pc)(r3) */
    *p++ = DIC_D(36,  0, 3, offsetof(Sh3PpcState, ppc));     /* stw r0,  SO(ppc)(r3) */
#else
    *p++ = DIC_D(36,  0, 3, offsetof(Sh3PpcState, ppc));     /* stw r0,  SO(ppc)(r3) */
    *p++ = DIC_D(36, 11, 3, offsetof(Sh3PpcState, total));   /* stw r11, SO(total)(r3) */
    *p++ = DIC_D(36,  6, 3, offsetof(Sh3PpcState, icount));  /* stw r6,  SO(icount)(r3) */
#endif
    *p++ = DIC_D(14,  3, 0, 1);                              /* li  r3,  1 */
    *p++ = 0x4e800020u;                                      /* blr */

#if defined(__PS3__)
    /* Emit 4-word shared cold bail routine for all constantized static link stubs */
    UINT32 *bp = sh3_link_shared_bail;
    *bp++ = DIC_D(36,  0, 3, offsetof(Sh3PpcState, pc));     /* [0] stw r0, SO(pc)(r3) */
    *bp++ = DIC_D(36,  0, 3, offsetof(Sh3PpcState, ppc));    /* [1] stw r0, SO(ppc)(r3) */
    *bp++ = DIC_D(14,  3, 0, 1);                             /* [2] li  r3, 1 */
    *bp++ = 0x4e800020u;                                     /* [3] blr */
    sync_code(sh3_link_shared_bail, bp);
#endif

    #undef DIC_D
    #undef DIC_X
    #undef DIC_RLW

    sync_code(sh3_dyn_ic_code, p);
    sh3_dyn_ic_ready = true;
}

static inline UINT32 sh3_link_hash(UINT32 *src_entry, UINT32 target_pc) {
    UINT32 h = (UINT32)(uintptr_t)src_entry ^ (target_pc * 2654435761u);
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    return h;
}

static inline void sh3_link_sync_word(UINT32 *p) {
    sync_code(p, p + 1);
}

static void sh3_link_sync_batch(UINT32 **sites, UINT32 count) {
    if (!count) return;
#if defined(__PS3__)
    for (UINT32 i = 0; i < count; ++i) ps3_dcbst(sites[i]);
    ps3_sync();
    for (UINT32 i = 0; i < count; ++i) ps3_icbi(sites[i]);
    ps3_sync();
    ps3_isync();
#else
    for (UINT32 i = 0; i < count; ++i) sync_code(sites[i], sites[i] + 1);
#endif
}

static void sh3_link_unlink_all_keep_sites(void) {
    UINT32 *batch[256];
    UINT32 n = 0;
    for (UINT32 i = 0; i < SH3_LINK_SITE_CAP; ++i) {
        Sh3LinkSite &s = sh3_link_sites[i];
        if (s.src_entry && s.linked && s.patch_site) {
            UINT32 *ps = sh3_ls_unpack(s.patch_site);
            *ps = s.orig_insn;
            batch[n++] = ps;
            if (n == 256u) {
                sh3_link_sync_batch(batch, n);
                n = 0;
            }
            s.linked = 0;
            s.dst_sector = 0xFF;
            sh3_stat_links_unlinked++;
        }
    }
    if (n) sh3_link_sync_batch(batch, n);
    sh3_link_stub_used = 0;
}

static void sh3_link_reset(void) {
    memset(sh3_link_sites, 0, sizeof(sh3_link_sites));
    sh3_link_stub_used = 0;
    sh3_dyn_ic_reset();
}

static void sh3_link_invalidate_sector(UINT8 sector) {
    sh3_dyn_ic_invalidate_sector(sector);
    UINT32 *batch[256];
    UINT32 n = 0;
    for (UINT32 i = 0; i < SH3_LINK_SITE_CAP; ++i) {
        Sh3LinkSite &s = sh3_link_sites[i];
        if (!s.src_entry) continue;
        if (s.src_sector == sector) {
            s.src_entry = sh3_ls_pack(NULL);
            s.linked = 0;
        } else if (s.linked && s.dst_sector == sector) {
            if (s.patch_site) {
                UINT32 *ps = sh3_ls_unpack(s.patch_site);
                *ps = s.orig_insn;
                batch[n++] = ps;
                if (n == 256u) {
                    sh3_link_sync_batch(batch, n);
                    n = 0;
                }
            }
            s.linked = 0;
            s.dst_sector = 0xFF;
            sh3_stat_links_unlinked++;
        }
    }
    if (n) sh3_link_sync_batch(batch, n);
}

static void sh3_link_register_exit(UINT32 *src_entry, UINT32 target_pc,
                                   UINT32 *patch_site, UINT8 src_sector,
                                   UINT8 bail_mode, UINT16 cost) {
    if (!src_entry || !patch_site) return;
    UINT32 h = sh3_link_hash(src_entry, target_pc) & SH3_LINK_SITE_MASK;
    for (UINT32 step = 0; step < 32u; ++step) {
        Sh3LinkSite &s = sh3_link_sites[(h + step) & SH3_LINK_SITE_MASK];
        if (!s.src_entry || (s.src_entry == sh3_ls_pack(src_entry) && s.target_pc == target_pc)) {
            s.src_entry  = sh3_ls_pack(src_entry);
            s.target_pc  = target_pc;
            s.patch_site = sh3_ls_pack(patch_site);
            s.orig_insn  = *patch_site;
            s.cost       = cost;
            s.src_sector = src_sector;
            s.dst_sector = 0xFF;
            s.bail_mode  = bail_mode;
            s.linked     = 0;
            return;
        }
    }
}

/* Emit a direct link stub from Block A -> Block B and patch Block A's exit branch.
 * has_stamp == true when Block B resides in mutable RAM (stamp_addr1/2 point into code_stamp). */
static void sh3_link_try_patch(UINT32 *src_entry, UINT32 target_pc,
                               UINT32 *dst_entry, UINT8 dst_sector,
                               bool has_stamp, UINT32 stamp_addr1, UINT32 stamp_addr2) {
    if (!src_entry || !dst_entry) return;
#if !defined(__PS3__)
    if (!sh3_link_stub_arena) return;
#endif
    UINT32 h = sh3_link_hash(src_entry, target_pc) & SH3_LINK_SITE_MASK;
    Sh3LinkSite *found = NULL;
    for (UINT32 step = 0; step < 32u; ++step) {
        Sh3LinkSite &s = sh3_link_sites[(h + step) & SH3_LINK_SITE_MASK];
        if (!s.src_entry) continue;
        if (s.src_entry == sh3_ls_pack(src_entry) && s.target_pc == target_pc) {
            found = &s;
            break;
        }
    }
    if (!found || found->linked || !found->patch_site) return;
    if (has_stamp && (stamp_addr1 >= 0x7fff0000u || stamp_addr2 >= 0x7fff0000u)) return;
#if defined(__PS3__)
    if (found->cost > 32767u) return;
#endif

    /* Ensure stub arena space (max 20 words per stub) */
    if (sh3_link_stub_used + 20u > SH3_LINK_STUB_WORDS) {
        sh3_link_unlink_all_keep_sites();
    }

    UINT32 *stub = sh3_link_stub_arena + sh3_link_stub_used;
    UINT32 *p = stub;
    UINT32 *patch_site = sh3_ls_unpack(found->patch_site);

    /* Verify relative branch offset fits PPC32 +/-32 MiB `b` range */
    INT32 rel_patch = (INT32)((char *)stub - (char *)patch_site);
    if (rel_patch < -0x01fffffc || rel_patch > 0x01fffffc) return;

    /* Helper encoders (identical to Compiler::d / x) */
    #define L_D(op, rt, ra, im) (((UINT32)(op) << 26) | ((UINT32)(rt) << 21) | ((UINT32)(ra) << 16) | ((UINT32)(im) & 0xffffu))
    #define L_X(rt, ra, rb, xo) (0x7c000000u | ((UINT32)(rt) << 21) | ((UINT32)(ra) << 16) | ((UINT32)(rb) << 11) | ((UINT32)(xo) << 1))

    /* 1. Charge Block A's embedded constant cost & 32-bit signed budget check (MSR.SF=1 safe) */
#if defined(__PS3__)
    *p++ = L_D(14, 22, 22, (UINT32)(-(INT32)found->cost)); /* addi r22, r22, -cost */
    *p++ = L_D(11,  0, 22, 0);                             /* cmpwi r22, 0 */
    UINT32 *br_budget = p++;                               /* ble .bail */
#else
    *p++ = L_D(32, 11, 3, offsetof(Sh3PpcState, total));   /* lwz r11, SO(total)(r3) */
    *p++ = L_D(32,  6, 3, offsetof(Sh3PpcState, icount));  /* lwz r6,  SO(icount)(r3) */
    *p++ = L_X(11, 11, 12, 266);                           /* add r11, r11, r12 */
    *p++ = L_X( 6, 12,  6,  40);                           /* subf r6, r12, r6 (r6 = icount - cost) */
    *p++ = L_D(11,  0,  6,   0);                           /* cmpwi r6, 0 */
    UINT32 *br_budget = p++;                               /* ble .bail */
#endif

    /* 2. Optional 64B write-stamp check for RAM-resident Block B */
    UINT32 *br_dirty = NULL;
    if (has_stamp) {
#if defined(__PS3__) && SALVIA_CV1K_STAMP_PROBE
        const UINT32 base_stamp = (UINT32)(uintptr_t)code_stamp;
        const UINT32 idx1 = stamp_addr1 - base_stamp;
        const UINT32 idx2 = stamp_addr2 - base_stamp;
        if (code_stamp && idx1 <= 32767u && idx2 <= 32767u) {
            *p++ = L_D(34, 8, 20, idx1);                   /* lbz r8, idx1(r20) */
            if (idx2 != idx1) {
                *p++ = L_D(34, 9, 20, idx2);               /* lbz r9, idx2(r20) */
                *p++ = L_X(8, 8, 9, 444);                  /* or r8, r8, r9 */
            }
        } else
#endif
        {
            UINT16 lo1 = (UINT16)(stamp_addr1 & 0xffffu);
            UINT16 hi1 = (UINT16)((stamp_addr1 + 0x8000u) >> 16);
            *p++ = L_D(15, 7, 0, hi1);                     /* lis r7, addr1@ha */
            *p++ = L_D(34, 8, 7, lo1);                     /* lbz r8, addr1@l(r7) */
            if (stamp_addr2 != stamp_addr1) {
                UINT16 lo2 = (UINT16)(stamp_addr2 & 0xffffu);
                UINT16 hi2 = (UINT16)((stamp_addr2 + 0x8000u) >> 16);
                if (hi2 == hi1) {
                    *p++ = L_D(34, 9, 7, lo2);             /* lbz r9, addr2@l(r7) */
                } else {
                    *p++ = L_D(15, 7, 0, hi2);             /* lis r7, addr2@ha */
                    *p++ = L_D(34, 9, 7, lo2);             /* lbz r9, addr2@l(r7) */
                }
                *p++ = L_X(8, 8, 9, 444);                  /* or r8, r8, r9 */
            }
        }
        *p++ = L_D(11, 0, 8, 0);                           /* cmpwi r8, 0 */
        br_dirty = p++;                                    /* bne .bail */
    }

    /* 3. Hot path: jump directly to Block B! (PS3: 4 words ROM / 7 words RAM-1line, 0 stores) */
#if !defined(__PS3__)
    *p++ = L_D(36, 11, 3, offsetof(Sh3PpcState, total));   /* stw r11, SO(total)(r3) */
    *p++ = L_D(36,  6, 3, offsetof(Sh3PpcState, icount));  /* stw r6,  SO(icount)(r3) */
#endif
    INT32 rel_dst = (INT32)((char *)dst_entry - (char *)p);
    if (rel_dst < -0x01fffffc || rel_dst > 0x01fffffc) {
        return;
    }
    *p++ = 0x48000000u | ((UINT32)rel_dst & 0x03fffffcu);  /* b dst_entry */

    /* 4. Cold bail path: load target_pc (if needed) & tail-branch to shared 4-word bail */
    UINT32 *bail = p;
    *br_budget = 0x40810000u | ((UINT32)((char *)bail - (char *)br_budget) & 0xfffcu); /* ble bail */
    if (br_dirty) {
        *br_dirty = 0x40820000u | ((UINT32)((char *)bail - (char *)br_dirty) & 0xfffcu); /* bne bail */
    }
#if defined(__PS3__)
    UINT32 bail_idx = (found->bail_mode == SH3_LINK_BAIL_PC_PPC) ? 0u :
                      (found->bail_mode == SH3_LINK_BAIL_PPC_ONLY ? 1u : 2u);
    if (found->bail_mode != SH3_LINK_BAIL_RET1) {
        if ((INT32)target_pc >= -32768 && (INT32)target_pc <= 32767) {
            *p++ = L_D(14, 0, 0, target_pc);               /* li r0, target_pc */
        } else {
            *p++ = L_D(15, 0, 0, target_pc >> 16);         /* lis r0, target_pc@h */
            if (target_pc & 0xffffu) {
                *p++ = L_D(24, 0, 0, target_pc & 0xffffu); /* ori r0, r0, target_pc@l */
            }
        }
    }
    INT32 rel_bail = (INT32)((char *)&sh3_link_shared_bail[bail_idx] - (char *)p);
    if (rel_bail < -0x01fffffc || rel_bail > 0x01fffffc) {
        return;
    }
    *p++ = 0x48000000u | ((UINT32)rel_bail & 0x03fffffcu); /* b sh3_link_shared_bail[bail_idx] */
#else
    if (found->bail_mode == SH3_LINK_BAIL_PC_PPC) {
        *p++ = L_D(36, 0, 3, offsetof(Sh3PpcState, pc));   /* stw r0, SO(pc)(r3) */
    }
    if (found->bail_mode != SH3_LINK_BAIL_RET1) {
        *p++ = L_D(36, 0, 3, offsetof(Sh3PpcState, ppc));  /* stw r0, SO(ppc)(r3) */
    }
    *p++ = L_D(36, 11, 3, offsetof(Sh3PpcState, total));   /* stw r11, SO(total)(r3) */
    *p++ = L_D(36,  6, 3, offsetof(Sh3PpcState, icount));  /* stw r6,  SO(icount)(r3) */
    *p++ = L_D(14,  3, 0, 1);                              /* li  r3,  1 */
    *p++ = 0x4e800020u;                                    /* blr */
#endif

    #undef L_D
    #undef L_X

    sync_code(stub, p);
    sh3_link_stub_used = (UINT32)(p - sh3_link_stub_arena);
    sh3_link_stub_used = (sh3_link_stub_used + 3u) & ~3u; /* 16-byte align */

    *patch_site = 0x48000000u | ((UINT32)rel_patch & 0x03fffffcu);
    sh3_link_sync_word(patch_site);
    found->dst_sector = dst_sector;
    found->linked = 1;
    sh3_stat_links_created++;
}

#endif /* SH3_DRC_BLOCK_LINK */
#endif /* FBNEO_SH3_DRC_BLOCK_LINK_H */
