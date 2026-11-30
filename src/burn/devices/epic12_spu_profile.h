#ifndef EPIC12_SPU_PROFILE_H
#define EPIC12_SPU_PROFILE_H
#include "ps3_benchmark.h"
struct E12ProfileRow { unsigned long long ticks[7]; unsigned long long spu[17]; unsigned batches,jobs,fallbacks; unsigned reasons[10]; };
struct E12ProfileMode { unsigned long long ticks,pixels; unsigned calls; };
static E12ProfileRow e12_profile_rows[512];
static E12ProfileMode e12_profile_modes[65];
static E12ProfileRow *e12_profile_row;
static unsigned e12_profile_frame,e12_profile_dropped;
static unsigned long long e12_profile_clock(){unsigned long long t;__asm__ __volatile__("mftb %0":"=r"(t)::"memory");return t;}
struct E12ProfileScope {
 unsigned kind,key,pixels; unsigned long long start,flush_before; E12ProfileRow *row;
 E12ProfileScope(unsigned k,unsigned mode=65,unsigned px=0):kind(k),key(mode),pixels(px),start(0),flush_before(0),row(0){
  if(k==0){e12_profile_frame=g_ps3_bench.current_frame;e12_profile_row=0;
   const unsigned first=g_ps3_bench.cfg.census_start_frame;
   if(g_ps3_bench.active && e12_profile_frame>=first){
    const unsigned offset=e12_profile_frame-first;
    if(offset<512)e12_profile_row=&e12_profile_rows[offset];
    else ++e12_profile_dropped;
   }
  }
  row=e12_profile_row;if(row){flush_before=row->ticks[2];start=e12_profile_clock();}
 }
 ~E12ProfileScope(){if(!row)return;unsigned long long dt=e12_profile_clock()-start;
  if(kind==1)dt-=row->ticks[2]-flush_before; // submission preparation only
  row->ticks[kind]+=dt;
  if(kind==4){++row->fallbacks;unsigned warm=g_ps3_bench.cfg.warmup_frames;
   if(g_ps3_bench.image_seen && warm<g_ps3_bench.image_frame+30)warm=g_ps3_bench.image_frame+30;
   if(e12_profile_frame>=warm && key<65){E12ProfileMode &m=e12_profile_modes[key];++m.calls;m.ticks+=dt;m.pixels+=pixels;}
  }
  if(kind==0)e12_profile_row=0;
 }
};
static void e12_profile_flush(unsigned reason,unsigned jobs){if(e12_profile_row){++e12_profile_row->batches;e12_profile_row->jobs+=jobs;++e12_profile_row->reasons[reason<10?reason:9];}}
static void e12_profile_dump(){
 FILE *f=fopen("/dev_hdd0/tmp/epic12_spu_profile.csv","w");if(f){
  fprintf(f,"frame,gfx_ticks,prepare_ticks,flush_ticks,wait_ticks,fallback_ticks,staging_ticks,upload_ticks,batches,jobs,fallbacks,unsupported,geometry,rows,capacity,box,union,upload,staging,end,other,spu_get,spu_pixels,spu_put,spu_setup,spu_metadata,spu_total,spu_read_bytes,spu_write_bytes,pipeline_eligible,pipeline_pairs,pipeline_next_bytes,pipeline_source_hazard,pipeline_dest_hazard,pipeline_large,pipeline_compute,pipeline_get,pipeline_overlap_bound\n");
  for(unsigned n=0;n<512;++n){E12ProfileRow &r=e12_profile_rows[n];if(!r.ticks[0])continue;
   fprintf(f,"%u",g_ps3_bench.cfg.census_start_frame+n);for(unsigned i=0;i<7;++i)fprintf(f,",%llu",r.ticks[i]);fprintf(f,",%u,%u,%u",r.batches,r.jobs,r.fallbacks);
   for(unsigned i=0;i<10;++i)fprintf(f,",%u",r.reasons[i]);for(unsigned i=0;i<17;++i)fprintf(f,",%llu",r.spu[i]);fprintf(f,"\n");
  }fprintf(f,"dropped,%u\n",e12_profile_dropped);fclose(f);
 }
 f=fopen("/dev_hdd0/tmp/epic12_spu_modes.csv","w");if(f){fprintf(f,"mode,calls,pixels,ticks\n");
  for(unsigned i=0;i<65;++i){E12ProfileMode &m=e12_profile_modes[i];if(m.calls)fprintf(f,"%u,%u,%llu,%llu\n",i,m.calls,m.pixels,m.ticks);}fclose(f);
 }
}
#endif
