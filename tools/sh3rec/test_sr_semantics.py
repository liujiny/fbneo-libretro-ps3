#!/usr/bin/env python3
"""Execute generated C against the established core's SR/bank contract."""
import io
import pathlib
import subprocess
import tempfile

from sh3_lifter import BasicBlock, Sh3Lifter
from sh3_opcodes import decode_insn

root = pathlib.Path(__file__).resolve().parents[2]
lifter = Sh3Lifter.__new__(Sh3Lifter)
code = ['#include "sh3_context.h"', '#include <stdio.h>',
        '#undef READ_L', '#define READ_L(a) (0xffffffffu)']
checks = []
for form in (0x0e, 0x07):
    for n in (0, 7, 15):
        pc = 0x1000 + len(checks) * 16
        bb = BasicBlock(pc)
        bb.insns = [decode_insn(pc, 0x4000 | (n << 8) | form)]
        bb.fallthrough_pc = pc + 2
        bb.cycles = bb.insns[0].cycles
        out = io.StringIO()
        lifter.emit_c_block(out, bb)
        code.append(out.getvalue())
        checks.append(f'''
        memset(&c, 0, sizeof(c));
        for (int i=0;i<16;i++) c.r[i]=0x100+i;
        for (int i=0;i<8;i++) c.r_bank[i]=0x200+i;
        c.r[{n}]=0xffffffffu;
        block_{pc:08x}(&c);
        if(c.sr!=0x700083f3u || c.t!=1 || c.r[0]!={hex((0x200 if n<8 else 0x200) + (4 if form==7 and n==0 else 0))}u
           || c.r_bank[0]!={('0xffffffffu' if n==0 else '0x100u')}) {{
          fprintf(stderr,"FAIL SR form={form:02x} n={n} sr=%08x r0=%08x bank0=%08x\\n",c.sr,c.r[0],c.r_bank[0]); failures++;
        }}
        ''')
bb = BasicBlock(0x2000)
bb.branch_insn = decode_insn(0x2000, 0x002b)
bb.insns = [bb.branch_insn]
bb.delay_insn = decode_insn(0x2002, 0x6803)  # mov r0,r8
bb.cycles = 5
out = io.StringIO()
lifter.emit_c_block(out, bb)
code.append(out.getvalue())
checks.append('''
memset(&c,0,sizeof(c)); c.sr=0x70000000u; c.ssr=0x40000000u;
c.spc=0x1234; c.r[0]=0x111; c.r_bank[0]=0x222;
block_00002000(&c);
if(c.r[8]!=0x222 || c.r[0]!=0x222 || c.r_bank[0]!=0x111 || c.pc!=0x1234) {
 fprintf(stderr,"FAIL RTE delay bank r8=%08x\\n",c.r[8]); failures++;
}
''')
code.append('int main(void) { sh3_context_t c; int failures=0;'+''.join(checks)+
            'return failures ? 1 : 0; }')
with tempfile.TemporaryDirectory(prefix='sh3-sr-regression-') as temp:
    exe = str(pathlib.Path(temp)/'sr_test')
    subprocess.run(['cc','-O2','-std=c99','-I'+str(root/'tools/sh3rec'),
                    '-x','c','-','-o',exe],input='\n'.join(code),text=True,check=True)
    subprocess.run([exe],check=True)
print('PASS: compiled SR loads, bank exchange and RTE delay-slot state')
