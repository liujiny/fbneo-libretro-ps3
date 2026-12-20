/* Isolated XDR list-DMA + exact 1555 fixed/plain kernel. No RSX addresses. */
#include <spu_intrinsics.h>
#include <spu_mfcio.h>
#include <sys/spu_thread.h>
#include <sys/spu_event.h>
#include "epic12_spu_protocol.h"
#if EPIC12_SPU_BATCH
#include "epic12_spu_batch_protocol.h"
static struct E12SpuBatch batch;
static struct E12SpuJob batch_jobs[E12_SPU_BATCH_CAP];
static uint32_t row_ea[E12_SPU_VRAM_ROWS] __attribute__((aligned(128)));
#endif
#if EPIC12_SPU_INTERNAL_PROFILE
/* Diagnostic only: decrementer deltas, not assumed PPU timebase units.
 * reserved: get, pixels, put, setup, metadata, total, read bytes, write bytes.
 * Each stage is exclusive; total also includes descriptor GET and probe overhead. */
#include "epic12_spu_pipeline_gate.h"
static unsigned pipeline_prev,pipeline_next,previous_compute;
static inline unsigned profile_clock(void){
 __asm__ __volatile__("":::"memory");
 unsigned t=spu_read_decrementer();
 __asm__ __volatile__("":::"memory");return t;
}
#define E12_MARK(v) unsigned v=profile_clock()
#define E12_ADD(i,v) batch.reserved[i]+=(unsigned)((v)-profile_clock())
#else
#define E12_MARK(v)
#define E12_ADD(i,v)
#endif
static struct E12SpuJob job __attribute__((aligned(128)));
#if EPIC12_SPU_MASKED_ROWS
#define E12_SPU_PREFIX 16
#else
#define E12_SPU_PREFIX 0
#endif
#if EPIC12_SPU_PIPELINE
#include "epic12_spu_pipeline_gate.h"
#define E12_SLOT_SPAN (E12_SPU_SCRATCH/2+32+E12_SPU_PREFIX)
#define E12_SCRATCH_SIZE (2*E12_SLOT_SPAN)
#else
#define E12_SCRATCH_SIZE (E12_SPU_SCRATCH+32+E12_SPU_PREFIX)
#endif
static unsigned char scratch[E12_SCRATCH_SIZE] __attribute__((aligned(128)));
static mfc_list_element_t src_list[E12_SPU_ROWS] __attribute__((aligned(128)));
static mfc_list_element_t dst_list[E12_SPU_ROWS] __attribute__((aligned(128)));
typedef vector unsigned int V4;
typedef vector unsigned char V16;
static void wait_tag(unsigned tag){mfc_write_tag_mask(1u<<tag);mfc_read_tag_status_all();}
static inline V4 shr(V4 x,int n){return spu_rlmask(x,-n);}
#if !EPIC12_SPU_MASKED_ROWS || !EPIC12_SPU_LUT
static inline V4 clamp31(V4 x){return spu_sel(x,spu_splats(31u),spu_cmpgt(x,spu_splats(31u)));}
static inline V4 mul31(V4 x,V4 a){
 V4 p=spu_mulo((vector unsigned short)x,(vector unsigned short)a);
 /* Exact floor(p/31) for p<=961; larger tint products saturate to31. */
 V4 q=shr(spu_add(spu_add(p,spu_splats(1u)),shr(p,5u)),5u);
 return spu_sel(q,spu_splats(31u),spu_cmpgt(p,spu_splats(961u)));
}
static inline V4 channel(V4 s,V4 d,unsigned tint){
 V4 v=mul31(s,spu_splats(tint));
 if(job.flags&E12_SPU_BLEND)v=clamp31(spu_add(mul31(v,spu_splats(job.sa)),mul31(d,spu_splats(job.da))));
 return v;
}
static inline V4 shade4(V4 s,V4 d){
 V4 mask=spu_splats(31u);
 V4 sb=spu_and(s,mask),sg=spu_and(shr(s,5u),mask),sr=spu_and(shr(s,10u),mask);
 V4 db=spu_and(d,mask),dg=spu_and(shr(d,5u),mask),dr=spu_and(shr(d,10u),mask);
 V4 o;
 if((job.flags&E12_SPU_BLEND) && job.reserved[2]){
  V4 tb=mul31(sb,spu_splats(job.tb)),tg=mul31(sg,spu_splats(job.tg)),tr=mul31(sr,spu_splats(job.tr));
  const unsigned mode=job.reserved[2];
  if(mode==1){
   V4 da=spu_splats(job.da);
   o=spu_or(spu_and(s,spu_splats(0x8000u)),clamp31(spu_add(mul31(tb,spu_sub(mask,db)),mul31(db,da))));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tg,spu_sub(mask,dg)),mul31(dg,da))),5u));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tr,spu_sub(mask,dr)),mul31(dr,da))),10u));
  }else if(mode==2){
   V4 sa=spu_splats(job.sa);
   o=spu_or(spu_and(s,spu_splats(0x8000u)),clamp31(spu_add(mul31(tb,sa),mul31(tb,db))));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tg,sa),mul31(tg,dg))),5u));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tr,sa),mul31(tr,dr))),10u));
  }else if(mode==3){
   V4 sa=spu_splats(job.sa);
   o=spu_or(spu_and(s,spu_splats(0x8000u)),clamp31(spu_add(mul31(tb,sa),mul31(spu_sub(mask,tb),db))));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tg,sa),mul31(spu_sub(mask,tg),dg))),5u));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tr,sa),mul31(spu_sub(mask,tr),dr))),10u));
  }else if(mode==4){
   V4 da=spu_splats(job.da);
   o=spu_or(spu_and(s,spu_splats(0x8000u)),clamp31(spu_add(mul31(tb,tb),mul31(db,da))));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tg,tg),mul31(dg,da))),5u));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tr,tr),mul31(dr,da))),10u));
  }else{
   V4 da=spu_splats(job.da);
   o=spu_or(spu_and(s,spu_splats(0x8000u)),clamp31(spu_add(mul31(tb,db),mul31(db,da))));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tg,dg),mul31(dg,da))),5u));
   o=spu_or(o,spu_sl(clamp31(spu_add(mul31(tr,dr),mul31(dr,da))),10u));
  }
 }else{
  o=spu_or(spu_and(s,spu_splats(0x8000u)),channel(sb,db,job.tb));
  o=spu_or(o,spu_sl(channel(sg,dg,job.tg),5u));
  o=spu_or(o,spu_sl(channel(sr,dr,job.tr),10u));
 }
 if(job.flags&E12_SPU_TRANSPARENT)o=spu_sel(o,d,spu_cmpeq(spu_and(s,spu_splats(0x8000u)),spu_splats(0u)));
 return o;
}
#endif
#if EPIC12_SPU_LUT
#if !EPIC12_SPU_MASKED_ROWS
#error LUT requires masked row implementation
#endif
/* Same zero-preserving 32-entry channel transforms as the validated PPU path.
 * Each native [0,c] halfword indexes [table[0],table[c]], so no widening or
 * packing is needed. Tables reside entirely in LS, initialized once. */
typedef vector unsigned short V8;
static unsigned char source_lut[64][32][32] __attribute__((aligned(128)));
static unsigned char dest_lut[32][32] __attribute__((aligned(128)));
struct Lut32 {V16 lo,hi;};
static struct Lut32 lr,lg,lb,ld,tsr,tsg,tsb;
static unsigned lut_key_valid=0,lut_last_key=0;
static void init_luts(void){unsigned t,a,c;
 for(a=0;a<32;++a)for(c=0;c<32;++c)dest_lut[a][c]=a*c/31;
 for(t=0;t<64;++t)for(a=0;a<32;++a)for(c=0;c<32;++c){unsigned n=c*t/31;if(n>31)n=31;source_lut[t][a][c]=n*a/31;}
}
static inline struct Lut32 lut(const unsigned char *p){struct Lut32 l;l.lo=*(const V16 *)p;l.hi=*(const V16 *)(p+16);return l;}
static void set_luts(void){
 unsigned sa=(job.flags&E12_SPU_BLEND)?job.sa:31;
 unsigned da=(job.flags&E12_SPU_BLEND)?job.da:0;
 unsigned mode=(job.flags&E12_SPU_BLEND)?job.reserved[2]:0;
 unsigned key=(sa)|(da<<5)|(job.tr<<10)|(job.tg<<16)|(job.tb<<22)|(mode<<28);
 if(lut_key_valid && key==lut_last_key)return;
 lut_key_valid=1;lut_last_key=key;
 lr=lut(source_lut[job.tr][sa]);lg=lut(source_lut[job.tg][sa]);lb=lut(source_lut[job.tb][sa]);
 ld=lut(dest_lut[da]);
 if(mode){
  tsr=lut(source_lut[job.tr][31]);tsg=lut(source_lut[job.tg][31]);tsb=lut(source_lut[job.tb][31]);
 }
}
static inline V8 mul31_v8(V8 a,V8 b){
 V4 pe=spu_mule((vector unsigned short)a,(vector unsigned short)b);
 V4 po=spu_mulo((vector unsigned short)a,(vector unsigned short)b);
 V4 qe=shr(spu_add(spu_add(pe,spu_splats(1u)),shr(pe,5u)),5u);
 V4 qo=shr(spu_add(spu_add(po,spu_splats(1u)),shr(po,5u)),5u);
 const V16 merge={2,3,18,19,6,7,22,23,10,11,26,27,14,15,30,31};
 return (V8)spu_shuffle((V16)qe,(V16)qo,merge);
}
static inline V8 lookup(V8 c,struct Lut32 l){return (V8)spu_shuffle(l.lo,l.hi,(V16)c);}
static inline V8 channel8(V8 s,V8 d,struct Lut32 l){
 V8 sum=spu_add(lookup(s,l),lookup(d,ld)),limit=spu_splats((unsigned short)31);
 return spu_sel(sum,limit,spu_cmpgt(sum,limit));
}
static inline V8 channel8_special(V8 s,V8 d,struct Lut32 l,struct Lut32 tsl,unsigned mode){
 V8 ts=lookup(s,tsl),limit=spu_splats((unsigned short)31);
 V8 term_s,term_d;
 if(mode==1){
  term_s=mul31_v8(ts,spu_sub(limit,d));
  term_d=lookup(d,ld);
 }else if(mode==2){
  term_s=lookup(s,l);
  term_d=mul31_v8(ts,d);
 }else if(mode==3){
  term_s=lookup(s,l);
  term_d=mul31_v8(spu_sub(limit,ts),d);
 }else if(mode==4){
  term_s=mul31_v8(ts,ts);
  term_d=lookup(d,ld);
 }else{
  term_s=mul31_v8(ts,d);
  term_d=lookup(d,ld);
 }
 V8 sum=spu_add(term_s,term_d);
 return spu_sel(sum,limit,spu_cmpgt(sum,limit));
}
static __attribute__((noinline)) V16 shade8_special(V16 a,V16 b,unsigned mode,V8 trans_en){
 V8 s=(V8)a,d=(V8)b,mask=spu_splats((unsigned short)31),alpha=spu_splats((unsigned short)0x8000);
 V8 out=spu_or(spu_and(s,alpha),channel8_special(spu_and(s,mask),spu_and(d,mask),lb,tsb,mode));
 out=spu_or(out,spu_sl(channel8_special(spu_and(spu_rlmask(s,-5),mask),spu_and(spu_rlmask(d,-5),mask),lg,tsg,mode),5));
 out=spu_or(out,spu_sl(channel8_special(spu_and(spu_rlmask(s,-10),mask),spu_and(spu_rlmask(d,-10),mask),lr,tsr,mode),10));
 out=spu_sel(out,d,spu_and(trans_en,spu_cmpeq(spu_and(s,alpha),spu_splats((unsigned short)0))));
 return (V16)out;
}
static inline V16 shade8(V16 a,V16 b,V8 trans_en){
 V8 s=(V8)a,d=(V8)b,mask=spu_splats((unsigned short)31),alpha=spu_splats((unsigned short)0x8000);
 V8 out=spu_or(spu_and(s,alpha),channel8(spu_and(s,mask),spu_and(d,mask),lb));
 out=spu_or(out,spu_sl(channel8(spu_and(spu_rlmask(s,-5),mask),spu_and(spu_rlmask(d,-5),mask),lg),5));
 out=spu_or(out,spu_sl(channel8(spu_and(spu_rlmask(s,-10),mask),spu_and(spu_rlmask(d,-10),mask),lr),10));
 out=spu_sel(out,d,spu_and(trans_en,spu_cmpeq(spu_and(s,alpha),spu_splats((unsigned short)0))));
 return (V16)out;
}
#endif
static inline V16 loadu_perm(const void *p, V16 perm, unsigned off){
 const V16 *q=(const V16 *)((unsigned)p&~15u);
 if(!off)return q[0];
 return spu_shuffle(q[0],q[1],perm);
}
static inline int is_plain_job(void){
 return !(job.flags&(E12_SPU_BLEND|E12_SPU_FLIPX)) && job.tr==31 && job.tg==31 && job.tb==31;
}
#if EPIC12_SPU_MASKED_ROWS
static void pixels_plain(unsigned char *source,unsigned char *dest,unsigned ss,unsigned ds){
 const V16 seq={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
 const unsigned masked_off=((unsigned)(source+job.src_offset)-(unsigned)job.dst_offset)&15u;
 const V16 masked_perm=(V16)spu_add((V4)seq,spu_splats(masked_off*0x01010101u));
#if EPIC12_SPU_TILE_CACHE
 const unsigned span=(job.dst_offset+2*job.width+15)&~15u;
#else
 const unsigned span=ds;
#endif
 const unsigned nq=span/16;
 const vector unsigned short lanes={0,1,2,3,4,5,6,7};
 const unsigned start_px=job.dst_offset/2;
 const unsigned end_px=start_px+job.width-1;
 const vector unsigned short bad0=(nq==1)
  ? spu_or(spu_cmpgt(spu_splats((unsigned short)start_px),lanes),spu_cmpgt(lanes,spu_splats((unsigned short)end_px)))
  : spu_cmpgt(spu_splats((unsigned short)start_px),lanes);
 const unsigned last_end=end_px-(nq-1)*8;
 const vector unsigned short bad_last=spu_cmpgt(lanes,spu_splats((unsigned short)last_end));
 const vector unsigned short alpha=spu_splats((unsigned short)0x8000);
 const vector unsigned short zero16=spu_splats((unsigned short)0);
 const int src_delta=-(int)job.dst_offset+(int)job.src_offset;
 if(job.flags&E12_SPU_TRANSPARENT){
  if(!masked_off){
   for(unsigned y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    V16 a=q_in[0],b=out[0];
    V16 res=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
    out[0]=spu_sel(res,b,(V16)bad0);
    for(unsigned q=1;q+1<nq;++q){
     a=q_in[q];b=out[q];
     out[q]=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
    }
    if(nq>=2){
     a=q_in[nq-1];b=out[nq-1];
     res=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
     out[nq-1]=spu_sel(res,b,(V16)bad_last);
    }
   }
  }else{
   for(unsigned y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    V16 s0=q_in[0],s1=q_in[1];
    V16 a=spu_shuffle(s0,s1,masked_perm),b=out[0];s0=s1;
    V16 res=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
    out[0]=spu_sel(res,b,(V16)bad0);
    for(unsigned q=1;q+1<nq;++q){
     s1=q_in[q+1];a=spu_shuffle(s0,s1,masked_perm);s0=s1;b=out[q];
     out[q]=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
    }
    if(nq>=2){
     s1=q_in[nq];a=spu_shuffle(s0,s1,masked_perm);b=out[nq-1];
     res=spu_sel(a,b,(V16)spu_cmpeq(spu_and((vector unsigned short)a,alpha),zero16));
     out[nq-1]=spu_sel(res,b,(V16)bad_last);
    }
   }
  }
 }else{
  if(!masked_off){
   for(unsigned y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    out[0]=spu_sel(q_in[0],out[0],(V16)bad0);
    for(unsigned q=1;q+1<nq;++q){out[q]=q_in[q];}
    if(nq>=2){out[nq-1]=spu_sel(q_in[nq-1],out[nq-1],(V16)bad_last);}
   }
  }else{
   for(unsigned y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    V16 s0=q_in[0],s1=q_in[1];
    out[0]=spu_sel(spu_shuffle(s0,s1,masked_perm),out[0],(V16)bad0);s0=s1;
    for(unsigned q=1;q+1<nq;++q){
     s1=q_in[q+1];out[q]=spu_shuffle(s0,s1,masked_perm);s0=s1;
    }
    if(nq>=2){
     s1=q_in[nq];out[nq-1]=spu_sel(spu_shuffle(s0,s1,masked_perm),out[nq-1],(V16)bad_last);
    }
   }
  }
 }
 job.vector_pixels+=job.width*job.height;
}
#endif
static void pixels(unsigned char *source,unsigned char *dest,unsigned ss,unsigned ds){
#if !EPIC12_SPU_MASKED_ROWS || !EPIC12_SPU_LUT
 const V16 hi={128,128,0,1,128,128,2,3,128,128,4,5,128,128,6,7};
 const V16 lo={128,128,8,9,128,128,10,11,128,128,12,13,128,128,14,15};
 const V16 pack={2,3,6,7,10,11,14,15,18,19,22,23,26,27,30,31};
 const V16 zero=spu_splats((unsigned char)0);
#endif
 const V16 seq={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
 const unsigned masked_off=((unsigned)(source+job.src_offset)-(unsigned)job.dst_offset)&15u;
 const V16 masked_perm=(V16)spu_add((V4)seq,spu_splats(masked_off*0x01010101u));
#if !EPIC12_SPU_MASKED_ROWS
 const unsigned raw_off=((unsigned)(source+job.src_offset))&15u;
 const V16 raw_perm=(V16)spu_add((V4)seq,spu_splats(raw_off*0x01010101u));
#endif
 unsigned y;
#if EPIC12_SPU_MASKED_ROWS
 if(!(job.flags&E12_SPU_FLIPX)){
  const vector unsigned short lanes={0,1,2,3,4,5,6,7};
#if EPIC12_SPU_TILE_CACHE
  const unsigned span=(job.dst_offset+2*job.width+15)&~15u;
#else
  const unsigned span=ds;
#endif
  const unsigned nq=span/16;
  const unsigned start_px=job.dst_offset/2;
  const unsigned end_px=start_px+job.width-1;
  const vector unsigned short bad0=(nq==1)
   ? spu_or(spu_cmpgt(spu_splats((unsigned short)start_px),lanes),spu_cmpgt(lanes,spu_splats((unsigned short)end_px)))
   : spu_cmpgt(spu_splats((unsigned short)start_px),lanes);
  const unsigned last_end=end_px-(nq-1)*8;
  const vector unsigned short bad_last=spu_cmpgt(lanes,spu_splats((unsigned short)last_end));
  const int src_delta=-(int)job.dst_offset+(int)job.src_offset;
#if EPIC12_SPU_LUT
  const V8 trans_en=(job.flags&E12_SPU_TRANSPARENT)?spu_splats((unsigned short)0xffff):spu_splats((unsigned short)0);
  if((job.flags&E12_SPU_BLEND) && job.reserved[2]){
   const unsigned mode=job.reserved[2];
   if(!masked_off){
    for(y=0;y<job.height;++y){
     const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
     V16 *out=(V16 *)(dest+y*ds);
     V16 b=out[0];
     out[0]=spu_sel(shade8_special(q_in[0],b,mode,trans_en),b,(V16)bad0);
     for(unsigned q=1;q+1<nq;++q){out[q]=shade8_special(q_in[q],out[q],mode,trans_en);}
     if(nq>=2){b=out[nq-1];out[nq-1]=spu_sel(shade8_special(q_in[nq-1],b,mode,trans_en),b,(V16)bad_last);}
    }
   }else{
    for(y=0;y<job.height;++y){
     const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
     V16 *out=(V16 *)(dest+y*ds);
     V16 s0=q_in[0],s1=q_in[1],b=out[0];
     out[0]=spu_sel(shade8_special(spu_shuffle(s0,s1,masked_perm),b,mode,trans_en),b,(V16)bad0);s0=s1;
     for(unsigned q=1;q+1<nq;++q){
      s1=q_in[q+1];out[q]=shade8_special(spu_shuffle(s0,s1,masked_perm),out[q],mode,trans_en);s0=s1;
     }
     if(nq>=2){
      s1=q_in[nq];b=out[nq-1];
      out[nq-1]=spu_sel(shade8_special(spu_shuffle(s0,s1,masked_perm),b,mode,trans_en),b,(V16)bad_last);
     }
    }
   }
   job.vector_pixels+=job.width*job.height;return;
  }
  if(!masked_off){
   for(y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    V16 b=out[0];
    out[0]=spu_sel(shade8(q_in[0],b,trans_en),b,(V16)bad0);
    for(unsigned q=1;q+1<nq;++q){out[q]=shade8(q_in[q],out[q],trans_en);}
    if(nq>=2){b=out[nq-1];out[nq-1]=spu_sel(shade8(q_in[nq-1],b,trans_en),b,(V16)bad_last);}
   }
  }else{
   for(y=0;y<job.height;++y){
    const V16 *q_in=(const V16 *)((unsigned)(source+y*ss+src_delta)&~15u);
    V16 *out=(V16 *)(dest+y*ds);
    V16 s0=q_in[0],s1=q_in[1],b=out[0];
    out[0]=spu_sel(shade8(spu_shuffle(s0,s1,masked_perm),b,trans_en),b,(V16)bad0);s0=s1;
    for(unsigned q=1;q+1<nq;++q){
     s1=q_in[q+1];out[q]=shade8(spu_shuffle(s0,s1,masked_perm),out[q],trans_en);s0=s1;
    }
    if(nq>=2){
     s1=q_in[nq];b=out[nq-1];
     out[nq-1]=spu_sel(shade8(spu_shuffle(s0,s1,masked_perm),b,trans_en),b,(V16)bad_last);
    }
   }
  }
  job.vector_pixels+=job.width*job.height;return;
#else
  for(y=0;y<job.height;++y){
   const unsigned char *in_base=source+y*ss+src_delta;
   unsigned char *out_base=dest+y*ds;
   {
    V16 *out=(V16 *)out_base;
    V16 a=loadu_perm(in_base,masked_perm,masked_off),b=*out;
    V4 first=shade4((V4)spu_shuffle(a,zero,hi),(V4)spu_shuffle(b,zero,hi));
    V4 second=shade4((V4)spu_shuffle(a,zero,lo),(V4)spu_shuffle(b,zero,lo));
    V16 result=spu_shuffle((V16)first,(V16)second,pack);
    *out=spu_sel(result,b,(V16)bad0);
   }
   for(unsigned q=1;q+1<nq;++q){
    V16 *out=(V16 *)(out_base+q*16);
    V16 a=loadu_perm(in_base+q*16,masked_perm,masked_off),b=*out;
    V4 first=shade4((V4)spu_shuffle(a,zero,hi),(V4)spu_shuffle(b,zero,hi));
    V4 second=shade4((V4)spu_shuffle(a,zero,lo),(V4)spu_shuffle(b,zero,lo));
    *out=spu_shuffle((V16)first,(V16)second,pack);
   }
   if(nq>=2){
    V16 *out=(V16 *)(out_base+(nq-1)*16);
    V16 a=loadu_perm(in_base+(nq-1)*16,masked_perm,masked_off),b=*out;
    V4 first=shade4((V4)spu_shuffle(a,zero,hi),(V4)spu_shuffle(b,zero,hi));
    V4 second=shade4((V4)spu_shuffle(a,zero,lo),(V4)spu_shuffle(b,zero,lo));
    V16 result=spu_shuffle((V16)first,(V16)second,pack);
    *out=spu_sel(result,b,(V16)bad_last);
   }
  }
  job.vector_pixels+=job.width*job.height;return;
#endif
 }
#endif
 for(y=0;y<job.height;++y){
  const uint16_t *s=(const uint16_t *)(source+y*ss+job.src_offset);
  uint16_t *d=(uint16_t *)(dest+y*ds+job.dst_offset);
  unsigned x=0;
#if !EPIC12_SPU_MASKED_ROWS
  if(!(job.flags&E12_SPU_FLIPX)){
   for(;x<job.width && ((unsigned)(d+x)&15u);++x){d[x]=e12_spu_scalar(s[x],d[x],&job);++job.scalar_pixels;}
   for(;x+8<=job.width;x+=8){
    V16 a=loadu_perm(s+x,raw_perm,raw_off),b=*(V16 *)(d+x);
    V4 first=shade4((V4)spu_shuffle(a,zero,hi),(V4)spu_shuffle(b,zero,hi));
    V4 second=shade4((V4)spu_shuffle(a,zero,lo),(V4)spu_shuffle(b,zero,lo));
    *(V16 *)(d+x)=spu_shuffle((V16)first,(V16)second,pack);job.vector_pixels+=8;
   }
  }
#endif
  for(;x<job.width;++x){unsigned ix=(job.flags&E12_SPU_FLIPX)?job.width-1-x:x;d[x]=e12_spu_scalar(s[ix],d[x],&job);++job.scalar_pixels;}
 }
}
#if defined(EPIC12_SPU_OPAQUE_NO_DEST)
static int needs_destination(const struct E12SpuJob *j)
{
 // Only whole DMA quadwords with every pixel overwritten can skip the read.
 return (j->flags & (E12_SPU_TRANSPARENT | E12_SPU_BLEND)) ||
        j->dst_offset || (j->width & 7u);
}
#endif
static unsigned execute(void){
 unsigned ss,ds,y,n;
 E12_MARK(setup_begin);
 if(job.magic!=E12_SPU_MAGIC || !job.width || !job.height || job.width>8192 || job.height>E12_SPU_ROWS ||
    job.src_offset>14 || job.dst_offset>14 || ((job.src_offset|job.dst_offset)&1u) ||
    ((job.src_ea|job.dst_ea|job.src_pitch|job.dst_pitch)&15u) ||
    job.sa>31 || job.da>31 || job.tr>63 || job.tg>63 || job.tb>63 || !job.repeat || job.repeat>1000)return 1;
 ss=(job.src_offset+2*job.width+15)&~15u;ds=(job.dst_offset+2*job.width+15)&~15u;
 if(ss>16384 || ds>16384 || job.src_pitch<ss || job.dst_pitch<ds || (ss+ds)*job.height>E12_SPU_SCRATCH)return 2;
 for(y=0;y<job.height;++y){
  unsigned sy=(job.flags&E12_SPU_FLIPY)?job.height-1-y:y;
  src_list[y].notify=0;src_list[y].size=ss;
  dst_list[y].notify=0;dst_list[y].size=ds;
#if EPIC12_SPU_BATCH
  src_list[y].eal=row_ea[(job.reserved[0]+sy)&4095]+job.src_ea;
  dst_list[y].eal=row_ea[job.reserved[1]+y]+job.dst_ea;
#else
  src_list[y].eal=job.src_ea+sy*job.src_pitch;
  dst_list[y].eal=job.dst_ea+y*job.dst_pitch;
#endif
 }
 job.vector_pixels=0;job.scalar_pixels=0;
#if EPIC12_SPU_LUT
 set_luts();
#endif
 E12_ADD(3,setup_begin);
 for(n=0;n<job.repeat;++n){
  E12_MARK(get_begin);
  mfc_getl(scratch+E12_SPU_PREFIX,0,src_list,job.height*sizeof(mfc_list_element_t),0,0,0);
#if defined(EPIC12_SPU_OPAQUE_NO_DEST)
  if(needs_destination(&job))
#endif
   mfc_getl(scratch+E12_SPU_PREFIX+ss*job.height,0,dst_list,job.height*sizeof(mfc_list_element_t),0,0,0);
  wait_tag(0);
#if EPIC12_SPU_INTERNAL_PROFILE
  unsigned get_ticks=get_begin-profile_clock();batch.reserved[0]+=get_ticks;
  if(pipeline_prev){batch.reserved[15]+=get_ticks;batch.reserved[16]+=get_ticks<previous_compute?get_ticks:previous_compute;}
#else
  E12_ADD(0,get_begin);
#endif
  E12_MARK(pixels_begin);
  pixels(scratch+E12_SPU_PREFIX,scratch+E12_SPU_PREFIX+ss*job.height,ss,ds);
#if EPIC12_SPU_INTERNAL_PROFILE
  unsigned pixel_ticks=pixels_begin-profile_clock();batch.reserved[1]+=pixel_ticks;
  if(pipeline_next)batch.reserved[14]+=pixel_ticks;
  previous_compute=pixel_ticks;
#else
  E12_ADD(1,pixels_begin);
#endif
  E12_MARK(put_begin);
  mfc_putl(scratch+E12_SPU_PREFIX+ss*job.height,0,dst_list,job.height*sizeof(mfc_list_element_t),0,0,0);
  wait_tag(0);
#if EPIC12_SPU_INTERNAL_PROFILE
  unsigned put_ticks=put_begin-profile_clock();batch.reserved[2]+=put_ticks;previous_compute+=put_ticks;
#else
  E12_ADD(2,put_begin);
#endif
#if EPIC12_SPU_INTERNAL_PROFILE
  batch.reserved[6]+=(ss+ds)*job.height;batch.reserved[7]+=ds*job.height;
#endif
 }
 return 0;
}
#if EPIC12_SPU_PIPELINE
static mfc_list_element_t next_src_list[E12_SPU_ROWS] __attribute__((aligned(128)));
static mfc_list_element_t next_dst_list[E12_SPU_ROWS] __attribute__((aligned(128)));
struct E12Slot {unsigned ss,ds;unsigned char *source,*dest;mfc_list_element_t *src,*dst;};
static unsigned prepare_slot(const struct E12SpuJob *j,unsigned slot,struct E12Slot *p){
 mfc_list_element_t *src=slot?next_src_list:src_list,*dst=slot?next_dst_list:dst_list;
 unsigned ss,ds,y;
 if(j->magic!=E12_SPU_MAGIC || !j->width || !j->height || j->width>8192 || j->height>E12_SPU_ROWS ||
    j->src_offset>14 || j->dst_offset>14 || ((j->src_offset|j->dst_offset)&1u) ||
    ((j->src_ea|j->dst_ea|j->src_pitch|j->dst_pitch)&15u) ||
    j->sa>31 || j->da>31 || j->tr>63 || j->tg>63 || j->tb>63 || !j->repeat || j->repeat>1000)return 1;
 ss=(j->src_offset+2*j->width+15)&~15u;ds=(j->dst_offset+2*j->width+15)&~15u;
 if(ss>16384 || ds>16384 || j->src_pitch<ss || j->dst_pitch<ds || (ss+ds)*j->height>E12_SPU_SCRATCH)return 2;
#ifdef __SPU__
 const unsigned ss_hi=ss;
 const unsigned ds_hi=ds;
 uint32_t * __restrict sp=(uint32_t *)src;
 uint32_t * __restrict dp=(uint32_t *)dst;
 const uint32_t sea=j->src_ea, dea=j->dst_ea;
 const unsigned sy0=j->reserved[0], dy0=j->reserved[1];
 const unsigned h=j->height;
 if(j->flags&E12_SPU_FLIPY){
  const unsigned h1=h-1;
  for(y=0;y<h;++y){
   unsigned sy=h1-y;
   sp[2*y]=ss_hi; sp[2*y+1]=row_ea[(sy0+sy)&4095]+sea;
   dp[2*y]=ds_hi; dp[2*y+1]=row_ea[dy0+y]+dea;
  }
 }else if(sy0+h<=4096){
  const uint32_t * __restrict sr=&row_ea[sy0];
  const uint32_t * __restrict dr=&row_ea[dy0];
  for(y=0;y<h;++y){
   sp[2*y]=ss_hi; sp[2*y+1]=sr[y]+sea;
   dp[2*y]=ds_hi; dp[2*y+1]=dr[y]+dea;
  }
 }else{
  for(y=0;y<h;++y){
   sp[2*y]=ss_hi; sp[2*y+1]=row_ea[(sy0+y)&4095]+sea;
   dp[2*y]=ds_hi; dp[2*y+1]=row_ea[dy0+y]+dea;
  }
 }
#else
 for(y=0;y<j->height;++y){
  unsigned sy=(j->flags&E12_SPU_FLIPY)?j->height-1-y:y;
  src[y].notify=0;src[y].size=ss;
  dst[y].notify=0;dst[y].size=ds;
  src[y].eal=row_ea[(j->reserved[0]+sy)&4095]+j->src_ea;
  dst[y].eal=row_ea[j->reserved[1]+y]+j->dst_ea;
 }
#endif

 if((ss+ds)*j->height>E12_SPU_SCRATCH/2)return 6;
 p->ss=ss;p->ds=ds;p->src=src;p->dst=dst;
 p->source=scratch+slot*E12_SLOT_SPAN+E12_SPU_PREFIX;
 p->dest=p->source+ss*j->height;return 0;
}
static void get_source(const struct E12SpuJob *j,const struct E12Slot *p,unsigned tag){
 mfc_getl(p->source,0,p->src,j->height*sizeof(mfc_list_element_t),tag,0,0);
}
static void get_dest(const struct E12SpuJob *j,const struct E12Slot *p,unsigned tag){
#if defined(EPIC12_SPU_OPAQUE_NO_DEST)
 if(!needs_destination(j))return;
#endif
 mfc_getl(p->dest,0,p->dst,j->height*sizeof(mfc_list_element_t),tag,0,0);
}
static unsigned execute_pipelined_range(unsigned start,unsigned end){
 struct E12Slot slots[2];unsigned i,slot=0,ready=0,result;
 unsigned put_pending[2]={0,0};
 for(i=start;i<end;++i){
  const struct E12SpuJob *current=&batch_jobs[i];
  if(e12_job_bytes(current)>E12_SPU_SCRATCH/2){
   if(ready)return 7;
   if(put_pending[0]){wait_tag(0);put_pending[0]=0;}
   if(put_pending[1]){wait_tag(1);put_pending[1]=0;}
   job=*current;result=execute();if(result)return result;
  }else{
   if(!ready){
    if(put_pending[slot]){wait_tag(slot);put_pending[slot]=0;}
    result=prepare_slot(current,slot,&slots[slot]);if(result)return result;
    get_source(current,&slots[slot],slot);get_dest(current,&slots[slot],slot);
   }else if(ready==1)get_dest(current,&slots[slot],slot);
   /* Charge only the exposed GET wait. Lookahead can overlap pixel work. */
   E12_MARK(get_wait_begin);
   wait_tag(slot);
   E12_ADD(0,get_wait_begin);
   unsigned next_ready=0;
   if(i+1<end){unsigned reason=e12_pipeline_reason(current,&batch_jobs[i+1]);
    if(reason==0 || reason==3){
     if(put_pending[slot^1]){wait_tag(slot^1);put_pending[slot^1]=0;}
     result=prepare_slot(&batch_jobs[i+1],slot^1,&slots[slot^1]);if(result)return result;
     get_source(&batch_jobs[i+1],&slots[slot^1],slot^1);next_ready=1;
     if(reason==0){get_dest(&batch_jobs[i+1],&slots[slot^1],slot^1);next_ready=2;}
    }
   }
   E12_MARK(pixel_begin);
   job=*current;job.vector_pixels=job.scalar_pixels=0;
#if EPIC12_SPU_MASKED_ROWS
   if(is_plain_job()){
    pixels_plain(slots[slot].source,slots[slot].dest,slots[slot].ss,slots[slot].ds);
   }else
#endif
   {
#if EPIC12_SPU_LUT
    set_luts();
#endif
    pixels(slots[slot].source,slots[slot].dest,slots[slot].ss,slots[slot].ds);
   }
   E12_ADD(1,pixel_begin);
   E12_MARK(put_begin);
   mfc_putl(slots[slot].dest,0,slots[slot].dst,job.height*sizeof(mfc_list_element_t),slot,0,0);
   if(next_ready==2){
    put_pending[slot]=1;
   }else{
    wait_tag(slot);put_pending[slot]=0;
   }
   E12_ADD(2,put_begin);
   ready=next_ready;slot^=1;
  }
  ++batch.completed;batch.vector_pixels+=job.vector_pixels;batch.scalar_pixels+=job.scalar_pixels;
 }
 if(put_pending[0])wait_tag(0);
 if(put_pending[1])wait_tag(1);
 return 0;
}
static unsigned execute_pipelined(void){
 return execute_pipelined_range(0,batch.count);
}
#endif
#if EPIC12_SPU_TILE_CACHE
#if !EPIC12_SPU_PIPELINE || !EPIC12_SPU_BATCH
#error Tile reuse requires the validated batch/pipeline fallback
#endif
#include "epic12_spu_tile_gate.h"
#if EPIC12_SPU_TILE_PREFETCH
struct E12TileSlice {unsigned index,lo,height,stride;};
/* Build the next intersecting slice without changing the live pixel job/LUT.
 * The source read cannot alias any tile destination by whole-batch admission. */
static unsigned tile_source_get_range(unsigned *cursor,unsigned end,unsigned sy,unsigned height,
 unsigned slot,unsigned span,struct E12TileSlice *slice){
 while(*cursor<end){unsigned i=(*cursor)++;const struct E12SpuJob *j=&batch_jobs[i];
  unsigned lo=j->reserved[1],hi=lo+j->height,y;
  if(lo<sy)lo=sy;if(hi>sy+height)hi=sy+height;if(lo>=hi)continue;
  unsigned skip=lo-j->reserved[1],n=hi-lo,ss=(j->src_offset+2*j->width+15)&~15u;
  mfc_list_element_t *list=slot?next_src_list:src_list;
  for(y=0;y<n;++y){unsigned row=(j->flags&E12_SPU_FLIPY)?j->height-1-(skip+y):skip+y;
   list[y].notify=0;list[y].size=ss;list[y].eal=row_ea[(j->reserved[0]+row)&4095]+j->src_ea;
  }
  slice->index=i;slice->lo=lo;slice->height=n;slice->stride=ss;
  mfc_getl(scratch+slot*span+E12_SPU_PREFIX,0,list,n*sizeof(mfc_list_element_t),slot,0,0);return 1;
 }
 return 0;
}
static unsigned execute_tiled_prefetched_range(const struct E12TileBounds *b,unsigned span,unsigned start,unsigned end){
 unsigned ty,y;unsigned char *dest=scratch+2*span;
 for(ty=0;ty<b->height;ty+=32){unsigned th=b->height-ty;if(th>32)th=32;
  unsigned sy=b->y+ty,cursor=start,slot=0,ready;struct E12TileSlice slices[2];
  for(y=0;y<th;++y){dst_list[y].notify=0;dst_list[y].size=b->width;dst_list[y].eal=row_ea[sy+y]+b->x;}
  mfc_getl(dest,0,dst_list,th*sizeof(mfc_list_element_t),0,0,0);wait_tag(0);
  ready=tile_source_get_range(&cursor,end,sy,th,slot,span,&slices[slot]);
  while(ready){struct E12TileSlice *cur=&slices[slot];
   wait_tag(slot);
   unsigned next=tile_source_get_range(&cursor,end,sy,th,slot^1,span,&slices[slot^1]);
   job=batch_jobs[cur->index];job.height=cur->height;job.vector_pixels=job.scalar_pixels=0;
#if EPIC12_SPU_MASKED_ROWS
   if(is_plain_job()){
    pixels_plain(scratch+slot*span+E12_SPU_PREFIX,
      dest+(cur->lo-sy)*b->width+job.dst_ea-b->x,cur->stride,b->width);
   }else
#endif
   {
#if EPIC12_SPU_LUT
    set_luts();
#endif
    pixels(scratch+slot*span+E12_SPU_PREFIX,
      dest+(cur->lo-sy)*b->width+job.dst_ea-b->x,cur->stride,b->width);
   }
   batch.vector_pixels+=job.vector_pixels;batch.scalar_pixels+=job.scalar_pixels;
   slot^=1;ready=next;
  }
  mfc_putl(dest,0,dst_list,th*sizeof(mfc_list_element_t),0,0,0);wait_tag(0);
 }
 batch.completed+=(end-start);return 0;
}
static unsigned execute_tiled_prefetched(const struct E12TileBounds *b,unsigned span){
 return execute_tiled_prefetched_range(b,span,0,batch.count);
}
#endif
static unsigned execute_tiled_range(const struct E12TileBounds *b,unsigned start,unsigned end){
 unsigned ty,i,y;
 unsigned char *source=scratch+E12_SPU_PREFIX,*dest=scratch+E12_SLOT_SPAN+E12_SPU_PREFIX;
 for(y=0;y<b->height;++y){unsigned ea=row_ea[b->y+y];
  if(!ea || (ea&15u) || ea>0xffffbfffu)return 5;
 }
#if EPIC12_SPU_TILE_PREFETCH
 {unsigned max_ss=0;
  for(i=start;i<end;++i){unsigned ss=(batch_jobs[i].src_offset+2*batch_jobs[i].width+15)&~15u;if(ss>max_ss)max_ss=ss;}
  unsigned span=max_ss*32+E12_SPU_PREFIX+32;
  if(2*span+b->width*32<=E12_SPU_SCRATCH){
   if(start==0 && end==batch.count)return execute_tiled_prefetched(b,span);
   return execute_tiled_prefetched_range(b,span,start,end);
  }
 }
#endif
 for(ty=0;ty<b->height;ty+=32){unsigned th=b->height-ty;if(th>32)th=32;
  for(y=0;y<th;++y){dst_list[y].notify=0;dst_list[y].size=b->width;dst_list[y].eal=row_ea[b->y+ty+y]+b->x;}
  mfc_getl(dest,0,dst_list,th*sizeof(mfc_list_element_t),0,0,0);wait_tag(0);
  for(i=start;i<end;++i){const struct E12SpuJob *j=&batch_jobs[i];
   unsigned lo=j->reserved[1],hi=lo+j->height,strip_y=b->y+ty;
   if(lo<strip_y)lo=strip_y;if(hi>strip_y+th)hi=strip_y+th;if(lo>=hi)continue;
   unsigned skip=lo-j->reserved[1],n=hi-lo,ss=(j->src_offset+2*j->width+15)&~15u;
   job=*j;job.height=n;job.vector_pixels=job.scalar_pixels=0;
   for(y=0;y<n;++y){unsigned sy=(j->flags&E12_SPU_FLIPY)?j->height-1-(skip+y):skip+y;
    src_list[y].notify=0;src_list[y].size=ss;src_list[y].eal=row_ea[(j->reserved[0]+sy)&4095]+j->src_ea;
   }
   mfc_getl(source,0,src_list,n*sizeof(mfc_list_element_t),0,0,0);wait_tag(0);
#if EPIC12_SPU_LUT
   set_luts();
#endif
   pixels(source,dest+(lo-strip_y)*b->width+j->dst_ea-b->x,ss,b->width);
   batch.vector_pixels+=job.vector_pixels;batch.scalar_pixels+=job.scalar_pixels;
  }
  mfc_putl(dest,0,dst_list,th*sizeof(mfc_list_element_t),0,0,0);wait_tag(0);
 }
 batch.completed+=(end-start);return 0;
}
static unsigned execute_tiled(const struct E12TileBounds *b){
 return execute_tiled_range(b,0,batch.count);
}
#endif
#if EPIC12_SPU_BATCH && EPIC12_SPU_SPARSE
#include "epic12_spu_sparse.h"
#endif
#if EPIC12_SPU_BATCH
static unsigned execute_batch(void){
 unsigned i,off,bytes;
 E12_MARK(metadata_begin);
 if(batch.magic!=E12_SPU_BATCH_MAGIC || !batch.count || batch.count>E12_SPU_BATCH_CAP ||
    !batch.jobs_ea || !batch.rows_ea || ((batch.jobs_ea|batch.rows_ea)&127u))return 3;
 bytes=batch.count*sizeof(struct E12SpuJob);
 for(off=0;off<bytes;off+=16384){unsigned n=bytes-off;if(n>16384)n=16384;
  mfc_get((unsigned char *)batch_jobs+off,batch.jobs_ea+off,n,0,0,0);}
#if defined(EPIC12_SPU_CACHE_ROW_MAP)
 static unsigned cached_rows_ea, cached_epoch, cached_rows_valid;
 const unsigned epoch=batch.reserved[E12_SPU_ROW_MAP_EPOCH];
 if(!epoch || batch.rows_ea!=cached_rows_ea || epoch!=cached_epoch){
  mfc_get(row_ea,batch.rows_ea,sizeof(row_ea),0,0,0);
  cached_rows_ea=batch.rows_ea;
  cached_epoch=epoch;
  cached_rows_valid=0;
 }
#else
 mfc_get(row_ea,batch.rows_ea,sizeof(row_ea),0,0,0);
#endif
 wait_tag(0);
#if defined(EPIC12_SPU_CACHE_ROW_MAP)
 if(epoch && !cached_rows_valid){
  unsigned y;
  for(y=0;y<E12_SPU_VRAM_ROWS;++y){
   unsigned a=row_ea[y];
   if(!a || (a&15u) || a>0xffffbfffu)break;
  }
  cached_rows_valid=(y==E12_SPU_VRAM_ROWS);
 }
#endif
#if EPIC12_SPU_MULTI_BAND
 {const unsigned band_y0=batch.reserved[18],band_y1=batch.reserved[19];
  if(band_y1>band_y0){unsigned out=0;
   for(i=0;i<batch.count;++i){struct E12SpuJob *j=&batch_jobs[i];
    const unsigned jy0=j->reserved[1],jy1=jy0+j->height;
    const unsigned lo=jy0>band_y0?jy0:band_y0,hi=jy1<band_y1?jy1:band_y1;
    if(lo>=hi)continue;
    const unsigned skip=lo-jy0,new_h=hi-lo;
    if(new_h!=j->height){
     const unsigned source_start=(j->flags&E12_SPU_FLIPY)?(j->height-skip-new_h):skip;
     j->reserved[0]=(j->reserved[0]+source_start)&4095u;
     j->reserved[1]=lo;
     j->height=new_h;
    }
    if(out!=i)batch_jobs[out]=*j;
    ++out;
   }
   batch.count=out;
   if(!out){batch.completed=0;return 0;}
  }
 }
#endif
 /* Validate all row/offset accesses before any command writes VRAM. */
 for(i=0;i<batch.count;++i){struct E12SpuJob *j=&batch_jobs[i];unsigned y;
  if(j->reserved[0]>=4096 || j->reserved[1]>=4096 || j->height>256 ||
     j->reserved[1]+j->height>4096 || j->width>8192 || j->repeat!=1 || (j->flags&~15u) ||
     j->src_ea+j->src_offset+2*j->width>16384 || j->dst_ea+j->dst_offset+2*j->width>16384)return 4;
#if defined(EPIC12_SPU_CACHE_ROW_MAP)
  if(!epoch || !cached_rows_valid)
#endif
  for(y=0;y<j->height;++y){unsigned a=row_ea[(j->reserved[0]+y)&4095],b=row_ea[j->reserved[1]+y];
   if(!a || !b || ((a|b)&15u) || a>0xffffbfffu || b>0xffffbfffu)return 5;}
 }
 E12_ADD(4,metadata_begin);
 batch.completed=batch.vector_pixels=batch.scalar_pixels=0;
#if EPIC12_SPU_SPARSE
 if(execute_sparse())return 0;
#endif
#if EPIC12_SPU_TILE_CACHE
 {struct E12TileBounds bounds;
  if(e12_tile_admit(batch_jobs,batch.count,&bounds))return execute_tiled(&bounds);
 }
#endif
#if EPIC12_SPU_PIPELINE
 return execute_pipelined();
#else
#if EPIC12_SPU_INTERNAL_PROFILE
 pipeline_prev=pipeline_next=previous_compute=0;
#endif
 for(i=0;i<batch.count;++i){unsigned result;job=batch_jobs[i];
#if EPIC12_SPU_INTERNAL_PROFILE
  pipeline_prev=pipeline_next;pipeline_next=0;
  if(i+1<batch.count){unsigned reason=e12_pipeline_reason(&batch_jobs[i],&batch_jobs[i+1]);
   ++batch.reserved[9];
   if(!reason){pipeline_next=1;++batch.reserved[8];batch.reserved[10]+=e12_job_bytes(&batch_jobs[i+1]);}
   else ++batch.reserved[reason==1?13:(reason==2?11:12)];
  }
#endif
  result=execute();if(result)return result;
  ++batch.completed;batch.vector_pixels+=job.vector_pixels;batch.scalar_pixels+=job.scalar_pixels;}
 return 0;
#endif
}
#endif
#if EPIC12_SPU_BELL && EPIC12_SPU_BATCH
#define E12_BELL_DEC_TICKS 79800u /* ~1 ms fallback wake @ 79.8 MHz SPU timebase */
static struct E12SpuBell bell_ls __attribute__((aligned(128)));
static struct E12SpuEcho echo_ls __attribute__((aligned(128)));
static inline void bell_echo_put(uint64_t echo_ea){
 mfc_putf(&echo_ls,echo_ea,sizeof(echo_ls),0,0,0);
 wait_tag(0);
}
#endif
int main(uint64_t arg1,uint64_t arg2,uint64_t arg3,uint64_t arg4){
 (void)arg3;(void)arg4;
#if EPIC12_SPU_LUT
 init_luts();
#endif
#if EPIC12_SPU_BELL && EPIC12_SPU_BATCH
 const uint64_t bell_ea=arg1,echo_ea=arg2;
 uint32_t last_seq=0;
 for(unsigned i=0;i<17;++i)echo_ls.profile[i]=0;
 echo_ls.state=E12_BELL_RUNNING;
 echo_ls.seq=0;echo_ls.status=0;echo_ls.completed=0;
 echo_ls.vector_pixels=0;echo_ls.scalar_pixels=0;
 bell_echo_put(echo_ea);
 spu_write_event_mask(MFC_LLR_LOST_EVENT|MFC_DECREMENTER_EVENT);
 spu_write_event_ack(MFC_LLR_LOST_EVENT|MFC_DECREMENTER_EVENT);
 spu_write_decrementer(E12_BELL_DEC_TICKS);
 for(;;){
  mfc_getllar(&bell_ls,bell_ea,0,0);
  (void)mfc_read_atomic_status();
  if(bell_ls.quit)break;
  if(bell_ls.seq==last_seq){
   uint32_t ev=spu_read_event_status();
   spu_write_event_ack(ev);
   if(ev&MFC_DECREMENTER_EVENT)spu_write_decrementer(E12_BELL_DEC_TICKS);
   continue;
  }
#if EPIC12_SPU_INTERNAL_PROFILE
  spu_write_decrementer(0xffffffffu);
  E12_MARK(service_begin);
  for(unsigned i=0;i<17;++i)batch.reserved[i]=0;
#endif
  batch.magic=bell_ls.magic;
  batch.sequence=bell_ls.seq;
  batch.count=bell_ls.count;
  batch.jobs_ea=bell_ls.jobs_ea;
  batch.rows_ea=bell_ls.rows_ea;
  batch.reserved[E12_SPU_ROW_MAP_EPOCH]=bell_ls.row_map_epoch;
  batch.reserved[18]=bell_ls.band_y0;
  batch.reserved[19]=bell_ls.band_y1;
  uint32_t st=execute_batch();
#if EPIC12_SPU_INTERNAL_PROFILE
  E12_ADD(5,service_begin);
  for(unsigned i=0;i<17;++i)echo_ls.profile[i]=batch.reserved[i];
#endif
  last_seq=bell_ls.seq;
  echo_ls.state=E12_BELL_RUNNING;
  echo_ls.status=st;
  echo_ls.completed=batch.completed;
  echo_ls.vector_pixels=batch.vector_pixels;
  echo_ls.scalar_pixels=batch.scalar_pixels;
  echo_ls.seq=last_seq;
  bell_echo_put(echo_ea);
  if(spu_stat_event_status()){
   uint32_t stale=spu_read_event_status();
   spu_write_event_ack(stale);
  }
  spu_write_decrementer(E12_BELL_DEC_TICKS);
 }
 echo_ls.state=E12_BELL_EXITED;
 bell_echo_put(echo_ea);
 sys_spu_thread_exit(0);return 0;
#else
 (void)arg2;
#if EPIC12_SPU_INTERNAL_PROFILE
 spu_write_decrementer(0xffffffffu);
#endif
 for(;;){unsigned signal=spu_readch(SPU_RdSigNotify1);if(!signal)break;
#if EPIC12_SPU_BATCH
  E12_MARK(service_begin);
  mfc_get(&batch,arg1,sizeof(batch),0,0,0);wait_tag(0);
#if EPIC12_SPU_INTERNAL_PROFILE
  for(unsigned i=0;i<17;++i)batch.reserved[i]=0;
#endif
  batch.status=execute_batch();
  E12_ADD(5,service_begin);
  mfc_put(&batch,arg1,sizeof(batch),0,0,0);wait_tag(0);
  sys_spu_thread_send_event(E12_SPU_EVENT_PORT,batch.sequence,batch.status);
#else
  mfc_get(&job,arg1,sizeof(job),0,0,0);wait_tag(0);
  job.status=execute();
  mfc_put(&job,arg1,sizeof(job),0,0,0);wait_tag(0);
  sys_spu_thread_send_event(E12_SPU_EVENT_PORT,job.sequence,job.status);
#endif
 }
 sys_spu_thread_exit(0);return 0;
#endif
}
