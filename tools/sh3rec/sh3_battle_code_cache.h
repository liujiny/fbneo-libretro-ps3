/* AOT code-page invalidation. Guest stores are serialized on the CPU thread.
 * Generated regions yield BEFORE a code-page store; native execution performs
 * the store and invalidates cached entry validation. No OS protection assumed. */
#ifndef SH3_BATTLE_CODE_CACHE_H
#define SH3_BATTLE_CODE_CACHE_H
#include <stdint.h>
#if SH3_BATTLE_CODE_TRACK || SH3_BATTLE_PAGE_CACHE
#ifdef __cplusplus
extern "C" {
#endif
extern const uint8_t sh3_battle_code_pages[4096];
#if SH3_BATTLE_WORD_TRACK
extern const uint8_t *const sh3_battle_code_words[4096];
#endif
extern uint64_t sh3_battle_code_epoch;
#if SH3_BATTLE_EXIT_PROFILE
extern int sh3_battle_exit_active;
extern uint64_t sh3_battle_code_writes,sh3_battle_code_checks,sh3_battle_code_failures;
#endif
static inline int sh3_battle_code_address(uint32_t addr,unsigned size)
{
    if(addr>=0xe0000000u)return 0; /* P4 must not alias physical RAM. */
    uint32_t p=addr&0x1fffffffu;
    if(p<0x0c000000u || p>=0x0d000000u)return 0;
    unsigned page=(p-0x0c000000u)>>12;
#if SH3_BATTLE_WORD_TRACK
    /* Sparse 2048-bit maps separate instructions from data/literal pools in
     * the same 4 KiB page. Include both bytes of every instruction. */
    unsigned word=(p-0x0c000000u)>>1;
    const unsigned last=((p-0x0c000000u)+size-1)>>1;
    for(;word<=last && word<0x800000u;++word){
        const uint8_t *bits=sh3_battle_code_words[word>>11];
        if(bits && (bits[(word&2047)>>3] & (1u<<(word&7))))return 1;
    }
    return 0;
#else
    return sh3_battle_code_pages[page] ||
        (((p&4095)+size>4096) && page<4095 && sh3_battle_code_pages[page+1]);
#endif
}
static inline void sh3_battle_code_write(uint32_t addr,unsigned size)
{
    if(sh3_battle_code_address(addr,size)){
        ++sh3_battle_code_epoch;
#if SH3_BATTLE_EXIT_PROFILE
        if(sh3_battle_exit_active)++sh3_battle_code_writes;
#endif
    }
}
static inline void sh3_battle_code_invalidate_all(){++sh3_battle_code_epoch;}
#ifdef __cplusplus
}
#endif
#else
#define sh3_battle_code_write(a,s) ((void)0)
#define sh3_battle_code_invalidate_all() ((void)0)
#endif
#endif
