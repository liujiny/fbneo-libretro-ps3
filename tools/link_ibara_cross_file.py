#!/usr/bin/env python3
"""Add cross-file direct next_fn linking to standalone/gen_ibara/sh3_code_*.c
while preserving zero-stack intra-file tail-call linking.
"""
import glob
import re
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
GEN_DIR = ROOT / "standalone/gen_ibara"


def main() -> int:
    files = sorted(GEN_DIR.glob("sh3_code_*.c"))
    all_blocks: set[int] = set()
    file_contents: dict[Path, str] = {}
    for p in files:
        txt = p.read_text()
        file_contents[p] = txt
        all_blocks.update(int(x, 16) for x in re.findall(r"^void block_([0-9a-fA-F]{8})\(Sh3VM \*vm\) \{", txt, re.M))

    hdr_lines = [
        "#ifndef SH3_ALL_BLOCKS_H",
        "#define SH3_ALL_BLOCKS_H",
        '#include "sh3_types.h"',
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
    ]
    for b in sorted(all_blocks):
        hdr_lines.append(f"void block_{b:08x}(Sh3VM *vm);")
    hdr_lines.extend(["#ifdef __cplusplus", "}", "#endif", "#endif /* SH3_ALL_BLOCKS_H */", ""])
    (GEN_DIR / "sh3_all_blocks.h").write_text("\n".join(hdr_lines))
    print(f"Wrote sh3_all_blocks.h with {len(all_blocks)} declarations")

    tail_re = re.compile(
        r"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
        r"(?:    if \(__builtin_expect\(vm->cycles > 0 && !vm->exit_code, 1\)\) \{\n.*?\n    \}\n)?\}",
        re.S,
    )

    total_patched = 0
    total_same = 0
    total_cross = 0

    for p in files:
        txt = file_contents[p]
        if '#include "sh3_all_blocks.h"' not in txt:
            txt = txt.replace('#include "sh3_types.h"', '#include "sh3_types.h"\n#include "sh3_all_blocks.h"', 1)

        parts = re.split(r"\n(?=void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{)", txt)
        file_blocks = set()
        for part in parts[1:]:
            m = re.match(r"void block_([0-9a-fA-F]{8})\(Sh3VM \*vm\) \{", part)
            if m:
                file_blocks.add(int(m.group(1), 16))

        new_parts = [parts[0]]
        for part in parts[1:]:
            m = re.match(r"void block_([0-9a-fA-F]{8})\(Sh3VM \*vm\) \{", part)
            if not m:
                new_parts.append(part)
                continue
            self_pc = int(m.group(1), 16)
            raw_targets = re.findall(r"vm->pc\s*=\s*(0x[0-9a-fA-F]+);", part)
            targets = sorted(set(int(x, 16) for x in raw_targets))
            same = [t for t in targets if t != self_pc and t in file_blocks]
            cross = [t for t in targets if t != self_pc and t in all_blocks and t not in file_blocks]

            if (same or cross) and tail_re.search(part):
                if len(targets) == 1 and len(same) == 1:
                    t = same[0]
                    link_code = (
                        f"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
                        f"    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {{\n"
                        f"        return block_{t:08x}(vm);\n"
                        f"    }}\n}}"
                    )
                elif len(targets) == 1 and len(cross) == 1:
                    t = cross[0]
                    link_code = (
                        f"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
                        f"    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {{\n"
                        f"        vm->next_fn = block_{t:08x};\n"
                        f"    }}\n}}"
                    )
                else:
                    checks = []
                    for t in same:
                        checks.append(f"        if (vm->pc == 0x{t:08x}u) return block_{t:08x}(vm);")
                    for t in cross:
                        checks.append(f"        if (vm->pc == 0x{t:08x}u) {{ vm->next_fn = block_{t:08x}; return; }}")
                    checks_str = "\n".join(checks)
                    link_code = (
                        f"    vm->mach=mach; vm->macl=macl; vm->t=t;\n"
                        f"    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {{\n"
                        f"{checks_str}\n"
                        f"    }}\n}}"
                    )
                part = tail_re.sub(link_code, part, count=1)
                total_patched += 1
                total_same += len(same)
                total_cross += len(cross)

            new_parts.append(part)

        p.write_text("\n".join(new_parts))

    print(f"Patched {total_patched} blocks (same_file={total_same}, cross_file_next_fn={total_cross})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
