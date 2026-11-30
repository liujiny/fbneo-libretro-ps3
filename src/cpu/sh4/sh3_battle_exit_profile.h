#ifndef SH3_BATTLE_EXIT_PROFILE_H
#define SH3_BATTLE_EXIT_PROFILE_H
#include <stdint.h>
extern "C" {
extern int sh3_battle_exit_active;
extern uint64_t sh3_battle_entry_counts[2];
extern unsigned sh3_battle_budget_kind;
void sh3_battle_canonical_record(uint32_t pc,int cycles);
void sh3_battle_exit_record(unsigned reason,uint32_t from,uint32_t to);
void sh3_battle_exit_dump();
}
#endif
