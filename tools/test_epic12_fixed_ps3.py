#!/usr/bin/env python3
"""Compare the production 16-bit fast path with unchanged epic12in/pixel code."""
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--toolchain-root',type=Path)
parser.add_argument('--vmx',action='store_true')
parser.add_argument('--vmx-lut',action='store_true')
parser.add_argument('--vmx-hoist',action='store_true')
parser.add_argument('--row-prefetch',action='store_true')
parser.add_argument('--vmx-direct-lookup',action='store_true')
parser.add_argument('--vmx-rolling-load',action='store_true')
args=parser.parse_args()
if args.vmx_lut and not args.vmx:
    parser.error('--vmx-lut requires --vmx')
if args.vmx_hoist and not args.vmx_lut:
    parser.error('--vmx-hoist requires --vmx-lut')
if args.vmx_direct_lookup and not args.vmx_lut:
    parser.error('--vmx-direct-lookup requires --vmx-lut')
if args.vmx_rolling_load and not args.vmx:
    parser.error('--vmx-rolling-load requires --vmx')
if args.vmx and not args.toolchain_root:
    parser.error('--vmx requires the big-endian PowerPC toolchain')
dev = root / 'src/burn/devices'
src = (dev / 'epic12.cpp').read_text()
helpers = src[src.index('\tstatic inline void pen_to_clr'):src.index('// (1|s|d)')]
blit_params = next(l for l in src.splitlines() if l.startswith('#define BLIT_PARAMS'))
code = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <algorithm>
typedef uint8_t UINT8; typedef uint16_t UINT16; typedef uint32_t UINT32;
typedef uint64_t UINT64;
struct rectangle {int min_x,max_x,min_y,max_y;};
struct clr_t {UINT8 b,g,r,t;}; union colour_t {clr_t trgb; UINT32 u32;};
static UINT8 epic12_device_colrtable[32][64],epic12_device_colrtable_rev[32][64],epic12_device_colrtable_add[32][32];
static UINT64 epic12_device_blit_delay;
static std::vector<UINT16> vram(8192*4096);
static int missing=-1;
static unsigned vmx_pixels;
static unsigned prefetch_spans;
static void prefetch_check(const UINT16 *first,const UINT16 *last) {
 if(first<&vram[0] || last>=&vram[0]+vram.size() || last<first || last-first>=64)abort();
 if((first-&vram[0])/8192 != (last-&vram[0])/8192)abort();
 ++prefetch_spans;
}
#define EPIC12_PREFETCH_TEST(a,b) prefetch_check(a,b)
#define EPIC12_VMX_TEST_COUNT(n) (vmx_pixels+=(n))
static UINT16 *epic12_get_read_row(UINT32 y){return &vram[(y&4095)*8192];}
static UINT16 *epic12_get_write_row(UINT32 y){return int(y&4095)==missing?NULL:epic12_get_read_row(y);}
static UINT32 epic12_in16_to_argb(UINT16 v){return ((v&0x8000u)<<14)|((v&0x7c00u)<<9)|((v&0x03e0u)<<6)|((v&31u)<<3);}
static UINT16 epic12_argb_to_in16(UINT32 p){return ((p>>14)&0x8000)|((p>>9)&0x7c00)|((p>>6)&0x3e0)|((p>>3)&31);}
#define __PS3__ 1
'''+blit_params+'\n'+helpers+'\n#include "epic12_fixed_ps3.h"\n'
for flip in range(2):
    for trans in range(2):
        for tint in range(2):
            values = dict(FUNCNAME=f'ref{flip}{trans}{tint}', REALLY_SIMPLE=0,
                          BLENDED=1, _SMODE=0, _DMODE=0, FLIPX=flip,
                          TRANSPARENT=trans, TINT=tint)
            code += ''.join(f'#define {k} {v}\n' for k,v in values.items())
            code += '#include "epic12in.inc"\n'
            code += ''.join(f'#undef {k}\n' for k in values)
code += r'''
typedef const void (*Ref)(BLIT_PARAMS);
static Ref refs[]={ref000,ref001,ref010,ref011,ref100,ref101,ref110,ref111};
static UINT32 rng=0x50435333;
static UINT32 rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static int bounded(int n){return rnd()%n;}
int main(){
 for(int c=0;c<32;++c)for(int t=0;t<64;++t)epic12_device_colrtable[c][t]=std::min(31,c*t/31);
 for(int a=0;a<32;++a)for(int b=0;b<32;++b)epic12_device_colrtable_add[a][b]=std::min(31,a+b);
 epic12_fixed_init();
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX
 {
   unsigned short vin[8] __attribute__((aligned(16))),vout[8] __attribute__((aligned(16)));
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
   unsigned lookup_cases=0;
   for(int t=-1;t<64;++t)for(int a=0;a<32;++a) {
     const UINT8 *table=t<0?epic12_vdest[a]:epic12_vsource[t][a];
     if(table[0]!=0)abort();
     Epic12VLookup lookup(table);
     for(int first=0;first<32;++first) {
       for(int i=0;i<8;++i)vin[i]=(first+i*7)&31;
       vec_st(lookup.get(vec_ld(0,vin)),0,vout);
       for(int i=0;i<8;++i) {
         int expected=t<0 ? vin[i]*a/31 : std::min(31,vin[i]*t/31)*a/31;
         if(vout[i]!=expected)abort();
         ++lookup_cases;
       }
     }
   }
   printf("PASS %u independent source/destination lookup lanes; all zero entries verified\n",lookup_cases);
#endif
   for(int first=0;first<=1953;first+=8){
     for(int i=0;i<8;++i)vin[i]=std::min(1953,first+i);
     vec_st(epic12_vdiv31(vec_ld(0,vin)),0,vout);
     for(int i=0;i<8;++i)if(vout[i]!=vin[i]/31)abort();
   }
   for(int t=0;t<64;++t)for(int a=0;a<32;++a)for(int c=0;c<32;c+=8){
     for(int i=0;i<8;++i)vin[i]=c+i;
     Epic12V8 value=vec_ld(0,vin);
     vec_st(epic12_vchannel<false,false>(value,value,vec_splats((unsigned short)t),
       vec_splats((unsigned short)a),vec_splats((unsigned short)(31-a))),0,vout);
     for(int i=0;i<8;++i){
       int expected=std::min(31,std::min(31,(c+i)*t/31)*a/31+(c+i)*(31-a)/31);
       if(vout[i]!=expected)abort();
     }
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
     Epic12VLookup ls(epic12_vsource[t][a]),ld(epic12_vdest[31-a]);
     vec_st(epic12_vchannel_lut<false,false>(value,value,ls,ld),0,vout);
     for(int i=0;i<8;++i){
       int expected=std::min(31,std::min(31,(c+i)*t/31)*a/31+(c+i)*(31-a)/31);
       if(vout[i]!=expected)abort();
     }
#endif
   }
 }
#endif
 for(int lane=0;lane<3;++lane)for(int t=0;t<64;++t)for(int a=0;a<32;++a)for(int c=0;c<32;++c){
   if(epic12_fixed_source[lane][t][a][c]!=(UINT32(std::min(31,c*t/31)*a/31)<<(lane*6)))abort();
 }
 for(int i=0;i<1000000;++i){
   UINT16 s=rnd(),d=rnd(); UINT16 expect=s&0x8000;
   for(int lane=0;lane<3;++lane)expect|=std::min(31,int((s>>(lane*5))&31)+int((d>>(lane*5))&31))<<(lane*5);
   if(epic12_fixed_add(epic12_fixed_unpack(s),epic12_fixed_unpack(d),s)!=expect)abort();
 }
 for(size_t i=0;i<vram.size();++i)vram[i]=rnd();
 for(int k=0;k<6000;++k){
   int flip=k&1,trans=(k>>1)&1,tinted=(k>>2)&1;
   int w=1+bounded(70),h=1+bounded(19), dx=bounded(128)-32,dy=bounded(20)-6;
   int sx=bounded(150),sy=bounded(30),fy=bounded(2);
   if(k%3==0){sx=std::max(0,dx+bounded(9)-4);sy=std::max(0,dy+bounded(7)-3);}
   if(k%13==0)sx=8192-bounded(16)-1;
   if(k%17==0)sy=4095-bounded(5);
   int sa=bounded(32),da=bounded(32);
   if(k%5==0)sa=31; if(k%7==0)da=31;
   clr_t tint={32,32,32,0};
   if(tinted){tint.b=bounded(64);tint.g=bounded(64);tint.r=bounded(64);}
   rectangle clip={bounded(8),64+bounded(64),bounded(4),16+bounded(8)};
   missing=k%19==0?bounded(24):-1;
   int y0=std::max(dy,clip.min_y),y1=std::min(dy+h-1,clip.max_y);
   std::vector<UINT16> before,after;
   if(y0<=y1)before.assign(&vram[y0*8192],&vram[(y1+1)*8192]);
   epic12_device_blit_delay=0;
#define ARGS &clip,NULL,sx,sy,dx,dy,w,h,fy,sa,da,&tint
   refs[flip*4+trans*2+tinted](ARGS);
   UINT64 delay=epic12_device_blit_delay;
   if(y0<=y1){after.assign(&vram[y0*8192],&vram[(y1+1)*8192]);std::copy(before.begin(),before.end(),vram.begin()+y0*8192);}
   epic12_device_blit_delay=0;
   if(flip){if(trans)epic12_fixed_select<true,true>(ARGS);else epic12_fixed_select<true,false>(ARGS);}
   else {if(trans)epic12_fixed_select<false,true>(ARGS);else epic12_fixed_select<false,false>(ARGS);}
   if(delay!=epic12_device_blit_delay || (y0<=y1&&!std::equal(after.begin(),after.end(),vram.begin()+y0*8192))){
     printf("FAIL case=%d flip=%d trans=%d tint=%d src=%d,%d dst=%d,%d size=%d,%d alpha=%d,%d delay=%llu/%llu\n",k,flip,trans,tinted,sx,sy,dx,dy,w,h,sa,da,(unsigned long long)delay,(unsigned long long)epic12_device_blit_delay);return 1;
   }
 }
 puts("PASS: 196608 combined LUT entries, 1000000 packed saturations, 6000 production reference blits (clip/flip/wrap/alias/failed-row), pixels and cycle charges identical");
#if defined(EPIC12_FIXED_ROW_PREFETCH) && EPIC12_FIXED_ROW_PREFETCH
 if(!prefetch_spans)abort();
 printf("Bounded source prefetch spans checked: %u\n",prefetch_spans);
#endif
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX
 if(!vmx_pixels)abort();
 printf("AltiVec pixels compared: %u\n",vmx_pixels);
#endif
}
'''
if args.vmx_rolling_load:
    fixture=(root/'tools/test_epic12_vrow_guard.inc').read_text()
    code=code.replace('int main(){',fixture+'\nint main(){')
    code=code.replace(' epic12_fixed_init();',' epic12_fixed_init();\n test_guarded_vrows();')
with tempfile.TemporaryDirectory(prefix='epic12-fixed-') as tmp:
    cpp=Path(tmp)/'test.cpp'; cpp.write_text(code)
    exe=Path(tmp)/'test'
    compiler='g++'; flags=[]; runner=[];env=os.environ.copy()
    if args.toolchain_root:
        tr=args.toolchain_root.resolve();bd=tr/'usr/bin'
        compiler=str(next(bd.glob('powerpc-linux-gnu-g++*')))
        flags=['--sysroot='+str(tr),'-B'+str(bd)+'/', '-static']
        env['LD_LIBRARY_PATH']=str(tr/'usr/lib/x86_64-linux-gnu')
        runner=[str(bd/'qemu-ppc'),'-cpu','7400']
    if args.vmx: flags+=['-maltivec','-mabi=altivec','-mcpu=7400','-DEPIC12_FIXED_VMX=1']
    if args.vmx_lut: flags+=['-DEPIC12_FIXED_VMX_LUT=1']
    if args.vmx_hoist: flags+=['-DEPIC12_FIXED_VMX_HOIST=1']
    if args.row_prefetch: flags+=['-DEPIC12_FIXED_ROW_PREFETCH=1']
    if args.vmx_direct_lookup: flags+=['-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1']
    if args.vmx_rolling_load: flags+=['-DEPIC12_FIXED_VMX_ROLLING_LOAD=1']
    subprocess.run([compiler,'-O2','-std=c++98']+flags+['-I',str(dev),str(cpp),'-o',str(exe)],env=env,check=True)
    subprocess.run(runner+[str(exe)],env=env,check=True)
