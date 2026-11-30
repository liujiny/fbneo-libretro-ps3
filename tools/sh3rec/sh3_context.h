/**
 * sh3_context.h - SH-3 (Hitachi SH7709S) Execution Context & Memory Macros
 * Tailored for PS3 Cell PPU (PowerPC 64-bit, Big-Endian) Static Recompilation.
 *
 * Hardware Alignment Highlights:
 *  1. Zero Byte-Swapping: Both SH-3 and Cell PPU are native Big-Endian.
 *  2. Register Promotion: Functions load guest state into local variables.
 *     PPU GCC may spill locals under register pressure; inspect the generated
 *     assembly instead of assuming -O3 guarantees physical GPR residency.
 *  3. Inlined Fast Memory: Work RAM (0x0C000000, 16MB) and ROM (0x00000000, 4MB)
 *     are flat pointer dereferences (__builtin_expect) requiring zero MMIO traps.
 */

#ifndef SH3_CONTEXT_H
#define SH3_CONTEXT_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "sh3_battle_code_cache.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Status Register (SR) Bit Definitions */
#define SH3_SR_T        (1u << 0)  /* Condition T-bit */
#define SH3_SR_S        (1u << 1)  /* MAC saturation */
#define SH3_SR_IMASK    (0x0Fu << 4) /* Interrupt mask level */
#define SH3_SR_Q        (1u << 8)  /* Division step */
#define SH3_SR_M        (1u << 9)  /* Division step */
#define SH3_SR_FD       (1u << 15) /* FPU disable */
#define SH3_SR_BL       (1u << 28) /* Block interrupts */
#define SH3_SR_RB       (1u << 29) /* Register bank */
#define SH3_SR_MD       (1u << 30) /* Processor mode (1=Privileged) */

/* SH-3 Virtual Machine CPU Context */
typedef struct sh3_context_t {
    uint32_t r[16];     /* General-purpose registers R0-R15 (R15 is Stack Pointer) */
    uint32_t pc;        /* Current Program Counter */
    uint32_t ppc;       /* Previous Program Counter */
    uint32_t pr;        /* Procedure / Link Register (return address for bsr/jsr) */
    uint32_t sr;        /* Status Register */
    uint32_t gbr;       /* Global Base Register */
    uint32_t vbr;       /* Vector Base Register */
    uint32_t mach;      /* Multiply-Accumulate High (32-bit) */
    uint32_t macl;      /* Multiply-Accumulate Low (32-bit) */
    uint32_t t;         /* Dedicated T-bit cache for fast branch evaluation (0 or 1) */
    uint32_t spc;       /* Saved PC (for exceptions/interrupts) */
    uint32_t ssr;       /* Saved SR (for exceptions/interrupts) */
    int32_t  cycles;    /* Remaining cycles in the current timeslice */
    uint32_t exit_code; /* 0=continue; 1=yield; 2=irq; 3=halt; 0x100|imm=TRAPA */
    uint32_t r_bank[8]; /* Alternate bank R0_BANK - R7_BANK (active when SR.RB=1) */
} sh3_context_t;

typedef sh3_context_t Sh3VM;

#ifndef SH3_UPDATE_SR
#define SH3_UPDATE_SR(new_val) do { \
    uint32_t _n_sr = (new_val) & 0x700083f3u; \
    if ((sr ^ _n_sr) & (1u << 29)) { \
        uint32_t _bt; \
        _bt = ctx->r_bank[0]; ctx->r_bank[0] = r0; r0 = _bt; \
        _bt = ctx->r_bank[1]; ctx->r_bank[1] = r1; r1 = _bt; \
        _bt = ctx->r_bank[2]; ctx->r_bank[2] = r2; r2 = _bt; \
        _bt = ctx->r_bank[3]; ctx->r_bank[3] = r3; r3 = _bt; \
        _bt = ctx->r_bank[4]; ctx->r_bank[4] = r4; r4 = _bt; \
        _bt = ctx->r_bank[5]; ctx->r_bank[5] = r5; r5 = _bt; \
        _bt = ctx->r_bank[6]; ctx->r_bank[6] = r6; r6 = _bt; \
        _bt = ctx->r_bank[7]; ctx->r_bank[7] = r7; r7 = _bt; \
    } \
    sr = _n_sr; t = sr & 1; \
} while(0)
#endif

/* Function pointer signature for compiled static basic blocks */
typedef void (*sh3_block_fn)(sh3_context_t *ctx);
typedef sh3_block_fn Sh3BlockFn;

/* Global memory mapping pointers */
extern uint8_t *g_main_ram;   /* 16 MB Work RAM mapped at physical 0x0C000000 */
extern uint8_t *g_main_rom;   /* 4 MB NOR Flash mapped at physical 0x00000000 */
extern uint8_t *g_cache_ram;

/* Block Dispatcher Declaration (Zero BSS overhead switch-case) */
sh3_block_fn sh3_find_block(uint32_t pc);
void sh3_init_dispatch_table(void);
static inline sh3_block_fn sh3_lookup_block(uint32_t pc) {
    return sh3_find_block(pc);
}

/* MMIO Slow-Path Forward Declarations */
uint8_t  sh3_mmio_read8 (sh3_context_t *ctx, uint32_t addr);
uint16_t sh3_mmio_read16(sh3_context_t *ctx, uint32_t addr);
uint32_t sh3_mmio_read32(sh3_context_t *ctx, uint32_t addr);

void sh3_mmio_write8 (sh3_context_t *ctx, uint32_t addr, uint8_t  val);
void sh3_mmio_write16(sh3_context_t *ctx, uint32_t addr, uint16_t val);
void sh3_mmio_write32(sh3_context_t *ctx, uint32_t addr, uint32_t val);

/*
 * Fast Memory Access Macros:
 * On Cell PPU, native Big-Endian 32-bit load/store instructions (lwz / stw)
 * are issued directly without any byte reversal.
 */
static inline uint8_t sh3_read8(sh3_context_t *ctx, uint32_t addr) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        return g_main_ram[phys - 0x0C000000u];
    }
    if (__builtin_expect(phys < 0x00400000u, 1)) {
        return g_main_rom[phys];
    }
    return sh3_mmio_read8(ctx, addr);
}

static inline uint16_t sh3_read16(sh3_context_t *ctx, uint32_t addr) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        return *(const uint16_t*)(g_main_ram + (phys - 0x0C000000u));
    }
    if (__builtin_expect(phys < 0x00400000u, 1)) {
        return *(const uint16_t*)(g_main_rom + phys);
    }
    return sh3_mmio_read16(ctx, addr);
}

static inline uint32_t sh3_read32(sh3_context_t *ctx, uint32_t addr) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        return *(const uint32_t*)(g_main_ram + (phys - 0x0C000000u));
    }
    if (__builtin_expect(phys < 0x00400000u, 1)) {
        return *(const uint32_t*)(g_main_rom + phys);
    }
    return sh3_mmio_read32(ctx, addr);
}

static inline void sh3_write8(sh3_context_t *ctx, uint32_t addr, uint8_t val) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        sh3_battle_code_write(phys,1);
        g_main_ram[phys - 0x0C000000u] = val;
        return;
    }
    sh3_mmio_write8(ctx, addr, val);
}

static inline void sh3_write16(sh3_context_t *ctx, uint32_t addr, uint16_t val) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        sh3_battle_code_write(phys,2);
        *(uint16_t*)(g_main_ram + (phys - 0x0C000000u)) = val;
        return;
    }
    sh3_mmio_write16(ctx, addr, val);
}

static inline void sh3_write32(sh3_context_t *ctx, uint32_t addr, uint32_t val) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        sh3_battle_code_write(phys,4);
        *(uint32_t*)(g_main_ram + (phys - 0x0C000000u)) = val;
        return;
    }
    sh3_mmio_write32(ctx, addr, val);
}

/* PC-relative literal pool constant reads (strictly read-only) */
static inline uint16_t sh3_read16_pc(sh3_context_t *ctx, uint32_t addr) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        return *(const uint16_t*)(g_main_ram + (phys - 0x0C000000u));
    }
    return *(const uint16_t*)(g_main_rom + (phys & 0x003FFFFFu));
}

static inline uint32_t sh3_read32_pc(sh3_context_t *ctx, uint32_t addr) {
    uint32_t phys = addr & 0x1FFFFFFFu;
    if (__builtin_expect(phys >= 0x0C000000u && phys < 0x0D000000u, 1)) {
        return *(const uint32_t*)(g_main_ram + (phys - 0x0C000000u));
    }
    return *(const uint32_t*)(g_main_rom + (phys & 0x003FFFFFu));
}

/* Simplified shorthand macros used by the C code generator */
#define READ_B(addr)         sh3_read8(ctx, (addr))
#define READ_W(addr)         sh3_read16(ctx, (addr))
#define READ_L(addr)         sh3_read32(ctx, (addr))

#define WRITE_B(addr, val)   sh3_write8(ctx, (addr), (uint8_t)(val))
#define WRITE_W(addr, val)   sh3_write16(ctx, (addr), (uint16_t)(val))
#define WRITE_L(addr, val)   sh3_write32(ctx, (addr), (uint32_t)(val))

#define READ_W_PC(addr)      sh3_read16_pc(ctx, (addr))
#define READ_L_PC(addr)      sh3_read32_pc(ctx, (addr))

#ifdef __cplusplus
}
#endif

#endif /* SH3_CONTEXT_H */
