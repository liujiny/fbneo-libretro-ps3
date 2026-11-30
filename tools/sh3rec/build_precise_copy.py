#!/usr/bin/env python3
"""Emit one bounded copy-loop candidate; leave canonical generated code intact.

Requires SH3_STATIC_PRECISE_COPY=1, SH3_STATIC_BUDGET_YIELD=1 and
SH3_STATIC_TIMER_SYNC=1 in sh4.cpp. No ROM/RAM bytes are copied to output.
"""
import io
import pathlib
import sys
from sh3_lifter import Sh3Lifter

ROOT = pathlib.Path(__file__).resolve().parents[2]


def main():
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    lifter = Sh3Lifter(str(ROOT/'roms/ddpdfk/ddpdfk_program.bin'),
                      str(ROOT/'roms/ddpdfk/ddpdfk_ram_init.bin'), str(out),
                      precise_loop_budget=True)
    lifter.add_entry_point(0x0c1d7958)
    lifter.trace_all_blocks()
    bb = lifter.blocks[0x0c1d7958]
    assert [lifter.get_opcode(0x0c1d7958+i*2) for i in range(5)] == [
        0x6054, 0x2400, 0x4610, 0x8ffb, 0x7401]
    block = io.StringIO()
    lifter.emit_c_block(block, bb)
    base = ROOT/'standalone/gen_hot'
    text = (base/'sh3_code_0.c').read_text()
    assert 'void block_0c1d7958(' not in text
    text += '\n#ifdef __cplusplus\nextern "C" {\n#endif\n'
    text += block.getvalue() + '\n#ifdef __cplusplus\n}\n#endif\n'
    (out/'sh3_code_0.c').write_text(text)
    table = (base/'sh3_dispatch_table.c').read_text()
    anchor = 'sh3_block_fn sh3_find_block(uint32_t pc) {'
    assert table.count(anchor) == 1
    table = table.replace(anchor, 'void block_0c1d7958(sh3_context_t *ctx);\n'+anchor)
    anchor = 'switch (pc & 0x1FFFFFFFu) {'
    assert table.count(anchor) == 1
    table = table.replace(anchor, anchor+'\n        case 0x0c1d7958u: return block_0c1d7958;')
    (out/'sh3_dispatch_table.c').write_text(table)
    print('Wrote bounded copy candidate:', out)


if __name__ == '__main__':
    main()
