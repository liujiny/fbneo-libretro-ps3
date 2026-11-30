#!/usr/bin/env python3
"""Generated delayed loops vs production DT/BFS/BTS at loop boundaries.

This checks complete iterations, not per-instruction interrupt scheduling.
"""
import io
import pathlib
import re
import struct
import subprocess
import tempfile
from sh3_lifter import Sh3Lifter

root = pathlib.Path(__file__).resolve().parents[2]
native = (root/'src/cpu/sh4/sh4.cpp').read_text()
def helper(name):
    start = native.index('static inline void '+name+'(')
    begin = native.index('{',start); end=begin+1; depth=1
    while depth:
        depth+=(native[end]=='{')-(native[end]=='}');end+=1
    return native[start:end]

with tempfile.TemporaryDirectory(prefix='sh3-loop-cycle-') as temp:
    code = '''#include "sh3_context.h"
#include <stdio.h>
typedef uint32_t UINT32; typedef uint16_t UINT16; typedef int32_t INT32;
#define T 1u
#define Rn ((opcode>>8)&15)
#define BUSY_LOOP_HACKS 0
static UINT32 m_r[16],m_sr,m_pc,m_delay,m_ea;
static int m_sh4_icount,sh3_total_cycles;
'''
    code += '\n'.join(helper(n) for n in ['DT','BFS','BTS'])
    for name,op in [('bf',0x8ffd),('bt',0x8dfd)]:
        rom=pathlib.Path(temp)/(name+'.bin')
        rom.write_bytes(struct.pack('>5H',0x4610,op,0x0009,0x000b,0x0009))
        lifter=Sh3Lifter(str(rom),out_dir=temp)
        lifter.add_entry_point(0);lifter.trace_all_blocks()
        out=io.StringIO();lifter.emit_c_block(out,lifter.blocks[0])
        code += out.getvalue().replace('block_00000000','loop_'+name)
    code += r'''
int main(){
unsigned cases=0;
for(int which=0;which<2;which++)for(unsigned count=0;count<50;count++)
for(int budget=1;budget<100;budget++) {
 sh3_context_t c;memset(&c,0,sizeof(c));c.r[6]=count;c.cycles=budget;
 memset(m_r,0,sizeof(m_r));m_r[6]=count;m_sr=0;m_pc=0;m_delay=0;
 m_sh4_icount=budget;sh3_total_cycles=0;
 do {
  m_pc=2;DT(0x4610);--m_sh4_icount;++sh3_total_cycles;
  m_pc=4;if(which)BTS(0x8dfd);else BFS(0x8ffd);
  --m_sh4_icount;++sh3_total_cycles;
  if(m_delay)m_delay=0;else m_pc=6; // complete the NOP delay instruction
  --m_sh4_icount;++sh3_total_cycles;
 }while(m_pc==0 && m_sh4_icount>0);
 if(which)loop_bt(&c);else loop_bf(&c);
 if(c.cycles!=m_sh4_icount||c.pc!=m_pc||c.r[6]!=m_r[6]||c.t!=(m_sr&T)) {
  fprintf(stderr,"FAIL type=%d count=%u budget=%d cycles=%d/%d\n",which,count,budget,c.cycles,m_sh4_icount);return 1;
 }
 ++cases;
}
printf("PASS %u generated delayed-loop cases vs production DT/BFS/BTS\n",cases);
}
'''
    exe=str(pathlib.Path(temp)/'check')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+str(root/'tools/sh3rec'),
                    '-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True,timeout=30)
