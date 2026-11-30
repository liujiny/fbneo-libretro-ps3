"""Add an optional budget fast path to generated, guarded SH-3 register steps."""

import argparse
import re
from pathlib import Path

LABEL = re.compile(r"^block_([0-9a-f]{8}): \{\n", re.M)
STEP = re.compile(
    r" pc=0x([0-9a-f]{8})u;\n"
    r" if\(cycles<(\d+)\) \{ BATTLE_EXIT\(3,pc,pc\); goto yield; \}\n"
    r"#if !SH3_BATTLE_PAGE_CACHE\n"
    r" if\(battle_opcode\(0x[0-9a-f]{8}u\)!=0x([0-9a-f]{4})u\)"
    r" \{ BATTLE_EXIT\(4,pc,pc\); goto yield; \}\n"
    r"#endif\n BATTLE_COUNT\(1\);\n"
    r"([^\n]+)\n cycles-=(\d+);\ngoto block_([0-9a-f]{8});\n\}\n",
)


def register_step(source, offset):
    match = STEP.match(source, offset)
    if not match:
        return None
    pc, cost, opcode, operation, charged, next_pc = match.groups()
    # Exclude special-register effects, function calls and any code that
    # changes a register other than r0..r15 or T.
    identifiers = set(re.findall(r"\b[A-Za-z_]\w*", operation))
    allowed = {f"r{i}" for i in range(16)} | {"t", "int32_t", "uint32_t", "int16_t", "uint16_t", "int8_t", "uint8_t"}
    # Hex literals and unsigned suffixes are not identifiers.
    if identifiers - allowed or cost != charged or int(next_pc, 16) != int(pc, 16) + 2:
        return None
    return pc, int(cost), opcode, operation, next_pc


def optimize(source):
    labels = list(LABEL.finditer(source))
    steps = [register_step(source, m.end()) for m in labels]
    inserts = []
    i = 0
    while i < len(steps):
        if steps[i] is None:
            i += 1
            continue
        run = [steps[i]]
        while len(run) < 8 and i + len(run) < len(steps):
            nxt = steps[i + len(run)]
            if nxt is None or nxt[0] != run[-1][-1]:
                break
            run.append(nxt)
        if len(run) < 4:
            i += 1
            continue
        # Each parsed step's goto stays inside this generated function.
        # Require the final target to be the next label to avoid crossing a
        # group boundary. The original labels remain valid resume points.
        end = i + len(run)
        if end == len(labels) or labels[end][1] != run[-1][-1]:
            i += 1
            continue
        checks = "".join(f" &&\n     battle_opcode(0x{pc}u)==0x{op}u" for pc, _, op, _, _ in run)
        total = sum(step[1] for step in run)
        ops = "".join(f"    {{ {step[3]} }}\n" for step in run)
        extra = (
            f" if (cycles >= {total}\n#if !SH3_BATTLE_PAGE_CACHE\n{checks}\n#endif\n ) {{\n"
            f"    BATTLE_COUNT({len(run)});\n{ops}    cycles -= {total};\n"
            f"    goto block_{run[-1][-1]};\n }}\n"
        )
        inserts.append((labels[i].end(), extra))
        i = end
    chunks = []
    previous = 0
    for offset, extra in inserts:
        chunks.extend((source[previous:offset], extra))
        previous = offset
    chunks.append(source[previous:])
    return "".join(chunks), len(inserts)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--group", action="append", help="Process only the named generated function")
    args = parser.parse_args()
    source = args.source.read_text()
    if args.group:
        count = 0
        for name in args.group:
            match = re.search(r"^void " + re.escape(name) + r"\(sh3_context_t \*ctx\) \{\n", source, re.M)
            if not match:
                parser.error(f"unknown generated function {name}")
            end = source.index("\n}\n", source.index("yield: yielded=1;", match.end())) + 3
            body, detected = optimize(source[match.start():end])
            source = source[:match.start()] + body + source[end:]
            count += detected
    else:
        source, count = optimize(source)
    args.output.write_text(source)
    print(f"Generated {count} register sequences")


if __name__ == "__main__":
    main()
