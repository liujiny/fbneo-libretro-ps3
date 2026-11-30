#ifndef FBNEO_EPIC12_OVERLAP_PROFILE_H
#define FBNEO_EPIC12_OVERLAP_PROFILE_H
#include <stdio.h>
/* Serial-only diagnostic: measure callback duration and following independent
 * main-thread work up to the next existing barrier. No worker is enabled. */
struct Epic12OverlapRow {
    unsigned frame, barrier, command_bytes;
    unsigned long long render_ticks, independent_ticks;
};
static Epic12OverlapRow epic12_overlap_rows[512];
static unsigned epic12_overlap_count, epic12_overlap_dropped, epic12_overlap_frame;
static int epic12_overlap_active, epic12_overlap_pending;
static unsigned long long epic12_overlap_start, epic12_overlap_end;
static unsigned epic12_overlap_command_bytes;
struct Epic12OverlapShadowScope {
    unsigned &addr, start;
    Epic12OverlapShadowScope(unsigned &a) : addr(a), start(a) {}
    ~Epic12OverlapShadowScope() { epic12_overlap_command_bytes=addr-start; }
};
void epic12_overlap_frame_before(unsigned frame, int active)
{
    epic12_overlap_frame=frame;
    epic12_overlap_active=active;
}
static void epic12_overlap_job(unsigned long long start, unsigned long long end)
{
    if(!epic12_overlap_active)return;
    epic12_overlap_start=start;epic12_overlap_end=end;epic12_overlap_pending=1;
}
static void epic12_overlap_barrier(unsigned reason, unsigned long long now)
{
    if(!epic12_overlap_pending)return;
    if(epic12_overlap_count<512) {
        Epic12OverlapRow &r=epic12_overlap_rows[epic12_overlap_count++];
        r.frame=epic12_overlap_frame;r.barrier=reason;
        r.command_bytes=epic12_overlap_command_bytes;
        r.render_ticks=epic12_overlap_end-epic12_overlap_start;
        r.independent_ticks=now-epic12_overlap_end;
    } else ++epic12_overlap_dropped;
    epic12_overlap_pending=0;
}
void epic12_overlap_dump()
{
    FILE *f=fopen("/dev_hdd0/tmp/fbneo_overlap.csv","w");
    if(!f)return;
    fprintf(f,"frame,barrier,command_bytes,render_ticks,independent_ticks\n");
    for(unsigned i=0;i<epic12_overlap_count;++i) {
        const Epic12OverlapRow &r=epic12_overlap_rows[i];
        fprintf(f,"%u,%u,%u,%llu,%llu\n",r.frame,r.barrier,r.command_bytes,r.render_ticks,r.independent_ticks);
    }
    fprintf(f,"dropped,%u,0,0,0\n",epic12_overlap_dropped);
    fprintf(f,"pending,%u,0,0,0\n",epic12_overlap_pending);
    fclose(f);
}
#endif
