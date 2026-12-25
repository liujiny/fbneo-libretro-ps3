/* Ordered real-VRAM SPU batches with Split-on-Hazard (RAW + WAR) and N-SPU support. */
#ifndef EPIC12_SPU_BATCH_PPU_H
#define EPIC12_SPU_BATCH_PPU_H
#if defined(__PSL1GHT__)
#include <sys/spu.h>
#include <lv2/spu.h>
#include <sys/event_queue.h>
#include <sys/systime.h>
#include <lv2/systime.h>
#include <lv2/process.h>
typedef sysSpuImage                e12_spu_image_t;
typedef sys_spu_group_t            e12_spu_group_t;
typedef u32                        e12_spu_join_t;
static inline uint64_t e12_sys_time_us(void) { return (uint64_t)sysGetSystemTime(); }
static inline void e12_usleep(uint32_t us) { sysUsleep(us); }
static inline void e12_process_exit(int st) { sysProcessExit(st); }
#else
#include <sys/spu_image.h>
#include <sys/spu_thread.h>
#include <sys/spu_thread_group.h>
#include <sys/spu_utility.h>
#include <sys/event.h>
#include <sys/sys_time.h>
#include <sys/process.h>
#if EPIC12_SPU_BELL
#include <sys/timer.h>
#endif
typedef sys_spu_image_t            e12_spu_image_t;
typedef sys_spu_thread_group_t     e12_spu_group_t;
typedef int                        e12_spu_join_t;
static inline uint64_t e12_sys_time_us(void) { return sys_time_get_system_time(); }
static inline void e12_usleep(uint32_t us) { sys_timer_usleep(us); }
static inline void e12_process_exit(int st) { sys_process_exit(st); }
#endif
#include "spu/epic12_spu_batch_protocol.h"
#include "epic12_spu_image.h"
#if EPIC12_SPU_MULTI_WORKERS > 1
#include "e12_split_planner.h"
#endif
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
#if EPIC12_SPU_BELL
#if EPIC12_SPU_MULTI_WORKERS > 1
static E12SpuBell e12_bells[EPIC12_SPU_MULTI_WORKERS] __attribute__((aligned(128)));
static E12SpuEcho e12_echoes[EPIC12_SPU_MULTI_WORKERS] __attribute__((aligned(128)));
#else
static E12SpuBell e12_bells[1] __attribute__((aligned(128)));
static E12SpuEcho e12_echoes[1] __attribute__((aligned(128)));
#endif
#else
#if EPIC12_SPU_MULTI_WORKERS > 1
static E12SpuBatch e12_batches[EPIC12_SPU_MULTI_WORKERS] __attribute__((aligned(128)));
#define e12_batch (e12_batches[0])
#else
static E12SpuBatch e12_batch;
#endif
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
#if EPIC12_SPU_MULTI_WORKERS > 1
static E12PlanStats e12_plan_stats = {0, 0, 0, 0};
static unsigned long long e12_segs_total = 0;
static unsigned long long e12_segs_multi = 0;
static unsigned long long e12_segs_single = 0;
static unsigned long long e12_jobs_multi = 0;
static unsigned long long e12_jobs_single = 0;
static unsigned e12_batches_split = 0;
#endif
struct E12BatchRuntime {
 e12_spu_image_t image;e12_spu_group_t group;sys_spu_thread_t thread;sys_event_queue_t queue;
#if EPIC12_SPU_MULTI_WORKERS > 1
 sys_spu_thread_t threads[EPIC12_SPU_MULTI_WORKERS];
 bool connected_multi[EPIC12_SPU_MULTI_WORKERS];
#endif
 bool image_ok,group_ok,queue_ok,connected,started,ready,replaying;
 unsigned count,sequence,batches,multi_batches,skip_small,skip_overlap,accepted,fallbacks,failed;
 unsigned flush_reason[10];
 unsigned fb_cause[6];
 unsigned fb_blend_mode[64];
 unsigned active_buf,inflight_workers,inflight_seq,inflight_count;
 unsigned long long compared,mismatches,spu_us,spu_wait_tb,vector_pixels,scalar_pixels;
 unsigned long long batch_full_pixels,batch_blit_delay;
 int x0,y0,x1,y1;
 FILE *log;
 static void fence(){__asm__ __volatile__("sync":::"memory");}
 static inline unsigned long long tb_now(){unsigned long long v;__asm__ __volatile__("mftb %0":"=r"(v));return v;}
#if EPIC12_SPU_BELL
 static inline void release_fence(){__asm__ __volatile__("lwsync":::"memory");}
 static inline void acquire_fence(){__asm__ __volatile__("lwsync":::"memory");}
 static inline void ppe_spin_hint(){__asm__ __volatile__("or 1,1,1; or 2,2,2":::"memory");}
 void wait_inflight(){
  if(!inflight_workers)return;
  const unsigned long long wt0=tb_now();
#if EPIC12_SPU_PROFILE
  E12ProfileScope wait_scope(3);
#endif
  bool timed_out=false;
  uint64_t t0=0;
  unsigned spins=0;
  for(unsigned w=0;w<inflight_workers;++w){
   while(e12_echoes[w].seq!=inflight_seq){
    ppe_spin_hint();
    if((++spins&255u)==0u){
     if(!t0)t0=e12_sys_time_us();
     uint64_t elapsed=e12_sys_time_us()-t0;
     if(elapsed>5000000ULL){timed_out=true;break;}
     if(elapsed>200ULL)e12_usleep(30);
    }
   }
   if(timed_out)break;
  }
  acquire_fence();
  spu_wait_tb+=tb_now()-wt0;
  bool good=!timed_out;
  if(good){
   if(inflight_workers>1){
    for(unsigned w=0;w<inflight_workers;++w){
     if(e12_echoes[w].status!=0){good=false;break;}
     vector_pixels+=e12_echoes[w].vector_pixels;
     scalar_pixels+=e12_echoes[w].scalar_pixels;
    }
   }else{
    good=(e12_echoes[0].status==0 && e12_echoes[0].completed==inflight_count);
    vector_pixels+=e12_echoes[0].vector_pixels;
    scalar_pixels+=e12_echoes[0].scalar_pixels;
   }
  }
  if(!good){
   ++failed;
   if(log){fprintf(log,"batch_failed=%u timeout=%u status=%u completed=%u/%u workers=%u\n",inflight_seq,(unsigned)timed_out,e12_echoes[0].status,e12_echoes[0].completed,inflight_count,inflight_workers);fflush(log);}
   inflight_workers=0;
   shutdown();
   e12_process_exit(1);
  }
#if EPIC12_SPU_PROFILE && EPIC12_SPU_INTERNAL_PROFILE
  if(e12_profile_row)for(unsigned i=0;i<17;++i)e12_profile_row->spu[i]+=e12_echoes[0].profile[i];
#endif
  inflight_workers=0;
 }
#else
 void wait_inflight(){
  if(!inflight_workers)return;
  const unsigned long long wt0=tb_now();
#if EPIC12_SPU_PROFILE
  E12ProfileScope wait_scope(3);
#endif
  int rc=0;sys_event_t event;
  for(unsigned w=0;w<inflight_workers;++w){
#if defined(__PSL1GHT__)
   int rrc=sysEventQueueReceive(queue,&event,5000000);
#else
   int rrc=sys_event_queue_receive(queue,&event,5000000);
#endif
   if(rrc || (event.data2&0xffffffu)!=inflight_seq ||
      (event.data2>>32)!=E12_SPU_EVENT_PORT || event.data3!=0){rc=rrc?rrc:-1;}
  }
  fence();
  spu_wait_tb+=tb_now()-wt0;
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
   if(log){fprintf(log,"batch_failed=%u rc=%08x status=%u completed=%u/%u workers=%u\n",inflight_seq,rc,e12_batch.status,e12_batch.completed,inflight_count,inflight_workers);fflush(log);}
   inflight_workers=0;
   shutdown();
   e12_process_exit(1);
  }
#if EPIC12_SPU_PROFILE && EPIC12_SPU_INTERNAL_PROFILE
  if(e12_profile_row)for(unsigned i=0;i<17;++i)e12_profile_row->spu[i]+=e12_batch.reserved[i];
#endif
  inflight_workers=0;
 }
#endif
 void shutdown(){
  wait_inflight();
  ready=false;
#if EPIC12_SPU_E13Q
  e13q_runtime.stop();
#endif
#if EPIC12_SPU_BELL
  if(started){
   const unsigned n=(EPIC12_SPU_MULTI_WORKERS>1)?(unsigned)EPIC12_SPU_MULTI_WORKERS:1u;
   for(unsigned w=0;w<n;++w)e12_bells[w].quit=1u;
   release_fence();
   if(!++sequence)++sequence;
   for(unsigned w=0;w<n;++w)e12_bells[w].seq=sequence;
   uint64_t t0=e12_sys_time_us();
   bool all_exited=false;
   while(e12_sys_time_us()-t0<100000ULL){
    all_exited=true;
    for(unsigned w=0;w<n;++w){
     if(e12_echoes[w].state!=E12_BELL_EXITED){all_exited=false;break;}
    }
    if(all_exited)break;
    e12_usleep(1000);
   }
   int rc=0;
#if defined(__PSL1GHT__)
   if(!all_exited)rc=sysSpuThreadGroupTerminate(group,0);
   e12_spu_join_t cause=0,status=0;
   if(!rc)rc=sysSpuThreadGroupJoin(group,&cause,&status);
#else
   if(!all_exited)rc=sys_spu_thread_group_terminate(group,0);
   e12_spu_join_t cause=0,status=0;
   if(!rc)rc=sys_spu_thread_group_join(group,&cause,&status);
#endif
   if(log){fprintf(log,"stop rc=%08x cause=%d status=%d graceful=%u\n",rc,(int)cause,(int)status,(unsigned)all_exited);fflush(log);}
   if(rc)e12_process_exit(1);started=false;
  }
#else
  if(started){
#if defined(__PSL1GHT__)
   int rc=sysSpuThreadGroupTerminate(group,0);e12_spu_join_t cause=0,status=0;
   if(!rc)rc=sysSpuThreadGroupJoin(group,&cause,&status);
#else
   int rc=sys_spu_thread_group_terminate(group,0);e12_spu_join_t cause=0,status=0;
   if(!rc)rc=sys_spu_thread_group_join(group,&cause,&status);
#endif
   if(log){fprintf(log,"stop rc=%08x cause=%d status=%d\n",rc,(int)cause,(int)status);fflush(log);}
   if(rc)e12_process_exit(1);started=false;
  }
#if EPIC12_SPU_MULTI_WORKERS > 1
  for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
#if defined(__PSL1GHT__)
   if(connected_multi[w]){sysSpuThreadDisconnectEvent(threads[w],SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected_multi[w]=false;}
#else
   if(connected_multi[w]){sys_spu_thread_disconnect_event(threads[w],SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected_multi[w]=false;}
#endif
  }
  connected=false;
#else
#if defined(__PSL1GHT__)
  if(connected){sysSpuThreadDisconnectEvent(thread,SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected=false;}
#else
  if(connected){sys_spu_thread_disconnect_event(thread,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);connected=false;}
#endif
#endif
#endif
#if defined(__PSL1GHT__)
  if(group_ok){int rc=sysSpuThreadGroupDestroy(group);if(log)fprintf(log,"group_destroy=%08x\n",rc);if(rc)e12_process_exit(1);group_ok=false;}
  if(image_ok){int rc=sysSpuImageClose(&image);if(log)fprintf(log,"image_close=%08x\n",rc);image_ok=false;}
  if(queue_ok){int rc=sysEventQueueDestroy(queue,0);if(log)fprintf(log,"queue_destroy=%08x\n",rc);queue_ok=false;}
#else
  if(group_ok){int rc=sys_spu_thread_group_destroy(group);if(log)fprintf(log,"group_destroy=%08x\n",rc);if(rc)e12_process_exit(1);group_ok=false;}
  if(image_ok){int rc=sys_spu_image_close(&image);if(log)fprintf(log,"image_close=%08x\n",rc);image_ok=false;}
  if(queue_ok){int rc=sys_event_queue_destroy(queue,0);if(log)fprintf(log,"queue_destroy=%08x\n",rc);queue_ok=false;}
#endif
 }
 bool init(){
  shutdown();
  replaying=false;
  count=sequence=batches=multi_batches=skip_small=skip_overlap=accepted=fallbacks=failed=0;
  active_buf=inflight_workers=inflight_seq=inflight_count=0;
  compared=mismatches=spu_us=spu_wait_tb=vector_pixels=scalar_pixels=0;
  batch_full_pixels=batch_blit_delay=0;
  x0=y0=x1=y1=0;
  memset(flush_reason,0,sizeof(flush_reason));
  memset(fb_cause,0,sizeof(fb_cause));
  memset(fb_blend_mode,0,sizeof(fb_blend_mode));
#if (defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS) || (defined(EPIC12_SPU_PROFILE) && EPIC12_SPU_PROFILE)
  log=fopen("/dev_hdd0/tmp/epic12_spu_batch.log","w");
#else
  log=0;
#endif
  if(log){fprintf(log,"stage32 split-on-hazard SPU batch; replace=%u workers=%u bell=%u image=%u\n",(unsigned)EPIC12_SPU_BATCH_REPLACE,(unsigned)EPIC12_SPU_MULTI_WORKERS,(unsigned)EPIC12_SPU_BELL,(unsigned)sizeof(e12_spu_image));fflush(log);}
#if defined(__PSL1GHT__)
  (void)sysSpuInitialize(6,0);
  int rc=sysSpuImageImport(&image,e12_spu_image,SPU_IMAGE_PROTECT);if(rc)return init_fail(rc);image_ok=true;
  sysSpuThreadGroupAttribute ga;sysSpuThreadGroupAttributeInitialize(ga);sysSpuThreadGroupAttributeName(ga,"epic12-batch");
#else
  int rc=sys_spu_image_import(&image,e12_spu_image,SYS_SPU_IMAGE_DIRECT);if(rc)return init_fail(rc);image_ok=true;
  sys_spu_thread_group_attribute_t ga;sys_spu_thread_group_attribute_initialize(ga);sys_spu_thread_group_attribute_name(ga,"epic12-batch");
#endif
#if EPIC12_SPU_BELL
  const unsigned n=(EPIC12_SPU_MULTI_WORKERS>1)?(unsigned)EPIC12_SPU_MULTI_WORKERS:1u;
  memset(e12_bells,0,sizeof(e12_bells));
  memset(e12_echoes,0,sizeof(e12_echoes));
#if defined(__PSL1GHT__)
  rc=sysSpuThreadGroupCreate(&group,n,100,&ga);if(rc)return init_fail(rc);group_ok=true;
#else
  rc=sys_spu_thread_group_create(&group,n,100,&ga);if(rc)return init_fail(rc);group_ok=true;
#endif
  for(unsigned w=0;w<n;++w){
   char tname[32];snprintf(tname,sizeof(tname),"epic12-batch-%u",w);
#if defined(__PSL1GHT__)
   sysSpuThreadAttribute ta;sysSpuThreadAttributeInitialize(ta);sysSpuThreadAttributeName(ta,tname);
   sysSpuThreadArgument args;sysSpuThreadArgumentInitialize(args);
   args.arg0=(uint64_t)(uintptr_t)&e12_bells[w];
   args.arg1=(uint64_t)(uintptr_t)&e12_echoes[w];
#if EPIC12_SPU_MULTI_WORKERS > 1
   rc=sysSpuThreadInitialize(&threads[w],group,w,&image,&ta,&args);if(rc)return init_fail(rc);
#else
   rc=sysSpuThreadInitialize(&thread,group,0,&image,&ta,&args);if(rc)return init_fail(rc);
#endif
#else
   sys_spu_thread_attribute_t ta;sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,tname);
   sys_spu_thread_argument_t args;sys_spu_thread_argument_initialize(args);
   args.arg1=(uint64_t)(uintptr_t)&e12_bells[w];
   args.arg2=(uint64_t)(uintptr_t)&e12_echoes[w];
#if EPIC12_SPU_MULTI_WORKERS > 1
   rc=sys_spu_thread_initialize(&threads[w],group,w,&image,&ta,&args);if(rc)return init_fail(rc);
#else
   rc=sys_spu_thread_initialize(&thread,group,0,&image,&ta,&args);if(rc)return init_fail(rc);
#endif
#endif
  }
#if EPIC12_SPU_MULTI_WORKERS > 1
  thread=threads[0];
#endif
#if defined(__PSL1GHT__)
  rc=sysSpuThreadGroupStart(group);if(rc)return init_fail(rc);started=true;
#else
  rc=sys_spu_thread_group_start(group);if(rc)return init_fail(rc);started=true;
#endif
  {
   uint64_t t0=e12_sys_time_us();
   bool all_ready=false;
   while(e12_sys_time_us()-t0<2000000ULL){
    all_ready=true;
    for(unsigned w=0;w<n;++w){
     if(e12_echoes[w].state!=E12_BELL_RUNNING){all_ready=false;break;}
    }
    if(all_ready)break;
    e12_usleep(100);
   }
   acquire_fence();
   if(!all_ready)return init_fail(-1);
  }
  ready=true;
#else
#if EPIC12_SPU_MULTI_WORKERS > 1
#if defined(__PSL1GHT__)
  rc=sysSpuThreadGroupCreate(&group,EPIC12_SPU_MULTI_WORKERS,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attr_t qa;memset(&qa,0,sizeof(qa));qa.attr_protocol=SYS_EVENT_QUEUE_PRIO;qa.type=SYS_EVENT_QUEUE_PPU;
  rc=sysEventQueueCreate(&queue,&qa,SYS_EVENT_QUEUE_KEY_LOCAL,16);if(rc)return init_fail(rc);queue_ok=true;
  for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
   char tname[32];snprintf(tname,sizeof(tname),"epic12-batch-%u",w);
   sysSpuThreadAttribute ta;sysSpuThreadAttributeInitialize(ta);sysSpuThreadAttributeName(ta,tname);
   sysSpuThreadArgument args;sysSpuThreadArgumentInitialize(args);args.arg0=(uint64_t)(uintptr_t)&e12_batches[w];
   rc=sysSpuThreadInitialize(&threads[w],group,w,&image,&ta,&args);if(rc)return init_fail(rc);
   rc=sysSpuThreadConnectEvent(threads[w],queue,SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);
   connected_multi[w]=true;
  }
  thread=threads[0];connected=true;
#else
  rc=sys_spu_thread_group_create(&group,EPIC12_SPU_MULTI_WORKERS,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attribute_t qa;sys_event_queue_attribute_initialize(qa);qa.attr_protocol=SYS_SYNC_PRIORITY;qa.type=SYS_PPU_QUEUE;
  rc=sys_event_queue_create(&queue,&qa,SYS_EVENT_QUEUE_LOCAL,16);if(rc)return init_fail(rc);queue_ok=true;
  for(unsigned w=0;w<EPIC12_SPU_MULTI_WORKERS;++w){
   char tname[32];snprintf(tname,sizeof(tname),"epic12-batch-%u",w);
   sys_spu_thread_attribute_t ta;sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,tname);
   sys_spu_thread_argument_t args;sys_spu_thread_argument_initialize(args);args.arg1=(uint64_t)(uintptr_t)&e12_batches[w];
   rc=sys_spu_thread_initialize(&threads[w],group,w,&image,&ta,&args);if(rc)return init_fail(rc);
   rc=sys_spu_thread_connect_event(threads[w],queue,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);
   connected_multi[w]=true;
  }
  thread=threads[0];connected=true;
#endif
#else
#if defined(__PSL1GHT__)
  rc=sysSpuThreadGroupCreate(&group,1,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attr_t qa;memset(&qa,0,sizeof(qa));qa.attr_protocol=SYS_EVENT_QUEUE_PRIO;qa.type=SYS_EVENT_QUEUE_PPU;
  rc=sysEventQueueCreate(&queue,&qa,SYS_EVENT_QUEUE_KEY_LOCAL,4);if(rc)return init_fail(rc);queue_ok=true;
  sysSpuThreadAttribute ta;sysSpuThreadAttributeInitialize(ta);sysSpuThreadAttributeName(ta,"epic12-batch");
  sysSpuThreadArgument args;sysSpuThreadArgumentInitialize(args);args.arg0=(uint64_t)(uintptr_t)&e12_batch;
  rc=sysSpuThreadInitialize(&thread,group,0,&image,&ta,&args);if(rc)return init_fail(rc);
  rc=sysSpuThreadConnectEvent(thread,queue,SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);connected=true;
#else
  rc=sys_spu_thread_group_create(&group,1,100,&ga);if(rc)return init_fail(rc);group_ok=true;
  sys_event_queue_attribute_t qa;sys_event_queue_attribute_initialize(qa);qa.attr_protocol=SYS_SYNC_PRIORITY;qa.type=SYS_PPU_QUEUE;
  rc=sys_event_queue_create(&queue,&qa,SYS_EVENT_QUEUE_LOCAL,4);if(rc)return init_fail(rc);queue_ok=true;
  sys_spu_thread_attribute_t ta;sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,"epic12-batch");
  sys_spu_thread_argument_t args;sys_spu_thread_argument_initialize(args);args.arg1=(uint64_t)(uintptr_t)&e12_batch;
  rc=sys_spu_thread_initialize(&thread,group,0,&image,&ta,&args);if(rc)return init_fail(rc);
  rc=sys_spu_thread_connect_event(thread,queue,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)return init_fail(rc);connected=true;
#endif
#endif
#if defined(__PSL1GHT__)
  rc=sysSpuThreadGroupStart(group);if(rc)return init_fail(rc);started=ready=true;
#else
  rc=sys_spu_thread_group_start(group);if(rc)return init_fail(rc);started=ready=true;
#endif
#endif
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
  if(log){
#if EPIC12_SPU_MULTI_WORKERS > 1
   fprintf(log,"split_stats batches_split=%u segs_total=%llu segs_multi=%llu segs_single=%llu jobs_multi=%llu jobs_single=%llu raw_splits=%u war_splits=%u id_y_saved=%u coalesced=%u\n",
    e12_batches_split,e12_segs_total,e12_segs_multi,e12_segs_single,e12_jobs_multi,e12_jobs_single,
    e12_plan_stats.raw_splits,e12_plan_stats.war_splits,e12_plan_stats.id_y_saved,e12_plan_stats.coalesced_singles);
#endif
   fprintf(log,"finished batches=%u multi=%u skip_small=%u skip_ov=%u accepted=%u fallbacks=%u failed=%u compared=%llu mismatches=%llu spu_us=%llu vec=%llu scalar=%llu\n",
    batches,multi_batches,skip_small,skip_overlap,accepted,fallbacks,failed,compared,mismatches,spu_us,vector_pixels,scalar_pixels);fclose(log);log=0;}
 }
};
static E12BatchRuntime e12_runtime;
static void epic12_spu_batch_flush(unsigned reason=9){
 E12BatchRuntime &r=e12_runtime;if(r.replaying)return;
 if(!r.count){
#if EPIC12_SPU_BATCH_REPLACE && !EPIC12_SPU_E13Q
  if(reason!=3u)r.wait_inflight();
#endif
  return;
 }
 ++r.flush_reason[reason < 10u ? reason : 9u];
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
#if EPIC12_SPU_MULTI_WORKERS > 1
 /* Overlap PPU hazard planning on double-buffered e12_jobs[active_buf] with
  * the previous inflight SPU batch (reading e12_jobs[active_buf ^ 1]).
  * e12_rows refresh still runs strictly after wait_inflight(). */
 E12PlanSeg segs[E12_SPU_BATCH_CAP];
 unsigned nsegs = 0;
 if (count < 12u || height < 12u) {
  ++r.skip_small;
  segs[0].start = 0;
  segs[0].end = (uint16_t)count;
  segs[0].multi = 0;
  segs[0].workers = 1;
  nsegs = 1;
 } else {
#if defined(CV1K_FPS_STATS) && CV1K_FPS_STATS
  E12PlanStats *pstats = &e12_plan_stats;
#else
  E12PlanStats *pstats = r.log ? &e12_plan_stats : NULL;
#endif
  nsegs = e12_plan_segments(e12_jobs, count, EPIC12_SPU_MULTI_WORKERS, segs, pstats);
  if (nsegs > 1u) ++e12_batches_split;
 }
#endif
 r.wait_inflight();
#endif
#if defined(EPIC12_CACHE_SPU_ROWS)
 static unsigned mapped_generation;
 if (mapped_generation != epic12_row_generation) {
  mapped_generation = epic12_row_generation;
  for (unsigned y = 0; y < EPIC12_TOTAL_LINES; ++y)
   e12_rows[y] = (uint32_t)(uintptr_t)epic12_get_read_row(y);
 }
#else
 for(unsigned y=0;y<4096;++y)e12_rows[y]=(uint32_t)(uintptr_t)epic12_get_read_row(y);
#endif
#if EPIC12_SPU_BATCH_REPLACE && !EPIC12_SPU_E13Q
 epic12_blit_pixels+=r.batch_full_pixels;
 epic12_device_blit_delay+=r.batch_blit_delay;
 r.batch_full_pixels=0;
 r.batch_blit_delay=0;
#if EPIC12_SPU_MULTI_WORKERS > 1
 bool batch_used_multi = false;
 for (unsigned s = 0; s < nsegs; ++s) {
  const E12PlanSeg &seg = segs[s];
  const unsigned seg_count = (unsigned)seg.end - (unsigned)seg.start;
#if EPIC12_SPU_BELL
  if (!++r.sequence) ++r.sequence;
  const uint32_t seq = r.sequence;
  const uint32_t jobs_ea = (uint32_t)(uintptr_t)&e12_jobs[seg.start];
  const uint32_t rows_ea = (uint32_t)(uintptr_t)e12_rows;
#if defined(EPIC12_CACHE_SPU_ROWS)
  const uint32_t epoch = mapped_generation;
#else
  const uint32_t epoch = 0u;
#endif
  unsigned workers_used = 1u;
  if (seg.multi && seg.workers > 1u) {
   workers_used = seg.workers;
   batch_used_multi = true;
   ++e12_segs_multi;
   e12_jobs_multi += seg_count;
   for (unsigned w = 0; w < workers_used; ++w) {
    e12_bells[w].magic = E12_SPU_BATCH_MAGIC;
    e12_bells[w].count = seg_count;
    e12_bells[w].jobs_ea = jobs_ea;
    e12_bells[w].rows_ea = rows_ea;
    e12_bells[w].row_map_epoch = epoch;
    e12_bells[w].band_y0 = seg.bands[w];
    e12_bells[w].band_y1 = seg.bands[w + 1];
   }
   E12BatchRuntime::release_fence();
   for (unsigned w = 0; w < workers_used; ++w) {
    e12_bells[w].seq = seq;
   }
  } else {
   ++e12_segs_single;
   e12_jobs_single += seg_count;
   e12_bells[0].magic = E12_SPU_BATCH_MAGIC;
   e12_bells[0].count = seg_count;
   e12_bells[0].jobs_ea = jobs_ea;
   e12_bells[0].rows_ea = rows_ea;
   e12_bells[0].row_map_epoch = epoch;
   e12_bells[0].band_y0 = 0;
   e12_bells[0].band_y1 = 0;
   E12BatchRuntime::release_fence();
   e12_bells[0].seq = seq;
  }
  ++e12_segs_total;
  r.inflight_workers = workers_used;
  r.inflight_seq = seq;
  r.inflight_count = seg_count;
#else
  memset(&e12_batches[0], 0, sizeof(e12_batches[0]));
  e12_batches[0].magic = E12_SPU_BATCH_MAGIC;
  e12_batches[0].sequence = ++r.sequence;
  e12_batches[0].count = seg_count;
  e12_batches[0].jobs_ea = (uint32_t)(uintptr_t)&e12_jobs[seg.start];
  e12_batches[0].rows_ea = (uint32_t)(uintptr_t)e12_rows;
  e12_batches[0].status = 0xffffffffu;
#if defined(EPIC12_CACHE_SPU_ROWS)
  e12_batches[0].reserved[E12_SPU_ROW_MAP_EPOCH] = mapped_generation;
#endif
  int rc = 0;
  unsigned workers_used = 1u;
  if (seg.multi && seg.workers > 1u) {
   workers_used = seg.workers;
   batch_used_multi = true;
   ++e12_segs_multi;
   e12_jobs_multi += seg_count;
   for (unsigned w = 0; w < workers_used; ++w) {
    if (w > 0) e12_batches[w] = e12_batches[0];
    e12_batches[w].reserved[18] = seg.bands[w];
    e12_batches[w].reserved[19] = seg.bands[w + 1];
   }
   E12BatchRuntime::fence();
   for (unsigned w = 0; w < workers_used; ++w) {
#if defined(__PSL1GHT__)
    int wrc = sysSpuThreadWriteSignal(r.threads[w], 0, e12_batches[w].sequence);
#else
    int wrc = sys_spu_thread_write_snr(r.threads[w], 0, e12_batches[w].sequence);
#endif
    if (!rc && wrc) rc = wrc;
   }
  } else {
   ++e12_segs_single;
   e12_jobs_single += seg_count;
   e12_batches[0].reserved[18] = 0;
   e12_batches[0].reserved[19] = 0;
   E12BatchRuntime::fence();
#if defined(__PSL1GHT__)
   rc = sysSpuThreadWriteSignal(r.threads[0], 0, e12_batches[0].sequence);
#else
   rc = sys_spu_thread_write_snr(r.threads[0], 0, e12_batches[0].sequence);
#endif
  }
  ++e12_segs_total;
  if (rc) {
   if (r.log) { fprintf(r.log, "snr_failed=%u rc=%08x\n", r.sequence, rc); fflush(r.log); }
   r.shutdown();
   e12_process_exit(1);
  }
  r.inflight_workers = workers_used;
  r.inflight_seq = e12_batches[0].sequence;
  r.inflight_count = seg_count;
#endif
  if (s + 1u < nsegs || reason != 3u) {
   r.wait_inflight();
  }
 }
 if (batch_used_multi) {
  ++r.multi_batches;
 } else if (count >= 12u && height >= 12u) {
  ++r.skip_overlap;
 }
#else
#if EPIC12_SPU_BELL
 if(!++r.sequence)++r.sequence;
 const uint32_t seq=r.sequence;
 e12_bells[0].magic=E12_SPU_BATCH_MAGIC;
 e12_bells[0].count=count;
 e12_bells[0].jobs_ea=(uint32_t)(uintptr_t)e12_jobs;
 e12_bells[0].rows_ea=(uint32_t)(uintptr_t)e12_rows;
#if defined(EPIC12_CACHE_SPU_ROWS)
 e12_bells[0].row_map_epoch=mapped_generation;
#else
 e12_bells[0].row_map_epoch=0u;
#endif
 e12_bells[0].band_y0=0;
 e12_bells[0].band_y1=0;
 E12BatchRuntime::release_fence();
 e12_bells[0].seq=seq;
 r.inflight_workers=1;
 r.inflight_seq=seq;
 r.inflight_count=count;
 if(reason!=3)r.wait_inflight();
#else
 memset(&e12_batch,0,sizeof(e12_batch));e12_batch.magic=E12_SPU_BATCH_MAGIC;
 e12_batch.sequence=++r.sequence;e12_batch.count=count;e12_batch.jobs_ea=(uint32_t)(uintptr_t)e12_jobs;
 e12_batch.rows_ea=(uint32_t)(uintptr_t)e12_rows;e12_batch.status=0xffffffffu;
#if defined(EPIC12_CACHE_SPU_ROWS)
 e12_batch.reserved[E12_SPU_ROW_MAP_EPOCH]=mapped_generation;
#endif
 E12BatchRuntime::fence();
#if defined(__PSL1GHT__)
 int rc=sysSpuThreadWriteSignal(r.thread,0,e12_batch.sequence);
#else
 int rc=sys_spu_thread_write_snr(r.thread,0,e12_batch.sequence);
#endif
 if(rc){if(r.log){fprintf(r.log,"snr_failed=%u rc=%08x\n",r.sequence,rc);fflush(r.log);}r.shutdown();e12_process_exit(1);}
 r.inflight_workers=1;
 r.inflight_seq=e12_batch.sequence;
 r.inflight_count=count;
 if(reason!=3)r.wait_inflight();
#endif
#endif
 r.active_buf^=1;
 r.count=0;++r.batches;
 (void)width;(void)height;
#else
 /* Shadow verification path (EPIC12_SPU_BATCH_REPLACE == 0) */
#if EPIC12_SPU_BELL
 if(!++r.sequence)++r.sequence;
 const uint32_t seq=r.sequence;
 e12_bells[0].magic=E12_SPU_BATCH_MAGIC;
 e12_bells[0].count=count;
 e12_bells[0].jobs_ea=(uint32_t)(uintptr_t)e12_jobs;
 e12_bells[0].rows_ea=(uint32_t)(uintptr_t)e12_rows;
#if defined(EPIC12_CACHE_SPU_ROWS)
 e12_bells[0].row_map_epoch=mapped_generation;
#else
 e12_bells[0].row_map_epoch=0u;
#endif
 e12_bells[0].band_y0=0;
 e12_bells[0].band_y1=0;
 E12BatchRuntime::release_fence();
 uint64_t begin=e12_sys_time_us();
 e12_bells[0].seq=seq;
 bool timed_out=false;
 unsigned spins=0;
 while(e12_echoes[0].seq!=seq){
  E12BatchRuntime::ppe_spin_hint();
  if((++spins&255u)==0u){
   uint64_t elapsed=e12_sys_time_us()-begin;
   if(elapsed>5000000ULL){timed_out=true;break;}
   if(elapsed>200ULL)e12_usleep(30);
  }
 }
 r.spu_us+=e12_sys_time_us()-begin;
 E12BatchRuntime::acquire_fence();
 bool good=(!timed_out && e12_echoes[0].status==0 && e12_echoes[0].completed==count);
 if(!good){++r.failed;if(r.log){fprintf(r.log,"batch_failed=%u timeout=%u status=%u completed=%u/%u\n",seq,(unsigned)timed_out,e12_echoes[0].status,e12_echoes[0].completed,count);fflush(r.log);}r.shutdown();}
#else
 memset(&e12_batch,0,sizeof(e12_batch));e12_batch.magic=E12_SPU_BATCH_MAGIC;
 e12_batch.sequence=++r.sequence;e12_batch.count=count;e12_batch.jobs_ea=(uint32_t)(uintptr_t)e12_jobs;
 e12_batch.rows_ea=(uint32_t)(uintptr_t)e12_rows;e12_batch.status=0xffffffffu;
#if defined(EPIC12_CACHE_SPU_ROWS)
 e12_batch.reserved[E12_SPU_ROW_MAP_EPOCH]=mapped_generation;
#endif
 E12BatchRuntime::fence();
 uint64_t begin=e12_sys_time_us();
 int rc=0;sys_event_t event;
#if defined(__PSL1GHT__)
 rc=sysSpuThreadWriteSignal(r.thread,0,e12_batch.sequence);
 if(!rc)rc=sysEventQueueReceive(r.queue,&event,5000000);
 r.spu_us+=e12_sys_time_us()-begin;
 E12BatchRuntime::fence();
 bool good=(!rc && (event.data_2&0xffffffu)==e12_batch.sequence &&
  (event.data_2>>32)==E12_SPU_EVENT_PORT && event.data_3==0) &&
#else
 rc=sys_spu_thread_write_snr(r.thread,0,e12_batch.sequence);
 if(!rc)rc=sys_event_queue_receive(r.queue,&event,5000000);
 r.spu_us+=e12_sys_time_us()-begin;
 E12BatchRuntime::fence();
 bool good=(!rc && (event.data2&0xffffffu)==e12_batch.sequence &&
  (event.data2>>32)==E12_SPU_EVENT_PORT && event.data3==0) &&
#endif
  e12_batch.status==0 && e12_batch.completed==count;
 if(!good){++r.failed;if(r.log){fprintf(r.log,"batch_failed=%u rc=%08x status=%u completed=%u/%u\n",r.sequence,rc,e12_batch.status,e12_batch.completed,count);fflush(r.log);}r.shutdown();}
#endif
 if(good)for(unsigned y=0;y<height;++y)memcpy(e12_after+y*width,epic12_get_read_row(r.y0+y)+r.x0,width*2);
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
#if EPIC12_SPU_BELL
  r.vector_pixels+=e12_echoes[0].vector_pixels;r.scalar_pixels+=e12_echoes[0].scalar_pixels;
#else
  r.vector_pixels+=e12_batch.vector_pixels;r.scalar_pixels+=e12_batch.scalar_pixels;
#endif
 }
 ++r.batches;
 if(mismatch){++r.failed;r.shutdown();}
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
 unsigned spu_mode = 0u;
 unsigned eff_da = (unsigned)d_alpha;
 bool blend_supported = !blend;
 if (blend) {
  if (!smode && !dmode) {
   blend_supported = true;
   spu_mode = 0u;
  }
#if defined(EPIC12_SPU_MODE6)
  else if (smode == 6 && (!dmode || dmode == 3 || dmode == 4 || dmode == 7)) {
   blend_supported = true;
   spu_mode = 1u;
   if (dmode == 3 || dmode == 7) eff_da = 31u;
   else if (dmode == 4) eff_da = 31u - eff_da;
  }
#endif
#if defined(EPIC12_SPU_SOURCE_WEIGHT)
  else if (!smode && dmode == 1) {
   blend_supported = true;
   spu_mode = 2u;
  }
#endif
  else if (!smode && dmode == 5) {
   blend_supported = true;
   spu_mode = 3u;
  }
  else if (smode == 1 && (!dmode || dmode == 3 || dmode == 4 || dmode == 7)) {
   blend_supported = true;
   spu_mode = 4u;
   if (dmode == 3 || dmode == 7) eff_da = 31u;
   else if (dmode == 4) eff_da = 31u - eff_da;
  }
  else if (smode == 2 && (!dmode || dmode == 3 || dmode == 4 || dmode == 7)) {
   blend_supported = true;
   spu_mode = 5u;
   if (dmode == 3 || dmode == 7) eff_da = 31u;
   else if (dmode == 4) eff_da = 31u - eff_da;
  }
 }
 const bool eligible=r.ready && !epic12_gpu_enabled && blend_supported;
 bool supported=eligible &&
  e12_spu_prepare(&j,src_x,src_y,dst_x_start,dst_y_start,dimx,dimy,clip->min_x,clip->min_y,clip->max_x,clip->max_y,
   flags,s_alpha,eff_da,tint_clr->r,tint_clr->g,tint_clr->b);
#if defined(EPIC12_SPU_STRIP_DRAW) && EPIC12_SPU_BATCH_REPLACE && EPIC12_SPU_SLAB_ADMISSION
 const bool wide=supported && ((j.dst_offset+2*j.width+15)&~15u)>1024;
 if(eligible && (!supported || wide) &&
    e12_spu_prepare_geometry(&j,src_x,src_y,dst_x_start,dst_y_start,dimx,dimy,
     clip->min_x,clip->min_y,clip->max_x,clip->max_y,flags,s_alpha,eff_da,
     tint_clr->r,tint_clr->g,tint_clr->b,0)){
  j.reserved[2]=spu_mode;
  if(epic12_spu_batch_strips(j,dimx*dimy))return true;
 }
#endif
 if(!supported){
  if(!r.ready || epic12_gpu_enabled){epic12_spu_batch_flush(0);++r.fb_cause[5];}
  else if(!blend_supported){epic12_spu_batch_flush(0);++r.fb_cause[0];++r.fb_blend_mode[((smode&7)<<3)|(dmode&7)];}
  else{epic12_spu_batch_flush(1);++r.fb_cause[1];}
  ++r.fallbacks;return false;
 }
 int x0=j.dst_ea/2,x1=((j.dst_ea+j.dst_offset+2*j.width+15)&~15u)/2-1;
 int y0=j.reserved[1],y1=y0+j.height-1;
 if(x1-x0+1>512 || y1-y0+1>512){epic12_spu_batch_flush(1);++r.fb_cause[2];++r.fallbacks;return false;}
#if EPIC12_SPU_SLAB_ADMISSION
 E12SlabRows rows;
#if defined(EPIC12_FULL_SLAB_FAST_PATH) && defined(EPIC12_CACHE_SPU_ROWS) && EPIC12_SPU_BATCH_REPLACE
 const bool all_slabs=e12_all_slabs_aligned();
 bool rows_ok=all_slabs || e12_spu_slab_rows_admit(rows,j.reserved[0],y0,j.height);
#else
 bool rows_ok=e12_spu_slab_rows_admit(rows,j.reserved[0],y0,j.height);
#endif
 if(!rows_ok){epic12_spu_batch_flush(2);++r.fb_cause[3];++r.fallbacks;return false;}
#else
 for(unsigned y=0;y<j.height;++y){
  UINT16 *src=epic12_get_read_row((j.reserved[0]+y)&4095);
  if(!epic12_slabs[(y0+y)/EPIC12_SLAB_LINES] || ((uintptr_t)src&15u) || ((uintptr_t)epic12_get_read_row(y0+y)&15u)){
   epic12_spu_batch_flush(2);++r.fb_cause[3];++r.fallbacks;return false;
  }
 }
#endif
 if(r.count==E12_SPU_BATCH_CAP)epic12_spu_batch_flush(3);
#if !EPIC12_SPU_BATCH_REPLACE || !defined(EPIC12_SPU_WIDE_BATCH)
 else if(r.count && (e12_max(x1,r.x1)-e12_min(x0,r.x0)+1>512 ||
                     e12_max(y1,r.y1)-e12_min(y0,r.y0)+1>512))epic12_spu_batch_flush(4);
#endif
 if(!r.ready){++r.fb_cause[5];++r.fallbacks;return false;}
 int ny0=r.count?e12_min(y0,r.y0):y0,ny1=r.count?e12_max(y1,r.y1):y1;
#if EPIC12_SPU_SLAB_ADMISSION
#if defined(EPIC12_FULL_SLAB_FAST_PATH) && defined(EPIC12_CACHE_SPU_ROWS) && EPIC12_SPU_BATCH_REPLACE
 bool union_ok=all_slabs || e12_spu_slab_union_admit(rows,ny0,ny1);
#else
 bool union_ok=e12_spu_slab_union_admit(rows,ny0,ny1);
#endif
 if(!union_ok){epic12_spu_batch_flush(5);++r.fb_cause[4];++r.fallbacks;return false;}
#else
 for(int y=ny0;y<=ny1;++y)if(!epic12_slabs[y/EPIC12_SLAB_LINES]){epic12_spu_batch_flush(5);++r.fb_cause[4];++r.fallbacks;return false;}
#endif
#if EPIC12_SPU_BATCH_REPLACE && defined(EPIC12_SPU_WIDE_BATCH) && !EPIC12_SPU_TILE_PROFILE
 r.y0=ny0;r.y1=ny1;
#else
 if(!r.count){r.x0=x0;r.x1=x1;r.y0=y0;r.y1=y1;}
 else{r.x0=e12_min(x0,r.x0);r.x1=e12_max(x1,r.x1);r.y0=ny0;r.y1=ny1;}
#endif
 j.reserved[2] = spu_mode;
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
