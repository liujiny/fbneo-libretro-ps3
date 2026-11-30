#!/usr/bin/env python3
"""Run real guarded-RAM accessor bytes and invalidation checks on PowerPC."""
import argparse,os,pathlib,subprocess,tempfile
from battle_superblocks import emit
ROOT=pathlib.Path(__file__).resolve().parents[2]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--toolchain-root',type=pathlib.Path,required=True)
ap.add_argument('--folded-ram-guard',action='store_true')
args=ap.parse_args()
code=r'''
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
static uint32_t seed=19;
static uint32_t rnd(){seed=seed*1664525u+1013904223u;return seed;}
int main(){
 g_main_ram=(uint8_t*)malloc(0x1000000);if(!g_main_ram)return 2;
 for(unsigned i=0;i<0x1000000;i++)g_main_ram[i]=(uint8_t)(i^(i>>11));
 const uint32_t bases[]={0x0c000000,0x8c000000,0xac000000};
 unsigned cases=0;
 for(unsigned b=0;b<3;b++)for(unsigned k=0;k<100000;k++){
  unsigned p=(k<8 ? (k&1 ? 0x1000000-4 : 0)+(k>>1) : rnd()&0xfffffc);
  uint32_t a=bases[b]+p,v=rnd();
  if(battle_read8(g_main_ram,a)!=sh3_read8(0,a))abort();
  sh3_write8(0,a,(uint8_t)v);uint8_t x=g_main_ram[p];uint64_t e=sh3_battle_code_epoch;
  g_main_ram[p]=(uint8_t)~x;
  battle_write8(g_main_ram,a,(uint8_t)v);if(g_main_ram[p]!=x || sh3_battle_code_epoch-e!=(p<4096))abort();
  a&=~1u;p&=~1u;
  if(battle_read16(g_main_ram,a)!=sh3_read16(0,a) || battle_read16(g_main_ram,a)!=sh3_read16_pc(0,a))abort();
  sh3_write16(0,a,(uint16_t)v);uint16_t y=*(uint16_t*)(g_main_ram+p);e=sh3_battle_code_epoch;
  *(uint16_t*)(g_main_ram+p)=(uint16_t)~y;
  battle_write16(g_main_ram,a,(uint16_t)v);if(*(uint16_t*)(g_main_ram+p)!=y || sh3_battle_code_epoch-e!=(p<4096))abort();
  a&=~3u;p&=~3u;
  if(battle_read32(g_main_ram,a)!=sh3_read32(0,a) || battle_read32(g_main_ram,a)!=sh3_read32_pc(0,a))abort();
  sh3_write32(0,a,v);uint32_t z=*(uint32_t*)(g_main_ram+p);e=sh3_battle_code_epoch;
  *(uint32_t*)(g_main_ram+p)=~z;
  battle_write32(g_main_ram,a,v);if(*(uint32_t*)(g_main_ram+p)!=z || sh3_battle_code_epoch-e!=(p<4096))abort();
  /* Mixed-width SH3 stores must not be reordered or treated as disjoint by
   * strict-alias analysis after removing the generic MMIO call branches. */
  uint16_t half=(uint16_t)(v^0x5a5au);
  battle_write16(g_main_ram,a,half);
  if(battle_read32(g_main_ram,a)!=((uint32_t)half<<16 | (v&65535u)))abort();
  battle_write8(g_main_ram,a+3,0xa5);
  if(battle_read16(g_main_ram,a+2)!=((v&0xff00u)|0xa5u))abort();
  cases+=3;
 }
 /* Assert actual big-endian bytes, independently of the generic accessor. */
 battle_write32(g_main_ram,0xac000000,0x12345678);
 if(g_main_ram[0]!=0x12 || g_main_ram[1]!=0x34 || g_main_ram[2]!=0x56 || g_main_ram[3]!=0x78)abort();
 for(unsigned alias=0;alias<3;alias++){
  battle_write32(g_main_ram,0x0c000000,0x21020009); /* MOV.L R0,@R1; NOP */
  battle_write32(g_main_ram,0x0c000004,0xe2010009); /* MOV #1,R2; NOP */
  sh3_context_t c={0};c.pc=0x0c000000;c.cycles=10;c.r[0]=0xe2050009;c.r[1]=bases[alias]+4;c.r[2]=0xdeadbeef;
  sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000004 || c.cycles!=8 || c.r[2]!=0xdeadbeef || c.exit_code!=1)abort();
 }
 const uint32_t invalid[]={0x0bffffff,0x0d000000,0xcc000004,0xec000004,0x18000010,0x0c000005,
     0x2c000004,0x4c000004,0x6c000004,0x8d000000,0xad000000,0x8c000005,0xac000005};
 for(unsigned i=0;i<sizeof(invalid)/sizeof(*invalid);i++){
  sh3_context_t c={0};c.pc=0x0c000000;c.cycles=10;c.r[0]=0;c.r[1]=invalid[i];
  sh3_find_battle(c.pc)(&c);
  if(c.pc!=0x0c000000 || c.cycles!=10 || c.r[1]!=invalid[i] || c.exit_code!=1)abort();
 }
 printf("PASS %u PowerPC RAM read/write width/alias/boundary/invalidation cases; big-endian bytes verified\n",cases);
 puts("PASS actual generated region: self-modifying word store exits before changed opcode; invalid/MMIO/unaligned addresses yield before access");
 free(g_main_ram);
}
'''
class FixtureImage:
    def get_opcode(self,pc):
        return {0x0c000000:0x2102,0x0c000002:0x0009,0x0c000004:0xe201}.get(pc,9)
region,table,_=emit(FixtureImage(),[0x0c000000,0x0c000002,0x0c000004],128,
                    ram_alias=True,direct_ram=True)
code=code.replace('static uint32_t seed=19;',region+table+'\nstatic uint32_t seed=19;')
if args.folded_ram_guard:
    code='#define SH3_BATTLE_FOLDED_RAM_GUARD 1\n'+code
tr=args.toolchain_root.resolve();bd=tr/'usr/bin'
env=dict(os.environ,LD_LIBRARY_PATH=str(tr/'usr/lib/x86_64-linux-gnu'))
with tempfile.TemporaryDirectory(prefix='battle-ram-') as tmp:
    src=pathlib.Path(tmp)/'test.cpp';src.write_text(code);exe=pathlib.Path(tmp)/'test'
    subprocess.run([str(next(bd.glob('powerpc-linux-gnu-g++*'))),'--sysroot='+str(tr),'-B'+str(bd)+'/',
        '-static','-O3','-std=gnu++98','-DSH3_BATTLE_CODE_TRACK=1','-I'+str(ROOT/'tools/sh3rec'),
        str(src),'-o',str(exe)],env=env,check=True)
    subprocess.run([str(bd/'qemu-ppc'),'-cpu','7400',str(exe)],env=env,check=True)
