/* Optional command-level attribution for the fixed combat benchmark window. */
#ifndef EPIC12_DRAW_PROFILE_H
#define EPIC12_DRAW_PROFILE_H
#include "ps3_benchmark.h"
#include <stdio.h>
struct Epic12DrawCounter { uint64_t calls, pixels, ticks, written; };
static Epic12DrawCounter epic12_draw_counters[4100];
static uint64_t epic12_draw_written;
int epic12_draw_profile_active;
static inline uint64_t epic12_draw_clock()
{
    uint64_t t;
    __asm__ __volatile__("mftb %0" : "=r"(t) :: "memory");
    return t;
}
struct Epic12DrawScope {
    unsigned key, pixels;
    uint64_t start, written_start;
    bool active;
    Epic12DrawScope(unsigned k):key(k),pixels(0),start(0),written_start(epic12_draw_written),active(false) {
        active=epic12_draw_profile_active!=0;
        if(active) start=epic12_draw_clock();
    }
    ~Epic12DrawScope() {
        if(active) {
            Epic12DrawCounter &c=epic12_draw_counters[key];
            c.ticks+=epic12_draw_clock()-start;
            ++c.calls; c.pixels+=pixels; c.written+=epic12_draw_written-written_start;
        }
    }
};
void epic12_dump_draw_profile()
{
    FILE *f=fopen("/dev_hdd0/tmp/epic12_draw_profile.txt","w");
    if(!f) return;
    fprintf(f,"frames=%u\n# key calls clipped_bbox_pixels ticks_79_8MHz written_pixels\n",g_ps3_bench.benchmarked_frames);
    fprintf(f,"# bits: dmode0..2 smode3..5 blend6 tint7 transparent8 flipx9 staging10 flipy11\n");
    fprintf(f,"# 4096=merged_staging 4097=clip_rejected 4098=upload; draw opcode has no scale field\n");
    for(unsigned i=0;i<4100;++i) {
        const Epic12DrawCounter &c=epic12_draw_counters[i];
        if(c.calls) fprintf(f,"%u %llu %llu %llu %llu\n",i,
            (unsigned long long)c.calls,(unsigned long long)c.pixels,(unsigned long long)c.ticks,
            (unsigned long long)c.written);
    }
    fclose(f);
}
#endif
