/* Ordered real-VRAM SPU batches. Shadow first; replacement explicitly opt-in. */
#ifndef EPIC12_SPU_BATCH_PPU_H
#define EPIC12_SPU_BATCH_PPU_H
#include <sys/spu_image.h>
#include <sys/spu_thread.h>
#include <sys/spu_thread_group.h>
#include <sys/spu_utility.h>
#include <sys/event.h>
#include <sys/sys_time.h>
#include <sys/process.h>
#include "spu/epic12_spu_batch_protocol.h"
#include "epic12_spu_image.h"
#if EPIC12_SPU_PROFILE
#include "epic12_spu_profile.h"
#endif
#if EPIC12_SPU_TILE_PROFILE
#include "epic12_spu_tile_profile.h"
#endif
#if EPIC12_RSX_EXACT
#error SPU shadow batches and RSX replacement must not be enabled together
#endif
#ifndef EPIC12_SPU_BATCH_REPLACE
#define EPIC12_SPU_BATCH_REPLACE 0
#endif
#ifndef EPIC12_SPU_MULTI_WORKERS
#define EPIC12_SPU_MULTI_WORKERS 1
#endif
#if EPIC12_SPU_SLAB_ADMISSION
#include "epic12_spu_slab_admission.h"
#if EPIC12_SLAB_LINES != 32 || EPIC12_LINE_WIDTH != 8192 || EPIC12_TOTAL_LINES != 4096
#error Slab admission must be reviewed for the new EPIC12 VRAM layout
#endif
static unsigned long long e12_admission_old_rows,e12_admission_new_rows;
static unsigned long long e12_admission_old_union,e12_admission_new_union;
struct E12SlabRows {
 bool source_aligned(unsigned y){
#if !EPIC12_SPU_BATCH_REPLACE
  ++e12_admission_new_rows;
#endif
  return !((uintptr_t)epic12_get_read_row(y)&15u);
 }
 bool destination_valid(unsigned y){
#if !EPIC12_SPU_BATCH_REPLACE
  ++e12_admission_new_rows;
#endif
  return epic12_slabs[y/32] && !((uintptr_t)epic12_get_read_row(y)&15u);
 }
 bool present(unsigned y){
#if !EPIC12_SPU_BATCH_REPLACE
  ++e12_admission_new_union;
#endif
  return epic12_slabs[y/32]!=0;
 }
};
#if defined(EPIC12_FULL_SLAB_FAST_PATH) && defined(EPIC12_CACHE_SPU_ROWS) && EPIC12_SPU_BATCH_REPLACE
static bool e12_all_slabs_aligned()
{
 static unsigned generation;
 static bool ready;
 if(generation!=epic12_row_generation){
  generation=epic12_row_generation;
  ready=true;
  for(unsigned i=0;i<EPIC12_SLAB_COUNT;++i){
   if(!epic12_slabs[i] || ((uintptr_t)epic12_slabs[i]&15u)){
    ready=false;
    break;
   }
  }
 }
 return ready;
}
#endif
#endif
#if EPIC12_SPU_E13Q
#if !EPIC12_SPU_BATCH_REPLACE || !defined(EPIC12_CACHE_SPU_ROWS) || E12_SPU_BATCH_CAP != 304
#error Three-lane draw requires the 304-job cached-row replacement path
#endif
#include "e13q-live-ppu.h"
#include "e13q-live-image.h"
static E13qLivePpu e13q_runtime;
#endif
extern unsigned long long epic12_blit_pixels;
static void gfx_draw(UINT32 *addr);
static inline int e12_min(int a,int b){return a<b?a:b;}
static inline int e12_max(int a,int b){return a>b?a:b;}
#if EPIC12_SPU_MULTI_WORKERS > 1
static E12SpuBatch e12_batches[EPIC12_SPU_MULTI_WORKERS] __attribute__((aligned(128)));
#define e12_batch (e12_batches[0])
#else
static E12SpuBatch e12_batch;
#endif
#if EPIC12_SPU_BATCH_REPLACE
static E12SpuJob e12_jobs_buf[2][E12_SPU_BATCH_CAP] __attribute__((aligned(128)));
#define e12_jobs (e12_jobs_buf[e12_runtime.active_buf])
#else
static E12SpuJob e12_jobs[E12_SPU_BATCH_CAP];
#endif
static uint32_t e12_rows[E12_SPU_VRAM_ROWS] __attribute__((aligned(128)));
#if !EPIC12_SPU_BATCH_REPLACE
struct E12Replay { UINT32 address; rectangle clip; unsigned full_pixels; };
static E12Replay e12_replays[E12_SPU_BATCH_CAP];
static UINT16 e12_before[512*512] __attribute__((aligned(128)));
static UINT16 e12_after[512*512] __attribute__((aligned(128)));
#endif
struct E12BatchRuntime {
 sys_spu_image_t image;sys_spu_thread_group_t group;sys_spu_thread_t thread;sys_event_queue_t queue;
#if EPIC12_SPU_MULTI_WORKERS > 1
 sys_spu_thread_t threads[EPIC12_SPU_MULTI_WORKERS];
 bool connected_multi[EPIC12_SPU_MULTI_WORKERS];
#endif
 bool image_ok,group_ok,queue_ok,connected,started,ready,replaying;
 unsigned count,sequence,batches,multi_batches,skip_small,skip_overlap,accepted,fallbacks,failed;
 unsigned active_buf,inflight_workers,inflight_seq,inflight_count;
 unsigned long long compared,mismatches,spu_us,vector_pixels,scalar_pixels;
 unsigned long long batch_full_pixels,batch_blit_delay;
 int x0,y0,x1,y1;
 FILE *log;
 static void fence(){__asm__ __volatile__("sync":::"memory");}
 void wait_inflight(){
  if(!inflight_workers)return;
#if EPIC12_SPU_PROFILE
  E12ProfileScope wait_scope(3);
#endif
  int rc=0;sys_event_t event;
  for(unsigned w=0;w<inflight_workers;++w){
   int rrc=sys_event_queue_receive(queue,&event,5000000);
   if(rrc || (event.data2&0xffffffu)!=inflight_seq ||
      (event.data2>>32)!=E12_SPU_EVENT_PORT || event.data3!=0){rc=rrc?rrc:-1;}
  }
  fence();
  bool good=(!rc);
  if(good){
#if EPIC12_SPU_MULTI_WORKERS > 1
   if(inflight_workers>1){
    for(unsigned w=0;w<inflight_workers;++w){
     if(e12_batches[w].status!=0){good=false;break;}
     vector_pixels+=e12_batches[w].vector_pixels;
     scalar_pixels+=e12_batches[w].scalar_pixels;
    }
   }else{
    good=(e12_batch.status==0 && e12_batch.completed==inflight_count);
    vector_pixels+=e12_batch.vector_pixels;
    scalar_pixels+=e12_batch.scalar_pixels;
   }
#else
   good=(e12_batch.status==0 && e12_batch.completed==inflight_count);
   vector_pixels+=e12_batch.vector_pixels;
   scalar_pixels+=e12_batch.scalar_pixels;
#endif
  }
  if(!good){
   ++failed;
   if(log){fprintf(log,"batch_failed=%u rc=%08x status=%u completed=%u/%u\n",inflight_seq,rc,e12_batch.status,e12_batch.completed,inflight_count);fflush(log);}
   inflight_workers=0;
   shutdown();
   sys_process_exit(1);
  }
#if EPIC12_SPU_PROFILE && EPIC12_SPU_INTERNAL_PROFILE
  if(e12_profile_row)for(unsigned i=0;i<17;++i)e12_profile_row->spu[i]+=e12_batch.reserved[i];
#endif
  inflight_workers=0;
 }
 void shutdown(){
  wait_inflight();
  ready=false;
#if EPIC12_SPU_E13Q
  e13q_runtime.stop();
#endif
  /* Do not touch/free VRAM while DMA ownership is uncertain. Process exit lets
   * the kernel revoke SPU ownership; a live timed-out group cannot fall back. */
  if(started){int rc=sys_spu_thread_group_terminate(group,0);int cause=0,status=0;
   if(!rc)rc=sys_spu_thread_group_join(group,&cause,&status);
   if(log){fprintf(log,"stop rc=%08x cause=%d status=%d\n",rc,cause,status);fflush(log);}
   if(rc)sys_process_exit(1);started=false;
  }
#if EPIC12_SPU_MULTI_WORKERS > 1
  for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
   if(connected_multi[w]){sys_spu_thread_disconnect_event(threads[w],SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected_multi[w]=false;}
  }
  connected=false;
#else
  if(connected){sys_spu_thread_disconnect_event(thread,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected=false;}
#endif
  if(group_ok){int rc=sys_spu_thread_group_destroy(group);if(log)fprintf(log,"group_destroy=%08x\n",rc);if(rc)sys_process_exit(1);group_ok=false;}
  if(image_ok){int rc=sys_spu_image_close(&image);if(log)fprintf(log,"image_close=%08x\n",rc);image_ok=false;}
  if(queue_ok){int rc=sys_event_queue_destroy(queue,0);if(log)fprintf(log,"queue_destroy=%08x\n",rc);queue_ok=false;}
 }
 bool init(){
  log=fopen("/dev_hdd0/tmp/epic12_spu_batch.log","w");
  if(log){fprintf(log,"stage31 ordered SPU batch; replace=%u image=%u\n",(unsigned)EPIC12_SPU_BATCH_REPLACE,(unsigned)sizeof(e12_spu_image));fflush(log);}
  int rc=sys_spu_image_import(&image,e12_spu_image,SYS_SPU_IMAGE_DIRECT);if(rc)return init_fail(rc);image_ok=true;
  sys_spu_thread_group_attribute_t ga;sys_spu_thread_group_attribute_initialize(ga);sys_spu_thread_group_attribute_name(ga,"epic12-batch");
#if EPIC12_SPU_MULTI_WORKERS > 1
  rc=sys_spu_thread_group_create(&group,EPIC12_SPU_MULTI_WORKERS,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attribute_t qa;sys_event_queue_attribute_initialize(qa);qa.attr_protocol=SYS_SYNC_PRIORITY;qa.type=SYS_PPU_QUEUE;
  rc=sys_event_queue_create(&queue,&qa,SYS_EVENT_QUEUE_LOCAL,8);if(rc)return init_fail(rc);queue_ok=true;
  for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
   char tname[32];snprintf(tname,sizeof(tname),"epic12-batch-%u",w);
   sys_spu_thread_attribute_t ta;sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,tname);
   sys_spu_thread_argument_t args;sys_spu_thread_argument_initialize(args);args.arg1=(uint64_t)(uintptr_t)&e12_batches[w];
   rc=sys_spu_thread_initialize(&threads[w],group,w,&image,&ta,&args);if(rc)return init_fail(rc);
   rc=sys_spu_thread_connect_event(threads[w],queue,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);
   connected_multi[w]=true;
  }
  thread=threads[0];connected=true;
#else
  rc=sys_spu_thread_group_create(&group,1,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attribute_t qa;sys_event_queue_attribute_initialize(qa);qa.attr_protocol=SYS_SYNC_PRIORITY;qa.type=SYS_PPU_QUEUE;
  rc=sys_event_queue_create(&queue,&qa,SYS_EVENT_QUEUE_LOCAL,4);if(rc)return init_fail(rc);queue_ok=true;
  sys_spu_thread_attribute_t ta;sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,"epic12-batch");
  sys_spu_thread_argument_t args;sys_spu_thread_argument_initialize(args);args.arg1=(uint64_t)(uintptr_t)&e12_batch;
  rc=sys_spu_thread_initialize(&thread,group,0,&image,&ta,&args);if(rc)return init_fail(rc);
  rc=sys_spu_thread_connect_event(thread,queue,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);connected=true;
#endif
  rc=sys_spu_thread_group_start(group);if(rc)return init_fail(rc);started=ready=true;
#if EPIC12_SPU_E13Q
  const bool triple_ready=e13q_runtime.start(e13q_live_image);
  if(log)fprintf(log,"three_ready=%u\n",(unsigned)triple_ready);
#endif
  if(log){fprintf(log,"ready=1\n");fflush(log);}return true;
 }
 bool init_fail(int rc){if(log){fprintf(log,"init_failed=%08x\n",rc);fflush(log);}shutdown();return false;}
 void finish(){
  shutdown();
#if EPIC12_SPU_TILE_PROFILE
  e12_tile_dump();
#endif
#if EPIC12_SPU_SLAB_ADMISSION && !EPIC12_SPU_BATCH_REPLACE
  if(log)fprintf(log,"admission old_rows=%llu new_rows=%llu old_union=%llu new_union=%llu mismatches=0\n",e12_admission_old_rows,e12_admission_new_rows,e12_admission_old_union,e12_admission_new_union);
#endif
#if EPIC12_SPU_E13Q
  if(log)fprintf(log,"three_batches=%u three_jobs=%u three_checks=%llu three_schedule_ticks=%llu three_draw_ticks=%llu\n",
     e13q_runtime.batches,e13q_runtime.jobs_processed,(unsigned long long)e13q_runtime.checks,
     (unsigned long long)e13q_runtime.schedule_ticks,(unsigned long long)e13q_runtime.draw_ticks);
#endif
  if(log){fprintf(log,"finished batches=%u multi=%u skip_small=%u skip_ov=%u accepted=%u fallbacks=%u failed=%u compared=%llu mismatches=%llu spu_us=%llu vec=%llu scalar=%llu\n",
    batches,multi_batches,skip_small,skip_overlap,accepted,fallbacks,failed,compared,mismatches,spu_us,vector_pixels,scalar_pixels);fclose(log);log=0;}
 }
};
static E12BatchRuntime e12_runtime;
static void epic12_spu_batch_flush(unsigned reason=9){
 (void)reason;
 E12BatchRuntime &r=e12_runtime;if(r.replaying || !r.count)return;
 #if EPIC12_SPU_PROFILE
 E12ProfileScope flush_scope(2);e12_profile_flush(reason,r.count);
#endif
 const unsigned count=r.count;const unsigned width=r.x1-r.x0+1,height=r.y1-r.y0+1;
#if EPIC12_SPU_TILE_PROFILE
 e12_tile_count(e12_jobs,count,r.x0,r.y0,r.x1,r.y1);
#endif
#if !EPIC12_SPU_BATCH_REPLACE
 for(unsigned y=0;y<height;++y)memcpy(e12_before+y*width,epic12_get_read_row(r.y0+y)+r.x0,width*2);
#endif
#if EPIC12_SPU_BATCH_REPLACE && !EPIC12_SPU_E13Q
 r.wait_inflight();
#endif
#if defined(EPIC12_CACHE_SPU_ROWS)
 static unsigned mapped_generation;
 // Both the row map and the cached DMA table remain stable until the SPU
 // acknowledges this batch. Slab allocation and VRAM initialization invalidate it.
 if (mapped_generation != epic12_row_generation) {
  mapped_generation = epic12_row_generation;
  for (unsigned y = 0; y < EPIC12_TOTAL_LINES; ++y)
   e12_rows[y] = (uint32_t)(uintptr_t)epic12_get_read_row(y);
 }
#else
 for(unsigned y=0;y<4096;++y)e12_rows[y]=(uint32_t)(uintptr_t)epic12_get_read_row(y);
#endif
 memset(&e12_batch,0,sizeof(e12_batch));e12_batch.magic=E12_SPU_BATCH_MAGIC;
 e12_batch.sequence=++r.sequence;e12_batch.count=count;e12_batch.jobs_ea=(uint32_t)(uintptr_t)e12_jobs;
 e12_batch.rows_ea=(uint32_t)(uintptr_t)e12_rows;e12_batch.status=0xffffffffu;
#if defined(EPIC12_CACHE_SPU_ROWS)
 e12_batch.reserved[E12_SPU_ROW_MAP_EPOCH]=mapped_generation;
#endif
#if !(EPIC12_SPU_MULTI_WORKERS > 1 && !EPIC12_SPU_E13Q)
 E12BatchRuntime::fence();
#endif
#if !EPIC12_SPU_BATCH_REPLACE
 uint64_t begin=sys_time_get_system_time();
#endif
 int rc=0;sys_event_t event;
#if EPIC12_SPU_E13Q
 const bool used_three=e13q_runtime.draw(e12_batch,e12_jobs,e12_rows,mapped_generation);
#else
 const bool used_three=false;
#endif
#if EPIC12_SPU_BATCH_REPLACE && !EPIC12_SPU_E13Q
 (void)event;
 epic12_blit_pixels+=r.batch_full_pixels;
 epic12_device_blit_delay+=r.batch_blit_delay;
 r.batch_full_pixels=0;
 r.batch_blit_delay=0;
 unsigned workers_used=1;
#if EPIC12_SPU_MULTI_WORKERS > 1
 bool use_multi = (count >= 12 && height >= 12);
 unsigned row_buckets[32] = {0};
 unsigned total_work = 0;
 if(!use_multi){++r.skip_small;}
 if(use_multi){
  const unsigned ry0=(unsigned)r.y0;
  const uint32_t inv_h=(32u<<16)/height;
  uint16_t dst_end_b[E12_SPU_BATCH_CAP];
  uint64_t written_x_mask=0;
  for(unsigned i=0;i<count;++i){
   const E12SpuJob &j=e12_jobs[i];
   const unsigned ss=(j.src_offset+2u*j.width+15u)&~15u;
   const unsigned sx0_b=j.src_ea, sx1_b=sx0_b+ss;
   const unsigned sb0=sx0_b>>8, sb1=(sx1_b-1u)>>8;
   const uint64_t smask=((sb1-sb0)>=63)?~0ULL:(((1ULL<<(sb1-sb0+1))-1ULL)<<sb0);
   if(written_x_mask & smask){
    const unsigned sy0=j.reserved[0];
    const unsigned first=(sy0+j.height>4096)?(4096-sy0):j.height;
    const unsigned sy1=sy0+first;
    const unsigned wrap_h=(first<j.height)?(j.height-first):0;
    for(unsigned p=0;p<i;++p){
     const E12SpuJob &prev=e12_jobs[p];
     if(sx0_b<dst_end_b[p] && sx1_b>prev.dst_ea){
      const unsigned py0=prev.reserved[1], py1=py0+prev.height;
      if((sy0<py1 && sy1>py0) || (wrap_h && py0<wrap_h)){use_multi=false;++r.skip_overlap;break;}
     }
    }
    if(!use_multi)break;
   }
   const unsigned ds=(j.dst_offset+2u*j.width+15u)&~15u;
   dst_end_b[i]=(uint16_t)(j.dst_ea+ds);
   const unsigned db0=j.dst_ea>>8, db1=(j.dst_ea+ds-1u)>>8;
   written_x_mask|=((db1-db0)>=63)?~0ULL:(((1ULL<<(db1-db0+1))-1ULL)<<db0);
   const unsigned jy0=j.reserved[1], jy1=jy0+j.height;
   const unsigned b0=(unsigned)(((jy0-ry0)*inv_h)>>16);
   const unsigned b1=(unsigned)(((jy1-1u-ry0)*inv_h)>>16);
   const unsigned w=j.width;
   for(unsigned b=b0;b<=b1;++b){row_buckets[b]+=w;}
   total_work+=w*(b1-b0+1u);
  }
 }
 if(use_multi && total_work>0){
  unsigned acc=0, s1=r.y0+height/3, s2=r.y0+(height*2)/3;
  const unsigned t1=total_work/3, t2=(total_work*2)/3;
  bool got1=false;
  for(unsigned b=0;b<32;++b){
   acc+=row_buckets[b];
   const unsigned by=r.y0+((b+1)*height)/32u;
   if(!got1 && acc>=t1 && by>(unsigned)r.y0 && by<(unsigned)r.y1){s1=by;got1=true;}
   if(got1 && acc>=t2 && by>s1 && by<=(unsigned)r.y1){s2=by;break;}
  }
  if(s1<=(unsigned)r.y0)s1=r.y0+1;
  if(s2<=s1)s2=s1+1;
  if(s2>(unsigned)r.y1)s2=r.y1;
  const unsigned bands[4]={(unsigned)r.y0,s1,s2,(unsigned)(r.y1+1)};
  workers_used=EPIC12_SPU_MULTI_WORKERS;
  ++r.multi_batches;
  for(unsigned w=0;w<workers_used;++w){
   if(w>0)e12_batches[w]=e12_batches[0];
   e12_batches[w].reserved[18]=bands[w];
   e12_batches[w].reserved[19]=bands[w+1];
  }
  E12BatchRuntime::fence();
  for(unsigned w=0;w<workers_used;++w){
   int wrc=sys_spu_thread_write_snr(r.threads[w],0,e12_batches[w].sequence);
   if(!rc && wrc)rc=wrc;
  }
 } else {
  e12_batches[0].reserved[18]=0;
  e12_batches[0].reserved[19]=0;
  E12BatchRuntime::fence();
  rc=sys_spu_thread_write_snr(r.threads[0],0,e12_batches[0].sequence);
 }
#else
 rc=sys_spu_thread_write_snr(r.thread,0,e12_batch.sequence);
#endif
 if(rc){if(r.log){fprintf(r.log,"snr_failed=%u rc=%08x\n",r.sequence,rc);fflush(r.log);}r.shutdown();sys_process_exit(1);}
 r.inflight_workers=workers_used;
 r.inflight_seq=e12_batch.sequence;
 r.inflight_count=count;
 r.active_buf^=1;
 r.count=0;++r.batches;
 if(reason!=3)r.wait_inflight();
 (void)width;(void)height;(void)used_three;
#else
 if(!used_three){
#if EPIC12_SPU_PROFILE
 E12ProfileScope wait_scope(3);
#endif
#if EPIC12_SPU_MULTI_WORKERS > 1
 bool use_multi = (count >= 12 && height >= 12);
 unsigned row_buckets[32] = {0};
 unsigned total_work = 0;
 if(!use_multi){++r.skip_small;}
 if(use_multi){
  const unsigned ry0=(unsigned)r.y0;
  const uint32_t inv_h=(32u<<16)/height;
  uint16_t dst_end_b[E12_SPU_BATCH_CAP];
  uint64_t written_x_mask=0;
  for(unsigned i=0;i<count;++i){
   const E12SpuJob &j=e12_jobs[i];
   const unsigned ss=(j.src_offset+2u*j.width+15u)&~15u;
   const unsigned sx0_b=j.src_ea, sx1_b=sx0_b+ss;
   const unsigned sb0=sx0_b>>8, sb1=(sx1_b-1u)>>8;
   const uint64_t smask=((sb1-sb0)>=63)?~0ULL:(((1ULL<<(sb1-sb0+1))-1ULL)<<sb0);
   if(written_x_mask & smask){
    const unsigned sy0=j.reserved[0];
    const unsigned first=(sy0+j.height>4096)?(4096-sy0):j.height;
    const unsigned sy1=sy0+first;
    const unsigned wrap_h=(first<j.height)?(j.height-first):0;
    for(unsigned p=0;p<i;++p){
     const E12SpuJob &prev=e12_jobs[p];
     if(sx0_b<dst_end_b[p] && sx1_b>prev.dst_ea){
      const unsigned py0=prev.reserved[1], py1=py0+prev.height;
      if((sy0<py1 && sy1>py0) || (wrap_h && py0<wrap_h)){
       use_multi=false;++r.skip_overlap;
       if(r.skip_overlap<=10 && r.log){
        fprintf(r.log,"ov#%u cnt=%u p=%u->i=%u src=[%u,%u) sy=[%u,+%u) prev_dst=[%u,%u) py=[%u,%u)\n",
         r.skip_overlap,count,p,i,sx0_b,sx1_b,sy0,j.height,prev.dst_ea,(unsigned)dst_end_b[p],py0,py1);
       }
       break;
      }
     }
    }
    if(!use_multi)break;
   }
   const unsigned ds=(j.dst_offset+2u*j.width+15u)&~15u;
   dst_end_b[i]=(uint16_t)(j.dst_ea+ds);
   const unsigned db0=j.dst_ea>>8, db1=(j.dst_ea+ds-1u)>>8;
   written_x_mask|=((db1-db0)>=63)?~0ULL:(((1ULL<<(db1-db0+1))-1ULL)<<db0);
   const unsigned jy0=j.reserved[1], jy1=jy0+j.height;
   const unsigned b0=(unsigned)(((jy0-ry0)*inv_h)>>16);
   const unsigned b1=(unsigned)(((jy1-1u-ry0)*inv_h)>>16);
   const unsigned w=j.width;
   for(unsigned b=b0;b<=b1;++b){row_buckets[b]+=w;}
   total_work+=w*(b1-b0+1u);
  }
 }
 unsigned workers_used = 1;
 if(use_multi && total_work>0){
  unsigned acc=0, s1=r.y0+height/3, s2=r.y0+(height*2)/3;
  const unsigned t1=total_work/3, t2=(total_work*2)/3;
  bool got1=false;
  for(unsigned b=0;b<32;++b){
   acc+=row_buckets[b];
   const unsigned by=r.y0+((b+1)*height)/32u;
   if(!got1 && acc>=t1 && by>(unsigned)r.y0 && by<(unsigned)r.y1){s1=by;got1=true;}
   if(got1 && acc>=t2 && by>s1 && by<=(unsigned)r.y1){s2=by;break;}
  }
  if(s1<=(unsigned)r.y0)s1=r.y0+1;
  if(s2<=s1)s2=s1+1;
  if(s2>(unsigned)r.y1)s2=r.y1;
  const unsigned bands[4]={(unsigned)r.y0,s1,s2,(unsigned)(r.y1+1)};
  workers_used=EPIC12_SPU_MULTI_WORKERS;
  ++r.multi_batches;
  for(unsigned w=0;w<workers_used;++w){
   if(w>0)e12_batches[w]=e12_batches[0];
   e12_batches[w].reserved[18]=bands[w];
   e12_batches[w].reserved[19]=bands[w+1];
  }
  E12BatchRuntime::fence();
  for(unsigned w=0;w<workers_used;++w){
   int wrc=sys_spu_thread_write_snr(r.threads[w],0,e12_batches[w].sequence);
   if(!rc && wrc)rc=wrc;
  }
  for(unsigned w=0;w<workers_used;++w){
   if(!rc){
    int rrc=sys_event_queue_receive(r.queue,&event,5000000);
    if(rrc || (event.data2&0xffffffu)!=e12_batches[0].sequence ||
       (event.data2>>32)!=E12_SPU_EVENT_PORT || event.data3!=0){rc=rrc?rrc:-1;}
   }
  }
 } else {
  e12_batches[0].reserved[18]=0;
  e12_batches[0].reserved[19]=0;
  E12BatchRuntime::fence();
  rc=sys_spu_thread_write_snr(r.threads[0],0,e12_batches[0].sequence);
  if(!rc)rc=sys_event_queue_receive(r.queue,&event,5000000);
 }
#else
 rc=sys_spu_thread_write_snr(r.thread,0,e12_batch.sequence);
 if(!rc)rc=sys_event_queue_receive(r.queue,&event,5000000);
#endif
 }
#if !EPIC12_SPU_BATCH_REPLACE
 r.spu_us+=sys_time_get_system_time()-begin;
#endif
 E12BatchRuntime::fence();
#if EPIC12_SPU_MULTI_WORKERS > 1
 bool good=used_three;
 if(!good && !rc){
  if(e12_batches[0].reserved[19]>e12_batches[0].reserved[18]){
   good=true;
   for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
    if(e12_batches[w].status!=0){good=false;break;}
    if(w>0){
     e12_batches[0].vector_pixels+=e12_batches[w].vector_pixels;
     e12_batches[0].scalar_pixels+=e12_batches[w].scalar_pixels;
    }
   }
  } else {
   good=((event.data2&0xffffffu)==e12_batch.sequence &&
    (event.data2>>32)==E12_SPU_EVENT_PORT && event.data3==0) &&
    e12_batch.status==0 && e12_batch.completed==count;
  }
 }
#else
 bool good=(used_three || (!rc && (event.data2&0xffffffu)==e12_batch.sequence &&
  (event.data2>>32)==E12_SPU_EVENT_PORT && event.data3==0)) &&
  e12_batch.status==0 && e12_batch.completed==count;
#endif
#if EPIC12_SPU_PROFILE && EPIC12_SPU_INTERNAL_PROFILE
 if(good && e12_profile_row)for(unsigned i=0;i<17;++i)e12_profile_row->spu[i]+=e12_batch.reserved[i];
#endif
 if(!good){++r.failed;if(r.log){fprintf(r.log,"batch_failed=%u rc=%08x status=%u completed=%u/%u\n",r.sequence,rc,e12_batch.status,e12_batch.completed,count);fflush(r.log);}r.shutdown();}
#if EPIC12_SPU_BATCH_REPLACE
 /* A late DMA/event error may leave a partially drawn job. Never replay over
  * unknown output. Initialization/admission failures still use the original CPU
  * path before submission; a runtime transport fault ends this test process. */
 if(!good)sys_process_exit(1);
 epic12_blit_pixels+=r.batch_full_pixels;
 epic12_device_blit_delay+=r.batch_blit_delay;
 r.batch_full_pixels=0;
 r.batch_blit_delay=0;
 r.vector_pixels+=e12_batch.vector_pixels;r.scalar_pixels+=e12_batch.scalar_pixels;
 r.count=0;++r.batches;
 (void)width;(void)height;
#else
 if(good)for(unsigned y=0;y<height;++y)memcpy(e12_after+y*width,epic12_get_read_row(r.y0+y)+r.x0,width*2);
 /* Restore all DMA-rounded destination words, including padding and untouched holes. */
 for(unsigned y=0;y<height;++y)memcpy(epic12_get_write_row(r.y0+y)+r.x0,e12_before+y*width,width*2);
 r.count=0;r.replaying=true;rectangle saved=m_clip;
 for(unsigned i=0;i<count;++i){m_clip=e12_replays[i].clip;UINT32 addr=e12_replays[i].address;gfx_draw(&addr);}
 m_clip=saved;r.replaying=false;
 unsigned long long mismatch=0;
 if(good){
  for(unsigned y=0;y<height;++y){const UINT16 *p=epic12_get_read_row(r.y0+y)+r.x0;
   for(unsigned x=0;x<width;++x)if(p[x]!=e12_after[y*width+x]){
    if(mismatch<3 && r.log)fprintf(r.log,"pixel batch=%u x=%u y=%u spu=%04x ppu=%04x\n",r.sequence,r.x0+x,r.y0+y,e12_after[y*width+x],p[x]);++mismatch;
   }
  }
  r.compared+=(unsigned long long)width*height;r.mismatches+=mismatch;
  r.vector_pixels+=e12_batch.vector_pixels;r.scalar_pixels+=e12_batch.scalar_pixels;
 }
 ++r.batches;
 if(r.log && (r.batches<=8 || !(r.batches%64) || mismatch || !good)){
  fprintf(r.log,"batch=%u jobs=%u box=%ux%u compared=%llu mismatch=%llu cumulative_spu_us=%llu\n",r.batches,count,width,height,r.compared,mismatch,r.spu_us);fflush(r.log);
 }
 if(mismatch){++r.failed;r.shutdown();} /* Leave correct PPU result and disable experiment. */
#endif
#endif
}

#if defined(EPIC12_SPU_STRIP_DRAW) && EPIC12_SPU_BATCH_REPLACE && EPIC12_SPU_SLAB_ADMISSION
static bool epic12_spu_batch_strips(const E12SpuJob &full, unsigned full_pixels)
{
 const unsigned max_rows=e12_spu_strip_rows(&full);
 const unsigned count=(full.height+max_rows-1)/max_rows;
 E12SlabRows rows;
 if(count>E12_SPU_BATCH_CAP ||
    !e12_spu_slab_rows_admit(rows,full.reserved[0],full.reserved[1],full.height))
  return false;

 // Admit the entire rectangle before submitting any strip. A CPU fallback
 // after even one strip would apply blending twice.
 E12BatchRuntime &r=e12_runtime;
#if EPIC12_SPU_BATCH_REPLACE && defined(EPIC12_SPU_WIDE_BATCH)
 if(r.count+count>E12_SPU_BATCH_CAP)epic12_spu_batch_flush(3);
 const int sy0=full.reserved[1];
 const int sy1=sy0+full.height-1;
#if EPIC12_SPU_TILE_PROFILE
 const int sx0=full.dst_ea/2;
 const int sx1=((full.dst_ea+full.dst_offset+2*full.width+15)&~15u)/2-1;
 if(!r.count){r.x0=sx0;r.x1=sx1;r.y0=sy0;r.y1=sy1;}
 else{r.x0=e12_min(sx0,r.x0);r.x1=e12_max(sx1,r.x1);r.y0=e12_min(sy0,r.y0);r.y1=e12_max(sy1,r.y1);}
#else
 if(!r.count){r.y0=sy0;r.y1=sy1;}
 else{r.y0=e12_min(sy0,r.y0);r.y1=e12_max(sy1,r.y1);}
#endif
#else
 epic12_spu_batch_flush(1);
 r.x0=full.dst_ea/2;
 r.x1=((full.dst_ea+full.dst_offset+2*full.width+15)&~15u)/2-1;
 r.y0=full.reserved[1];
 r.y1=r.y0+full.height-1;
#endif
 r.batch_full_pixels+=full_pixels;
 r.batch_blit_delay+=(unsigned long long)full.width*full.height;
 for(unsigned start=0;start<full.height;){
  const unsigned remaining=full.height-start;
  const unsigned height=remaining<max_rows ? remaining : max_rows;
  e12_spu_strip(&e12_jobs[r.count],&full,start,height);
  ++r.count;
  ++r.accepted;
  start+=height;
 }
 return true;
}
#endif

static bool epic12_spu_batch_submit(UINT32 address,int flipx,int trans,int blend,int smode,int dmode,BLIT_PARAMS){
 (void)gfx;E12BatchRuntime &r=e12_runtime;if(r.replaying)return false;
#if EPIC12_SPU_PROFILE
 E12ProfileScope prepare_scope(1);
#endif
 E12SpuJob j;unsigned flags=(trans?1u:0u)|(flipx?2u:0u)|(flipy?4u:0u)|(blend?8u:0u);
 bool blend_supported = !blend || (!smode && !dmode);
#if defined(EPIC12_SPU_SOURCE_WEIGHT)
 blend_supported = blend_supported || (!smode && dmode == 1);
#endif
#if defined(EPIC12_SPU_MODE6)
 blend_supported = blend_supported || (smode == 6 && !dmode);
#endif
 const bool eligible=r.ready && !epic12_gpu_enabled && blend_supported;
 bool supported=eligible &&
  e12_spu_prepare(&j,src_x,src_y,dst_x_start,dst_y_start,dimx,dimy,clip->min_x,clip->min_y,clip->max_x,clip->max_y,
   flags,s_alpha,d_alpha,tint_clr->r,tint_clr->g,tint_clr->b);
#if defined(EPIC12_SPU_STRIP_DRAW) && EPIC12_SPU_BATCH_REPLACE && EPIC12_SPU_SLAB_ADMISSION
 const bool wide=supported && ((j.dst_offset+2*j.width+15)&~15u)>1024;
 if(eligible && (!supported || wide) &&
    e12_spu_prepare_geometry(&j,src_x,src_y,dst_x_start,dst_y_start,dimx,dimy,
     clip->min_x,clip->min_y,clip->max_x,clip->max_y,flags,s_alpha,d_alpha,
     tint_clr->r,tint_clr->g,tint_clr->b,0)){
#if defined(EPIC12_SPU_SOURCE_WEIGHT)
  if(blend && !smode && dmode==1) j.reserved[2]=2;
#endif
#if defined(EPIC12_SPU_MODE6)
  if(blend && smode==6 && !dmode) j.reserved[2]=1;
#endif
  if(epic12_spu_batch_strips(j,dimx*dimy))return true;
 }
#endif
 if(!supported){epic12_spu_batch_flush((!r.ready || epic12_gpu_enabled || !blend_supported)?0:1);++r.fallbacks;return false;}
 int x0=j.dst_ea/2,x1=((j.dst_ea+j.dst_offset+2*j.width+15)&~15u)/2-1;
 int y0=j.reserved[1],y1=y0+j.height-1;
 if(x1-x0+1>512 || y1-y0+1>512){epic12_spu_batch_flush(1);++r.fallbacks;return false;}
#if EPIC12_SPU_SLAB_ADMISSION
 E12SlabRows rows;
#if defined(EPIC12_FULL_SLAB_FAST_PATH) && defined(EPIC12_CACHE_SPU_ROWS) && EPIC12_SPU_BATCH_REPLACE
 const bool all_slabs=e12_all_slabs_aligned();
 bool rows_ok=all_slabs || e12_spu_slab_rows_admit(rows,j.reserved[0],y0,j.height);
#else
 bool rows_ok=e12_spu_slab_rows_admit(rows,j.reserved[0],y0,j.height);
#endif
#if !EPIC12_SPU_BATCH_REPLACE
 bool reference_ok=true;
 for(unsigned y=0;y<j.height;++y){
  ++e12_admission_old_rows;
  UINT16 *src=epic12_get_read_row((j.reserved[0]+y)&4095);
  if(!epic12_slabs[(y0+y)/EPIC12_SLAB_LINES] || ((uintptr_t)src&15u) || ((uintptr_t)epic12_get_read_row(y0+y)&15u)){reference_ok=false;break;}
 }
 if(rows_ok!=reference_ok){if(r.log){fprintf(r.log,"admission row mismatch\n");fflush(r.log);}sys_process_exit(1);}
#endif
 if(!rows_ok){epic12_spu_batch_flush(2);++r.fallbacks;return false;}
#else
 for(unsigned y=0;y<j.height;++y){
  UINT16 *src=epic12_get_read_row((j.reserved[0]+y)&4095);
  if(!epic12_slabs[(y0+y)/EPIC12_SLAB_LINES] || ((uintptr_t)src&15u) || ((uintptr_t)epic12_get_read_row(y0+y)&15u)){
   epic12_spu_batch_flush(2);++r.fallbacks;return false;
  }
 }
#endif
 if(r.count==E12_SPU_BATCH_CAP)epic12_spu_batch_flush(3);
#if !EPIC12_SPU_BATCH_REPLACE || !defined(EPIC12_SPU_WIDE_BATCH)
 // Shadow comparison saves the entire bounding rectangle in two 512² buffers.
 else if(r.count && (e12_max(x1,r.x1)-e12_min(x0,r.x0)+1>512 ||
                     e12_max(y1,r.y1)-e12_min(y0,r.y0)+1>512))epic12_spu_batch_flush(4);
#endif
 if(!r.ready){++r.fallbacks;return false;}
 int ny0=r.count?e12_min(y0,r.y0):y0,ny1=r.count?e12_max(y1,r.y1):y1;
#if EPIC12_SPU_SLAB_ADMISSION
#if defined(EPIC12_FULL_SLAB_FAST_PATH) && defined(EPIC12_CACHE_SPU_ROWS) && EPIC12_SPU_BATCH_REPLACE
 bool union_ok=all_slabs || e12_spu_slab_union_admit(rows,ny0,ny1);
#else
 bool union_ok=e12_spu_slab_union_admit(rows,ny0,ny1);
#endif
#if !EPIC12_SPU_BATCH_REPLACE
 bool union_reference=true;
 for(int y=ny0;y<=ny1;++y){++e12_admission_old_union;if(!epic12_slabs[y/EPIC12_SLAB_LINES]){union_reference=false;break;}}
 if(union_ok!=union_reference){if(r.log){fprintf(r.log,"admission union mismatch\n");fflush(r.log);}sys_process_exit(1);}
#endif
 if(!union_ok){epic12_spu_batch_flush(5);++r.fallbacks;return false;}
#else
 for(int y=ny0;y<=ny1;++y)if(!epic12_slabs[y/EPIC12_SLAB_LINES]){epic12_spu_batch_flush(5);++r.fallbacks;return false;}
#endif
#if EPIC12_SPU_BATCH_REPLACE && defined(EPIC12_SPU_WIDE_BATCH) && !EPIC12_SPU_TILE_PROFILE
 r.y0=ny0;r.y1=ny1;
#else
 if(!r.count){r.x0=x0;r.x1=x1;r.y0=y0;r.y1=y1;}
 else{r.x0=e12_min(x0,r.x0);r.x1=e12_max(x1,r.x1);r.y0=ny0;r.y1=ny1;}
#endif
#if defined(EPIC12_SPU_SOURCE_WEIGHT)
 if (blend && !smode && dmode == 1) j.reserved[2] = 2;
#endif
#if defined(EPIC12_SPU_MODE6)
 if (blend && smode == 6 && !dmode) j.reserved[2] = 1;
#endif
 e12_jobs[r.count]=j;
#if EPIC12_SPU_BATCH_REPLACE
 (void)address;
 r.batch_full_pixels+=(unsigned long long)dimx*dimy;
 r.batch_blit_delay+=(unsigned long long)j.width*j.height;
#else
 e12_replays[r.count].address=address;e12_replays[r.count].clip=*clip;e12_replays[r.count].full_pixels=dimx*dimy;
#endif
 ++r.count;++r.accepted;
 return true;
}
#endif
