#!/usr/bin/env python3
"""PowerPC differential for aligned code guards and real cached-region stores."""
import argparse, os, pathlib, subprocess, tempfile
from battle_superblocks import emit

ROOT=pathlib.Path(__file__).resolve().parents[2]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--toolchain-root',type=pathlib.Path,required=True)
args=ap.parse_args()
common=r'''
#include "sh3_battle_ram.h"
#include <stdio.h>
#include <stdlib.h>
extern "C" {
uint8_t *g_main_ram, *g_main_rom;
uint8_t sh3_mmio_read8(sh3_context_t*,uint32_t){abort();return 0;}
uint16_t sh3_mmio_read16(sh3_context_t*,uint32_t){abort();return 0;}
uint32_t sh3_mmio_read32(sh3_context_t*,uint32_t){abort();return 0;}
void sh3_mmio_write8(sh3_context_t*,uint32_t,uint8_t){abort();}
void sh3_mmio_write16(sh3_context_t*,uint32_t,uint16_t){abort();}
void sh3_mmio_write32(sh3_context_t*,uint32_t,uint32_t){abort();}
}
'''
bitmap=common+r'''
static uint8_t bits[256];
extern "C" {
extern const uint8_t sh3_battle_code_pages[4096]={0};
uint64_t sh3_battle_code_epoch=1;
extern const uint8_t *const sh3_battle_code_words[4096]={MAP};
}
int main(){
 unsigned count=0;
 const unsigned bases[]={0x0c000000,0x8c000000,0xac000000};
 const unsigned pages[]={0,1,4095};
 for(unsigned pattern=0;pattern<256;pattern++){
  for(unsigned i=0;i<256;i++)bits[i]=(uint8_t)pattern;
  for(unsigned alias=0;alias<3;alias++)for(unsigned page=0;page<3;page++)
  for(unsigned size=1;size<=4;size*=2)for(unsigned offset=0;offset<4096;offset+=size){
   unsigned address=bases[alias]+pages[page]*4096+offset;
   bool expected=true;
   if(pages[page])for(unsigned b=offset;b<offset+size;b++)
    if(pattern&(1u<<((b>>1)&7)))expected=false;
   if(battle_ram_code_writable(address,size)!=expected ||
       (!sh3_battle_code_address(address,size))!=expected)abort();
   ++count;
  }
 }
 printf("PASS %u aligned bitmap cases: all 256 bit patterns, 3 aliases, null/interior/last pages, widths 1/2/4\n",count);
}
'''
bitmap=bitmap.replace('MAP',','.join('bits' if i in (1,4095) else '0' for i in range(4096)))

class FixtureImage:
    def get_opcode(self,pc):
        return {0x0c000000:0x2102,0x0c000002:0x0009,0x0c000004:0xe201}.get(pc,9)
region,table,_=emit(FixtureImage(),[0x0c000000,0x0c000002,0x0c000004],128,
                    ram_alias=True,direct_ram=True)
execution=common+region+table+r'''
int main(){
 g_main_ram=(uint8_t*)calloc(1,0x1000000);if(!g_main_ram)return 2;
 const unsigned bases[]={0x0c000000,0x8c000000,0xac000000};
 for(unsigned alias=0;alias<3;alias++){
  battle_write32(g_main_ram,0x0c000000,0x21020009);
  battle_write32(g_main_ram,0x0c000004,0xe2010009);
  sh3_context_t c={0};c.pc=0x0c000000;c.cycles=10;c.r[0]=0xe2050009;
  c.r[1]=bases[alias]+4;c.r[2]=0xdeadbeef;
  sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000000 || c.cycles!=10 || c.r[2]!=0xdeadbeef || c.exit_code!=1)abort();
  if(battle_read32(g_main_ram,0x0c000004)!=0xe2010009)abort();
  /* Native fallback performs the protected write, then cached validation
   * must reject the changed instruction before consuming any cycles. */
  uint64_t epoch=sh3_battle_code_epoch;
  battle_write32(g_main_ram,c.r[1],c.r[0]);
  if(sh3_battle_code_epoch!=epoch+1)abort();
  c.pc=0x0c000004;c.exit_code=0;sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000004 || c.cycles!=10 || c.r[2]!=0xdeadbeef || c.exit_code!=1)abort();
  battle_write32(g_main_ram,0x0c000004,0xe2010009);
  c.pc=0x0c000000;c.r[1]=bases[alias]+0xffc;c.exit_code=0;
  epoch=sh3_battle_code_epoch;sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000006 || c.cycles!=7 || c.r[2]!=1 || c.exit_code)abort();
  if(battle_read32(g_main_ram,0x0c000ffc)!=c.r[0] || sh3_battle_code_epoch!=epoch)abort();
 }
 const unsigned bad[]={0x0bffffff,0x0d000000,0xcc000004,0xec000004,0x18000010,0x0c000005};
 for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++){
  sh3_context_t c={0};c.pc=0x0c000000;c.cycles=10;c.r[1]=bad[i];
  sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000000 || c.cycles!=10 || c.r[1]!=bad[i] || c.exit_code!=1)abort();
 }
 puts("PASS generated cached region: code store exits BEFORE write, fallback invalidates cache, same-page data stores proceed, invalid addresses exit BEFORE bitmap access");
 free(g_main_ram);
}
'''
tr=args.toolchain_root.resolve();bd=tr/'usr/bin'
env=dict(os.environ,LD_LIBRARY_PATH=str(tr/'usr/lib/x86_64-linux-gnu'))
with tempfile.TemporaryDirectory(prefix='battle-compact-') as tmp:
    for name,code in [('bitmap',bitmap),('region',execution)]:
        src=pathlib.Path(tmp)/(name+'.cpp');src.write_text(code);exe=pathlib.Path(tmp)/name
        subprocess.run([str(next(bd.glob('powerpc-linux-gnu-g++*'))),'--sysroot='+str(tr),'-B'+str(bd)+'/',
            '-static','-O3','-std=gnu++98','-DSH3_BATTLE_CODE_TRACK=1','-DSH3_BATTLE_PAGE_CACHE=1',
            '-DSH3_BATTLE_WORD_TRACK=1','-DSH3_BATTLE_COMPACT_CODE_GUARD=1',
            '-I'+str(ROOT/'tools/sh3rec'),str(src),'-o',str(exe)],env=env,check=True)
        subprocess.run([str(bd/'qemu-ppc'),'-cpu','7400',str(exe)],env=env,check=True)
