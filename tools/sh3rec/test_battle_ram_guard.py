#!/usr/bin/env python3
"""Compare the emitted folded RAM guard with its baseline for widths 1/2/4.

Default: all high bytes, alignment and window boundaries. --exhaustive checks
all 2^32 addresses, with and without P1/P2 aliases. This is a semantic test,
not a host performance benchmark.
"""
import argparse
import pathlib
import re
import subprocess
import tempfile
from battle_superblocks import emit

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--exhaustive', action='store_true')
args = ap.parse_args()
class Image:
    def get_opcode(self, pc):
        return 9

code = '#include <stdint.h>\n#include <stdio.h>\n'
for alias in (False, True):
    region, _, _ = emit(Image(), [0x0c000000], 128, ram_alias=alias)
    helper = re.search(r'static inline bool battle_ram\(.*?\n\}', region, re.S).group()
    for folded in (False, True):
        name = 'guard_%d_%d' % (alias, folded)
        code += '#define SH3_BATTLE_FOLDED_RAM_GUARD %d\n' % folded
        code += helper.replace('battle_ram(', name+'(')
        code += '\n#undef SH3_BATTLE_FOLDED_RAM_GUARD\n'
code += r'''
static bool check(uint32_t a,unsigned size) {
 return guard_0_0(a,size)==guard_0_1(a,size) &&
        guard_1_0(a,size)==guard_1_1(a,size);
}
int main() {
 unsigned long long count=0;
 for(unsigned size=1;size<=4;size*=2) {
'''
if args.exhaustive:
    code += r'''
  for(uint64_t x=0;x<0x100000000ULL;x++) {
   if(!check((uint32_t)x,size)) {printf("FAIL %08x width=%u\n",(uint32_t)x,size);return 1;}
   count+=2;
  }
'''
else:
    code += r'''
  const uint32_t offsets[]={0,1,2,3,4,5,6,7,0xfff,0x1000,0x2310,0x800000,
      0xfffff8,0xfffff9,0xfffffa,0xfffffb,0xfffffc,0xfffffd,0xfffffe,0xffffff};
  for(unsigned high=0;high<256;high++)for(unsigned i=0;i<sizeof(offsets)/sizeof(*offsets);i++) {
   uint32_t a=(high<<24)|offsets[i];
   if(!check(a,size)) {printf("FAIL %08x width=%u\n",a,size);return 1;}
   count+=2;
  }
'''
code += r'''
  printf("PASS width=%u, aliases on/off\n",size);fflush(stdout);
 }
 printf("PASS %llu emitted-guard comparisons\n",count);
}
'''
with tempfile.TemporaryDirectory(prefix='battle-ram-guard-') as tmp:
    src = pathlib.Path(tmp)/'guard.cpp'
    exe = pathlib.Path(tmp)/'guard'
    src.write_text(code)
    subprocess.run(['c++', '-O3', '-std=gnu++98', str(src), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
