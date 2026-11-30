#ifndef SH3_TYPES_H
#define SH3_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#define SH3_FROM_BE16(v) __builtin_bswap16(v)
#define SH3_FROM_BE32(v) __builtin_bswap32(v)
#define SH3_TO_BE16(v)   __builtin_bswap16(v)
#define SH3_TO_BE32(v)   __builtin_bswap32(v)
#else
#define SH3_FROM_BE16(v) (v)
#define SH3_FROM_BE32(v) (v)
#define SH3_TO_BE16(v)   (v)
#define SH3_TO_BE32(v)   (v)
#endif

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

#define IBARA_HASH_SIZE 131072u
#define IBARA_HASH_MASK (IBARA_HASH_SIZE - 1u)
typedef struct {
    uint32_t pc;
    Sh3BlockFn fn;
} Sh3HashEntry;
extern Sh3HashEntry g_block_hash[IBARA_HASH_SIZE];

static inline void sh3_hash_insert(uint32_t pc, Sh3BlockFn fn) {
    uint32_t masked = pc & 0x0fffffffu;
    uint32_t idx = (((masked >> 1) * 0x9e3779b1u) >> 15) & IBARA_HASH_MASK;
    while (g_block_hash[idx].fn && g_block_hash[idx].pc != masked) {
        idx = (idx + 1u) & IBARA_HASH_MASK;
    }
    g_block_hash[idx].pc = masked;
    g_block_hash[idx].fn = fn;
}

static inline Sh3BlockFn sh3_find_block(uint32_t pc) {
    static Sh3HashEntry s_l1[256];
    uint32_t masked = pc & 0x0fffffffu;
    Sh3HashEntry *c = &s_l1[(masked >> 1) & 255u];
    if (__builtin_expect(c->pc == masked && c->fn != 0, 1)) return c->fn;
    uint32_t idx = (((masked >> 1) * 0x9e3779b1u) >> 15) & IBARA_HASH_MASK;
    for (;;) {
        Sh3BlockFn fn = g_block_hash[idx].fn;
        if (!fn) return 0;
        if (g_block_hash[idx].pc == masked) {
            c->pc = masked;
            c->fn = fn;
            return fn;
        }
        idx = (idx + 1u) & IBARA_HASH_MASK;
    }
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
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }
    if (norm < 0x00400000u) {
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_rom + norm));
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }
    if (norm < 0x00400000u) {
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_rom + norm));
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
        *(uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = SH3_TO_BE16(v);
        return;
    }
    cv1k_write_w(vm, addr, v);
}

ALWAYS_INLINE void cv1k_fast_write_l(Sh3VM *vm, uint32_t addr, uint32_t v) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        *(uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)) = SH3_TO_BE32(v);
        return;
    }
    cv1k_write_l(vm, addr, v);
}

ALWAYS_INLINE uint16_t cv1k_fast_read_w_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }
    if (norm < 0x00400000u) {
        return SH3_FROM_BE16(*(const uint16_t *)(g_main_rom + norm));
    }
    return cv1k_read_w(vm, addr);
}

ALWAYS_INLINE uint32_t cv1k_fast_read_l_pc(Sh3VM *vm, uint32_t addr) {
    uint32_t norm = addr & 0x1fffffffu;
    if (__builtin_expect((norm & 0x1f000000u) == 0x0c000000u, 1)) {
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_ram + ((norm - 0x0c000000u) & 0x007fffffu)));
    }
    if (norm < 0x00400000u) {
        return SH3_FROM_BE32(*(const uint32_t *)(g_main_rom + norm));
    }
    return cv1k_read_l(vm, addr);
}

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
