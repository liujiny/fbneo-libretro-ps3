/* Diagnostic only: XDR row-DMA admission counts. No pixel reads or timing. */
#ifndef EPIC12_SPU_GATE_H
#define EPIC12_SPU_GATE_H
#include <stdint.h>
#include <stdio.h>
struct Epic12SpuGateCounter {
    uint64_t calls,pixels,rows,dma_bytes,same_row_rows,feedback_calls,feedback_pixels,source_wrap_calls;
    unsigned max_row_bytes,max_rows,max_sprite_bytes;
};
static Epic12SpuGateCounter epic12_spu_gate_counts[12];
static uint64_t epic12_spu_gate_clipped,epic12_spu_gate_staging;
int epic12_spu_gate_active;
static unsigned epic12_spu_gate_span(int x,int n) {
    return ((unsigned)(2*(x+n)+15)&~15u)-((unsigned)(2*x)&~15u);
}
static void epic12_spu_gate_draw(int family,int fx,int fy,int sx,int sy,
    int dx,int dy,int w,int h,int cx0,int cy0,int cx1,int cy1) {
    if(!epic12_spu_gate_active)return;
    Epic12SpuGateCounter &c=epic12_spu_gate_counts[family*4+(fx?2:0)+(fy?1:0)];
    ++c.calls;
    if(sx+w>8192){++c.source_wrap_calls;return;}
    const int x0=dx<cx0?cx0:dx,y0=dy<cy0?cy0:dy;
    const int x1=dx+w-1>cx1?cx1:dx+w-1,y1=dy+h-1>cy1?cy1:dy+h-1;
    if(x1<x0 || y1<y0)return;
    const int n=x1-x0+1, nr=y1-y0+1;
    const int src_lo=fx?sx+w-1-(x1-dx):sx+x0-dx;
    const unsigned src_bytes=epic12_spu_gate_span(src_lo,n);
    const unsigned dst_bytes=epic12_spu_gate_span(x0,n);
    if((unsigned)nr>c.max_rows)c.max_rows=nr;
    const unsigned sprite_bytes=(src_bytes+dst_bytes)*nr;
    if(sprite_bytes>c.max_sprite_bytes)c.max_sprite_bytes=sprite_bytes;
    c.pixels+=(uint64_t)n*nr;c.rows+=nr;
    /* Source GET, destination GET (also preserves padding/transparent pixels), PUT. */
    c.dma_bytes+=(uint64_t)(src_bytes+2*dst_bytes)*nr;
    if(src_bytes>c.max_row_bytes)c.max_row_bytes=src_bytes;
    if(dst_bytes>c.max_row_bytes)c.max_row_bytes=dst_bytes;
    bool feedback=false;
    for(int row=y0;row<=y1;++row) {
        const int source_y=(sy+(fy?h-1-(row-dy):row-dy))&4095;
        if(source_y==row)++c.same_row_rows;
        /* Conservative whole-command read/write intersection, including wrapped Y. */
        if(source_y>=y0 && source_y<=y1 && src_lo<=x1 && src_lo+n-1>=x0)feedback=true;
    }
    if(feedback){++c.feedback_calls;c.feedback_pixels+=(uint64_t)n*nr;}
}
void epic12_spu_gate_dump() {
    FILE *f=fopen("/dev_hdd0/tmp/epic12_spu_gate.csv","w");if(!f)return;
    fprintf(f,"# clipped=%llu staging_commands=%llu; family 0=fixed_add 1=plain 2=other; key=family*4+flipx*2+flipy\n",
        (unsigned long long)epic12_spu_gate_clipped,(unsigned long long)epic12_spu_gate_staging);
    fprintf(f,"key,calls,pixels,rows,dma_bytes,same_row_rows,feedback_calls,feedback_pixels,source_wrap_calls,max_row_bytes,max_rows,max_sprite_bytes\n");
    for(unsigned i=0;i<12;++i){const Epic12SpuGateCounter &c=epic12_spu_gate_counts[i];
        fprintf(f,"%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%u,%u\n",i,
        (unsigned long long)c.calls,(unsigned long long)c.pixels,(unsigned long long)c.rows,
        (unsigned long long)c.dma_bytes,(unsigned long long)c.same_row_rows,
        (unsigned long long)c.feedback_calls,(unsigned long long)c.feedback_pixels,
        (unsigned long long)c.source_wrap_calls,c.max_row_bytes,c.max_rows,c.max_sprite_bytes);
    }fclose(f);
}
#endif
