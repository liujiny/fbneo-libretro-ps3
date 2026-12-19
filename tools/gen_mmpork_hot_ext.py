#!/usr/bin/env python3
"""Generate mmpork_hot_blocks_ext.c for all remaining uncovered SH-3 miss PCs."""
import re, sys
from collections import deque
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
SCRATCH = Path("/home/humor/.gemini/antigravity/brain/feb6f01d-be31-485e-b85d-5a52395ba826/scratch")
OUT_C = ROOT / "build-cellsdk-mmpork-release/mmpork_hot_blocks_ext.c"

sys.path.insert(0, str(ROOT / "tools/sh3rec"))
from sh3_lifter import Sh3Lifter
from battle_superblocks import node

IDLE_WORDS = (0x0c002310, 0x0c1d1346, 0x0c1de160)

def load_pcs(name: str) -> set[int]:
    p = SCRATCH / name
    res = set()
    if p.exists():
        for line in p.read_text().splitlines():
            line = line.strip()
            if line.startswith("0x"):
                res.add(int(line, 16) & 0x0fffffff)
    return res

def main() -> None:
    hot_c = (ROOT / "build-cellsdk-mmpork-hot/mmpork_hot_blocks.c").read_text()
    existing_hot = {int(m, 16) * 2 + 0x0c000000 for m in re.findall(r"g_ram_blocks\[0x([0-9a-fA-F]+)u\]", hot_c)}
    gen_pcs = set()
    for cf in (ROOT / "standalone/gen_mmpork").glob("sh3_code_*.c"):
        for m in re.findall(r"\{\s*0x([0-9a-fA-F]+),\s*block_", cf.read_text()):
            gen_pcs.add(int(m, 16) & 0x0fffffff)
    already_covered = existing_hot | gen_pcs

    all_missed = set()
    for fname in ("ab2_mmpork_sh3_miss_pcs.txt", "ab3_mmpork_sh3_miss_pcs.txt",
                  "ab4_mmpork_sh3_miss_pcs.txt", "ab5_mmpork_sh3_miss_pcs.txt", "new_mmpork_sh3_miss_pcs.txt"):
        all_missed |= load_pcs(fname)

    seeds = sorted(pc for pc in (all_missed - already_covered) if 0x0c000000 <= pc < 0x0c100000)
    print(f"Seeds (uncovered miss PCs): {len(seeds)}")

    lifter = Sh3Lifter(
        str(ROOT / "roms/mmpork/mmpork_program.bin"),
        str(ROOT / "roms/mmpork/mmpork_ram_init.bin"),
        "/tmp",
    )

    # Trace full basic blocks starting from each seed, stopping at already-covered PCs
    # or branch targets outside [0x0c000000, 0x0c100000)
    nodes = {}
    queue = deque(seeds)
    max_nodes = 4000
    while queue and len(nodes) < max_nodes:
        pc = queue.popleft()
        if pc in nodes or pc in already_covered:
            continue
        if not (0x0c000000 <= pc < 0x0c100000) or (pc & 1):
            continue
        n = node(lifter, pc, allow_div1=False, idle_words=IDLE_WORDS)
        if n is None:
            continue
        ins, item, delay = n
        nodes[pc] = n
        if item is not None:
            nxt = pc + 2
            if nxt not in nodes and nxt not in already_covered:
                queue.append(nxt)
        else:
            name_ins = ins.mnemonic.split()[0]
            if name_ins in ("bt", "bf", "bt/s", "bf/s"):
                fall = pc + (4 if delay else 2)
                tgt = ins.branch_target & 0x0fffffff
                if fall not in nodes and fall not in already_covered:
                    queue.append(fall)
                if tgt not in nodes and tgt not in already_covered and abs(tgt - pc) <= 0x2000:
                    queue.append(tgt)
            elif name_ins in ("bra", "bsr"):
                tgt = ins.branch_target & 0x0fffffff
                if tgt not in nodes and tgt not in already_covered and abs(tgt - pc) <= 0x2000:
                    queue.append(tgt)
                if name_ins == "bsr":
                    fall = pc + 4
                    if fall not in nodes and fall not in already_covered:
                        queue.append(fall)
            elif name_ins in ("jsr", "bsrf"):
                fall = pc + 4
                if fall not in nodes and fall not in already_covered:
                    queue.append(fall)

    covered_seeds = sum(1 for s in seeds if s in nodes)
    print(f"Covered seeds: {covered_seeds}/{len(seeds)}, total traced nodes: {len(nodes)}")
    assert covered_seeds == len(seeds), f"Missed {len(seeds) - covered_seeds} seeds!"

    ordered = sorted(nodes)
    group_size = 128
    groups = [ordered[i:i + group_size] for i in range(0, len(ordered), group_size)]
    print(f"Emitting {len(groups)} superblock functions -> {OUT_C}")

    out = []
    out.append('#include "sh3_types.h"\n\n')
    out.append('#ifdef __cplusplus\nextern "C" {\n#endif\n\n')
    out.append('static inline uint16_t mmpork_hot_ext_op(uint32_t pc) {\n')
    out.append('    return *(const uint16_t *)(g_main_ram + ((pc - 0x0c000000u) & 0x007fffffu));\n')
    out.append('}\n\n')

    reg_lines = []
    for grp in groups:
        inside = set(grp)
        fname = f"mmpork_hot_ext_{grp[0]:08x}"
        out.append(f"static void {fname}(Sh3VM *vm) {{\n")
        out.append("    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];\n")
        out.append("    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;\n")
        out.append("    int32_t cycles=vm->cycles;\n")
        out.append("    uint32_t pc=vm->pc, yielded=0;\n")
        out.append("    switch (pc) {\n")
        for pc in grp:
            out.append(f"    case 0x{pc:08x}u: goto blk_{pc:08x};\n")
            idx = (pc - 0x0c000000) >> 1
            reg_lines.append(f"    if (!g_ram_blocks[0x{idx:x}u]) g_ram_blocks[0x{idx:x}u] = {fname};\n")
        out.append("    default: goto done;\n    }\n")

        def jump(target_pc: int) -> str:
            if target_pc in inside:
                return f"goto blk_{target_pc:08x};"
            return f"pc=0x{target_pc:08x}u; goto done;"

        for pc in grp:
            ins, item, delay = nodes[pc]
            name_ins = ins.mnemonic.split()[0]
            out.append(f"blk_{pc:08x}: {{\n")
            out.append(f"    pc=0x{pc:08x}u;\n")
            cost = ins.cycles + (delay[0].cycles if delay else 0)
            if name_ins == "jmp":
                cost = 1 + delay[0].cycles
            elif name_ins in ("bt", "bf"):
                cost = 3
            elif name_ins in ("bt/s", "bf/s"):
                cost = 2 + delay[0].cycles
            out.append(f"    if (cycles < {cost}) goto yield;\n")
            out.append(f"    if (mmpork_hot_ext_op(0x{pc:08x}u) != 0x{ins.op:04x}u) goto yield;\n")
            if delay:
                out.append(f"    if (mmpork_hot_ext_op(0x{pc+2:08x}u) != 0x{delay[0].op:04x}u) goto yield;\n")

            guards = (item[2] if item else []) + (delay[2] if delay else [])
            for g in guards:
                if g.startswith("battle_ram(") or g.startswith("battle_writable("):
                    continue
                g_clean = g.replace("battle_opcode(", "mmpork_hot_ext_op(")
                out.append(f"    if (!({g_clean})) goto yield;\n")

            if item is not None:
                out.append(f"    {item[1]}\n")
                out.append(f"    cycles -= {cost};\n")
                out.append(f"    {jump(pc + 2)}\n")
            else:
                if name_ins in ("bt", "bf", "bt/s", "bf/s"):
                    cond = "t" if name_ins.startswith("bt") else "!t"
                    out.append(f"    const int taken = ({cond}) != 0;\n")
                if ins.is_indirect:
                    if name_ins == "rts":
                        target_expr = "pr"
                    elif name_ins in ("jmp", "jsr"):
                        target_expr = f"r{(ins.op >> 8) & 15}"
                    else:
                        target_expr = f"r{(ins.op >> 8) & 15} + 0x{pc + 4:08x}u"
                    out.append(f"    const uint32_t target = {target_expr};\n")
                if ins.is_call:
                    out.append(f"    pr = 0x{pc + 4:08x}u;\n")
                if delay:
                    out.append(f"    {delay[1]}\n")
                if name_ins in ("bt", "bf", "bt/s", "bf/s"):
                    base = 1 + (delay[0].cycles if delay else 0)
                    extra = 1 if delay else 2
                    out.append(f"    cycles -= {base} + (taken ? {extra} : 0);\n")
                    tgt = ins.branch_target & 0x0fffffff
                    out.append(f"    if (taken) {{ {jump(tgt)} }}\n")
                    out.append(f"    {jump(pc + (4 if delay else 2))}\n")
                else:
                    out.append(f"    cycles -= {cost};\n")
                    if ins.is_indirect:
                        out.append("    pc = target; goto done;\n")
                    else:
                        tgt = ins.branch_target & 0x0fffffff
                        out.append(f"    {jump(tgt)}\n")
            out.append("}\n")

        out.append("yield: yielded = 1;\n")
        out.append("done:\n")
        out.append("    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;\n")
        out.append("    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;\n")
        out.append("    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;\n")
        out.append("}\n\n")

    out.append("void sh3_register_mmpork_hot_blocks_ext(void) {\n")
    out.extend(reg_lines)
    out.append("}\n")
    out.append("#ifdef __cplusplus\n}\n#endif\n")

    OUT_C.write_text("".join(out))
    print(f"Wrote {OUT_C} ({OUT_C.stat().st_size} bytes, {len(reg_lines)} registrations)")

if __name__ == "__main__":
    main()
