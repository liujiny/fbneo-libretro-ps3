/* Project-owned conservative one-job lookahead gate. No reordered writes.
 * Input jobs have already passed batch/row validation. Logical VRAM rows map
 * uniquely when writable; the shared zero-read row is never a destination.
 * Compare DMA-rounded ranges, including destination preservation GETs. */
#ifndef EPIC12_SPU_PIPELINE_GATE_H
#define EPIC12_SPU_PIPELINE_GATE_H
#include "epic12_spu_batch_protocol.h"
static inline unsigned e12_job_bytes(const struct E12SpuJob *j){
 unsigned ss=(j->src_offset+2*j->width+15)&~15u;
 unsigned ds=(j->dst_offset+2*j->width+15)&~15u;
 return (ss+ds)*j->height;
}
static inline int e12_intersects(unsigned a,unsigned n,unsigned b,unsigned m){return a<b+m && b<a+n;}
/* 0 eligible; 1 scratch capacity; 2 source RAW; 3 destination RAW/WAW. */
static inline unsigned e12_pipeline_reason(const struct E12SpuJob *a,const struct E12SpuJob *b){
 const unsigned as=(a->src_offset+2*a->width+15)&~15u;
 const unsigned ad=(a->dst_offset+2*a->width+15)&~15u;
 const unsigned bs=(b->src_offset+2*b->width+15)&~15u;
 const unsigned bd=(b->dst_offset+2*b->width+15)&~15u;
 if((as+ad)*a->height>E12_SPU_SCRATCH/2 || (bs+bd)*b->height>E12_SPU_SCRATCH/2)return 1;
 unsigned sy=b->reserved[0],first=b->height;
 if(first>4096-sy)first=4096-sy;
 if(e12_intersects(a->dst_ea,ad,b->src_ea,bs) &&
   (e12_intersects(a->reserved[1],a->height,sy,first) ||
    (first<b->height && e12_intersects(a->reserved[1],a->height,0,b->height-first))))return 2;
 if(e12_intersects(a->dst_ea,ad,b->dst_ea,bd) && e12_intersects(a->reserved[1],a->height,b->reserved[1],b->height))return 3;
 return 0;
}
#endif
