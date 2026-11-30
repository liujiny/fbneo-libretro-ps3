#!/usr/bin/env python3
"""Run actual production pipeline scheduler with immediate GET/delayed PUT DMA.
Checks ordered reference VRAM, list lifetime, tag and scratch bounds; scalar
pixels here do not substitute for native SPU SIMD shadow verification.
"""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/burn/devices/spu/epic12_spu_probe.c').read_text()
start=s.index('static unsigned execute(void)')
end=s.index('#if EPIC12_SPU_BATCH\nstatic unsigned execute_batch',start)
body=s[start:end]
code=r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "spu/epic12_spu_pipeline_gate.h"
#define EPIC12_SPU_BATCH 1
#define EPIC12_SPU_PIPELINE 1
#define EPIC12_SPU_LUT 0
#define E12_SPU_PREFIX 16
#define E12_SLOT_SPAN (E12_SPU_SCRATCH/2+32+E12_SPU_PREFIX)
#define E12_MARK(v)
#define E12_ADD(i,v)
struct mfc_list_element_t {unsigned notify,size,eal;};
static E12SpuBatch batch;static E12SpuJob job,batch_jobs[256];
static unsigned row_ea[4096];
static unsigned char scratch[2*E12_SLOT_SPAN] __attribute__((aligned(128)));
static mfc_list_element_t src_list[256],dst_list[256];
static unsigned char vram[4096*16384],reference[4096*16384];
struct Pending {bool write;unsigned char *src;mfc_list_element_t *list;unsigned count;std::vector<mfc_list_element_t> saved;};
static std::vector<Pending> pending[2];
static unsigned get_count,put_count,source_only,full_prefetch;static bool defer_get;
static void fail(const char *s){fprintf(stderr,"%s\n",s);abort();}
static void check(unsigned char *p,mfc_list_element_t *l,unsigned n){
 unsigned bytes=0;for(unsigned i=0;i<n;++i){if(l[i].size==0 || l[i].size>16384 || (l[i].size&15) || (l[i].eal&15) || l[i].eal+l[i].size>sizeof(vram))fail("DMA range");bytes+=l[i].size;}
 if(p<scratch || p+bytes>scratch+sizeof(scratch) || ((uintptr_t)p&15))fail("scratch range");
}
static void mfc_getl(unsigned char *p,unsigned,mfc_list_element_t *l,unsigned bytes,unsigned tag,unsigned,unsigned){
 if(tag>1 || bytes%sizeof(*l))fail("GET tag/list");unsigned n=bytes/sizeof(*l);check(p,l,n);
 // A pending older PUT must not alias an early GET.
 for(unsigned t=0;t<2;++t)for(unsigned k=0;k<pending[t].size();++k)
  for(unsigned i=0;i<n;++i)for(unsigned j=0;j<pending[t][k].count;++j)
   if(pending[t][k].write && e12_intersects(l[i].eal,l[i].size,pending[t][k].saved[j].eal,pending[t][k].saved[j].size))fail("GET before dependent PUT");
 ++get_count;
 if(defer_get){Pending op;op.write=false;op.src=p;op.list=l;op.count=n;op.saved.assign(l,l+n);pending[tag].push_back(op);return;}
 for(unsigned i=0;i<n;++i){memcpy(p,vram+l[i].eal,l[i].size);p+=l[i].size;}
}
static void mfc_putl(unsigned char *p,unsigned,mfc_list_element_t *l,unsigned bytes,unsigned tag,unsigned,unsigned){
 if(tag>1 || bytes%sizeof(*l))fail("PUT tag/list");unsigned n=bytes/sizeof(*l);check(p,l,n);
 Pending op;op.write=true;op.src=p;op.list=l;op.count=n;op.saved.assign(l,l+n);pending[tag].push_back(op);++put_count;
}
static void wait_tag(unsigned tag){
 for(unsigned k=0;k<pending[tag].size();++k){Pending &p=pending[tag][k];if(memcmp(p.list,&p.saved[0],p.count*sizeof(*p.list)))fail("list modified before PUT completion");
  unsigned char *src=p.src;for(unsigned i=0;i<p.count;++i){if(p.write)memcpy(vram+p.saved[i].eal,src,p.saved[i].size);else memcpy(src,vram+p.saved[i].eal,p.saved[i].size);src+=p.saved[i].size;}}
 pending[tag].clear();
}
static void pixels(unsigned char *source,unsigned char *dest,unsigned ss,unsigned ds){
 for(unsigned y=0;y<job.height;++y){uint16_t *s=(uint16_t *)(source+y*ss+job.src_offset),*d=(uint16_t *)(dest+y*ds+job.dst_offset);
 for(unsigned x=0;x<job.width;++x){unsigned ix=(job.flags&E12_SPU_FLIPX)?job.width-1-x:x;d[x]=e12_spu_scalar(s[ix],d[x],&job);++job.scalar_pixels;}}
}
"""+body+r"""
static unsigned seed=0x38dca01;
static unsigned rnd(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static void sequential(const E12SpuJob &j){
 for(unsigned y=0;y<j.height;++y){unsigned sy=(j.flags&E12_SPU_FLIPY)?j.height-1-y:y;
 uint16_t *s=(uint16_t *)(reference+row_ea[(j.reserved[0]+sy)&4095]+j.src_ea+j.src_offset);
 uint16_t *d=(uint16_t *)(reference+row_ea[j.reserved[1]+y]+j.dst_ea+j.dst_offset);
 for(unsigned x=0;x<j.width;++x){unsigned xx=(j.flags&E12_SPU_FLIPX)?j.width-1-x:x;d[x]=e12_spu_scalar(s[xx],d[x],&j);}}
}
int main(){
 for(unsigned i=0;i<sizeof(vram);i+=4){unsigned v=rnd();memcpy(vram+i,&v,4);}memcpy(reference,vram,sizeof(vram));
 for(unsigned y=0;y<4096;++y)row_ea[y]=y*16384;
 unsigned large=0,source_hazard=0;
 for(unsigned run=0;run<1000;++run){defer_get=run>=500;batch.count=16;batch.completed=batch.vector_pixels=batch.scalar_pixels=0;
  for(unsigned i=0;i<batch.count;++i){E12SpuJob &j=batch_jobs[i];memset(&j,0,sizeof(j));
   j.magic=E12_SPU_MAGIC;j.width=1+rnd()%96;j.height=1+rnd()%32;
   if(i==7 && run%3==0){j.width=128;j.height=128;++large;}
   j.src_pitch=j.dst_pitch=16384;j.src_offset=(rnd()%8)*2;j.dst_offset=(rnd()%8)*2;
   j.src_ea=1024+(rnd()%16)*16;j.dst_ea=(rnd()%16)*16;
   j.reserved[0]=4080+rnd()%16;j.reserved[1]=rnd()%16;
   // Most jobs overlap destinations; some must wait on the preceding output.
   if(i && run%4==0 && i%3==0){j.src_ea=batch_jobs[i-1].dst_ea;j.reserved[0]=batch_jobs[i-1].reserved[1];j.dst_ea=2048;}
   j.flags=rnd()%16;j.sa=rnd()%32;j.da=rnd()%32;j.tr=rnd()%64;j.tg=rnd()%64;j.tb=rnd()%64;j.repeat=1;
   sequential(j);
  }
  for(unsigned i=0;i+1<batch.count;++i){unsigned r=e12_pipeline_reason(&batch_jobs[i],&batch_jobs[i+1]);full_prefetch+=r==0;source_only+=r==3;source_hazard+=r==2;}
  unsigned rc=execute_pipelined();if(rc || batch.completed!=batch.count)fail("completion");
  if(!pending[0].empty() || !pending[1].empty())fail("pending DMA at batch exit");
  if(memcmp(vram,reference,256*16384)) {fprintf(stderr,"VRAM mismatch run=%u\n",run);return 1;}
 }
 printf("PASS 1000 batches/16000 jobs, actual scheduler with immediate and delayed GET/delayed PUT; full=%u source-only=%u source-hazard=%u large=%u GETs=%u PUTs=%u\n",full_prefetch,source_only,source_hazard,large,get_count,put_count);
}
"""
with tempfile.TemporaryDirectory(prefix='epic12-spu-pipeline-') as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(code)
 subprocess.run(['g++','-std=gnu++98','-O1','-fsanitize=address,undefined','-I'+str(root/'src/burn/devices'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
