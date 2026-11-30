/* Diagnostic admission only. Counts DMA bytes and batch feedback; no reordering. */
#ifndef EPIC12_SPU_TILE_PROFILE_H
#define EPIC12_SPU_TILE_PROFILE_H
#include "ps3_benchmark.h"
struct E12TileProfile {unsigned long long batches,jobs,dst_bytes,unique_bytes,box_bytes,src_bytes,segments;
 unsigned long long exact_feedback,box_feedback,eligible_batches,eligible_jobs,eligible_dst,eligible_box,eligible_src,eligible_segments;};
static E12TileProfile e12_tile_profile[512];
static unsigned char e12_tile_dirty[512][64];
static void e12_tile_count(const E12SpuJob *jobs,unsigned count,int x0,int y0,int x1,int y1){
 unsigned frame=g_ps3_bench.current_frame;if(!g_ps3_bench.active || frame>=512)return;
 E12TileProfile &r=e12_tile_profile[frame];unsigned width=x1-x0+1,height=y1-y0+1;
 if(width>512 || height>512)return;
 memset(e12_tile_dirty,0,sizeof(e12_tile_dirty));
 unsigned long long dst=0,src=0,unique=0,segments=0;bool exact=false,box=false;
 for(unsigned i=0;i<count;++i){const E12SpuJob &j=jobs[i];unsigned ds=(j.dst_offset+2*j.width+15)&~15u;
  dst+=(unsigned long long)ds*j.height;src+=(unsigned long long)((j.src_offset+2*j.width+15)&~15u)*j.height;
  unsigned first=j.reserved[1]-y0;segments+=(first+j.height-1)/32-first/32+1;
  for(unsigned y=0;y<j.height;++y)for(unsigned q=0;q<ds/16;++q){unsigned char &b=e12_tile_dirty[j.reserved[1]+y-y0][(j.dst_ea-2*x0)/16+q];if(!b){b=1;unique+=16;}}
 }
 for(unsigned i=0;i<count;++i){const E12SpuJob &j=jobs[i];unsigned ss=(j.src_offset+2*j.width+15)&~15u;
  for(unsigned y=0;y<j.height;++y){int ry=((j.reserved[0]+y)&4095)-y0;if(ry<0 || ry>=(int)height)continue;
   for(unsigned q=0;q<ss/16;++q){int col=(j.src_ea+q*16)/16-x0/8;if(col<0 || col>=(int)(width/8))continue;
    box=true;if(e12_tile_dirty[ry][col])exact=true;
   }
  }
 }
 unsigned long long bytes=(unsigned long long)width*height*2;
 ++r.batches;r.jobs+=count;r.dst_bytes+=dst;r.unique_bytes+=unique;r.box_bytes+=bytes;r.src_bytes+=src;r.segments+=segments;
 r.exact_feedback+=exact;r.box_feedback+=box;
 if(!box && bytes<dst){++r.eligible_batches;r.eligible_jobs+=count;r.eligible_dst+=dst;r.eligible_box+=bytes;r.eligible_src+=src;r.eligible_segments+=segments;}
}
static void e12_tile_dump(){FILE *f=fopen("/dev_hdd0/tmp/epic12_spu_tile_profile.csv","w");if(!f)return;
 fprintf(f,"frame,batches,jobs,dst_bytes,unique_bytes,box_bytes,src_bytes,segments,exact_feedback,box_feedback,eligible_batches,eligible_jobs,eligible_dst,eligible_box,eligible_src,eligible_segments\n");
 for(unsigned n=0;n<512;++n){E12TileProfile &r=e12_tile_profile[n];if(!r.batches)continue;
  fprintf(f,"%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",n,r.batches,r.jobs,r.dst_bytes,r.unique_bytes,r.box_bytes,r.src_bytes,r.segments,r.exact_feedback,r.box_feedback,r.eligible_batches,r.eligible_jobs,r.eligible_dst,r.eligible_box,r.eligible_src,r.eligible_segments);
 }fclose(f);
}
#endif
