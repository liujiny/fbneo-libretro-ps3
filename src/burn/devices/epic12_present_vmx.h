#ifndef FBNEO_EPIC12_PRESENT_VMX_H
#define FBNEO_EPIC12_PRESENT_VMX_H
#include <stdint.h>
#include <altivec.h>
#undef vector
#undef bool
#undef pixel
typedef __vector unsigned short Epic12Present8;
static inline uint16_t epic12_present_scalar(uint16_t p)
{
    return (uint16_t)(((p&0x7fe0)<<1) | ((p&0x0200)>>4) | (p&31));
}
static inline Epic12Present8 epic12_present_vector(Epic12Present8 p)
{
    const Epic12Present8 hi = vec_sl(p, vec_splat_u16(1));
    const Epic12Present8 g0 = vec_sr(p, vec_splat_u16(4));
    const Epic12Present8 v1 = vec_sel(p, hi, vec_splats((unsigned short)0xffc0));
    return vec_sel(v1, g0, vec_splats((unsigned short)0x0020));
}
/* Source spans stay inside one 16-byte-aligned 8192-pixel VRAM row.
 * Destination does not alias VRAM. No load/store crosses the row/allocation. */
static inline void epic12_present_span(uint16_t *dst,const uint16_t *src,unsigned n)
{
    while(n && ((uintptr_t)dst&15)) {
        *dst++=epic12_present_scalar(*src++);--n;
    }
    if((uintptr_t)src&15) {
        const __vector unsigned char shift=vec_lvsl(0,src);
        if(n>=8) {
            Epic12Present8 a=vec_ld(0,src);
            do {
                const Epic12Present8 b=vec_ld(15,src);
                vec_st(epic12_present_vector(vec_perm(a,b,shift)),0,dst);
                a=b;src+=8;dst+=8;n-=8;
            } while(n>=8);
        }
    } else {
        while(n>=8) {
            vec_st(epic12_present_vector(vec_ld(0,src)),0,dst);
            src+=8;dst+=8;n-=8;
        }
    }
    while(n--) *dst++=epic12_present_scalar(*src++);
}
static inline bool epic12_present_rgb565_row(uint16_t *dst,const uint16_t *row,
    unsigned x,unsigned n)
{
    if(((uintptr_t)row&15) || ((uintptr_t)dst&1))return false;
    x&=8191;
    while(n) {
        unsigned span=8192-x;
        if(span>n)span=n;
        epic12_present_span(dst,row+x,span);
        dst+=span;n-=span;x=0;
    }
    return true;
}
#endif
