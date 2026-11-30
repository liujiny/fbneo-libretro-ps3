/* Conservative whole-batch admission for ordered 32-row destination reuse.
 * Writable logical VRAM rows must map uniquely, as required by batch admission.
 * Reject ANY source read intersecting the destination bounding rectangle,
 * including DMA padding and untouched holes. Never infer this from adjacent jobs.
 */
#ifndef EPIC12_SPU_TILE_GATE_H
#define EPIC12_SPU_TILE_GATE_H
#include "epic12_spu_pipeline_gate.h"
struct E12TileBounds {unsigned x,y,width,height;}; /* x/width in bytes */
static unsigned e12_tile_admit(const struct E12SpuJob *jobs,unsigned count,struct E12TileBounds *b){
 unsigned i,x0=16384,y0=4096,x1=0,y1=0,dst_bytes=0;
 if(!count || count>E12_SPU_BATCH_CAP)return 0;
 for(i=0;i<count;++i){const struct E12SpuJob *j=&jobs[i];unsigned ss,ds;
  if(j->magic!=E12_SPU_MAGIC || !j->width || j->width>512 || !j->height || j->height>E12_SPU_ROWS ||
     j->src_offset>14 || j->dst_offset>14 || ((j->src_offset|j->dst_offset)&1u) ||
     ((j->src_ea|j->dst_ea|j->src_pitch|j->dst_pitch)&15u) ||
     j->sa>31 || j->da>31 || j->tr>63 || j->tg>63 || j->tb>63 || j->repeat!=1 || (j->flags&~15u) ||
     j->reserved[0]>=4096 || j->reserved[1]>=4096 || j->reserved[1]+j->height>4096)return 0;
  ss=(j->src_offset+2*j->width+15)&~15u;ds=(j->dst_offset+2*j->width+15)&~15u;
  if(j->src_ea>16384-ss || j->dst_ea>16384-ds || j->src_pitch<ss || j->dst_pitch<ds ||
     (ss+ds)*j->height>E12_SPU_SCRATCH)return 0;
  if(j->dst_ea<x0)x0=j->dst_ea;
  if(j->dst_ea+ds>x1)x1=j->dst_ea+ds;
  if(j->reserved[1]<y0)y0=j->reserved[1];
  if(j->reserved[1]+j->height>y1)y1=j->reserved[1]+j->height;
  dst_bytes+=ds*j->height;
 }
 if(x1-x0>1024 || y1-y0>512 || (x1-x0)*(y1-y0)>=dst_bytes)return 0;
 for(i=0;i<count;++i){const struct E12SpuJob *j=&jobs[i];unsigned ss=(j->src_offset+2*j->width+15)&~15u;
  unsigned sy=j->reserved[0],first=j->height;if(first>4096-sy)first=4096-sy;
  if(e12_intersects(x0,x1-x0,j->src_ea,ss) &&
     (e12_intersects(y0,y1-y0,sy,first) || (first<j->height && e12_intersects(y0,y1-y0,0,j->height-first))))return 0;
 }
 b->x=x0;b->y=y0;b->width=x1-x0;b->height=y1-y0;return 1;
}
#endif
