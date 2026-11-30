#!/usr/bin/env python3
"""Differentially check combat translations against actual native SH3 helpers."""
import pathlib,re,sys,tempfile,subprocess
from sh3_lifter import Sh3Lifter
from battle_superblocks import ordinary
from build_native_page import decoder_oracle
from test_static_timer_handoff import ROOT,source,function

lifter=Sh3Lifter(str(ROOT/'roms/ddpdfk/ddpdfk_program.bin'),str(ROOT/'roms/ddpdfk/ddpdfk_ram_init.bin'),'/tmp/sh3-battle-check')
rows=re.findall(r'^([0-9a-f]{8}) \d+ \d+$',pathlib.Path(sys.argv[1]).read_text(),re.M)
mapping,_,_=decoder_oracle()
items={}
for p in rows:
    pc=int(p,16); item=ordinary(lifter,pc)
    if item: items.setdefault(item[0].op,(pc,item))
helpers={mapping[op] for op in items}
code=r'''
#include "sh3_context.h"
#include <stdio.h>
typedef uint8_t UINT8; typedef uint16_t UINT16; typedef uint32_t UINT32; typedef uint64_t UINT64;
typedef int8_t INT8; typedef int16_t INT16; typedef int32_t INT32; typedef int64_t INT64;
#define T 1u
#define S 2u
#define Q 0x100u
#define M 0x200u
#define Rn ((opcode>>8)&15)
#define Rm ((opcode>>4)&15)
#define AM 0x1fffffffu
#define EAT(c) {m_sh4_icount-=(c);sh3_total_cycles+=(c);}
static UINT32 m_r[16],m_sr,m_gbr,m_vbr,m_pr,m_mach,m_macl,m_pc,m_ppc,m_ea;
static INT32 m_sh4_icount,sh3_total_cycles;
static unsigned char ram[65536],expected[65536],saved[65536];
static unsigned rd(unsigned a,unsigned s){unsigned v=0;for(unsigned i=0;i<s;i++)v=(v<<8)|ram[(a+i)&65535];return v;}
static void wr(unsigned a,unsigned v,unsigned s){for(unsigned i=0;i<s;i++)ram[(a+i)&65535]=(v>>(8*(s-1-i)))&255;}
#define RB(a) rd(a,1)
#define RW(a) rd(a,2)
#define RL(a) rd(a,4)
#define WB(a,v) wr(a,v,1)
#define WW(a,v) wr(a,v,2)
#define WL(a,v) wr(a,v,4)
#undef READ_B
#undef READ_W
#undef READ_L
#undef READ_W_PC
#undef READ_L_PC
#undef WRITE_B
#undef WRITE_W
#undef WRITE_L
#define READ_B(a) RB(a)
#define READ_W(a) RW(a)
#define READ_L(a) RL(a)
#define READ_W_PC(a) RW(a)
#define READ_L_PC(a) RL(a)
#define WRITE_B(a,v) WB(a,v)
#define WRITE_W(a,v) WW(a,v)
#define WRITE_L(a,v) WL(a,v)
'''
code+='\n'.join(function(source,'void '+h+'(') for h in sorted(helpers))
code+='static void native(unsigned op){switch(op){\n'
for op in items: code+='case 0x%04x:%s(op);break;\n'%(op,mapping[op])
code+='} EAT(1);}\nstatic void lifted(sh3_context_t *ctx,unsigned op){\n'
regs=['sr','gbr','vbr','pr','mach','macl','t']
code+='uint32_t '+','.join('r%d=ctx->r[%d]'%(i,i) for i in range(16))+';\n'
code+='uint32_t '+','.join('%s=ctx->%s'%(r,r) for r in regs)+';\nswitch(op){\n'
for op,(pc,item) in items.items():
    code+='case 0x%04x: {%s ctx->cycles-=%d;break;}\n'%(op,item[1],item[0].cycles)
code+='}\n'+''.join('ctx->r[%d]=r%d;\n'%(i,i) for i in range(16))
code+=''.join('ctx->%s=%s;\n'%(r,r) for r in regs)+'}\n'
code+='static unsigned ops[]={'+','.join(hex(o) for o in items)+'};\n'
code+='static unsigned pcs[]={'+','.join(hex(p) for p,_ in items.values())+'};\n'
code+=r'''
static unsigned seed=1234567;
static unsigned rnd(){seed=seed*1664525u+1013904223u;return seed;}
int main(){unsigned tests=0,failures=0; for(unsigned i=0;i<65536;i++)saved[i]=rnd()>>16;
for(unsigned k=0;k<sizeof(ops)/sizeof(*ops);k++)for(unsigned trial=0;trial<128;trial++){
 sh3_context_t a={0},b; for(int i=0;i<16;i++) a.r[i]=rnd();
 if(trial&1) for(int i=0;i<16;i++)a.r[i]=0x0c000000u+(rnd()&0xfffcu);
 a.sr=rnd();a.t=a.sr&1;a.pr=rnd();a.gbr=rnd();a.vbr=rnd();a.mach=rnd();a.macl=rnd();a.cycles=50;b=a;
 memcpy(m_r,a.r,sizeof(m_r));m_sr=a.sr;m_pr=a.pr;m_gbr=a.gbr;m_vbr=a.vbr;m_mach=a.mach;m_macl=a.macl;
 m_pc=pcs[k]+2;m_ppc=m_pc;m_sh4_icount=50;sh3_total_cycles=0;
 memcpy(ram,saved,sizeof(ram));native(ops[k]);memcpy(expected,ram,sizeof(ram));
 memcpy(a.r,m_r,sizeof(m_r));a.sr=m_sr;a.t=m_sr&1;a.pr=m_pr;a.gbr=m_gbr;a.vbr=m_vbr;a.mach=m_mach;a.macl=m_macl;a.cycles=m_sh4_icount;
 memcpy(ram,saved,sizeof(ram));lifted(&b,ops[k]);b.sr=(b.sr&~1u)|(b.t&1);
 if(memcmp(&a,&b,sizeof(a))||memcmp(ram,expected,sizeof(ram))){
 fprintf(stderr,"FAIL op=%04x pc=%08x trial=%u cycles=%d/%d sr=%08x/%08x\n",ops[k],pcs[k],trial,a.cycles,b.cycles,a.sr,b.sr);
 for(int i=0;i<16;i++)if(a.r[i]!=b.r[i])fprintf(stderr,"r%d %08x/%08x\n",i,a.r[i],b.r[i]);++failures;break;}
 ++tests;
}printf("checked %u production-helper instruction cases; failures=%u\n",tests,failures);return failures?1:0;}
'''
with tempfile.TemporaryDirectory(prefix='battle-instructions-') as tmp:
    exe=str(pathlib.Path(tmp)/'test')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+str(ROOT/'tools/sh3rec'),'-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
