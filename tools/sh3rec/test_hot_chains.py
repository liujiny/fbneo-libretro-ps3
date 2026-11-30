#!/usr/bin/env python3
"""Run actual generated blocks/chains, checking each budget and memory event."""
import pathlib
import subprocess
import tempfile
from build_hot_chains import ROOT, CHAINS, body, emit

source = (ROOT/'standalone/gen_hot/sh3_code_0.c').read_text()
code = r'''
#include "sh3_context.h"
#include <stdio.h>
#undef READ_L
#undef READ_L_PC
#undef WRITE_L
static uint32_t mem[256];
static uint64_t events;
static void observe(sh3_context_t *c, uint32_t addr) {
    events=(events^addr)*1099511628211ULL;
    const unsigned char *p=(const unsigned char*)c;
    for(unsigned i=0;i<sizeof(*c);i++) events=(events^p[i])*1099511628211ULL;
}
static uint32_t rd(sh3_context_t*c,uint32_t a){observe(c,a);return mem[(a>>2)&255];}
static void wr(sh3_context_t*c,uint32_t a,uint32_t v){observe(c,a);mem[(a>>2)&255]=v;}
#define READ_L(a) rd(ctx,a)
#define READ_L_PC(a) rd(ctx,a)
#define WRITE_L(a,v) wr(ctx,a,v)
extern "C" { int sh3_static_chain_enabled=1; }
'''
for chain in CHAINS:
    for pc in chain:
        code += 'void block_%08x(sh3_context_t *ctx) {' % pc + body(source, pc) + '}\n'
code += emit(source)
code += 'static void (*originals[4][13])(sh3_context_t*)={\n'
for chain in CHAINS:
    code += '{'+','.join('block_%08x' % p for p in chain)+'},\n'
code += '};\nstatic unsigned lengths[]={13,4,3,2};\n'
code += 'static void (*chains[])(sh3_context_t*)={' + ','.join('chain_%08x' % c[0] for c in CHAINS) + '};\n'
code += 'static uint32_t starts[]={' + ','.join(hex(c[0]) for c in CHAINS) + '};\n'
code += r'''
static uint32_t seed=123456789;
static uint32_t rnd(){seed=seed*1664525u+1013904223u;return seed;}
int main(){
 unsigned tests=0;
 for(unsigned c=0;c<4;c++)for(int disabled=0;disabled<2;disabled++)
 for(int budget=-1;budget<=40;budget++)for(unsigned trial=0;trial<200;trial++) {
    sh3_context_t initial,a,b; unsigned char *raw=(unsigned char*)&initial;
    for(unsigned i=0;i<sizeof(initial);i++)raw[i]=(unsigned char)rnd();
    initial.pc=starts[c];initial.cycles=budget;initial.exit_code=0;
    uint32_t saved[256], expected[256];for(unsigned i=0;i<256;i++)saved[i]=rnd();
    a=initial;memcpy(mem,saved,sizeof(mem));events=0;
    for(unsigned i=0;i<lengths[c];i++) {
       a.exit_code=0;originals[c][i](&a);
       if(a.cycles<=0||disabled)break;
    }
    memcpy(expected,mem,sizeof(mem));uint64_t expected_events=events;
    b=initial;memcpy(mem,saved,sizeof(mem));events=0;
    sh3_static_chain_enabled=!disabled;chains[c](&b);
    if(memcmp(&a,&b,sizeof(a))||memcmp(mem,expected,sizeof(mem))||events!=expected_events) {
        fprintf(stderr,"FAIL chain=%u disabled=%d budget=%d trial=%u\n",c,disabled,budget,trial);return 1;
    }
    ++tests;
 }
 printf("PASS %u actual-C chain cases: all registers, exact budgets, RAM, memory-observed context, disable control\n",tests);
}
'''
with tempfile.TemporaryDirectory(prefix='sh3-chains-') as tmp:
    exe = str(pathlib.Path(tmp)/'check')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+str(ROOT/'tools/sh3rec'),
                    '-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True,timeout=60)
