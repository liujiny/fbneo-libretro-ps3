#!/usr/bin/env python3
"""Strict 64-bit Cell PPU (MSR.SF=1) differential audit for src/cpu/sh4/sh3_drc_ppc.h.

Extracts Sh3Ppc::Compiler verbatim from sh3_drc_ppc.h, compiles it on the host,
executes the ACTUAL emitted PowerPC machine words in a strict 64-bit MSR.SF=1 ISA
simulator (with deliberate upper-32-bit GPR pollution from ADD/EXTS/NOT/lha),
and compares every guest register, flag, cycle count, and Fastmem/stamp behavior
against the exact sh4.cpp interpreter semantics.
"""
import subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
SRC = (ROOT / "src/cpu/sh4/sh3_drc_ppc.h").read_text(encoding="utf-8")

m_start = SRC.index("enum { RAM_BASE_REG = 4")
m_end = SRC.index("static bool allocate();")
compiler_src = SRC[m_start:m_end]

part_regs = compiler_src[:compiler_src.index('#include "sh3_drc_block.h"')]
part_comp = compiler_src[compiler_src.index("struct Slot {"):]
m_alloc_start = SRC.index("static inline unsigned sector_end_of(")
m_alloc_end = SRC.index("static void compile(Block &block")
part_alloc = SRC[m_alloc_start:m_alloc_end]

harness = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>

typedef uint8_t  UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef int8_t   INT8;
typedef int16_t  INT16;
typedef int32_t  INT32;
typedef int64_t  INT64;

#define AM 0x1fffffffu
#define SH3_MAXHANDLER 8
#define SH3_SHIFT 16
#define SH3_PAGE_SIZE 0x10000
#define SH3_PAGEM 0xffff
#define M 0x00000200u
#define Q 0x00000100u
#define T 0x00000001u

#define __PS3__ 1
#define SH3_DRC_FASTMEM_PS3 1
#define SALVIA_CV1K_STAMP_PROBE 2
#define SH3_DRC_BLOCK_LINK 1
#define SALVIA_CV1K_FUSE_CAP 3

struct Sh3PpcState {
    UINT32 r[16], pc, ppc, pr, sr, gbr, mach, macl, ea, delay;
    INT32 icount, total;
    UINT8 **read_map, **write_map;
    UINT8 *read_mirror;
    UINT32 mirror_page, mirror_watch, mirror_handler;
    UINT8 *ram_base;
    UINT8 *code_stamp;
    UINT8 *fastmem_base;
    UINT32 last_block_entry;
    UINT32 *drc_read_table;
    UINT32 *drc_write_table;
    UINT32 drc_watch_ptr;
};
static Sh3PpcState sh3_ppc_state;
static UINT8 *m_sh3internal_lower = NULL;

struct { int ready; } g_sh3_fm = { 1 };
static inline int sh3_fastmem_has_room(void) { return 1; }
static inline int sh3_fastmem_is_learned(uint32_t) { return 0; }

namespace Sh3Ppc {
enum { CACHE_BYTES = 8*1024*1024, TABLE_SIZE = 32768, WAYS = 4, CACHE_SETS = 8192,
       CACHE_WORDS = CACHE_BYTES/4, MAX_INSNS = 32, MAX_WORDS = 4096, HOST_REGS = 12,
       SECTOR_WORDS = (1024*1024)/4, SECTOR_COUNT = CACHE_WORDS / SECTOR_WORDS };
enum { STAMP_SHIFT = 6, STAMP_INDEX_BITS = 18, STAMP_LINES = 1u << STAMP_INDEX_BITS };
struct RamWindow {
    UINT8 *base;
    UINT32 start, span, mask, watch;
    int span_bits, backing_bits;
};
static RamWindow ram_window;
static UINT32 *code = NULL;
static unsigned used = 0;
static unsigned cur_sector = 0;
static unsigned win_start = 0, win_hot = 0, win_cold = 0, win_end = 0;
static int g_test_reclaims = 0;
static unsigned g_test_last_reclaim = 999;
static void arena_reuse_sector(unsigned sector) { g_test_reclaims++; g_test_last_reclaim = sector; }
static UINT32 sh3_dyn_ic_code_buf[64];
static UINT32 *sh3_dyn_ic_code = sh3_dyn_ic_code_buf;
static bool sh3_dyn_ic_ready = false;
static UINT8 *code_stamp = NULL;
static void sync_code(UINT32*, UINT32*) {}

#define SO(field) ((int)offsetof(Sh3PpcState, field))
''' + part_regs + '''
static int reg_offset(int guest) {
    if (guest < 16) return SO(r) + guest * 4;
    switch (guest) {
        case G_SR: return SO(sr); case G_MACL: return SO(macl);
        case G_MACH: return SO(mach); case G_PR: return SO(pr);
        default: return SO(gbr);
    }
}
''' + part_comp + '''
''' + part_alloc + r'''
#undef SO
} // namespace Sh3Ppc

// ===================== Strict 64-bit Cell PPU (MSR.SF=1) ISA Simulator =====================
struct Ppc64Sim {
    uint64_t gpr[32];
    uint32_t cr;
    uint64_t ctr, lr;
    uint32_t pc;
    uint32_t fm_base;
    uint8_t *ram;      // 8MB
    uint8_t *rom;      // 4MB
    uint8_t *stamp;    // 256KB
    uint32_t stamp_va;
    uint32_t state_va;
    Sh3PpcState *st;
    uint32_t code_va;
    uint32_t *code;
    int code_words;
    bool faulted;
    uint32_t fault_pc;
    uint32_t fault_addr;

    static inline uint32_t mask32(int mb, int me) {
        uint32_t m = 0;
        if (mb <= me) {
            for (int i = mb; i <= me; ++i) m |= (1u << (31 - i));
        } else {
            for (int i = mb; i <= 31; ++i) m |= (1u << (31 - i));
            for (int i = 0; i <= me; ++i) m |= (1u << (31 - i));
        }
        return m;
    }

    // 64-bit CR0 update for Rc=1 (MSR.SF=1 tests ALL 64 BITS!)
    void set_cr0_64(uint64_t val) {
        int64_t sv = (int64_t)val;
        uint32_t f = (sv < 0) ? 8u : (sv > 0) ? 4u : 2u;
        cr = (cr & 0x0fffffffu) | (f << 28);
    }

    uint8_t *translate(uint64_t ea, int sz, bool write) {
        if (ea >> 32) {
            faulted = true; fault_addr = (uint32_t)ea; return NULL;
        }
        uint32_t a = (uint32_t)ea;
        if (a >= state_va && a + sz <= state_va + sizeof(Sh3PpcState)) {
            return (uint8_t*)st + (a - state_va);
        }
        if (a >= stamp_va && a + sz <= stamp_va + (1u << 18)) {
            return stamp + (a - stamp_va);
        }
        if (a >= fm_base && a < fm_base + 0x20000000u) {
            uint32_t off = a - fm_base;
            if (off < 0x00400000u && off + sz <= 0x00400000u) {
                if (write) { faulted = true; fault_addr = a; return NULL; }
                return rom + off;
            }
            if (off >= 0x0C000000u && off < 0x0D000000u) {
                uint32_t roff = (off - 0x0C000000u) & 0x7fffffu;
                if (roff + sz <= 0x800000u) return ram + roff;
            }
            faulted = true; fault_addr = a; return NULL;
        }
        faulted = true; fault_addr = a; return NULL;
    }

    uint32_t load_u(uint64_t ea, int sz) {
        uint8_t *p = translate(ea, sz, false);
        if (!p) return 0;
        bool is_state = ((uint32_t)ea >= state_va && (uint32_t)ea < state_va + sizeof(Sh3PpcState));
        if (sz == 1) return p[0];
        if (is_state) {
            if (sz == 4) return *(uint32_t*)p;
            if (sz == 2) return *(uint16_t*)p;
        }
        if (sz == 2) return ((uint32_t)p[0] << 8) | p[1];
        return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
    }

    void store_u(uint64_t ea, int sz, uint32_t v) {
        uint8_t *p = translate(ea, sz, true);
        if (!p) return;
        bool is_state = ((uint32_t)ea >= state_va && (uint32_t)ea < state_va + sizeof(Sh3PpcState));
        if (sz == 1) { p[0] = (uint8_t)v; return; }
        if (is_state) {
            if (sz == 4) { *(uint32_t*)p = v; return; }
            if (sz == 2) { *(uint16_t*)p = (uint16_t)v; return; }
        }
        if (sz == 2) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; return; }
        p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
        p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
    }

    int run(uint32_t entry_va, uint64_t hi_poison) {
        for (int i = 0; i < 32; ++i) gpr[i] = hi_poison | 0xDEADBEEFu;
        gpr[3] = state_va;
        gpr[20] = (uint64_t)stamp_va; // preloaded by sh3_ppc_call/sh3_ppc_enter on PS3
        cr = 0; lr = 0xFFFFFFFCu; ctr = 0;
        pc = entry_va;
        faulted = false; fault_pc = 0; fault_addr = 0;

        for (int steps = 0; steps < 2000; ++steps) {
            if (pc == 0xFFFFFFFCu) return (int)(int32_t)gpr[3];
            if (pc < code_va || pc >= code_va + (uint32_t)code_words * 4u) {
                fprintf(stderr, "PPC SIM: PC out of bounds 0x%08X\n", pc);
                return -999;
            }
            uint32_t insn = code[(pc - code_va) / 4];
            uint32_t op = insn >> 26;
            uint32_t rt = (insn >> 21) & 31;
            uint32_t ra = (insn >> 16) & 31;
            uint32_t rb = (insn >> 11) & 31;
            int32_t simm = (int16_t)(insn & 0xffff);
            uint32_t uimm = insn & 0xffff;
            uint32_t next_pc = pc + 4;

            if (op == 14) { // addi / li
                uint64_t base = (ra == 0) ? 0ULL : gpr[ra];
                gpr[rt] = base + (uint64_t)(int64_t)simm;
            } else if (op == 15) { // addis / lis
                uint64_t base = (ra == 0) ? 0ULL : gpr[ra];
                gpr[rt] = base + (uint64_t)(int64_t)((int32_t)simm << 16);
            } else if (op == 24) { // ori
                gpr[ra] = gpr[rt] | (uint64_t)uimm;
            } else if (op == 26) { // xori
                gpr[ra] = gpr[rt] ^ (uint64_t)uimm;
            } else if (op == 28) { // andi.
                gpr[ra] = gpr[rt] & (uint64_t)uimm;
                set_cr0_64(gpr[ra]);
            } else if (op == 10) { // cmplwi (L=0 -> 32-bit unsigned!)
                uint32_t a = (uint32_t)gpr[ra];
                uint32_t f = (a < uimm) ? 8u : (a > uimm) ? 4u : 2u;
                cr = (cr & 0x0fffffffu) | (f << 28);
            } else if (op == 11) { // cmpwi (L=0 -> 32-bit signed!)
                int32_t a = (int32_t)gpr[ra];
                uint32_t f = (a < simm) ? 8u : (a > simm) ? 4u : 2u;
                cr = (cr & 0x0fffffffu) | (f << 28);
            } else if (op == 20 || op == 21) { // rlwimi / rlwinm
                uint32_t sh = rb;
                uint32_t mb = (insn >> 6) & 31;
                uint32_t me = (insn >> 1) & 31;
                uint32_t src = (uint32_t)gpr[rt];
                uint32_t rot = (sh == 0) ? src : ((src << sh) | (src >> (32 - sh)));
                uint32_t m = mask32(mb, me);
                if (op == 21) {
                    uint64_t res = (uint64_t)(rot & m);
                    if (mb > me) res |= ((uint64_t)rot << 32);
                    gpr[ra] = res;
                } else {
                    uint64_t m64 = (uint64_t)m;
                    if (mb > me) m64 |= 0xffffffff00000000ULL;
                    uint64_t r64 = ((uint64_t)rot << 32) | (uint64_t)rot;
                    gpr[ra] = (r64 & m64) | (gpr[ra] & ~m64);
                }
                if (insn & 1) set_cr0_64(gpr[ra]);
            } else if (op == 16) { // bc
                uint32_t bo = rt, bi = ra;
                int32_t bd = (int16_t)(insn & 0xfffc);
                bool cond_bit = ((cr >> (31 - bi)) & 1u) != 0;
                bool cond_ok = ((bo & 16) != 0) || (cond_bit == ((bo & 8) != 0));
                if (cond_ok) next_pc = pc + (uint32_t)bd;
            } else if (op == 18) { // b
                int32_t li = (int32_t)(insn & 0x03fffffc);
                if (li & 0x02000000) li |= 0xfc000000;
                next_pc = pc + (uint32_t)li;
            } else if (op == 19) { // blr
                if (insn == 0x4e800020u) next_pc = (uint32_t)lr;
                else { fprintf(stderr, "Unsupported op19 0x%08X\n", insn); return -998; }
            } else if (op == 32) { // lwz (zero-extends to 64!)
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                uint32_t v = load_u(ea, 4);
                if (faulted) { fault_pc = pc; return -100; }
                gpr[rt] = (uint64_t)v;
            } else if (op == 34) { // lbz (zero-extends to 64!)
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                uint32_t v = load_u(ea, 1);
                if (faulted) { fault_pc = pc; return -100; }
                gpr[rt] = (uint64_t)v;
            } else if (op == 42) { // lha (SIGN-EXTENDS to 64!)
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                uint32_t v = load_u(ea, 2);
                if (faulted) { fault_pc = pc; return -100; }
                gpr[rt] = (uint64_t)(int64_t)(int16_t)v;
            } else if (op == 36) { // stw
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                store_u(ea, 4, (uint32_t)gpr[rt]);
                if (faulted) { fault_pc = pc; return -100; }
            } else if (op == 38) { // stb
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                store_u(ea, 1, (uint32_t)gpr[rt]);
                if (faulted) { fault_pc = pc; return -100; }
            } else if (op == 44) { // sth
                uint64_t ea = (ra ? gpr[ra] : 0ULL) + (uint64_t)(int64_t)simm;
                store_u(ea, 2, (uint32_t)gpr[rt]);
                if (faulted) { fault_pc = pc; return -100; }
            } else if (op == 31) {
                uint32_t xo = (insn >> 1) & 1023;
                bool rc = (insn & 1) != 0;
                if (xo == 0) { // cmpw (32-bit signed)
                    int32_t a = (int32_t)gpr[ra], b = (int32_t)gpr[rb];
                    uint32_t f = (a < b) ? 8u : (a > b) ? 4u : 2u;
                    cr = (cr & 0x0fffffffu) | (f << 28);
                } else if (xo == 32) { // cmplw (32-bit unsigned)
                    uint32_t a = (uint32_t)gpr[ra], b = (uint32_t)gpr[rb];
                    uint32_t f = (a < b) ? 8u : (a > b) ? 4u : 2u;
                    cr = (cr & 0x0fffffffu) | (f << 28);
                } else if (xo == 266) { // add (64-bit)
                    gpr[rt] = gpr[ra] + gpr[rb];
                    if (rc) set_cr0_64(gpr[rt]);
                } else if (xo == 40) { // subf (64-bit)
                    gpr[rt] = gpr[rb] - gpr[ra];
                    if (rc) set_cr0_64(gpr[rt]);
                } else if (xo == 104) { // neg (64-bit)
                    gpr[rt] = (uint64_t)(-(int64_t)gpr[ra]);
                    if (rc) set_cr0_64(gpr[rt]);
                } else if (xo == 28) { // and (64-bit)
                    gpr[ra] = gpr[rt] & gpr[rb];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 60) { // andc (64-bit)
                    gpr[ra] = gpr[rt] & ~gpr[rb];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 444) { // or (64-bit)
                    gpr[ra] = gpr[rt] | gpr[rb];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 316) { // xor (64-bit)
                    gpr[ra] = gpr[rt] ^ gpr[rb];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 124) { // nor (64-bit)
                    gpr[ra] = ~(gpr[rt] | gpr[rb]);
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 954) { // extsb (sign-extends to 64!)
                    gpr[ra] = (uint64_t)(int64_t)(int8_t)gpr[rt];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 922) { // extsh (sign-extends to 64!)
                    gpr[ra] = (uint64_t)(int64_t)(int16_t)gpr[rt];
                    if (rc) set_cr0_64(gpr[ra]);
                } else if (xo == 19) { // mfcr / mfocrf
                    if ((insn >> 20) & 1u) {
                        uint32_t fxm = (insn >> 12) & 0xffu;
                        uint32_t mask = 0;
                        for (int f = 0; f < 8; ++f)
                            if (fxm & (1u << (7 - f))) mask |= 0xfu << ((7 - f) * 4);
                        // Poison undefined non-selected CR fields to verify callers mask to CR0.
                        gpr[rt] = (uint64_t)((cr & mask) | (0x05a5a5a5u & ~mask));
                    } else {
                        gpr[rt] = (uint64_t)cr;
                    }
                } else if (xo == 235) { // mullw
                    gpr[rt] = (uint64_t)((int64_t)(int32_t)gpr[ra] * (int64_t)(int32_t)gpr[rb]);
                } else if (xo == 75) { // mulhw (upper 32 undefined -> poison!)
                    int64_t prod = (int64_t)(int32_t)gpr[ra] * (int64_t)(int32_t)gpr[rb];
                    gpr[rt] = 0x55AA000000000000ULL | (uint32_t)(prod >> 32);
                } else if (xo == 11) { // mulhwu (upper 32 undefined -> poison!)
                    uint64_t prod = (uint64_t)(uint32_t)gpr[ra] * (uint64_t)(uint32_t)gpr[rb];
                    gpr[rt] = 0xAA55000000000000ULL | (uint32_t)(prod >> 32);
                } else if (xo == 24) { // slw
                    uint32_t sh = (uint32_t)gpr[rb] & 0x3fu;
                    gpr[ra] = (sh < 32) ? (uint64_t)((uint32_t)gpr[rt] << sh) : 0ULL;
                } else if (xo == 536) { // srw
                    uint32_t sh = (uint32_t)gpr[rb] & 0x3fu;
                    gpr[ra] = (sh < 32) ? (uint64_t)((uint32_t)gpr[rt] >> sh) : 0ULL;
                } else if (xo == 792) { // sraw (sign-extended to 64!)
                    uint32_t sh = (uint32_t)gpr[rb] & 0x3fu;
                    int32_t s = (int32_t)gpr[rt];
                    int32_t res = (sh < 32) ? (s >> sh) : (s < 0 ? -1 : 0);
                    gpr[ra] = (uint64_t)(int64_t)res;
                } else if (xo == 824) { // srawi (sign-extended to 64!)
                    int32_t s = (int32_t)gpr[rt];
                    int32_t res = s >> rb;
                    gpr[ra] = (uint64_t)(int64_t)res;
                } else if (xo == 215) { // stbx
                    uint64_t ea = (ra ? gpr[ra] : 0ULL) + gpr[rb];
                    store_u(ea, 1, (uint32_t)gpr[rt]);
                    if (faulted) { fault_pc = pc; return -100; }
                } else if (xo == 23) { // lwzx
                    uint64_t ea = (ra ? gpr[ra] : 0ULL) + gpr[rb];
                    uint32_t v = load_u(ea, 4);
                    if (faulted) { fault_pc = pc; return -100; }
                    gpr[rt] = (uint64_t)v;
                } else {
                    fprintf(stderr, "Unsupported op31 xo=%u insn=0x%08X\n", xo, insn);
                    return -997;
                }
            } else {
                fprintf(stderr, "Unsupported op=%u insn=0x%08X\n", op, insn);
                return -996;
            }
            pc = next_pc;
        }
        return -995;
    }
};

// ===================== Exact sh4.cpp Reference Interpreter =====================
struct RefSh3 {
    uint32_t r[16], sr, mach, macl, pr, gbr, pc;
    int cycles;
    void step(uint16_t op) {
        int n = (op >> 8) & 15, m = (op >> 4) & 15;
        cycles = 1;
        if ((op & 0xf000) == 0xe000) { r[n] = (uint32_t)(int32_t)(int8_t)op; return; }
        if ((op & 0xf000) == 0x7000) { r[n] += (uint32_t)(int32_t)(int8_t)op; return; }
        if ((op & 0xff00) == 0xc700) { r[0] = ((pc + 4) & ~3u) + (op & 255) * 4; return; }
        if ((op & 0xff00) == 0xc800) { if ((r[0] & (op & 255)) == 0) sr |= T; else sr &= ~T; return; }
        if ((op & 0xff00) == 0xc900) { r[0] &= (op & 255); return; }
        if ((op & 0xff00) == 0xca00) { r[0] ^= (op & 255); return; }
        if ((op & 0xff00) == 0xcb00) { r[0] |= (op & 255); cycles += 2; return; }
        if ((op & 0xff00) == 0x8800) { if (r[0] == (uint32_t)(int32_t)(int8_t)op) sr |= T; else sr &= ~T; return; }
        switch (op & 0xf00f) {
            case 0x6003: r[n] = r[m]; return;
            case 0x6007: r[n] = ~r[m]; return;
            case 0x600a: { uint32_t t = r[m]; r[n] = 0 - t - (sr & T); if (t || (sr & T)) sr |= T; else sr &= ~T; return; }
            case 0x600b: r[n] = 0 - r[m]; return;
            case 0x600c: r[n] = r[m] & 0xff; return;
            case 0x600d: r[n] = r[m] & 0xffff; return;
            case 0x600e: r[n] = (uint32_t)(int32_t)(int8_t)r[m]; return;
            case 0x600f: r[n] = (uint32_t)(int32_t)(int16_t)r[m]; return;
            case 0x6008: r[n] = (r[m] & 0xffff0000u) | ((r[m] & 0xff) << 8) | ((r[m] >> 8) & 0xff); return;
            case 0x6009: r[n] = (r[m] << 16) | (r[m] >> 16); return;
            case 0x2007:
                if (r[n] & 0x80000000u) sr |= Q; else sr &= ~Q;
                if (r[m] & 0x80000000u) sr |= M; else sr &= ~M;
                if ((r[m] ^ r[n]) & 0x80000000u) sr |= T; else sr &= ~T;
                return;
            case 0x3004: {
                uint32_t old_q = sr & Q;
                if (0x80000000u & r[n]) sr |= Q; else sr &= ~Q;
                r[n] = (r[n] << 1) | (sr & T);
                if (!old_q) {
                    if (!(sr & M)) {
                        uint32_t tmp0 = r[n]; r[n] -= r[m];
                        if (!(sr & Q)) { if (r[n] > tmp0) sr |= Q; else sr &= ~Q; }
                        else           { if (r[n] > tmp0) sr &= ~Q; else sr |= Q; }
                    } else {
                        uint32_t tmp0 = r[n]; r[n] += r[m];
                        if (!(sr & Q)) { if (r[n] < tmp0) sr &= ~Q; else sr |= Q; }
                        else           { if (r[n] < tmp0) sr |= Q; else sr &= ~Q; }
                    }
                } else {
                    if (!(sr & M)) {
                        uint32_t tmp0 = r[n]; r[n] += r[m];
                        if (!(sr & Q)) { if (r[n] < tmp0) sr |= Q; else sr &= ~Q; }
                        else           { if (r[n] < tmp0) sr &= ~Q; else sr |= Q; }
                    } else {
                        uint32_t tmp0 = r[n]; r[n] -= r[m];
                        if (!(sr & Q)) { if (r[n] > tmp0) sr &= ~Q; else sr |= Q; }
                        else           { if (r[n] > tmp0) sr |= Q; else sr &= ~Q; }
                    }
                }
                uint32_t qm = sr & (Q | M);
                if (!qm || qm == 0x300u) sr |= T; else sr &= ~T;
                return;
            }
            case 0x300a: {
                uint32_t tmp1 = r[n] - r[m], tmp0 = r[n];
                r[n] = tmp1 - (sr & T);
                if (tmp0 < tmp1) sr |= T; else sr &= ~T;
                if (tmp1 < r[n]) sr |= T;
                return;
            }
            case 0x300e: {
                uint32_t tmp1 = r[n] + r[m], tmp0 = r[n];
                r[n] = tmp1 + (sr & T);
                if (tmp0 > tmp1) sr |= T; else sr &= ~T;
                if (tmp1 > r[n]) sr |= T;
                return;
            }
            case 0x300c: r[n] += r[m]; return;
            case 0x3008: r[n] -= r[m]; return;
            case 0x2009: r[n] &= r[m]; return;
            case 0x200a: r[n] ^= r[m]; return;
            case 0x200b: r[n] |= r[m]; return;
            case 0x2008: if ((r[n] & r[m]) == 0) sr |= T; else sr &= ~T; return;
            case 0x3000: if (r[n] == r[m]) sr |= T; else sr &= ~T; return;
            case 0x3002: if (r[n] >= r[m]) sr |= T; else sr &= ~T; return;
            case 0x3003: if ((int32_t)r[n] >= (int32_t)r[m]) sr |= T; else sr &= ~T; return;
            case 0x3006: if (r[n] > r[m]) sr |= T; else sr &= ~T; return;
            case 0x3007: if ((int32_t)r[n] > (int32_t)r[m]) sr |= T; else sr &= ~T; return;
            case 0x200c: {
                uint32_t tmp = r[n] ^ r[m];
                if (((tmp>>24)&0xff) && ((tmp>>16)&0xff) && ((tmp>>8)&0xff) && (tmp&0xff)) sr &= ~T;
                else sr |= T;
                return;
            }
            case 0x200d: r[n] = ((r[m] & 0xffffu) << 16) | ((r[n] >> 16) & 0xffffu); return;
            case 0x3005: { uint64_t p = (uint64_t)r[n] * (uint64_t)r[m]; macl = (uint32_t)p; mach = (uint32_t)(p >> 32); cycles++; return; }
            case 0x300d: { int64_t p = (int64_t)(int32_t)r[n] * (int64_t)(int32_t)r[m]; macl = (uint32_t)p; mach = (uint32_t)((uint64_t)p >> 32); cycles++; return; }
            case 0x0007: macl = r[n] * r[m]; cycles++; return;
            case 0x200e: macl = (r[n] & 0xffffu) * (r[m] & 0xffffu); return;
            case 0x200f: macl = (uint32_t)((int32_t)(int16_t)r[n] * (int32_t)(int16_t)r[m]); return;
            case 0x400c: {
                if ((r[m] & 0x80000000u) == 0) r[n] <<= (r[m] & 0x1f);
                else if ((r[m] & 0x1f) == 0) r[n] = ((r[n] & 0x80000000u) == 0) ? 0 : 0xffffffffu;
                else r[n] = (uint32_t)((int32_t)r[n] >> ((~r[m] & 0x1f) + 1));
                return;
            }
            case 0x400d: {
                if ((r[m] & 0x80000000u) == 0) r[n] <<= (r[m] & 0x1f);
                else if ((r[m] & 0x1f) == 0) r[n] = 0;
                else r[n] = r[n] >> ((~r[m] & 0x1f) + 1);
                return;
            }
        }
        switch (op & 0xf0ff) {
            case 0x0029: r[n] = sr & T; return;
            case 0x000a: r[n] = mach; return;
            case 0x001a: r[n] = macl; return;
            case 0x002a: r[n] = pr; return;
            case 0x400a: mach = r[n]; return;
            case 0x401a: macl = r[n]; return;
            case 0x402a: pr = r[n]; return;
            case 0x0002: r[n] = sr; return;
            case 0x0012: r[n] = gbr; return;
            case 0x401e: gbr = r[n]; return;
            case 0x4010: r[n]--; if (r[n] == 0) sr |= T; else sr &= ~T; return;
            case 0x4011: if ((int32_t)r[n] >= 0) sr |= T; else sr &= ~T; return;
            case 0x4015: if ((int32_t)r[n] > 0) sr |= T; else sr &= ~T; return;
            case 0x4008: r[n] <<= 2; return;
            case 0x4018: r[n] <<= 8; return;
            case 0x4028: r[n] <<= 16; return;
            case 0x4009: r[n] >>= 2; return;
            case 0x4019: r[n] >>= 8; return;
            case 0x4029: r[n] >>= 16; return;
            case 0x4024: { uint32_t t = (r[n] >> 31) & 1; r[n] = (r[n] << 1) | (sr & 1); sr = (sr & ~1u) | t; return; }
            case 0x4025: { uint32_t t = (sr & 1) << 31; sr = (sr & ~1u) | (r[n] & 1); r[n] = (r[n] >> 1) | t; return; }
            case 0x4000: case 0x4020: sr = (sr & ~1u) | ((r[n] >> 31) & 1); r[n] <<= 1; return;
            case 0x4001: sr = (sr & ~1u) | (r[n] & 1); r[n] >>= 1; return;
            case 0x4021: sr = (sr & ~1u) | (r[n] & 1); r[n] = (uint32_t)((int32_t)r[n] >> 1); return;
            case 0x4004: sr = (sr & ~1u) | ((r[n] >> 31) & 1); r[n] = (r[n] << 1) | (r[n] >> 31); return;
            case 0x4005: sr = (sr & ~1u) | (r[n] & 1); r[n] = (r[n] >> 1) | (r[n] << 31); return;
        }
        switch (op) {
            case 0x0009: return;
            case 0x0019: sr &= ~(M | Q | T); return;
            case 0x0008: sr &= ~T; return;
            case 0x0018: sr |= T; return;
            case 0x0028: mach = 0; macl = 0; return;
        }
    }
};

static uint32_t code_buf[Sh3Ppc::WIN_WORDS];
static uint8_t  ram_buf[8 * 1024 * 1024];
static uint8_t  rom_buf[4 * 1024 * 1024];
static uint8_t  stamp_buf[1 << 18];

struct SplitLayout {
    uint32_t hot_va, cold_va;
    unsigned hwords, cwords;
    bool ok;
};

// Emit exits into cold_buf and place hot at code_buf[0] and cold at the far
// top of the 32 KiB window so every run exercises worst-case +32 KiB bc reach.
static SplitLayout finalize_split(Ppc64Sim &sim, Sh3Ppc::Compiler &c) {
    SplitLayout sl = { sim.code_va, sim.code_va, 0, 0, false };
    memset(code_buf, 0, sizeof(code_buf));
    if (!c.emit_exits()) return sl;
    unsigned hw = c.hot_used();
    unsigned cw = c.cold_used();
    unsigned cold_off = Sh3Ppc::WIN_WORDS - cw;
    if (hw > cold_off) return sl;
    sl.hot_va = sim.code_va;
    sl.cold_va = sim.code_va + cold_off * 4u;
    sl.hwords = hw;
    sl.cwords = cw;
    sl.ok = c.finalize(code_buf, code_buf + cold_off, sl.hot_va, sl.cold_va);
    sim.code_words = Sh3Ppc::WIN_WORDS;
    return sl;
}

static bool has_forbidden_insn(const SplitLayout &sl) {
    for (unsigned wi = 0; wi < sl.hwords; ++wi) {
        uint32_t w = code_buf[wi];
        if ((w & 0xfc1fffffu) == 0x7c000026u) return true;
        if ((w >> 26) == 28u || (w >> 26) == 29u) return true;
        if ((w >> 26) == 21u && (w & 1u)) return true;
    }
    unsigned coff = Sh3Ppc::WIN_WORDS - sl.cwords;
    for (unsigned wi = 0; wi < sl.cwords; ++wi) {
        uint32_t w = code_buf[coff + wi];
        if ((w & 0xfc1fffffu) == 0x7c000026u) return true;
        if ((w >> 26) == 28u || (w >> 26) == 29u) return true;
        if ((w >> 26) == 21u && (w & 1u)) return true;
    }
    return false;
}

static const uint32_t VALS[] = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x0000007fu, 0x00000080u, 0x000000ffu,
    0x00007fffu, 0x00008000u, 0x0000ffffu, 0x7fffffffu, 0x80000000u, 0x80000001u,
    0xffffffe0u, 0xffffffdfu, 0xfffffffcu, 0xfffffffeu, 0xffffffffu, 0x12345678u,
    0x80800001u, 0x01020304u, 0x01020004u, 0xfe008001u, 0x00ff00ffu, 0xff00ff00u
};
static const int NVALS = sizeof(VALS) / sizeof(VALS[0]);

struct OpSpec { const char *name; uint16_t op; bool two_reg; };

int main() {
    Sh3Ppc::ram_window.base = (UINT8*)(uintptr_t)0x4c000000u;
    Sh3Ppc::ram_window.start = 0x0c000000u;
    Sh3Ppc::ram_window.span = 0x01000000u;
    Sh3Ppc::ram_window.mask = 0x007fffffu;
    Sh3Ppc::ram_window.watch = 0x0c002310u;
    Sh3Ppc::ram_window.span_bits = 24;
    Sh3Ppc::ram_window.backing_bits = 23;
    sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
    sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
    sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;

    Ppc64Sim sim;
    memset(&sim, 0, sizeof(sim));
    sim.fm_base = 0x40000000u;
    sim.ram = ram_buf;
    sim.rom = rom_buf;
    sim.stamp = stamp_buf;
    sim.stamp_va = 0x20000000u;
    sim.state_va = 0x10000000u;
    sim.st = &sh3_ppc_state;
    sim.code_va = 0x01000000u;
    sim.code = code_buf;

    static const OpSpec ops[] = {
        {"MOV #imm", 0xe180, false}, {"ADD #imm", 0x71ff, false},
        {"MOVA",     0xc705, false},
        {"TST #imm", 0xc8ff, false}, {"AND #imm", 0xc955, false},
        {"XOR #imm", 0xca55, false}, {"OR #imm",  0xcb55, false},
        {"CMP/EQ #imm", 0x88fe, false},
        {"MOV Rm,Rn",  0x6123, true}, {"NOT Rm,Rn",  0x6127, true},
        {"NEGC Rm,Rn", 0x612a, true}, {"NEG Rm,Rn",  0x612b, true},
        {"EXTU.B",     0x612c, true}, {"EXTU.W",     0x612d, true},
        {"EXTS.B",     0x612e, true}, {"EXTS.W",     0x612f, true},
        {"SWAP.B",     0x6128, true}, {"SWAP.W",     0x6129, true},
        {"DIV1",       0x3124, true}, {"DIV0S",      0x2127, true},
        {"SUBC",       0x312a, true}, {"ADDC",       0x312e, true},
        {"ADD",        0x312c, true}, {"SUB",        0x3128, true},
        {"AND",        0x2129, true}, {"XOR",        0x212a, true},
        {"OR",         0x212b, true}, {"TST",        0x2128, true},
        {"CMP/EQ",     0x3120, true}, {"CMP/HS",     0x3122, true},
        {"CMP/GE",     0x3123, true}, {"CMP/HI",     0x3126, true},
        {"CMP/GT",     0x3127, true}, {"CMP/STR",    0x212c, true},
        {"XTRCT",      0x212d, true},
        {"DMULU.L",    0x3125, true}, {"DMULS.L",    0x312d, true},
        {"MUL.L",      0x0127, true}, {"MULU.W",     0x212e, true},
        {"MULS.W",     0x212f, true},
        {"SHAD",       0x412c, true}, {"SHLD",       0x412d, true},
        {"MOVT",       0x0129, false},
        {"STS MACH",   0x010a, false}, {"STS MACL",  0x011a, false}, {"STS PR", 0x012a, false},
        {"LDS MACH",   0x410a, false}, {"LDS MACL",  0x411a, false}, {"LDS PR", 0x412a, false},
        {"STC SR",     0x0102, false}, {"STC GBR",   0x0112, false}, {"LDC GBR", 0x411e, false},
        {"DT",         0x4110, false}, {"CMP/PZ",    0x4111, false}, {"CMP/PL", 0x4115, false},
        {"SHLL2",      0x4108, false}, {"SHLL8",     0x4118, false}, {"SHLL16", 0x4128, false},
        {"SHLR2",      0x4109, false}, {"SHLR8",     0x4119, false}, {"SHLR16", 0x4129, false},
        {"ROTCL",      0x4124, false}, {"ROTCR",     0x4125, false},
        {"SHLL",       0x4100, false}, {"SHAL",      0x4120, false},
        {"SHLR",       0x4101, false}, {"SHAR",      0x4121, false},
        {"ROTL",       0x4104, false}, {"ROTR",      0x4105, false},
        {"NOP",        0x0009, false}, {"DIV0U",     0x0019, false},
        {"CLRT",       0x0008, false}, {"SETT",      0x0018, false},
        {"CLRMAC",     0x0028, false},
    };
    const int NOPS = sizeof(ops) / sizeof(ops[0]);
    int total_fails = 0;

    const uint16_t pre_ops[7][2] = {
        {0x0009, 0x0009}, // clean + clean
        {0x7101, 0x7201}, // ADD#1 + ADD#1
        {0x611f, 0x622f}, // EXTS.W + EXTS.W
        {0x6117, 0x6227}, // NOT + NOT
        {0x6117, 0x0009}, // asym: R1 NOT(hi=FFFF), R2 clean
        {0x0009, 0x6227}, // asym: R1 clean, R2 NOT(hi=FFFF)
        {0x7101, 0x622f}, // asym: R1 ADD#1, R2 EXTS.W
    };
    const char *pre_names[7] = {
        "clean", "ADD#1", "EXTS.W", "NOT", "asym(R1=NOT)", "asym(R2=NOT)", "asym(ADD+EXTS)"
    };

    for (int oi = 0; oi < NOPS; ++oi) {
        int op_fails = 0;
        for (int same_reg = 0; same_reg <= (ops[oi].two_reg ? 1 : 0); ++same_reg) {
            uint16_t test_op = ops[oi].op;
            if (same_reg) test_op = (uint16_t)((test_op & 0xff0fu) | 0x0010u);
            for (int pm = 0; pm < 7; ++pm) {
                uint16_t seq[3] = { pre_ops[pm][0], pre_ops[pm][1], test_op };
                if ((ops[oi].op >= 0xc800 && ops[oi].op <= 0xcb00) || (ops[oi].op & 0xff00) == 0x8800) {
                    if (pm >= 4) continue;
                    seq[0] = (pm == 1) ? 0x7001 : (pm == 2) ? 0x600f : (pm == 3) ? 0x6007 : 0x0009;
                }
                Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, seq);
                for (int k = 0; k < 3; ++k) {
                    c.pc = 0x0c001000u + k * 2;
                    if (!c.instruction(seq[k])) {
                        printf("UNSUPPORTED: %s op=0x%04X\n", ops[oi].name, seq[k]);
                        op_fails++;
                        break;
                    }
                    c.cycles++;
                }
                c.finish(0x0c001006u, c.cycles, 1, true, false);
                SplitLayout sl = finalize_split(sim, c);
                if (!sl.ok || has_forbidden_insn(sl)) {
                    printf("P0-1/SPLIT FAIL %s: ok=%d\n", ops[oi].name, (int)sl.ok);
                    op_fails++;
                }

                for (int iv = 0; iv < NVALS; ++iv) {
                    for (int jv = 0; jv < (ops[oi].two_reg ? NVALS : 1); ++jv) {
                        for (int sr_case = 0; sr_case < 8; ++sr_case) {
                            uint32_t init_sr = 0x40000000u |
                                ((sr_case & 1) ? T : 0) |
                                ((sr_case & 2) ? Q : 0) |
                                ((sr_case & 4) ? M : 0);
                            memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
                            sh3_ppc_state.r[0] = VALS[iv];
                            sh3_ppc_state.r[1] = VALS[iv];
                            sh3_ppc_state.r[2] = VALS[jv];
                            sh3_ppc_state.sr = init_sr;
                            sh3_ppc_state.mach = 0x11223344u;
                            sh3_ppc_state.macl = 0x55667788u;
                            sh3_ppc_state.pr = 0x0c012346u;
                            sh3_ppc_state.gbr = 0x0c020000u;
                            sh3_ppc_state.icount = 100;
                            sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
                            sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
                            sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;

                            RefSh3 ref;
                            memset(&ref, 0, sizeof(ref));
                            memcpy(ref.r, sh3_ppc_state.r, sizeof(ref.r));
                            ref.sr = init_sr; ref.mach = sh3_ppc_state.mach;
                            ref.macl = sh3_ppc_state.macl; ref.pr = sh3_ppc_state.pr;
                            ref.gbr = sh3_ppc_state.gbr;
                            int ref_cyc = 0;
                            for (int k = 0; k < 3; ++k) {
                                ref.pc = 0x0c001000u + k * 2;
                                ref.step(seq[k]);
                                ref_cyc += ref.cycles;
                            }

                            int rc = sim.run(sim.code_va, 0xCAFEBABE00000000ULL);
                            bool diff = (rc != 1) ||
                                (sim.gpr[20] != (uint64_t)sim.stamp_va) ||
                                (sh3_ppc_state.r[0] != ref.r[0]) ||
                                (sh3_ppc_state.r[1] != ref.r[1]) ||
                                (sh3_ppc_state.r[2] != ref.r[2]) ||
                                (sh3_ppc_state.sr   != ref.sr)   ||
                                (sh3_ppc_state.mach != ref.mach) ||
                                (sh3_ppc_state.macl != ref.macl) ||
                                (sh3_ppc_state.pr   != ref.pr)   ||
                                (sh3_ppc_state.gbr  != ref.gbr)  ||
                                (sh3_ppc_state.total != ref_cyc);
                            if (diff) {
                                if (op_fails < 2) {
                                    printf("FAIL %-12s (op=%04x same=%d pre=%s) in=(r1=%08x r2=%08x sr=%08x): "
                                           "DRC(rc=%d r0=%08x r1=%08x r2=%08x sr=%08x mach=%08x macl=%08x cyc=%d) != "
                                           "REF(r0=%08x r1=%08x r2=%08x sr=%08x mach=%08x macl=%08x cyc=%d)\n",
                                           ops[oi].name, test_op, same_reg, pre_names[pm],
                                           VALS[iv], VALS[jv], init_sr,
                                           rc, sh3_ppc_state.r[0], sh3_ppc_state.r[1], sh3_ppc_state.r[2],
                                           sh3_ppc_state.sr, sh3_ppc_state.mach, sh3_ppc_state.macl, sh3_ppc_state.total,
                                           ref.r[0], ref.r[1], ref.r[2], ref.sr, ref.mach, ref.macl, ref_cyc);
                                }
                                op_fails++;
                            }
                        }
                    }
                }
            }
        }
        if (op_fails > 0) {
            printf("  --> SUMMARY: %s had %d failures!\n", ops[oi].name, op_fails);
            total_fails += op_fails;
        }
    }
    printf("=== [1/2] ALU/SHIFT/MUL/DIV/CMP DIFFERENTIAL AUDIT: %d opcodes tested, total_fails=%d ===\n", NOPS, total_fails);

    // 2. Test Fastmem memory path + upper-32 pollution on base address!
    int fm_fails = 0;
    for (int i = 0; i < 4096; ++i) {
        ram_buf[0x1000 + i] = (uint8_t)((i * 37 + 0x83) & 0xff);
        rom_buf[0x1000 + i] = (uint8_t)((i * 53 + 0x91) & 0xff);
    }
    struct MemCase {
        const char *desc;
        uint16_t op;
        uint32_t addr;
        uint32_t wval;
        int expect_rc; // 1=done, 0=guard(0), 2=service_opcode, -100=fastmem page fault
        uint32_t expect_r1;
        uint32_t expect_r2;
    };
    uint8_t b0 = ram_buf[0x1000], b1 = ram_buf[0x1001], b2 = ram_buf[0x1002], b3 = ram_buf[0x1003];
    uint32_t exp_b = (uint32_t)(int32_t)(int8_t)b0;
    uint32_t exp_w = (uint32_t)(int32_t)(int16_t)((b0<<8)|b1);
    uint32_t exp_l = ((uint32_t)b0<<24)|((uint32_t)b1<<16)|((uint32_t)b2<<8)|b3;
    uint8_t rb0 = rom_buf[0x1000], rb1 = rom_buf[0x1001], rb2 = rom_buf[0x1002], rb3 = rom_buf[0x1003];
    uint32_t rexp_l = ((uint32_t)rb0<<24)|((uint32_t)rb1<<16)|((uint32_t)rb2<<8)|rb3;

    MemCase mcases[] = {
        {"RAM RD.B P0",      0x6120, 0x0c001000u, 0, 1, exp_b, 0x0c001000u},
        {"RAM RD.W P2(AC)",  0x6121, 0xac001000u, 0, 1, exp_w, 0xac001000u},
        {"RAM RD.L P1(8C)",  0x6122, 0x8c001000u, 0, 1, exp_l, 0x8c001000u},
        {"RAM MIRROR RD.L",  0x6122, 0x0c801000u, 0, 1, exp_l, 0x0c801000u},
        {"RAM RD.L @R2+",    0x6126, 0x0c001000u, 0, 1, exp_l, 0x0c001004u},
        {"RAM RD.L @R1+,R1", 0x6116, 0x0c001000u, 0, 1, exp_l, 0x0c001000u},
        {"ROM RD.L",         0x6122, 0x00001000u, 0, 1, rexp_l, 0x00001000u},
        {"ROM WR.L guard",   0x2212, 0x00001000u, 0x11223344u, 0, 0, 0x00001000u},
        {"ROM WR.B guard",   0x2210, 0x003fffffu, 0x55u, 0, 0, 0x003fffffu},
        {"WATCH RD.L",       0x6122, 0x0c002310u, 0, 2, 0, 0x0c002310u},
        {"P4 RD.L guard",    0x6122, 0xe0000000u, 0, 2, 0, 0xe0000000u},
        {"P4 CACHE guard",   0x6122, 0xf0000000u, 0, 2, 0, 0xf0000000u},
        {"UNALIGN RD.W",     0x6121, 0x0c001001u, 0, 2, 0, 0x0c001001u},
        {"UNALIGN RD.L",     0x6122, 0x0c001002u, 0, 2, 0, 0x0c001002u},
        {"MMIO RD.L fault",  0x6122, 0x18000010u, 0, -100, 0, 0x18000010u},
        {"MMIO WR.L fault",  0x2212, 0x10c00000u, 0x12345678u, -100, 0, 0x10c00000u},
        {"RAM WR.L + stamp", 0x2212, 0x0c002000u, 0xaabbccddu, 1, 0, 0x0c002000u},
        {"RAM WR.L @-R2",    0x2216, 0x0c002004u, 0xdeadc0deu, 1, 0, 0x0c002000u},
        {"MIRROR WR.L+stp",  0x2212, 0x0c802040u, 0x55667788u, 1, 0, 0x0c802040u},
    };
    for (int ci = 0; ci < (int)(sizeof(mcases)/sizeof(mcases[0])); ++ci) {
        const MemCase &mc = mcases[ci];
        memset(stamp_buf, 0, sizeof(stamp_buf));
        uint16_t seq[2] = { (uint16_t)((mc.op == 0x6116) ? 0x7104 : 0x7204), mc.op };
        Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c005000u, (const UINT16*)(uintptr_t)0x4c005000u);
        c.pc = 0x0c005000u; c.instruction(seq[0]); c.cycles++;
        c.pc = 0x0c005002u; c.instruction(seq[1]); c.cycles++;
        c.finish(0x0c005004u, c.cycles, 1, true, false);
        c.protect_code(2);
        SplitLayout sl = finalize_split(sim, c);

        memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
        sh3_ppc_state.r[1] = (mc.op == 0x6116) ? (mc.addr - 4u) : mc.wval;
        sh3_ppc_state.r[2] = mc.addr - 4u;
        sh3_ppc_state.icount = 100;
        sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
        sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
        sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;

        int rc = sim.run(sim.code_va, 0xFFFFFFFF00000000ULL);
        int rc_class = (rc == -100) ? -100 : (rc & 3);
        bool p0_bad = !sl.ok || has_forbidden_insn(sl);
        for (unsigned wi = 0; wi < sl.hwords; ++wi) {
            uint32_t w = code_buf[wi];
            if ((w & 0xfc1fffffu) == (0x80030000u | (uint32_t)(offsetof(Sh3PpcState, code_stamp) & 0xffffu))) {
                printf("P0-1 FAIL %-18s: found code_stamp reload 0x%08X\n", mc.desc, w); p0_bad = true;
            }
        }
        if (sim.gpr[20] != (uint64_t)sim.stamp_va) {
            printf("P0-1 FAIL %-18s: r20 clobbered 0x%llX\n", mc.desc, (unsigned long long)sim.gpr[20]); p0_bad = true;
        }
        if (p0_bad) fm_fails++;
        if (rc_class != mc.expect_rc) {
            printf("FM FAIL %-18s: rc=%d (class=%d) expect=%d faddr=0x%08X\n",
                   mc.desc, rc, rc_class, mc.expect_rc, sim.fault_addr);
            fm_fails++;
        } else if (mc.expect_rc == 1 && (mc.op & 0xf000) == 0x6000) {
            if (sh3_ppc_state.r[1] != mc.expect_r1 || (mc.op != 0x6116 && sh3_ppc_state.r[2] != mc.expect_r2)) {
                printf("FM DATA FAIL %-18s: r1=%08X(exp %08X) r2=%08X(exp %08X)\n",
                       mc.desc, sh3_ppc_state.r[1], mc.expect_r1, sh3_ppc_state.r[2], mc.expect_r2);
                fm_fails++;
            }
        } else if (mc.expect_rc == 1 && (mc.op & 0xf000) == 0x2000) {
            uint32_t eff_addr = (mc.op == 0x2216) ? (mc.addr - 4u) : mc.addr;
            uint32_t off = (eff_addr & 0x7fffffu);
            uint32_t got = ((uint32_t)ram_buf[off]<<24)|((uint32_t)ram_buf[off+1]<<16)|((uint32_t)ram_buf[off+2]<<8)|ram_buf[off+3];
            uint32_t stp = stamp_buf[off >> 6];
            if (got != mc.wval || stp != 1 || sh3_ppc_state.r[2] != mc.expect_r2) {
                printf("FM WRITE/STAMP FAIL %-18s: got=%08X(exp %08X) stamp=%u r2=%08X(exp %08X)\n",
                       mc.desc, got, mc.wval, stp, sh3_ppc_state.r[2], mc.expect_r2);
                fm_fails++;
            }
        }
    }
    printf("=== [2/3] FASTMEM AUDIT: %d cases tested, fm_fails=%d ===\n",
           (int)(sizeof(mcases)/sizeof(mcases[0])), fm_fails);

    // 3. Control-flow audit (BF, BT, BF/S, BT/S with fusion, BRA, BSR, BRAF, BSRF, JMP, JSR, RTS)
    int cf_fails = 0;
    struct CfCase {
        const char *name;
        uint16_t seq[6];
        int len;
        uint32_t init_sr;
        uint32_t init_r1;
        uint32_t init_pr;
        uint32_t exp_pc;
        uint32_t exp_r1;
        uint32_t exp_pr;
        int exp_cycles;
    };
    // Base PC = 0x0c001000
    CfCase cfcases[] = {
        // BT +4 (target = 0x0c001000+4+4*2 = 0x0c00100c) when T=1: taken, cycles=3
        {"BT taken",     {0x8904, 0x7101, 0x0009}, 3, 1, 10, 0x999, 0x0c00100cu, 10, 0x999, 3},
        // BT +4 when T=0: fallthrough executes ADD #1,R1 then NOP -> pc=0x0c001006, r1=11, cycles=3
        {"BT not-taken", {0x8904, 0x7101, 0x0009}, 3, 0, 10, 0x999, 0x0c001006u, 11, 0x999, 3},
        // BF +4 when T=0: taken, cycles=3
        {"BF taken",     {0x8b04, 0x7101, 0x0009}, 3, 0, 10, 0x999, 0x0c00100cu, 10, 0x999, 3},
        // BF/S +4; ADD #5,R1; ADD #7,R1 -> T=0 taken: executes delay slot ADD #5,R1 -> r1=15, pc=0x0c00100c, cycles=3 (2+1)
        {"BF/S taken",   {0x8f04, 0x7105, 0x7107}, 3, 0, 10, 0x999, 0x0c00100cu, 15, 0x999, 3},
        // BF/S +4; ADD #5,R1; ADD #7,R1 -> T=1 not-taken: executes both ADDs -> r1=22, pc=0x0c001006, cycles=3 (1+1+1)
        {"BF/S not-tkn", {0x8f04, 0x7105, 0x7107}, 3, 1, 10, 0x999, 0x0c001006u, 22, 0x999, 3},
        // BT/S +4; ADD #5,R1; ADD #7,R1 -> T=1 taken: r1=15, pc=0x0c00100c, cycles=3
        {"BT/S taken",   {0x8d04, 0x7105, 0x7107}, 3, 1, 10, 0x999, 0x0c00100cu, 15, 0x999, 3},
        // BRA +4; ADD #5,R1 -> target = 0x0c00100c, r1=15, cycles=3 (2+1)
        {"BRA + slot",   {0xa004, 0x7105, 0x0009}, 3, 0, 10, 0x999, 0x0c00100cu, 15, 0x999, 3},
        // BSR +4; ADD #5,R1 -> target = 0x0c00100c, pr = 0x0c001004, r1=15, cycles=3
        {"BSR + slot",   {0xb004, 0x7105, 0x0009}, 3, 0, 10, 0x999, 0x0c00100cu, 15, 0x0c001004u, 3},
        // JSR @R1; ADD #5,R1 -> target = old R1 (0x0c002000), pr = 0x0c001004, r1 = old+5, cycles=3
        {"JSR @R1+slot", {0x410b, 0x7105, 0x0009}, 3, 0, 0x0c002000u, 0x999, 0x0c002000u, 0x0c002005u, 0x0c001004u, 3},
        // JMP @R1; ADD #5,R1 -> target = old R1, cycles=2 (1+1)
        {"JMP @R1+slot", {0x412b, 0x7105, 0x0009}, 3, 0, 0x0c002000u, 0x999, 0x0c002000u, 0x0c002005u, 0x999, 2},
        // RTS; ADD #5,R1 -> target = PR, r1=15, cycles=3
        {"RTS + slot",   {0x000b, 0x7105, 0x0009}, 3, 0, 10, 0x0c003000u, 0x0c003000u, 15, 0x0c003000u, 3},
        // BRAF R1; ADD #5,R1 -> target = pc+4+old_r1 = 0x0c001014, r1=0x15, cycles=3
        {"BRAF + slot",  {0x0123, 0x7105, 0x0009}, 3, 0, 0x10u, 0x999, 0x0c001014u, 0x15u, 0x999, 3},
        // BSRF R1; ADD #5,R1 -> target = 0x0c001014, pr=0x0c001004, r1=0x15, cycles=3
        {"BSRF + slot",  {0x0103, 0x7105, 0x0009}, 3, 0, 0x10u, 0x999, 0x0c001014u, 0x15u, 0x0c001004u, 3},
    };
    for (int ci = 0; ci < (int)(sizeof(cfcases)/sizeof(cfcases[0])); ++ci) {
        const CfCase &cf = cfcases[ci];
        Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, cf.seq);
        int count = 0;
        for (; count < cf.len; ++count) {
            if (c.fuse_active && c.fuse_left == 0) break;
            c.pc = 0x0c001000u + count * 2;
            if (c.control(cf.seq[count], count + 1 < cf.len ? cf.seq[count + 1] : -1)) {
                if (c.ended) { count += c.folded_slot ? 2 : 1; break; }
                continue;
            }
            c.instruction(cf.seq[count]);
            c.cycles++;
            if (c.fuse_active && c.fuse_left > 0) --c.fuse_left;
        }
        if (!c.ended) c.finish(0x0c001000u + count * 2, c.cycles, 1, true, false);
        SplitLayout sl = finalize_split(sim, c);

        memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
        sh3_ppc_state.r[1] = cf.init_r1;
        sh3_ppc_state.sr = cf.init_sr;
        sh3_ppc_state.pr = cf.init_pr;
        sh3_ppc_state.icount = 100;
        sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
        sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
        sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;

        int rc = sim.run(sim.code_va, 0xCAFEBABE00000000ULL);
        if (!sl.ok || has_forbidden_insn(sl)) {
            printf("P0-1/SPLIT FAIL %-14s: ok=%d\n", cf.name, (int)sl.ok);
            cf_fails++;
        }
        if (sim.gpr[20] != (uint64_t)sim.stamp_va) {
            printf("P0-1 FAIL %-14s: r20 clobbered 0x%llX\n", cf.name, (unsigned long long)sim.gpr[20]);
            cf_fails++;
        }
        if (rc != 1 || sh3_ppc_state.pc != cf.exp_pc || sh3_ppc_state.r[1] != cf.exp_r1 ||
            sh3_ppc_state.pr != cf.exp_pr || sh3_ppc_state.total != cf.exp_cycles) {
            printf("CF FAIL %-14s: rc=%d pc=%08X(exp %08X) r1=%08X(exp %08X) pr=%08X(exp %08X) cyc=%d(exp %d)\n",
                   cf.name, rc, sh3_ppc_state.pc, cf.exp_pc, sh3_ppc_state.r[1], cf.exp_r1,
                   sh3_ppc_state.pr, cf.exp_pr, sh3_ppc_state.total, cf.exp_cycles);
            cf_fails++;
        }
    }
    printf("=== [3/3] CONTROL-FLOW AUDIT: %d cases tested, cf_fails=%d ===\n",
           (int)(sizeof(cfcases)/sizeof(cfcases[0])), cf_fails);

    // 4. Exhaustive ANDI elimination (TST #imm / AND #imm masks + slow-path align)
    //    and JIT T COPY (T_CR0, T_ZERO, T_ONE, T_COPY via r21) differential audit.
    int tc_fails = 0;
    int tc_cases = 0;
    const uint32_t imm_masks[] = { 0x00, 0x01, 0x02, 0x06, 0x0f, 0x18, 0x55, 0x7f, 0x80, 0x81, 0xaa, 0xff };
    for (int mi = 0; mi < (int)(sizeof(imm_masks)/sizeof(imm_masks[0])); ++mi) {
        uint32_t m = imm_masks[mi];
        uint16_t tst_and_ops[2] = { (uint16_t)(0xc800u | m), (uint16_t)(0xc900u | m) };
        for (int kind = 0; kind < 2; ++kind) {
            uint16_t seq[1] = { tst_and_ops[kind] };
            Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, seq);
            c.pc = 0x0c001000u;
            c.instruction(seq[0]);
            c.cycles++;
            c.finish(0x0c001002u, c.cycles, 1, true, false);
            SplitLayout sl = finalize_split(sim, c);
            if (!sl.ok || has_forbidden_insn(sl)) {
                printf("MASK FAIL op=%04X: ok=%d\n", seq[0], (int)sl.ok);
                tc_fails++;
            }
            for (int iv = 0; iv < NVALS; ++iv) {
                memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
                sh3_ppc_state.r[0] = VALS[iv];
                sh3_ppc_state.sr = 0x40000300u; // M=1, Q=1, T=0
                sh3_ppc_state.icount = 100;
                sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
                sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
                sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;
                RefSh3 ref;
                memset(&ref, 0, sizeof(ref));
                ref.r[0] = VALS[iv]; ref.sr = sh3_ppc_state.sr; ref.pc = 0x0c001000u;
                ref.step(seq[0]);
                int rc = sim.run(sim.code_va, 0xCAFEBABE00000000ULL);
                if (rc != 1 || sh3_ppc_state.r[0] != ref.r[0] || sh3_ppc_state.sr != ref.sr) {
                    printf("MASK DATA FAIL op=%04X r0_in=%08X got=(%08X,%08X) exp=(%08X,%08X)\n",
                           seq[0], VALS[iv], sh3_ppc_state.r[0], sh3_ppc_state.sr, ref.r[0], ref.sr);
                    tc_fails++;
                }
                tc_cases++;
            }
        }
    }

    // Slow-path alignment check (no ram_window -> forces else branch at L1063)
    {
        Sh3Ppc::RamWindow saved_win = Sh3Ppc::ram_window;
        Sh3Ppc::ram_window.base = NULL;
        g_sh3_fm.ready = 0;
        for (int sz_i = 0; sz_i < 2; ++sz_i) {
            uint16_t mop = sz_i ? 0x6122u : 0x6121u; // MOV.L / MOV.W @R2, R1
            uint16_t seq[1] = { mop };
            Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, seq);
            c.pc = 0x0c001000u;
            c.instruction(mop);
            c.cycles++;
            c.finish(0x0c001002u, c.cycles, 1, true, false);
            SplitLayout sl = finalize_split(sim, c);
            if (!sl.ok || has_forbidden_insn(sl)) {
                printf("SLOWPATH FAIL op=%04X ok=%d\n", mop, (int)sl.ok);
                tc_fails++;
            }
            // Test unaligned address triggers service guard exit (rc & 3 == 2)
            memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
            sh3_ppc_state.r[2] = sz_i ? 0x0c001002u : 0x0c001001u;
            sh3_ppc_state.icount = 100;
            sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
            sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;
            int rc = sim.run(sim.code_va, 0xFFFFFFFF00000000ULL);
            if ((rc & 3) != 2) {
                printf("SLOWPATH UNALIGN FAIL op=%04X rc=%d\n", mop, rc);
                tc_fails++;
            }
            tc_cases++;
        }
        Sh3Ppc::ram_window = saved_win;
        g_sh3_fm.ready = 1;
    }

    // JIT T COPY + T_CR0 + T_ZERO/T_ONE tests (with real RefSh3 verification on RAM-safe sequences)
    struct TCopyCase {
        const char *name;
        uint16_t seq[10];
        int len;
        uint32_t r0, r1, r2, r3, sr;
        int expect_t_mode;      // 0=any, 1=must use T_CR0 (no sr lwz/rlwinm/cmpwi before bc), 2=must use T_ZERO/T_ONE (no bc), 3=must use T_COPY (r21, no sr lwz)
    };
    const uint32_t sr_load_word = 0x80030000u | (uint32_t)(offsetof(Sh3PpcState, sr) & 0xffffu);
    TCopyCase tccases[] = {
        // T_CR0 direct branch (both taken & not-taken)
        {"CMP/EQ+BT tkn",     {0x3120, 0x8904, 0x7101, 0x0009}, 4, 0, 5, 5, 0, 0, 1},
        {"CMP/EQ+BT ntk",     {0x3120, 0x8904, 0x7101, 0x0009}, 4, 0, 5, 6, 0, 0, 1},
        {"CMP/EQ+BF tkn",     {0x3120, 0x8b04, 0x7101, 0x0009}, 4, 0, 5, 6, 0, 0, 1},
        {"CMP/EQ+BF ntk",     {0x3120, 0x8b04, 0x7101, 0x0009}, 4, 0, 5, 5, 0, 0, 1},
        {"CMP/STR+BT tkn",    {0x212c, 0x8904, 0x7101, 0x0009}, 4, 0, 0x11220044u, 0x55660088u, 0, 0, 1},
        {"CMP/STR+BF tkn",    {0x212c, 0x8b04, 0x7101, 0x0009}, 4, 0, 0x11223344u, 0x55667788u, 0, 0, 1},
        {"CMP/HI+BT tkn",     {0x3126, 0x8904, 0x7101, 0x0009}, 4, 0, 0x80000000u, 1u, 0, 0, 1},
        {"CMP/HS+BF tkn",     {0x3122, 0x8b04, 0x7101, 0x0009}, 4, 0, 1u, 0x80000000u, 0, 0, 1},
        {"CMP/PZ+BT tkn",     {0x4111, 0x8904, 0x7101, 0x0009}, 4, 0, 0u, 0, 0, 0, 1},
        {"CMP/PL+BT ntk",     {0x4115, 0x8904, 0x7101, 0x0009}, 4, 0, 0xffffffffu, 0, 0, 0, 1},
        {"TST+BF tkn",        {0x2128, 0x8b04, 0x7101, 0x0009}, 4, 0, 0xff00u, 0x0f00u, 0, 0, 1},
        {"TST#0f+BT tkn",     {0xc80f, 0x8904, 0x7101, 0x0009}, 4, 0xf0u, 5, 0, 0, 0, 1},
        {"DT+BF tkn",         {0x4110, 0x8b04, 0x7101, 0x0009}, 4, 0, 2, 0, 0, 0, 1},
        {"DT+BF ntk",         {0x4110, 0x8b04, 0x7101, 0x0009}, 4, 0, 1, 0, 0, 0, 1},
        {"CMP+AND#0f+BT",     {0x3120, 0xc90f, 0x8904, 0x7101}, 4, 0xabcu, 7, 7, 0, 0, 1},
        {"CMP+SUBCrr+BT",     {0x3120, 0x300a, 0x8904, 0x7101}, 4, 9, 7, 7, 0, 0, 1},
        {"CMP+BF/S+ADD",      {0x3120, 0x8f04, 0x7105, 0x7107}, 4, 0, 5, 6, 0, 0, 1},
        {"CMP+BT/S ntk",      {0x3120, 0x8d04, 0x7105, 0x7107}, 4, 0, 5, 6, 0, 0, 1},
        // T_ZERO / T_ONE constant folding (no conditional branch emitted)
        {"CLRT+BT ntk",       {0x0008, 0x8904, 0x7101, 0x0009}, 4, 0, 10, 0, 0, 1, 2},
        {"CLRT+BF tkn",       {0x0008, 0x8b04, 0x7101, 0x0009}, 4, 0, 10, 0, 0, 1, 2},
        {"SETT+BT/S tkn",     {0x0018, 0x8d04, 0x7105, 0x7107}, 4, 0, 10, 0, 0, 0, 2},
        {"SETT+BF/S ntk",     {0x0018, 0x8f04, 0x7105, 0x7107}, 4, 0, 10, 0, 0, 0, 2},
        {"DIV0U+BT ntk",      {0x0019, 0x8904, 0x7101, 0x0009}, 4, 0, 10, 0, 0, 0x301, 2},
        {"TST#0+BT tkn",      {0xc800, 0x8904, 0x7101, 0x0009}, 4, 0x1234, 10, 0, 0, 0, 2},
        {"CLRT+MEM+BT",       {0x0008, 0x6232, 0x8904, 0x7101}, 4, 0, 10, 0, 0x0c001000u, 1, 0},
        // T_COPY via r21 (non-CR0 T producer or CR0 clobber before BT/BF)
        {"CMP+MEM+BT tkn",    {0x3120, 0x6232, 0x8904, 0x7101}, 4, 0, 5, 5, 0x0c001000u, 0, 3},
        {"CMP+MEM+BT ntk",    {0x3120, 0x6232, 0x8904, 0x7101}, 4, 0, 5, 6, 0x0c001000u, 1, 3},
        {"SHLR+BT tkn",       {0x4101, 0x8904, 0x7101, 0x0009}, 4, 0, 3, 0, 0, 0, 3},
        {"SHLR+BT ntk",       {0x4101, 0x8904, 0x7101, 0x0009}, 4, 0, 4, 0, 0, 1, 3},
        {"SHLL+BF tkn",       {0x4100, 0x8b04, 0x7101, 0x0009}, 4, 0, 0x40000000u, 0, 0, 1, 3},
        {"ROTL+BT tkn",       {0x4104, 0x8904, 0x7101, 0x0009}, 4, 0, 0x80000000u, 0, 0, 0, 3},
        {"ROTCL+BT tkn",      {0x4124, 0x8904, 0x7101, 0x0009}, 4, 0, 0x80000000u, 0, 0, 1, 3},
        {"ROTCR+BF tkn",      {0x4125, 0x8b04, 0x7101, 0x0009}, 4, 0, 2u, 0, 0, 1, 3},
        {"NEGC+BT tkn",       {0x612a, 0x8904, 0x7101, 0x0009}, 4, 0, 0, 1, 0, 0, 3},
        {"NEGC+BT ntk",       {0x612a, 0x8904, 0x7101, 0x0009}, 4, 0, 0, 0, 0, 0, 3},
        {"ADDC+BT tkn",       {0x312e, 0x8904, 0x7101, 0x0009}, 4, 0, 0xffffffffu, 1, 0, 0, 3},
        {"SUBC+BF tkn",       {0x312a, 0x8b04, 0x7101, 0x0009}, 4, 0, 10, 5, 0, 0, 3},
        {"DIV0S+BT tkn",      {0x2127, 0x8904, 0x7101, 0x0009}, 4, 0, 0x80000000u, 1, 0, 0, 3},
        {"DIV1+BT tkn",       {0x3124, 0x8904, 0x7101, 0x0009}, 4, 0, 0x40000000u, 0x20000000u, 0, 0, 3},
        // Chained BF/S with delay slot SHLR feeding a second BT!
        {"BF/S+SHLR+BT",      {0x3120, 0x8f04, 0x4101, 0x8904, 0x7105}, 5, 0, 5, 5, 0, 0, 3},
        // CMP/EQ + SHAD (CR0 clobber) + BT
        {"CMP+SHAD+BT tkn",   {0x3120, 0x412c, 0x8904, 0x7101}, 4, 0, 2, 2, 0, 0, 3},
    };
    for (int ti = 0; ti < (int)(sizeof(tccases)/sizeof(tccases[0])); ++ti) {
        const TCopyCase &tc = tccases[ti];
        Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, tc.seq);
        int count = 0;
        for (; count < tc.len; ++count) {
            if (c.fuse_active && c.fuse_left == 0) break;
            c.pc = 0x0c001000u + count * 2;
            if (c.control(tc.seq[count], count + 1 < tc.len ? tc.seq[count + 1] : -1)) {
                if (c.ended) { count += c.folded_slot ? 2 : 1; break; }
                continue;
            }
            c.tcopy_arm = Sh3Ppc::Compiler::need_tcopy_after(tc.seq, count, tc.len);
            c.instruction(tc.seq[count]);
            c.cycles++;
            if (c.fuse_active && c.fuse_left > 0) --c.fuse_left;
        }
        if (!c.ended) c.finish(0x0c001000u + count * 2, c.cycles, 1, true, false);
        SplitLayout sl = finalize_split(sim, c);
        if (!sl.ok || has_forbidden_insn(sl)) {
            printf("TC FAIL %-18s: split/forbidden ok=%d\n", tc.name, (int)sl.ok);
            tc_fails++;
        }

        // Verify zero forbidden microcode insns & T-mode invariants in hot section
        int n_bc = 0, n_r21_copy = 0, n_sr_load = 0;
        for (unsigned wi = 0; wi < sl.hwords; ++wi) {
            uint32_t w = code_buf[wi];
            if ((w >> 26) == 16u) n_bc++;
            if (w == 0x7c150378u) n_r21_copy++; // mr r21, r0 (or r21, r0, r0)
            if ((w & 0xfc1fffffu) == sr_load_word) n_sr_load++;
        }
        if (tc.expect_t_mode == 2 && n_bc != 0) {
            printf("TC MODE FAIL %-18s: expected 0 bc for T_ZERO/T_ONE, got %d\n", tc.name, n_bc);
            tc_fails++;
        }
        if (tc.expect_t_mode == 3 && n_r21_copy == 0) {
            printf("TC MODE FAIL %-18s: expected mr r21,r0 for T_COPY, got 0\n", tc.name);
            tc_fails++;
        }
        // Note: initial sr load happens once in set_t/compare_t (1 load max); never > 1!
        if (tc.expect_t_mode == 1 && n_r21_copy != 0) {
            printf("TC MODE FAIL %-18s: unexpected mr r21,r0 for T_CR0\n", tc.name);
            tc_fails++;
        }
        if (n_sr_load > 1) {
            printf("TC LHS FAIL %-18s: G_SR reloaded (%d lwz SO(sr))\n", tc.name, n_sr_load);
            tc_fails++;
        }

        // Compute exact reference execution
        RefSh3 ref;
        memset(&ref, 0, sizeof(ref));
        ref.r[0] = tc.r0; ref.r[1] = tc.r1; ref.r[2] = tc.r2; ref.r[3] = tc.r3;
        ref.sr = tc.sr;
        int ref_cyc = 0;
        int rpc_idx = 0;
        while (rpc_idx < tc.len) {
            uint16_t rop = tc.seq[rpc_idx];
            ref.pc = 0x0c001000u + rpc_idx * 2;
            if ((rop & 0xff00) == 0x8900 || (rop & 0xff00) == 0x8b00 ||
                (rop & 0xff00) == 0x8d00 || (rop & 0xff00) == 0x8f00) {
                bool on_t = (rop & 0x200) == 0;
                bool delayed = (rop & 0x400) != 0;
                bool tkn = (((ref.sr & T) != 0) == on_t);
                if (tkn) {
                    ref_cyc += delayed ? 2 : 3;
                    uint32_t tgt = ref.pc + 4 + (INT8)rop * 2;
                    if (delayed && rpc_idx + 1 < tc.len) {
                        ref.pc += 2;
                        ref.step(tc.seq[rpc_idx + 1]);
                        ref_cyc += ref.cycles;
                    }
                    ref.pc = tgt;
                    break;
                } else {
                    ref_cyc += 1;
                    rpc_idx++;
                    ref.pc = 0x0c001000u + rpc_idx * 2;
                    continue;
                }
            }
            ref.step(rop);
            ref_cyc += ref.cycles;
            rpc_idx++;
            ref.pc = 0x0c001000u + rpc_idx * 2;
        }

        memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
        sh3_ppc_state.r[0] = tc.r0; sh3_ppc_state.r[1] = tc.r1;
        sh3_ppc_state.r[2] = tc.r2; sh3_ppc_state.r[3] = tc.r3;
        sh3_ppc_state.sr = tc.sr;
        sh3_ppc_state.icount = 100;
        sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
        sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
        sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;

        int rc = sim.run(sim.code_va, 0xCAFEBABE00000000ULL);
        bool mem_skip = false;
        for (int k = 0; k < tc.len; ++k) if (tc.seq[k] == 0x6232) mem_skip = true;
        bool bad = (rc != 1) || (sim.gpr[20] != (uint64_t)sim.stamp_va) ||
                   (sh3_ppc_state.pc != ref.pc) ||
                   (sh3_ppc_state.sr != ref.sr) ||
                   (sh3_ppc_state.r[0] != ref.r[0]) ||
                   (sh3_ppc_state.r[1] != ref.r[1]) ||
                   (!mem_skip && sh3_ppc_state.r[2] != ref.r[2]) ||
                   (sh3_ppc_state.total != ref_cyc);
        if (bad) {
            printf("TC DATA FAIL %-18s: rc=%d pc=%08X(exp %08X) r0=%08X(%08X) r1=%08X(%08X) sr=%08X(%08X) cyc=%d(%d)\n",
                   tc.name, rc, sh3_ppc_state.pc, ref.pc,
                   sh3_ppc_state.r[0], ref.r[0], sh3_ppc_state.r[1], ref.r[1],
                   sh3_ppc_state.sr, ref.sr, sh3_ppc_state.total, ref_cyc);
            tc_fails++;
        }
        tc_cases++;
    }

    // Explicit G_SR LRU eviction LHS test: CMP/EQ, access 12 distinct regs + MOV.L (evict G_SR + clobber CR0), BT
    {
        uint16_t evseq[] = {
            0x3120, // CMP/EQ R2, R1 (sets T=1)
            0x6232, // MOV.L @R3, R2 (clobbers CR0!)
            0x7401, 0x7501, 0x7601, 0x7701, 0x7801, 0x7901,
            0x7a01, 0x7b01, 0x7c01, 0x7d01, 0x7e01, 0x7f01, // 12 more regs -> evicts G_SR!
            0x8904, // BT +4 (must read r21, ZERO G_SR reload!)
            0x7105
        };
        int evlen = (int)(sizeof(evseq)/sizeof(evseq[0]));
        Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, evseq);
        int count = 0;
        for (; count < evlen; ++count) {
            c.pc = 0x0c001000u + count * 2;
            if (c.control(evseq[count], count + 1 < evlen ? evseq[count + 1] : -1)) {
                if (c.ended) { count += c.folded_slot ? 2 : 1; break; }
                continue;
            }
            c.tcopy_arm = Sh3Ppc::Compiler::need_tcopy_after(evseq, count, evlen);
            c.instruction(evseq[count]);
            c.cycles++;
        }
        if (!c.ended) c.finish(0x0c001000u + count * 2, c.cycles, 1, true, false);
        SplitLayout sl = finalize_split(sim, c);
        int n_sr_load = 0, n_r21_copy = 0;
        for (unsigned wi = 0; wi < sl.hwords; ++wi) {
            if ((code_buf[wi] & 0xfc1fffffu) == sr_load_word) n_sr_load++;
            if (code_buf[wi] == 0x7c150378u) n_r21_copy++;
        }
        memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
        sh3_ppc_state.r[1] = 7; sh3_ppc_state.r[2] = 7; sh3_ppc_state.r[3] = 0x0c001000u;
        sh3_ppc_state.icount = 100;
        sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
        sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
        sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;
        int rc = sim.run(sim.code_va, 0xCAFEBABE00000000ULL);
        uint32_t exp_pc = 0x0c001000u + 14 * 2 + 4 + 4 * 2;
        if (rc != 1 || sh3_ppc_state.pc != exp_pc || sh3_ppc_state.sr != 1 || n_sr_load != 1 || n_r21_copy != 1) {
            printf("EVICT LHS FAIL: rc=%d pc=%08X(exp %08X) sr=%08X sr_loads=%d r21_copies=%d\n",
                   rc, sh3_ppc_state.pc, exp_pc, sh3_ppc_state.sr, n_sr_load, n_r21_copy);
            tc_fails++;
        }
        tc_cases++;
    }

    printf("=== [4/4] ANDI-FREE & JIT T COPY AUDIT: %d cases tested, tc_fails=%d ===\n", tc_cases, tc_fails);

    // 5. Level 1 COLD SPLIT audit: bidirectional 32 KiB window allocator,
    //    sector rollover, bc ±32 KiB bounds rejection, hot/cold separation,
    //    last_block_entry == hot_va, Fastmem site relocation, PendingLink.in_cold.
    int cs_fails = 0;
    int cs_cases = 0;

    // 5a. Window allocator & sector rollover check (using verbatim production helpers)
    {
        Sh3Ppc::g_test_reclaims = 0;
        Sh3Ppc::g_test_last_reclaim = 999;
        Sh3Ppc::arena_reset_state();
        unsigned prev_sector = 0, prev_win_start = 0;
        unsigned seen_windows = 1, seen_sectors = 1;
        unsigned max_bc_span = 0;
        for (int i = 0; i < 6000; ++i) {
            unsigned hw = 25u + (unsigned)(i % 130);
            unsigned cw = 20u + (unsigned)((i * 7) % 90);
            unsigned hoff = 0, coff = 0;
            bool ok = Sh3Ppc::arena_alloc_block(hw, cw, hoff, coff);
            if (!ok) { printf("CS ALLOC FAIL i=%d\n", i); cs_fails++; break; }
            if ((hoff & 3u) != 0u) { printf("CS ALIGN FAIL i=%d hoff=%u\n", i, hoff); cs_fails++; break; }
            unsigned h_al = (hw + 3u) & ~3u;
            unsigned sbase = Sh3Ppc::cur_sector * Sh3Ppc::SECTOR_WORDS;
            unsigned send = Sh3Ppc::sector_end_of(Sh3Ppc::cur_sector);
            if (hoff < sbase || hoff + h_al > coff || coff + cw > send) {
                printf("CS BOUNDS FAIL i=%d sec=%u hoff=%u(%u) coff=%u(%u) send=%u\n",
                       i, Sh3Ppc::cur_sector, hoff, h_al, coff, cw, send);
                cs_fails++; break;
            }
            unsigned span_bytes = (coff + cw - hoff) * 4u;
            if (span_bytes > max_bc_span) max_bc_span = span_bytes;
            if (span_bytes > 32764u) {
                printf("CS BC SPAN FAIL i=%d span=%u > 32764\n", i, span_bytes);
                cs_fails++; break;
            }
            if (Sh3Ppc::win_start != prev_win_start) { seen_windows++; prev_win_start = Sh3Ppc::win_start; }
            if (Sh3Ppc::cur_sector != prev_sector) { seen_sectors++; prev_sector = Sh3Ppc::cur_sector; }
            cs_cases++;
        }
        if (seen_windows < 20 || seen_sectors < 2 || Sh3Ppc::g_test_reclaims < 1) {
            printf("CS ROLLOVER FAIL windows=%u sectors=%u reclaims=%d\n",
                   seen_windows, seen_sectors, Sh3Ppc::g_test_reclaims);
            cs_fails++;
        }
        cs_cases++;
    }

    // 5b. bc displacement rejection + hot/cold separation + last_block_entry + Fastmem/PendingLink relocation
    {
        uint16_t seq[] = { 0x6142, 0x2512, 0x3120, 0x8904, 0x7101, 0x0009 }; // RD, WR, CMP/EQ, BT, ADD, NOP
        Sh3Ppc::Compiler c(Sh3Ppc::drc_hot_buf, Sh3Ppc::drc_cold_buf, 0x0c001000u, seq);
        int count = 0;
        for (; count < 6; ++count) {
            c.pc = 0x0c001000u + count * 2;
            if (c.control(seq[count], count + 1 < 6 ? seq[count + 1] : -1)) {
                if (c.ended) { count += c.folded_slot ? 2 : 1; break; }
                continue;
            }
            c.tcopy_arm = Sh3Ppc::Compiler::need_tcopy_after(seq, count, 6);
            c.instruction(seq[count]);
            c.cycles++;
        }
        if (!c.ended) c.finish(0x0c001000u + count * 2, c.cycles, 1, true, true);
        if (!c.emit_exits()) { printf("CS EMIT FAIL\n"); cs_fails++; }
        // Must reject cold_va far enough past the last bc site (> +32,764 B)
        bool bad_ok = c.finalize(code_buf, NULL, 0x01000000u, 0x01009000u);
        if (bad_ok) { printf("CS BC-REJECT FAIL: finalize accepted out-of-range cold_va!\n"); cs_fails++; }
        cs_cases++;
        // Re-finalize at exact far edge of 32 KiB window (idempotent!)
        SplitLayout sl = finalize_split(sim, c);
        if (!sl.ok || sl.hwords == 0 || sl.cwords == 0) {
            printf("CS FINALIZE FAIL: ok=%d hw=%u cw=%u\n", (int)sl.ok, sl.hwords, sl.cwords);
            cs_fails++;
        }
        // Hot section must contain ZERO blr (0x4e800020) and ZERO last_block_entry stores
        const uint32_t lbe_store = 0x90030000u | (uint32_t)(offsetof(Sh3PpcState, last_block_entry) & 0xffffu);
        int cold_blr = 0, cold_lbe = 0;
        for (unsigned wi = 0; wi < sl.hwords; ++wi) {
            uint32_t w = code_buf[wi];
            if (w == 0x4e800020u || (w & 0xfc1fffffu) == lbe_store) {
                printf("CS HOT-POLLUTE FAIL wi=%u insn=0x%08X\n", wi, w);
                cs_fails++;
            }
        }
        unsigned coff = Sh3Ppc::WIN_WORDS - sl.cwords;
        for (unsigned wi = 0; wi < sl.cwords; ++wi) {
            uint32_t w = code_buf[coff + wi];
            if (w == 0x4e800020u) cold_blr++;
            if ((w & 0xfc1fffffu) == lbe_store) cold_lbe++;
        }
        if (cold_blr != 1 || cold_lbe != 1) {
            printf("CS COLD-TAIL FAIL cold_blr=%d cold_lbe=%d\n", cold_blr, cold_lbe);
            cs_fails++;
        }
        // Fastmem site relocation: hot_off inside [0, hwords) and exit_addr inside [cold_va, cold_va+cwords*4)
        if (c.pending_fm_count != 2) {
            printf("CS FM COUNT FAIL got=%d exp=2\n", c.pending_fm_count);
            cs_fails++;
        }
        for (int i = 0; i < c.pending_fm_count; ++i) {
            unsigned ho = c.pending_fm[i].hot_off;
            uint32_t cpc = c.exit_addr[c.pending_fm[i].exit_idx];
            uint32_t mop = code_buf[ho] >> 26;
            if (ho >= sl.hwords || (mop != 32u && mop != 36u && mop != 34u && mop != 38u && mop != 42u && mop != 44u)) {
                printf("CS FM HOT FAIL i=%d ho=%u op=%u\n", i, ho, mop); cs_fails++;
            }
            if (cpc < sl.cold_va || cpc >= sl.cold_va + sl.cwords * 4u) {
                printf("CS FM COLD FAIL i=%d cpc=0x%08X cold=[0x%08X,0x%08X)\n",
                       i, cpc, sl.cold_va, sl.cold_va + sl.cwords * 4u);
                cs_fails++;
            }
        }
        // PendingLink: BT conditional exit must be in_cold=1; sequential finish must be in_cold=0
        int link_hot = 0, link_cold = 0;
        for (int i = 0; i < c.pending_link_count; ++i) {
            const Sh3Ppc::Compiler::PendingLink &pl = c.pending_links[i];
            uint32_t *psite = (pl.in_cold ? (code_buf + coff) : code_buf) + pl.patch_off;
            if ((*psite >> 26) != 18u) {
                printf("CS LINK OP FAIL i=%d in_cold=%u off=%u w=0x%08X\n",
                       i, pl.in_cold, pl.patch_off, *psite);
                cs_fails++;
            }
            if (pl.in_cold) link_cold++; else link_hot++;
        }
        if (link_hot != 1 || link_cold != 1) {
            printf("CS LINK SPLIT FAIL hot=%d cold=%d (exp 1,1)\n", link_hot, link_cold);
            cs_fails++;
        }
        // Execute both taken (cold BT exit) and fallthrough (hot finish -> cold tail) and verify last_block_entry == hot_va
        uint32_t loaded_r1 = ((uint32_t)ram_buf[0x1000]<<24)|((uint32_t)ram_buf[0x1001]<<16)|
                             ((uint32_t)ram_buf[0x1002]<<8)|ram_buf[0x1003];
        for (int take = 0; take <= 1; ++take) {
            memset(&sh3_ppc_state, 0, sizeof(sh3_ppc_state));
            sh3_ppc_state.r[1] = 0u;
            sh3_ppc_state.r[2] = take ? loaded_r1 : (loaded_r1 ^ 1u);
            sh3_ppc_state.r[4] = 0x0c001000u;
            sh3_ppc_state.r[5] = 0x0c002000u;
            sh3_ppc_state.icount = 100;
            sh3_ppc_state.ram_base = (UINT8*)(uintptr_t)0x4c000000u;
            sh3_ppc_state.fastmem_base = (UINT8*)(uintptr_t)0x40000000u;
            sh3_ppc_state.code_stamp = (UINT8*)(uintptr_t)0x20000000u;
            int rc = sim.run(sl.hot_va, 0xCAFEBABE00000000ULL);
            uint32_t exp_pc = take ? (0x0c001006u + 4u + 4u * 2u) : 0x0c00100cu;
            if (rc != 1 || sh3_ppc_state.last_block_entry != sl.hot_va || sh3_ppc_state.pc != exp_pc) {
                printf("CS RUN FAIL take=%d rc=%d pc=%08X(exp %08X) lbe=%08X(exp %08X)\n",
                       take, rc, sh3_ppc_state.pc, exp_pc, sh3_ppc_state.last_block_entry, sl.hot_va);
                cs_fails++;
            }
            cs_cases++;
        }
    }

    printf("=== [5/5] COLD SPLIT & WINDOW AUDIT: %d cases tested, cs_fails=%d ===\n", cs_cases, cs_fails);
    return (total_fails || fm_fails || cf_fails || tc_fails || cs_fails) ? 1 : 0;
}
'''

cpp_path = Path("/tmp/sh3_drc_diff_audit.cpp")
bin_path = Path("/tmp/sh3_drc_diff_audit")
cpp_path.write_text(harness, encoding="utf-8")
r = subprocess.run(["g++", "-O2", "-Wno-narrowing", str(cpp_path), "-o", str(bin_path)], capture_output=True, text=True)
if r.returncode != 0:
    print("COMPILE ERR:\n", r.stderr[:4000])
    raise SystemExit(1)
r2 = subprocess.run([str(bin_path)], capture_output=True, text=True)
print(r2.stdout)
if r2.stderr:
    print("STDERR:\n", r2.stderr)
raise SystemExit(r2.returncode)
