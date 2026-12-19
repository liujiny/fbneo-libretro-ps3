/* Project-owned ordered XDR batch protocol. No host pointers or SDK types. */
#ifndef EPIC12_SPU_BATCH_PROTOCOL_H
#define EPIC12_SPU_BATCH_PROTOCOL_H
#include "epic12_spu_protocol.h"
#define E12_SPU_BATCH_MAGIC 0x45314253u
#ifndef E12_SPU_BATCH_CAP
#define E12_SPU_BATCH_CAP 256u
#endif
#define E12_SPU_VRAM_ROWS 4096u
/* A zero epoch requests a fresh row map every batch. */
#define E12_SPU_ROW_MAP_EPOCH 17u
#ifndef EPIC12_SPU_BELL
#define EPIC12_SPU_BELL 0
#endif
#if EPIC12_SPU_BELL
#define E12_BELL_INIT    0u
#define E12_BELL_RUNNING 1u
#define E12_BELL_EXITED  2u
/* PPU -> SPU dedicated 128B lock-line doorbell. Never memset while live; write seq last after release fence. */
struct E12SpuBell {
 uint32_t magic,count,jobs_ea,rows_ea,row_map_epoch,band_y0,band_y1;
 volatile uint32_t quit,seq;
 uint32_t pad[23];
} __attribute__((aligned(128)));
/* SPU -> PPU dedicated 128B echo line, isolated from E12SpuBell to avoid false sharing. */
struct E12SpuEcho {
 volatile uint32_t state,seq;
 uint32_t status,completed,vector_pixels,scalar_pixels;
 uint32_t profile[17];
 uint32_t pad[9];
} __attribute__((aligned(128)));
typedef char E12SpuBell_size_check[sizeof(struct E12SpuBell)==128?1:-1];
typedef char E12SpuEcho_size_check[sizeof(struct E12SpuEcho)==128?1:-1];
#endif
struct E12SpuBatch {
 uint32_t magic,sequence,count,jobs_ea,rows_ea,status,completed,vector_pixels;
 uint32_t scalar_pixels,reserved[23];
} __attribute__((aligned(128)));
typedef char E12SpuBatch_size_check[sizeof(struct E12SpuBatch)==128?1:-1];
/* src_ea/dst_ea are aligned byte offsets within the row table in batch mode.
 * reserved[0]/[1] are clipped source-low-Y / destination-Y. Y wraps only source.
 * Reject whole-command feedback; batching itself preserves cross-command order. */
static inline int e12_spu_prepare_geometry(struct E12SpuJob *j,int sx,int sy,int dx,int dy,
 int w,int h,int cx0,int cy0,int cx1,int cy1,unsigned flags,
 unsigned sa,unsigned da,unsigned tr,unsigned tg,unsigned tb,int single) {
 if(sx<0 || sx>=8192 || sy<0 || sy>=4096 || w<1 || w>8192 || h<1 || h>4096 || sx+w>8192)return 0;
 if(flags&~15u || sa>31 || da>31 || tr>63 || tg>63 || tb>63)return 0;
 int x0=dx>cx0?dx:cx0,y0=dy>cy0?dy:cy0;
 int x1=dx+w-1<cx1?dx+w-1:cx1,y1=dy+h-1<cy1?dy+h-1:cy1;
 if(x0<0 || y0<0 || x1>=8192 || y1>=4096 || x1<x0 || y1<y0)return 0;
 int n=x1-x0+1,nr=y1-y0+1;
 int sl=(flags&E12_SPU_FLIPX)?sx+w-1-(x1-dx):sx+x0-dx;
 int yl=(flags&E12_SPU_FLIPY)?sy+h-1-(y1-dy):sy+y0-dy;
 unsigned sb=(unsigned)(sl*2)&~15u,db=(unsigned)(x0*2)&~15u;
 unsigned so=(unsigned)(sl*2)-sb,doo=(unsigned)(x0*2)-db;
 unsigned ss=(so+2*n+15)&~15u,ds=(doo+2*n+15)&~15u;
 if(single && (nr>(int)E12_SPU_ROWS || (ss+ds)*nr>E12_SPU_SCRATCH))return 0;
 if(sl<=x1 && sl+n-1>=x0){
  const int sy0=yl&4095;
  const int first=(sy0+nr>4096)?(4096-sy0):nr;
  if((sy0<=y1 && sy0+first-1>=y0) || (first<nr && y0<=nr-first-1))return 0;
 }
 j->magic=E12_SPU_MAGIC;j->sequence=0;j->src_ea=sb;j->dst_ea=db;
 j->src_pitch=j->dst_pitch=16384;j->src_offset=so;j->dst_offset=doo;
 j->width=n;j->height=nr;j->flags=flags;j->sa=sa;j->da=da;
 j->tr=tr;j->tg=tg;j->tb=tb;j->repeat=1;j->status=j->vector_pixels=j->scalar_pixels=0;
 j->reserved[0]=yl&4095;j->reserved[1]=y0;
 for(unsigned i=2;i<12;++i)j->reserved[i]=0;
 return 1;
}
static inline int e12_spu_prepare(struct E12SpuJob *j,int sx,int sy,int dx,int dy,
 int w,int h,int cx0,int cy0,int cx1,int cy1,unsigned flags,
 unsigned sa,unsigned da,unsigned tr,unsigned tg,unsigned tb) {
 return e12_spu_prepare_geometry(j,sx,sy,dx,dy,w,h,cx0,cy0,cx1,cy1,flags,sa,da,tr,tg,tb,1);
}
static inline unsigned e12_spu_strip_rows(const struct E12SpuJob *job) {
 const unsigned src=(job->src_offset+2*job->width+15)&~15u;
 const unsigned dst=(job->dst_offset+2*job->width+15)&~15u;
#ifdef EPIC12_SPU_PIPELINED_STRIPS
 const unsigned rows=E12_SPU_SCRATCH/2/(src+dst);
#else
 const unsigned rows=E12_SPU_SCRATCH/(src+dst);
#endif
 return rows<E12_SPU_ROWS ? rows : E12_SPU_ROWS;
}
static inline void e12_spu_strip(struct E12SpuJob *strip,const struct E12SpuJob *full,
 unsigned start,unsigned height) {
 *strip=*full;
 strip->height=height;
 strip->reserved[1]+=start;
 const unsigned source_start=(full->flags&E12_SPU_FLIPY) ? full->height-start-height : start;
 strip->reserved[0]=(full->reserved[0]+source_start)&4095u;
}
#endif
