/* Eight native 1:5:5:5 pixels per PPU AltiVec iteration. */
#ifndef EPIC12_FIXED_VMX_H
#define EPIC12_FIXED_VMX_H
#include <altivec.h>
#undef vector
#undef pixel
#undef bool
typedef __vector unsigned short Epic12V8;
#if defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE
extern "C" {
int epic12_vmx_alpha_active=0;
/* Template bits: Transparent:2, FullSource:1, FullDest:0.
 * Bins: all-clear, all-set, mixed source alpha. Units: eight-pixel groups. */
unsigned long long epic12_vmx_alpha_totals[8][3]={{0}};
}
#endif
#if defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE
extern "C" {
int epic12_vmx_span_active=0;
unsigned long long epic12_vmx_span_totals[6]={0};
}
#endif
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
/* Each exact 5-bit channel transform fits in the two-register vperm table.
 * Rows are 32 bytes and aligned; no per-pixel table memory loads are needed. */
static UINT8 epic12_vsource[64][32][32] __attribute__((aligned(16)));
static UINT8 epic12_vdest[32][32] __attribute__((aligned(16)));
struct Epic12VLookup {
    __vector unsigned char lo,hi;
    Epic12VLookup() {}
    explicit Epic12VLookup(const UINT8 *p):lo(vec_ld(0,p)),hi(vec_ld(16,p)) {}
    void set(const UINT8 *p) { lo=vec_ld(0,p);hi=vec_ld(16,p); }
    Epic12V8 get(Epic12V8 c) const {
#if defined(EPIC12_FIXED_VMX_DIRECT_LOOKUP) && EPIC12_FIXED_VMX_DIRECT_LOOKUP
        /* Every input lane is 0..31 and every transform maps zero to zero.
         * Its bytes [0,c] therefore map directly to [table[0],table[c]],
         * already the desired 16-bit result. No pack/unpack is needed. */
        return (Epic12V8)vec_perm(lo,hi,(__vector unsigned char)c);
#else
        __vector unsigned char indices=vec_pack(c,c);
        return (Epic12V8)vec_unpackh((__vector signed char)vec_perm(lo,hi,indices));
#endif
    }
};
struct Epic12VTables {
    Epic12VLookup r,g,b,d;
    template<bool FullSource,bool FullDest>
    void init(UINT8 sa,UINT8 da,const clr_t *tint) {
        if(!FullSource) {
            r.set(epic12_vsource[tint->r][sa]);
            g.set(epic12_vsource[tint->g][sa]);
            b.set(epic12_vsource[tint->b][sa]);
        }
        if(!FullDest)d.set(epic12_vdest[da]);
    }
};
template<bool FullSource,bool FullDest>
static inline Epic12V8 epic12_vchannel_lut(Epic12V8 s,Epic12V8 d,
    const Epic12VLookup &source,const Epic12VLookup &dest)
{
    if(!FullSource)s=source.get(s);
    if(!FullDest)d=dest.get(d);
    return vec_min(vec_add(s,d),vec_splats((unsigned short)31));
}
#endif

/* For 0 <= n <= 1953, floor(n/31) is exactly this folded sum. This covers
 * both tint (31*63) and alpha (31*31), including the n=1023 boundary. */
static inline Epic12V8 epic12_vdiv31(Epic12V8 n)
{
    Epic12V8 a=vec_add(n,vec_splat_u16(1));
    return vec_sr(vec_add(vec_add(a,vec_sr(a,vec_splat_u16(5))),
        vec_sr(a,vec_splat_u16(10))),vec_splat_u16(5));
}

template<bool FullSource, bool FullDest>
static inline Epic12V8 epic12_vchannel(Epic12V8 s, Epic12V8 d,
    Epic12V8 tint, Epic12V8 sa, Epic12V8 da)
{
    const Epic12V8 max=vec_splats((unsigned short)31);
    if (!FullSource) {
        s=vec_min(epic12_vdiv31(vec_mladd(s,tint,vec_splat_u16(0))),max);
        s=epic12_vdiv31(vec_mladd(s,sa,vec_splat_u16(0)));
    }
    if (!FullDest) d=epic12_vdiv31(vec_mladd(d,da,vec_splat_u16(0)));
    return vec_min(vec_add(s,d),max);
}

template<bool Transparent, bool FullSource, bool FullDest, bool AlignedSource>
static inline void epic12_fixed_vrow_impl(UINT16 *out, const UINT16 *in, int count,
    UINT8 sa, UINT8 da, const clr_t *tint
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
    ,const Epic12VTables &tables
#endif
    )
{
#ifdef EPIC12_VMX_TEST_COUNT
    EPIC12_VMX_TEST_COUNT(count);
#endif
#if defined(EPIC12_VMX_SPAN_PROFILE) && EPIC12_VMX_SPAN_PROFILE
    if(epic12_vmx_span_active) {
        ++epic12_vmx_span_totals[0];
        epic12_vmx_span_totals[1]+=count;
        if(!((uintptr_t)in&15))epic12_vmx_span_totals[2]+=count;
        if(count>64) {
            ++epic12_vmx_span_totals[3];
            epic12_vmx_span_totals[4]+=count-64;
            epic12_vmx_span_totals[5]+=(count-1)/64;
        }
    }
#endif
    const Epic12V8 mask=vec_splats((unsigned short)31);
    const Epic12V8 alpha=vec_splats((unsigned short)0x8000);
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
    (void)sa; (void)da; (void)tint;
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
    const Epic12VLookup &lr=tables.r,&lg=tables.g,&lb=tables.b,&ld=tables.d;
#else
    const Epic12VLookup lr(epic12_vsource[tint->r][sa]);
    const Epic12VLookup lg(epic12_vsource[tint->g][sa]);
    const Epic12VLookup lb(epic12_vsource[tint->b][sa]);
    const Epic12VLookup ld(epic12_vdest[da]);
#endif
#else
    const Epic12V8 sva=vec_splats((unsigned short)sa),dva=vec_splats((unsigned short)da);
    const Epic12V8 tr=vec_splats((unsigned short)tint->r);
    const Epic12V8 tg=vec_splats((unsigned short)tint->g);
    const Epic12V8 tb=vec_splats((unsigned short)tint->b);
#endif
    __vector unsigned char perm;
    if (!AlignedSource) perm=vec_lvsl(0,in);
#if defined(EPIC12_FIXED_VMX_ROLLING_LOAD) && EPIC12_FIXED_VMX_ROLLING_LOAD
    /* Source and destination rows are disjoint before this function is called.
     * With an unaligned source, this group's upper vector is the next group's
     * lower vector. Do not fetch a following vector on the aligned final group. */
    Epic12V8 previous;
    if (!AlignedSource && count>0) previous=vec_ld(0,in);
#endif
    const __vector signed short zero_s16=vec_splat_s16(0);
    for(int i=0;i<count;i+=8) {
        /* out is aligned; both source loads remain inside the allocated row:
         * source-wrap rejection and the eight-pixel bound precede this call. */
#if defined(EPIC12_FIXED_VMX_ROLLING_LOAD) && EPIC12_FIXED_VMX_ROLLING_LOAD
        Epic12V8 s;
        if (AlignedSource) s=vec_ld(0,in+i);
        else {
            const Epic12V8 next=vec_ld(15,in+i);
            s=vec_perm(previous,next,perm);
            previous=next;
        }
#else
        Epic12V8 s=AlignedSource ? vec_ld(0,in+i) : vec_perm(vec_ld(0,in+i),vec_ld(15,in+i),perm);
#endif
#if defined(EPIC12_VMX_ALPHA_PROFILE) && EPIC12_VMX_ALPHA_PROFILE
        if(epic12_vmx_alpha_active) {
            const Epic12V8 a=vec_and(s,alpha);
            const unsigned bin=vec_all_eq(a,vec_splat_u16(0))?0:
                (vec_all_eq(a,alpha)?1:2);
            ++epic12_vmx_alpha_totals[(Transparent?4:0)|(FullSource?2:0)|(FullDest?1:0)][bin];
        }
#endif
        Epic12V8 d=vec_ld(0,out+i);
#if defined(EPIC12_FIXED_VMX_LUT) && EPIC12_FIXED_VMX_LUT
        Epic12V8 r=epic12_vchannel_lut<FullSource,FullDest>(vec_and(vec_sr(s,vec_splat_u16(10)),mask),
            vec_and(vec_sr(d,vec_splat_u16(10)),mask),lr,ld);
        Epic12V8 g=epic12_vchannel_lut<FullSource,FullDest>(vec_and(vec_sr(s,vec_splat_u16(5)),mask),
            vec_and(vec_sr(d,vec_splat_u16(5)),mask),lg,ld);
        Epic12V8 b=epic12_vchannel_lut<FullSource,FullDest>(vec_and(s,mask),vec_and(d,mask),lb,ld);
#else
        Epic12V8 r=epic12_vchannel<FullSource,FullDest>(vec_and(vec_sr(s,vec_splat_u16(10)),mask),
            vec_and(vec_sr(d,vec_splat_u16(10)),mask),tr,sva,dva);
        Epic12V8 g=epic12_vchannel<FullSource,FullDest>(vec_and(vec_sr(s,vec_splat_u16(5)),mask),
            vec_and(vec_sr(d,vec_splat_u16(5)),mask),tg,sva,dva);
        Epic12V8 b=epic12_vchannel<FullSource,FullDest>(vec_and(s,mask),vec_and(d,mask),tb,sva,dva);
#endif
        Epic12V8 result=vec_or(vec_or(vec_sl(r,vec_splat_u16(10)),vec_sl(g,vec_splat_u16(5))),
            vec_or(b,vec_and(s,alpha)));
        if(Transparent) result=vec_sel(d,result,vec_cmpgt(zero_s16,(__vector signed short)s));
        vec_st(result,0,out+i);
    }
}

template<bool Transparent, bool FullSource, bool FullDest>
static inline void epic12_fixed_vrow(UINT16 *out, const UINT16 *in, int count,
    UINT8 sa, UINT8 da, const clr_t *tint
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
    ,const Epic12VTables &tables
#endif
    )
{
#if defined(EPIC12_FIXED_VMX_ROLLING_LOAD) && EPIC12_FIXED_VMX_ROLLING_LOAD
    if (!((uintptr_t)in&15)) {
        epic12_fixed_vrow_impl<Transparent,FullSource,FullDest,true>(out,in,count,sa,da,tint
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
            ,tables
#endif
        );
        return;
    }
#endif
    epic12_fixed_vrow_impl<Transparent,FullSource,FullDest,false>(out,in,count,sa,da,tint
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
        ,tables
#endif
    );
}
#endif
