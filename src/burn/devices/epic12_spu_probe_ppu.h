/* Startup-only diagnostic: own managed SPU, bounded waits, isolated XDR buffers. */
#ifndef EPIC12_SPU_PROBE_PPU_H
#define EPIC12_SPU_PROBE_PPU_H
#include <sys/spu_image.h>
#include <sys/spu_thread.h>
#include <sys/spu_thread_group.h>
#include <sys/spu_utility.h>
#include <sys/event.h>
#include <sys/sys_time.h>
#include <sys/memory.h>
#include <stdio.h>
#include <string.h>
#include "spu/epic12_spu_protocol.h"
#include "epic12_spu_image.h"
static E12SpuJob e12_probe_job;
static unsigned e12_probe_rng=0x124867ab;
static unsigned e12_probe_random(){unsigned &x=e12_probe_rng;x^=x<<13;x^=x>>17;x^=x<<5;return x;}
/* Separate lookup-based PPU oracle, matching production tables. */
static unsigned char e12_probe_mul[32][64];
static unsigned short e12_probe_expected(unsigned short s,unsigned short d,const E12SpuJob &j){
 if((j.flags&E12_SPU_TRANSPARENT) && !(s&0x8000))return d;
 unsigned out=s&0x8000;
 for(unsigned lane=0;lane<3;++lane){unsigned t=lane==0?j.tb:lane==1?j.tg:j.tr;
  unsigned a=e12_probe_mul[(s>>(5*lane))&31][t];
  if(j.flags&E12_SPU_BLEND){a=e12_probe_mul[a][j.sa]+e12_probe_mul[(d>>(5*lane))&31][j.da];if(a>31)a=31;}
  out|=a<<(5*lane);
 }return out;
}
static void epic12_spu_startup_probe(){
 static bool once=false;if(once)return;once=true;
 FILE *log=fopen("/dev_hdd0/tmp/epic12_spu_probe.log","w");if(!log)return;
 sys_addr_t buffer=0;sys_spu_image_t image;sys_spu_thread_group_t group=0;sys_spu_thread_t thread=0;
 sys_event_queue_t queue=0;bool image_ok=false,group_ok=false,queue_ok=false,connected=false,started=false;
 bool safe=true,all_ok=true;int rc=0;unsigned long long compared=0,vec=0,scalar=0;
 sys_spu_thread_group_attribute_t ga;sys_spu_thread_attribute_t ta;sys_spu_thread_argument_t args;
 sys_event_queue_attribute_t qa;
 fprintf(log,"stage30 XDR SPU list-DMA fixed/plain prototype; no game VRAM touched\n");fflush(log);
 for(unsigned a=0;a<32;++a)for(unsigned b=0;b<64;++b){unsigned n=a*b/31;e12_probe_mul[a][b]=n>31?31:n;}
 rc=sys_memory_allocate(4*1024*1024,SYS_MEMORY_PAGE_SIZE_1M,&buffer);
 fprintf(log,"alloc rc=%08x\n",rc);fflush(log);if(rc)goto cleanup;
 rc=sys_spu_image_import(&image,e12_spu_image,SYS_SPU_IMAGE_DIRECT);
 fprintf(log,"image rc=%08x\n",rc);fflush(log);if(rc)goto cleanup;image_ok=true;
 sys_spu_thread_group_attribute_initialize(ga);sys_spu_thread_group_attribute_name(ga,"epic12-probe");
 rc=sys_spu_thread_group_create(&group,1,100,&ga);
 fprintf(log,"group rc=%08x\n",rc);fflush(log);if(rc)goto cleanup;group_ok=true;
 sys_event_queue_attribute_initialize(qa);qa.attr_protocol=SYS_SYNC_PRIORITY;qa.type=SYS_PPU_QUEUE;
 rc=sys_event_queue_create(&queue,&qa,SYS_EVENT_QUEUE_LOCAL,4);if(rc)goto cleanup;queue_ok=true;
 sys_spu_thread_attribute_initialize(ta);sys_spu_thread_attribute_name(ta,"epic12-xdr");
 sys_spu_thread_argument_initialize(args);args.arg1=(uint64_t)(uintptr_t)&e12_probe_job;
 rc=sys_spu_thread_initialize(&thread,group,0,&image,&ta,&args);if(rc)goto cleanup;
 rc=sys_spu_thread_connect_event(thread,queue,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);if(rc)goto cleanup;connected=true;
 rc=sys_spu_thread_group_start(group);if(rc)goto cleanup;started=true;
 fprintf(log,"SPU started; image_bytes=%u\n",(unsigned)sizeof(e12_spu_image));fflush(log);
 for(unsigned test=0;test<118;++test){
  E12SpuJob &j=e12_probe_job;memset(&j,0,sizeof(j));
  static const unsigned widths[]={1,7,8,9,16,31,32,63,64,95,128,132,136,240,256,512};
  static const unsigned heights[]={1,16,32,64,96,128,240};
  j.magic=E12_SPU_MAGIC;j.sequence=test+1;j.src_ea=buffer;j.dst_ea=buffer+2*1024*1024;
  j.width=widths[test%16];j.height=heights[(test/16)%7];
  j.src_pitch=j.dst_pitch=j.height<=128?16384:2048;
  j.src_offset=((test/2)%8)*2;j.dst_offset=(test%8)*2;
  j.flags=((test&1)?E12_SPU_TRANSPARENT:0)|((test%11==0)?E12_SPU_FLIPX:0)|((test%3==0)?E12_SPU_FLIPY:0)|((test%4)?E12_SPU_BLEND:0);
  j.sa=test%32;j.da=(test*7)%32;j.tr=(test*13)%64;j.tg=(test*17)%64;j.tb=(test*19)%64;j.repeat=1;j.status=0xffffffff;
  if(test>=112){
   unsigned bench=test-112;j.width=32u<<(bench/2);j.height=32;
   j.src_offset=j.dst_offset=0;j.flags=E12_SPU_TRANSPARENT|((bench&1)?E12_SPU_BLEND:0);
   j.sa=17;j.da=23;j.tr=32;j.tg=37;j.tb=19;j.repeat=100;
  }
  const unsigned ss=(j.src_offset+2*j.width+15)&~15u,ds=(j.dst_offset+2*j.width+15)&~15u;
  unsigned char *source=(unsigned char *)(uintptr_t)j.src_ea,*dest=(unsigned char *)(uintptr_t)j.dst_ea;
  /* Fill all row bytes so padding and non-target writes are checked too. */
  for(unsigned y=0;y<j.height;++y){
   unsigned short *s=(unsigned short *)(source+y*j.src_pitch),*d=(unsigned short *)(dest+y*j.dst_pitch);
   for(unsigned x=0;x<j.src_pitch/2;++x){s[x]=(unsigned short)e12_probe_random();d[x]=0x5a5a;}
  }
  __asm__ __volatile__("sync":::"memory");
  uint64_t begin=sys_time_get_system_time();
  rc=sys_spu_thread_write_snr(thread,0,j.sequence);if(rc)break;
  sys_event_t event;rc=sys_event_queue_receive(queue,&event,5000000);
  uint64_t elapsed=sys_time_get_system_time()-begin;
  if(rc){fprintf(log,"receive rc=%08x test=%u\n",rc,test);fflush(log);break;}
  __asm__ __volatile__("sync":::"memory");
  unsigned expected_status=(ss+ds)*j.height>E12_SPU_SCRATCH?2:0;
  unsigned long long mismatch=0;
  if(j.status!=expected_status || (unsigned)(event.data2&0xffffffu)!=j.sequence || (unsigned)(event.data2>>32)!=E12_SPU_EVENT_PORT || event.data3!=j.status){all_ok=false;fprintf(log,"status/event mismatch test=%u status=%u expected=%u data2=%llu data3=%llu\n",test,j.status,expected_status,(unsigned long long)event.data2,(unsigned long long)event.data3);break;}
  {
   for(unsigned y=0;y<j.height;++y){unsigned sy=(j.flags&E12_SPU_FLIPY)?j.height-1-y:y;
    const unsigned short *s=(const unsigned short *)(source+sy*j.src_pitch+j.src_offset);
    const unsigned short *d=(const unsigned short *)(dest+y*j.dst_pitch);
    for(unsigned x=0;x<j.dst_pitch/2;++x){unsigned short expected=0x5a5a;
     if(!j.status && x>=j.dst_offset/2 && x<j.dst_offset/2+j.width){unsigned xx=x-j.dst_offset/2;unsigned ix=(j.flags&E12_SPU_FLIPX)?j.width-1-xx:xx;for(unsigned n=0;n<j.repeat;++n)expected=e12_probe_expected(s[ix],expected,j);}
     if(d[x]!=expected){if(mismatch<2)fprintf(log,"pixel test=%u y=%u x=%u got=%04x expected=%04x\n",test,y,x,d[x],expected);++mismatch;}
     ++compared;
    }
   }
  }
  vec+=j.vector_pixels;scalar+=j.scalar_pixels;
  fprintf(log,"case=%u width=%u height=%u status=%u repeat=%u packed=%u us=%llu vec=%u scalar=%u mismatch=%llu\n",test,j.width,j.height,j.status,j.repeat,(ss+ds)*j.height,(unsigned long long)elapsed,j.vector_pixels,j.scalar_pixels,mismatch);fflush(log);
  if(mismatch){all_ok=false;break;}
 }
cleanup:
 fprintf(log,"cleanup rc=%08x all_ok=%u compared=%llu vec=%llu scalar=%llu\n",rc,all_ok,compared,vec,scalar);fflush(log);
 if(started){
  /* This isolated diagnostic owns its group. Termination is bounded at the API;
     never free DMA buffers if kernel ownership could not be revoked. */
  int trc=sys_spu_thread_group_terminate(group,0);fprintf(log,"terminate=%08x\n",trc);fflush(log);
  if(trc){safe=false;}else{int cause,status;int jrc=sys_spu_thread_group_join(group,&cause,&status);fprintf(log,"join=%08x cause=%d status=%d\n",jrc,cause,status);if(jrc)safe=false;}
 }
 if(safe){
  if(connected){int v=sys_spu_thread_disconnect_event(thread,SYS_SPU_THREAD_EVENT_USER,E12_SPU_EVENT_PORT);fprintf(log,"disconnect=%08x\n",v);}
  if(group_ok){int v=sys_spu_thread_group_destroy(group);fprintf(log,"destroy=%08x\n",v);if(v)safe=false;}
  if(safe && image_ok){int v=sys_spu_image_close(&image);fprintf(log,"image_close=%08x\n",v);}
  if(queue_ok){int v=sys_event_queue_destroy(queue,0);fprintf(log,"queue_destroy=%08x\n",v);}
  if(safe && buffer){int v=sys_memory_free(buffer);fprintf(log,"free=%08x\n",v);}
 }
 fprintf(log,"finished safe=%u pass=%u\n",safe,safe && !rc && all_ok && compared && vec);fclose(log);
}
#endif
