#!/usr/bin/env python3
"""Transform self-loops in MMPork recompiled basic blocks into native in-block loops.

Eliminates the ~1,080 host cycle dispatcher overhead for every iteration of
tight inner loops (e.g. 0x0c0620b8 buffer memset/copy, delay loops, polling).
"""

import glob
import re
from pathlib import Path

def patch_block(block_str):
    m_head = re.match(r"(void (block_([0-9a-fA-F]{8}))\(Sh3VM \*vm\) \{)(.*)", block_str, re.DOTALL)
    if not m_head:
        return block_str

    full_head, fn_name, pc_hex, rest = m_head.groups()
    pc_int = int(pc_hex, 16)
    target_pc_str = f"0x{pc_int:08x}"

    # Check if this block targets itself
    if f"vm->pc = {target_pc_str};" not in rest:
        return block_str

    # Unconditional stall loop (bra . ; nop): yield remaining slice cycles
    if "if (" not in rest and f"vm->pc = {target_pc_str};" in rest:
        new_rest = rest.replace(
            f"vm->pc = {target_pc_str};",
            f"vm->pc = {target_pc_str}; if (vm->cycles > 0) vm->cycles = 0;"
        )
        return full_head + new_rest

    # Find the cycle cost at the end of the block
    m_cyc = re.search(r"\n    vm->cycles -= (\d+);\n    vm->r\[0\]=", rest)
    if not m_cyc:
        return block_str
    cycles = int(m_cyc.group(1))

    init_marker = "uint32_t mach = vm->mach, macl = vm->macl, t = vm->t;\n"
    if init_marker not in rest:
        return block_str

    old_end = f"\n    vm->cycles -= {cycles};\n    vm->r[0]="
    new_end = f"\n    vm->cycles -= {cycles};\nblock_exit_{pc_hex}:\n    vm->r[0]="
    if old_end not in rest:
        return block_str

    # Check that self assignment exists exactly once before the end
    self_assign = f"vm->pc = {target_pc_str};"
    if rest.count(self_assign) != 1:
        return block_str

    new_branch = (
        f"vm->cycles -= {cycles};\n"
        f"        if (__builtin_expect(vm->cycles > 0, 1)) {{\n"
        f"            goto loop_start_{pc_hex};\n"
        f"        }}\n"
        f"        vm->pc = {target_pc_str};\n"
        f"        goto block_exit_{pc_hex};"
    )

    rest = rest.replace(init_marker, f"{init_marker}loop_start_{pc_hex}:\n", 1)
    rest = rest.replace(self_assign, new_branch, 1)
    rest = rest.replace(old_end, new_end, 1)

    return full_head + rest

def main():
    files = sorted(glob.glob("standalone/gen_mmpork/sh3_code_*.c"))
    total_patched = 0
    for fpath in files:
        with open(fpath, "r") as fp:
            content = fp.read()

        parts = re.split(r"(void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{)", content)
        patched_parts = [parts[0]]
        file_patched = 0

        for i in range(1, len(parts), 2):
            block_code = parts[i] + parts[i+1]
            patched_block = patch_block(block_code)
            if patched_block != block_code:
                file_patched += 1
            patched_parts.append(patched_block)

        if file_patched > 0:
            with open(fpath, "w") as fp:
                fp.write("".join(patched_parts))
            print(f"Patched {file_patched:3d} self-loops in {fpath}")
            total_patched += file_patched

    print(f"Total self-loops optimized: {total_patched}")

if __name__ == "__main__":
    main()
