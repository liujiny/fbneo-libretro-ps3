#ifndef KOV3_ARM9_TYPES_H
#define KOV3_ARM9_TYPES_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct Arm9VM {
    uint32_t r[16];
    uint32_t cpsr;
    uint32_t pc;
    int32_t  cycles;
    uint32_t exit_code;
    uint8_t *int_rom;
    uint8_t *arm_rom;
    uint8_t *arm_ram;
    uint8_t *vid_ram;
    uint8_t *ext_ram;
} Arm9VM;

typedef void (*Arm9BlockFn)(Arm9VM *vm);

Arm9BlockFn arm9_find_block(uint32_t pc_t);

uint8_t  arm9_mmio_read8(uint32_t addr);
uint16_t arm9_mmio_read16(uint32_t addr);
uint32_t arm9_mmio_read32(uint32_t addr);
void     arm9_mmio_write8(uint32_t addr, uint8_t val);
void     arm9_mmio_write16(uint32_t addr, uint16_t val);
void     arm9_mmio_write32(uint32_t addr, uint32_t val);

static inline uint32_t arm9_bswap32(uint32_t v) {
#ifdef WORDS_BIGENDIAN
    return ((v & 0x000000FFu) << 24) | ((v & 0x0000FF00u) << 8) | ((v & 0x00FF0000u) >> 8) | ((v & 0xFF000000u) >> 24);
#else
    return v;
#endif
}

static inline uint16_t arm9_bswap16(uint16_t v) {
#ifdef WORDS_BIGENDIAN
    return (uint16_t)((v >> 8) | (v << 8));
#else
    return v;
#endif
}

static inline uint32_t arm9_load32_le(const uint8_t *base, uint32_t off) {
#if defined(WORDS_BIGENDIAN) && (defined(__PPU__) || defined(__powerpc__) || defined(__PPC__))
    uint32_t v;
    __asm__("lwbrx %0,%1,%2" : "=r"(v) : "b"(base), "r"(off), "m"(*(const uint32_t *)(base + off)));
    return v;
#else
    return arm9_bswap32(*(const uint32_t *)(base + off));
#endif
}

static inline uint16_t arm9_load16_le(const uint8_t *base, uint32_t off) {
#if defined(WORDS_BIGENDIAN) && (defined(__PPU__) || defined(__powerpc__) || defined(__PPC__))
    uint32_t v;
    __asm__("lhbrx %0,%1,%2" : "=r"(v) : "b"(base), "r"(off), "m"(*(const uint16_t *)(base + off)));
    return (uint16_t)v;
#else
    return arm9_bswap16(*(const uint16_t *)(base + off));
#endif
}

static inline void arm9_store32_le(uint8_t *base, uint32_t off, uint32_t val) {
#if defined(WORDS_BIGENDIAN) && (defined(__PPU__) || defined(__powerpc__) || defined(__PPC__))
    __asm__("stwbrx %1,%2,%3" : "=m"(*(uint32_t *)(base + off)) : "r"(val), "b"(base), "r"(off));
#else
    *(uint32_t *)(base + off) = arm9_bswap32(val);
#endif
}

static inline void arm9_store16_le(uint8_t *base, uint32_t off, uint16_t val) {
#if defined(WORDS_BIGENDIAN) && (defined(__PPU__) || defined(__powerpc__) || defined(__PPC__))
    __asm__("sthbrx %1,%2,%3" : "=m"(*(uint16_t *)(base + off)) : "r"((uint32_t)val), "b"(base), "r"(off));
#else
    *(uint16_t *)(base + off) = arm9_bswap16(val);
#endif
}

static inline uint32_t arm9_read32(Arm9VM *vm, uint32_t addr) {
    addr &= 0x7FFFFFFFu;
    uint32_t rot = (addr & 3u) * 8u;
    uint32_t a = addr & ~3u;
    uint32_t res;
    if (__builtin_expect((a & 0x7FF80000u) == 0x20000000u, 1)) {
        res = arm9_load32_le(vm->arm_ram, a & 0x0007FFFFu);
        if (__builtin_expect(a == 0x200000B4u && res == 0u && vm->pc >= 0x10007298u && vm->pc <= 0x1000729eu, 0)) {
            if (*(const uint32_t *)(vm->arm_ram + 0x00B8u) == 0u) {
                vm->cycles = 0;
                vm->exit_code = 2;
            }
        }
    } else if ((a & 0x7F000000u) == 0x10000000u && a >= 0x10000010u) {
        res = arm9_load32_le(vm->arm_rom, a - 0x10000000u);
    } else if (a < 0x00004000u) {
        res = arm9_load32_le(vm->int_rom, a);
    } else if ((a & 0x7FFF0000u) == 0x02000000u) {
        res = arm9_load32_le(vm->ext_ram, a & 0x0000FFFFu);
    } else {
        res = arm9_mmio_read32(a);
    }
    if (__builtin_expect(rot != 0, 0)) {
        res = (res >> rot) | (res << (32u - rot));
    }
    return res;
}

static inline uint16_t arm9_read16(Arm9VM *vm, uint32_t addr) {
    addr &= 0x7FFFFFFEu;
    if (__builtin_expect((addr & 0x7FF80000u) == 0x20000000u, 1)) {
        return arm9_load16_le(vm->arm_ram, addr & 0x0007FFFFu);
    } else if ((addr & 0x7F000000u) == 0x10000000u && addr >= 0x10000010u) {
        return arm9_load16_le(vm->arm_rom, addr - 0x10000000u);
    } else if (addr < 0x00004000u) {
        return arm9_load16_le(vm->int_rom, addr);
    } else if ((addr & 0x7FFF0000u) == 0x02000000u) {
        return arm9_load16_le(vm->ext_ram, addr & 0x0000FFFFu);
    }
    return arm9_mmio_read16(addr);
}

static inline uint8_t arm9_read8(Arm9VM *vm, uint32_t addr) {
    addr &= 0x7FFFFFFFu;
    if (__builtin_expect((addr & 0x7FF80000u) == 0x20000000u, 1)) {
        return vm->arm_ram[addr & 0x0007FFFFu];
    } else if ((addr & 0x7F000000u) == 0x10000000u && addr >= 0x10000010u) {
        return vm->arm_rom[addr - 0x10000000u];
    } else if (addr < 0x00004000u) {
        return vm->int_rom[addr];
    } else if ((addr & 0x7FFF0000u) == 0x02000000u) {
        return vm->ext_ram[addr & 0x0000FFFFu];
    }
    return arm9_mmio_read8(addr);
}

static inline void arm9_write32(Arm9VM *vm, uint32_t addr, uint32_t val) {
    addr &= 0x7FFFFFFCu;
    if (__builtin_expect((addr & 0x7FF80000u) == 0x20000000u, 1)) {
        arm9_store32_le(vm->arm_ram, addr & 0x0007FFFFu, val);
        return;
    } else if ((addr & 0x7FFF0000u) == 0x02000000u) {
        arm9_store32_le(vm->ext_ram, addr & 0x0000FFFFu, val);
        return;
    }
    arm9_mmio_write32(addr, val);
}

static inline void arm9_write16(Arm9VM *vm, uint32_t addr, uint16_t val) {
    addr &= 0x7FFFFFFEu;
    if (__builtin_expect((addr & 0x7FF80000u) == 0x20000000u, 1)) {
        arm9_store16_le(vm->arm_ram, addr & 0x0007FFFFu, val);
        return;
    } else if ((addr & 0x7FFF0000u) == 0x02000000u) {
        arm9_store16_le(vm->ext_ram, addr & 0x0000FFFFu, val);
        return;
    }
    arm9_mmio_write16(addr, val);
}

static inline void arm9_write8(Arm9VM *vm, uint32_t addr, uint8_t val) {
    addr &= 0x7FFFFFFFu;
    if (__builtin_expect((addr & 0x7FF80000u) == 0x20000000u, 1)) {
        vm->arm_ram[addr & 0x0007FFFFu] = val;
        return;
    } else if ((addr & 0x7FFF0000u) == 0x02000000u) {
        vm->ext_ram[addr & 0x0000FFFFu] = val;
        return;
    }
    arm9_mmio_write8(addr, val);
}

static inline int arm9_cond_ok(uint32_t cpsr, uint32_t cond) {
    static const uint16_t lut[16] = {
        0xF0F0u, 0x0F0Fu, 0xCCCCu, 0x3333u,
        0xFF00u, 0x00FFu, 0xAAAAu, 0x5555u,
        0x0C0Cu, 0xF3F3u, 0xAA55u, 0x55AAu,
        0x0A05u, 0xF5FAu, 0xFFFFu, 0xFFFFu
    };
    return (lut[cond & 15u] >> (cpsr >> 28)) & 1;
}

static inline void arm9_reg_shift(uint32_t val, uint32_t sh, uint32_t stype, uint32_t cin, uint32_t *out, uint32_t *cout) {
    if (sh == 0) { *out = val; *cout = cin; return; }
    if (stype == 0) {
        *cout = (sh <= 32u) ? ((val >> (32u - sh)) & 1u) : 0u;
        *out = (sh < 32u) ? (val << sh) : 0u;
    } else if (stype == 1) {
        *cout = (sh <= 32u) ? ((val >> (sh - 1u)) & 1u) : 0u;
        *out = (sh < 32u) ? (val >> sh) : 0u;
    } else if (stype == 2) {
        *cout = (sh <= 32u) ? ((val >> (sh - 1u)) & 1u) : ((val >> 31) & 1u);
        *out = (sh < 32u) ? (uint32_t)((int32_t)val >> sh) : (uint32_t)((int32_t)val >> 31);
    } else {
        uint32_t s5 = sh & 31u;
        *out = s5 ? ((val >> s5) | (val << (32u - s5))) : val;
        *cout = (*out >> 31) & 1u;
    }
}

#ifdef __cplusplus
}
#endif
#endif
