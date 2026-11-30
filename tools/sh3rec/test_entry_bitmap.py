#!/usr/bin/env python3
"""Compare the rejected bitmap candidate to the real dispatcher.

Exhaust all work-RAM bytes (including odd addresses) under three aliases and
ROM bytes; check disabled ranges and random addresses across the physical map.
"""
import pathlib
import re
import subprocess
import tempfile
from build_entry_bitmap import emit
from test_static_timer_handoff import ROOT

table = (ROOT/'build-cellsdk-sh3rec-precisecopy-20261114/sh3_dispatch_table.c').read_text()
header, entries, size = emit(table)
names = sorted(set(re.findall(r'void (block_[0-9a-f]+)\(', table)))
code = '''#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
typedef uint32_t UINT32;
#define AM 0x1fffffffu
#define __PS3__ 1
#define SH3_STATIC_ENTRY_BITMAP 1
static unsigned disabled_lo,disabled_hi;
static int sh3_static_block_disabled(uint32_t pc) {
 pc &= AM; return disabled_hi && pc>=disabled_lo && pc<disabled_hi;
}
'''
code += table
code += '\n'.join('extern "C" void %s(sh3_context_t*) {}'%name for name in names)+'\n'
code += header + '''
static bool sh3_static_resume_at(UINT32 pc) {
 if(sh3_static_block_disabled(pc))return false;
 const uint32_t offset=(pc & AM)-0x0c000000u;
 if(offset<0x01000000u)return sh3_static_ram_entry(offset);
 return sh3_find_block(pc)!=NULL;
}
'''
code += r'''
static unsigned long cases;
static int check(uint32_t pc) {
 bool want=!sh3_static_block_disabled(pc) && sh3_find_block(pc)!=NULL;
 ++cases;
 if(sh3_static_resume_at(pc)!=want) {
  fprintf(stderr,"FAIL pc=%08x disabled=%08x..%08x\n",pc,disabled_lo,disabled_hi);
  return 1;
 }
 return 0;
}
int main() {
 for(uint32_t p=0x0c000000;p<0x0d000000;p++)
  if(check(p)||check(p|0x80000000u)||check(p|0xa0000000u))return 1;
 for(uint32_t p=0;p<0x400000;p++)if(check(p))return 2;
 uint32_t rng=123;
 for(unsigned i=0;i<1000000;i++) {
  rng=rng*1664525u+1013904223u;
  if(check(rng))return 3;
 }
 disabled_lo=0x0c1d7000;disabled_hi=0x0c1e4000;
 for(uint32_t p=disabled_lo-4096;p<disabled_hi+4096;p++)
  if(check(p)||check(p|0xa0000000u))return 4;
 disabled_lo=0;disabled_hi=0xffffffffu;
 for(uint32_t p=0x0c000000;p<0x0d000000;p+=2)if(check(p))return 5;
 printf("PASS %lu exact-membership comparisons vs linked dispatcher\n",cases);
}
'''
with tempfile.TemporaryDirectory(prefix='sh3-entry-bitmap-') as temp:
    directory = pathlib.Path(temp)
    (directory/'sh3_context.h').write_text('''#include <stdint.h>
struct sh3_context_t {};
typedef void (*sh3_block_fn)(sh3_context_t*);
''')
    exe = str(directory/'test')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+temp,'-x','c++','-','-o',exe],
                   input=code,text=True,check=True)
    subprocess.run([exe],check=True,timeout=60)
print('Metadata bytes:', size)
