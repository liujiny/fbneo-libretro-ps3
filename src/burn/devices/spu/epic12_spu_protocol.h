/* Project-owned Cell SPU diagnostic protocol; no SDK types in the wire layout. */
#ifndef EPIC12_SPU_PROTOCOL_H
#define EPIC12_SPU_PROTOCOL_H
#include <stdint.h>
#define E12_SPU_MAGIC 0x45313253u
#define E12_SPU_ROWS 256u
#define E12_SPU_SCRATCH (96u*1024u)
#define E12_SPU_EVENT_PORT 58u
#define E12_SPU_TRANSPARENT 1u
#define E12_SPU_FLIPX 2u
#define E12_SPU_FLIPY 4u
#define E12_SPU_BLEND 8u
struct E12SpuJob {
    uint32_t magic,sequence,src_ea,dst_ea,src_pitch,dst_pitch,width,height;
    uint32_t src_offset,dst_offset,flags,sa,da,tr,tg,tb;
    uint32_t repeat,status,vector_pixels,scalar_pixels;
    uint32_t reserved[12];
} __attribute__((aligned(128)));
typedef char E12SpuJob_size_check[sizeof(struct E12SpuJob)==128?1:-1];
/* Fixed additive & extended CV1000 blend modes (0:s0d0, 1:s6d0, 2:s0d1, 3:s0d5, 4:s1d0/3/4/7, 5:s2d0/3/4/7). */
static inline unsigned e12_spu_channel_mode(unsigned s,unsigned d,unsigned t,
    unsigned sa,unsigned da,unsigned blend,unsigned mode) {
    unsigned tinted=s*t/31;if(tinted>31)tinted=31;
    if(!blend)return tinted;
    unsigned out;
    if(mode==1)out=tinted*(31-d)/31+d*da/31;
    else if(mode==2)out=tinted*sa/31+tinted*d/31;
    else if(mode==3)out=tinted*sa/31+(31-tinted)*d/31;
    else if(mode==4)out=tinted*tinted/31+d*da/31;
    else if(mode==5)out=tinted*d/31+d*da/31;
    else out=tinted*sa/31+d*da/31;
    return out>31?31:out;
}
static inline unsigned e12_spu_channel(unsigned s,unsigned d,unsigned t,
    unsigned sa,unsigned da,unsigned blend) {
    return e12_spu_channel_mode(s,d,t,sa,da,blend,0);
}
static inline uint16_t e12_spu_scalar(uint16_t s,uint16_t d,const struct E12SpuJob *j) {
    if((j->flags&E12_SPU_TRANSPARENT) && !(s&0x8000))return d;
    unsigned blend=j->flags&E12_SPU_BLEND;
    unsigned mode=blend?j->reserved[2]:0;
    return (s&0x8000)|e12_spu_channel_mode(s&31,d&31,j->tb,j->sa,j->da,blend,mode)|
      (e12_spu_channel_mode((s>>5)&31,(d>>5)&31,j->tg,j->sa,j->da,blend,mode)<<5)|
      (e12_spu_channel_mode((s>>10)&31,(d>>10)&31,j->tr,j->sa,j->da,blend,mode)<<10);
}
#endif
