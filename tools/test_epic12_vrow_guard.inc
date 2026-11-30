/* Linux/QEMU test fixture, never linked into the console core. */
#if defined(EPIC12_FIXED_VMX) && EPIC12_FIXED_VMX
#include <sys/mman.h>
#include <unistd.h>
template<bool Transparent,bool FullSource,bool FullDest>
static unsigned guarded_vrow_cases()
{
    const size_t page=sysconf(_SC_PAGESIZE);
    unsigned char *a=(unsigned char*)mmap(NULL,page*3,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    unsigned char *b=(unsigned char*)mmap(NULL,page*3,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(a==MAP_FAILED || b==MAP_FAILED)abort();
    if(mprotect(a+page,page,PROT_READ|PROT_WRITE) || mprotect(b+page,page,PROT_READ|PROT_WRITE))abort();
    unsigned cases=0,seed=17;
    for(int n=8;n<=128;n+=8)for(int offset=0;offset<16;offset+=2)for(int edge=0;edge<2;++edge) {
        UINT16 *in=(UINT16*)(edge ? a+page*2-n*2-offset : a+page+offset);
        UINT16 *out=(UINT16*)(edge ? b+page*2-n*2 : b+page);
        UINT16 expected[128];
        const UINT8 sa=(n+offset)%32,da=(n/8+offset)%32;
        const clr_t tint={17,45,63,0};
        for(int i=0;i<n;++i) {
            seed=seed*1664525u+1013904223u; in[i]=seed>>16;
            seed=seed*1664525u+1013904223u; out[i]=seed>>16;
            const unsigned s=in[i],d=out[i];
            unsigned e=s&0x8000u;
            const unsigned tc[3]={tint.b,tint.g,tint.r};
            for(unsigned c=0;c<3;++c) {
                unsigned sc=(s>>(5*c))&31,dc=(d>>(5*c))&31;
                if(!FullSource)sc=std::min(31u,sc*tc[c]/31)*sa/31;
                if(!FullDest)dc=dc*da/31;
                e|=std::min(31u,sc+dc)<<(5*c);
            }
            expected[i]=Transparent && !(s&0x8000u)?d:e;
        }
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
        Epic12VTables tables;tables.init<FullSource,FullDest>(sa,da,&tint);
#endif
        epic12_fixed_vrow<Transparent,FullSource,FullDest>(out,in,n,sa,da,&tint
#if defined(EPIC12_FIXED_VMX_HOIST) && EPIC12_FIXED_VMX_HOIST
            ,tables
#endif
        );
        if(memcmp(out,expected,n*2))abort();
        ++cases;
    }
    munmap(a,page*3);munmap(b,page*3);return cases;
}
static void test_guarded_vrows()
{
    unsigned n=guarded_vrow_cases<false,false,false>()+guarded_vrow_cases<false,false,true>()+
        guarded_vrow_cases<false,true,false>()+guarded_vrow_cases<false,true,true>()+
        guarded_vrow_cases<true,false,false>()+guarded_vrow_cases<true,false,true>()+
        guarded_vrow_cases<true,true,false>()+guarded_vrow_cases<true,true,true>();
    printf("PASS %u guarded vector rows: every alignment, both protected edges, all template modes\n",n);
}
#endif
