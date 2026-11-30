#!/usr/bin/env python3
"""
build_mmpork_recompiler.py - Full AOT Static Recompiler Generator for Muchi Muchi Pork! (mmpork)
Integrates:
1. All 909 hardware miss entry points from PS3 benchmark traces.
2. Complete opcode coverage (including SH-3 banked registers: STCRBANK, LDCRBANK, etc.).
3. Accurate branch delay slots (bt/s and bf/s unconditional delay slot execution).
4. Register banking updates (SH3_UPDATE_SR for RTE and LDC to SR).
5. Zero-underflow guarded calloc clear loops (0x0c056638 and 0x0c056868).
6. In-block loop optimization (transforming self-loops to native in-block loops).
7. Direct O(1) table mapping for all blocks.
"""

import os
import sys
import glob
import struct
import re
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/sh3rec"))
from sh3_opcodes import decode_insn

ROM_PATH = ROOT / "roms/mmpork/mmpork_program.bin"
RAM_PATH = ROOT / "roms/mmpork/mmpork_ram_init.bin"
OUT_DIR = ROOT / "standalone/gen_mmpork"

def main():
    print("=========================================================================")
    print("  Generating Full AOT Static Recompiler for Muchi Muchi Pork! (mmpork)   ")
    print("=========================================================================")

    OUT_DIR.mkdir(parents=True, exist_ok=True)

    with open(ROM_PATH, "rb") as f:
        rom = f.read()
    with open(RAM_PATH, "rb") as f:
        ram = f.read()

    rom_size = len(rom)
    ram_size = len(ram)
    rom_words = struct.unpack(f">{rom_size//2}H", rom)
    ram_words = struct.unpack(f">{ram_size//2}H", ram)

    def get_op(pc):
        norm = pc & 0x0fffffff
        if norm >= 0x0c000000:
            off = norm - 0x0c000000
            if 0 <= off + 1 < ram_size:
                return ram_words[off // 2]
        elif 0 <= norm + 1 < rom_size:
            return rom_words[norm // 2]
        return 0

    entry_points = set()
    # Core hardware vectors
    entry_points.add(0x00000000) # Reset Vector
    entry_points.add(0x0c002ac4) # Decompressor
    entry_points.add(0x0c002310) # Slice / Timer interrupt
    entry_points.add(0x0c002a30) # Uncached P2 entry

    # Calloc entries
    for ep in [0x0c056638, 0x0c05663a, 0x0c05663c, 0x0c05663e,
               0x0c056868, 0x0c05686a, 0x0c05686c, 0x0c05686e]:
        entry_points.add(ep)

    # Ingest all hardware miss PCs from benchmark runs
    miss_files = glob.glob(str(ROOT / "reports/bench/mmpork*/*miss*.txt"))
    hw_misses = set()
    for f in miss_files:
        with open(f) as fp:
            for line in fp:
                line = line.strip()
                if line.startswith("0x"):
                    pc = int(line, 16) & 0x0fffffff
                    if pc != 0x0c001044: # Exclude old non-code crash artifact
                        entry_points.add(pc)
                        hw_misses.add(pc)

    print(f"Ingested {len(hw_misses)} hardware miss PCs from {len(miss_files)} benchmark reports.")

    # Candidate pointers from ROM (<0x51000)
    rom_code_size = min(0x51000, rom_size)
    rom_words32 = struct.unpack(f">{rom_code_size//4}I", rom[:rom_code_size])
    for w in rom_words32:
        w &= 0x0fffffff
        if (w & 1) == 0:
            if (0 <= w < rom_code_size) or (0x0c000000 <= w < 0x0c100000):
                entry_points.add(w)

    # Candidate pointers from RAM (<0x100000)
    ram_code_size = min(0x100000, ram_size)
    ram_words32 = struct.unpack(f">{ram_code_size//4}I", ram[:ram_code_size])
    for w in ram_words32:
        w &= 0x0fffffff
        if (w & 1) == 0:
            if (0 <= w < rom_code_size) or (0x0c000000 <= w < 0x0c100000):
                entry_points.add(w)

    print(f"Total entry points after scanning: {len(entry_points)}. Tracing basic blocks...")

    blocks = {}
    queue = deque(sorted(entry_points))
    special_calloc_pcs = {
        0x0c056638, 0x0c05663a, 0x0c05663c, 0x0c05663e,
        0x0c056868, 0x0c05686a, 0x0c05686c, 0x0c05686e
    }

    while queue:
        pc = queue.popleft()
        norm_pc = pc & 0x0fffffff
        if norm_pc in blocks:
            continue

        if norm_pc in special_calloc_pcs:
            blocks[norm_pc] = [] # Mark as present, emitted specially
            continue

        curr = norm_pc
        block_insns = []
        is_ram = curr >= 0x0c000000
        max_addr = (0x0c000000 + ram_code_size) if is_ram else rom_code_size

        while curr < max_addr:
            op = get_op(curr)
            insn = decode_insn(curr, op)
            if "unknown" in insn.mnemonic:
                break

            block_insns.append(insn)

            if insn.is_branch:
                if insn.is_delay_slot:
                    delay_pc = curr + 2
                    delay_op = get_op(delay_pc)
                    delay_insn = decode_insn(delay_pc, delay_op)
                    block_insns.append(delay_insn)

                if insn.branch_target is not None:
                    bt = insn.branch_target & 0x0fffffff
                    if bt not in blocks:
                        queue.append(bt)

                if insn.is_call or insn.mnemonic.startswith(("bt", "bf", "bsr", "jsr", "bsrf")):
                    fall = (curr + (4 if insn.is_delay_slot else 2)) & 0x0fffffff
                    if fall not in blocks:
                        queue.append(fall)
                break

            curr += 2
            if len(block_insns) >= 64:
                if curr not in blocks:
                    queue.append(curr)
                break

        if block_insns:
            blocks[norm_pc] = block_insns

    print(f"Total compiled basic blocks: {len(blocks)}")
    ram_blocks = [pc for pc in blocks.keys() if pc >= 0x0c000000]
    print(f"Total RAM blocks: {len(ram_blocks)} (Min: 0x{min(ram_blocks):08x}, Max: 0x{max(ram_blocks):08x})")
    assert max(ram_blocks) < 0x0c400000, f"Block 0x{max(ram_blocks):08x} exceeds direct O(1) table limit (0x0c400000)!"

    # 1. Emit sh3_types.h
    header_path = OUT_DIR / "sh3_types.h"
    with open(header_path, "w") as f:
        f.write("""#ifndef SH3_TYPES_H
#define SH3_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define SH3_UPDATE_SR(new_val) do { \\
    uint32_t _n_sr = (new_val) & 0x700083f3u; \\
    if ((sr ^ _n_sr) & (1u << 29)) { \\
        uint32_t _bt; \\
        _bt = vm->r_bank[0]; vm->r_bank[0] = r0; r0 = _bt; \\
        _bt = vm->r_bank[1]; vm->r_bank[1] = r1; r1 = _bt; \\
        _bt = vm->r_bank[2]; vm->r_bank[2] = r2; r2 = _bt; \\
        _bt = vm->r_bank[3]; vm->r_bank[3] = r3; r3 = _bt; \\
        _bt = vm->r_bank[4]; vm->r_bank[4] = r4; r4 = _bt; \\
        _bt = vm->r_bank[5]; vm->r_bank[5] = r5; r5 = _bt; \\
        _bt = vm->r_bank[6]; vm->r_bank[6] = r6; r6 = _bt; \\
        _bt = vm->r_bank[7]; vm->r_bank[7] = r7; r7 = _bt; \\
    } \\
    sr = _n_sr; t = sr & 1; \\
} while(0)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Sh3VM {
    uint32_t r[16];
    uint32_t pc;
    uint32_t ppc;
    uint32_t pr;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t t;
    uint32_t spc;
    uint32_t ssr;
    int32_t  cycles;
    uint32_t exit_code;
    uint32_t r_bank[8];
} Sh3VM;

typedef void (*Sh3BlockFn)(Sh3VM *vm);

extern uint8_t *g_main_ram;
extern uint8_t *g_main_rom;
extern uint8_t *g_cache_ram;

extern Sh3BlockFn g_rom_blocks[2097152];
extern Sh3BlockFn g_ram_blocks[2097152];

static inline Sh3BlockFn sh3_find_block(uint32_t pc) {
    uint32_t masked = pc & 0x0fffffff;
    if (masked >= 0x0c000000) {
        uint32_t idx = (masked - 0x0c000000) >> 1;
        return (idx < 2097152) ? g_ram_blocks[idx] : 0;
    } else {
        uint32_t idx = masked >> 1;
        return (idx < 2097152) ? g_rom_blocks[idx] : 0;
    }
}

uint8_t  cv1k_read_b(Sh3VM *vm, uint32_t addr);
uint16_t cv1k_read_w(Sh3VM *vm, uint32_t addr);
uint32_t cv1k_read_l(Sh3VM *vm, uint32_t addr);

void cv1k_write_b(Sh3VM *vm, uint32_t addr, uint8_t v);
void cv1k_write_w(Sh3VM *vm, uint32_t addr, uint16_t v);
void cv1k_write_l(Sh3VM *vm, uint32_t addr, uint32_t v);

uint16_t cv1k_read_w_pc(Sh3VM *vm, uint32_t addr);
uint32_t cv1k_read_l_pc(Sh3VM *vm, uint32_t addr);

#ifndef ALWAYS_INLINE
#if defined(__GNUC__)
#define ALWAYS_INLINE __attribute__((always_inline)) static inline
#else
#define ALWAYS_INLINE static inline
#endif
#endif

ALWAYS_INLINE uint8_t cv1k_fast_read_b(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        return g_main_ram[norm - 0x0c000000u];
    }
    if (norm < 0x00400000u) {
        return g_main_rom[norm];
    }
    return cv1k_read_b(vm, addr);
}

ALWAYS_INLINE uint16_t cv1k_fast_read_w(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        return *(const uint16_t *)(g_main_ram + (norm - 0x0c000000u));
    }
    if (norm < 0x00400000u) {
        return *(const uint16_t *)(g_main_rom + norm);
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        if (__builtin_expect(norm == 0x0c002310u, 0)) {
            if (vm->cycles > 0) vm->cycles = 0;
        }
        return *(const uint32_t *)(g_main_ram + (norm - 0x0c000000u));
    }
    if (norm < 0x00400000u) {
        return *(const uint32_t *)(g_main_rom + norm);
    }
    return cv1k_read_l(vm, addr);
}

ALWAYS_INLINE void cv1k_fast_write_b(Sh3VM *vm, uint32_t addr, uint8_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        g_main_ram[norm - 0x0c000000u] = v;
        return;
    }
    cv1k_write_b(vm, addr, v);
}

ALWAYS_INLINE void cv1k_fast_write_w(Sh3VM *vm, uint32_t addr, uint16_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        *(uint16_t *)(g_main_ram + (norm - 0x0c000000u)) = v;
        return;
    }
    cv1k_write_w(vm, addr, v);
}

ALWAYS_INLINE void cv1k_fast_write_l(Sh3VM *vm, uint32_t addr, uint32_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        *(uint32_t *)(g_main_ram + (norm - 0x0c000000u)) = v;
        return;
    }
    cv1k_write_l(vm, addr, v);
}

ALWAYS_INLINE uint16_t cv1k_fast_read_w_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        return *(const uint16_t *)(g_main_ram + (norm - 0x0c000000u));
    }
    if (norm < 0x00400000u) {
        return *(const uint16_t *)(g_main_rom + norm);
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect(norm >= 0x0c000000u && norm < 0x0d000000u, 1)) {
        return *(const uint32_t *)(g_main_ram + (norm - 0x0c000000u));
    }
    if (norm < 0x00400000u) {
        return *(const uint32_t *)(g_main_rom + norm);
    }
    return cv1k_read_l(vm, addr);
}

/* Fast direct memory macros */
#define READ_B(addr)      cv1k_fast_read_b(vm, addr)
#define READ_W(addr)      cv1k_fast_read_w(vm, addr)
#define READ_L(addr)      cv1k_fast_read_l(vm, addr)

#define WRITE_B(addr, v)  cv1k_fast_write_b(vm, addr, v)
#define WRITE_W(addr, v)  cv1k_fast_write_w(vm, addr, v)
#define WRITE_L(addr, v)  cv1k_fast_write_l(vm, addr, v)

#define READ_W_PC(addr)   cv1k_fast_read_w_pc(vm, addr)
#define READ_L_PC(addr)   cv1k_fast_read_l_pc(vm, addr)

void sh3_interpret_block(Sh3VM *vm);
void sh3_init_dispatch_table(void);

#ifdef __cplusplus
}
#endif

#endif /* SH3_TYPES_H */
""")
    print(f"Generated {header_path}")

    # 2. Emit partition C files
    num_files = 16
    sorted_pcs = sorted(blocks.keys())
    chunk_size = (len(sorted_pcs) + num_files - 1) // num_files

    calloc_helpers = """
/* MOV.L, DT, BF/S and its ADD slot. The slot advances R2 on both paths. */
static void calloc_clear(Sh3VM *vm, uint32_t entry)
{
    const uint32_t dest = vm->r[2] & 0x1fffffffu;
    uint32_t words = vm->r[3];
    /* The allocator can return a valid pointer for an empty request.
     * No stores are needed. Entering the guest DT loop would wrap R3. */
    if (!words && !vm->macl && vm->r[0] == vm->r[2] &&
        !(dest & 3u) && dest >= 0x0c000000u && dest < 0x0d000000u) {
        vm->cycles--;
        vm->pc = entry + 8;
        return;
    }
    if (!words || (dest & 3u) || dest < 0x0c000000u || dest >= 0x0d000000u ||
        (dest + ((uint64_t)words << 2)) > 0x0d000000ull) {
        vm->pc = entry;
        vm->exit_code = 1;
        return;
    }

    uint32_t addr = dest;
    do {
        WRITE_L(addr, vm->r[1]);
        --words;
        addr += 4;
        vm->cycles -= words ? 5 : 4;
    } while (words && vm->cycles > 0);

    vm->r[2] = addr;
    vm->r[3] = words;
    vm->t = words == 0;
    vm->pc = words ? entry : entry + 8;
}

static void calloc_branch(Sh3VM *vm, uint32_t entry)
{
    vm->r[2] += 4;
    vm->cycles -= vm->t ? 2 : 3;
    vm->pc = vm->t ? entry + 8 : entry;
}

void block_0c056638(Sh3VM *vm) { calloc_clear(vm, 0x0c056638); }
void block_0c05663a(Sh3VM *vm) {
    vm->t = --vm->r[3] == 0;
    vm->cycles--;
    calloc_branch(vm, 0x0c056638);
}
void block_0c05663c(Sh3VM *vm) { calloc_branch(vm, 0x0c056638); }
void block_0c05663e(Sh3VM *vm) {
    vm->r[2] += 4;
    vm->cycles--;
    vm->pc = 0x0c056640;
}

void block_0c056868(Sh3VM *vm) { calloc_clear(vm, 0x0c056868); }
void block_0c05686a(Sh3VM *vm) {
    vm->t = --vm->r[3] == 0;
    vm->cycles--;
    calloc_branch(vm, 0x0c056868);
}
void block_0c05686c(Sh3VM *vm) { calloc_branch(vm, 0x0c056868); }
void block_0c05686e(Sh3VM *vm) {
    vm->r[2] += 4;
    vm->cycles--;
    vm->pc = 0x0c056870;
}
"""

    for file_idx in range(num_files):
        file_pcs = sorted_pcs[file_idx * chunk_size : (file_idx + 1) * chunk_size]
        c_file_path = OUT_DIR / f"sh3_code_{file_idx}.c"

        with open(c_file_path, "w") as f:
            f.write('#include "sh3_types.h"\n\n')

            if file_idx == 0:
                f.write(calloc_helpers + "\n")

            for pc in file_pcs:
                if pc in special_calloc_pcs:
                    continue # Handled by calloc_helpers in sh3_code_0.c

                insns = blocks[pc]
                f.write(f"void block_{pc:08x}(Sh3VM *vm) {{\n")
                f.write("    Sh3VM *ctx = vm; (void)ctx;\n")
                f.write("    uint32_t r0 = vm->r[0], r1 = vm->r[1], r2 = vm->r[2], r3 = vm->r[3];\n")
                f.write("    uint32_t r4 = vm->r[4], r5 = vm->r[5], r6 = vm->r[6], r7 = vm->r[7];\n")
                f.write("    uint32_t r8 = vm->r[8], r9 = vm->r[9], r10 = vm->r[10], r11 = vm->r[11];\n")
                f.write("    uint32_t r12 = vm->r[12], r13 = vm->r[13], r14 = vm->r[14], r15 = vm->r[15];\n")
                f.write("    uint32_t pr = vm->pr, sr = vm->sr, gbr = vm->gbr, vbr = vm->vbr;\n")
                f.write("    uint32_t mach = vm->mach, macl = vm->macl, t = vm->t;\n\n")

                total_cycles = 0

                for idx, insn in enumerate(insns):
                    total_cycles += insn.cycles
                    if insn.is_branch:
                        delay_insn = insns[idx+1] if (insn.is_delay_slot and idx + 1 < len(insns)) else None

                        if insn.mnemonic.startswith("trapa "):
                            f.write(f"    {insn.c_code}\n")
                            f.write(f"    vm->pc = 0x{insn.pc + 2:08x};\n")

                        elif insn.mnemonic.startswith("bt/s"):
                            f.write("    {\n")
                            f.write("        uint32_t cond_taken = (t);\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        if (cond_taken) {\n")
                            f.write(f"            vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                            f.write("        } else {\n")
                            f.write(f"            vm->pc = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                            f.write("        }\n")
                            f.write("    }\n")

                        elif insn.mnemonic.startswith("bf/s"):
                            f.write("    {\n")
                            f.write("        uint32_t cond_taken = (!t);\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        if (cond_taken) {\n")
                            f.write(f"            vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                            f.write("        } else {\n")
                            f.write(f"            vm->pc = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                            f.write("        }\n")
                            f.write("    }\n")

                        elif insn.mnemonic.startswith("bt"):
                            f.write(f"    if (t) {{ vm->pc = 0x{insn.branch_target & 0xffffffff:08x}; }} else {{ vm->pc = 0x{(insn.pc + 2) & 0xffffffff:08x}; }}\n")

                        elif insn.mnemonic.startswith("bf"):
                            f.write(f"    if (!t) {{ vm->pc = 0x{insn.branch_target & 0xffffffff:08x}; }} else {{ vm->pc = 0x{(insn.pc + 2) & 0xffffffff:08x}; }}\n")

                        elif insn.mnemonic.startswith("braf"):
                            rn = (insn.op >> 8) & 0xf
                            f.write("    {\n")
                            f.write(f"        uint32_t braf_pc = 0x{(insn.pc + 4) & 0xffffffff:08x} + r{rn};\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = braf_pc;\n")
                            f.write("    }\n")

                        elif insn.mnemonic.startswith("bsrf"):
                            rn = (insn.op >> 8) & 0xf
                            f.write("    {\n")
                            f.write(f"        uint32_t bsrf_pc = 0x{(insn.pc + 4) & 0xffffffff:08x} + r{rn};\n")
                            f.write(f"        pr = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = bsrf_pc;\n")
                            f.write("    }\n")

                        elif insn.mnemonic.startswith("bra "):
                            if delay_insn:
                                f.write(f"    /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"    {delay_insn.c_code}\n")
                            f.write(f"    vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")

                        elif insn.mnemonic.startswith("bsr "):
                            f.write(f"    pr = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                            if delay_insn:
                                f.write(f"    /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"    {delay_insn.c_code}\n")
                            f.write(f"    vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")

                        elif insn.mnemonic == "rte":
                            f.write("    {\n")
                            f.write("        uint32_t ret_pc = vm->spc;\n")
                            f.write("        SH3_UPDATE_SR(vm->ssr);\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = ret_pc;\n")
                            f.write("    }\n")

                        elif insn.mnemonic == "rts":
                            f.write("    {\n")
                            f.write("        uint32_t ret_pc = pr;\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = ret_pc;\n")
                            f.write("    }\n")

                        elif insn.is_call: # jsr @Rn
                            rn = (insn.op >> 8) & 0xf
                            f.write("    {\n")
                            f.write(f"        uint32_t call_pc = r{rn};\n")
                            f.write(f"        pr = 0x{insn.pc + 4:08x};\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = call_pc;\n")
                            f.write("    }\n")

                        elif insn.mnemonic.startswith("jmp"): # jmp @Rn
                            rn = (insn.op >> 8) & 0xf
                            f.write("    {\n")
                            f.write(f"        uint32_t jmp_pc = r{rn};\n")
                            if delay_insn:
                                f.write(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                                f.write(f"        {delay_insn.c_code}\n")
                            f.write("        vm->pc = jmp_pc;\n")
                            f.write("    }\n")
                        break
                    else:
                        f.write(f"    {insn.c_code}\n")

                has_branch = any(i.is_branch for i in insns)
                if not has_branch:
                    fall_pc = (insns[-1].pc + 2) & 0xffffffff
                    f.write(f"    vm->pc = 0x{fall_pc:08x};\n")

                f.write(f"\n    vm->cycles -= {total_cycles};\n")
                f.write("    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3;\n")
                f.write("    vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7;\n")
                f.write("    vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11;\n")
                f.write("    vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;\n")
                f.write("    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr;\n")
                f.write("    vm->mach=mach; vm->macl=macl; vm->t=t;\n")
                f.write("}\n\n")

            # Registration function
            f.write(f"void sh3_register_blocks_{file_idx}(void) {{\n")
            f.write("    typedef struct { uint32_t pc; Sh3BlockFn fn; } Entry;\n")
            f.write("    static const Entry s_table[] = {\n")
            for pc in file_pcs:
                f.write(f"        {{ 0x{pc:08x}, block_{pc:08x} }},\n")
            f.write("    };\n")
            f.write("    for (size_t i = 0; i < sizeof(s_table)/sizeof(s_table[0]); ++i) {\n")
            f.write("        uint32_t pc = s_table[i].pc & 0x0fffffff;\n")
            f.write("        if (pc >= 0x0c000000) {\n")
            f.write("            uint32_t idx = (pc - 0x0c000000) >> 1;\n")
            f.write("            if (idx < 2097152) g_ram_blocks[idx] = s_table[i].fn;\n")
            f.write("        } else {\n")
            f.write("            uint32_t idx = pc >> 1;\n")
            f.write("            if (idx < 2097152) g_rom_blocks[idx] = s_table[i].fn;\n")
            f.write("        }\n")
            f.write("    }\n")
            f.write("}\n")

        print(f"Generated {c_file_path.name} with {len(file_pcs)} functions.")

    # 3. Emit sh3_dispatch_table.c
    tbl_path = OUT_DIR / "sh3_dispatch_table.c"
    with open(tbl_path, "w") as f:
        f.write('#include "sh3_types.h"\n\n')
        f.write("Sh3BlockFn g_rom_blocks[2097152];\n")
        f.write("Sh3BlockFn g_ram_blocks[2097152];\n\n")
        for i in range(num_files):
            f.write(f"void sh3_register_blocks_{i}(void);\n")
        f.write("\nvoid sh3_init_dispatch_table(void) {\n")
        f.write("    memset(g_rom_blocks, 0, sizeof(g_rom_blocks));\n")
        f.write("    memset(g_ram_blocks, 0, sizeof(g_ram_blocks));\n")
        for i in range(num_files):
            f.write(f"    sh3_register_blocks_{i}();\n")
        f.write("}\n")
    print(f"Generated {tbl_path}")

    # 4. Run loop optimizer
    print("\nRunning in-block self-loop optimizer across generated code...")
    import optimize_mmpork_loops
    optimize_mmpork_loops.main()

    print("\nAOT Static Recompiler generation completed successfully!")

if __name__ == "__main__":
    main()
