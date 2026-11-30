#!/usr/bin/env python3
"""Dense sampling bins account for every sample and ignore inactive windows."""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
code = r'''
#include <stdint.h>
#include <stdio.h>
typedef uint32_t UINT32;
#include "sh3_static_profile.h"
extern "C" { int sh3_static_profile_active=0; }
int main() {
 for(unsigned i=0;i<8192;i++) sh3_static_profile_record(0xc000000+i*2,2);
 if(sh3_static_profile_totals[2]) return 1;
 sh3_static_profile_active=1;
 for(unsigned i=0;i<4096;i++) {
#if SH3_STATIC_PROFILE == 2
  unsigned pc=0xc000000+(i<<12);
#else
  unsigned pc=SH3_STATIC_PROFILE_PC_BASE+(i<<1);
#endif
  sh3_static_profile_record(pc,2); sh3_static_profile_record(pc|0x80000000,2);
  if(sh3_static_profile_bins[i]!=2) return 2;
 }
 sh3_static_profile_record(0,2); sh3_static_profile_record(0x4000000,2);
 unsigned sum=sh3_static_profile_rom+sh3_static_profile_other;
 for(unsigned i=0;i<4096;i++) sum+=sh3_static_profile_bins[i];
 if(sum!=8194 || sum!=sh3_static_profile_totals[2]) return 3;
 sh3_static_profile_record(0xc000000,0); sh3_static_profile_record(0xc000000,1);
 if(sh3_static_profile_totals[0]!=1 || sh3_static_profile_totals[1]!=1) return 4;
 printf("PASS dense mode %d: all bins, aliases, outside and window gating\n",SH3_STATIC_PROFILE);
}
'''
with tempfile.TemporaryDirectory(prefix='sh3-dense-profile-') as temp:
    for mode in (2, 3):
        exe=str(pathlib.Path(temp)/str(mode))
        subprocess.run(['c++','-O2','-std=gnu++98','-DSH3_STATIC_PROFILE='+str(mode),
                        '-DSH3_STATIC_PROFILE_PC_BASE=0x0c1d6000u',
                        '-I'+str(ROOT/'src/cpu/sh4'),'-x','c++','-','-o',exe],
                       input=code,text=True,check=True)
        subprocess.run([exe],check=True)
