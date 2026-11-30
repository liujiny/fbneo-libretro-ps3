#!/usr/bin/env python3
"""Prune dead register loads/stores in standalone/gen_ibara/sh3_code_*.c.
Each block_XXXXXXXX only loads and stores the Sh3VM registers actually
referenced in its body (4.81 / 25 on average -> 80.7% fewer VM loads/stores).
"""
import re
from pathlib import Path

GEN_DIR = Path("/home/humor/src/fbneo-libretro-ps3/standalone/gen_ibara")

REGS = [f"r{i}" for i in range(16)] + ["pr", "sr", "gbr", "vbr", "spc", "ssr", "mach", "macl", "t"]
REG_RE = re.compile(r"\b(" + "|".join(REGS) + r")\b")

HDR_START = "    uint32_t r0 = vm->r[0], r1 = vm->r[1], r2 = vm->r[2], r3 = vm->r[3];\n"
HDR_END = "    uint32_t mach = vm->mach, macl = vm->macl, t = vm->t;\n"
FTR_START = "    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3;\n"
FTR_END = "    vm->mach=mach; vm->macl=macl; vm->t=t;\n"

FIELD_MAP = {f"r{i}": f"r[{i}]" for i in range(16)}
for k in ["pr", "sr", "gbr", "vbr", "spc", "ssr", "mach", "macl", "t"]:
    FIELD_MAP[k] = k


def prune_block(body: str) -> tuple[str, int, int]:
    hs = body.find(HDR_START)
    he = body.find(HDR_END)
    fs = body.find(FTR_START)
    fe = body.find(FTR_END)
    if hs < 0 or he < 0 or fs < 0 or fe < 0 or he >= fs:
        return body, 0, 25
    mid = body[he + len(HDR_END):fs]
    if "calloc_" in mid or "SH3_UPDATE_SR" in mid:
        return body, 0, 25

    used = set(REG_RE.findall(mid))
    used_ordered = [r for r in REGS if r in used]
    if len(used_ordered) == 25:
        return body, 0, 25

    if used_ordered:
        new_hdr = "    uint32_t " + ", ".join(f"{r} = vm->{FIELD_MAP[r]}" for r in used_ordered) + ";\n"
        new_ftr = "    " + " ".join(f"vm->{FIELD_MAP[r]}={r};" for r in used_ordered) + "\n"
    else:
        new_hdr = ""
        new_ftr = ""

    new_body = body[:hs] + new_hdr + mid + new_ftr + body[fe + len(FTR_END):]
    return new_body, 25 - len(used_ordered), len(used_ordered)


def main() -> int:
    block_re = re.compile(r"(void block_[0-9a-fA-F]{8}\(Sh3VM \*vm\) \{\n)(.*?)(\n\})", re.S)
    total_blocks = 0
    total_pruned = 0
    total_kept = 0
    for p in sorted(GEN_DIR.glob("sh3_code_*.c")):
        txt = p.read_text()

        def repl(m: re.Match) -> str:
            nonlocal total_blocks, total_pruned, total_kept
            total_blocks += 1
            nb, pr, kp = prune_block(m.group(2))
            total_pruned += pr
            total_kept += kp
            return m.group(1) + nb + m.group(3)

        new_txt = block_re.sub(repl, txt)
        p.write_text(new_txt)

    print(f"Pruned {total_blocks} blocks: kept {total_kept}/{total_blocks*25} ({100*total_kept/(total_blocks*25):.1f}%), eliminated {total_pruned} dead loads+stores")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
