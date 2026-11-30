#!/usr/bin/env python3
"""
build_ibara_recompiler.py - Full AOT Static Recompiler Generator for Ibara (ibara.zip)
Integrates:
1. All hardware vectors + 19,431 basic-block PCs & 1,336 function entries from ibara360 CFG + literal pool scans.
2. Complete SH-3 opcode coverage (including banked registers STCRBANK/LDCRBANK and SH3_UPDATE_SR for RTE/LDC).
3. Accurate branch delay slots (bt/s and bf/s unconditional delay slot execution with pre-latched condition).
4. Zero-underflow guarded calloc clear loops (0x0c04a510 and 0x0c04a740).
5. In-block self-loop optimization + VBLANK idle fast-forward at 0x0c04a0aa (polling 0x0c0022f0).
6. Direct intra-file tail-call block linking (bypassing Sh3Run_static dispatch overhead).
7. Endian-safe sh3_types.h (zero overhead on Big-Endian Cell PPU; also runs natively on Little-Endian host).
"""

import glob
import os
import re
import struct
import sys
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/sh3rec"))
from sh3_opcodes import decode_insn

ROM_PATH = ROOT / "roms/ibara/ibara_program.bin"
RAM_PATH = ROOT / "roms/ibara/ibara_ram_init.bin"
OUT_DIR = ROOT / "standalone/gen_ibara"
IBARA360_DRC_DIR = Path("/tmp/ibara360/gen/ibara_drc")

IBARA_ROM_BLOCKS = 262144   # Covers 0x00000000..0x0007ffff (512 KB ROM window)
IBARA_RAM_BLOCKS = 1048576  # Covers 0x0c000000..0x0c1fffff (2 MB RAM code window)

SPECIAL_CALLOC_PCS = {
    0x0c04a510, 0x0c04a512, 0x0c04a514, 0x0c04a516,
    0x0c04a740, 0x0c04a742, 0x0c04a744, 0x0c04a746,
}


def emit_sh3_types_h(out_dir: Path) -> None:
    header_path = out_dir / "sh3_types.h"
    header_path.write_text(f"""#ifndef SH3_TYPES_H
#define SH3_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#define SH3_FROM_BE16(v) __builtin_bswap16(v)
#define SH3_FROM_BE32(v) __builtin_bswap32(v)
#define SH3_TO_BE16(v)   __builtin_bswap16(v)
#define SH3_TO_BE32(v)   __builtin_bswap32(v)
#else
#define SH3_FROM_BE16(v) (v)
#define SH3_FROM_BE32(v) (v)
#define SH3_TO_BE16(v)   (v)
#define SH3_TO_BE32(v)   (v)
#endif

#define SH3_UPDATE_SR(new_val) do {{ \\
    uint32_t _n_sr = (new_val) & 0x700083f3u; \\
    if ((sr ^ _n_sr) & (1u << 29)) {{ \\
        uint32_t _bt; \\
        _bt = vm->r_bank[0]; vm->r_bank[0] = r0; r0 = _bt; \\
        _bt = vm->r_bank[1]; vm->r_bank[1] = r1; r1 = _bt; \\
        _bt = vm->r_bank[2]; vm->r_bank[2] = r2; r2 = _bt; \\
        _bt = vm->r_bank[3]; vm->r_bank[3] = r3; r3 = _bt; \\
        _bt = vm->r_bank[4]; vm->r_bank[4] = r4; r4 = _bt; \\
        _bt = vm->r_bank[5]; vm->r_bank[5] = r5; r5 = _bt; \\
        _bt = vm->r_bank[6]; vm->r_bank[6] = r6; r6 = _bt; \\
        _bt = vm->r_bank[7]; vm->r_bank[7] = r7; r7 = _bt; \\
    }} \\
    sr = _n_sr; t = sr & 1; \\
}} while(0)

#ifdef __cplusplus
extern "C" {{
#endif

typedef struct Sh3VM {{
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
}} Sh3VM;

typedef void (*Sh3BlockFn)(Sh3VM *vm);

extern uint8_t *g_main_ram;
extern uint8_t *g_main_rom;
extern uint8_t *g_cache_ram;

#define IBARA_HASH_SIZE 131072u
#define IBARA_HASH_MASK (IBARA_HASH_SIZE - 1u)
typedef struct {{
    uint32_t pc;
    Sh3BlockFn fn;
}} Sh3HashEntry;
extern Sh3HashEntry g_block_hash[IBARA_HASH_SIZE];

static inline void sh3_hash_insert(uint32_t pc, Sh3BlockFn fn) {{
    uint32_t masked = pc & 0x0fffffffu;
    uint32_t idx = (((masked >> 1) * 0x9e3779b1u) >> 15) & IBARA_HASH_MASK;
    while (g_block_hash[idx].fn && g_block_hash[idx].pc != masked) {{
        idx = (idx + 1u) & IBARA_HASH_MASK;
    }}
    g_block_hash[idx].pc = masked;
    g_block_hash[idx].fn = fn;
}}

static inline Sh3BlockFn sh3_find_block(uint32_t pc) {{
    uint32_t masked = pc & 0x0fffffffu;
    uint32_t idx = (((masked >> 1) * 0x9e3779b1u) >> 15) & IBARA_HASH_MASK;
    for (;;) {{
        Sh3BlockFn fn = g_block_hash[idx].fn;
        if (!fn) return 0;
        if (g_block_hash[idx].pc == masked) return fn;
        idx = (idx + 1u) & IBARA_HASH_MASK;
    }}
}}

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

ALWAYS_INLINE uint8_t cv1k_fast_read_b(Sh3VM *vm, uint32_t addr) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        return g_main_ram[(norm - 0x0c000000u) & 0x007fffffu];
    }}
    if (norm < 0x00400000u) {{
        return g_main_rom[norm];
    }}
    return cv1k_read_b(vm, addr);
}}

ALWAYS_INLINE uint16_t cv1k_fast_read_w(Sh3VM *vm, uint32_t addr) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }}
    if (norm < 0x00400000u) {{
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_rom + norm));
    }}
    return cv1k_read_w(vm, addr);
}}

ALWAYS_INLINE uint32_t cv1k_fast_read_l(Sh3VM *vm, uint32_t addr) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }}
    if (norm < 0x00400000u) {{
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_rom + norm));
    }}
    return cv1k_read_l(vm, addr);
}}

ALWAYS_INLINE void cv1k_fast_write_b(Sh3VM *vm, uint32_t addr, uint8_t v) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        g_main_ram[(norm - 0x0c000000u) & 0x007fffffu] = v;
        return;
    }}
    cv1k_write_b(vm, addr, v);
}}

ALWAYS_INLINE void cv1k_fast_write_w(Sh3VM *vm, uint32_t addr, uint16_t v) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        *(uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = SH3_TO_BE16(v);
        return;
    }}
    cv1k_write_w(vm, addr, v);
}}

ALWAYS_INLINE void cv1k_fast_write_l(Sh3VM *vm, uint32_t addr, uint32_t v) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        *(uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = SH3_TO_BE32(v);
        return;
    }}
    cv1k_write_l(vm, addr, v);
}}

ALWAYS_INLINE uint16_t cv1k_fast_read_w_pc(Sh3VM *vm, uint32_t addr) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }}
    if (norm < 0x00400000u) {{
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_rom + norm));
    }}
    return cv1k_read_w(vm, addr);
}}

ALWAYS_INLINE uint32_t cv1k_fast_read_l_pc(Sh3VM *vm, uint32_t addr) {{
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {{
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }}
    if (norm < 0x00400000u) {{
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_rom + norm));
    }}
    return cv1k_read_l(vm, addr);
}}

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
}}
#endif

#endif /* SH3_TYPES_H */
""")


def rewrite_sr_updates(c_code: str) -> str:
    c_code = re.sub(r"\bsr\s*=\s*(r\d+)\s*;\s*t\s*=\s*sr\s*&\s*1\s*;", r"SH3_UPDATE_SR(\1);", c_code)
    c_code = re.sub(
        r"\bsr\s*=\s*READ_L\(r(\d+)\)\s*;\s*t\s*=\s*sr\s*&\s*1\s*;\s*r\1\s*\+=\s*4\s*;",
        r"SH3_UPDATE_SR(READ_L(r\1)); r\1 += 4;",
        c_code,
    )
    return c_code


def optimize_self_loops_in_text(content: str) -> tuple[str, int]:
    parts = re.split(r"(void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{)", content)
    out = [parts[0]]
    patched = 0
    init_marker = "uint32_t mach = vm->mach, macl = vm->macl, t = vm->t;\n"

    for i in range(1, len(parts), 2):
        block_str = parts[i] + parts[i + 1]
        m_head = re.match(r"(void (block_([0-9a-fA-F]{8}))\(Sh3VM \*vm\) \{)(.*)", block_str, re.DOTALL)
        if not m_head:
            out.append(block_str)
            continue
        full_head, _, pc_hex, rest = m_head.groups()
        pc_int = int(pc_hex, 16)
        target_pc_str = f"0x{pc_int:08x}"

        if f"vm->pc = {target_pc_str};" not in rest:
            out.append(block_str)
            continue

        # Unconditional stall loop (bra . ; nop): yield slice cycles
        if "if (" not in rest:
            new_rest = rest.replace(
                f"vm->pc = {target_pc_str};",
                f"vm->pc = {target_pc_str}; if (vm->cycles > 0) vm->cycles = 0;",
            )
            out.append(full_head + new_rest)
            patched += 1
            continue

        m_cyc = re.search(r"\n    vm->cycles -= (\d+);\n    vm->r\[0\]=", rest)
        if not m_cyc or init_marker not in rest:
            out.append(block_str)
            continue
        cycles = int(m_cyc.group(1))
        old_end = f"\n    vm->cycles -= {cycles};\n    vm->r[0]="
        new_end = f"\n    vm->cycles -= {cycles};\nblock_exit_{pc_hex}:\n    vm->r[0]="
        self_assign = f"vm->pc = {target_pc_str};"
        if old_end not in rest or rest.count(self_assign) != 1:
            out.append(block_str)
            continue

        # VBLANK idle wait loop (0x0c04a0aa): if loop repeats, yield remaining slice cycles
        idle_yield = " if (vm->cycles > 0) vm->cycles = 0;" if pc_int == 0x0c04a0AA else ""
        new_branch = (
            f"vm->cycles -= {cycles};{idle_yield}\n"
            f"        if (__builtin_expect(vm->cycles > 0, 1)) {{\n"
            f"            goto loop_start_{pc_hex};\n"
            f"        }}\n"
            f"        vm->pc = {target_pc_str};\n"
            f"        goto block_exit_{pc_hex};"
        )
        rest = rest.replace(init_marker, f"{init_marker}loop_start_{pc_hex}:\n", 1)
        rest = rest.replace(self_assign, new_branch, 1)
        rest = rest.replace(old_end, new_end, 1)
        out.append(full_head + rest)
        patched += 1

    return "".join(out), patched


def link_intra_file_blocks(content: str) -> tuple[str, int, int, int]:
    parts = re.split(r"\n(?=void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{)", content)
    header = parts[0]

    file_blocks = set()
    for p in parts[1:]:
        m = re.match(r"void block_([0-9a-fA-F]{8})\(Sh3VM \*vm\) \{", p)
        if m:
            file_blocks.add(int(m.group(1), 16))

    fwd_decls = ["\n/* Forward declarations for direct intra-file tail-call linking */"]
    for b in sorted(file_blocks):
        fwd_decls.append(f"void block_{b:08x}(Sh3VM *vm);")
    fwd_header = "\n".join(fwd_decls) + "\n\n"

    new_parts = [header + fwd_header]
    patched_count = 0
    total_links = 0
    tail_marker = "    vm->mach=mach; vm->macl=macl; vm->t=t;\n}"

    for p in parts[1:]:
        m = re.match(r"void block_([0-9a-fA-F]{8})\(Sh3VM \*vm\) \{", p)
        if not m:
            new_parts.append(p)
            continue
        self_pc = int(m.group(1), 16)
        raw_targets = re.findall(r"vm->pc\s*=\s*(0x[0-9a-fA-F]+);", p)
        targets = sorted(set(int(x, 16) for x in raw_targets))
        valid_targets = [t for t in targets if t != self_pc and t in file_blocks]

        if tail_marker in p and valid_targets:
            if len(targets) == 1 and len(valid_targets) == 1:
                t = valid_targets[0]
                link_code = (
                    f"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
                    f"    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {{\n"
                    f"        return block_{t:08x}(vm);\n"
                    f"    }}\n}}"
                )
            else:
                checks = "\n".join(
                    f"        if (vm->pc == 0x{t:08x}u) return block_{t:08x}(vm);"
                    for t in valid_targets
                )
                link_code = (
                    f"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
                    f"    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {{\n"
                    f"{checks}\n"
                    f"    }}\n}}"
                )
            p = p.replace(tail_marker, link_code, 1)
            patched_count += 1
            total_links += len(valid_targets)

        new_parts.append(p)

    return "\n".join(new_parts), patched_count, total_links, len(file_blocks)


def main():
    print("=========================================================================")
    print("  Generating Full AOT Static Recompiler for Ibara (ibara.zip)            ")
    print("=========================================================================")

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rom = ROM_PATH.read_bytes()
    ram = RAM_PATH.read_bytes()
    rom_size, ram_size = len(rom), len(ram)
    rom_words = struct.unpack(f">{rom_size // 2}H", rom)
    ram_words = struct.unpack(f">{ram_size // 2}H", ram)

    def get_op(pc: int) -> int:
        norm = pc & 0x0FFFFFFF
        if norm >= 0x0C000000:
            off = norm - 0x0C000000
            if 0 <= off + 1 < ram_size:
                return ram_words[off // 2]
        elif 0 <= norm + 1 < rom_size:
            return rom_words[norm // 2]
        return 0

    entry_points = {
        0x00000000,  # Reset vector
        0x0C000100,  # VBR general exception
        0x0C000400,  # VBR TLB miss
        0x0C000600,  # VBR interrupt
        0x0C002A30,  # Decompressor
        0x0C04EB20,  # Main entry after decompression
    }
    entry_points.update(SPECIAL_CALLOC_PCS)

    # Vector table at 0x0c001000..0x0c002000
    for off in range(0x1000, 0x2000, 4):
        v = struct.unpack(">I", ram[off : off + 4])[0]
        if v:
            phys = v & 0x0FFFFFFF
            if (phys & 1) == 0 and (0x0C000000 <= phys < 0x0C200000):
                entry_points.add(phys)

    # Seed all discovered function entries & basic blocks from ibara360 reference
    if IBARA360_DRC_DIR.exists():
        ibara360_pcs = set()
        for p in sorted(IBARA360_DRC_DIR.glob("recomp_*.c")):
            txt = p.read_text()
            ibara360_pcs.update(int(x, 16) & 0x0FFFFFFF for x in re.findall(r"void f_([0-9A-Fa-f]+)\(", txt))
            ibara360_pcs.update(int(x, 16) & 0x0FFFFFFF for x in re.findall(r"BLKS\(0x([0-9A-Fa-f]+)u\)", txt))
            ibara360_pcs.update(int(x, 16) & 0x0FFFFFFF for x in re.findall(r"case 0x([0-9A-Fa-f]+)u:", txt))
        entry_points.update(pc for pc in ibara360_pcs if (pc & 1) == 0)
        print(f"Seeded {len(ibara360_pcs)} unique block/function PCs from ibara360 reference.")

    # Literal-pool pointer scans (ROM < 0x51000, RAM < 0x1E0000)
    rom_code_size = min(0x51000, rom_size)
    for w in struct.unpack(f">{rom_code_size // 4}I", rom[:rom_code_size]):
        w &= 0x0FFFFFFF
        if (w & 1) == 0 and ((0 <= w < rom_code_size) or (0x0C000000 <= w < 0x0C1E0000)):
            entry_points.add(w)

    ram_code_size = min(0x200000, ram_size)
    for w in struct.unpack(f">{min(0x1E0000, ram_size) // 4}I", ram[: min(0x1E0000, ram_size)]):
        w &= 0x0FFFFFFF
        if (w & 1) == 0 and ((0 <= w < rom_code_size) or (0x0C000000 <= w < 0x0C1E0000)):
            # Verify it points to a decodable instruction (not 0x0000 padding)
            if get_op(w) != 0:
                entry_points.add(w)

    print(f"Total seed entry points: {len(entry_points)}. Tracing CFG...")

    blocks = {}
    queue = deque(sorted(entry_points))

    while queue:
        pc = queue.popleft()
        norm_pc = pc & 0x0FFFFFFF
        if norm_pc in blocks:
            continue
        if norm_pc in SPECIAL_CALLOC_PCS:
            blocks[norm_pc] = []
            continue

        curr = norm_pc
        block_insns = []
        is_ram = curr >= 0x0C000000
        max_addr = (0x0C000000 + ram_code_size) if is_ram else rom_code_size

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
                    bt = insn.branch_target & 0x0FFFFFFF
                    if bt not in blocks:
                        queue.append(bt)

                if insn.is_call or insn.mnemonic.startswith(("bt", "bf", "bsr", "jsr", "bsrf")):
                    fall = (curr + (4 if insn.is_delay_slot else 2)) & 0x0FFFFFFF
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

    ram_blocks = [pc for pc in blocks if pc >= 0x0C000000]
    rom_blocks = [pc for pc in blocks if pc < 0x0C000000]
    print(f"Total compiled blocks: {len(blocks)} (ROM: {len(rom_blocks)}, RAM: {len(ram_blocks)})")
    print(f"RAM block span: 0x{min(ram_blocks):08x} .. 0x{max(ram_blocks):08x}")
    assert max(ram_blocks) < 0x0C000000 + (IBARA_RAM_BLOCKS * 2), "RAM block exceeds IBARA_RAM_BLOCKS!"
    if rom_blocks:
        assert max(rom_blocks) < (IBARA_ROM_BLOCKS * 2), "ROM block exceeds IBARA_ROM_BLOCKS!"

    emit_sh3_types_h(OUT_DIR)

    num_files = 16
    sorted_pcs = sorted(blocks.keys())
    chunk_size = (len(sorted_pcs) + num_files - 1) // num_files

    calloc_helpers = """
/* Guarded calloc zero-clear helpers for 0x0c04a510 and 0x0c04a740 */
static void calloc_clear(Sh3VM *vm, uint32_t entry)
{
    const uint32_t dest = vm->r[2] & 0x1fffffffu;
    uint32_t words = vm->r[3];
    if (!words && !vm->macl && vm->r[0] == vm->r[2] &&
        !(dest & 3u) && dest >= 0x0c000000u && dest < 0x0c800000u) {
        vm->cycles--;
        vm->pc = entry + 8;
        return;
    }
    if (!words || (dest & 3u) || dest < 0x0c000000u || dest >= 0x0c800000u ||
        (dest + ((uint64_t)words << 2)) > 0x0c800000ull) {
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

void block_0c04a510(Sh3VM *vm) { calloc_clear(vm, 0x0c04a510); }
void block_0c04a512(Sh3VM *vm) {
    vm->t = --vm->r[3] == 0;
    vm->cycles--;
    calloc_branch(vm, 0x0c04a510);
}
void block_0c04a514(Sh3VM *vm) { calloc_branch(vm, 0x0c04a510); }
void block_0c04a516(Sh3VM *vm) {
    vm->r[2] += 4;
    vm->cycles--;
    vm->pc = 0x0c04a518;
}

void block_0c04a740(Sh3VM *vm) { calloc_clear(vm, 0x0c04a740); }
void block_0c04a742(Sh3VM *vm) {
    vm->t = --vm->r[3] == 0;
    vm->cycles--;
    calloc_branch(vm, 0x0c04a740);
}
void block_0c04a744(Sh3VM *vm) { calloc_branch(vm, 0x0c04a740); }
void block_0c04a746(Sh3VM *vm) {
    vm->r[2] += 4;
    vm->cycles--;
    vm->pc = 0x0c04a748;
}
"""

    total_loops = 0
    total_linked = 0
    total_links = 0

    for file_idx in range(num_files):
        file_pcs = sorted_pcs[file_idx * chunk_size : (file_idx + 1) * chunk_size]
        c_file_path = OUT_DIR / f"sh3_code_{file_idx}.c"

        buf = ['#include "sh3_types.h"\n\n']
        if file_idx == 0:
            buf.append(calloc_helpers + "\n")

        for pc in file_pcs:
            if pc in SPECIAL_CALLOC_PCS:
                continue

            insns = blocks[pc]
            buf.append(f"void block_{pc:08x}(Sh3VM *vm) {{\n")
            buf.append("    Sh3VM *ctx = vm; (void)ctx;\n")
            buf.append("    uint32_t r0 = vm->r[0], r1 = vm->r[1], r2 = vm->r[2], r3 = vm->r[3];\n")
            buf.append("    uint32_t r4 = vm->r[4], r5 = vm->r[5], r6 = vm->r[6], r7 = vm->r[7];\n")
            buf.append("    uint32_t r8 = vm->r[8], r9 = vm->r[9], r10 = vm->r[10], r11 = vm->r[11];\n")
            buf.append("    uint32_t r12 = vm->r[12], r13 = vm->r[13], r14 = vm->r[14], r15 = vm->r[15];\n")
            buf.append("    uint32_t pr = vm->pr, sr = vm->sr, gbr = vm->gbr, vbr = vm->vbr;\n")
            buf.append("    uint32_t spc = vm->spc, ssr = vm->ssr;\n")
            buf.append("    uint32_t mach = vm->mach, macl = vm->macl, t = vm->t;\n\n")

            total_cycles = 0
            for idx, insn in enumerate(insns):
                total_cycles += insn.cycles
                if insn.is_branch:
                    delay_insn = insns[idx + 1] if (insn.is_delay_slot and idx + 1 < len(insns)) else None
                    d_code = rewrite_sr_updates(delay_insn.c_code) if delay_insn else ""

                    if insn.mnemonic.startswith("trapa "):
                        buf.append(f"    {insn.c_code}\n")
                        buf.append(f"    vm->pc = 0x{insn.pc + 2:08x};\n")
                    elif insn.mnemonic.startswith("bt/s"):
                        buf.append("    {\n")
                        buf.append("        uint32_t cond_taken = (t);\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        if (cond_taken) {\n")
                        buf.append(f"            vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                        buf.append("        } else {\n")
                        buf.append(f"            vm->pc = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                        buf.append("        }\n")
                        buf.append("    }\n")
                    elif insn.mnemonic.startswith("bf/s"):
                        buf.append("    {\n")
                        buf.append("        uint32_t cond_taken = (!t);\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        if (cond_taken) {\n")
                        buf.append(f"            vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                        buf.append("        } else {\n")
                        buf.append(f"            vm->pc = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                        buf.append("        }\n")
                        buf.append("    }\n")
                    elif insn.mnemonic.startswith("bt"):
                        buf.append(f"    if (t) {{ vm->pc = 0x{insn.branch_target & 0xffffffff:08x}; }} else {{ vm->pc = 0x{(insn.pc + 2) & 0xffffffff:08x}; }}\n")
                    elif insn.mnemonic.startswith("bf"):
                        buf.append(f"    if (!t) {{ vm->pc = 0x{insn.branch_target & 0xffffffff:08x}; }} else {{ vm->pc = 0x{(insn.pc + 2) & 0xffffffff:08x}; }}\n")
                    elif insn.mnemonic.startswith("braf"):
                        rn = (insn.op >> 8) & 0xF
                        buf.append("    {\n")
                        buf.append(f"        uint32_t braf_pc = 0x{(insn.pc + 4) & 0xffffffff:08x} + r{rn};\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = braf_pc;\n")
                        buf.append("    }\n")
                    elif insn.mnemonic.startswith("bsrf"):
                        rn = (insn.op >> 8) & 0xF
                        buf.append("    {\n")
                        buf.append(f"        uint32_t bsrf_pc = 0x{(insn.pc + 4) & 0xffffffff:08x} + r{rn};\n")
                        buf.append(f"        pr = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = bsrf_pc;\n")
                        buf.append("    }\n")
                    elif insn.mnemonic.startswith("bra "):
                        if delay_insn:
                            buf.append(f"    /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"    {d_code}\n")
                        buf.append(f"    vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                    elif insn.mnemonic.startswith("bsr "):
                        buf.append(f"    pr = 0x{(insn.pc + 4) & 0xffffffff:08x};\n")
                        if delay_insn:
                            buf.append(f"    /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"    {d_code}\n")
                        buf.append(f"    vm->pc = 0x{insn.branch_target & 0xffffffff:08x};\n")
                    elif insn.mnemonic == "rte":
                        buf.append("    {\n")
                        buf.append("        uint32_t ret_pc = spc;\n")
                        buf.append("        SH3_UPDATE_SR(ssr);\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = ret_pc;\n")
                        buf.append("    }\n")
                    elif insn.mnemonic == "rts":
                        buf.append("    {\n")
                        buf.append("        uint32_t ret_pc = pr;\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = ret_pc;\n")
                        buf.append("    }\n")
                    elif insn.is_call:  # jsr @Rn
                        rn = (insn.op >> 8) & 0xF
                        buf.append("    {\n")
                        buf.append(f"        uint32_t call_pc = r{rn};\n")
                        buf.append(f"        pr = 0x{insn.pc + 4:08x};\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = call_pc;\n")
                        buf.append("    }\n")
                    elif insn.mnemonic.startswith("jmp"):
                        rn = (insn.op >> 8) & 0xF
                        buf.append("    {\n")
                        buf.append(f"        uint32_t jmp_pc = r{rn};\n")
                        if delay_insn:
                            buf.append(f"        /* Delay slot: {delay_insn.mnemonic} */\n")
                            buf.append(f"        {d_code}\n")
                        buf.append("        vm->pc = jmp_pc;\n")
                        buf.append("    }\n")
                    break
                else:
                    buf.append(f"    {rewrite_sr_updates(insn.c_code)}\n")

            if not any(i.is_branch for i in insns):
                fall_pc = (insns[-1].pc + 2) & 0xFFFFFFFF
                buf.append(f"    vm->pc = 0x{fall_pc:08x};\n")

            buf.append(f"\n    vm->cycles -= {total_cycles};\n")
            buf.append("    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3;\n")
            buf.append("    vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7;\n")
            buf.append("    vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11;\n")
            buf.append("    vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;\n")
            buf.append("    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr;\n")
            buf.append("    vm->spc=spc; vm->ssr=ssr;\n")
            buf.append("    vm->mach=mach; vm->macl=macl; vm->t=t;\n")
            buf.append("}\n\n")

        buf.append(f"void sh3_register_blocks_{file_idx}(void) {{\n")
        buf.append("    typedef struct { uint32_t pc; Sh3BlockFn fn; } Entry;\n")
        buf.append("    static const Entry s_table[] = {\n")
        for pc in file_pcs:
            buf.append(f"        {{ 0x{pc:08x}, block_{pc:08x} }},\n")
        buf.append("    };\n")
        buf.append("    for (size_t i = 0; i < sizeof(s_table)/sizeof(s_table[0]); ++i) {\n")
        buf.append("        sh3_hash_insert(s_table[i].pc, s_table[i].fn);\n")
        buf.append("    }\n")
        buf.append("}\n")

        text = "".join(buf)
        text, n_loops = optimize_self_loops_in_text(text)
        text, n_linked, n_links, _ = link_intra_file_blocks(text)
        total_loops += n_loops
        total_linked += n_linked
        total_links += n_links

        c_file_path.write_text(text)
        print(f"Generated {c_file_path.name}: {len(file_pcs)} blocks, {n_loops} self-loops, {n_linked} linked ({n_links} edges)")

    tbl_path = OUT_DIR / "sh3_dispatch_table.c"
    tbl_lines = [
        '#include "sh3_types.h"\n\n',
        "Sh3HashEntry g_block_hash[IBARA_HASH_SIZE];\n\n",
    ]
    for i in range(num_files):
        tbl_lines.append(f"void sh3_register_blocks_{i}(void);\n")
    tbl_lines.append("\nvoid sh3_init_dispatch_table(void) {\n")
    tbl_lines.append("    memset(g_block_hash, 0, sizeof(g_block_hash));\n")
    for i in range(num_files):
        tbl_lines.append(f"    sh3_register_blocks_{i}();\n")
    tbl_lines.append("}\n")
    tbl_path.write_text("".join(tbl_lines))

    print(f"\nSummary: {len(blocks)} blocks, {total_loops} self-loops, {total_linked} linked blocks ({total_links} direct tail-calls)")


if __name__ == "__main__":
    main()
