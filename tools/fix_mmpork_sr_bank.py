#!/usr/bin/env python3
import os
import re
import glob

def main():
    types_path = "standalone/gen_mmpork/sh3_types.h"
    with open(types_path, "r") as f:
        types_content = f.read()

    macro_def = """#define SH3_UPDATE_SR(new_val) do { \\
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
"""

    if "SH3_UPDATE_SR" not in types_content:
        # Insert before extern "C"
        idx = types_content.find('#ifdef __cplusplus')
        if idx != -1:
            types_content = types_content[:idx] + macro_def + "\n" + types_content[idx:]
        else:
            types_content += "\n" + macro_def + "\n"
        with open(types_path, "w") as f:
            f.write(types_content)
        print(f"[OK] Added SH3_UPDATE_SR macro to {types_path}")

    # Now patch sh3_code_*.c
    c_files = sorted(glob.glob("standalone/gen_mmpork/sh3_code_*.c"))
    total_rte = 0
    total_reg = 0
    total_mem = 0

    for path in c_files:
        with open(path, "r") as f:
            content = f.read()

        # Count occurrences
        rte_count = len(re.findall(r"sr\s*=\s*vm->ssr;\s*t\s*=\s*sr\s*&\s*1;", content))
        reg_matches = len(re.findall(r"sr\s*=\s*(r\d+);\s*t\s*=\s*sr\s*&\s*1;", content))
        mem_count = len(re.findall(r"sr\s*=\s*READ_L\(r15\);\s*t\s*=\s*sr\s*&\s*1;\s*r15\s*\+=\s*4;", content))

        content = re.sub(
            r"sr\s*=\s*vm->ssr;\s*t\s*=\s*sr\s*&\s*1;",
            "SH3_UPDATE_SR(vm->ssr);",
            content
        )

        content = re.sub(
            r"sr\s*=\s*(r\d+);\s*t\s*=\s*sr\s*&\s*1;",
            r"SH3_UPDATE_SR(\1);",
            content
        )

        content = re.sub(
            r"sr\s*=\s*READ_L\(r15\);\s*t\s*=\s*sr\s*&\s*1;\s*r15\s*\+=\s*4;",
            "SH3_UPDATE_SR(READ_L(r15)); r15 += 4;",
            content
        )

        with open(path, "w") as f:
            f.write(content)

        total_rte += rte_count
        total_reg += reg_matches
        total_mem += mem_count
        if rte_count or reg_matches or mem_count:
            print(f"Patched {os.path.basename(path)}: {rte_count} rte, {reg_matches} reg ldc, {mem_count} mem ldc")

    print(f"Total patched: {total_rte} rte, {total_reg} reg ldc, {total_mem} mem ldc (sum={total_rte+total_reg+total_mem})")

if __name__ == "__main__":
    main()
