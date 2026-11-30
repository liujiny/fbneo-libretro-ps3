#ifndef SH3_TYPES_H
#define SH3_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define SH3_UPDATE_SR(new_val) do { \
    uint32_t _n_sr = (new_val) & 0x700083f3u; \
    if ((sr ^ _n_sr) & (1u << 29)) { \
        uint32_t _bt; \
        _bt = vm->r_bank[0]; vm->r_bank[0] = r0; r0 = _bt; \
        _bt = vm->r_bank[1]; vm->r_bank[1] = r1; r1 = _bt; \
        _bt = vm->r_bank[2]; vm->r_bank[2] = r2; r2 = _bt; \
        _bt = vm->r_bank[3]; vm->r_bank[3] = r3; r3 = _bt; \
        _bt = vm->r_bank[4]; vm->r_bank[4] = r4; r4 = _bt; \
        _bt = vm->r_bank[5]; vm->r_bank[5] = r5; r5 = _bt; \
        _bt = vm->r_bank[6]; vm->r_bank[6] = r6; r6 = _bt; \
        _bt = vm->r_bank[7]; vm->r_bank[7] = r7; r7 = _bt; \
    } \
    sr = _n_sr; t = sr & 1; \
} while(0)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Sh3VM {
    uint32_t r[16];
    uint32_t pc;
    uint32_t ppc;
    uint32_t pr;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t t;
    uint32_t spc;
    uint32_t ssr;
    int32_t  cycles;
    uint32_t exit_code;
    uint32_t r_bank[8];
} Sh3VM;

typedef void (*Sh3BlockFn)(Sh3VM *vm);

extern uint8_t *g_main_ram;
extern uint8_t *g_main_rom;
extern uint8_t *g_cache_ram;

#ifdef MMPORK_COMPACT_DISPATCH
#define MMPORK_ROM_BLOCKS 262144
#define MMPORK_RAM_BLOCKS 524288
#else
#define MMPORK_ROM_BLOCKS 2097152
#define MMPORK_RAM_BLOCKS 2097152
#endif
extern Sh3BlockFn g_rom_blocks[MMPORK_ROM_BLOCKS];
extern Sh3BlockFn g_ram_blocks[MMPORK_RAM_BLOCKS];

static inline Sh3BlockFn sh3_find_block(uint32_t pc) {
    typedef struct { uint32_t pc; Sh3BlockFn fn; } Sh3L1Entry;
    static Sh3L1Entry s_l1[256];
    uint32_t masked = pc & 0x0fffffffu;
    Sh3L1Entry *c = &s_l1[(masked >> 1) & 255u];
    if (__builtin_expect(c->pc == masked && c->fn != 0, 1)) return c->fn;
    Sh3BlockFn fn = 0;
    if (masked >= 0x0c000000u) {
        uint32_t idx = (masked - 0x0c000000u) >> 1;
        fn = (idx < MMPORK_RAM_BLOCKS) ? g_ram_blocks[idx] : 0;
    } else {
        uint32_t idx = masked >> 1;
        fn = (idx < MMPORK_ROM_BLOCKS) ? g_rom_blocks[idx] : 0;
    }
    if (fn) { c->pc = masked; c->fn = fn; }
    return fn;
}

uint8_t  cv1k_read_b(Sh3VM *vm, uint32_t addr);
uint16_t cv1k_read_w(Sh3VM *vm, uint32_t addr);
uint32_t cv1k_read_l(Sh3VM *vm, uint32_t addr);

void cv1k_write_b(Sh3VM *vm, uint32_t addr, uint8_t v);
void cv1k_write_w(Sh3VM *vm, uint32_t addr, uint16_t v);
void cv1k_write_l(Sh3VM *vm, uint32_t addr, uint32_t v);

uint16_t cv1k_read_w_pc(Sh3VM *vm, uint32_t addr);
uint32_t cv1k_read_l_pc(Sh3VM *vm, uint32_t addr);

#ifndef ALWAYS_INLINE
#if defined(__GNUC__)
#define ALWAYS_INLINE __attribute__((always_inline)) static inline
#else
#define ALWAYS_INLINE static inline
#endif
#endif

ALWAYS_INLINE uint8_t cv1k_fast_read_b(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return g_main_ram[(norm - 0x0c000000u) & 0x007fffffu];
    }
    if (norm < 0x00400000u) {
        return g_main_rom[norm];
    }
    return cv1k_read_b(vm, addr);
}

ALWAYS_INLINE uint16_t cv1k_fast_read_w(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return *(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu));
    }
    if (norm < 0x00400000u) {
        return *(const uint16_t *)(g_main_rom + norm);
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return *(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu));
    }
    if (norm < 0x00400000u) {
        return *(const uint32_t *)(g_main_rom + norm);
    }
    return cv1k_read_l(vm, addr);
}

ALWAYS_INLINE void cv1k_fast_write_b(Sh3VM *vm, uint32_t addr, uint8_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        g_main_ram[(norm - 0x0c000000u) & 0x007fffffu] = v;
        return;
    }
    cv1k_write_b(vm, addr, v);
}

ALWAYS_INLINE void cv1k_fast_write_w(Sh3VM *vm, uint32_t addr, uint16_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        *(uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = v;
        return;
    }
    cv1k_write_w(vm, addr, v);
}

ALWAYS_INLINE void cv1k_fast_write_l(Sh3VM *vm, uint32_t addr, uint32_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        *(uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = v;
        return;
    }
    cv1k_write_l(vm, addr, v);
}

ALWAYS_INLINE uint16_t cv1k_fast_read_w_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return *(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu));
    }
    if (norm < 0x00400000u) {
        return *(const uint16_t *)(g_main_rom + norm);
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return *(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu));
    }
    if (norm < 0x00400000u) {
        return *(const uint32_t *)(g_main_rom + norm);
    }
    return cv1k_read_l(vm, addr);
}

/* Fast direct memory macros */
#define READ_B(addr)      cv1k_fast_read_b(vm, addr)
#define READ_W(addr)      cv1k_fast_read_w(vm, addr)
#define READ_L(addr)      cv1k_fast_read_l(vm, addr)

#define WRITE_B(addr, v)  cv1k_fast_write_b(vm, addr, v)
#define WRITE_W(addr, v)  cv1k_fast_write_w(vm, addr, v)
#define WRITE_L(addr, v)  cv1k_fast_write_l(vm, addr, v)

#define READ_W_PC(addr)   cv1k_fast_read_w_pc(vm, addr)
#define READ_L_PC(addr)   cv1k_fast_read_l_pc(vm, addr)

void sh3_interpret_block(Sh3VM *vm);
void sh3_init_dispatch_table(void);

#ifdef __cplusplus
}
#endif

#endif /* SH3_TYPES_H */
