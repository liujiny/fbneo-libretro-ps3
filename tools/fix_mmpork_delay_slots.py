#!/usr/bin/env python3
"""
fix_mmpork_delay_slots.py - Fix asymmetric conditional branch delay slots across all MMPork static basic blocks.

In SH-3 architecture, delayed conditional branches (bt/s and bf/s) execute the delay slot
unconditionally, regardless of whether the branch is taken or falls through.
The original lifter for mmpork erroneously enclosed the delay slot inside the 'if (t)' or 'if (!t)'
block, skipping the delay slot on fallthrough and corrupting register/memory state.
"""

import glob
import re
import os

pattern = re.compile(
    r'    if \((!?t)\) \{\n        /\* Delay slot: ([^\n]+) \*/\n(.*?)\n        vm->pc = (0x[0-9a-f]+);\n    \} else \{\n        vm->pc = (0x[0-9a-f]+);\n    \}',
    re.DOTALL
)

def repl(m):
    cond = m.group(1)
    slot_desc = m.group(2)
    slot_code = m.group(3)
    target = m.group(4)
    fall = m.group(5)
    return (
        f'    {{\n'
        f'        uint32_t cond_taken = ({cond});\n'
        f'        /* Delay slot: {slot_desc} */\n'
        f'{slot_code}\n'
        f'        if (cond_taken) {{\n'
        f'            vm->pc = {target};\n'
        f'        }} else {{\n'
        f'            vm->pc = {fall};\n'
        f'        }}\n'
        f'    }}'
    )

def main():
    total = 0
    files = sorted(glob.glob('standalone/gen_mmpork/sh3_code_*.c'))
    for fpath in files:
        with open(fpath, 'r') as f:
            content = f.read()
        new_content, n = pattern.subn(repl, content)
        if n > 0:
            with open(fpath, 'w') as f:
                f.write(new_content)
            print(f'Fixed {n:4d} delay slots in {fpath}')
            total += n
        else:
            print(f'No delay slots to fix in {fpath}')
    print(f'Total fixed: {total}')

if __name__ == '__main__':
    main()
