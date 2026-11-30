#!/usr/bin/env python3
"""Apply direct intra-file tail-call block linking to MMPork recompiled code.

For every basic block in standalone/gen_mmpork/sh3_code_*.c:
- Identifies static branch targets (unconditional or conditional).
- If target is within the same translation unit (99%+ of targets):
  Generates a direct tail call:
  `if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) return block_TARGET(vm);`
- PowerPC GCC compiles intra-file tail calls into direct `b` branch instructions,
  reclaiming the stack frame before branching and completely bypassing:
  1. Return to Sh3Run_static
  2. g_ram_blocks / hash table lookup
  3. Indirect function pointer call (mtctr / bctrl bubble)
- Excludes:
  - self-loops (already handled by native while/goto in-block loops)
  - targets outside the file
  - targets in the disabled NAND range [0x0c0dd200, 0x0c0de100)
"""

import glob
import os
import re
import sys
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
os.chdir(ROOT)

NAND_DISABLED_LO = 0x0c0dd200
NAND_DISABLED_HI = 0x0c0de100

def process_file(filepath):
    with open(filepath, "r") as f:
        content = f.read()

    # Split into block functions
    # Each block begins with 'void block_XXXXXXXX(Sh3VM *vm) {'
    parts = re.split(r'\n(?=void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{)', content)
    header = parts[0]
    
    file_blocks = set()
    for p in parts[1:]:
        m = re.match(r'void (block_([0-9a-fA-F]{8}))\(Sh3VM \*vm\) \{', p)
        if m:
            file_blocks.add(int(m.group(2), 16))

    # Generate forward declarations for all blocks in this file
    fwd_decls = ["\n/* Forward declarations for direct intra-file tail-call linking */"]
    for b in sorted(file_blocks):
        fwd_decls.append(f"void block_{b:08x}(Sh3VM *vm);")
    fwd_header = "\n".join(fwd_decls) + "\n\n"

    new_parts = [header + fwd_header]
    patched_count = 0
    total_links = 0

    tail_marker = "    vm->mach=mach; vm->macl=macl; vm->t=t;\n}"

    for p in parts[1:]:
        m = re.match(r'void (block_([0-9a-fA-F]{8}))\(Sh3VM \*vm\) \{', p)
        if not m:
            new_parts.append(p)
            continue

        self_pc = int(m.group(2), 16)
        raw_targets = re.findall(r'vm->pc\s*=\s*(0x[0-9a-fA-F]+);', p)
        targets = sorted(list(set(int(x, 16) for x in raw_targets)))

        # Filter valid intra-file targets
        valid_targets = []
        for t in targets:
            if t == self_pc:
                continue
            if NAND_DISABLED_LO <= t < NAND_DISABLED_HI:
                continue
            if t in file_blocks:
                valid_targets.append(t)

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
                checks = "\n".join([
                    f"        if (vm->pc == 0x{t:08x}u) return block_{t:08x}(vm);"
                    for t in valid_targets
                ])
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

    out_content = "\n".join(new_parts)
    with open(filepath, "w") as f:
        f.write(out_content)

    print(f"{filepath.name}: {patched_count}/{len(file_blocks)} blocks linked ({total_links} branch links)")
    return patched_count, total_links, len(file_blocks)

def main():
    files = sorted(glob.glob("standalone/gen_mmpork/sh3_code_*.c"))
    total_patched = 0
    total_links = 0
    total_blocks = 0

    print(f"Applying intra-file block linking to {len(files)} source files...")
    for f in files:
        p, l, b = process_file(Path(f))
        total_patched += p
        total_links += l
        total_blocks += b

    print(f"\nSummary:")
    print(f"  Total blocks linked: {total_patched} / {total_blocks} ({total_patched * 100.0 / total_blocks:.1f}%)")
    print(f"  Total direct branch links: {total_links}")

if __name__ == "__main__":
    main()
