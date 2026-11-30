#ifndef SH3_BATTLE_RAM_H
#define SH3_BATTLE_RAM_H
/* Only for region operations whose complete address/width/alignment and idle
 * guards have already passed. Canonical blocks must retain generic accessors.
 * The backing bytes have the same host-endian layout as sh3_context.h. */
#include "sh3_context.h"
/* Guest RAM is byte-addressed and mixes byte/halfword/word accesses. A region
 * has no opaque MMIO calls left to hide these aliases from GCC's optimizer. */
typedef uint16_t battle_ram_u16 __attribute__((__may_alias__));
typedef uint32_t battle_ram_u32 __attribute__((__may_alias__));
static inline uint32_t battle_ram_offset(uint32_t a)
{
    return (a & 0x1fffffffu) - 0x0c000000u;
}
#if SH3_BATTLE_COMPACT_CODE_GUARD
#if !SH3_BATTLE_PAGE_CACHE || !SH3_BATTLE_WORD_TRACK
#error Compact region guards require opcode caching and instruction-word tracking
#endif
/* Only AFTER battle_ram has proved width 1/2/4, alignment and RAM bounds.
 * An aligned longword spans at most two instruction bits in the SAME byte;
 * it cannot cross a 16-byte bitmap group or a 4 KiB page. */
static inline bool battle_ram_code_writable(uint32_t a, unsigned size)
{
    const uint32_t p=battle_ram_offset(a);
    const uint8_t *bits=sh3_battle_code_words[p>>12];
    const unsigned mask=(size==4?3u:1u)<<((p>>1)&7);
    return !bits || !(bits[(p&4095)>>4]&mask);
}
#endif
static inline uint8_t battle_read8(uint8_t *ram, uint32_t a)
{
    return ram[battle_ram_offset(a)];
}
static inline uint16_t battle_read16(uint8_t *ram, uint32_t a)
{
    return *(const battle_ram_u16 *)(ram + battle_ram_offset(a));
}
static inline uint32_t battle_read32(uint8_t *ram, uint32_t a)
{
    return *(const battle_ram_u32 *)(ram + battle_ram_offset(a));
}
static inline void battle_write8(uint8_t *ram, uint32_t a, uint8_t v)
{
    sh3_battle_code_write(a & 0x1fffffffu, 1);
    ram[battle_ram_offset(a)] = v;
}
static inline void battle_write16(uint8_t *ram, uint32_t a, uint16_t v)
{
    sh3_battle_code_write(a & 0x1fffffffu, 2);
    *(battle_ram_u16 *)(ram + battle_ram_offset(a)) = v;
}
static inline void battle_write32(uint8_t *ram, uint32_t a, uint32_t v)
{
    sh3_battle_code_write(a & 0x1fffffffu, 4);
    *(battle_ram_u32 *)(ram + battle_ram_offset(a)) = v;
}
/* The instruction differential harness substitutes its independent memory
 * model here; the real accessors have a separate PowerPC differential test. */
#ifndef BATTLE_READ_B
#define BATTLE_READ_B(a) battle_read8(battle_memory, (a))
#define BATTLE_READ_W(a) battle_read16(battle_memory, (a))
#define BATTLE_READ_L(a) battle_read32(battle_memory, (a))
#define BATTLE_READ_W_PC(a) BATTLE_READ_W(a)
#define BATTLE_READ_L_PC(a) BATTLE_READ_L(a)
#if SH3_BATTLE_COMPACT_CODE_GUARD
/* Every region store already passed battle_ram_code_writable. It cannot
 * change translated instruction bytes, so a second invalidation test is
 * redundant. Keep the public battle_write helpers fully tracked. */
#define BATTLE_WRITE_B(a,v) (battle_memory[battle_ram_offset(a)]=(uint8_t)(v))
#define BATTLE_WRITE_W(a,v) (*(battle_ram_u16 *)(battle_memory+battle_ram_offset(a))=(uint16_t)(v))
#define BATTLE_WRITE_L(a,v) (*(battle_ram_u32 *)(battle_memory+battle_ram_offset(a))=(uint32_t)(v))
#else
#define BATTLE_WRITE_B(a,v) battle_write8(battle_memory, (a), (uint8_t)(v))
#define BATTLE_WRITE_W(a,v) battle_write16(battle_memory, (a), (uint16_t)(v))
#define BATTLE_WRITE_L(a,v) battle_write32(battle_memory, (a), (uint32_t)(v))
#endif
#endif
#endif
