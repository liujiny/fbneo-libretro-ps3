/* Optional combat-window diagnostic. Never enable for release FPS tests. */
#ifndef SH3_BATTLE_PROFILE_H
#define SH3_BATTLE_PROFILE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
extern int sh3_battle_active;
extern uint64_t sh3_battle_ticks[5], sh3_battle_insns, sh3_battle_blocks;
void sh3_battle_miss(uint32_t pc, uint64_t ticks);
void sh3_battle_dump(void);
#ifdef __cplusplus
}
static inline uint64_t sh3_battle_clock()
{
    uint64_t t;
    __asm__ __volatile__("mftb %0" : "=r"(t) :: "memory");
    return t;
}
/* Inclusive spans: nested lookup/render times must be subtracted explicitly. */
struct sh3_battle_scope {
    int kind;
    uint64_t start;
    sh3_battle_scope(int k): kind(sh3_battle_active ? k : -1),
        start(kind >= 0 ? sh3_battle_clock() : 0) {}
    ~sh3_battle_scope() { if (kind >= 0) sh3_battle_ticks[kind] += sh3_battle_clock()-start; }
};
#endif
#endif
