#!/usr/bin/env python3
"""Compare the portable SPU scalar contract to unchanged production pixel code."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];dev=root/'src/burn/devices'
src=(dev/'epic12.cpp').read_text()
helpers=src[src.index('\tstatic inline void pen_to_clr'):src.index('// (1|s|d)')]
params=next(l for l in src.splitlines() if l.startswith('#define BLIT_PARAMS'))
code=r'''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t UINT8;typedef uint16_t UINT16;typedef uint32_t UINT32;typedef uint64_t UINT64;
struct rectangle{int min_x,max_x,min_y,max_y;};struct clr_t{UINT8 b,g,r,t;};union colour_t{clr_t trgb;UINT32 u32;};
static UINT8 epic12_device_colrtable[32][64],epic12_device_colrtable_rev[32][64],epic12_device_colrtable_add[32][32];
static UINT64 epic12_device_blit_delay;
static UINT16 vram[8192*16];
static UINT16 *epic12_get_read_row(UINT32 y){if(y>=16)abort();return vram+y*8192;}
static UINT16 *epic12_get_write_row(UINT32 y){return epic12_get_read_row(y);}
static UINT32 epic12_in16_to_argb(UINT16 v){return ((v&0x8000u)<<14)|((v&0x7c00u)<<9)|((v&0x03e0u)<<6)|((v&31u)<<3);}
static UINT16 epic12_argb_to_in16(UINT32 p){return ((p>>14)&0x8000)|((p>>9)&0x7c00)|((p>>6)&0x3e0)|((p>>3)&31);}
#define __PS3__ 1
'''+params+'\n'+helpers+'\n#include "spu/epic12_spu_protocol.h"\n'
names=[]
for blend in range(2):
 for flip in range(2):
  for trans in range(2):
   name=f'ref{blend}{flip}{trans}';names.append(name)
   defs=dict(FUNCNAME=name,REALLY_SIMPLE=0,BLENDED=blend,_SMODE=0,_DMODE=0,FLIPX=flip,TRANSPARENT=trans,TINT=1)
   code+=''.join(f'#define {k} {v}\n' for k,v in defs.items())+'#include "epic12in.inc"\n'+''.join(f'#undef {k}\n' for k in defs)
code+='typedef const void (*Ref)(BLIT_PARAMS);static Ref refs[]={'+','.join(names)+'};\n'
code+=r'''
static UINT32 rng=0xf3471bc;static UINT32 rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(){
 for(int a=0;a<32;++a)for(int b=0;b<64;++b){unsigned n=a*b/31;epic12_device_colrtable[a][b]=n>31?31:n;}
 for(int a=0;a<32;++a)for(int b=0;b<32;++b)epic12_device_colrtable_add[a][b]=a+b>31?31:a+b;
 unsigned long long pixels=0;
 for(unsigned test=0;test<10000;++test){E12SpuJob j;memset(&j,0,sizeof(j));
  j.width=1+rnd()%150;j.height=1+rnd()%3;j.sa=rnd()%32;j.da=rnd()%32;j.tr=rnd()%64;j.tg=rnd()%64;j.tb=rnd()%64;
  unsigned blend=test&1,flip=(test>>1)&1,trans=(test>>2)&1,fy=(test>>3)&1;
  j.flags=(blend?E12_SPU_BLEND:0)|(flip?E12_SPU_FLIPX:0)|(trans?E12_SPU_TRANSPARENT:0)|(fy?E12_SPU_FLIPY:0);
  UINT16 before[3][160];
  for(unsigned y=0;y<3;++y)for(unsigned x=0;x<160;++x){vram[y*8192+x]=rnd();before[y][x]=vram[(10+y)*8192+x]=rnd();}
  rectangle clip={0,(int)j.width-1,10,10+(int)j.height-1};clr_t tint={(UINT8)j.tb,(UINT8)j.tg,(UINT8)j.tr,0};
  refs[blend*4+flip*2+trans](&clip,NULL,0,0,0,10,j.width,j.height,fy,j.sa,j.da,&tint);
  for(unsigned y=0;y<j.height;++y)for(unsigned x=0;x<j.width;++x){
   unsigned yy=fy?j.height-1-y:y,xx=flip?j.width-1-x:x;
   UINT16 got=e12_spu_scalar(vram[yy*8192+xx],before[y][x],&j),want=vram[(10+y)*8192+x];
   if(got!=want){fprintf(stderr,"case=%u pixel=%u,%u got=%04x want=%04x\n",test,x,y,got,want);return 1;}++pixels;
  }
 }
 for(unsigned p=0;p<=961;++p)if(((p+1+(p>>5))>>5)!=p/31)abort();
 printf("PASS 10000 fixed/plain/flip/transparent/tint cases against production pixel code, %llu pixels; div31 domain0..961\n",pixels);
}
'''
with tempfile.TemporaryDirectory(prefix='epic12-spu-contract-') as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(code)
 subprocess.run(['g++','-std=gnu++98','-O1','-fsanitize=address,undefined','-I'+str(dev),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
