#ifndef MMPORK_LZSS_KERNEL_H
#define MMPORK_LZSS_KERNEL_H

static void mmpork_lzss_kernel(Sh3VM *vm, uint32_t entry_pc) {
    Sh3VM *ctx = vm; (void)ctx;
    uint32_t r0 = vm->r[0], r1 = vm->r[1], r2 = vm->r[2], r3 = vm->r[3];
    uint32_t r4 = vm->r[4], r5 = vm->r[5], r6 = vm->r[6], r7 = vm->r[7];
    uint32_t r8 = vm->r[8], r9 = vm->r[9], r10 = vm->r[10], r11 = vm->r[11];
    uint32_t r12 = vm->r[12], r13 = vm->r[13], t = vm->t;
    int32_t cycles = vm->cycles;
    uint32_t exit_target = 0;

    switch (entry_pc) {
        case 0x0c06af8cu: goto L_0c06af8c;
        case 0x0c06af90u: goto L_0c06af90;
        case 0x0c06af94u: goto L_0c06af94;
        case 0x0c06af9au: goto L_0c06af9a;
        case 0x0c06af9cu: goto L_0c06af9c;
        case 0x0c06afa0u: goto L_0c06afa0;
        case 0x0c06afa4u: goto L_0c06afa4;
        case 0x0c06afa8u: goto L_0c06afa8;
        case 0x0c06b000u: goto L_0c06b000;
        case 0x0c06b01au: goto L_0c06b01a;
        case 0x0c06b01cu: goto L_0c06b01c;
        case 0x0c06b03au: goto L_0c06b03a;
        case 0x0c06b03cu: goto L_0c06b03c;
        case 0x0c06b03eu: goto L_0c06b03e;
        case 0x0c06b040u: goto L_0c06b040;
        case 0x0c06b04au: goto L_0c06b04a;
        default: return;
    }

#define LZSS_CHECK_YIELD(next_pc, next_label) do { \
    if (__builtin_expect(cycles <= 0 || vm->exit_code, 0)) { \
        vm->pc = (next_pc); \
        goto L_writeback; \
    } \
    goto next_label; \
} while (0)

L_0c06af8c:
    r7 = (int32_t)(int8_t)READ_B(r10); r10 += 1;
    r4 = 8;
    t = ((int32_t)r7 >= 0);
    cycles -= 4;
    if (!t) LZSS_CHECK_YIELD(0x0c06b000u, L_0c06b000);
    LZSS_CHECK_YIELD(0x0c06af94u, L_0c06af94);

L_0c06af90:
    t = ((int32_t)r7 >= 0);
    cycles -= 2;
    if (!t) LZSS_CHECK_YIELD(0x0c06b000u, L_0c06b000);
    LZSS_CHECK_YIELD(0x0c06af94u, L_0c06af94);

L_0c06af94:
    r2 = (int32_t)(int8_t)READ_B(r5); r5 += 1;
    WRITE_B(r3, (uint8_t)r2);
    r3 += 1;
    r6--; t = (r6 == 0);
    r0 = r7;
    cycles -= 5;
    if (t) { exit_target = 0x0c06afe0u; goto L_writeback_exit; }
    LZSS_CHECK_YIELD(0x0c06afa0u, L_0c06afa0);

L_0c06af9a:
    r6--; t = (r6 == 0);
    r0 = r7;
    cycles -= 2;
    if (t) { exit_target = 0x0c06afe0u; goto L_writeback_exit; }
    LZSS_CHECK_YIELD(0x0c06afa0u, L_0c06afa0);

L_0c06af9c:
    r0 = r7;
    cycles -= 1;
    if (t) { exit_target = 0x0c06afe0u; goto L_writeback_exit; }
    LZSS_CHECK_YIELD(0x0c06afa0u, L_0c06afa0);

L_0c06afa0:
    r0 += r0;
    r4--; t = (r4 == 0);
    r7 = (int32_t)(int8_t)r0;
    cycles -= 3;
    if (!t) LZSS_CHECK_YIELD(0x0c06af90u, L_0c06af90);
    LZSS_CHECK_YIELD(0x0c06afa8u, L_0c06afa8);

L_0c06afa4:
    r7 = (int32_t)(int8_t)r0;
    cycles -= 1;
    if (!t) LZSS_CHECK_YIELD(0x0c06af90u, L_0c06af90);
    LZSS_CHECK_YIELD(0x0c06afa8u, L_0c06afa8);

L_0c06afa8:
    r4 = READ_L_PC(0x0c06b210);
    r7 = READ_L(r4);
    t = ((uint32_t)r7 >= (uint32_t)r11);
    cycles -= 4;
    if (!t) LZSS_CHECK_YIELD(0x0c06af8cu, L_0c06af8c);
    exit_target = 0x0c06afb0u;
    goto L_writeback_exit;

L_0c06b000:
    r0 = (int32_t)(int16_t)READ_W(r9); r9 += 2;
    r2 = r3;
    r8 = (uint16_t)r0;
    r8 >>= 2;
    t = r8 & 1; r8 >>= 1;
    r8 >>= 2;
    r2 -= r8;
    r0 &= 0x1f;
    r0 += 3;
    r8 = 3;
    t = ((uint32_t)r0 > (uint32_t)r8);
    {
        uint32_t cond_taken = (!t);
        t = (r0 & r0) == 0;
        cycles -= 12;
        if (cond_taken) LZSS_CHECK_YIELD(0x0c06b03cu, L_0c06b03c);
        LZSS_CHECK_YIELD(0x0c06b01au, L_0c06b01a);
    }

L_0c06b01a:
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r0 += -4;
    WRITE_B(r3, (uint8_t)r1);
    t = ((uint32_t)r0 > (uint32_t)r8);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r3 += 1;
    cycles -= 15;
    if (t) LZSS_CHECK_YIELD(0x0c06b01cu, L_0c06b01c);
    LZSS_CHECK_YIELD(0x0c06b03au, L_0c06b03a);

L_0c06b01c:
#ifdef MMPORK_BULK_BYTE_COPY
    {
        const uint32_t src = r2 & 0x1fffffffu, dst = r3 & 0x1fffffffu;
        const uint32_t from = src & 0x007fffffu, to = dst & 0x007fffffu;
        if (!vm->exit_code && cycles > 0 && r0 >= r8 &&
            src >= 0x0c000000u && src < 0x0d000000u &&
            dst >= 0x0c000000u && dst < 0x0d000000u) {
            const uint32_t difference = r0 - r8;
            const uint32_t remaining = difference ? (difference - 1) / 4 + 1 : 1;
            const uint32_t budget = (cycles - 1) / 14 + 1;
            const uint32_t iterations = remaining < budget ? remaining : budget;
            if (iterations <= r0 / 4 &&
                iterations <= (0x00800000u - from) / 4 && iterations <= (0x00800000u - to) / 4) {
                const uint32_t bytes = 4 * iterations;
                if (from + bytes <= to || to + bytes <= from) {
                    __builtin_memcpy(g_main_ram + to, g_main_ram + from, bytes);
                } else if (to == from + 1u) {
                    __builtin_memset(g_main_ram + to, g_main_ram[from], bytes);
                } else {
                    uint8_t *d = g_main_ram + to;
                    const uint8_t *s = g_main_ram + from;
                    for (uint32_t k = 0; k < bytes; ++k) d[k] = s[k];
                }
                r0 -= bytes;
                r1 = (int32_t)(int8_t)g_main_ram[to + bytes - 1];
                r2 += bytes;
                r3 += bytes;
                t = r0 > r8;
                cycles -= 14 * (int)iterations;
                if (!t) LZSS_CHECK_YIELD(0x0c06b03au, L_0c06b03a);
                vm->pc = 0x0c06b01cu;
                goto L_writeback;
            }
        }
    }
#endif
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r0 += -4;
    WRITE_B(r3, (uint8_t)r1);
    t = ((uint32_t)r0 > (uint32_t)r8);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r1 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r3 += 1;
    WRITE_B(r3, (uint8_t)r1);
    r3 += 1;
    cycles -= 14;
    if (t) LZSS_CHECK_YIELD(0x0c06b01cu, L_0c06b01c);
    LZSS_CHECK_YIELD(0x0c06b03au, L_0c06b03a);

L_0c06b03a:
    t = (r0 & r0) == 0;
    cycles -= 2;
    if (t) LZSS_CHECK_YIELD(0x0c06af9au, L_0c06af9a);
    LZSS_CHECK_YIELD(0x0c06b03eu, L_0c06b03e);

L_0c06b03c:
    cycles -= 1;
    if (t) LZSS_CHECK_YIELD(0x0c06af9au, L_0c06af9a);
    LZSS_CHECK_YIELD(0x0c06b03eu, L_0c06b03e);

L_0c06b03e:
    r8 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r0--; t = (r0 == 0);
    WRITE_B(r3, (uint8_t)r8);
    r3 += 1;
    cycles -= 5;
    if (!t) LZSS_CHECK_YIELD(0x0c06b040u, L_0c06b040);
    LZSS_CHECK_YIELD(0x0c06b04au, L_0c06b04a);

L_0c06b040:
    r8 = (int32_t)(int8_t)READ_B(r2); r2 += 1;
    r0--; t = (r0 == 0);
    WRITE_B(r3, (uint8_t)r8);
    r3 += 1;
    cycles -= 4;
    if (!t) LZSS_CHECK_YIELD(0x0c06b040u, L_0c06b040);
    LZSS_CHECK_YIELD(0x0c06b04au, L_0c06b04a);

L_0c06b04a:
    r6--; t = (r6 == 0);
    cycles -= 2;
    LZSS_CHECK_YIELD(0x0c06af9cu, L_0c06af9c);

#undef LZSS_CHECK_YIELD

L_writeback_exit:
    vm->pc = exit_target;
L_writeback:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3;
    vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7;
    vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11;
    vm->r[12]=r12; vm->r[13]=r13; vm->t=t; vm->cycles=cycles;
    if (exit_target && __builtin_expect(cycles > 0 && !vm->exit_code, 1)) {
        if (exit_target == 0x0c06afe0u) return block_0c06afe0(vm);
        if (exit_target == 0x0c06afb0u) return block_0c06afb0(vm);
    }
}

#endif
