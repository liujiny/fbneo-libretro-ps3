#!/usr/bin/env python3
"""All DIV1 register pairs, Q/M/T combinations and carry/sign boundaries."""
import pathlib,subprocess,tempfile
from sh3_opcodes import decode_insn
from test_static_timer_handoff import ROOT,source,function

fixture=(ROOT/'tools/sh3rec/test_battle_instructions.py').read_text().split("code=r'''",1)[1].split("'''",1)[0]
code=fixture+function(source,'void DIV1(')
code+='static void lifted(unsigned op,sh3_context_t *ctx){\n'
code+='uint32_t '+','.join('r%d=ctx->r[%d]'%(i,i) for i in range(16))+';\n'
code+='uint32_t sr=ctx->sr,t=ctx->t;switch(op){\n'
for n in range(16):
    for m in range(16):
        op=0x3004|(n<<8)|(m<<4)
        code+='case 0x%04x:%s break;\n'%(op,decode_insn(0x0c100000,op).c_code)
code+='}\n'+''.join('ctx->r[%d]=r%d;\n'%(i,i) for i in range(16))
code+='ctx->sr=(sr&~1u)|(t&1);}\n'
code+=r'''
static unsigned seed=123;
static unsigned rnd(){seed=seed*1664525u+1013904223u;return seed;}
int main(){unsigned tests=0;
const unsigned edges[]={0,1,0x7fffffff,0x80000000,0xffffffff,0xfffffffe,0x40000000,0xc0000000};
for(unsigned n=0;n<16;++n)for(unsigned m=0;m<16;++m)
for(unsigned bits=0;bits<8;++bits)for(unsigned k=0;k<1024;++k){
 sh3_context_t c={0};for(int i=0;i<16;++i)c.r[i]=rnd();
 if(k<64){c.r[n]=edges[k&7];c.r[m]=edges[k>>3];}
 c.sr=(rnd()&~0x301u)|((bits&3)<<8)|(bits>>2);c.t=c.sr&1;
 memcpy(m_r,c.r,sizeof(m_r));m_sr=c.sr;
 unsigned op=0x3004|(n<<8)|(m<<4);DIV1(op);lifted(op,&c);
 if(c.sr!=m_sr || memcmp(c.r,m_r,sizeof(m_r))){printf("FAIL %04x %u %u\n",op,bits,k);return 1;}
 ++tests;
}printf("PASS %u DIV1 cases, including Rm==Rn and all Q/M/T combinations\n",tests);}
'''
with tempfile.TemporaryDirectory(prefix='sh3-div1-') as tmp:
    exe=str(pathlib.Path(tmp)/'test')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+str(ROOT/'tools/sh3rec'),'-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
