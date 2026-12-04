/* Exact fixed-alpha software blitter, adapted from Salvia epic12_fast_blit.h.
 * Keep PS3 native 1:5:5:5 VRAM. Six-bit lanes provide one carry bit per channel
 * for simultaneous saturation, without expanding the 64 MiB framebuffer. */
#ifndef EPIC12_FIXED_PS3_H
#define EPIC12_FIXED_PS3_H
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX
#include "epic12_fixed_vmx.h"
#endif
static UINT32 epic12_fixed_source[3][64][32][32];
static UINT32 epic12_fixed_dest[3][32][32];

static void epic12_fixed_init()
{
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
    for(int a=0;a<32;++a)for(int c=0;c<32;++c) {
        epic12_vdest[a][c]=epic12_device_colrtable[a][c];
        for(int t=0;t<64;++t)
            epic12_vsource[t][a][c]=epic12_device_colrtable[a][epic12_device_colrtable[c][t]];
    }
#endif
    for (int lane=0; lane<3; ++lane) {
        for (int a=0; a<32; ++a) for (int c=0; c<32; ++c) {
            epic12_fixed_dest[lane][a][c]=UINT32(epic12_device_colrtable[a][c])<<(lane*6);
            for (int t=0; t<64; ++t)
                epic12_fixed_source[lane][t][a][c]=
                    UINT32(epic12_device_colrtable[a][epic12_device_colrtable[c][t]])<<(lane*6);
        }
    }
}

static inline UINT32 epic12_fixed_unpack(UINT16 v)
{
    return ((v&0x7c00)<<2) | ((v&0x03e0)<<1) | (v&31);
}

static inline UINT16 epic12_fixed_add(UINT32 s, UINT32 d, UINT16 alpha)
{
    UINT32 sum=s+d;
    const UINT32 carry=sum&0x20820;
    sum=(sum | (carry-(carry>>5)))&0x1f7df;
    return UINT16(((sum>>2)&0x7c00) | ((sum>>1)&0x03e0) | (sum&31) | (alpha&0x8000));
}

template<bool FlipX, bool Transparent, bool FullSource, bool FullDest>
static void epic12_fixed_blit(BLIT_PARAMS)
{
    (void)gfx;
    if (FlipX) src_x+=dimx-1;
    const int yf=flipy?-1:1;
    if (flipy) src_y+=dimy-1;
    /* Retain rejection before x clipping and the old y-wrap semantics. */
    if (FlipX ? ((src_x&8191)<((src_x-(dimx-1))&8191))
              : ((src_x&8191)>((src_x+(dimx-1))&8191))) return;
    const int x0=dst_x_start<clip->min_x?clip->min_x-dst_x_start:0;
    const int y0=dst_y_start<clip->min_y?clip->min_y-dst_y_start:0;
    const int x1=dst_x_start+dimx-1>clip->max_x?clip->max_x-dst_x_start+1:dimx;
    const int y1=dst_y_start+dimy-1>clip->max_y?clip->max_y-dst_y_start+1:dimy;
    if (x1<=x0 || y1<=y0) return;
    epic12_device_blit_delay+=(x1-x0)*(y1-y0);
    const UINT32 *sr=epic12_fixed_source[2][tint_clr->r][s_alpha];
    const UINT32 *sg=epic12_fixed_source[1][tint_clr->g][s_alpha];
    const UINT32 *sb=epic12_fixed_source[0][tint_clr->b][s_alpha];
    const UINT32 *dr=epic12_fixed_dest[2][d_alpha];
    const UINT32 *dg=epic12_fixed_dest[1][d_alpha];
    const UINT32 *db=epic12_fixed_dest[0][d_alpha];
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX && defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
    Epic12VTables vtables;
    if (!FlipX && (x1-x0)>=8) {
        vtables.init<FullSource,FullDest>(s_alpha,d_alpha,tint_clr);
    }
#endif
    for (int y=y0; y<y1; ++y) {
#if defined(EPIC12_FIXED_ROW_PREFETCH) && EPIC12_FIXED_ROW_PREFETCH
        /* Narrow source rows span at most two 128-byte PPU cache lines.
         * Look ahead without allocating a future destination slab or touching
         * pixel values. Never issue a hint beyond the clipped source span. */
        if(!FlipX && x1-x0<=64 && y+1<y1) {
            const UINT16 *next=epic12_get_read_row((src_y+yf*(y+1))&4095)+src_x+x0;
            const UINT16 *last=next+(x1-x0)-1;
#ifdef EPIC12_PREFETCH_TEST
            EPIC12_PREFETCH_TEST(next,last);
#endif
            __builtin_prefetch(next,0,3);
            if(((uintptr_t)next>>7)!=((uintptr_t)last>>7))
                __builtin_prefetch(last,0,3);
        }
#endif
        UINT16 *out=epic12_get_write_row(dst_y_start+y);
        if (!out) continue;
        out+=dst_x_start+x0;
        const int srow=(src_y+yf*y)&4095;
        const UINT16 *in=epic12_get_read_row(srow)+src_x+(FlipX?-x0:x0);
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX
        if (!FlipX && (x1-x0)>=8 && srow!=((dst_y_start+y)&4095)) {
            int x=x0;
            while (x<x1 && ((uintptr_t)out&15)) {
                const UINT16 p=*in;
                if (!Transparent || (p&0x8000)) {
                    const UINT32 s=FullSource?epic12_fixed_unpack(p):
                        sr[(p>>10)&31] | sg[(p>>5)&31] | sb[p&31];
                    const UINT16 q=*out;
                    const UINT32 d=FullDest?epic12_fixed_unpack(q):
                        dr[(q>>10)&31] | dg[(q>>5)&31] | db[q&31];
                    *out=epic12_fixed_add(s,d,p);
                }
                ++out; ++in; ++x;
            }
            if (x1-x>=8) {
                const int n=(x1-x)&~7;
                epic12_fixed_vrow<Transparent,FullSource,FullDest>(out,in,n,s_alpha,d_alpha,tint_clr
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
                    ,vtables
#endif
                );
                out+=n; in+=n; x+=n;
            }
            while (x<x1) {
                const UINT16 p=*in;
                if (!Transparent || (p&0x8000)) {
                    const UINT32 s=FullSource?epic12_fixed_unpack(p):
                        sr[(p>>10)&31] | sg[(p>>5)&31] | sb[p&31];
                    const UINT16 q=*out;
                    const UINT32 d=FullDest?epic12_fixed_unpack(q):
                        dr[(q>>10)&31] | dg[(q>>5)&31] | db[q&31];
                    *out=epic12_fixed_add(s,d,p);
                }
                ++out; ++in; ++x;
            }
            continue;
        }
#endif
        /* Sequential reads/writes are intentional: overlapping VRAM blits
         * must observe prior writes, unlike memcpy or a whole-row snapshot. */
        for (int x=x0; x<x1; ++x) {
            const UINT16 p=*in;
            if (!Transparent || (p&0x8000)) {
                const UINT32 s=FullSource?epic12_fixed_unpack(p):
                    sr[(p>>10)&31] | sg[(p>>5)&31] | sb[p&31];
                const UINT16 q=*out;
                const UINT32 d=FullDest?epic12_fixed_unpack(q):
                    dr[(q>>10)&31] | dg[(q>>5)&31] | db[q&31];
                *out=epic12_fixed_add(s,d,p);
            }
            ++out; in+=FlipX?-1:1;
        }
    }
}

template<bool FlipX, bool Transparent>
static void epic12_fixed_select(BLIT_PARAMS)
{
#define EPIC12_FIXED_ARGS clip,gfx,src_x,src_y,dst_x_start,dst_y_start,dimx,dimy,flipy,s_alpha,d_alpha,tint_clr
    const bool full_source=s_alpha==31 && tint_clr->r==32 && tint_clr->g==32 && tint_clr->b==32;
    if (full_source) {
        if (d_alpha==31) epic12_fixed_blit<FlipX,Transparent,true,true>(EPIC12_FIXED_ARGS);
        else epic12_fixed_blit<FlipX,Transparent,true,false>(EPIC12_FIXED_ARGS);
    } else {
        if (d_alpha==31) epic12_fixed_blit<FlipX,Transparent,false,true>(EPIC12_FIXED_ARGS);
        else epic12_fixed_blit<FlipX,Transparent,false,false>(EPIC12_FIXED_ARGS);
    }
#undef EPIC12_FIXED_ARGS
}
#endif
