#!/usr/bin/env python3
"""Exact DMA-rounded row enumeration oracle for the one-job lookahead gate."""
import subprocess,tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
code=r'''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spu/epic12_spu_pipeline_gate.h"
static unsigned seed=0x37b91e;
static unsigned rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static unsigned stride(unsigned offset,unsigned width){return (offset+width*2+15)&~15u;}
static bool overlap(unsigned x,unsigned n,unsigned y,unsigned m){return x<y+m && y<x+n;}
static bool oracle(const E12SpuJob &a,const E12SpuJob &b){
 if(e12_job_bytes(&a)>E12_SPU_SCRATCH/2 || e12_job_bytes(&b)>E12_SPU_SCRATCH/2)return false;
 bool src=overlap(a.dst_ea,stride(a.dst_offset,a.width),b.src_ea,stride(b.src_offset,b.width));
 bool dst=overlap(a.dst_ea,stride(a.dst_offset,a.width),b.dst_ea,stride(b.dst_offset,b.width));
 for(unsigned y=0;y<a.height;++y)for(unsigned z=0;z<b.height;++z){
  unsigned row=a.reserved[1]+y;
  if(src && row==((b.reserved[0]+z)&4095))return false;
  if(dst && row==b.reserved[1]+z)return false;
 }
 return true;
}
static void make(E12SpuJob &j){memset(&j,0,sizeof(j));unsigned large=rnd()%4==0;j.width=1+rnd()%(large?512:64);j.height=1+rnd()%(large?256:64);
 j.src_offset=(rnd()%8)*2;j.dst_offset=(rnd()%8)*2;
 j.src_ea=(rnd()%900)*16;j.dst_ea=(rnd()%900)*16;
 j.reserved[0]=rnd()%4096;j.reserved[1]=rnd()%(4097-j.height);}
int main(){unsigned eligible=0,reason[4]={0};
 for(unsigned i=0;i<50000;++i){E12SpuJob a,b;make(a);make(b);
  // Bias towards actual hazards, DMA padding edges and wrapped source rows.
  if(i%2==0)b.src_ea=a.dst_ea;
  if(i%3==0)b.dst_ea=a.dst_ea;
  if(i%5==0){a.reserved[1]=0;b.reserved[0]=4095;}
  if(i%7==0)b.reserved[1]=a.reserved[1]%(4097-b.height);
  unsigned why=e12_pipeline_reason(&a,&b);bool want=oracle(a,b);
  if((why==0)!=want){fprintf(stderr,"gate mismatch case=%u reason=%u\n",i,why);return 1;}
  ++reason[why];eligible+=want;
 }
 printf("PASS 50000 enumerated DMA row/capacity cases; eligible=%u large=%u source=%u dest=%u\n",eligible,reason[1],reason[2],reason[3]);
}'''
with tempfile.TemporaryDirectory(prefix='epic12-pipeline-gate-') as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(code)
 subprocess.run(['g++','-O2','-std=gnu++98','-fsanitize=address,undefined','-I'+str(root/'src/burn/devices'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
