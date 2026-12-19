#include "sh3_types.h"

#ifdef __cplusplus
extern "C" {
#endif

static inline uint16_t mmpork_hot_ext_op(uint32_t pc) {
    return *(const uint16_t *)(g_main_ram + ((pc - 0x0c000000u) & 0x007fffffu));
}

static void mmpork_hot_ext_0c079f02(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c079f02u: goto blk_0c079f02;
    case 0x0c079f06u: goto blk_0c079f06;
    case 0x0c079f3cu: goto blk_0c079f3c;
    case 0x0c079f50u: goto blk_0c079f50;
    case 0x0c079f52u: goto blk_0c079f52;
    case 0x0c079f54u: goto blk_0c079f54;
    case 0x0c079f56u: goto blk_0c079f56;
    case 0x0c079f58u: goto blk_0c079f58;
    case 0x0c079f5au: goto blk_0c079f5a;
    case 0x0c079f5cu: goto blk_0c079f5c;
    case 0x0c079f5eu: goto blk_0c079f5e;
    case 0x0c079f60u: goto blk_0c079f60;
    case 0x0c079f62u: goto blk_0c079f62;
    case 0x0c079f64u: goto blk_0c079f64;
    case 0x0c079f66u: goto blk_0c079f66;
    case 0x0c079f68u: goto blk_0c079f68;
    case 0x0c079f6au: goto blk_0c079f6a;
    case 0x0c079f6cu: goto blk_0c079f6c;
    case 0x0c079f6eu: goto blk_0c079f6e;
    case 0x0c079f70u: goto blk_0c079f70;
    case 0x0c079f72u: goto blk_0c079f72;
    case 0x0c079f74u: goto blk_0c079f74;
    case 0x0c079f76u: goto blk_0c079f76;
    case 0x0c079f78u: goto blk_0c079f78;
    case 0x0c079f7au: goto blk_0c079f7a;
    case 0x0c079f7cu: goto blk_0c079f7c;
    case 0x0c079f7eu: goto blk_0c079f7e;
    case 0x0c079f80u: goto blk_0c079f80;
    case 0x0c079f82u: goto blk_0c079f82;
    case 0x0c079f84u: goto blk_0c079f84;
    case 0x0c079f86u: goto blk_0c079f86;
    case 0x0c079f88u: goto blk_0c079f88;
    case 0x0c079f8au: goto blk_0c079f8a;
    case 0x0c079f8cu: goto blk_0c079f8c;
    case 0x0c079f8eu: goto blk_0c079f8e;
    case 0x0c07a232u: goto blk_0c07a232;
    case 0x0c07a27cu: goto blk_0c07a27c;
    case 0x0c07a316u: goto blk_0c07a316;
    case 0x0c07a322u: goto blk_0c07a322;
    case 0x0c07b3b4u: goto blk_0c07b3b4;
    case 0x0c07b3b6u: goto blk_0c07b3b6;
    case 0x0c07b3b8u: goto blk_0c07b3b8;
    case 0x0c07b3bau: goto blk_0c07b3ba;
    case 0x0c07b3bcu: goto blk_0c07b3bc;
    case 0x0c07b3beu: goto blk_0c07b3be;
    case 0x0c07b3c0u: goto blk_0c07b3c0;
    case 0x0c07b3c2u: goto blk_0c07b3c2;
    case 0x0c07b3c4u: goto blk_0c07b3c4;
    case 0x0c07b3c6u: goto blk_0c07b3c6;
    case 0x0c07b3c8u: goto blk_0c07b3c8;
    case 0x0c07b3cau: goto blk_0c07b3ca;
    case 0x0c07b3ccu: goto blk_0c07b3cc;
    case 0x0c07b3ceu: goto blk_0c07b3ce;
    case 0x0c07b3d0u: goto blk_0c07b3d0;
    case 0x0c07b3d2u: goto blk_0c07b3d2;
    case 0x0c07b3d4u: goto blk_0c07b3d4;
    case 0x0c07b3d6u: goto blk_0c07b3d6;
    case 0x0c07b3d8u: goto blk_0c07b3d8;
    case 0x0c07b414u: goto blk_0c07b414;
    case 0x0c07b416u: goto blk_0c07b416;
    case 0x0c07b418u: goto blk_0c07b418;
    case 0x0c07b41au: goto blk_0c07b41a;
    case 0x0c07b41cu: goto blk_0c07b41c;
    case 0x0c07b41eu: goto blk_0c07b41e;
    case 0x0c07b420u: goto blk_0c07b420;
    case 0x0c07b422u: goto blk_0c07b422;
    case 0x0c07b424u: goto blk_0c07b424;
    case 0x0c07b426u: goto blk_0c07b426;
    case 0x0c07b428u: goto blk_0c07b428;
    case 0x0c07b42au: goto blk_0c07b42a;
    case 0x0c07b42cu: goto blk_0c07b42c;
    case 0x0c07b42eu: goto blk_0c07b42e;
    case 0x0c07b430u: goto blk_0c07b430;
    case 0x0c07b432u: goto blk_0c07b432;
    case 0x0c07b434u: goto blk_0c07b434;
    case 0x0c07b436u: goto blk_0c07b436;
    case 0x0c07b438u: goto blk_0c07b438;
    case 0x0c07b43au: goto blk_0c07b43a;
    case 0x0c07b43cu: goto blk_0c07b43c;
    case 0x0c07b43eu: goto blk_0c07b43e;
    case 0x0c07b440u: goto blk_0c07b440;
    case 0x0c07b442u: goto blk_0c07b442;
    case 0x0c07b444u: goto blk_0c07b444;
    case 0x0c07b446u: goto blk_0c07b446;
    case 0x0c07b448u: goto blk_0c07b448;
    case 0x0c07b44au: goto blk_0c07b44a;
    case 0x0c07b48au: goto blk_0c07b48a;
    case 0x0c07b48cu: goto blk_0c07b48c;
    case 0x0c07b48eu: goto blk_0c07b48e;
    case 0x0c07b490u: goto blk_0c07b490;
    case 0x0c07b492u: goto blk_0c07b492;
    case 0x0c07b494u: goto blk_0c07b494;
    case 0x0c07b496u: goto blk_0c07b496;
    case 0x0c07b498u: goto blk_0c07b498;
    case 0x0c07b49au: goto blk_0c07b49a;
    case 0x0c07b49cu: goto blk_0c07b49c;
    case 0x0c07b49eu: goto blk_0c07b49e;
    case 0x0c07b4a2u: goto blk_0c07b4a2;
    case 0x0c07b4a4u: goto blk_0c07b4a4;
    case 0x0c07b4a6u: goto blk_0c07b4a6;
    case 0x0c07b4a8u: goto blk_0c07b4a8;
    case 0x0c07b4aau: goto blk_0c07b4aa;
    case 0x0c07b4acu: goto blk_0c07b4ac;
    case 0x0c07b4aeu: goto blk_0c07b4ae;
    case 0x0c07b4b0u: goto blk_0c07b4b0;
    case 0x0c07b4b2u: goto blk_0c07b4b2;
    case 0x0c07b4b4u: goto blk_0c07b4b4;
    case 0x0c07b4b6u: goto blk_0c07b4b6;
    case 0x0c07b4b8u: goto blk_0c07b4b8;
    case 0x0c07b4bau: goto blk_0c07b4ba;
    case 0x0c07b4bcu: goto blk_0c07b4bc;
    case 0x0c07b4beu: goto blk_0c07b4be;
    case 0x0c07b4c0u: goto blk_0c07b4c0;
    case 0x0c07b4c2u: goto blk_0c07b4c2;
    case 0x0c07b4c4u: goto blk_0c07b4c4;
    case 0x0c07b4c6u: goto blk_0c07b4c6;
    case 0x0c07b4cau: goto blk_0c07b4ca;
    case 0x0c07b4ccu: goto blk_0c07b4cc;
    case 0x0c07b4ceu: goto blk_0c07b4ce;
    case 0x0c07b4d0u: goto blk_0c07b4d0;
    case 0x0c07b4d2u: goto blk_0c07b4d2;
    case 0x0c07b4d4u: goto blk_0c07b4d4;
    case 0x0c07b4d6u: goto blk_0c07b4d6;
    case 0x0c07b4d8u: goto blk_0c07b4d8;
    case 0x0c07b4dau: goto blk_0c07b4da;
    case 0x0c07b4dcu: goto blk_0c07b4dc;
    case 0x0c07b4deu: goto blk_0c07b4de;
    case 0x0c07b4e0u: goto blk_0c07b4e0;
    default: goto done;
    }
blk_0c079f02: {
    pc=0x0c079f02u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c079f02u) != 0x8f25u) goto yield;
    if (mmpork_hot_ext_op(0x0c079f04u) != 0x6b33u) goto yield;
    const int taken = (!t) != 0;
    r11 = r3;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c079f50; }
    goto blk_0c079f06;
}
blk_0c079f06: {
    pc=0x0c079f06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f06u) != 0xd5a7u) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07a1a4);
    cycles -= 1;
    pc=0x0c079f08u; goto done;
}
blk_0c079f3c: {
    pc=0x0c079f3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f3cu) != 0x7d14u) goto yield;
    r13 += 20;
    cycles -= 1;
    pc=0x0c079f3eu; goto done;
}
blk_0c079f50: {
    pc=0x0c079f50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f50u) != 0xd795u) goto yield;
    if (!((uint32_t)(0x0c07a1a8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07a1a8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07a1a8)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c07a1a8);
    cycles -= 1;
    goto blk_0c079f52;
}
blk_0c079f52: {
    pc=0x0c079f52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f52u) != 0xd394u) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07a1a4)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c07a1a4);
    cycles -= 1;
    goto blk_0c079f54;
}
blk_0c079f54: {
    pc=0x0c079f54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f54u) != 0x6c71u) goto yield;
    r12 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c079f56;
}
blk_0c079f56: {
    pc=0x0c079f56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f56u) != 0x6532u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r3);
    cycles -= 1;
    goto blk_0c079f58;
}
blk_0c079f58: {
    pc=0x0c079f58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f58u) != 0x68cdu) goto yield;
    r8 = (uint16_t)r12;
    cycles -= 1;
    goto blk_0c079f5a;
}
blk_0c079f5a: {
    pc=0x0c079f5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f5au) != 0x358cu) goto yield;
    r5 += r8;
    cycles -= 1;
    goto blk_0c079f5c;
}
blk_0c079f5c: {
    pc=0x0c079f5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f5cu) != 0x2352u) goto yield;
    WRITE_L(r3, r5);
    cycles -= 1;
    goto blk_0c079f5e;
}
blk_0c079f5e: {
    pc=0x0c079f5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f5eu) != 0xe800u) goto yield;
    r8 = 0;
    cycles -= 1;
    goto blk_0c079f60;
}
blk_0c079f60: {
    pc=0x0c079f60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f60u) != 0xd489u) goto yield;
    if (!((uint32_t)(0x0c07a188)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07a188)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07a188)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c07a188);
    cycles -= 1;
    goto blk_0c079f62;
}
blk_0c079f62: {
    pc=0x0c079f62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f62u) != 0x6542u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r4);
    cycles -= 1;
    goto blk_0c079f64;
}
blk_0c079f64: {
    pc=0x0c079f64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f64u) != 0xec7cu) goto yield;
    r12 = 124;
    cycles -= 1;
    goto blk_0c079f66;
}
blk_0c079f66: {
    pc=0x0c079f66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f66u) != 0x3cecu) goto yield;
    r12 += r14;
    cycles -= 1;
    goto blk_0c079f68;
}
blk_0c079f68: {
    pc=0x0c079f68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f68u) != 0x52c2u) goto yield;
    if (!((uint32_t)(r12 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12 + 0x8)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r12 + 0x8);
    cycles -= 1;
    goto blk_0c079f6a;
}
blk_0c079f6a: {
    pc=0x0c079f6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f6au) != 0x6093u) goto yield;
    r0 = r9;
    cycles -= 1;
    goto blk_0c079f6c;
}
blk_0c079f6c: {
    pc=0x0c079f6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f6cu) != 0x7204u) goto yield;
    r2 += 4;
    cycles -= 1;
    goto blk_0c079f6e;
}
blk_0c079f6e: {
    pc=0x0c079f6eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f6eu) != 0x1c22u) goto yield;
    WRITE_L(r12 + 0x8, r2);
    cycles -= 1;
    goto blk_0c079f70;
}
blk_0c079f70: {
    pc=0x0c079f70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f70u) != 0x308cu) goto yield;
    r0 += r8;
    cycles -= 1;
    goto blk_0c079f72;
}
blk_0c079f72: {
    pc=0x0c079f72u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f72u) != 0x2d52u) goto yield;
    WRITE_L(r13, r5);
    cycles -= 1;
    goto blk_0c079f74;
}
blk_0c079f74: {
    pc=0x0c079f74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f74u) != 0x72fcu) goto yield;
    r2 += -4;
    cycles -= 1;
    goto blk_0c079f76;
}
blk_0c079f76: {
    pc=0x0c079f76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f76u) != 0x6a26u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r2); r2 += 4;
    cycles -= 1;
    goto blk_0c079f78;
}
blk_0c079f78: {
    pc=0x0c079f78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f78u) != 0x7801u) goto yield;
    r8 += 1;
    cycles -= 1;
    goto blk_0c079f7a;
}
blk_0c079f7a: {
    pc=0x0c079f7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f7au) != 0x6b32u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r3);
    cycles -= 1;
    goto blk_0c079f7c;
}
blk_0c079f7c: {
    pc=0x0c079f7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f7cu) != 0x3ba8u) goto yield;
    r11 -= r10;
    cycles -= 1;
    goto blk_0c079f7e;
}
blk_0c079f7e: {
    pc=0x0c079f7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f7eu) != 0x1db1u) goto yield;
    WRITE_L(r13 + 0x4, r11);
    cycles -= 1;
    goto blk_0c079f80;
}
blk_0c079f80: {
    pc=0x0c079f80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f80u) != 0x1d02u) goto yield;
    WRITE_L(r13 + 0x8, r0);
    cycles -= 1;
    goto blk_0c079f82;
}
blk_0c079f82: {
    pc=0x0c079f82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f82u) != 0x1d63u) goto yield;
    WRITE_L(r13 + 0xc, r6);
    cycles -= 1;
    goto blk_0c079f84;
}
blk_0c079f84: {
    pc=0x0c079f84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f84u) != 0x51c1u) goto yield;
    if (!((uint32_t)(r12 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12 + 0x4)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r12 + 0x4);
    cycles -= 1;
    goto blk_0c079f86;
}
blk_0c079f86: {
    pc=0x0c079f86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f86u) != 0x1d14u) goto yield;
    WRITE_L(r13 + 0x10, r1);
    cycles -= 1;
    goto blk_0c079f88;
}
blk_0c079f88: {
    pc=0x0c079f88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f88u) != 0x6a71u) goto yield;
    r10 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c079f8a;
}
blk_0c079f8a: {
    pc=0x0c079f8au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f8au) != 0x6badu) goto yield;
    r11 = (uint16_t)r10;
    cycles -= 1;
    goto blk_0c079f8c;
}
blk_0c079f8c: {
    pc=0x0c079f8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c079f8cu) != 0x38b7u) goto yield;
    t = ((int32_t)r8 > (int32_t)r11);
    cycles -= 1;
    goto blk_0c079f8e;
}
blk_0c079f8e: {
    pc=0x0c079f8eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c079f8eu) != 0x8fe9u) goto yield;
    if (mmpork_hot_ext_op(0x0c079f90u) != 0x7d14u) goto yield;
    const int taken = (!t) != 0;
    r13 += 20;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c079f64; }
    pc=0x0c079f92u; goto done;
}
blk_0c07a232: {
    pc=0x0c07a232u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07a232u) != 0xe840u) goto yield;
    r8 = 64;
    cycles -= 1;
    pc=0x0c07a234u; goto done;
}
blk_0c07a27c: {
    pc=0x0c07a27cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07a27cu) != 0x6d03u) goto yield;
    r13 = r0;
    cycles -= 1;
    pc=0x0c07a27eu; goto done;
}
blk_0c07a316: {
    pc=0x0c07a316u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07a316u) != 0x428du) goto yield;
    { uint32_t shift=r8 & 31; r2=((int32_t)r8>=0) ? (r2 << shift) : (shift ? (r2 >> (32-shift)) : (0)); }
    cycles -= 1;
    pc=0x0c07a318u; goto done;
}
blk_0c07a322: {
    pc=0x0c07a322u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07a322u) != 0x2c22u) goto yield;
    WRITE_L(r12, r2);
    cycles -= 1;
    pc=0x0c07a324u; goto done;
}
blk_0c07b3b4: {
    pc=0x0c07b3b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3b4u) != 0x04eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b3b6;
}
blk_0c07b3b6: {
    pc=0x0c07b3b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3b6u) != 0x9cecu) goto yield;
    r12 = (int32_t)(int16_t)READ_W_PC(0x0c07b592);
    cycles -= 1;
    goto blk_0c07b3b8;
}
blk_0c07b3b8: {
    pc=0x0c07b3b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3b8u) != 0x6742u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r4);
    cycles -= 1;
    goto blk_0c07b3ba;
}
blk_0c07b3ba: {
    pc=0x0c07b3bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3bau) != 0x5641u) goto yield;
    if (!((uint32_t)(r4 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4 + 0x4)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r4 + 0x4);
    cycles -= 1;
    goto blk_0c07b3bc;
}
blk_0c07b3bc: {
    pc=0x0c07b3bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3bcu) != 0x37ccu) goto yield;
    r7 += r12;
    cycles -= 1;
    goto blk_0c07b3be;
}
blk_0c07b3be: {
    pc=0x0c07b3beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3beu) != 0x4728u) goto yield;
    r7 <<= 16;
    cycles -= 1;
    goto blk_0c07b3c0;
}
blk_0c07b3c0: {
    pc=0x0c07b3c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3c0u) != 0xd17bu) goto yield;
    if (!((uint32_t)(0x0c07b5b0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5b0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5b0)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c07b5b0);
    cycles -= 1;
    goto blk_0c07b3c2;
}
blk_0c07b3c2: {
    pc=0x0c07b3c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3c2u) != 0x376cu) goto yield;
    r7 += r6;
    cycles -= 1;
    goto blk_0c07b3c4;
}
blk_0c07b3c4: {
    pc=0x0c07b3c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3c4u) != 0x371cu) goto yield;
    r7 += r1;
    cycles -= 1;
    goto blk_0c07b3c6;
}
blk_0c07b3c6: {
    pc=0x0c07b3c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3c6u) != 0x1d72u) goto yield;
    WRITE_L(r13 + 0x8, r7);
    cycles -= 1;
    goto blk_0c07b3c8;
}
blk_0c07b3c8: {
    pc=0x0c07b3c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3c8u) != 0x5842u) goto yield;
    if (!((uint32_t)(r4 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4 + 0x8)!=0x0c1de160u)) goto yield;
    r8 = READ_L(r4 + 0x8);
    cycles -= 1;
    goto blk_0c07b3ca;
}
blk_0c07b3ca: {
    pc=0x0c07b3cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3cau) != 0x5943u) goto yield;
    if (!((uint32_t)(r4 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4 + 0xc)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r4 + 0xc);
    cycles -= 1;
    goto blk_0c07b3cc;
}
blk_0c07b3cc: {
    pc=0x0c07b3ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3ccu) != 0x78ffu) goto yield;
    r8 += -1;
    cycles -= 1;
    goto blk_0c07b3ce;
}
blk_0c07b3ce: {
    pc=0x0c07b3ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3ceu) != 0xd279u) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c07b5b4);
    cycles -= 1;
    goto blk_0c07b3d0;
}
blk_0c07b3d0: {
    pc=0x0c07b3d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3d0u) != 0x4828u) goto yield;
    r8 <<= 16;
    cycles -= 1;
    goto blk_0c07b3d2;
}
blk_0c07b3d2: {
    pc=0x0c07b3d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3d2u) != 0x79ffu) goto yield;
    r9 += -1;
    cycles -= 1;
    goto blk_0c07b3d4;
}
blk_0c07b3d4: {
    pc=0x0c07b3d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3d4u) != 0x289bu) goto yield;
    r8 |= r9;
    cycles -= 1;
    goto blk_0c07b3d6;
}
blk_0c07b3d6: {
    pc=0x0c07b3d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3d6u) != 0x1d24u) goto yield;
    WRITE_L(r13 + 0x10, r2);
    cycles -= 1;
    goto blk_0c07b3d8;
}
blk_0c07b3d8: {
    pc=0x0c07b3d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b3d8u) != 0x1d83u) goto yield;
    WRITE_L(r13 + 0xc, r8);
    cycles -= 1;
    pc=0x0c07b3dau; goto done;
}
blk_0c07b414: {
    pc=0x0c07b414u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b414u) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c07b416;
}
blk_0c07b416: {
    pc=0x0c07b416u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b416u) != 0xd36fu) goto yield;
    if (!((uint32_t)(0x0c07b5d4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5d4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5d4)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c07b5d4);
    cycles -= 1;
    goto blk_0c07b418;
}
blk_0c07b418: {
    pc=0x0c07b418u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b418u) != 0x6722u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r2);
    cycles -= 1;
    goto blk_0c07b41a;
}
blk_0c07b41a: {
    pc=0x0c07b41au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b41au) != 0x363cu) goto yield;
    r6 += r3;
    cycles -= 1;
    goto blk_0c07b41c;
}
blk_0c07b41c: {
    pc=0x0c07b41cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b41cu) != 0x017eu) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r0 + r7);
    cycles -= 1;
    goto blk_0c07b41e;
}
blk_0c07b41e: {
    pc=0x0c07b41eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b41eu) != 0x5461u) goto yield;
    if (!((uint32_t)(r6 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6 + 0x4)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r6 + 0x4);
    cycles -= 1;
    goto blk_0c07b420;
}
blk_0c07b420: {
    pc=0x0c07b420u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b420u) != 0x341cu) goto yield;
    r4 += r1;
    cycles -= 1;
    goto blk_0c07b422;
}
blk_0c07b422: {
    pc=0x0c07b422u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b422u) != 0x2b42u) goto yield;
    WRITE_L(r11, r4);
    cycles -= 1;
    goto blk_0c07b424;
}
blk_0c07b424: {
    pc=0x0c07b424u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b424u) != 0x66e2u) goto yield;
    if (!((uint32_t)(r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r14);
    cycles -= 1;
    goto blk_0c07b426;
}
blk_0c07b426: {
    pc=0x0c07b426u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b426u) != 0xd06cu) goto yield;
    if (!((uint32_t)(0x0c07b5d8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5d8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5d8)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b5d8);
    cycles -= 1;
    goto blk_0c07b428;
}
blk_0c07b428: {
    pc=0x0c07b428u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b428u) != 0x6565u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r6); r6 += 2;
    cycles -= 1;
    goto blk_0c07b42a;
}
blk_0c07b42a: {
    pc=0x0c07b42au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b42au) != 0x6302u) goto yield;
    if (!((uint32_t)(r0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r0);
    cycles -= 1;
    goto blk_0c07b42c;
}
blk_0c07b42c: {
    pc=0x0c07b42cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b42cu) != 0x605du) goto yield;
    r0 = (uint16_t)r5;
    cycles -= 1;
    goto blk_0c07b42e;
}
blk_0c07b42e: {
    pc=0x0c07b42eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b42eu) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c07b430;
}
blk_0c07b430: {
    pc=0x0c07b430u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b430u) != 0x0c3eu) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c1de160u)) goto yield;
    r12 = READ_L(r0 + r3);
    cycles -= 1;
    goto blk_0c07b432;
}
blk_0c07b432: {
    pc=0x0c07b432u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b432u) != 0x2ac2u) goto yield;
    WRITE_L(r10, r12);
    cycles -= 1;
    goto blk_0c07b434;
}
blk_0c07b434: {
    pc=0x0c07b434u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b434u) != 0x6165u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r6); r6 += 2;
    cycles -= 1;
    goto blk_0c07b436;
}
blk_0c07b436: {
    pc=0x0c07b436u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b436u) != 0xd459u) goto yield;
    if (!((uint32_t)(0x0c07b59c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b59c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b59c)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c07b59c);
    cycles -= 1;
    goto blk_0c07b438;
}
blk_0c07b438: {
    pc=0x0c07b438u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b438u) != 0x601du) goto yield;
    r0 = (uint16_t)r1;
    cycles -= 1;
    goto blk_0c07b43a;
}
blk_0c07b43a: {
    pc=0x0c07b43au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b43au) != 0xd568u) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07b5dc);
    cycles -= 1;
    goto blk_0c07b43c;
}
blk_0c07b43c: {
    pc=0x0c07b43cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b43cu) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c07b43e;
}
blk_0c07b43e: {
    pc=0x0c07b43eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b43eu) != 0x027eu) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0 + r7);
    cycles -= 1;
    goto blk_0c07b440;
}
blk_0c07b440: {
    pc=0x0c07b440u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b440u) != 0x2542u) goto yield;
    WRITE_L(r5, r4);
    cycles -= 1;
    goto blk_0c07b442;
}
blk_0c07b442: {
    pc=0x0c07b442u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b442u) != 0x2e62u) goto yield;
    WRITE_L(r14, r6);
    cycles -= 1;
    goto blk_0c07b444;
}
blk_0c07b444: {
    pc=0x0c07b444u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b444u) != 0x64d3u) goto yield;
    r4 = r13;
    cycles -= 1;
    goto blk_0c07b446;
}
blk_0c07b446: {
    pc=0x0c07b446u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b446u) != 0x2922u) goto yield;
    WRITE_L(r9, r2);
    cycles -= 1;
    goto blk_0c07b448;
}
blk_0c07b448: {
    pc=0x0c07b448u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b448u) != 0xd65au) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c07b5b4);
    cycles -= 1;
    goto blk_0c07b44a;
}
blk_0c07b44a: {
    pc=0x0c07b44au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b44au) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c07b44cu) != 0x55e5u) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1de160u)) goto yield;
    const uint32_t target = r8;
    pr = 0x0c07b44eu;
    r5 = READ_L(r14 + 0x14);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c07b48a: {
    pc=0x0c07b48au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b48au) != 0x7a0au) goto yield;
    r10 += 10;
    cycles -= 1;
    goto blk_0c07b48c;
}
blk_0c07b48c: {
    pc=0x0c07b48cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b48cu) != 0x26b2u) goto yield;
    WRITE_L(r6, r11);
    cycles -= 1;
    goto blk_0c07b48e;
}
blk_0c07b48e: {
    pc=0x0c07b48eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b48eu) != 0x61a1u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c07b490;
}
blk_0c07b490: {
    pc=0x0c07b490u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b490u) != 0xd44bu) goto yield;
    if (!((uint32_t)(0x0c07b5c0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5c0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5c0)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c07b5c0);
    cycles -= 1;
    goto blk_0c07b492;
}
blk_0c07b492: {
    pc=0x0c07b492u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b492u) != 0x71ffu) goto yield;
    r1 += -1;
    cycles -= 1;
    goto blk_0c07b494;
}
blk_0c07b494: {
    pc=0x0c07b494u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b494u) != 0x2411u) goto yield;
    WRITE_W(r4, (uint16_t)r1);
    cycles -= 1;
    goto blk_0c07b496;
}
blk_0c07b496: {
    pc=0x0c07b496u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b496u) != 0x7af6u) goto yield;
    r10 += -10;
    cycles -= 1;
    goto blk_0c07b498;
}
blk_0c07b498: {
    pc=0x0c07b498u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b498u) != 0x67a2u) goto yield;
    if (!((uint32_t)(r10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r10);
    cycles -= 1;
    goto blk_0c07b49a;
}
blk_0c07b49a: {
    pc=0x0c07b49au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b49au) != 0x2789u) goto yield;
    r7 &= r8;
    cycles -= 1;
    goto blk_0c07b49c;
}
blk_0c07b49c: {
    pc=0x0c07b49cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b49cu) != 0x2778u) goto yield;
    t = (r7 & r7) == 0;
    cycles -= 1;
    goto blk_0c07b49e;
}
blk_0c07b49e: {
    pc=0x0c07b49eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b49eu) != 0x8d05u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4a0u) != 0x0ea6u) goto yield;
    const int taken = (t) != 0;
    WRITE_L(r0 + r14, r10);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c07b4ac; }
    goto blk_0c07b4a2;
}
blk_0c07b4a2: {
    pc=0x0c07b4a2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4a2u) != 0x6073u) goto yield;
    r0 = r7;
    cycles -= 1;
    goto blk_0c07b4a4;
}
blk_0c07b4a4: {
    pc=0x0c07b4a4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4a4u) != 0xcb03u) goto yield;
    r0 |= 0x03;
    cycles -= 3;
    goto blk_0c07b4a6;
}
blk_0c07b4a6: {
    pc=0x0c07b4a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4a6u) != 0x310cu) goto yield;
    r1 += r0;
    cycles -= 1;
    goto blk_0c07b4a8;
}
blk_0c07b4a8: {
    pc=0x0c07b4a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4a8u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c07b4aa;
}
blk_0c07b4aa: {
    pc=0x0c07b4aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4aau) != 0x2411u) goto yield;
    WRITE_W(r4, (uint16_t)r1);
    cycles -= 1;
    goto blk_0c07b4ac;
}
blk_0c07b4ac: {
    pc=0x0c07b4acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4acu) != 0x9070u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b590);
    cycles -= 1;
    goto blk_0c07b4ae;
}
blk_0c07b4ae: {
    pc=0x0c07b4aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4aeu) != 0x6c43u) goto yield;
    r12 = r4;
    cycles -= 1;
    goto blk_0c07b4b0;
}
blk_0c07b4b0: {
    pc=0x0c07b4b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4b0u) != 0x0beeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b4b2;
}
blk_0c07b4b2: {
    pc=0x0c07b4b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4b2u) != 0x7c02u) goto yield;
    r12 += 2;
    cycles -= 1;
    goto blk_0c07b4b4;
}
blk_0c07b4b4: {
    pc=0x0c07b4b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4b4u) != 0x7b0eu) goto yield;
    r11 += 14;
    cycles -= 1;
    goto blk_0c07b4b6;
}
blk_0c07b4b6: {
    pc=0x0c07b4b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4b6u) != 0x61b1u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c07b4b8;
}
blk_0c07b4b8: {
    pc=0x0c07b4b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4b8u) != 0xe81fu) goto yield;
    r8 = 31;
    cycles -= 1;
    goto blk_0c07b4ba;
}
blk_0c07b4ba: {
    pc=0x0c07b4bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4bau) != 0x71ffu) goto yield;
    r1 += -1;
    cycles -= 1;
    goto blk_0c07b4bc;
}
blk_0c07b4bc: {
    pc=0x0c07b4bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4bcu) != 0x2c11u) goto yield;
    WRITE_W(r12, (uint16_t)r1);
    cycles -= 1;
    goto blk_0c07b4be;
}
blk_0c07b4be: {
    pc=0x0c07b4beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4beu) != 0x7bf2u) goto yield;
    r11 += -14;
    cycles -= 1;
    goto blk_0c07b4c0;
}
blk_0c07b4c0: {
    pc=0x0c07b4c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4c0u) != 0x53b1u) goto yield;
    if (!((uint32_t)(r11 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r11 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r11 + 0x4)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r11 + 0x4);
    cycles -= 1;
    goto blk_0c07b4c2;
}
blk_0c07b4c2: {
    pc=0x0c07b4c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4c2u) != 0x2389u) goto yield;
    r3 &= r8;
    cycles -= 1;
    goto blk_0c07b4c4;
}
blk_0c07b4c4: {
    pc=0x0c07b4c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4c4u) != 0x2338u) goto yield;
    t = (r3 & r3) == 0;
    cycles -= 1;
    goto blk_0c07b4c6;
}
blk_0c07b4c6: {
    pc=0x0c07b4c6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4c6u) != 0x8d05u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4c8u) != 0x0eb6u) goto yield;
    const int taken = (t) != 0;
    WRITE_L(r0 + r14, r11);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c07b4d4; }
    goto blk_0c07b4ca;
}
blk_0c07b4ca: {
    pc=0x0c07b4cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4cau) != 0x6033u) goto yield;
    r0 = r3;
    cycles -= 1;
    goto blk_0c07b4cc;
}
blk_0c07b4cc: {
    pc=0x0c07b4ccu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4ccu) != 0xcb03u) goto yield;
    r0 |= 0x03;
    cycles -= 3;
    goto blk_0c07b4ce;
}
blk_0c07b4ce: {
    pc=0x0c07b4ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4ceu) != 0x310cu) goto yield;
    r1 += r0;
    cycles -= 1;
    goto blk_0c07b4d0;
}
blk_0c07b4d0: {
    pc=0x0c07b4d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4d0u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c07b4d2;
}
blk_0c07b4d2: {
    pc=0x0c07b4d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4d2u) != 0x2c11u) goto yield;
    WRITE_W(r12, (uint16_t)r1);
    cycles -= 1;
    goto blk_0c07b4d4;
}
blk_0c07b4d4: {
    pc=0x0c07b4d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4d4u) != 0xd845u) goto yield;
    if (!((uint32_t)(0x0c07b5ec)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5ec)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5ec)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c07b5ec);
    cycles -= 1;
    goto blk_0c07b4d6;
}
blk_0c07b4d6: {
    pc=0x0c07b4d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4d6u) != 0x2d82u) goto yield;
    WRITE_L(r13, r8);
    cycles -= 1;
    goto blk_0c07b4d8;
}
blk_0c07b4d8: {
    pc=0x0c07b4d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4d8u) != 0x6092u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r9);
    cycles -= 1;
    goto blk_0c07b4da;
}
blk_0c07b4da: {
    pc=0x0c07b4dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4dau) != 0x1d01u) goto yield;
    WRITE_L(r13 + 0x4, r0);
    cycles -= 1;
    goto blk_0c07b4dc;
}
blk_0c07b4dc: {
    pc=0x0c07b4dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4dcu) != 0x6a62u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r6);
    cycles -= 1;
    goto blk_0c07b4de;
}
blk_0c07b4de: {
    pc=0x0c07b4deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4deu) != 0x1da2u) goto yield;
    WRITE_L(r13 + 0x8, r10);
    cycles -= 1;
    goto blk_0c07b4e0;
}
blk_0c07b4e0: {
    pc=0x0c07b4e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4e0u) != 0xd234u) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5b4)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c07b5b4);
    cycles -= 1;
    pc=0x0c07b4e2u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c07b4e2(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c07b4e2u: goto blk_0c07b4e2;
    case 0x0c07b4e4u: goto blk_0c07b4e4;
    case 0x0c07b4e6u: goto blk_0c07b4e6;
    case 0x0c07b4e8u: goto blk_0c07b4e8;
    case 0x0c07b4eau: goto blk_0c07b4ea;
    case 0x0c07b4ecu: goto blk_0c07b4ec;
    case 0x0c07b4eeu: goto blk_0c07b4ee;
    case 0x0c07b4f0u: goto blk_0c07b4f0;
    case 0x0c07b4f2u: goto blk_0c07b4f2;
    case 0x0c07b4f4u: goto blk_0c07b4f4;
    case 0x0c07b4f6u: goto blk_0c07b4f6;
    case 0x0c07b4f8u: goto blk_0c07b4f8;
    case 0x0c07b4fau: goto blk_0c07b4fa;
    case 0x0c07b4fcu: goto blk_0c07b4fc;
    case 0x0c07b4feu: goto blk_0c07b4fe;
    case 0x0c07b500u: goto blk_0c07b500;
    case 0x0c07b502u: goto blk_0c07b502;
    case 0x0c07b504u: goto blk_0c07b504;
    case 0x0c07b506u: goto blk_0c07b506;
    case 0x0c07b508u: goto blk_0c07b508;
    case 0x0c07b50au: goto blk_0c07b50a;
    case 0x0c07b50cu: goto blk_0c07b50c;
    case 0x0c07b50eu: goto blk_0c07b50e;
    case 0x0c07b510u: goto blk_0c07b510;
    case 0x0c07b512u: goto blk_0c07b512;
    case 0x0c07b514u: goto blk_0c07b514;
    case 0x0c07b516u: goto blk_0c07b516;
    case 0x0c07b518u: goto blk_0c07b518;
    case 0x0c07b51au: goto blk_0c07b51a;
    case 0x0c07b51cu: goto blk_0c07b51c;
    case 0x0c07b51eu: goto blk_0c07b51e;
    case 0x0c07b520u: goto blk_0c07b520;
    case 0x0c07b522u: goto blk_0c07b522;
    case 0x0c07b524u: goto blk_0c07b524;
    case 0x0c07b526u: goto blk_0c07b526;
    case 0x0c07b528u: goto blk_0c07b528;
    case 0x0c07b52au: goto blk_0c07b52a;
    case 0x0c07b52cu: goto blk_0c07b52c;
    case 0x0c07b52eu: goto blk_0c07b52e;
    case 0x0c07b530u: goto blk_0c07b530;
    case 0x0c07b532u: goto blk_0c07b532;
    case 0x0c07b534u: goto blk_0c07b534;
    case 0x0c07b536u: goto blk_0c07b536;
    case 0x0c07b538u: goto blk_0c07b538;
    case 0x0c07b53au: goto blk_0c07b53a;
    case 0x0c07b53cu: goto blk_0c07b53c;
    case 0x0c07b53eu: goto blk_0c07b53e;
    case 0x0c07b540u: goto blk_0c07b540;
    case 0x0c07b542u: goto blk_0c07b542;
    case 0x0c07b544u: goto blk_0c07b544;
    case 0x0c07b546u: goto blk_0c07b546;
    case 0x0c07b548u: goto blk_0c07b548;
    case 0x0c07b54au: goto blk_0c07b54a;
    case 0x0c07b54cu: goto blk_0c07b54c;
    case 0x0c07b54eu: goto blk_0c07b54e;
    case 0x0c07b550u: goto blk_0c07b550;
    case 0x0c07b552u: goto blk_0c07b552;
    case 0x0c07b554u: goto blk_0c07b554;
    case 0x0c07b556u: goto blk_0c07b556;
    case 0x0c07b558u: goto blk_0c07b558;
    case 0x0c07b55au: goto blk_0c07b55a;
    case 0x0c07b55cu: goto blk_0c07b55c;
    case 0x0c07b55eu: goto blk_0c07b55e;
    case 0x0c07b560u: goto blk_0c07b560;
    case 0x0c07b562u: goto blk_0c07b562;
    case 0x0c07b564u: goto blk_0c07b564;
    case 0x0c07b566u: goto blk_0c07b566;
    case 0x0c07b568u: goto blk_0c07b568;
    case 0x0c07b56au: goto blk_0c07b56a;
    case 0x0c07b56cu: goto blk_0c07b56c;
    case 0x0c07b56eu: goto blk_0c07b56e;
    case 0x0c07b570u: goto blk_0c07b570;
    case 0x0c07b572u: goto blk_0c07b572;
    case 0x0c07b574u: goto blk_0c07b574;
    case 0x0c07b576u: goto blk_0c07b576;
    case 0x0c07b578u: goto blk_0c07b578;
    case 0x0c07b57au: goto blk_0c07b57a;
    case 0x0c07b57eu: goto blk_0c07b57e;
    case 0x0c07b582u: goto blk_0c07b582;
    case 0x0c07b584u: goto blk_0c07b584;
    case 0x0c07b586u: goto blk_0c07b586;
    case 0x0c07b58au: goto blk_0c07b58a;
    case 0x0c07b58cu: goto blk_0c07b58c;
    case 0x0c07b620u: goto blk_0c07b620;
    case 0x0c07b622u: goto blk_0c07b622;
    case 0x0c07b624u: goto blk_0c07b624;
    case 0x0c07b626u: goto blk_0c07b626;
    case 0x0c07b628u: goto blk_0c07b628;
    case 0x0c07b62au: goto blk_0c07b62a;
    case 0x0c07b62cu: goto blk_0c07b62c;
    case 0x0c07b62eu: goto blk_0c07b62e;
    case 0x0c07b630u: goto blk_0c07b630;
    case 0x0c07b632u: goto blk_0c07b632;
    case 0x0c07b634u: goto blk_0c07b634;
    case 0x0c07b636u: goto blk_0c07b636;
    case 0x0c07b638u: goto blk_0c07b638;
    case 0x0c07b63au: goto blk_0c07b63a;
    case 0x0c07b63cu: goto blk_0c07b63c;
    case 0x0c07b63eu: goto blk_0c07b63e;
    case 0x0c07b640u: goto blk_0c07b640;
    case 0x0c07b642u: goto blk_0c07b642;
    case 0x0c07b644u: goto blk_0c07b644;
    case 0x0c07b646u: goto blk_0c07b646;
    case 0x0c07b648u: goto blk_0c07b648;
    case 0x0c07b64au: goto blk_0c07b64a;
    case 0x0c07b64cu: goto blk_0c07b64c;
    case 0x0c07b64eu: goto blk_0c07b64e;
    case 0x0c07b650u: goto blk_0c07b650;
    case 0x0c07b652u: goto blk_0c07b652;
    case 0x0c07b654u: goto blk_0c07b654;
    case 0x0c07b656u: goto blk_0c07b656;
    case 0x0c07b658u: goto blk_0c07b658;
    case 0x0c07b65au: goto blk_0c07b65a;
    case 0x0c07b65eu: goto blk_0c07b65e;
    case 0x0c07b660u: goto blk_0c07b660;
    case 0x0c07b666u: goto blk_0c07b666;
    case 0x0c07b668u: goto blk_0c07b668;
    case 0x0c07b670u: goto blk_0c07b670;
    case 0x0c07b672u: goto blk_0c07b672;
    case 0x0c07b674u: goto blk_0c07b674;
    case 0x0c07b676u: goto blk_0c07b676;
    case 0x0c07b678u: goto blk_0c07b678;
    case 0x0c07b67au: goto blk_0c07b67a;
    case 0x0c07b67cu: goto blk_0c07b67c;
    case 0x0c07b67eu: goto blk_0c07b67e;
    case 0x0c07b680u: goto blk_0c07b680;
    case 0x0c07b682u: goto blk_0c07b682;
    case 0x0c07b684u: goto blk_0c07b684;
    default: goto done;
    }
blk_0c07b4e2: {
    pc=0x0c07b4e2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4e2u) != 0x6542u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r4);
    cycles -= 1;
    goto blk_0c07b4e4;
}
blk_0c07b4e4: {
    pc=0x0c07b4e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4e4u) != 0xdb42u) goto yield;
    if (!((uint32_t)(0x0c07b5f0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5f0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5f0)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c07b5f0);
    cycles -= 1;
    goto blk_0c07b4e6;
}
blk_0c07b4e6: {
    pc=0x0c07b4e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4e6u) != 0x1d53u) goto yield;
    WRITE_L(r13 + 0xc, r5);
    cycles -= 1;
    goto blk_0c07b4e8;
}
blk_0c07b4e8: {
    pc=0x0c07b4e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4e8u) != 0x1d24u) goto yield;
    WRITE_L(r13 + 0x10, r2);
    cycles -= 1;
    goto blk_0c07b4ea;
}
blk_0c07b4ea: {
    pc=0x0c07b4eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4eau) != 0x1db5u) goto yield;
    WRITE_L(r13 + 0x14, r11);
    cycles -= 1;
    goto blk_0c07b4ec;
}
blk_0c07b4ec: {
    pc=0x0c07b4ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4ecu) != 0xd041u) goto yield;
    if (!((uint32_t)(0x0c07b5f4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5f4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5f4)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b5f4);
    cycles -= 1;
    goto blk_0c07b4ee;
}
blk_0c07b4ee: {
    pc=0x0c07b4eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4eeu) != 0x7d18u) goto yield;
    r13 += 24;
    cycles -= 1;
    goto blk_0c07b4f0;
}
blk_0c07b4f0: {
    pc=0x0c07b4f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4f0u) != 0x6b01u) goto yield;
    r11 = (int32_t)(int16_t)READ_W(r0);
    cycles -= 1;
    goto blk_0c07b4f2;
}
blk_0c07b4f2: {
    pc=0x0c07b4f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4f2u) != 0x52e3u) goto yield;
    if (!((uint32_t)(r14 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0xc)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r14 + 0xc);
    cycles -= 1;
    goto blk_0c07b4f4;
}
blk_0c07b4f4: {
    pc=0x0c07b4f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4f4u) != 0xd040u) goto yield;
    if (!((uint32_t)(0x0c07b5f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5f8)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b5f8);
    cycles -= 1;
    goto blk_0c07b4f6;
}
blk_0c07b4f6: {
    pc=0x0c07b4f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4f6u) != 0x6a29u) goto yield;
    r10 = (r2 >> 16) | (r2 << 16);
    cycles -= 1;
    goto blk_0c07b4f8;
}
blk_0c07b4f8: {
    pc=0x0c07b4f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4f8u) != 0x6862u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r8 = READ_L(r6);
    cycles -= 1;
    goto blk_0c07b4fa;
}
blk_0c07b4fa: {
    pc=0x0c07b4fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4fau) != 0x2208u) goto yield;
    t = (r2 & r0) == 0;
    cycles -= 1;
    goto blk_0c07b4fc;
}
blk_0c07b4fc: {
    pc=0x0c07b4fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4fcu) != 0xe07cu) goto yield;
    r0 = 124;
    cycles -= 1;
    goto blk_0c07b4fe;
}
blk_0c07b4fe: {
    pc=0x0c07b4feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b4feu) != 0x2982u) goto yield;
    WRITE_L(r9, r8);
    cycles -= 1;
    goto blk_0c07b500;
}
blk_0c07b500: {
    pc=0x0c07b500u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b500u) != 0x65afu) goto yield;
    r5 = (int32_t)(int16_t)r10;
    cycles -= 1;
    goto blk_0c07b502;
}
blk_0c07b502: {
    pc=0x0c07b502u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b502u) != 0x02eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b504;
}
blk_0c07b504: {
    pc=0x0c07b504u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b504u) != 0x3b5cu) goto yield;
    r11 += r5;
    cycles -= 1;
    goto blk_0c07b506;
}
blk_0c07b506: {
    pc=0x0c07b506u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b506u) != 0xeaffu) goto yield;
    r10 = -1;
    cycles -= 1;
    goto blk_0c07b508;
}
blk_0c07b508: {
    pc=0x0c07b508u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b508u) != 0x65aau) goto yield;
    { uint32_t tmp = 0 - r10; r5 = tmp - t; t = (0 < tmp) || (tmp < r5); }
    cycles -= 1;
    goto blk_0c07b50a;
}
blk_0c07b50a: {
    pc=0x0c07b50au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b50au) != 0xd830u) goto yield;
    if (!((uint32_t)(0x0c07b5cc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5cc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5cc)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c07b5cc);
    cycles -= 1;
    goto blk_0c07b50c;
}
blk_0c07b50c: {
    pc=0x0c07b50cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b50cu) != 0x3b5cu) goto yield;
    r11 += r5;
    cycles -= 1;
    goto blk_0c07b50e;
}
blk_0c07b50e: {
    pc=0x0c07b50eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b50eu) != 0xd03bu) goto yield;
    if (!((uint32_t)(0x0c07b5fc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5fc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5fc)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b5fc);
    cycles -= 1;
    goto blk_0c07b510;
}
blk_0c07b510: {
    pc=0x0c07b510u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b510u) != 0x6129u) goto yield;
    r1 = (r2 >> 16) | (r2 << 16);
    cycles -= 1;
    goto blk_0c07b512;
}
blk_0c07b512: {
    pc=0x0c07b512u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b512u) != 0x28b1u) goto yield;
    WRITE_W(r8, (uint16_t)r11);
    cycles -= 1;
    goto blk_0c07b514;
}
blk_0c07b514: {
    pc=0x0c07b514u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b514u) != 0x651fu) goto yield;
    r5 = (int32_t)(int16_t)r1;
    cycles -= 1;
    goto blk_0c07b516;
}
blk_0c07b516: {
    pc=0x0c07b516u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b516u) != 0x6a01u) goto yield;
    r10 = (int32_t)(int16_t)READ_W(r0);
    cycles -= 1;
    goto blk_0c07b518;
}
blk_0c07b518: {
    pc=0x0c07b518u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b518u) != 0x6b83u) goto yield;
    r11 = r8;
    cycles -= 1;
    goto blk_0c07b51a;
}
blk_0c07b51a: {
    pc=0x0c07b51au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b51au) != 0x9039u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b590);
    cycles -= 1;
    goto blk_0c07b51c;
}
blk_0c07b51c: {
    pc=0x0c07b51cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b51cu) != 0x35acu) goto yield;
    r5 += r10;
    cycles -= 1;
    goto blk_0c07b51e;
}
blk_0c07b51e: {
    pc=0x0c07b51eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b51eu) != 0x7b02u) goto yield;
    r11 += 2;
    cycles -= 1;
    goto blk_0c07b520;
}
blk_0c07b520: {
    pc=0x0c07b520u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b520u) != 0x02eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b522;
}
blk_0c07b522: {
    pc=0x0c07b522u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b522u) != 0x2b51u) goto yield;
    WRITE_W(r11, (uint16_t)r5);
    cycles -= 1;
    goto blk_0c07b524;
}
blk_0c07b524: {
    pc=0x0c07b524u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b524u) != 0x5022u) goto yield;
    if (!((uint32_t)(r2 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2 + 0x8)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r2 + 0x8);
    cycles -= 1;
    goto blk_0c07b526;
}
blk_0c07b526: {
    pc=0x0c07b526u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b526u) != 0x4021u) goto yield;
    t = r0 & 1; r0 = (uint32_t)((int32_t)r0 >> 1);
    cycles -= 1;
    goto blk_0c07b528;
}
blk_0c07b528: {
    pc=0x0c07b528u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b528u) != 0x6a0bu) goto yield;
    r10 = -r0;
    cycles -= 1;
    goto blk_0c07b52a;
}
blk_0c07b52a: {
    pc=0x0c07b52au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b52au) != 0x3a78u) goto yield;
    r10 -= r7;
    cycles -= 1;
    goto blk_0c07b52c;
}
blk_0c07b52c: {
    pc=0x0c07b52cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b52cu) != 0x26a1u) goto yield;
    WRITE_W(r6, (uint16_t)r10);
    cycles -= 1;
    goto blk_0c07b52e;
}
blk_0c07b52e: {
    pc=0x0c07b52eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b52eu) != 0xe001u) goto yield;
    r0 = 1;
    cycles -= 1;
    goto blk_0c07b530;
}
blk_0c07b530: {
    pc=0x0c07b530u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b530u) != 0x5523u) goto yield;
    if (!((uint32_t)(r2 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2 + 0xc)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r2 + 0xc);
    cycles -= 1;
    goto blk_0c07b532;
}
blk_0c07b532: {
    pc=0x0c07b532u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b532u) != 0x6a63u) goto yield;
    r10 = r6;
    cycles -= 1;
    goto blk_0c07b534;
}
blk_0c07b534: {
    pc=0x0c07b534u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b534u) != 0x4521u) goto yield;
    t = r5 & 1; r5 = (uint32_t)((int32_t)r5 >> 1);
    cycles -= 1;
    goto blk_0c07b536;
}
blk_0c07b536: {
    pc=0x0c07b536u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b536u) != 0x675bu) goto yield;
    r7 = -r5;
    cycles -= 1;
    goto blk_0c07b538;
}
blk_0c07b538: {
    pc=0x0c07b538u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b538u) != 0x3738u) goto yield;
    r7 -= r3;
    cycles -= 1;
    goto blk_0c07b53a;
}
blk_0c07b53a: {
    pc=0x0c07b53au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b53au) != 0x7a02u) goto yield;
    r10 += 2;
    cycles -= 1;
    goto blk_0c07b53c;
}
blk_0c07b53c: {
    pc=0x0c07b53cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b53cu) != 0x2a71u) goto yield;
    WRITE_W(r10, (uint16_t)r7);
    cycles -= 1;
    goto blk_0c07b53e;
}
blk_0c07b53e: {
    pc=0x0c07b53eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b53eu) != 0xe501u) goto yield;
    r5 = 1;
    cycles -= 1;
    goto blk_0c07b540;
}
blk_0c07b540: {
    pc=0x0c07b540u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b540u) != 0x57e5u) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r14 + 0x14);
    cycles -= 1;
    goto blk_0c07b542;
}
blk_0c07b542: {
    pc=0x0c07b542u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b542u) != 0x52e7u) goto yield;
    if (!((uint32_t)(r14 + 0x1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x1c)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r14 + 0x1c);
    cycles -= 1;
    goto blk_0c07b544;
}
blk_0c07b544: {
    pc=0x0c07b544u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b544u) != 0x272au) goto yield;
    r7 ^= r2;
    cycles -= 1;
    goto blk_0c07b546;
}
blk_0c07b546: {
    pc=0x0c07b546u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b546u) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c07b548;
}
blk_0c07b548: {
    pc=0x0c07b548u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b548u) != 0x4219u) goto yield;
    r2 >>= 8;
    cycles -= 1;
    goto blk_0c07b54a;
}
blk_0c07b54a: {
    pc=0x0c07b54au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b54au) != 0x1e75u) goto yield;
    WRITE_L(r14 + 0x14, r7);
    cycles -= 1;
    goto blk_0c07b54c;
}
blk_0c07b54c: {
    pc=0x0c07b54cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b54cu) != 0x4201u) goto yield;
    t = r2 & 1; r2 >>= 1;
    cycles -= 1;
    goto blk_0c07b54e;
}
blk_0c07b54e: {
    pc=0x0c07b54eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b54eu) != 0x2209u) goto yield;
    r2 &= r0;
    cycles -= 1;
    goto blk_0c07b550;
}
blk_0c07b550: {
    pc=0x0c07b550u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b550u) != 0xd02bu) goto yield;
    if (!((uint32_t)(0x0c07b600)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b600)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b600)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b600);
    cycles -= 1;
    goto blk_0c07b552;
}
blk_0c07b552: {
    pc=0x0c07b552u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b552u) != 0x4719u) goto yield;
    r7 >>= 8;
    cycles -= 1;
    goto blk_0c07b554;
}
blk_0c07b554: {
    pc=0x0c07b554u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b554u) != 0x2759u) goto yield;
    r7 &= r5;
    cycles -= 1;
    goto blk_0c07b556;
}
blk_0c07b556: {
    pc=0x0c07b556u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b556u) != 0x2072u) goto yield;
    WRITE_L(r0, r7);
    cycles -= 1;
    goto blk_0c07b558;
}
blk_0c07b558: {
    pc=0x0c07b558u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b558u) != 0xe50cu) goto yield;
    r5 = 12;
    cycles -= 1;
    goto blk_0c07b55a;
}
blk_0c07b55a: {
    pc=0x0c07b55au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b55au) != 0xd32au) goto yield;
    if (!((uint32_t)(0x0c07b604)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b604)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b604)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c07b604);
    cycles -= 1;
    goto blk_0c07b55c;
}
blk_0c07b55c: {
    pc=0x0c07b55cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b55cu) != 0xd12au) goto yield;
    if (!((uint32_t)(0x0c07b608)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b608)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b608)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c07b608);
    cycles -= 1;
    goto blk_0c07b55e;
}
blk_0c07b55e: {
    pc=0x0c07b55eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b55eu) != 0x50e5u) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x14)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r14 + 0x14);
    cycles -= 1;
    goto blk_0c07b560;
}
blk_0c07b560: {
    pc=0x0c07b560u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b560u) != 0x2322u) goto yield;
    WRITE_L(r3, r2);
    cycles -= 1;
    goto blk_0c07b562;
}
blk_0c07b562: {
    pc=0x0c07b562u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b562u) != 0x2019u) goto yield;
    r0 &= r1;
    cycles -= 1;
    goto blk_0c07b564;
}
blk_0c07b564: {
    pc=0x0c07b564u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b564u) != 0x6303u) goto yield;
    r3 = r0;
    cycles -= 1;
    goto blk_0c07b566;
}
blk_0c07b566: {
    pc=0x0c07b566u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b566u) != 0x435du) goto yield;
    { uint32_t shift=r5 & 31; r3=((int32_t)r5>=0) ? (r3 << shift) : (shift ? (r3 >> (32-shift)) : (0)); }
    cycles -= 1;
    goto blk_0c07b568;
}
blk_0c07b568: {
    pc=0x0c07b568u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b568u) != 0xd128u) goto yield;
    if (!((uint32_t)(0x0c07b60c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b60c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b60c)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c07b60c);
    cycles -= 1;
    goto blk_0c07b56a;
}
blk_0c07b56a: {
    pc=0x0c07b56au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b56au) != 0x55e2u) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r14 + 0x8);
    cycles -= 1;
    goto blk_0c07b56c;
}
blk_0c07b56c: {
    pc=0x0c07b56cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b56cu) != 0x2159u) goto yield;
    r1 &= r5;
    cycles -= 1;
    goto blk_0c07b56e;
}
blk_0c07b56e: {
    pc=0x0c07b56eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b56eu) != 0xd528u) goto yield;
    if (!((uint32_t)(0x0c07b610)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b610)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b610)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07b610);
    cycles -= 1;
    goto blk_0c07b570;
}
blk_0c07b570: {
    pc=0x0c07b570u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b570u) != 0x231bu) goto yield;
    r3 |= r1;
    cycles -= 1;
    goto blk_0c07b572;
}
blk_0c07b572: {
    pc=0x0c07b572u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b572u) != 0x235bu) goto yield;
    r3 |= r5;
    cycles -= 1;
    goto blk_0c07b574;
}
blk_0c07b574: {
    pc=0x0c07b574u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b574u) != 0xd519u) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b5dc)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07b5dc);
    cycles -= 1;
    goto blk_0c07b576;
}
blk_0c07b576: {
    pc=0x0c07b576u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b576u) != 0xd127u) goto yield;
    if (!((uint32_t)(0x0c07b614)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b614)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b614)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c07b614);
    cycles -= 1;
    goto blk_0c07b578;
}
blk_0c07b578: {
    pc=0x0c07b578u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b578u) != 0x3010u) goto yield;
    t = (r0 == r1);
    cycles -= 1;
    goto blk_0c07b57a;
}
blk_0c07b57a: {
    pc=0x0c07b57au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b57au) != 0x8f02u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b57cu) != 0x2532u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r5, r3);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c07b582; }
    goto blk_0c07b57e;
}
blk_0c07b57e: {
    pc=0x0c07b57eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b57eu) != 0xa0bfu) goto yield;
    if (mmpork_hot_ext_op(0x0c07b580u) != 0x2d32u) goto yield;
    WRITE_L(r13, r3);
    cycles -= 3;
    pc=0x0c07b700u; goto done;
}
blk_0c07b582: {
    pc=0x0c07b582u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b582u) != 0x3017u) goto yield;
    t = ((int32_t)r0 > (int32_t)r1);
    cycles -= 1;
    goto blk_0c07b584;
}
blk_0c07b584: {
    pc=0x0c07b584u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b584u) != 0x8b01u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c07b58a; }
    goto blk_0c07b586;
}
blk_0c07b586: {
    pc=0x0c07b586u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b586u) != 0xa093u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b588u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c07b6b0u; goto done;
}
blk_0c07b58a: {
    pc=0x0c07b58au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b58au) != 0x9204u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c07b596);
    cycles -= 1;
    goto blk_0c07b58c;
}
blk_0c07b58c: {
    pc=0x0c07b58cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b58cu) != 0xa048u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b58eu) != 0x3020u) goto yield;
    t = (r0 == r2);
    cycles -= 3;
    goto blk_0c07b620;
}
blk_0c07b620: {
    pc=0x0c07b620u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b620u) != 0x8926u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c07b670; }
    goto blk_0c07b622;
}
blk_0c07b622: {
    pc=0x0c07b622u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b622u) != 0xdc44u) goto yield;
    if (!((uint32_t)(0x0c07b734)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b734)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b734)!=0x0c1de160u)) goto yield;
    r12 = READ_L_PC(0x0c07b734);
    cycles -= 1;
    goto blk_0c07b624;
}
blk_0c07b624: {
    pc=0x0c07b624u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b624u) != 0x66c2u) goto yield;
    if (!((uint32_t)(r12)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r12);
    cycles -= 1;
    goto blk_0c07b626;
}
blk_0c07b626: {
    pc=0x0c07b626u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b626u) != 0xd544u) goto yield;
    if (!((uint32_t)(0x0c07b738)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b738)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b738)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07b738);
    cycles -= 1;
    goto blk_0c07b628;
}
blk_0c07b628: {
    pc=0x0c07b628u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b628u) != 0x2d62u) goto yield;
    WRITE_L(r13, r6);
    cycles -= 1;
    goto blk_0c07b62a;
}
blk_0c07b62a: {
    pc=0x0c07b62au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b62au) != 0x6252u) goto yield;
    if (!((uint32_t)(r5)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r5)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r5)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r5);
    cycles -= 1;
    goto blk_0c07b62c;
}
blk_0c07b62c: {
    pc=0x0c07b62cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b62cu) != 0xd043u) goto yield;
    if (!((uint32_t)(0x0c07b73c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b73c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b73c)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c07b73c);
    cycles -= 1;
    goto blk_0c07b62e;
}
blk_0c07b62e: {
    pc=0x0c07b62eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b62eu) != 0x1d21u) goto yield;
    WRITE_L(r13 + 0x4, r2);
    cycles -= 1;
    goto blk_0c07b630;
}
blk_0c07b630: {
    pc=0x0c07b630u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b630u) != 0xda43u) goto yield;
    if (!((uint32_t)(0x0c07b740)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b740)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b740)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c07b740);
    cycles -= 1;
    goto blk_0c07b632;
}
blk_0c07b632: {
    pc=0x0c07b632u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b632u) != 0x6405u) goto yield;
    r4 = (int32_t)(int16_t)READ_W(r0); r0 += 2;
    cycles -= 1;
    goto blk_0c07b634;
}
blk_0c07b634: {
    pc=0x0c07b634u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b634u) != 0x68a5u) goto yield;
    r8 = (int32_t)(int16_t)READ_W(r10); r10 += 2;
    cycles -= 1;
    goto blk_0c07b636;
}
blk_0c07b636: {
    pc=0x0c07b636u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b636u) != 0x6b01u) goto yield;
    r11 = (int32_t)(int16_t)READ_W(r0);
    cycles -= 1;
    goto blk_0c07b638;
}
blk_0c07b638: {
    pc=0x0c07b638u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b638u) != 0x348cu) goto yield;
    r4 += r8;
    cycles -= 1;
    goto blk_0c07b63a;
}
blk_0c07b63a: {
    pc=0x0c07b63au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b63au) != 0x67a1u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c07b63c;
}
blk_0c07b63c: {
    pc=0x0c07b63cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b63cu) != 0x4428u) goto yield;
    r4 <<= 16;
    cycles -= 1;
    goto blk_0c07b63e;
}
blk_0c07b63e: {
    pc=0x0c07b63eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b63eu) != 0x3b7cu) goto yield;
    r11 += r7;
    cycles -= 1;
    goto blk_0c07b640;
}
blk_0c07b640: {
    pc=0x0c07b640u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b640u) != 0x63bdu) goto yield;
    r3 = (uint16_t)r11;
    cycles -= 1;
    goto blk_0c07b642;
}
blk_0c07b642: {
    pc=0x0c07b642u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b642u) != 0x243bu) goto yield;
    r4 |= r3;
    cycles -= 1;
    goto blk_0c07b644;
}
blk_0c07b644: {
    pc=0x0c07b644u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b644u) != 0x1d42u) goto yield;
    WRITE_L(r13 + 0x8, r4);
    cycles -= 1;
    goto blk_0c07b646;
}
blk_0c07b646: {
    pc=0x0c07b646u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b646u) != 0xd93fu) goto yield;
    if (!((uint32_t)(0x0c07b744)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b744)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b744)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c07b744);
    cycles -= 1;
    goto blk_0c07b648;
}
blk_0c07b648: {
    pc=0x0c07b648u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b648u) != 0x6c92u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r12 = READ_L(r9);
    cycles -= 1;
    goto blk_0c07b64a;
}
blk_0c07b64a: {
    pc=0x0c07b64au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b64au) != 0x9071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b730);
    cycles -= 1;
    goto blk_0c07b64c;
}
blk_0c07b64c: {
    pc=0x0c07b64cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b64cu) != 0x1dc3u) goto yield;
    WRITE_L(r13 + 0xc, r12);
    cycles -= 1;
    goto blk_0c07b64e;
}
blk_0c07b64e: {
    pc=0x0c07b64eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b64eu) != 0x06eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b650;
}
blk_0c07b650: {
    pc=0x0c07b650u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b650u) != 0x1d64u) goto yield;
    WRITE_L(r13 + 0x10, r6);
    cycles -= 1;
    goto blk_0c07b652;
}
blk_0c07b652: {
    pc=0x0c07b652u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b652u) != 0x7d14u) goto yield;
    r13 += 20;
    cycles -= 1;
    goto blk_0c07b654;
}
blk_0c07b654: {
    pc=0x0c07b654u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b654u) != 0x60d3u) goto yield;
    r0 = r13;
    cycles -= 1;
    goto blk_0c07b656;
}
blk_0c07b656: {
    pc=0x0c07b656u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b656u) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c07b658;
}
blk_0c07b658: {
    pc=0x0c07b658u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b658u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c07b65a;
}
blk_0c07b65a: {
    pc=0x0c07b65au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b65au) != 0x8d04u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b65cu) != 0xe000u) goto yield;
    const int taken = (t) != 0;
    r0 = 0;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c07b666; }
    goto blk_0c07b65e;
}
blk_0c07b65e: {
    pc=0x0c07b65eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b65eu) != 0x9d01u) goto yield;
    r13 = (int32_t)(int16_t)READ_W_PC(0x0c07b664);
    cycles -= 1;
    goto blk_0c07b660;
}
blk_0c07b660: {
    pc=0x0c07b660u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b660u) != 0x0d23u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b662u) != 0x7e5cu) goto yield;
    const uint32_t target = r13 + 0x0c07b664u;
    r14 += 92;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c07b666: {
    pc=0x0c07b666u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b666u) != 0x9c01u) goto yield;
    r12 = (int32_t)(int16_t)READ_W_PC(0x0c07b66c);
    cycles -= 1;
    goto blk_0c07b668;
}
blk_0c07b668: {
    pc=0x0c07b668u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b668u) != 0x0c23u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b66au) != 0x0009u) goto yield;
    const uint32_t target = r12 + 0x0c07b66cu;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c07b670: {
    pc=0x0c07b670u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b670u) != 0x2d32u) goto yield;
    WRITE_L(r13, r3);
    cycles -= 1;
    goto blk_0c07b672;
}
blk_0c07b672: {
    pc=0x0c07b672u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b672u) != 0x6592u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r9);
    cycles -= 1;
    goto blk_0c07b674;
}
blk_0c07b674: {
    pc=0x0c07b674u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b674u) != 0x1d51u) goto yield;
    WRITE_L(r13 + 0x4, r5);
    cycles -= 1;
    goto blk_0c07b676;
}
blk_0c07b676: {
    pc=0x0c07b676u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b676u) != 0x6981u) goto yield;
    r9 = (int32_t)(int16_t)READ_W(r8);
    cycles -= 1;
    goto blk_0c07b678;
}
blk_0c07b678: {
    pc=0x0c07b678u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b678u) != 0x6861u) goto yield;
    r8 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c07b67a;
}
blk_0c07b67a: {
    pc=0x0c07b67au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b67au) != 0x66b1u) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c07b67c;
}
blk_0c07b67c: {
    pc=0x0c07b67cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b67cu) != 0x398cu) goto yield;
    r9 += r8;
    cycles -= 1;
    goto blk_0c07b67e;
}
blk_0c07b67e: {
    pc=0x0c07b67eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b67eu) != 0x60a1u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c07b680;
}
blk_0c07b680: {
    pc=0x0c07b680u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b680u) != 0x4928u) goto yield;
    r9 <<= 16;
    cycles -= 1;
    goto blk_0c07b682;
}
blk_0c07b682: {
    pc=0x0c07b682u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b682u) != 0x6bc1u) goto yield;
    r11 = (int32_t)(int16_t)READ_W(r12);
    cycles -= 1;
    goto blk_0c07b684;
}
blk_0c07b684: {
    pc=0x0c07b684u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b684u) != 0x3608u) goto yield;
    r6 -= r0;
    cycles -= 1;
    pc=0x0c07b686u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c07b686(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c07b686u: goto blk_0c07b686;
    case 0x0c07b688u: goto blk_0c07b688;
    case 0x0c07b68au: goto blk_0c07b68a;
    case 0x0c07b68cu: goto blk_0c07b68c;
    case 0x0c07b68eu: goto blk_0c07b68e;
    case 0x0c07b690u: goto blk_0c07b690;
    case 0x0c07b692u: goto blk_0c07b692;
    case 0x0c07b694u: goto blk_0c07b694;
    case 0x0c07b696u: goto blk_0c07b696;
    case 0x0c07b698u: goto blk_0c07b698;
    case 0x0c07b69au: goto blk_0c07b69a;
    case 0x0c07b69cu: goto blk_0c07b69c;
    case 0x0c07b69eu: goto blk_0c07b69e;
    case 0x0c07b6b0u: goto blk_0c07b6b0;
    case 0x0c07b6b2u: goto blk_0c07b6b2;
    case 0x0c07b6b4u: goto blk_0c07b6b4;
    case 0x0c07b6b6u: goto blk_0c07b6b6;
    case 0x0c07b6b8u: goto blk_0c07b6b8;
    case 0x0c07b6bau: goto blk_0c07b6ba;
    case 0x0c07b6bcu: goto blk_0c07b6bc;
    case 0x0c07b6beu: goto blk_0c07b6be;
    case 0x0c07b6c0u: goto blk_0c07b6c0;
    case 0x0c07b6c2u: goto blk_0c07b6c2;
    case 0x0c07b6c4u: goto blk_0c07b6c4;
    case 0x0c07b6c6u: goto blk_0c07b6c6;
    case 0x0c07b6c8u: goto blk_0c07b6c8;
    case 0x0c07b6cau: goto blk_0c07b6ca;
    case 0x0c07b6ccu: goto blk_0c07b6cc;
    case 0x0c07b6ceu: goto blk_0c07b6ce;
    case 0x0c07b6d0u: goto blk_0c07b6d0;
    case 0x0c07b6d2u: goto blk_0c07b6d2;
    case 0x0c07b6d4u: goto blk_0c07b6d4;
    case 0x0c07b6d6u: goto blk_0c07b6d6;
    case 0x0c07b6d8u: goto blk_0c07b6d8;
    case 0x0c07b6dau: goto blk_0c07b6da;
    case 0x0c07b6dcu: goto blk_0c07b6dc;
    case 0x0c07b6deu: goto blk_0c07b6de;
    case 0x0c07b6e0u: goto blk_0c07b6e0;
    case 0x0c07b6e2u: goto blk_0c07b6e2;
    case 0x0c07b6e4u: goto blk_0c07b6e4;
    case 0x0c07b6e6u: goto blk_0c07b6e6;
    case 0x0c07b6e8u: goto blk_0c07b6e8;
    case 0x0c07b6eau: goto blk_0c07b6ea;
    case 0x0c07b6ecu: goto blk_0c07b6ec;
    case 0x0c07b6eeu: goto blk_0c07b6ee;
    case 0x0c07b700u: goto blk_0c07b700;
    case 0x0c07b702u: goto blk_0c07b702;
    case 0x0c07b704u: goto blk_0c07b704;
    case 0x0c07b706u: goto blk_0c07b706;
    case 0x0c07b708u: goto blk_0c07b708;
    case 0x0c07b70au: goto blk_0c07b70a;
    case 0x0c07b70cu: goto blk_0c07b70c;
    case 0x0c07b70eu: goto blk_0c07b70e;
    case 0x0c07b710u: goto blk_0c07b710;
    case 0x0c07b712u: goto blk_0c07b712;
    case 0x0c07b714u: goto blk_0c07b714;
    case 0x0c07b716u: goto blk_0c07b716;
    case 0x0c07b718u: goto blk_0c07b718;
    case 0x0c07b71au: goto blk_0c07b71a;
    case 0x0c07b71cu: goto blk_0c07b71c;
    case 0x0c07b71eu: goto blk_0c07b71e;
    case 0x0c07b720u: goto blk_0c07b720;
    case 0x0c07b722u: goto blk_0c07b722;
    case 0x0c07b724u: goto blk_0c07b724;
    case 0x0c07b726u: goto blk_0c07b726;
    case 0x0c07b728u: goto blk_0c07b728;
    case 0x0c07b72au: goto blk_0c07b72a;
    case 0x0c07b72cu: goto blk_0c07b72c;
    case 0x0c08aaf4u: goto blk_0c08aaf4;
    case 0x0c08ad4cu: goto blk_0c08ad4c;
    case 0x0c08ad4eu: goto blk_0c08ad4e;
    case 0x0c08ad50u: goto blk_0c08ad50;
    case 0x0c08bedau: goto blk_0c08beda;
    case 0x0c08bedcu: goto blk_0c08bedc;
    case 0x0c08bedeu: goto blk_0c08bede;
    case 0x0c08bee0u: goto blk_0c08bee0;
    case 0x0c08bee2u: goto blk_0c08bee2;
    case 0x0c08bee4u: goto blk_0c08bee4;
    case 0x0c08bee6u: goto blk_0c08bee6;
    case 0x0c08bee8u: goto blk_0c08bee8;
    case 0x0c08bef0u: goto blk_0c08bef0;
    case 0x0c08bef2u: goto blk_0c08bef2;
    case 0x0c08bef4u: goto blk_0c08bef4;
    case 0x0c08bef6u: goto blk_0c08bef6;
    case 0x0c08bef8u: goto blk_0c08bef8;
    case 0x0c08befau: goto blk_0c08befa;
    case 0x0c08befcu: goto blk_0c08befc;
    case 0x0c08befeu: goto blk_0c08befe;
    case 0x0c08bf00u: goto blk_0c08bf00;
    case 0x0c08bf02u: goto blk_0c08bf02;
    case 0x0c08bf04u: goto blk_0c08bf04;
    case 0x0c08bf06u: goto blk_0c08bf06;
    case 0x0c08bf08u: goto blk_0c08bf08;
    case 0x0c08bf0au: goto blk_0c08bf0a;
    case 0x0c08bf0cu: goto blk_0c08bf0c;
    case 0x0c08bf0eu: goto blk_0c08bf0e;
    case 0x0c08bf10u: goto blk_0c08bf10;
    case 0x0c08bf12u: goto blk_0c08bf12;
    case 0x0c08bf14u: goto blk_0c08bf14;
    case 0x0c08bf16u: goto blk_0c08bf16;
    case 0x0c08bf18u: goto blk_0c08bf18;
    case 0x0c08bf1au: goto blk_0c08bf1a;
    case 0x0c08bf1cu: goto blk_0c08bf1c;
    case 0x0c08bf1eu: goto blk_0c08bf1e;
    case 0x0c08bf20u: goto blk_0c08bf20;
    case 0x0c08bf22u: goto blk_0c08bf22;
    case 0x0c08bf24u: goto blk_0c08bf24;
    case 0x0c08bf7au: goto blk_0c08bf7a;
    case 0x0c08bf7cu: goto blk_0c08bf7c;
    case 0x0c08bf7eu: goto blk_0c08bf7e;
    case 0x0c08bf80u: goto blk_0c08bf80;
    case 0x0c08bf82u: goto blk_0c08bf82;
    case 0x0c08bf94u: goto blk_0c08bf94;
    case 0x0c08bf96u: goto blk_0c08bf96;
    case 0x0c08bf98u: goto blk_0c08bf98;
    case 0x0c08bf9au: goto blk_0c08bf9a;
    case 0x0c08bf9cu: goto blk_0c08bf9c;
    case 0x0c08bf9eu: goto blk_0c08bf9e;
    case 0x0c08bfa0u: goto blk_0c08bfa0;
    case 0x0c08bfa2u: goto blk_0c08bfa2;
    case 0x0c08bfa4u: goto blk_0c08bfa4;
    case 0x0c08bfa6u: goto blk_0c08bfa6;
    case 0x0c08bfa8u: goto blk_0c08bfa8;
    case 0x0c08bfaau: goto blk_0c08bfaa;
    case 0x0c08bfacu: goto blk_0c08bfac;
    case 0x0c08bfaeu: goto blk_0c08bfae;
    case 0x0c08bfb0u: goto blk_0c08bfb0;
    case 0x0c08bfb2u: goto blk_0c08bfb2;
    default: goto done;
    }
blk_0c07b686: {
    pc=0x0c07b686u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b686u) != 0x63bdu) goto yield;
    r3 = (uint16_t)r11;
    cycles -= 1;
    goto blk_0c07b688;
}
blk_0c07b688: {
    pc=0x0c07b688u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b688u) != 0x3638u) goto yield;
    r6 -= r3;
    cycles -= 1;
    goto blk_0c07b68a;
}
blk_0c07b68a: {
    pc=0x0c07b68au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b68au) != 0x3678u) goto yield;
    r6 -= r7;
    cycles -= 1;
    goto blk_0c07b68c;
}
blk_0c07b68c: {
    pc=0x0c07b68cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b68cu) != 0xd22eu) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c07b748);
    cycles -= 1;
    goto blk_0c07b68e;
}
blk_0c07b68e: {
    pc=0x0c07b68eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b68eu) != 0x76ffu) goto yield;
    r6 += -1;
    cycles -= 1;
    goto blk_0c07b690;
}
blk_0c07b690: {
    pc=0x0c07b690u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b690u) != 0x2629u) goto yield;
    r6 &= r2;
    cycles -= 1;
    goto blk_0c07b692;
}
blk_0c07b692: {
    pc=0x0c07b692u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b692u) != 0x296bu) goto yield;
    r9 |= r6;
    cycles -= 1;
    goto blk_0c07b694;
}
blk_0c07b694: {
    pc=0x0c07b694u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b694u) != 0x1d92u) goto yield;
    WRITE_L(r13 + 0x8, r9);
    cycles -= 1;
    goto blk_0c07b696;
}
blk_0c07b696: {
    pc=0x0c07b696u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b696u) != 0x6a42u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r4);
    cycles -= 1;
    goto blk_0c07b698;
}
blk_0c07b698: {
    pc=0x0c07b698u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b698u) != 0x904au) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b730);
    cycles -= 1;
    goto blk_0c07b69a;
}
blk_0c07b69a: {
    pc=0x0c07b69au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b69au) != 0x1da3u) goto yield;
    WRITE_L(r13 + 0xc, r10);
    cycles -= 1;
    goto blk_0c07b69c;
}
blk_0c07b69c: {
    pc=0x0c07b69cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b69cu) != 0x04eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b69e;
}
blk_0c07b69e: {
    pc=0x0c07b69eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b69eu) != 0xafd8u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6a0u) != 0x1d44u) goto yield;
    WRITE_L(r13 + 0x10, r4);
    cycles -= 3;
    pc=0x0c07b652u; goto done;
}
blk_0c07b6b0: {
    pc=0x0c07b6b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6b0u) != 0xd526u) goto yield;
    if (!((uint32_t)(0x0c07b74c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b74c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b74c)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c07b74c);
    cycles -= 1;
    goto blk_0c07b6b2;
}
blk_0c07b6b2: {
    pc=0x0c07b6b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6b2u) != 0x3050u) goto yield;
    t = (r0 == r5);
    cycles -= 1;
    goto blk_0c07b6b4;
}
blk_0c07b6b4: {
    pc=0x0c07b6b4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6b4u) != 0x8bb5u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c07b622u; goto done; }
    goto blk_0c07b6b6;
}
blk_0c07b6b6: {
    pc=0x0c07b6b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6b6u) != 0x2d32u) goto yield;
    WRITE_L(r13, r3);
    cycles -= 1;
    goto blk_0c07b6b8;
}
blk_0c07b6b8: {
    pc=0x0c07b6b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6b8u) != 0x6392u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r9);
    cycles -= 1;
    goto blk_0c07b6ba;
}
blk_0c07b6ba: {
    pc=0x0c07b6bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6bau) != 0x1d31u) goto yield;
    WRITE_L(r13 + 0x4, r3);
    cycles -= 1;
    goto blk_0c07b6bc;
}
blk_0c07b6bc: {
    pc=0x0c07b6bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6bcu) != 0x6981u) goto yield;
    r9 = (int32_t)(int16_t)READ_W(r8);
    cycles -= 1;
    goto blk_0c07b6be;
}
blk_0c07b6be: {
    pc=0x0c07b6beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6beu) != 0x6561u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c07b6c0;
}
blk_0c07b6c0: {
    pc=0x0c07b6c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6c0u) != 0x6841u) goto yield;
    r8 = (int32_t)(int16_t)READ_W(r4);
    cycles -= 1;
    goto blk_0c07b6c2;
}
blk_0c07b6c2: {
    pc=0x0c07b6c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6c2u) != 0x3958u) goto yield;
    r9 -= r5;
    cycles -= 1;
    goto blk_0c07b6c4;
}
blk_0c07b6c4: {
    pc=0x0c07b6c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6c4u) != 0x608du) goto yield;
    r0 = (uint16_t)r8;
    cycles -= 1;
    goto blk_0c07b6c6;
}
blk_0c07b6c6: {
    pc=0x0c07b6c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6c6u) != 0x3908u) goto yield;
    r9 -= r0;
    cycles -= 1;
    goto blk_0c07b6c8;
}
blk_0c07b6c8: {
    pc=0x0c07b6c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6c8u) != 0x3928u) goto yield;
    r9 -= r2;
    cycles -= 1;
    goto blk_0c07b6ca;
}
blk_0c07b6ca: {
    pc=0x0c07b6cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6cau) != 0x63a1u) goto yield;
    r3 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c07b6cc;
}
blk_0c07b6cc: {
    pc=0x0c07b6ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6ccu) != 0x79ffu) goto yield;
    r9 += -1;
    cycles -= 1;
    goto blk_0c07b6ce;
}
blk_0c07b6ce: {
    pc=0x0c07b6ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6ceu) != 0x62c1u) goto yield;
    r2 = (int32_t)(int16_t)READ_W(r12);
    cycles -= 1;
    goto blk_0c07b6d0;
}
blk_0c07b6d0: {
    pc=0x0c07b6d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6d0u) != 0x4928u) goto yield;
    r9 <<= 16;
    cycles -= 1;
    goto blk_0c07b6d2;
}
blk_0c07b6d2: {
    pc=0x0c07b6d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6d2u) != 0x66b1u) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c07b6d4;
}
blk_0c07b6d4: {
    pc=0x0c07b6d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6d4u) != 0x6a2du) goto yield;
    r10 = (uint16_t)r2;
    cycles -= 1;
    goto blk_0c07b6d6;
}
blk_0c07b6d6: {
    pc=0x0c07b6d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6d6u) != 0x3638u) goto yield;
    r6 -= r3;
    cycles -= 1;
    goto blk_0c07b6d8;
}
blk_0c07b6d8: {
    pc=0x0c07b6d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6d8u) != 0x36a8u) goto yield;
    r6 -= r10;
    cycles -= 1;
    goto blk_0c07b6da;
}
blk_0c07b6da: {
    pc=0x0c07b6dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6dau) != 0x3678u) goto yield;
    r6 -= r7;
    cycles -= 1;
    goto blk_0c07b6dc;
}
blk_0c07b6dc: {
    pc=0x0c07b6dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6dcu) != 0xd71au) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c07b748);
    cycles -= 1;
    goto blk_0c07b6de;
}
blk_0c07b6de: {
    pc=0x0c07b6deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6deu) != 0x76ffu) goto yield;
    r6 += -1;
    cycles -= 1;
    goto blk_0c07b6e0;
}
blk_0c07b6e0: {
    pc=0x0c07b6e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6e0u) != 0x2679u) goto yield;
    r6 &= r7;
    cycles -= 1;
    goto blk_0c07b6e2;
}
blk_0c07b6e2: {
    pc=0x0c07b6e2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6e2u) != 0x296bu) goto yield;
    r9 |= r6;
    cycles -= 1;
    goto blk_0c07b6e4;
}
blk_0c07b6e4: {
    pc=0x0c07b6e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6e4u) != 0x1d92u) goto yield;
    WRITE_L(r13 + 0x8, r9);
    cycles -= 1;
    goto blk_0c07b6e6;
}
blk_0c07b6e6: {
    pc=0x0c07b6e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6e6u) != 0x6c42u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r12 = READ_L(r4);
    cycles -= 1;
    goto blk_0c07b6e8;
}
blk_0c07b6e8: {
    pc=0x0c07b6e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6e8u) != 0x9022u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b730);
    cycles -= 1;
    goto blk_0c07b6ea;
}
blk_0c07b6ea: {
    pc=0x0c07b6eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6eau) != 0x1dc3u) goto yield;
    WRITE_L(r13 + 0xc, r12);
    cycles -= 1;
    goto blk_0c07b6ec;
}
blk_0c07b6ec: {
    pc=0x0c07b6ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6ecu) != 0x01eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b6ee;
}
blk_0c07b6ee: {
    pc=0x0c07b6eeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6eeu) != 0xafb0u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b6f0u) != 0x1d14u) goto yield;
    WRITE_L(r13 + 0x10, r1);
    cycles -= 3;
    pc=0x0c07b652u; goto done;
}
blk_0c07b700: {
    pc=0x0c07b700u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b700u) != 0x6792u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r9);
    cycles -= 1;
    goto blk_0c07b702;
}
blk_0c07b702: {
    pc=0x0c07b702u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b702u) != 0x1d71u) goto yield;
    WRITE_L(r13 + 0x4, r7);
    cycles -= 1;
    goto blk_0c07b704;
}
blk_0c07b704: {
    pc=0x0c07b704u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b704u) != 0x6781u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r8);
    cycles -= 1;
    goto blk_0c07b706;
}
blk_0c07b706: {
    pc=0x0c07b706u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b706u) != 0x6c61u) goto yield;
    r12 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c07b708;
}
blk_0c07b708: {
    pc=0x0c07b708u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b708u) != 0x6541u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r4);
    cycles -= 1;
    goto blk_0c07b70a;
}
blk_0c07b70a: {
    pc=0x0c07b70au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b70au) != 0x37c8u) goto yield;
    r7 -= r12;
    cycles -= 1;
    goto blk_0c07b70c;
}
blk_0c07b70c: {
    pc=0x0c07b70cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b70cu) != 0x63b1u) goto yield;
    r3 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c07b70e;
}
blk_0c07b70e: {
    pc=0x0c07b70eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b70eu) != 0x685du) goto yield;
    r8 = (uint16_t)r5;
    cycles -= 1;
    goto blk_0c07b710;
}
blk_0c07b710: {
    pc=0x0c07b710u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b710u) != 0x60a1u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c07b712;
}
blk_0c07b712: {
    pc=0x0c07b712u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b712u) != 0x3788u) goto yield;
    r7 -= r8;
    cycles -= 1;
    goto blk_0c07b714;
}
blk_0c07b714: {
    pc=0x0c07b714u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b714u) != 0x3728u) goto yield;
    r7 -= r2;
    cycles -= 1;
    goto blk_0c07b716;
}
blk_0c07b716: {
    pc=0x0c07b716u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b716u) != 0xdb0cu) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c07b748)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c07b748);
    cycles -= 1;
    goto blk_0c07b718;
}
blk_0c07b718: {
    pc=0x0c07b718u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b718u) != 0x330cu) goto yield;
    r3 += r0;
    cycles -= 1;
    goto blk_0c07b71a;
}
blk_0c07b71a: {
    pc=0x0c07b71au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b71au) != 0x77ffu) goto yield;
    r7 += -1;
    cycles -= 1;
    goto blk_0c07b71c;
}
blk_0c07b71c: {
    pc=0x0c07b71cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b71cu) != 0x4728u) goto yield;
    r7 <<= 16;
    cycles -= 1;
    goto blk_0c07b71e;
}
blk_0c07b71e: {
    pc=0x0c07b71eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b71eu) != 0x23b9u) goto yield;
    r3 &= r11;
    cycles -= 1;
    goto blk_0c07b720;
}
blk_0c07b720: {
    pc=0x0c07b720u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b720u) != 0x273bu) goto yield;
    r7 |= r3;
    cycles -= 1;
    goto blk_0c07b722;
}
blk_0c07b722: {
    pc=0x0c07b722u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b722u) != 0x1d72u) goto yield;
    WRITE_L(r13 + 0x8, r7);
    cycles -= 1;
    goto blk_0c07b724;
}
blk_0c07b724: {
    pc=0x0c07b724u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b724u) != 0x6942u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r4);
    cycles -= 1;
    goto blk_0c07b726;
}
blk_0c07b726: {
    pc=0x0c07b726u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b726u) != 0x9003u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c07b730);
    cycles -= 1;
    goto blk_0c07b728;
}
blk_0c07b728: {
    pc=0x0c07b728u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b728u) != 0x1d93u) goto yield;
    WRITE_L(r13 + 0xc, r9);
    cycles -= 1;
    goto blk_0c07b72a;
}
blk_0c07b72a: {
    pc=0x0c07b72au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c07b72au) != 0x01eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c07b72c;
}
blk_0c07b72c: {
    pc=0x0c07b72cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c07b72cu) != 0xaf91u) goto yield;
    if (mmpork_hot_ext_op(0x0c07b72eu) != 0x1d14u) goto yield;
    WRITE_L(r13 + 0x10, r1);
    cycles -= 3;
    pc=0x0c07b652u; goto done;
}
blk_0c08aaf4: {
    pc=0x0c08aaf4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08aaf4u) != 0x1c76u) goto yield;
    WRITE_L(r12 + 0x18, r7);
    cycles -= 1;
    pc=0x0c08aaf6u; goto done;
}
blk_0c08ad4c: {
    pc=0x0c08ad4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08ad4cu) != 0x6fe3u) goto yield;
    r15 = r14;
    cycles -= 1;
    goto blk_0c08ad4e;
}
blk_0c08ad4e: {
    pc=0x0c08ad4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08ad4eu) != 0x4f26u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    pr = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c08ad50;
}
blk_0c08ad50: {
    pc=0x0c08ad50u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c08ad50u) != 0x432bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08ad52u) != 0x6ef6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = r3;
    r14 = READ_L(r15); r15 += 4;
    cycles -= 2;
    pc = target; goto done;
}
blk_0c08beda: {
    pc=0x0c08bedau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bedau) != 0x2d10u) goto yield;
    WRITE_B(r13, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c08bedc;
}
blk_0c08bedc: {
    pc=0x0c08bedcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bedcu) != 0x6653u) goto yield;
    r6 = r5;
    cycles -= 1;
    goto blk_0c08bede;
}
blk_0c08bede: {
    pc=0x0c08bedeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bedeu) != 0x9d7au) goto yield;
    r13 = (int32_t)(int16_t)READ_W_PC(0x0c08bfd6);
    cycles -= 1;
    goto blk_0c08bee0;
}
blk_0c08bee0: {
    pc=0x0c08bee0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bee0u) != 0x46bdu) goto yield;
    { uint32_t shift=r11 & 31; r6=((int32_t)r11>=0) ? (r6 << shift) : (shift ? (r6 >> (32-shift)) : (0)); }
    cycles -= 1;
    goto blk_0c08bee2;
}
blk_0c08bee2: {
    pc=0x0c08bee2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bee2u) != 0x05dcu) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r0 + r13);
    cycles -= 1;
    goto blk_0c08bee4;
}
blk_0c08bee4: {
    pc=0x0c08bee4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bee4u) != 0x6167u) goto yield;
    r1 = ~r6;
    cycles -= 1;
    goto blk_0c08bee6;
}
blk_0c08bee6: {
    pc=0x0c08bee6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bee6u) != 0x2159u) goto yield;
    r1 &= r5;
    cycles -= 1;
    goto blk_0c08bee8;
}
blk_0c08bee8: {
    pc=0x0c08bee8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bee8u) != 0x0d14u) goto yield;
    WRITE_B(r0 + r13, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c08beeau; goto done;
}
blk_0c08bef0: {
    pc=0x0c08bef0u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c08bef0u) != 0x0a97u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r9 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c08bef2;
}
blk_0c08bef2: {
    pc=0x0c08bef2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bef2u) != 0xe707u) goto yield;
    r7 = 7;
    cycles -= 1;
    goto blk_0c08bef4;
}
blk_0c08bef4: {
    pc=0x0c08bef4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bef4u) != 0xe407u) goto yield;
    r4 = 7;
    cycles -= 1;
    goto blk_0c08bef6;
}
blk_0c08bef6: {
    pc=0x0c08bef6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bef6u) != 0x091au) goto yield;
    r9 = macl;
    cycles -= 1;
    goto blk_0c08bef8;
}
blk_0c08bef8: {
    pc=0x0c08bef8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bef8u) != 0x39bcu) goto yield;
    r9 += r11;
    cycles -= 1;
    goto blk_0c08befa;
}
blk_0c08befa: {
    pc=0x0c08befau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08befau) != 0x497du) goto yield;
    { uint32_t shift=r7 & 31; r9=((int32_t)r7>=0) ? (r9 << shift) : (shift ? (r9 >> (32-shift)) : (0)); }
    cycles -= 1;
    goto blk_0c08befc;
}
blk_0c08befc: {
    pc=0x0c08befcu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c08befcu) != 0x0b47u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c08befe;
}
blk_0c08befe: {
    pc=0x0c08befeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08befeu) != 0xd73bu) goto yield;
    if (!((uint32_t)(0x0c08bfec)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08bfec)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08bfec)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c08bfec);
    cycles -= 1;
    goto blk_0c08bf00;
}
blk_0c08bf00: {
    pc=0x0c08bf00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf00u) != 0x041au) goto yield;
    r4 = macl;
    cycles -= 1;
    goto blk_0c08bf02;
}
blk_0c08bf02: {
    pc=0x0c08bf02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf02u) != 0x347cu) goto yield;
    r4 += r7;
    cycles -= 1;
    goto blk_0c08bf04;
}
blk_0c08bf04: {
    pc=0x0c08bf04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf04u) != 0x7404u) goto yield;
    r4 += 4;
    cycles -= 1;
    goto blk_0c08bf06;
}
blk_0c08bf06: {
    pc=0x0c08bf06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf06u) != 0x6640u) goto yield;
    r6 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c08bf08;
}
blk_0c08bf08: {
    pc=0x0c08bf08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf08u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c08bf0a;
}
blk_0c08bf0a: {
    pc=0x0c08bf0au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf0au) != 0x5c07u) goto yield;
    if (!((uint32_t)(r0 + 0x1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + 0x1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + 0x1c)!=0x0c1de160u)) goto yield;
    r12 = READ_L(r0 + 0x1c);
    cycles -= 1;
    goto blk_0c08bf0c;
}
blk_0c08bf0c: {
    pc=0x0c08bf0cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf0cu) != 0x4628u) goto yield;
    r6 <<= 16;
    cycles -= 1;
    goto blk_0c08bf0e;
}
blk_0c08bf0e: {
    pc=0x0c08bf0eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf0eu) != 0xd338u) goto yield;
    if (!((uint32_t)(0x0c08bff0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08bff0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08bff0)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c08bff0);
    cycles -= 1;
    goto blk_0c08bf10;
}
blk_0c08bf10: {
    pc=0x0c08bf10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf10u) != 0x3c6cu) goto yield;
    r12 += r6;
    cycles -= 1;
    goto blk_0c08bf12;
}
blk_0c08bf12: {
    pc=0x0c08bf12u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf12u) != 0x393cu) goto yield;
    r9 += r3;
    cycles -= 1;
    goto blk_0c08bf14;
}
blk_0c08bf14: {
    pc=0x0c08bf14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf14u) != 0x77ffu) goto yield;
    r7 += -1;
    cycles -= 1;
    goto blk_0c08bf16;
}
blk_0c08bf16: {
    pc=0x0c08bf16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf16u) != 0x19c5u) goto yield;
    WRITE_L(r9 + 0x14, r12);
    cycles -= 1;
    goto blk_0c08bf18;
}
blk_0c08bf18: {
    pc=0x0c08bf18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf18u) != 0x372cu) goto yield;
    r7 += r2;
    cycles -= 1;
    goto blk_0c08bf1a;
}
blk_0c08bf1a: {
    pc=0x0c08bf1au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf1au) != 0x7706u) goto yield;
    r7 += 6;
    cycles -= 1;
    goto blk_0c08bf1c;
}
blk_0c08bf1c: {
    pc=0x0c08bf1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf1cu) != 0x6170u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c08bf1e;
}
blk_0c08bf1e: {
    pc=0x0c08bf1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf1eu) != 0x5308u) goto yield;
    if (!((uint32_t)(r0 + 0x20)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + 0x20)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + 0x20)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r0 + 0x20);
    cycles -= 1;
    goto blk_0c08bf20;
}
blk_0c08bf20: {
    pc=0x0c08bf20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf20u) != 0x4128u) goto yield;
    r1 <<= 16;
    cycles -= 1;
    goto blk_0c08bf22;
}
blk_0c08bf22: {
    pc=0x0c08bf22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf22u) != 0x331cu) goto yield;
    r3 += r1;
    cycles -= 1;
    goto blk_0c08bf24;
}
blk_0c08bf24: {
    pc=0x0c08bf24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf24u) != 0x9657u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c08bfd6);
    cycles -= 1;
    pc=0x0c08bf26u; goto done;
}
blk_0c08bf7a: {
    pc=0x0c08bf7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf7au) != 0x902cu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c08bfd6);
    cycles -= 1;
    goto blk_0c08bf7c;
}
blk_0c08bf7c: {
    pc=0x0c08bf7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf7cu) != 0x6d97u) goto yield;
    r13 = ~r9;
    cycles -= 1;
    goto blk_0c08bf7e;
}
blk_0c08bf7e: {
    pc=0x0c08bf7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf7eu) != 0x01ccu) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r0 + r12);
    cycles -= 1;
    goto blk_0c08bf80;
}
blk_0c08bf80: {
    pc=0x0c08bf80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf80u) != 0x2d19u) goto yield;
    r13 &= r1;
    cycles -= 1;
    goto blk_0c08bf82;
}
blk_0c08bf82: {
    pc=0x0c08bf82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf82u) != 0x0cd4u) goto yield;
    WRITE_B(r0 + r12, (uint8_t)r13);
    cycles -= 1;
    pc=0x0c08bf84u; goto done;
}
blk_0c08bf94: {
    pc=0x0c08bf94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf94u) != 0xd417u) goto yield;
    if (!((uint32_t)(0x0c08bff4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08bff4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08bff4)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c08bff4);
    cycles -= 1;
    goto blk_0c08bf96;
}
blk_0c08bf96: {
    pc=0x0c08bf96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf96u) != 0x7ffcu) goto yield;
    r15 += -4;
    cycles -= 1;
    goto blk_0c08bf98;
}
blk_0c08bf98: {
    pc=0x0c08bf98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf98u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c08bf9a;
}
blk_0c08bf9a: {
    pc=0x0c08bf9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf9au) != 0x6643u) goto yield;
    r6 = r4;
    cycles -= 1;
    goto blk_0c08bf9c;
}
blk_0c08bf9c: {
    pc=0x0c08bf9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf9cu) != 0x362cu) goto yield;
    r6 += r2;
    cycles -= 1;
    goto blk_0c08bf9e;
}
blk_0c08bf9e: {
    pc=0x0c08bf9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bf9eu) != 0x7605u) goto yield;
    r6 += 5;
    cycles -= 1;
    goto blk_0c08bfa0;
}
blk_0c08bfa0: {
    pc=0x0c08bfa0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfa0u) != 0x342cu) goto yield;
    r4 += r2;
    cycles -= 1;
    goto blk_0c08bfa2;
}
blk_0c08bfa2: {
    pc=0x0c08bfa2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfa2u) != 0x6560u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r6);
    cycles -= 1;
    goto blk_0c08bfa4;
}
blk_0c08bfa4: {
    pc=0x0c08bfa4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfa4u) != 0x7406u) goto yield;
    r4 += 6;
    cycles -= 1;
    goto blk_0c08bfa6;
}
blk_0c08bfa6: {
    pc=0x0c08bfa6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfa6u) != 0x6040u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c08bfa8;
}
blk_0c08bfa8: {
    pc=0x0c08bfa8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfa8u) != 0x6683u) goto yield;
    r6 = r8;
    cycles -= 1;
    goto blk_0c08bfaa;
}
blk_0c08bfaa: {
    pc=0x0c08bfaau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfaau) != 0x53c8u) goto yield;
    if (!((uint32_t)(r12 + 0x20)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12 + 0x20)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12 + 0x20)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r12 + 0x20);
    cycles -= 1;
    goto blk_0c08bfac;
}
blk_0c08bfac: {
    pc=0x0c08bfacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfacu) != 0x4028u) goto yield;
    r0 <<= 16;
    cycles -= 1;
    goto blk_0c08bfae;
}
blk_0c08bfae: {
    pc=0x0c08bfaeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfaeu) != 0x57c7u) goto yield;
    if (!((uint32_t)(r12 + 0x1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12 + 0x1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12 + 0x1c)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r12 + 0x1c);
    cycles -= 1;
    goto blk_0c08bfb0;
}
blk_0c08bfb0: {
    pc=0x0c08bfb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfb0u) != 0x4528u) goto yield;
    r5 <<= 16;
    cycles -= 1;
    goto blk_0c08bfb2;
}
blk_0c08bfb2: {
    pc=0x0c08bfb2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfb2u) != 0xd80du) goto yield;
    if (!((uint32_t)(0x0c08bfe8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08bfe8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08bfe8)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c08bfe8);
    cycles -= 1;
    pc=0x0c08bfb4u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c08bfb4(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c08bfb4u: goto blk_0c08bfb4;
    case 0x0c08bfb6u: goto blk_0c08bfb6;
    case 0x0c08bfb8u: goto blk_0c08bfb8;
    case 0x0c08bfbau: goto blk_0c08bfba;
    case 0x0c08bfbcu: goto blk_0c08bfbc;
    case 0x0c08c0a6u: goto blk_0c08c0a6;
    case 0x0c08c0a8u: goto blk_0c08c0a8;
    case 0x0c08c0aau: goto blk_0c08c0aa;
    case 0x0c08d132u: goto blk_0c08d132;
    case 0x0c08e6f0u: goto blk_0c08e6f0;
    case 0x0c08e6f2u: goto blk_0c08e6f2;
    case 0x0c08e6f4u: goto blk_0c08e6f4;
    case 0x0c08e732u: goto blk_0c08e732;
    case 0x0c08e7f0u: goto blk_0c08e7f0;
    case 0x0c08e7f2u: goto blk_0c08e7f2;
    case 0x0c08e7f4u: goto blk_0c08e7f4;
    case 0x0c08e7f6u: goto blk_0c08e7f6;
    case 0x0c08e7f8u: goto blk_0c08e7f8;
    case 0x0c08e7fau: goto blk_0c08e7fa;
    case 0x0c08e7fcu: goto blk_0c08e7fc;
    case 0x0c08e7feu: goto blk_0c08e7fe;
    case 0x0c08e800u: goto blk_0c08e800;
    case 0x0c08e802u: goto blk_0c08e802;
    case 0x0c08e804u: goto blk_0c08e804;
    case 0x0c08e806u: goto blk_0c08e806;
    case 0x0c08e808u: goto blk_0c08e808;
    case 0x0c08e80au: goto blk_0c08e80a;
    case 0x0c08e80cu: goto blk_0c08e80c;
    case 0x0c08e80eu: goto blk_0c08e80e;
    case 0x0c08e810u: goto blk_0c08e810;
    case 0x0c08e812u: goto blk_0c08e812;
    case 0x0c08e814u: goto blk_0c08e814;
    case 0x0c08e816u: goto blk_0c08e816;
    case 0x0c08e818u: goto blk_0c08e818;
    case 0x0c08e81au: goto blk_0c08e81a;
    case 0x0c08e81cu: goto blk_0c08e81c;
    case 0x0c08e852u: goto blk_0c08e852;
    case 0x0c08e854u: goto blk_0c08e854;
    case 0x0c08e856u: goto blk_0c08e856;
    case 0x0c08e858u: goto blk_0c08e858;
    case 0x0c08e85au: goto blk_0c08e85a;
    case 0x0c08e85cu: goto blk_0c08e85c;
    case 0x0c08e85eu: goto blk_0c08e85e;
    case 0x0c08e860u: goto blk_0c08e860;
    case 0x0c08e862u: goto blk_0c08e862;
    case 0x0c08e864u: goto blk_0c08e864;
    case 0x0c08e866u: goto blk_0c08e866;
    case 0x0c08e86au: goto blk_0c08e86a;
    case 0x0c08e966u: goto blk_0c08e966;
    case 0x0c08e968u: goto blk_0c08e968;
    case 0x0c08e96au: goto blk_0c08e96a;
    case 0x0c08e96cu: goto blk_0c08e96c;
    case 0x0c08e96eu: goto blk_0c08e96e;
    case 0x0c08e994u: goto blk_0c08e994;
    case 0x0c08e996u: goto blk_0c08e996;
    case 0x0c08e9d6u: goto blk_0c08e9d6;
    case 0x0c0947c8u: goto blk_0c0947c8;
    case 0x0c0947cau: goto blk_0c0947ca;
    case 0x0c0947ccu: goto blk_0c0947cc;
    case 0x0c0947ceu: goto blk_0c0947ce;
    case 0x0c0947d0u: goto blk_0c0947d0;
    case 0x0c0947d2u: goto blk_0c0947d2;
    case 0x0c0947fau: goto blk_0c0947fa;
    case 0x0c094850u: goto blk_0c094850;
    case 0x0c094852u: goto blk_0c094852;
    case 0x0c094854u: goto blk_0c094854;
    case 0x0c094856u: goto blk_0c094856;
    case 0x0c094858u: goto blk_0c094858;
    case 0x0c09485au: goto blk_0c09485a;
    case 0x0c09485cu: goto blk_0c09485c;
    case 0x0c09485eu: goto blk_0c09485e;
    case 0x0c094860u: goto blk_0c094860;
    case 0x0c094862u: goto blk_0c094862;
    case 0x0c094864u: goto blk_0c094864;
    case 0x0c094866u: goto blk_0c094866;
    case 0x0c094868u: goto blk_0c094868;
    case 0x0c09486au: goto blk_0c09486a;
    case 0x0c094870u: goto blk_0c094870;
    case 0x0c094872u: goto blk_0c094872;
    case 0x0c094874u: goto blk_0c094874;
    case 0x0c094876u: goto blk_0c094876;
    case 0x0c094878u: goto blk_0c094878;
    case 0x0c09487au: goto blk_0c09487a;
    case 0x0c09487cu: goto blk_0c09487c;
    case 0x0c09487eu: goto blk_0c09487e;
    case 0x0c094880u: goto blk_0c094880;
    case 0x0c094882u: goto blk_0c094882;
    case 0x0c094884u: goto blk_0c094884;
    case 0x0c094888u: goto blk_0c094888;
    case 0x0c094890u: goto blk_0c094890;
    case 0x0c094892u: goto blk_0c094892;
    case 0x0c094894u: goto blk_0c094894;
    case 0x0c094896u: goto blk_0c094896;
    case 0x0c094898u: goto blk_0c094898;
    case 0x0c09489au: goto blk_0c09489a;
    case 0x0c09489cu: goto blk_0c09489c;
    case 0x0c09489eu: goto blk_0c09489e;
    case 0x0c0948a0u: goto blk_0c0948a0;
    case 0x0c0948a2u: goto blk_0c0948a2;
    case 0x0c0948a4u: goto blk_0c0948a4;
    case 0x0c0948a6u: goto blk_0c0948a6;
    case 0x0c0948a8u: goto blk_0c0948a8;
    case 0x0c0948aau: goto blk_0c0948aa;
    case 0x0c0948acu: goto blk_0c0948ac;
    case 0x0c0948aeu: goto blk_0c0948ae;
    case 0x0c0948b0u: goto blk_0c0948b0;
    case 0x0c0948c0u: goto blk_0c0948c0;
    case 0x0c0948c2u: goto blk_0c0948c2;
    case 0x0c0948c4u: goto blk_0c0948c4;
    case 0x0c0948c6u: goto blk_0c0948c6;
    case 0x0c0948c8u: goto blk_0c0948c8;
    case 0x0c0948cau: goto blk_0c0948ca;
    case 0x0c0948ccu: goto blk_0c0948cc;
    case 0x0c0948ceu: goto blk_0c0948ce;
    case 0x0c0948d0u: goto blk_0c0948d0;
    case 0x0c0948d2u: goto blk_0c0948d2;
    case 0x0c0948d4u: goto blk_0c0948d4;
    case 0x0c0948d6u: goto blk_0c0948d6;
    case 0x0c0948d8u: goto blk_0c0948d8;
    case 0x0c0948e0u: goto blk_0c0948e0;
    case 0x0c0948e2u: goto blk_0c0948e2;
    case 0x0c0948e4u: goto blk_0c0948e4;
    case 0x0c0948e6u: goto blk_0c0948e6;
    case 0x0c0948e8u: goto blk_0c0948e8;
    case 0x0c0948eau: goto blk_0c0948ea;
    case 0x0c0948ecu: goto blk_0c0948ec;
    case 0x0c0948eeu: goto blk_0c0948ee;
    case 0x0c0948f0u: goto blk_0c0948f0;
    default: goto done;
    }
blk_0c08bfb4: {
    pc=0x0c08bfb4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfb4u) != 0x330cu) goto yield;
    r3 += r0;
    cycles -= 1;
    goto blk_0c08bfb6;
}
blk_0c08bfb6: {
    pc=0x0c08bfb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfb6u) != 0x375cu) goto yield;
    r7 += r5;
    cycles -= 1;
    goto blk_0c08bfb8;
}
blk_0c08bfb8: {
    pc=0x0c08bfb8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfb8u) != 0x2f32u) goto yield;
    WRITE_L(r15, r3);
    cycles -= 1;
    goto blk_0c08bfba;
}
blk_0c08bfba: {
    pc=0x0c08bfbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfbau) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c08bfbc;
}
blk_0c08bfbc: {
    pc=0x0c08bfbcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfbcu) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08bfbeu) != 0x65b3u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c08bfc0u;
    r5 = r11;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c08c0a6: {
    pc=0x0c08c0a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08c0a6u) != 0x6877u) goto yield;
    r8 = ~r7;
    cycles -= 1;
    goto blk_0c08c0a8;
}
blk_0c08c0a8: {
    pc=0x0c08c0a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08c0a8u) != 0x28d9u) goto yield;
    r8 &= r13;
    cycles -= 1;
    goto blk_0c08c0aa;
}
blk_0c08c0aa: {
    pc=0x0c08c0aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08c0aau) != 0x0484u) goto yield;
    WRITE_B(r0 + r4, (uint8_t)r8);
    cycles -= 1;
    pc=0x0c08c0acu; goto done;
}
blk_0c08d132: {
    pc=0x0c08d132u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08d132u) != 0x7bc2u) goto yield;
    r11 += -62;
    cycles -= 1;
    pc=0x0c08d134u; goto done;
}
blk_0c08e6f0: {
    pc=0x0c08e6f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e6f0u) != 0x6af6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c08e6f2;
}
blk_0c08e6f2: {
    pc=0x0c08e6f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e6f2u) != 0x69f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c08e6f4;
}
blk_0c08e6f4: {
    pc=0x0c08e6f4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e6f4u) != 0x000bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e6f6u) != 0x68f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = pr;
    r8 = READ_L(r15); r15 += 4;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c08e732: {
    pc=0x0c08e732u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c08e732u) != 0x412bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e734u) != 0x68f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = r1;
    r8 = READ_L(r15); r15 += 4;
    cycles -= 2;
    pc = target; goto done;
}
blk_0c08e7f0: {
    pc=0x0c08e7f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7f0u) != 0x1c2fu) goto yield;
    WRITE_L(r12 + 0x3c, r2);
    cycles -= 1;
    goto blk_0c08e7f2;
}
blk_0c08e7f2: {
    pc=0x0c08e7f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7f2u) != 0x2060u) goto yield;
    WRITE_B(r0, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c08e7f4;
}
blk_0c08e7f4: {
    pc=0x0c08e7f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7f4u) != 0x1c39u) goto yield;
    WRITE_L(r12 + 0x24, r3);
    cycles -= 1;
    goto blk_0c08e7f6;
}
blk_0c08e7f6: {
    pc=0x0c08e7f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7f6u) != 0x1585u) goto yield;
    WRITE_L(r5 + 0x14, r8);
    cycles -= 1;
    goto blk_0c08e7f8;
}
blk_0c08e7f8: {
    pc=0x0c08e7f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7f8u) != 0xec00u) goto yield;
    r12 = 0;
    cycles -= 1;
    goto blk_0c08e7fa;
}
blk_0c08e7fa: {
    pc=0x0c08e7fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7fau) != 0xdb29u) goto yield;
    if (!((uint32_t)(0x0c08e8a0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08e8a0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08e8a0)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c08e8a0);
    cycles -= 1;
    goto blk_0c08e7fc;
}
blk_0c08e7fc: {
    pc=0x0c08e7fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7fcu) != 0x6853u) goto yield;
    r8 = r5;
    cycles -= 1;
    goto blk_0c08e7fe;
}
blk_0c08e7fe: {
    pc=0x0c08e7feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e7feu) != 0x15a6u) goto yield;
    WRITE_L(r5 + 0x18, r10);
    cycles -= 1;
    goto blk_0c08e800;
}
blk_0c08e800: {
    pc=0x0c08e800u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e800u) != 0x2e02u) goto yield;
    WRITE_L(r14, r0);
    cycles -= 1;
    goto blk_0c08e802;
}
blk_0c08e802: {
    pc=0x0c08e802u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e802u) != 0x6ad6u) goto yield;
    if (!((uint32_t)(r13)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r13)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r13)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r13); r13 += 4;
    cycles -= 1;
    goto blk_0c08e804;
}
blk_0c08e804: {
    pc=0x0c08e804u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e804u) != 0xe400u) goto yield;
    r4 = 0;
    cycles -= 1;
    goto blk_0c08e806;
}
blk_0c08e806: {
    pc=0x0c08e806u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e806u) != 0xd523u) goto yield;
    if (!((uint32_t)(0x0c08e894)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08e894)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08e894)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c08e894);
    cycles -= 1;
    goto blk_0c08e808;
}
blk_0c08e808: {
    pc=0x0c08e808u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e808u) != 0x7c01u) goto yield;
    r12 += 1;
    cycles -= 1;
    goto blk_0c08e80a;
}
blk_0c08e80a: {
    pc=0x0c08e80au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e80au) != 0x5091u) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r9 + 0x4);
    cycles -= 1;
    goto blk_0c08e80c;
}
blk_0c08e80c: {
    pc=0x0c08e80cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e80cu) != 0x2a52u) goto yield;
    WRITE_L(r10, r5);
    cycles -= 1;
    goto blk_0c08e80e;
}
blk_0c08e80e: {
    pc=0x0c08e80eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e80eu) != 0x1a01u) goto yield;
    WRITE_L(r10 + 0x4, r0);
    cycles -= 1;
    goto blk_0c08e810;
}
blk_0c08e810: {
    pc=0x0c08e810u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e810u) != 0x67b0u) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r11);
    cycles -= 1;
    goto blk_0c08e812;
}
blk_0c08e812: {
    pc=0x0c08e812u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e812u) != 0xd01fu) goto yield;
    if (!((uint32_t)(0x0c08e890)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08e890)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08e890)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c08e890);
    cycles -= 1;
    goto blk_0c08e814;
}
blk_0c08e814: {
    pc=0x0c08e814u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e814u) != 0x667cu) goto yield;
    r6 = (uint8_t)r7;
    cycles -= 1;
    goto blk_0c08e816;
}
blk_0c08e816: {
    pc=0x0c08e816u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e816u) != 0x1a43u) goto yield;
    WRITE_L(r10 + 0xc, r4);
    cycles -= 1;
    goto blk_0c08e818;
}
blk_0c08e818: {
    pc=0x0c08e818u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e818u) != 0x7b02u) goto yield;
    r11 += 2;
    cycles -= 1;
    goto blk_0c08e81a;
}
blk_0c08e81a: {
    pc=0x0c08e81au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e81au) != 0x1a62u) goto yield;
    WRITE_L(r10 + 0x8, r6);
    cycles -= 1;
    goto blk_0c08e81c;
}
blk_0c08e81c: {
    pc=0x0c08e81cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e81cu) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e81eu) != 0x64a3u) goto yield;
    const uint32_t target = r0;
    pr = 0x0c08e820u;
    r4 = r10;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c08e852: {
    pc=0x0c08e852u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e852u) != 0x65a3u) goto yield;
    r5 = r10;
    cycles -= 1;
    goto blk_0c08e854;
}
blk_0c08e854: {
    pc=0x0c08e854u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e854u) != 0x1405u) goto yield;
    WRITE_L(r4 + 0x14, r0);
    cycles -= 1;
    goto blk_0c08e856;
}
blk_0c08e856: {
    pc=0x0c08e856u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e856u) != 0x7554u) goto yield;
    r5 += 84;
    cycles -= 1;
    goto blk_0c08e858;
}
blk_0c08e858: {
    pc=0x0c08e858u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e858u) != 0xd212u) goto yield;
    if (!((uint32_t)(0x0c08e8a4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c08e8a4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c08e8a4)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c08e8a4);
    cycles -= 1;
    goto blk_0c08e85a;
}
blk_0c08e85a: {
    pc=0x0c08e85au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e85au) != 0x1a59u) goto yield;
    WRITE_L(r10 + 0x24, r5);
    cycles -= 1;
    goto blk_0c08e85c;
}
blk_0c08e85c: {
    pc=0x0c08e85cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e85cu) != 0x5786u) goto yield;
    if (!((uint32_t)(r8 + 0x18)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x18)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x18)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r8 + 0x18);
    cycles -= 1;
    goto blk_0c08e85e;
}
blk_0c08e85e: {
    pc=0x0c08e85eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e85eu) != 0x1a2fu) goto yield;
    WRITE_L(r10 + 0x3c, r2);
    cycles -= 1;
    goto blk_0c08e860;
}
blk_0c08e860: {
    pc=0x0c08e860u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e860u) != 0x2430u) goto yield;
    WRITE_B(r4, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c08e862;
}
blk_0c08e862: {
    pc=0x0c08e862u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e862u) != 0xea09u) goto yield;
    r10 = 9;
    cycles -= 1;
    goto blk_0c08e864;
}
blk_0c08e864: {
    pc=0x0c08e864u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e864u) != 0x3ca6u) goto yield;
    t = ((uint32_t)r12 > (uint32_t)r10);
    cycles -= 1;
    goto blk_0c08e866;
}
blk_0c08e866: {
    pc=0x0c08e866u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e866u) != 0x8fccu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e868u) != 0x1476u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r4 + 0x18, r7);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c08e802; }
    goto blk_0c08e86a;
}
blk_0c08e86a: {
    pc=0x0c08e86au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e86au) != 0xaf3bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e86cu) != 0x7e04u) goto yield;
    r14 += 4;
    cycles -= 3;
    pc=0x0c08e6e4u; goto done;
}
blk_0c08e966: {
    pc=0x0c08e966u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e966u) != 0x6623u) goto yield;
    r6 = r2;
    cycles -= 1;
    goto blk_0c08e968;
}
blk_0c08e968: {
    pc=0x0c08e968u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e968u) != 0x76e8u) goto yield;
    r6 += -24;
    cycles -= 1;
    goto blk_0c08e96a;
}
blk_0c08e96a: {
    pc=0x0c08e96au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e96au) != 0x74e0u) goto yield;
    r4 += -32;
    cycles -= 1;
    goto blk_0c08e96c;
}
blk_0c08e96c: {
    pc=0x0c08e96cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e96cu) != 0x2760u) goto yield;
    WRITE_B(r7, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c08e96e;
}
blk_0c08e96e: {
    pc=0x0c08e96eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e96eu) != 0x1346u) goto yield;
    WRITE_L(r3 + 0x18, r4);
    cycles -= 1;
    pc=0x0c08e970u; goto done;
}
blk_0c08e994: {
    pc=0x0c08e994u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c08e994u) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c08e996;
}
blk_0c08e996: {
    pc=0x0c08e996u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e996u) != 0xaea4u) goto yield;
    if (mmpork_hot_ext_op(0x0c08e998u) != 0x2690u) goto yield;
    WRITE_B(r6, (uint8_t)r9);
    cycles -= 3;
    pc=0x0c08e6e2u; goto done;
}
blk_0c08e9d6: {
    pc=0x0c08e9d6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c08e9d6u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c08e9d8u) != 0x1503u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c08e9dau;
    WRITE_L(r5 + 0xc, r0);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0947c8: {
    pc=0x0c0947c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947c8u) != 0xec00u) goto yield;
    r12 = 0;
    cycles -= 1;
    goto blk_0c0947ca;
}
blk_0c0947ca: {
    pc=0x0c0947cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947cau) != 0x23c0u) goto yield;
    WRITE_B(r3, (uint8_t)r12);
    cycles -= 1;
    goto blk_0c0947cc;
}
blk_0c0947cc: {
    pc=0x0c0947ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947ccu) != 0x6350u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r5);
    cycles -= 1;
    goto blk_0c0947ce;
}
blk_0c0947ce: {
    pc=0x0c0947ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947ceu) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c0947d0;
}
blk_0c0947d0: {
    pc=0x0c0947d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947d0u) != 0x27c0u) goto yield;
    WRITE_B(r7, (uint8_t)r12);
    cycles -= 1;
    goto blk_0c0947d2;
}
blk_0c0947d2: {
    pc=0x0c0947d2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0947d2u) != 0xafddu) goto yield;
    if (mmpork_hot_ext_op(0x0c0947d4u) != 0x2530u) goto yield;
    WRITE_B(r5, (uint8_t)r3);
    cycles -= 3;
    pc=0x0c094790u; goto done;
}
blk_0c0947fa: {
    pc=0x0c0947fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0947fau) != 0x6163u) goto yield;
    r1 = r6;
    cycles -= 1;
    pc=0x0c0947fcu; goto done;
}
blk_0c094850: {
    pc=0x0c094850u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094850u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c094852;
}
blk_0c094852: {
    pc=0x0c094852u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094852u) != 0x0a27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c094854;
}
blk_0c094854: {
    pc=0x0c094854u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094854u) != 0xd6a6u) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c094856;
}
blk_0c094856: {
    pc=0x0c094856u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094856u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c094858;
}
blk_0c094858: {
    pc=0x0c094858u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094858u) != 0x326cu) goto yield;
    r2 += r6;
    cycles -= 1;
    goto blk_0c09485a;
}
blk_0c09485a: {
    pc=0x0c09485au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09485au) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c09485c;
}
blk_0c09485c: {
    pc=0x0c09485cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09485cu) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c09485e;
}
blk_0c09485e: {
    pc=0x0c09485eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09485eu) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c094860;
}
blk_0c094860: {
    pc=0x0c094860u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094860u) != 0xcb01u) goto yield;
    r0 |= 0x01;
    cycles -= 3;
    goto blk_0c094862;
}
blk_0c094862: {
    pc=0x0c094862u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094862u) != 0x2101u) goto yield;
    WRITE_W(r1, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c094864;
}
blk_0c094864: {
    pc=0x0c094864u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094864u) != 0x7275u) goto yield;
    r2 += 117;
    cycles -= 1;
    goto blk_0c094866;
}
blk_0c094866: {
    pc=0x0c094866u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094866u) != 0x6b20u) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 1;
    goto blk_0c094868;
}
blk_0c094868: {
    pc=0x0c094868u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094868u) != 0x7b01u) goto yield;
    r11 += 1;
    cycles -= 1;
    goto blk_0c09486a;
}
blk_0c09486a: {
    pc=0x0c09486au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09486au) != 0xaf91u) goto yield;
    if (mmpork_hot_ext_op(0x0c09486cu) != 0x22b0u) goto yield;
    WRITE_B(r2, (uint8_t)r11);
    cycles -= 3;
    pc=0x0c094790u; goto done;
}
blk_0c094870: {
    pc=0x0c094870u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094870u) != 0xe878u) goto yield;
    r8 = 120;
    cycles -= 1;
    goto blk_0c094872;
}
blk_0c094872: {
    pc=0x0c094872u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094872u) != 0x0a87u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c094874;
}
blk_0c094874: {
    pc=0x0c094874u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094874u) != 0xd99eu) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c094876;
}
blk_0c094876: {
    pc=0x0c094876u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094876u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c094878;
}
blk_0c094878: {
    pc=0x0c094878u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094878u) != 0x329cu) goto yield;
    r2 += r9;
    cycles -= 1;
    goto blk_0c09487a;
}
blk_0c09487a: {
    pc=0x0c09487au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09487au) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c09487c;
}
blk_0c09487c: {
    pc=0x0c09487cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09487cu) != 0x6021u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c09487e;
}
blk_0c09487e: {
    pc=0x0c09487eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09487eu) != 0x72a2u) goto yield;
    r2 += -94;
    cycles -= 1;
    goto blk_0c094880;
}
blk_0c094880: {
    pc=0x0c094880u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094880u) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c094882;
}
blk_0c094882: {
    pc=0x0c094882u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094882u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c094884;
}
blk_0c094884: {
    pc=0x0c094884u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094884u) != 0x8f84u) goto yield;
    if (mmpork_hot_ext_op(0x0c094886u) != 0x7275u) goto yield;
    const int taken = (!t) != 0;
    r2 += 117;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c094790u; goto done; }
    goto blk_0c094888;
}
blk_0c094888: {
    pc=0x0c094888u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094888u) != 0xafeeu) goto yield;
    if (mmpork_hot_ext_op(0x0c09488au) != 0x6b20u) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 3;
    goto blk_0c094868;
}
blk_0c094890: {
    pc=0x0c094890u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094890u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c094892;
}
blk_0c094892: {
    pc=0x0c094892u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094892u) != 0x0a37u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c094894;
}
blk_0c094894: {
    pc=0x0c094894u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094894u) != 0xd796u) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c094896;
}
blk_0c094896: {
    pc=0x0c094896u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094896u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c094898;
}
blk_0c094898: {
    pc=0x0c094898u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094898u) != 0x337cu) goto yield;
    r3 += r7;
    cycles -= 1;
    goto blk_0c09489a;
}
blk_0c09489a: {
    pc=0x0c09489au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09489au) != 0x6b33u) goto yield;
    r11 = r3;
    cycles -= 1;
    goto blk_0c09489c;
}
blk_0c09489c: {
    pc=0x0c09489cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09489cu) != 0x7376u) goto yield;
    r3 += 118;
    cycles -= 1;
    goto blk_0c09489e;
}
blk_0c09489e: {
    pc=0x0c09489eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09489eu) != 0x7b5eu) goto yield;
    r11 += 94;
    cycles -= 1;
    goto blk_0c0948a0;
}
blk_0c0948a0: {
    pc=0x0c0948a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948a0u) != 0x6530u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0948a2;
}
blk_0c0948a2: {
    pc=0x0c0948a2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948a2u) != 0x6cb1u) goto yield;
    r12 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c0948a4;
}
blk_0c0948a4: {
    pc=0x0c0948a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948a4u) != 0x615cu) goto yield;
    r1 = (uint8_t)r5;
    cycles -= 1;
    goto blk_0c0948a6;
}
blk_0c0948a6: {
    pc=0x0c0948a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948a6u) != 0x2c1bu) goto yield;
    r12 |= r1;
    cycles -= 1;
    goto blk_0c0948a8;
}
blk_0c0948a8: {
    pc=0x0c0948a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948a8u) != 0x2bc1u) goto yield;
    WRITE_W(r11, (uint16_t)r12);
    cycles -= 1;
    goto blk_0c0948aa;
}
blk_0c0948aa: {
    pc=0x0c0948aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948aau) != 0x73ffu) goto yield;
    r3 += -1;
    cycles -= 1;
    goto blk_0c0948ac;
}
blk_0c0948ac: {
    pc=0x0c0948acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948acu) != 0x6030u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0948ae;
}
blk_0c0948ae: {
    pc=0x0c0948aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948aeu) != 0x7001u) goto yield;
    r0 += 1;
    cycles -= 1;
    goto blk_0c0948b0;
}
blk_0c0948b0: {
    pc=0x0c0948b0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0948b0u) != 0xaf6eu) goto yield;
    if (mmpork_hot_ext_op(0x0c0948b2u) != 0x2300u) goto yield;
    WRITE_B(r3, (uint8_t)r0);
    cycles -= 3;
    pc=0x0c094790u; goto done;
}
blk_0c0948c0: {
    pc=0x0c0948c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948c0u) != 0xe978u) goto yield;
    r9 = 120;
    cycles -= 1;
    goto blk_0c0948c2;
}
blk_0c0948c2: {
    pc=0x0c0948c2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0948c2u) != 0x0a97u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r9 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c0948c4;
}
blk_0c0948c4: {
    pc=0x0c0948c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948c4u) != 0xd28au) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c0948c6;
}
blk_0c0948c6: {
    pc=0x0c0948c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948c6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0948c8;
}
blk_0c0948c8: {
    pc=0x0c0948c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948c8u) != 0x332cu) goto yield;
    r3 += r2;
    cycles -= 1;
    goto blk_0c0948ca;
}
blk_0c0948ca: {
    pc=0x0c0948cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948cau) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c0948cc;
}
blk_0c0948cc: {
    pc=0x0c0948ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948ccu) != 0x6431u) goto yield;
    r4 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c0948ce;
}
blk_0c0948ce: {
    pc=0x0c0948ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948ceu) != 0x7318u) goto yield;
    r3 += 24;
    cycles -= 1;
    goto blk_0c0948d0;
}
blk_0c0948d0: {
    pc=0x0c0948d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948d0u) != 0x6630u) goto yield;
    r6 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0948d2;
}
blk_0c0948d2: {
    pc=0x0c0948d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948d2u) != 0x738au) goto yield;
    r3 += -118;
    cycles -= 1;
    goto blk_0c0948d4;
}
blk_0c0948d4: {
    pc=0x0c0948d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948d4u) != 0x606cu) goto yield;
    r0 = (uint8_t)r6;
    cycles -= 1;
    goto blk_0c0948d6;
}
blk_0c0948d6: {
    pc=0x0c0948d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948d6u) != 0x2408u) goto yield;
    t = (r4 & r0) == 0;
    cycles -= 1;
    goto blk_0c0948d8;
}
blk_0c0948d8: {
    pc=0x0c0948d8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0948d8u) != 0x8dc4u) goto yield;
    if (mmpork_hot_ext_op(0x0c0948dau) != 0x6233u) goto yield;
    const int taken = (t) != 0;
    r2 = r3;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c094864; }
    pc=0x0c0948dcu; goto done;
}
blk_0c0948e0: {
    pc=0x0c0948e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948e0u) != 0xe778u) goto yield;
    r7 = 120;
    cycles -= 1;
    goto blk_0c0948e2;
}
blk_0c0948e2: {
    pc=0x0c0948e2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0948e2u) != 0x0a77u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c0948e4;
}
blk_0c0948e4: {
    pc=0x0c0948e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948e4u) != 0xd582u) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c0948e6;
}
blk_0c0948e6: {
    pc=0x0c0948e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948e6u) != 0xeb00u) goto yield;
    r11 = 0;
    cycles -= 1;
    goto blk_0c0948e8;
}
blk_0c0948e8: {
    pc=0x0c0948e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948e8u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c0948ea;
}
blk_0c0948ea: {
    pc=0x0c0948eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948eau) != 0x385cu) goto yield;
    r8 += r5;
    cycles -= 1;
    goto blk_0c0948ec;
}
blk_0c0948ec: {
    pc=0x0c0948ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948ecu) != 0x6c83u) goto yield;
    r12 = r8;
    cycles -= 1;
    goto blk_0c0948ee;
}
blk_0c0948ee: {
    pc=0x0c0948eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948eeu) != 0x7c5eu) goto yield;
    r12 += 94;
    cycles -= 1;
    goto blk_0c0948f0;
}
blk_0c0948f0: {
    pc=0x0c0948f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948f0u) != 0x60c1u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r12);
    cycles -= 1;
    pc=0x0c0948f2u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0948f2(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0948f2u: goto blk_0c0948f2;
    case 0x0c0948f4u: goto blk_0c0948f4;
    case 0x0c0948f6u: goto blk_0c0948f6;
    case 0x0c0948f8u: goto blk_0c0948f8;
    case 0x0c0948fau: goto blk_0c0948fa;
    case 0x0c0948fcu: goto blk_0c0948fc;
    case 0x0c094938u: goto blk_0c094938;
    case 0x0c09493au: goto blk_0c09493a;
    case 0x0c09493cu: goto blk_0c09493c;
    case 0x0c09493eu: goto blk_0c09493e;
    case 0x0c094940u: goto blk_0c094940;
    case 0x0c094942u: goto blk_0c094942;
    case 0x0c094944u: goto blk_0c094944;
    case 0x0c094964u: goto blk_0c094964;
    case 0x0c094966u: goto blk_0c094966;
    case 0x0c094968u: goto blk_0c094968;
    case 0x0c09496au: goto blk_0c09496a;
    case 0x0c09496eu: goto blk_0c09496e;
    case 0x0c094970u: goto blk_0c094970;
    case 0x0c094972u: goto blk_0c094972;
    case 0x0c094974u: goto blk_0c094974;
    case 0x0c094976u: goto blk_0c094976;
    case 0x0c094978u: goto blk_0c094978;
    case 0x0c09497au: goto blk_0c09497a;
    case 0x0c09497cu: goto blk_0c09497c;
    case 0x0c094980u: goto blk_0c094980;
    case 0x0c094982u: goto blk_0c094982;
    case 0x0c094984u: goto blk_0c094984;
    case 0x0c094986u: goto blk_0c094986;
    case 0x0c094990u: goto blk_0c094990;
    case 0x0c0949f0u: goto blk_0c0949f0;
    case 0x0c0949f2u: goto blk_0c0949f2;
    case 0x0c0949f4u: goto blk_0c0949f4;
    case 0x0c0949f6u: goto blk_0c0949f6;
    case 0x0c0949f8u: goto blk_0c0949f8;
    case 0x0c0949fau: goto blk_0c0949fa;
    case 0x0c0949fcu: goto blk_0c0949fc;
    case 0x0c0949feu: goto blk_0c0949fe;
    case 0x0c094a00u: goto blk_0c094a00;
    case 0x0c094a10u: goto blk_0c094a10;
    case 0x0c094a12u: goto blk_0c094a12;
    case 0x0c094a14u: goto blk_0c094a14;
    case 0x0c094a16u: goto blk_0c094a16;
    case 0x0c094a18u: goto blk_0c094a18;
    case 0x0c094a1au: goto blk_0c094a1a;
    case 0x0c094a1cu: goto blk_0c094a1c;
    case 0x0c094a1eu: goto blk_0c094a1e;
    case 0x0c094a20u: goto blk_0c094a20;
    case 0x0c094a30u: goto blk_0c094a30;
    case 0x0c094a32u: goto blk_0c094a32;
    case 0x0c094a34u: goto blk_0c094a34;
    case 0x0c094a36u: goto blk_0c094a36;
    case 0x0c094a38u: goto blk_0c094a38;
    case 0x0c094a3au: goto blk_0c094a3a;
    case 0x0c094a3cu: goto blk_0c094a3c;
    case 0x0c094a3eu: goto blk_0c094a3e;
    case 0x0c094a40u: goto blk_0c094a40;
    case 0x0c0951aau: goto blk_0c0951aa;
    case 0x0c0951acu: goto blk_0c0951ac;
    case 0x0c0951aeu: goto blk_0c0951ae;
    case 0x0c0951b0u: goto blk_0c0951b0;
    case 0x0c0951b2u: goto blk_0c0951b2;
    case 0x0c0951b4u: goto blk_0c0951b4;
    case 0x0c0951b6u: goto blk_0c0951b6;
    case 0x0c0951b8u: goto blk_0c0951b8;
    case 0x0c0951bau: goto blk_0c0951ba;
    case 0x0c0951bcu: goto blk_0c0951bc;
    case 0x0c0951beu: goto blk_0c0951be;
    case 0x0c0951c0u: goto blk_0c0951c0;
    case 0x0c0951c2u: goto blk_0c0951c2;
    case 0x0c0951c4u: goto blk_0c0951c4;
    case 0x0c0951c6u: goto blk_0c0951c6;
    case 0x0c0951c8u: goto blk_0c0951c8;
    case 0x0c0951cau: goto blk_0c0951ca;
    case 0x0c0951ccu: goto blk_0c0951cc;
    case 0x0c0951ceu: goto blk_0c0951ce;
    case 0x0c0951d2u: goto blk_0c0951d2;
    case 0x0c0951d4u: goto blk_0c0951d4;
    case 0x0c0951f0u: goto blk_0c0951f0;
    case 0x0c0951f2u: goto blk_0c0951f2;
    case 0x0c0951f4u: goto blk_0c0951f4;
    case 0x0c0951f6u: goto blk_0c0951f6;
    case 0x0c0951f8u: goto blk_0c0951f8;
    case 0x0c0951fau: goto blk_0c0951fa;
    case 0x0c0951fcu: goto blk_0c0951fc;
    case 0x0c0951feu: goto blk_0c0951fe;
    case 0x0c095200u: goto blk_0c095200;
    case 0x0c095202u: goto blk_0c095202;
    case 0x0c095210u: goto blk_0c095210;
    case 0x0c095212u: goto blk_0c095212;
    case 0x0c095214u: goto blk_0c095214;
    case 0x0c095216u: goto blk_0c095216;
    case 0x0c095254u: goto blk_0c095254;
    case 0x0c095256u: goto blk_0c095256;
    case 0x0c095258u: goto blk_0c095258;
    case 0x0c09525au: goto blk_0c09525a;
    case 0x0c09525cu: goto blk_0c09525c;
    case 0x0c09525eu: goto blk_0c09525e;
    case 0x0c095260u: goto blk_0c095260;
    case 0x0c095262u: goto blk_0c095262;
    case 0x0c095264u: goto blk_0c095264;
    case 0x0c095266u: goto blk_0c095266;
    case 0x0c095268u: goto blk_0c095268;
    case 0x0c09526cu: goto blk_0c09526c;
    case 0x0c09526eu: goto blk_0c09526e;
    case 0x0c095270u: goto blk_0c095270;
    case 0x0c095272u: goto blk_0c095272;
    case 0x0c095274u: goto blk_0c095274;
    case 0x0c095276u: goto blk_0c095276;
    case 0x0c095278u: goto blk_0c095278;
    case 0x0c09527au: goto blk_0c09527a;
    case 0x0c09527cu: goto blk_0c09527c;
    case 0x0c09527eu: goto blk_0c09527e;
    case 0x0c095280u: goto blk_0c095280;
    case 0x0c095282u: goto blk_0c095282;
    case 0x0c095284u: goto blk_0c095284;
    case 0x0c095286u: goto blk_0c095286;
    case 0x0c095288u: goto blk_0c095288;
    case 0x0c09528au: goto blk_0c09528a;
    case 0x0c09528cu: goto blk_0c09528c;
    case 0x0c09528eu: goto blk_0c09528e;
    case 0x0c095290u: goto blk_0c095290;
    case 0x0c095292u: goto blk_0c095292;
    case 0x0c095294u: goto blk_0c095294;
    case 0x0c095296u: goto blk_0c095296;
    case 0x0c095298u: goto blk_0c095298;
    case 0x0c09529au: goto blk_0c09529a;
    case 0x0c09529cu: goto blk_0c09529c;
    default: goto done;
    }
blk_0c0948f2: {
    pc=0x0c0948f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948f2u) != 0x6383u) goto yield;
    r3 = r8;
    cycles -= 1;
    goto blk_0c0948f4;
}
blk_0c0948f4: {
    pc=0x0c0948f4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0948f4u) != 0xcb02u) goto yield;
    r0 |= 0x02;
    cycles -= 3;
    goto blk_0c0948f6;
}
blk_0c0948f6: {
    pc=0x0c0948f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948f6u) != 0x7875u) goto yield;
    r8 += 117;
    cycles -= 1;
    goto blk_0c0948f8;
}
blk_0c0948f8: {
    pc=0x0c0948f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948f8u) != 0x2c01u) goto yield;
    WRITE_W(r12, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c0948fa;
}
blk_0c0948fa: {
    pc=0x0c0948fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0948fau) != 0x7374u) goto yield;
    r3 += 116;
    cycles -= 1;
    goto blk_0c0948fc;
}
blk_0c0948fc: {
    pc=0x0c0948fcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0948fcu) != 0xafd6u) goto yield;
    if (mmpork_hot_ext_op(0x0c0948feu) != 0x28b0u) goto yield;
    WRITE_B(r8, (uint8_t)r11);
    cycles -= 3;
    pc=0x0c0948acu; goto done;
}
blk_0c094938: {
    pc=0x0c094938u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094938u) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c09493a;
}
blk_0c09493a: {
    pc=0x0c09493au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09493au) != 0x96d6u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c094aea);
    cycles -= 1;
    goto blk_0c09493c;
}
blk_0c09493c: {
    pc=0x0c09493cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09493cu) != 0x780cu) goto yield;
    r8 += 12;
    cycles -= 1;
    goto blk_0c09493e;
}
blk_0c09493e: {
    pc=0x0c09493eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09493eu) != 0x2862u) goto yield;
    WRITE_L(r8, r6);
    cycles -= 1;
    goto blk_0c094940;
}
blk_0c094940: {
    pc=0x0c094940u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094940u) != 0x2866u) goto yield;
    r8 -= 4; WRITE_L(r8, r6);
    cycles -= 1;
    goto blk_0c094942;
}
blk_0c094942: {
    pc=0x0c094942u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094942u) != 0x7808u) goto yield;
    r8 += 8;
    cycles -= 1;
    goto blk_0c094944;
}
blk_0c094944: {
    pc=0x0c094944u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094944u) != 0x2832u) goto yield;
    WRITE_L(r8, r3);
    cycles -= 1;
    pc=0x0c094946u; goto done;
}
blk_0c094964: {
    pc=0x0c094964u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094964u) != 0x0107u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r1);
    cycles -= 2;
    goto blk_0c094966;
}
blk_0c094966: {
    pc=0x0c094966u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094966u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c094968;
}
blk_0c094968: {
    pc=0x0c094968u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094968u) != 0x4211u) goto yield;
    t = ((int32_t)r2 >= 0);
    cycles -= 1;
    goto blk_0c09496a;
}
blk_0c09496a: {
    pc=0x0c09496au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09496au) != 0x8f11u) goto yield;
    if (mmpork_hot_ext_op(0x0c09496cu) != 0x764cu) goto yield;
    const int taken = (!t) != 0;
    r6 += 76;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c094990; }
    goto blk_0c09496e;
}
blk_0c09496e: {
    pc=0x0c09496eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09496eu) != 0xebfbu) goto yield;
    r11 = -5;
    cycles -= 1;
    goto blk_0c094970;
}
blk_0c094970: {
    pc=0x0c094970u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094970u) != 0x42bcu) goto yield;
    { uint32_t shift=r11 & 31; r2=((int32_t)r11>=0) ? (r2 << shift) : (shift ? ((uint32_t)((int32_t)r2 >> (32-shift))) : ((uint32_t)((int32_t)r2 >> 31))); }
    cycles -= 1;
    goto blk_0c094972;
}
blk_0c094972: {
    pc=0x0c094972u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094972u) != 0x9cbau) goto yield;
    r12 = (int32_t)(int16_t)READ_W_PC(0x0c094aea);
    cycles -= 1;
    goto blk_0c094974;
}
blk_0c094974: {
    pc=0x0c094974u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094974u) != 0x3c2cu) goto yield;
    r12 += r2;
    cycles -= 1;
    goto blk_0c094976;
}
blk_0c094976: {
    pc=0x0c094976u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094976u) != 0x26c2u) goto yield;
    WRITE_L(r6, r12);
    cycles -= 1;
    goto blk_0c094978;
}
blk_0c094978: {
    pc=0x0c094978u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094978u) != 0x6132u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r3);
    cycles -= 1;
    goto blk_0c09497a;
}
blk_0c09497a: {
    pc=0x0c09497au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09497au) != 0x4110u) goto yield;
    r1--; t = (r1 == 0);
    cycles -= 1;
    goto blk_0c09497c;
}
blk_0c09497c: {
    pc=0x0c09497cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09497cu) != 0x8fe5u) goto yield;
    if (mmpork_hot_ext_op(0x0c09497eu) != 0x2312u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r3, r1);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c09494au; goto done; }
    goto blk_0c094980;
}
blk_0c094980: {
    pc=0x0c094980u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094980u) != 0x7840u) goto yield;
    r8 += 64;
    cycles -= 1;
    goto blk_0c094982;
}
blk_0c094982: {
    pc=0x0c094982u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094982u) != 0x2810u) goto yield;
    WRITE_B(r8, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c094984;
}
blk_0c094984: {
    pc=0x0c094984u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094984u) != 0x2910u) goto yield;
    WRITE_B(r9, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c094986;
}
blk_0c094986: {
    pc=0x0c094986u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094986u) != 0xaf39u) goto yield;
    if (mmpork_hot_ext_op(0x0c094988u) != 0x6170u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 3;
    pc=0x0c0947fcu; goto done;
}
blk_0c094990: {
    pc=0x0c094990u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094990u) != 0xafedu) goto yield;
    if (mmpork_hot_ext_op(0x0c094992u) != 0x721fu) goto yield;
    r2 += 31;
    cycles -= 3;
    goto blk_0c09496e;
}
blk_0c0949f0: {
    pc=0x0c0949f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949f0u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c0949f2;
}
blk_0c0949f2: {
    pc=0x0c0949f2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0949f2u) != 0x0a27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c0949f4;
}
blk_0c0949f4: {
    pc=0x0c0949f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949f4u) != 0xd53eu) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c0949f6;
}
blk_0c0949f6: {
    pc=0x0c0949f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949f6u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c0949f8;
}
blk_0c0949f8: {
    pc=0x0c0949f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949f8u) != 0x325cu) goto yield;
    r2 += r5;
    cycles -= 1;
    goto blk_0c0949fa;
}
blk_0c0949fa: {
    pc=0x0c0949fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949fau) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c0949fc;
}
blk_0c0949fc: {
    pc=0x0c0949fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949fcu) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c0949fe;
}
blk_0c0949fe: {
    pc=0x0c0949feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0949feu) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c094a00;
}
blk_0c094a00: {
    pc=0x0c094a00u;
    if (cycles < 5) goto yield;
    if (mmpork_hot_ext_op(0x0c094a00u) != 0xaf2fu) goto yield;
    if (mmpork_hot_ext_op(0x0c094a02u) != 0xcb04u) goto yield;
    r0 |= 0x04;
    cycles -= 5;
    pc=0x0c094862u; goto done;
}
blk_0c094a10: {
    pc=0x0c094a10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a10u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c094a12;
}
blk_0c094a12: {
    pc=0x0c094a12u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094a12u) != 0x0a37u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c094a14;
}
blk_0c094a14: {
    pc=0x0c094a14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a14u) != 0xd036u) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c094a16;
}
blk_0c094a16: {
    pc=0x0c094a16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a16u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c094a18;
}
blk_0c094a18: {
    pc=0x0c094a18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a18u) != 0x320cu) goto yield;
    r2 += r0;
    cycles -= 1;
    goto blk_0c094a1a;
}
blk_0c094a1a: {
    pc=0x0c094a1au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a1au) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c094a1c;
}
blk_0c094a1c: {
    pc=0x0c094a1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a1cu) != 0x6021u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c094a1e;
}
blk_0c094a1e: {
    pc=0x0c094a1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a1eu) != 0x72a2u) goto yield;
    r2 += -94;
    cycles -= 1;
    goto blk_0c094a20;
}
blk_0c094a20: {
    pc=0x0c094a20u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c094a20u) != 0xaf2fu) goto yield;
    if (mmpork_hot_ext_op(0x0c094a22u) != 0xc904u) goto yield;
    r0 &= 0x04;
    cycles -= 3;
    pc=0x0c094882u; goto done;
}
blk_0c094a30: {
    pc=0x0c094a30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a30u) != 0xec78u) goto yield;
    r12 = 120;
    cycles -= 1;
    goto blk_0c094a32;
}
blk_0c094a32: {
    pc=0x0c094a32u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c094a32u) != 0x0ac7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r12 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c094a34;
}
blk_0c094a34: {
    pc=0x0c094a34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a34u) != 0xd42eu) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c094af0)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c094af0);
    cycles -= 1;
    goto blk_0c094a36;
}
blk_0c094a36: {
    pc=0x0c094a36u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a36u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c094a38;
}
blk_0c094a38: {
    pc=0x0c094a38u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a38u) != 0x324cu) goto yield;
    r2 += r4;
    cycles -= 1;
    goto blk_0c094a3a;
}
blk_0c094a3a: {
    pc=0x0c094a3au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a3au) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c094a3c;
}
blk_0c094a3c: {
    pc=0x0c094a3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a3cu) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c094a3e;
}
blk_0c094a3e: {
    pc=0x0c094a3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c094a3eu) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c094a40;
}
blk_0c094a40: {
    pc=0x0c094a40u;
    if (cycles < 5) goto yield;
    if (mmpork_hot_ext_op(0x0c094a40u) != 0xaf0fu) goto yield;
    if (mmpork_hot_ext_op(0x0c094a42u) != 0xcb08u) goto yield;
    r0 |= 0x08;
    cycles -= 5;
    pc=0x0c094862u; goto done;
}
blk_0c0951aa: {
    pc=0x0c0951aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951aau) != 0xe778u) goto yield;
    r7 = 120;
    cycles -= 1;
    goto blk_0c0951ac;
}
blk_0c0951ac: {
    pc=0x0c0951acu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0951acu) != 0x0a77u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c0951ae;
}
blk_0c0951ae: {
    pc=0x0c0951aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951aeu) != 0xd464u) goto yield;
    if (!((uint32_t)(0x0c095340)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095340)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095340)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c095340);
    cycles -= 1;
    goto blk_0c0951b0;
}
blk_0c0951b0: {
    pc=0x0c0951b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951b0u) != 0xe302u) goto yield;
    r3 = 2;
    cycles -= 1;
    goto blk_0c0951b2;
}
blk_0c0951b2: {
    pc=0x0c0951b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951b2u) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c0951b4;
}
blk_0c0951b4: {
    pc=0x0c0951b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951b4u) != 0x364cu) goto yield;
    r6 += r4;
    cycles -= 1;
    goto blk_0c0951b6;
}
blk_0c0951b6: {
    pc=0x0c0951b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951b6u) != 0x6562u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r6);
    cycles -= 1;
    goto blk_0c0951b8;
}
blk_0c0951b8: {
    pc=0x0c0951b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951b8u) != 0xe000u) goto yield;
    r0 = 0;
    cycles -= 1;
    goto blk_0c0951ba;
}
blk_0c0951ba: {
    pc=0x0c0951bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951bau) != 0xd966u) goto yield;
    if (!((uint32_t)(0x0c095354)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095354)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095354)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c095354);
    cycles -= 1;
    goto blk_0c0951bc;
}
blk_0c0951bc: {
    pc=0x0c0951bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951bcu) != 0x259bu) goto yield;
    r5 |= r9;
    cycles -= 1;
    goto blk_0c0951be;
}
blk_0c0951be: {
    pc=0x0c0951beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951beu) != 0x2652u) goto yield;
    WRITE_L(r6, r5);
    cycles -= 1;
    goto blk_0c0951c0;
}
blk_0c0951c0: {
    pc=0x0c0951c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951c0u) != 0x7640u) goto yield;
    r6 += 64;
    cycles -= 1;
    goto blk_0c0951c2;
}
blk_0c0951c2: {
    pc=0x0c0951c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951c2u) != 0x2630u) goto yield;
    WRITE_B(r6, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c0951c4;
}
blk_0c0951c4: {
    pc=0x0c0951c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951c4u) != 0x7637u) goto yield;
    r6 += 55;
    cycles -= 1;
    goto blk_0c0951c6;
}
blk_0c0951c6: {
    pc=0x0c0951c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951c6u) != 0x2600u) goto yield;
    WRITE_B(r6, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0951c8;
}
blk_0c0951c8: {
    pc=0x0c0951c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951c8u) != 0x7689u) goto yield;
    r6 += -119;
    cycles -= 1;
    goto blk_0c0951ca;
}
blk_0c0951ca: {
    pc=0x0c0951cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951cau) != 0x5063u) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r6 + 0xc);
    cycles -= 1;
    goto blk_0c0951cc;
}
blk_0c0951cc: {
    pc=0x0c0951ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951ccu) != 0x880cu) goto yield;
    t = (r0 == 12);
    cycles -= 1;
    goto blk_0c0951ce;
}
blk_0c0951ce: {
    pc=0x0c0951ceu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0951ceu) != 0x8d1fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0951d0u) != 0x880eu) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 14);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095210; }
    goto blk_0c0951d2;
}
blk_0c0951d2: {
    pc=0x0c0951d2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0951d2u) != 0x890du) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0951f0; }
    goto blk_0c0951d4;
}
blk_0c0951d4: {
    pc=0x0c0951d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951d4u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    pc=0x0c0951d6u; goto done;
}
blk_0c0951f0: {
    pc=0x0c0951f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951f0u) != 0xd25au) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c09535c);
    cycles -= 1;
    goto blk_0c0951f2;
}
blk_0c0951f2: {
    pc=0x0c0951f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951f2u) != 0xd15bu) goto yield;
    if (!((uint32_t)(0x0c095360)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095360)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095360)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c095360);
    cycles -= 1;
    goto blk_0c0951f4;
}
blk_0c0951f4: {
    pc=0x0c0951f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951f4u) != 0x6022u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r2);
    cycles -= 1;
    goto blk_0c0951f6;
}
blk_0c0951f6: {
    pc=0x0c0951f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951f6u) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c0951f8;
}
blk_0c0951f8: {
    pc=0x0c0951f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951f8u) != 0x081cu) goto yield;
    r8 = (int32_t)(int8_t)READ_B(r0 + r1);
    cycles -= 1;
    goto blk_0c0951fa;
}
blk_0c0951fa: {
    pc=0x0c0951fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951fau) != 0x648cu) goto yield;
    r4 = (uint8_t)r8;
    cycles -= 1;
    goto blk_0c0951fc;
}
blk_0c0951fc: {
    pc=0x0c0951fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0951fcu) != 0x2448u) goto yield;
    t = (r4 & r4) == 0;
    cycles -= 1;
    goto blk_0c0951fe;
}
blk_0c0951fe: {
    pc=0x0c0951feu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0951feu) != 0x89e9u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0951d4; }
    goto blk_0c095200;
}
blk_0c095200: {
    pc=0x0c095200u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095200u) != 0xdb58u) goto yield;
    if (!((uint32_t)(0x0c095364)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095364)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095364)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c095364);
    cycles -= 1;
    goto blk_0c095202;
}
blk_0c095202: {
    pc=0x0c095202u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095202u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c095204u) != 0x0009u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c095206u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c095210: {
    pc=0x0c095210u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095210u) != 0xdc52u) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09535c)!=0x0c1de160u)) goto yield;
    r12 = READ_L_PC(0x0c09535c);
    cycles -= 1;
    goto blk_0c095212;
}
blk_0c095212: {
    pc=0x0c095212u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095212u) != 0x60c2u) goto yield;
    if (!((uint32_t)(r12)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r12);
    cycles -= 1;
    goto blk_0c095214;
}
blk_0c095214: {
    pc=0x0c095214u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095214u) != 0xd154u) goto yield;
    if (!((uint32_t)(0x0c095368)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095368)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095368)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c095368);
    cycles -= 1;
    goto blk_0c095216;
}
blk_0c095216: {
    pc=0x0c095216u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095216u) != 0xafefu) goto yield;
    if (mmpork_hot_ext_op(0x0c095218u) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 3;
    goto blk_0c0951f8;
}
blk_0c095254: {
    pc=0x0c095254u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095254u) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c095256;
}
blk_0c095256: {
    pc=0x0c095256u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095256u) != 0x7277u) goto yield;
    r2 += 119;
    cycles -= 1;
    goto blk_0c095258;
}
blk_0c095258: {
    pc=0x0c095258u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095258u) != 0x6320u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 1;
    goto blk_0c09525a;
}
blk_0c09525a: {
    pc=0x0c09525au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09525au) != 0x6573u) goto yield;
    r5 = r7;
    cycles -= 1;
    goto blk_0c09525c;
}
blk_0c09525c: {
    pc=0x0c09525cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09525cu) != 0x7304u) goto yield;
    r3 += 4;
    cycles -= 1;
    goto blk_0c09525e;
}
blk_0c09525e: {
    pc=0x0c09525eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09525eu) != 0x2230u) goto yield;
    WRITE_B(r2, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c095260;
}
blk_0c095260: {
    pc=0x0c095260u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095260u) != 0x6060u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r6);
    cycles -= 1;
    goto blk_0c095262;
}
blk_0c095262: {
    pc=0x0c095262u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095262u) != 0x663cu) goto yield;
    r6 = (uint8_t)r3;
    cycles -= 1;
    goto blk_0c095264;
}
blk_0c095264: {
    pc=0x0c095264u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095264u) != 0x6a0cu) goto yield;
    r10 = (uint8_t)r0;
    cycles -= 1;
    goto blk_0c095266;
}
blk_0c095266: {
    pc=0x0c095266u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095266u) != 0x36a2u) goto yield;
    t = ((uint32_t)r6 >= (uint32_t)r10);
    cycles -= 1;
    goto blk_0c095268;
}
blk_0c095268: {
    pc=0x0c095268u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095268u) != 0x8fbcu) goto yield;
    if (mmpork_hot_ext_op(0x0c09526au) != 0x7574u) goto yield;
    const int taken = (!t) != 0;
    r5 += 116;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0951e4u; goto done; }
    goto blk_0c09526c;
}
blk_0c09526c: {
    pc=0x0c09526cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09526cu) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c09526e;
}
blk_0c09526e: {
    pc=0x0c09526eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09526eu) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c095270;
}
blk_0c095270: {
    pc=0x0c095270u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095270u) != 0x2710u) goto yield;
    WRITE_B(r7, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c095272;
}
blk_0c095272: {
    pc=0x0c095272u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095272u) != 0x0b47u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c095274;
}
blk_0c095274: {
    pc=0x0c095274u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095274u) != 0x77c0u) goto yield;
    r7 += -64;
    cycles -= 1;
    goto blk_0c095276;
}
blk_0c095276: {
    pc=0x0c095276u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095276u) != 0x6a73u) goto yield;
    r10 = r7;
    cycles -= 1;
    goto blk_0c095278;
}
blk_0c095278: {
    pc=0x0c095278u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095278u) != 0x7a6cu) goto yield;
    r10 += 108;
    cycles -= 1;
    goto blk_0c09527a;
}
blk_0c09527a: {
    pc=0x0c09527au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09527au) != 0x60a2u) goto yield;
    if (!((uint32_t)(r10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r10);
    cycles -= 1;
    goto blk_0c09527c;
}
blk_0c09527c: {
    pc=0x0c09527cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09527cu) != 0x0b1au) goto yield;
    r11 = macl;
    cycles -= 1;
    goto blk_0c09527e;
}
blk_0c09527e: {
    pc=0x0c09527eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09527eu) != 0xd233u) goto yield;
    if (!((uint32_t)(0x0c09534c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09534c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09534c)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c09534c);
    cycles -= 1;
    goto blk_0c095280;
}
blk_0c095280: {
    pc=0x0c095280u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095280u) != 0x7776u) goto yield;
    r7 += 118;
    cycles -= 1;
    goto blk_0c095282;
}
blk_0c095282: {
    pc=0x0c095282u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095282u) != 0x0214u) goto yield;
    WRITE_B(r0 + r2, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c095284;
}
blk_0c095284: {
    pc=0x0c095284u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095284u) != 0x3b8cu) goto yield;
    r11 += r8;
    cycles -= 1;
    goto blk_0c095286;
}
blk_0c095286: {
    pc=0x0c095286u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095286u) != 0x6c70u) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c095288;
}
blk_0c095288: {
    pc=0x0c095288u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095288u) != 0x7b5eu) goto yield;
    r11 += 94;
    cycles -= 1;
    goto blk_0c09528a;
}
blk_0c09528a: {
    pc=0x0c09528au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09528au) != 0x69b1u) goto yield;
    r9 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c09528c;
}
blk_0c09528c: {
    pc=0x0c09528cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09528cu) != 0x64ccu) goto yield;
    r4 = (uint8_t)r12;
    cycles -= 1;
    goto blk_0c09528e;
}
blk_0c09528e: {
    pc=0x0c09528eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09528eu) != 0x6847u) goto yield;
    r8 = ~r4;
    cycles -= 1;
    goto blk_0c095290;
}
blk_0c095290: {
    pc=0x0c095290u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095290u) != 0xe610u) goto yield;
    r6 = 16;
    cycles -= 1;
    goto blk_0c095292;
}
blk_0c095292: {
    pc=0x0c095292u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095292u) != 0x2899u) goto yield;
    r8 &= r9;
    cycles -= 1;
    goto blk_0c095294;
}
blk_0c095294: {
    pc=0x0c095294u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095294u) != 0x2a62u) goto yield;
    WRITE_L(r10, r6);
    cycles -= 1;
    goto blk_0c095296;
}
blk_0c095296: {
    pc=0x0c095296u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095296u) != 0x2b81u) goto yield;
    WRITE_W(r11, (uint16_t)r8);
    cycles -= 1;
    goto blk_0c095298;
}
blk_0c095298: {
    pc=0x0c095298u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095298u) != 0x6c51u) goto yield;
    r12 = (int32_t)(int16_t)READ_W(r5);
    cycles -= 1;
    goto blk_0c09529a;
}
blk_0c09529a: {
    pc=0x0c09529au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09529au) != 0x7c01u) goto yield;
    r12 += 1;
    cycles -= 1;
    goto blk_0c09529c;
}
blk_0c09529c: {
    pc=0x0c09529cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09529cu) != 0x25c1u) goto yield;
    WRITE_W(r5, (uint16_t)r12);
    cycles -= 1;
    pc=0x0c09529eu; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0952f4(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0952f4u: goto blk_0c0952f4;
    case 0x0c0952f6u: goto blk_0c0952f6;
    case 0x0c0952f8u: goto blk_0c0952f8;
    case 0x0c0952fau: goto blk_0c0952fa;
    case 0x0c0952fcu: goto blk_0c0952fc;
    case 0x0c095854u: goto blk_0c095854;
    case 0x0c095876u: goto blk_0c095876;
    case 0x0c095878u: goto blk_0c095878;
    case 0x0c09587au: goto blk_0c09587a;
    case 0x0c09587cu: goto blk_0c09587c;
    case 0x0c09587eu: goto blk_0c09587e;
    case 0x0c095880u: goto blk_0c095880;
    case 0x0c095882u: goto blk_0c095882;
    case 0x0c095884u: goto blk_0c095884;
    case 0x0c095886u: goto blk_0c095886;
    case 0x0c09588au: goto blk_0c09588a;
    case 0x0c09588cu: goto blk_0c09588c;
    case 0x0c09588eu: goto blk_0c09588e;
    case 0x0c095890u: goto blk_0c095890;
    case 0x0c095892u: goto blk_0c095892;
    case 0x0c095894u: goto blk_0c095894;
    case 0x0c0958a8u: goto blk_0c0958a8;
    case 0x0c0958aau: goto blk_0c0958aa;
    case 0x0c0958acu: goto blk_0c0958ac;
    case 0x0c0958aeu: goto blk_0c0958ae;
    case 0x0c0958b0u: goto blk_0c0958b0;
    case 0x0c0958b2u: goto blk_0c0958b2;
    case 0x0c0958b4u: goto blk_0c0958b4;
    case 0x0c0958b6u: goto blk_0c0958b6;
    case 0x0c0958b8u: goto blk_0c0958b8;
    case 0x0c0958bau: goto blk_0c0958ba;
    case 0x0c0958bcu: goto blk_0c0958bc;
    case 0x0c0958dau: goto blk_0c0958da;
    case 0x0c0958dcu: goto blk_0c0958dc;
    case 0x0c0958deu: goto blk_0c0958de;
    case 0x0c0958e0u: goto blk_0c0958e0;
    case 0x0c0958e2u: goto blk_0c0958e2;
    case 0x0c0958e6u: goto blk_0c0958e6;
    case 0x0c0958e8u: goto blk_0c0958e8;
    case 0x0c095904u: goto blk_0c095904;
    case 0x0c095906u: goto blk_0c095906;
    case 0x0c095908u: goto blk_0c095908;
    case 0x0c09590au: goto blk_0c09590a;
    case 0x0c09590cu: goto blk_0c09590c;
    case 0x0c09590eu: goto blk_0c09590e;
    case 0x0c095910u: goto blk_0c095910;
    case 0x0c095912u: goto blk_0c095912;
    case 0x0c095914u: goto blk_0c095914;
    case 0x0c095916u: goto blk_0c095916;
    case 0x0c095918u: goto blk_0c095918;
    case 0x0c09591au: goto blk_0c09591a;
    case 0x0c095960u: goto blk_0c095960;
    case 0x0c095962u: goto blk_0c095962;
    case 0x0c095964u: goto blk_0c095964;
    case 0x0c095966u: goto blk_0c095966;
    case 0x0c095968u: goto blk_0c095968;
    case 0x0c09596au: goto blk_0c09596a;
    case 0x0c09596cu: goto blk_0c09596c;
    case 0x0c09596eu: goto blk_0c09596e;
    case 0x0c095970u: goto blk_0c095970;
    case 0x0c095972u: goto blk_0c095972;
    case 0x0c095974u: goto blk_0c095974;
    case 0x0c095980u: goto blk_0c095980;
    case 0x0c095982u: goto blk_0c095982;
    case 0x0c095984u: goto blk_0c095984;
    case 0x0c095986u: goto blk_0c095986;
    case 0x0c095988u: goto blk_0c095988;
    case 0x0c09598au: goto blk_0c09598a;
    case 0x0c09598cu: goto blk_0c09598c;
    case 0x0c09598eu: goto blk_0c09598e;
    case 0x0c095990u: goto blk_0c095990;
    case 0x0c095992u: goto blk_0c095992;
    case 0x0c095996u: goto blk_0c095996;
    case 0x0c0959a0u: goto blk_0c0959a0;
    case 0x0c0959a2u: goto blk_0c0959a2;
    case 0x0c0959a4u: goto blk_0c0959a4;
    case 0x0c0959a6u: goto blk_0c0959a6;
    case 0x0c0959a8u: goto blk_0c0959a8;
    case 0x0c0959aau: goto blk_0c0959aa;
    case 0x0c0959acu: goto blk_0c0959ac;
    case 0x0c0959aeu: goto blk_0c0959ae;
    case 0x0c0959b0u: goto blk_0c0959b0;
    case 0x0c0959b2u: goto blk_0c0959b2;
    case 0x0c0959b4u: goto blk_0c0959b4;
    case 0x0c0959b6u: goto blk_0c0959b6;
    case 0x0c0959b8u: goto blk_0c0959b8;
    case 0x0c0959bau: goto blk_0c0959ba;
    case 0x0c0959bcu: goto blk_0c0959bc;
    case 0x0c0959c0u: goto blk_0c0959c0;
    case 0x0c0959c2u: goto blk_0c0959c2;
    case 0x0c0959c4u: goto blk_0c0959c4;
    case 0x0c0959c6u: goto blk_0c0959c6;
    case 0x0c0959c8u: goto blk_0c0959c8;
    case 0x0c0959cau: goto blk_0c0959ca;
    case 0x0c0959ccu: goto blk_0c0959cc;
    case 0x0c0959ceu: goto blk_0c0959ce;
    case 0x0c0959d0u: goto blk_0c0959d0;
    case 0x0c0959d2u: goto blk_0c0959d2;
    case 0x0c0959d4u: goto blk_0c0959d4;
    case 0x0c0959d6u: goto blk_0c0959d6;
    case 0x0c0959d8u: goto blk_0c0959d8;
    case 0x0c0959e0u: goto blk_0c0959e0;
    case 0x0c0959e2u: goto blk_0c0959e2;
    case 0x0c0959e4u: goto blk_0c0959e4;
    case 0x0c0959e6u: goto blk_0c0959e6;
    case 0x0c0959e8u: goto blk_0c0959e8;
    case 0x0c0959eau: goto blk_0c0959ea;
    case 0x0c0959ecu: goto blk_0c0959ec;
    case 0x0c0959eeu: goto blk_0c0959ee;
    case 0x0c0959f0u: goto blk_0c0959f0;
    case 0x0c095a00u: goto blk_0c095a00;
    case 0x0c095a02u: goto blk_0c095a02;
    case 0x0c095a84u: goto blk_0c095a84;
    case 0x0c095aa0u: goto blk_0c095aa0;
    case 0x0c095aa2u: goto blk_0c095aa2;
    case 0x0c095aa4u: goto blk_0c095aa4;
    case 0x0c095aa6u: goto blk_0c095aa6;
    case 0x0c095aa8u: goto blk_0c095aa8;
    case 0x0c095aaau: goto blk_0c095aaa;
    case 0x0c095aaeu: goto blk_0c095aae;
    case 0x0c095ab0u: goto blk_0c095ab0;
    case 0x0c095ab2u: goto blk_0c095ab2;
    case 0x0c095ab4u: goto blk_0c095ab4;
    case 0x0c095ab6u: goto blk_0c095ab6;
    case 0x0c095ab8u: goto blk_0c095ab8;
    case 0x0c095abau: goto blk_0c095aba;
    case 0x0c095abcu: goto blk_0c095abc;
    case 0x0c095abeu: goto blk_0c095abe;
    default: goto done;
    }
blk_0c0952f4: {
    pc=0x0c0952f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0952f4u) != 0x1299u) goto yield;
    WRITE_L(r2 + 0x24, r9);
    cycles -= 1;
    goto blk_0c0952f6;
}
blk_0c0952f6: {
    pc=0x0c0952f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0952f6u) != 0x9721u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c09533c);
    cycles -= 1;
    goto blk_0c0952f8;
}
blk_0c0952f8: {
    pc=0x0c0952f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0952f8u) != 0x724cu) goto yield;
    r2 += 76;
    cycles -= 1;
    goto blk_0c0952fa;
}
blk_0c0952fa: {
    pc=0x0c0952fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0952fau) != 0x2272u) goto yield;
    WRITE_L(r2, r7);
    cycles -= 1;
    goto blk_0c0952fc;
}
blk_0c0952fc: {
    pc=0x0c0952fcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0952fcu) != 0xafccu) goto yield;
    if (mmpork_hot_ext_op(0x0c0952feu) != 0x2276u) goto yield;
    r2 -= 4; WRITE_L(r2, r7);
    cycles -= 3;
    pc=0x0c095298u; goto done;
}
blk_0c095854: {
    pc=0x0c095854u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095854u) != 0x452bu) goto yield;
    if (mmpork_hot_ext_op(0x0c095856u) != 0x68f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = r5;
    r8 = READ_L(r15); r15 += 4;
    cycles -= 2;
    pc = target; goto done;
}
blk_0c095876: {
    pc=0x0c095876u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095876u) != 0x6072u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r7);
    cycles -= 1;
    goto blk_0c095878;
}
blk_0c095878: {
    pc=0x0c095878u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095878u) != 0x70f0u) goto yield;
    r0 += -16;
    cycles -= 1;
    goto blk_0c09587a;
}
blk_0c09587a: {
    pc=0x0c09587au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09587au) != 0x2702u) goto yield;
    WRITE_L(r7, r0);
    cycles -= 1;
    goto blk_0c09587c;
}
blk_0c09587c: {
    pc=0x0c09587cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09587cu) != 0x77fcu) goto yield;
    r7 += -4;
    cycles -= 1;
    goto blk_0c09587e;
}
blk_0c09587e: {
    pc=0x0c09587eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09587eu) != 0x6b72u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r7);
    cycles -= 1;
    goto blk_0c095880;
}
blk_0c095880: {
    pc=0x0c095880u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095880u) != 0x9457u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c095932);
    cycles -= 1;
    goto blk_0c095882;
}
blk_0c095882: {
    pc=0x0c095882u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095882u) != 0x7b08u) goto yield;
    r11 += 8;
    cycles -= 1;
    goto blk_0c095884;
}
blk_0c095884: {
    pc=0x0c095884u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095884u) != 0x3b47u) goto yield;
    t = ((int32_t)r11 > (int32_t)r4);
    cycles -= 1;
    goto blk_0c095886;
}
blk_0c095886: {
    pc=0x0c095886u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095886u) != 0x8fddu) goto yield;
    if (mmpork_hot_ext_op(0x0c095888u) != 0x27b2u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r7, r11);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095844u; goto done; }
    goto blk_0c09588a;
}
blk_0c09588a: {
    pc=0x0c09588au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09588au) != 0x7940u) goto yield;
    r9 += 64;
    cycles -= 1;
    goto blk_0c09588c;
}
blk_0c09588c: {
    pc=0x0c09588cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09588cu) != 0x2950u) goto yield;
    WRITE_B(r9, (uint8_t)r5);
    cycles -= 1;
    goto blk_0c09588e;
}
blk_0c09588e: {
    pc=0x0c09588eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09588eu) != 0x6933u) goto yield;
    r9 = r3;
    cycles -= 1;
    goto blk_0c095890;
}
blk_0c095890: {
    pc=0x0c095890u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095890u) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c095892;
}
blk_0c095892: {
    pc=0x0c095892u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095892u) != 0x2a90u) goto yield;
    WRITE_B(r10, (uint8_t)r9);
    cycles -= 1;
    goto blk_0c095894;
}
blk_0c095894: {
    pc=0x0c095894u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095894u) != 0xafd6u) goto yield;
    if (mmpork_hot_ext_op(0x0c095896u) != 0x2650u) goto yield;
    WRITE_B(r6, (uint8_t)r5);
    cycles -= 3;
    pc=0x0c095844u; goto done;
}
blk_0c0958a8: {
    pc=0x0c0958a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958a8u) != 0x2922u) goto yield;
    WRITE_L(r9, r2);
    cycles -= 1;
    goto blk_0c0958aa;
}
blk_0c0958aa: {
    pc=0x0c0958aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958aau) != 0x79f4u) goto yield;
    r9 += -12;
    cycles -= 1;
    goto blk_0c0958ac;
}
blk_0c0958ac: {
    pc=0x0c0958acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958acu) != 0x2900u) goto yield;
    WRITE_B(r9, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0958ae;
}
blk_0c0958ae: {
    pc=0x0c0958aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958aeu) != 0x79c0u) goto yield;
    r9 += -64;
    cycles -= 1;
    goto blk_0c0958b0;
}
blk_0c0958b0: {
    pc=0x0c0958b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958b0u) != 0x6a92u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r9);
    cycles -= 1;
    goto blk_0c0958b2;
}
blk_0c0958b2: {
    pc=0x0c0958b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958b2u) != 0xd123u) goto yield;
    if (!((uint32_t)(0x0c095940)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095940)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095940)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c095940);
    cycles -= 1;
    goto blk_0c0958b4;
}
blk_0c0958b4: {
    pc=0x0c0958b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958b4u) != 0x2a1bu) goto yield;
    r10 |= r1;
    cycles -= 1;
    goto blk_0c0958b6;
}
blk_0c0958b6: {
    pc=0x0c0958b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958b6u) != 0x29a2u) goto yield;
    WRITE_L(r9, r10);
    cycles -= 1;
    goto blk_0c0958b8;
}
blk_0c0958b8: {
    pc=0x0c0958b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958b8u) != 0x6973u) goto yield;
    r9 = r7;
    cycles -= 1;
    goto blk_0c0958ba;
}
blk_0c0958ba: {
    pc=0x0c0958bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958bau) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c0958bc;
}
blk_0c0958bc: {
    pc=0x0c0958bcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0958bcu) != 0xafc2u) goto yield;
    if (mmpork_hot_ext_op(0x0c0958beu) != 0x2690u) goto yield;
    WRITE_B(r6, (uint8_t)r9);
    cycles -= 3;
    pc=0x0c095844u; goto done;
}
blk_0c0958da: {
    pc=0x0c0958dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958dau) != 0x7148u) goto yield;
    r1 += 72;
    cycles -= 1;
    goto blk_0c0958dc;
}
blk_0c0958dc: {
    pc=0x0c0958dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958dcu) != 0x6412u) goto yield;
    if (!((uint32_t)(r1)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r1)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r1)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r1);
    cycles -= 1;
    goto blk_0c0958de;
}
blk_0c0958de: {
    pc=0x0c0958deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958deu) != 0x74f8u) goto yield;
    r4 += -8;
    cycles -= 1;
    goto blk_0c0958e0;
}
blk_0c0958e0: {
    pc=0x0c0958e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958e0u) != 0x2448u) goto yield;
    t = (r4 & r4) == 0;
    cycles -= 1;
    goto blk_0c0958e2;
}
blk_0c0958e2: {
    pc=0x0c0958e2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0958e2u) != 0x8fafu) goto yield;
    if (mmpork_hot_ext_op(0x0c0958e4u) != 0x2142u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r1, r4);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095844u; goto done; }
    goto blk_0c0958e6;
}
blk_0c0958e6: {
    pc=0x0c0958e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0958e6u) != 0xdb17u) goto yield;
    if (!((uint32_t)(0x0c095944)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095944)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095944)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c095944);
    cycles -= 1;
    goto blk_0c0958e8;
}
blk_0c0958e8: {
    pc=0x0c0958e8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0958e8u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0958eau) != 0x5491u) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9 + 0x4)!=0x0c1de160u)) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0958ecu;
    r4 = READ_L(r9 + 0x4);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c095904: {
    pc=0x0c095904u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095904u) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c095906;
}
blk_0c095906: {
    pc=0x0c095906u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095906u) != 0x9616u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c095936);
    cycles -= 1;
    goto blk_0c095908;
}
blk_0c095908: {
    pc=0x0c095908u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095908u) != 0x790cu) goto yield;
    r9 += 12;
    cycles -= 1;
    goto blk_0c09590a;
}
blk_0c09590a: {
    pc=0x0c09590au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09590au) != 0x2962u) goto yield;
    WRITE_L(r9, r6);
    cycles -= 1;
    goto blk_0c09590c;
}
blk_0c09590c: {
    pc=0x0c09590cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09590cu) != 0x2966u) goto yield;
    r9 -= 4; WRITE_L(r9, r6);
    cycles -= 1;
    goto blk_0c09590e;
}
blk_0c09590e: {
    pc=0x0c09590eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09590eu) != 0x6593u) goto yield;
    r5 = r9;
    cycles -= 1;
    goto blk_0c095910;
}
blk_0c095910: {
    pc=0x0c095910u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095910u) != 0x7516u) goto yield;
    r5 += 22;
    cycles -= 1;
    goto blk_0c095912;
}
blk_0c095912: {
    pc=0x0c095912u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095912u) != 0x6051u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r5);
    cycles -= 1;
    goto blk_0c095914;
}
blk_0c095914: {
    pc=0x0c095914u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095914u) != 0xcb80u) goto yield;
    r0 |= 0x80;
    cycles -= 3;
    goto blk_0c095916;
}
blk_0c095916: {
    pc=0x0c095916u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095916u) != 0x2501u) goto yield;
    WRITE_W(r5, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c095918;
}
blk_0c095918: {
    pc=0x0c095918u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095918u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c09591a;
}
blk_0c09591a: {
    pc=0x0c09591au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09591au) != 0x2310u) goto yield;
    WRITE_B(r3, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c09591cu; goto done;
}
blk_0c095960: {
    pc=0x0c095960u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095960u) != 0xea78u) goto yield;
    r10 = 120;
    cycles -= 1;
    goto blk_0c095962;
}
blk_0c095962: {
    pc=0x0c095962u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095962u) != 0x08a7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r10 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095964;
}
blk_0c095964: {
    pc=0x0c095964u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095964u) != 0xd6ceu) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c095966;
}
blk_0c095966: {
    pc=0x0c095966u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095966u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c095968;
}
blk_0c095968: {
    pc=0x0c095968u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095968u) != 0x326cu) goto yield;
    r2 += r6;
    cycles -= 1;
    goto blk_0c09596a;
}
blk_0c09596a: {
    pc=0x0c09596au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09596au) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c09596c;
}
blk_0c09596c: {
    pc=0x0c09596cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09596cu) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c09596e;
}
blk_0c09596e: {
    pc=0x0c09596eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09596eu) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c095970;
}
blk_0c095970: {
    pc=0x0c095970u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095970u) != 0xcb01u) goto yield;
    r0 |= 0x01;
    cycles -= 3;
    goto blk_0c095972;
}
blk_0c095972: {
    pc=0x0c095972u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095972u) != 0x2101u) goto yield;
    WRITE_W(r1, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c095974;
}
blk_0c095974: {
    pc=0x0c095974u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095974u) != 0x7275u) goto yield;
    r2 += 117;
    cycles -= 1;
    pc=0x0c095976u; goto done;
}
blk_0c095980: {
    pc=0x0c095980u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095980u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c095982;
}
blk_0c095982: {
    pc=0x0c095982u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095982u) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095984;
}
blk_0c095984: {
    pc=0x0c095984u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095984u) != 0xd4c6u) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c095986;
}
blk_0c095986: {
    pc=0x0c095986u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095986u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c095988;
}
blk_0c095988: {
    pc=0x0c095988u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095988u) != 0x324cu) goto yield;
    r2 += r4;
    cycles -= 1;
    goto blk_0c09598a;
}
blk_0c09598a: {
    pc=0x0c09598au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09598au) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c09598c;
}
blk_0c09598c: {
    pc=0x0c09598cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09598cu) != 0x6021u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c09598e;
}
blk_0c09598e: {
    pc=0x0c09598eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09598eu) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c095990;
}
blk_0c095990: {
    pc=0x0c095990u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095990u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c095992;
}
blk_0c095992: {
    pc=0x0c095992u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095992u) != 0x8ff3u) goto yield;
    if (mmpork_hot_ext_op(0x0c095994u) != 0x72a2u) goto yield;
    const int taken = (!t) != 0;
    r2 += -94;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c09597cu; goto done; }
    goto blk_0c095996;
}
blk_0c095996: {
    pc=0x0c095996u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095996u) != 0xafeeu) goto yield;
    if (mmpork_hot_ext_op(0x0c095998u) != 0x7275u) goto yield;
    r2 += 117;
    cycles -= 3;
    pc=0x0c095976u; goto done;
}
blk_0c0959a0: {
    pc=0x0c0959a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959a0u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c0959a2;
}
blk_0c0959a2: {
    pc=0x0c0959a2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0959a2u) != 0x0837u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0959a4;
}
blk_0c0959a4: {
    pc=0x0c0959a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959a4u) != 0xd9beu) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c0959a6;
}
blk_0c0959a6: {
    pc=0x0c0959a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959a6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0959a8;
}
blk_0c0959a8: {
    pc=0x0c0959a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959a8u) != 0x339cu) goto yield;
    r3 += r9;
    cycles -= 1;
    goto blk_0c0959aa;
}
blk_0c0959aa: {
    pc=0x0c0959aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959aau) != 0x6b33u) goto yield;
    r11 = r3;
    cycles -= 1;
    goto blk_0c0959ac;
}
blk_0c0959ac: {
    pc=0x0c0959acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959acu) != 0x7376u) goto yield;
    r3 += 118;
    cycles -= 1;
    goto blk_0c0959ae;
}
blk_0c0959ae: {
    pc=0x0c0959aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959aeu) != 0x7b5eu) goto yield;
    r11 += 94;
    cycles -= 1;
    goto blk_0c0959b0;
}
blk_0c0959b0: {
    pc=0x0c0959b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959b0u) != 0x6030u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0959b2;
}
blk_0c0959b2: {
    pc=0x0c0959b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959b2u) != 0x67b1u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c0959b4;
}
blk_0c0959b4: {
    pc=0x0c0959b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959b4u) != 0x610cu) goto yield;
    r1 = (uint8_t)r0;
    cycles -= 1;
    goto blk_0c0959b6;
}
blk_0c0959b6: {
    pc=0x0c0959b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959b6u) != 0x271bu) goto yield;
    r7 |= r1;
    cycles -= 1;
    goto blk_0c0959b8;
}
blk_0c0959b8: {
    pc=0x0c0959b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959b8u) != 0x73ffu) goto yield;
    r3 += -1;
    cycles -= 1;
    goto blk_0c0959ba;
}
blk_0c0959ba: {
    pc=0x0c0959bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959bau) != 0x2b71u) goto yield;
    WRITE_W(r11, (uint16_t)r7);
    cycles -= 1;
    goto blk_0c0959bc;
}
blk_0c0959bc: {
    pc=0x0c0959bcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0959bcu) != 0xafacu) goto yield;
    if (mmpork_hot_ext_op(0x0c0959beu) != 0x6130u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 3;
    goto blk_0c095918;
}
blk_0c0959c0: {
    pc=0x0c0959c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959c0u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c0959c2;
}
blk_0c0959c2: {
    pc=0x0c0959c2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0959c2u) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0959c4;
}
blk_0c0959c4: {
    pc=0x0c0959c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959c4u) != 0xd4b6u) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c0959c6;
}
blk_0c0959c6: {
    pc=0x0c0959c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959c6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0959c8;
}
blk_0c0959c8: {
    pc=0x0c0959c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959c8u) != 0x334cu) goto yield;
    r3 += r4;
    cycles -= 1;
    goto blk_0c0959ca;
}
blk_0c0959ca: {
    pc=0x0c0959cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959cau) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c0959cc;
}
blk_0c0959cc: {
    pc=0x0c0959ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959ccu) != 0x6631u) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c0959ce;
}
blk_0c0959ce: {
    pc=0x0c0959ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959ceu) != 0x7318u) goto yield;
    r3 += 24;
    cycles -= 1;
    goto blk_0c0959d0;
}
blk_0c0959d0: {
    pc=0x0c0959d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959d0u) != 0x6a30u) goto yield;
    r10 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0959d2;
}
blk_0c0959d2: {
    pc=0x0c0959d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959d2u) != 0x738au) goto yield;
    r3 += -118;
    cycles -= 1;
    goto blk_0c0959d4;
}
blk_0c0959d4: {
    pc=0x0c0959d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959d4u) != 0x65acu) goto yield;
    r5 = (uint8_t)r10;
    cycles -= 1;
    goto blk_0c0959d6;
}
blk_0c0959d6: {
    pc=0x0c0959d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959d6u) != 0x2658u) goto yield;
    t = (r6 & r5) == 0;
    cycles -= 1;
    goto blk_0c0959d8;
}
blk_0c0959d8: {
    pc=0x0c0959d8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0959d8u) != 0x8dccu) goto yield;
    if (mmpork_hot_ext_op(0x0c0959dau) != 0x6233u) goto yield;
    const int taken = (t) != 0;
    r2 = r3;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095974; }
    pc=0x0c0959dcu; goto done;
}
blk_0c0959e0: {
    pc=0x0c0959e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959e0u) != 0xe778u) goto yield;
    r7 = 120;
    cycles -= 1;
    goto blk_0c0959e2;
}
blk_0c0959e2: {
    pc=0x0c0959e2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0959e2u) != 0x0877u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0959e4;
}
blk_0c0959e4: {
    pc=0x0c0959e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959e4u) != 0xdbaeu) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c0959e6;
}
blk_0c0959e6: {
    pc=0x0c0959e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959e6u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c0959e8;
}
blk_0c0959e8: {
    pc=0x0c0959e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959e8u) != 0x32bcu) goto yield;
    r2 += r11;
    cycles -= 1;
    goto blk_0c0959ea;
}
blk_0c0959ea: {
    pc=0x0c0959eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959eau) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c0959ec;
}
blk_0c0959ec: {
    pc=0x0c0959ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959ecu) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c0959ee;
}
blk_0c0959ee: {
    pc=0x0c0959eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0959eeu) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c0959f0;
}
blk_0c0959f0: {
    pc=0x0c0959f0u;
    if (cycles < 5) goto yield;
    if (mmpork_hot_ext_op(0x0c0959f0u) != 0xafbfu) goto yield;
    if (mmpork_hot_ext_op(0x0c0959f2u) != 0xcb02u) goto yield;
    r0 |= 0x02;
    cycles -= 5;
    goto blk_0c095972;
}
blk_0c095a00: {
    pc=0x0c095a00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095a00u) != 0xe978u) goto yield;
    r9 = 120;
    cycles -= 1;
    goto blk_0c095a02;
}
blk_0c095a02: {
    pc=0x0c095a02u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095a02u) != 0x0897u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r9 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    pc=0x0c095a04u; goto done;
}
blk_0c095a84: {
    pc=0x0c095a84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095a84u) != 0x7aa8u) goto yield;
    r10 += -88;
    cycles -= 1;
    pc=0x0c095a86u; goto done;
}
blk_0c095aa0: {
    pc=0x0c095aa0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aa0u) != 0x6373u) goto yield;
    r3 = r7;
    cycles -= 1;
    goto blk_0c095aa2;
}
blk_0c095aa2: {
    pc=0x0c095aa2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aa2u) != 0x7375u) goto yield;
    r3 += 117;
    cycles -= 1;
    goto blk_0c095aa4;
}
blk_0c095aa4: {
    pc=0x0c095aa4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aa4u) != 0x6230u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c095aa6;
}
blk_0c095aa6: {
    pc=0x0c095aa6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aa6u) != 0x612eu) goto yield;
    r1 = (int32_t)(int8_t)r2;
    cycles -= 1;
    goto blk_0c095aa8;
}
blk_0c095aa8: {
    pc=0x0c095aa8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aa8u) != 0x2118u) goto yield;
    t = (r1 & r1) == 0;
    cycles -= 1;
    goto blk_0c095aaa;
}
blk_0c095aaa: {
    pc=0x0c095aaau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095aaau) != 0x8d19u) goto yield;
    if (mmpork_hot_ext_op(0x0c095aacu) != 0x7a5eu) goto yield;
    const int taken = (t) != 0;
    r10 += 94;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095ae0u; goto done; }
    goto blk_0c095aae;
}
blk_0c095aae: {
    pc=0x0c095aaeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aaeu) != 0x6013u) goto yield;
    r0 = r1;
    cycles -= 1;
    goto blk_0c095ab0;
}
blk_0c095ab0: {
    pc=0x0c095ab0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ab0u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c095ab2;
}
blk_0c095ab2: {
    pc=0x0c095ab2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ab2u) != 0x8bebu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c095a8cu; goto done; }
    goto blk_0c095ab4;
}
blk_0c095ab4: {
    pc=0x0c095ab4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ab4u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c095ab6;
}
blk_0c095ab6: {
    pc=0x0c095ab6u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095ab6u) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095ab8;
}
blk_0c095ab8: {
    pc=0x0c095ab8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ab8u) != 0xd079u) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095ca0)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c095ca0);
    cycles -= 1;
    goto blk_0c095aba;
}
blk_0c095aba: {
    pc=0x0c095abau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095abau) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c095abc;
}
blk_0c095abc: {
    pc=0x0c095abcu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095abcu) != 0x0927u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c095abe;
}
blk_0c095abe: {
    pc=0x0c095abeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095abeu) != 0x330cu) goto yield;
    r3 += r0;
    cycles -= 1;
    pc=0x0c095ac0u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c095ac0(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c095ac0u: goto blk_0c095ac0;
    case 0x0c095ac2u: goto blk_0c095ac2;
    case 0x0c095ac4u: goto blk_0c095ac4;
    case 0x0c095ac6u: goto blk_0c095ac6;
    case 0x0c095ac8u: goto blk_0c095ac8;
    case 0x0c095acau: goto blk_0c095aca;
    case 0x0c095accu: goto blk_0c095acc;
    case 0x0c095aceu: goto blk_0c095ace;
    case 0x0c095ad0u: goto blk_0c095ad0;
    case 0x0c095ad2u: goto blk_0c095ad2;
    case 0x0c095ae0u: goto blk_0c095ae0;
    case 0x0c095ae2u: goto blk_0c095ae2;
    case 0x0c095ae4u: goto blk_0c095ae4;
    case 0x0c095ae6u: goto blk_0c095ae6;
    case 0x0c095ae8u: goto blk_0c095ae8;
    case 0x0c095aeau: goto blk_0c095aea;
    case 0x0c095aecu: goto blk_0c095aec;
    case 0x0c095aeeu: goto blk_0c095aee;
    case 0x0c095af0u: goto blk_0c095af0;
    case 0x0c095af2u: goto blk_0c095af2;
    case 0x0c095b06u: goto blk_0c095b06;
    case 0x0c095b08u: goto blk_0c095b08;
    case 0x0c095b0au: goto blk_0c095b0a;
    case 0x0c095b0eu: goto blk_0c095b0e;
    case 0x0c095b10u: goto blk_0c095b10;
    case 0x0c095b12u: goto blk_0c095b12;
    case 0x0c095b14u: goto blk_0c095b14;
    case 0x0c095b16u: goto blk_0c095b16;
    case 0x0c095b18u: goto blk_0c095b18;
    case 0x0c095b1au: goto blk_0c095b1a;
    case 0x0c095b1cu: goto blk_0c095b1c;
    case 0x0c095b1eu: goto blk_0c095b1e;
    case 0x0c095b20u: goto blk_0c095b20;
    case 0x0c095b22u: goto blk_0c095b22;
    case 0x0c095b24u: goto blk_0c095b24;
    case 0x0c095b26u: goto blk_0c095b26;
    case 0x0c095b2au: goto blk_0c095b2a;
    case 0x0c095b2cu: goto blk_0c095b2c;
    case 0x0c095b2eu: goto blk_0c095b2e;
    case 0x0c095b30u: goto blk_0c095b30;
    case 0x0c095b32u: goto blk_0c095b32;
    case 0x0c095b34u: goto blk_0c095b34;
    case 0x0c095b36u: goto blk_0c095b36;
    case 0x0c095b38u: goto blk_0c095b38;
    case 0x0c095b3au: goto blk_0c095b3a;
    case 0x0c095b3cu: goto blk_0c095b3c;
    case 0x0c095b3eu: goto blk_0c095b3e;
    case 0x0c095b40u: goto blk_0c095b40;
    case 0x0c095b42u: goto blk_0c095b42;
    case 0x0c095b44u: goto blk_0c095b44;
    case 0x0c095b46u: goto blk_0c095b46;
    case 0x0c095b50u: goto blk_0c095b50;
    case 0x0c095b52u: goto blk_0c095b52;
    case 0x0c095b54u: goto blk_0c095b54;
    case 0x0c095b56u: goto blk_0c095b56;
    case 0x0c095b58u: goto blk_0c095b58;
    case 0x0c095b5au: goto blk_0c095b5a;
    case 0x0c095b5cu: goto blk_0c095b5c;
    case 0x0c095b60u: goto blk_0c095b60;
    case 0x0c095b62u: goto blk_0c095b62;
    case 0x0c095b64u: goto blk_0c095b64;
    case 0x0c095b66u: goto blk_0c095b66;
    case 0x0c095b68u: goto blk_0c095b68;
    case 0x0c095b6au: goto blk_0c095b6a;
    case 0x0c095b6cu: goto blk_0c095b6c;
    case 0x0c095b6eu: goto blk_0c095b6e;
    case 0x0c095b70u: goto blk_0c095b70;
    case 0x0c095b72u: goto blk_0c095b72;
    case 0x0c095b74u: goto blk_0c095b74;
    case 0x0c095b76u: goto blk_0c095b76;
    case 0x0c095b78u: goto blk_0c095b78;
    case 0x0c095b7au: goto blk_0c095b7a;
    case 0x0c095b7cu: goto blk_0c095b7c;
    case 0x0c095bd8u: goto blk_0c095bd8;
    case 0x0c095bdau: goto blk_0c095bda;
    case 0x0c095c1au: goto blk_0c095c1a;
    case 0x0c095c1eu: goto blk_0c095c1e;
    case 0x0c095ce8u: goto blk_0c095ce8;
    case 0x0c095ceau: goto blk_0c095cea;
    case 0x0c095d20u: goto blk_0c095d20;
    case 0x0c095d22u: goto blk_0c095d22;
    case 0x0c095d24u: goto blk_0c095d24;
    case 0x0c095d26u: goto blk_0c095d26;
    case 0x0c095d28u: goto blk_0c095d28;
    case 0x0c095d2au: goto blk_0c095d2a;
    case 0x0c095d4eu: goto blk_0c095d4e;
    case 0x0c095d50u: goto blk_0c095d50;
    case 0x0c095d52u: goto blk_0c095d52;
    case 0x0c095d54u: goto blk_0c095d54;
    case 0x0c095d56u: goto blk_0c095d56;
    case 0x0c095d60u: goto blk_0c095d60;
    case 0x0c095d62u: goto blk_0c095d62;
    case 0x0c095d64u: goto blk_0c095d64;
    case 0x0c095d66u: goto blk_0c095d66;
    case 0x0c095d68u: goto blk_0c095d68;
    case 0x0c095d6cu: goto blk_0c095d6c;
    case 0x0c095d70u: goto blk_0c095d70;
    case 0x0c095d72u: goto blk_0c095d72;
    case 0x0c095d74u: goto blk_0c095d74;
    case 0x0c095d76u: goto blk_0c095d76;
    case 0x0c095d78u: goto blk_0c095d78;
    case 0x0c095d7au: goto blk_0c095d7a;
    case 0x0c095d7cu: goto blk_0c095d7c;
    case 0x0c095d7eu: goto blk_0c095d7e;
    case 0x0c095d90u: goto blk_0c095d90;
    case 0x0c095d92u: goto blk_0c095d92;
    case 0x0c095d94u: goto blk_0c095d94;
    case 0x0c095d96u: goto blk_0c095d96;
    case 0x0c095d98u: goto blk_0c095d98;
    case 0x0c095d9au: goto blk_0c095d9a;
    case 0x0c095d9cu: goto blk_0c095d9c;
    case 0x0c095d9eu: goto blk_0c095d9e;
    case 0x0c095db0u: goto blk_0c095db0;
    case 0x0c095db2u: goto blk_0c095db2;
    case 0x0c095db4u: goto blk_0c095db4;
    case 0x0c095db6u: goto blk_0c095db6;
    case 0x0c095db8u: goto blk_0c095db8;
    case 0x0c095dbau: goto blk_0c095dba;
    case 0x0c095dbcu: goto blk_0c095dbc;
    case 0x0c095dbeu: goto blk_0c095dbe;
    case 0x0c095dc0u: goto blk_0c095dc0;
    case 0x0c095e20u: goto blk_0c095e20;
    case 0x0c095e22u: goto blk_0c095e22;
    case 0x0c095e24u: goto blk_0c095e24;
    case 0x0c095e7au: goto blk_0c095e7a;
    case 0x0c095e7cu: goto blk_0c095e7c;
    case 0x0c095e7eu: goto blk_0c095e7e;
    case 0x0c095e80u: goto blk_0c095e80;
    default: goto done;
    }
blk_0c095ac0: {
    pc=0x0c095ac0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ac0u) != 0x7348u) goto yield;
    r3 += 72;
    cycles -= 1;
    goto blk_0c095ac2;
}
blk_0c095ac2: {
    pc=0x0c095ac2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ac2u) != 0x041au) goto yield;
    r4 = macl;
    cycles -= 1;
    goto blk_0c095ac4;
}
blk_0c095ac4: {
    pc=0x0c095ac4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ac4u) != 0x340cu) goto yield;
    r4 += r0;
    cycles -= 1;
    goto blk_0c095ac6;
}
blk_0c095ac6: {
    pc=0x0c095ac6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ac6u) != 0x744cu) goto yield;
    r4 += 76;
    cycles -= 1;
    goto blk_0c095ac8;
}
blk_0c095ac8: {
    pc=0x0c095ac8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ac8u) != 0x6142u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r4);
    cycles -= 1;
    goto blk_0c095aca;
}
blk_0c095aca: {
    pc=0x0c095acau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095acau) != 0x2312u) goto yield;
    WRITE_L(r3, r1);
    cycles -= 1;
    goto blk_0c095acc;
}
blk_0c095acc: {
    pc=0x0c095accu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095accu) != 0x74fcu) goto yield;
    r4 += -4;
    cycles -= 1;
    goto blk_0c095ace;
}
blk_0c095ace: {
    pc=0x0c095aceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aceu) != 0x6142u) goto yield;
    if (!((uint32_t)(r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r4);
    cycles -= 1;
    goto blk_0c095ad0;
}
blk_0c095ad0: {
    pc=0x0c095ad0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ad0u) != 0x7304u) goto yield;
    r3 += 4;
    cycles -= 1;
    goto blk_0c095ad2;
}
blk_0c095ad2: {
    pc=0x0c095ad2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ad2u) != 0xafdbu) goto yield;
    if (mmpork_hot_ext_op(0x0c095ad4u) != 0x2312u) goto yield;
    WRITE_L(r3, r1);
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c095ae0: {
    pc=0x0c095ae0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ae0u) != 0x60a1u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c095ae2;
}
blk_0c095ae2: {
    pc=0x0c095ae2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ae2u) != 0xc980u) goto yield;
    r0 &= 0x80;
    cycles -= 1;
    goto blk_0c095ae4;
}
blk_0c095ae4: {
    pc=0x0c095ae4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ae4u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c095ae6;
}
blk_0c095ae6: {
    pc=0x0c095ae6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ae6u) != 0x89d1u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c095a8cu; goto done; }
    goto blk_0c095ae8;
}
blk_0c095ae8: {
    pc=0x0c095ae8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ae8u) != 0x6523u) goto yield;
    r5 = r2;
    cycles -= 1;
    goto blk_0c095aea;
}
blk_0c095aea: {
    pc=0x0c095aeau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aeau) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c095aec;
}
blk_0c095aec: {
    pc=0x0c095aecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aecu) != 0xe607u) goto yield;
    r6 = 7;
    cycles -= 1;
    goto blk_0c095aee;
}
blk_0c095aee: {
    pc=0x0c095aeeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095aeeu) != 0x7501u) goto yield;
    r5 += 1;
    cycles -= 1;
    goto blk_0c095af0;
}
blk_0c095af0: {
    pc=0x0c095af0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095af0u) != 0x2760u) goto yield;
    WRITE_B(r7, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c095af2;
}
blk_0c095af2: {
    pc=0x0c095af2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095af2u) != 0xafdfu) goto yield;
    if (mmpork_hot_ext_op(0x0c095af4u) != 0x2350u) goto yield;
    WRITE_B(r3, (uint8_t)r5);
    cycles -= 3;
    pc=0x0c095ab4u; goto done;
}
blk_0c095b06: {
    pc=0x0c095b06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b06u) != 0x613eu) goto yield;
    r1 = (int32_t)(int8_t)r3;
    cycles -= 1;
    goto blk_0c095b08;
}
blk_0c095b08: {
    pc=0x0c095b08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b08u) != 0x2118u) goto yield;
    t = (r1 & r1) == 0;
    cycles -= 1;
    goto blk_0c095b0a;
}
blk_0c095b0a: {
    pc=0x0c095b0au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b0au) != 0x8d21u) goto yield;
    if (mmpork_hot_ext_op(0x0c095b0cu) != 0x6013u) goto yield;
    const int taken = (t) != 0;
    r0 = r1;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095b50; }
    goto blk_0c095b0e;
}
blk_0c095b0e: {
    pc=0x0c095b0eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b0eu) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c095b10;
}
blk_0c095b10: {
    pc=0x0c095b10u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b10u) != 0x8bbcu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c095a8cu; goto done; }
    goto blk_0c095b12;
}
blk_0c095b12: {
    pc=0x0c095b12u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b12u) != 0x6073u) goto yield;
    r0 = r7;
    cycles -= 1;
    goto blk_0c095b14;
}
blk_0c095b14: {
    pc=0x0c095b14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b14u) != 0x704cu) goto yield;
    r0 += 76;
    cycles -= 1;
    goto blk_0c095b16;
}
blk_0c095b16: {
    pc=0x0c095b16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b16u) != 0x6202u) goto yield;
    if (!((uint32_t)(r0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0);
    cycles -= 1;
    goto blk_0c095b18;
}
blk_0c095b18: {
    pc=0x0c095b18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b18u) != 0x72f0u) goto yield;
    r2 += -16;
    cycles -= 1;
    goto blk_0c095b1a;
}
blk_0c095b1a: {
    pc=0x0c095b1au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b1au) != 0x2022u) goto yield;
    WRITE_L(r0, r2);
    cycles -= 1;
    goto blk_0c095b1c;
}
blk_0c095b1c: {
    pc=0x0c095b1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b1cu) != 0x70fcu) goto yield;
    r0 += -4;
    cycles -= 1;
    goto blk_0c095b1e;
}
blk_0c095b1e: {
    pc=0x0c095b1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b1eu) != 0x6902u) goto yield;
    if (!((uint32_t)(r0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r0);
    cycles -= 1;
    goto blk_0c095b20;
}
blk_0c095b20: {
    pc=0x0c095b20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b20u) != 0x93bau) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c095c98);
    cycles -= 1;
    goto blk_0c095b22;
}
blk_0c095b22: {
    pc=0x0c095b22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b22u) != 0x7908u) goto yield;
    r9 += 8;
    cycles -= 1;
    goto blk_0c095b24;
}
blk_0c095b24: {
    pc=0x0c095b24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b24u) != 0x3930u) goto yield;
    t = (r9 == r3);
    cycles -= 1;
    goto blk_0c095b26;
}
blk_0c095b26: {
    pc=0x0c095b26u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b26u) != 0x8fb1u) goto yield;
    if (mmpork_hot_ext_op(0x0c095b28u) != 0x2092u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r0, r9);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095a8cu; goto done; }
    goto blk_0c095b2a;
}
blk_0c095b2a: {
    pc=0x0c095b2au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b2au) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c095b2c;
}
blk_0c095b2c: {
    pc=0x0c095b2cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b2cu) != 0x2760u) goto yield;
    WRITE_B(r7, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c095b2e;
}
blk_0c095b2e: {
    pc=0x0c095b2eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b2eu) != 0x6ba3u) goto yield;
    r11 = r10;
    cycles -= 1;
    goto blk_0c095b30;
}
blk_0c095b30: {
    pc=0x0c095b30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b30u) != 0x7736u) goto yield;
    r7 += 54;
    cycles -= 1;
    goto blk_0c095b32;
}
blk_0c095b32: {
    pc=0x0c095b32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b32u) != 0x6970u) goto yield;
    r9 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c095b34;
}
blk_0c095b34: {
    pc=0x0c095b34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b34u) != 0x7b5eu) goto yield;
    r11 += 94;
    cycles -= 1;
    goto blk_0c095b36;
}
blk_0c095b36: {
    pc=0x0c095b36u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b36u) != 0x2860u) goto yield;
    WRITE_B(r8, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c095b38;
}
blk_0c095b38: {
    pc=0x0c095b38u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b38u) != 0x639cu) goto yield;
    r3 = (uint8_t)r9;
    cycles -= 1;
    goto blk_0c095b3a;
}
blk_0c095b3a: {
    pc=0x0c095b3au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b3au) != 0x67b1u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r11);
    cycles -= 1;
    goto blk_0c095b3c;
}
blk_0c095b3c: {
    pc=0x0c095b3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b3cu) != 0x6a37u) goto yield;
    r10 = ~r3;
    cycles -= 1;
    goto blk_0c095b3e;
}
blk_0c095b3e: {
    pc=0x0c095b3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b3eu) != 0x6853u) goto yield;
    r8 = r5;
    cycles -= 1;
    goto blk_0c095b40;
}
blk_0c095b40: {
    pc=0x0c095b40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b40u) != 0x2a79u) goto yield;
    r10 &= r7;
    cycles -= 1;
    goto blk_0c095b42;
}
blk_0c095b42: {
    pc=0x0c095b42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b42u) != 0x7801u) goto yield;
    r8 += 1;
    cycles -= 1;
    goto blk_0c095b44;
}
blk_0c095b44: {
    pc=0x0c095b44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b44u) != 0x2ba1u) goto yield;
    WRITE_W(r11, (uint16_t)r10);
    cycles -= 1;
    goto blk_0c095b46;
}
blk_0c095b46: {
    pc=0x0c095b46u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b46u) != 0xafa1u) goto yield;
    if (mmpork_hot_ext_op(0x0c095b48u) != 0x2480u) goto yield;
    WRITE_B(r4, (uint8_t)r8);
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c095b50: {
    pc=0x0c095b50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b50u) != 0x7776u) goto yield;
    r7 += 118;
    cycles -= 1;
    goto blk_0c095b52;
}
blk_0c095b52: {
    pc=0x0c095b52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b52u) != 0x6570u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c095b54;
}
blk_0c095b54: {
    pc=0x0c095b54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b54u) != 0x7a5eu) goto yield;
    r10 += 94;
    cycles -= 1;
    goto blk_0c095b56;
}
blk_0c095b56: {
    pc=0x0c095b56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b56u) != 0x60a1u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r10);
    cycles -= 1;
    goto blk_0c095b58;
}
blk_0c095b58: {
    pc=0x0c095b58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b58u) != 0x695cu) goto yield;
    r9 = (uint8_t)r5;
    cycles -= 1;
    goto blk_0c095b5a;
}
blk_0c095b5a: {
    pc=0x0c095b5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b5au) != 0x2098u) goto yield;
    t = (r0 & r9) == 0;
    cycles -= 1;
    goto blk_0c095b5c;
}
blk_0c095b5c: {
    pc=0x0c095b5cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b5cu) != 0x8d96u) goto yield;
    if (mmpork_hot_ext_op(0x0c095b5eu) != 0x778au) goto yield;
    const int taken = (t) != 0;
    r7 += -118;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095a8cu; goto done; }
    goto blk_0c095b60;
}
blk_0c095b60: {
    pc=0x0c095b60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b60u) != 0x6b72u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r7);
    cycles -= 1;
    goto blk_0c095b62;
}
blk_0c095b62: {
    pc=0x0c095b62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b62u) != 0xe407u) goto yield;
    r4 = 7;
    cycles -= 1;
    goto blk_0c095b64;
}
blk_0c095b64: {
    pc=0x0c095b64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b64u) != 0xd152u) goto yield;
    if (!((uint32_t)(0x0c095cb0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c095cb0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c095cb0)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c095cb0);
    cycles -= 1;
    goto blk_0c095b66;
}
blk_0c095b66: {
    pc=0x0c095b66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b66u) != 0x2b1bu) goto yield;
    r11 |= r1;
    cycles -= 1;
    goto blk_0c095b68;
}
blk_0c095b68: {
    pc=0x0c095b68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b68u) != 0x27b2u) goto yield;
    WRITE_L(r7, r11);
    cycles -= 1;
    goto blk_0c095b6a;
}
blk_0c095b6a: {
    pc=0x0c095b6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b6au) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c095b6c;
}
blk_0c095b6c: {
    pc=0x0c095b6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b6cu) != 0x2740u) goto yield;
    WRITE_B(r7, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c095b6e;
}
blk_0c095b6e: {
    pc=0x0c095b6eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b6eu) != 0x7708u) goto yield;
    r7 += 8;
    cycles -= 1;
    goto blk_0c095b70;
}
blk_0c095b70: {
    pc=0x0c095b70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b70u) != 0x2762u) goto yield;
    WRITE_L(r7, r6);
    cycles -= 1;
    goto blk_0c095b72;
}
blk_0c095b72: {
    pc=0x0c095b72u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b72u) != 0x9692u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c095c9a);
    cycles -= 1;
    goto blk_0c095b74;
}
blk_0c095b74: {
    pc=0x0c095b74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b74u) != 0x7704u) goto yield;
    r7 += 4;
    cycles -= 1;
    goto blk_0c095b76;
}
blk_0c095b76: {
    pc=0x0c095b76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b76u) != 0x2762u) goto yield;
    WRITE_L(r7, r6);
    cycles -= 1;
    goto blk_0c095b78;
}
blk_0c095b78: {
    pc=0x0c095b78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b78u) != 0x6733u) goto yield;
    r7 = r3;
    cycles -= 1;
    goto blk_0c095b7a;
}
blk_0c095b7a: {
    pc=0x0c095b7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095b7au) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c095b7c;
}
blk_0c095b7c: {
    pc=0x0c095b7cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095b7cu) != 0xaf86u) goto yield;
    if (mmpork_hot_ext_op(0x0c095b7eu) != 0x2870u) goto yield;
    WRITE_B(r8, (uint8_t)r7);
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c095bd8: {
    pc=0x0c095bd8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095bd8u) != 0x7804u) goto yield;
    r8 += 4;
    cycles -= 1;
    goto blk_0c095bda;
}
blk_0c095bda: {
    pc=0x0c095bdau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095bdau) != 0xaf57u) goto yield;
    if (mmpork_hot_ext_op(0x0c095bdcu) != 0x28a2u) goto yield;
    WRITE_L(r8, r10);
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c095c1a: {
    pc=0x0c095c1au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095c1au) != 0x8f02u) goto yield;
    if (mmpork_hot_ext_op(0x0c095c1cu) != 0x77a8u) goto yield;
    const int taken = (!t) != 0;
    r7 += -88;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095c22u; goto done; }
    goto blk_0c095c1e;
}
blk_0c095c1e: {
    pc=0x0c095c1eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095c1eu) != 0xa09fu) goto yield;
    if (mmpork_hot_ext_op(0x0c095c20u) != 0x6a63u) goto yield;
    r10 = r6;
    cycles -= 3;
    goto blk_0c095d60;
}
blk_0c095ce8: {
    pc=0x0c095ce8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ce8u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c095cea;
}
blk_0c095cea: {
    pc=0x0c095ceau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ceau) != 0x2a10u) goto yield;
    WRITE_B(r10, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c095cecu; goto done;
}
blk_0c095d20: {
    pc=0x0c095d20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d20u) != 0x6407u) goto yield;
    r4 = ~r0;
    cycles -= 1;
    goto blk_0c095d22;
}
blk_0c095d22: {
    pc=0x0c095d22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d22u) != 0x768au) goto yield;
    r6 += -118;
    cycles -= 1;
    goto blk_0c095d24;
}
blk_0c095d24: {
    pc=0x0c095d24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d24u) != 0x24b9u) goto yield;
    r4 &= r11;
    cycles -= 1;
    goto blk_0c095d26;
}
blk_0c095d26: {
    pc=0x0c095d26u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d26u) != 0xe900u) goto yield;
    r9 = 0;
    cycles -= 1;
    goto blk_0c095d28;
}
blk_0c095d28: {
    pc=0x0c095d28u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d28u) != 0x2841u) goto yield;
    WRITE_W(r8, (uint16_t)r4);
    cycles -= 1;
    goto blk_0c095d2a;
}
blk_0c095d2a: {
    pc=0x0c095d2au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d2au) != 0x2692u) goto yield;
    WRITE_L(r6, r9);
    cycles -= 1;
    pc=0x0c095d2cu; goto done;
}
blk_0c095d4e: {
    pc=0x0c095d4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d4eu) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c095d50;
}
blk_0c095d50: {
    pc=0x0c095d50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d50u) != 0x2a01u) goto yield;
    WRITE_W(r10, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c095d52;
}
blk_0c095d52: {
    pc=0x0c095d52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d52u) != 0x2620u) goto yield;
    WRITE_B(r6, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c095d54;
}
blk_0c095d54: {
    pc=0x0c095d54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d54u) != 0x2570u) goto yield;
    WRITE_B(r5, (uint8_t)r7);
    cycles -= 1;
    goto blk_0c095d56;
}
blk_0c095d56: {
    pc=0x0c095d56u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d56u) != 0xaf6au) goto yield;
    if (mmpork_hot_ext_op(0x0c095d58u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c095c2eu; goto done;
}
blk_0c095d60: {
    pc=0x0c095d60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d60u) != 0x7a75u) goto yield;
    r10 += 117;
    cycles -= 1;
    goto blk_0c095d62;
}
blk_0c095d62: {
    pc=0x0c095d62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d62u) != 0x67a0u) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r10);
    cycles -= 1;
    goto blk_0c095d64;
}
blk_0c095d64: {
    pc=0x0c095d64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d64u) != 0x607eu) goto yield;
    r0 = (int32_t)(int8_t)r7;
    cycles -= 1;
    goto blk_0c095d66;
}
blk_0c095d66: {
    pc=0x0c095d66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d66u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c095d68;
}
blk_0c095d68: {
    pc=0x0c095d68u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d68u) != 0x8d22u) goto yield;
    if (mmpork_hot_ext_op(0x0c095d6au) != 0x3057u) goto yield;
    const int taken = (t) != 0;
    t = ((int32_t)r0 > (int32_t)r5);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095db0; }
    goto blk_0c095d6c;
}
blk_0c095d6c: {
    pc=0x0c095d6cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d6cu) != 0x8d10u) goto yield;
    if (mmpork_hot_ext_op(0x0c095d6eu) != 0x8802u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095d90; }
    goto blk_0c095d70;
}
blk_0c095d70: {
    pc=0x0c095d70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d70u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c095d72;
}
blk_0c095d72: {
    pc=0x0c095d72u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d72u) != 0x8bf0u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c095d56; }
    goto blk_0c095d74;
}
blk_0c095d74: {
    pc=0x0c095d74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d74u) != 0x6163u) goto yield;
    r1 = r6;
    cycles -= 1;
    goto blk_0c095d76;
}
blk_0c095d76: {
    pc=0x0c095d76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d76u) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c095d78;
}
blk_0c095d78: {
    pc=0x0c095d78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d78u) != 0x6011u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c095d7a;
}
blk_0c095d7a: {
    pc=0x0c095d7au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d7au) != 0xcb01u) goto yield;
    r0 |= 0x01;
    cycles -= 3;
    goto blk_0c095d7c;
}
blk_0c095d7c: {
    pc=0x0c095d7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d7cu) != 0x2101u) goto yield;
    WRITE_W(r1, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c095d7e;
}
blk_0c095d7e: {
    pc=0x0c095d7eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d7eu) != 0xafb3u) goto yield;
    if (mmpork_hot_ext_op(0x0c095d80u) != 0x6173u) goto yield;
    r1 = r7;
    cycles -= 3;
    goto blk_0c095ce8;
}
blk_0c095d90: {
    pc=0x0c095d90u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d90u) != 0x8be1u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c095d56; }
    goto blk_0c095d92;
}
blk_0c095d92: {
    pc=0x0c095d92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d92u) != 0x765eu) goto yield;
    r6 += 94;
    cycles -= 1;
    goto blk_0c095d94;
}
blk_0c095d94: {
    pc=0x0c095d94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d94u) != 0x6061u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c095d96;
}
blk_0c095d96: {
    pc=0x0c095d96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d96u) != 0xc902u) goto yield;
    r0 &= 0x02;
    cycles -= 1;
    goto blk_0c095d98;
}
blk_0c095d98: {
    pc=0x0c095d98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d98u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c095d9a;
}
blk_0c095d9a: {
    pc=0x0c095d9au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d9au) != 0x8bdcu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c095d56; }
    goto blk_0c095d9c;
}
blk_0c095d9c: {
    pc=0x0c095d9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095d9cu) != 0x2a00u) goto yield;
    WRITE_B(r10, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c095d9e;
}
blk_0c095d9e: {
    pc=0x0c095d9eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095d9eu) != 0xaf78u) goto yield;
    if (mmpork_hot_ext_op(0x0c095da0u) != 0x6633u) goto yield;
    r6 = r3;
    cycles -= 3;
    pc=0x0c095c92u; goto done;
}
blk_0c095db0: {
    pc=0x0c095db0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095db0u) != 0x6163u) goto yield;
    r1 = r6;
    cycles -= 1;
    goto blk_0c095db2;
}
blk_0c095db2: {
    pc=0x0c095db2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095db2u) != 0x715eu) goto yield;
    r1 += 94;
    cycles -= 1;
    goto blk_0c095db4;
}
blk_0c095db4: {
    pc=0x0c095db4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095db4u) != 0x6611u) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r1);
    cycles -= 1;
    goto blk_0c095db6;
}
blk_0c095db6: {
    pc=0x0c095db6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095db6u) != 0x6063u) goto yield;
    r0 = r6;
    cycles -= 1;
    goto blk_0c095db8;
}
blk_0c095db8: {
    pc=0x0c095db8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095db8u) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c095dba;
}
blk_0c095dba: {
    pc=0x0c095dbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095dbau) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c095dbc;
}
blk_0c095dbc: {
    pc=0x0c095dbcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095dbcu) != 0x8bcbu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c095d56; }
    goto blk_0c095dbe;
}
blk_0c095dbe: {
    pc=0x0c095dbeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095dbeu) != 0x6063u) goto yield;
    r0 = r6;
    cycles -= 1;
    goto blk_0c095dc0;
}
blk_0c095dc0: {
    pc=0x0c095dc0u;
    if (cycles < 5) goto yield;
    if (mmpork_hot_ext_op(0x0c095dc0u) != 0xafdcu) goto yield;
    if (mmpork_hot_ext_op(0x0c095dc2u) != 0xcb02u) goto yield;
    r0 |= 0x02;
    cycles -= 5;
    goto blk_0c095d7c;
}
blk_0c095e20: {
    pc=0x0c095e20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e20u) != 0xea78u) goto yield;
    r10 = 120;
    cycles -= 1;
    goto blk_0c095e22;
}
blk_0c095e22: {
    pc=0x0c095e22u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095e22u) != 0x09a7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r10 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c095e24;
}
blk_0c095e24: {
    pc=0x0c095e24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e24u) != 0xd67au) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c096010);
    cycles -= 1;
    pc=0x0c095e26u; goto done;
}
blk_0c095e7a: {
    pc=0x0c095e7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e7au) != 0xe478u) goto yield;
    r4 = 120;
    cycles -= 1;
    goto blk_0c095e7c;
}
blk_0c095e7c: {
    pc=0x0c095e7cu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095e7cu) != 0x0847u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095e7e;
}
blk_0c095e7e: {
    pc=0x0c095e7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e7eu) != 0xd364u) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c096010);
    cycles -= 1;
    goto blk_0c095e80;
}
blk_0c095e80: {
    pc=0x0c095e80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e80u) != 0xe902u) goto yield;
    r9 = 2;
    cycles -= 1;
    pc=0x0c095e82u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c095e82(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c095e82u: goto blk_0c095e82;
    case 0x0c095e84u: goto blk_0c095e84;
    case 0x0c095e86u: goto blk_0c095e86;
    case 0x0c095e88u: goto blk_0c095e88;
    case 0x0c095e8au: goto blk_0c095e8a;
    case 0x0c095e8cu: goto blk_0c095e8c;
    case 0x0c095e8eu: goto blk_0c095e8e;
    case 0x0c095e90u: goto blk_0c095e90;
    case 0x0c095e92u: goto blk_0c095e92;
    case 0x0c095e94u: goto blk_0c095e94;
    case 0x0c095e96u: goto blk_0c095e96;
    case 0x0c095e98u: goto blk_0c095e98;
    case 0x0c095e9au: goto blk_0c095e9a;
    case 0x0c095e9cu: goto blk_0c095e9c;
    case 0x0c095e9eu: goto blk_0c095e9e;
    case 0x0c095ea2u: goto blk_0c095ea2;
    case 0x0c095ea4u: goto blk_0c095ea4;
    case 0x0c095ec0u: goto blk_0c095ec0;
    case 0x0c095ec2u: goto blk_0c095ec2;
    case 0x0c095ec4u: goto blk_0c095ec4;
    case 0x0c095ec6u: goto blk_0c095ec6;
    case 0x0c095ec8u: goto blk_0c095ec8;
    case 0x0c095ecau: goto blk_0c095eca;
    case 0x0c095eccu: goto blk_0c095ecc;
    case 0x0c095eceu: goto blk_0c095ece;
    case 0x0c095ed0u: goto blk_0c095ed0;
    case 0x0c095ed4u: goto blk_0c095ed4;
    case 0x0c095ed6u: goto blk_0c095ed6;
    case 0x0c095ee0u: goto blk_0c095ee0;
    case 0x0c095ee2u: goto blk_0c095ee2;
    case 0x0c095ee4u: goto blk_0c095ee4;
    case 0x0c095ee6u: goto blk_0c095ee6;
    case 0x0c095ef0u: goto blk_0c095ef0;
    case 0x0c095ef2u: goto blk_0c095ef2;
    case 0x0c095ef4u: goto blk_0c095ef4;
    case 0x0c095ef6u: goto blk_0c095ef6;
    case 0x0c095ef8u: goto blk_0c095ef8;
    case 0x0c095efau: goto blk_0c095efa;
    case 0x0c095efcu: goto blk_0c095efc;
    case 0x0c095efeu: goto blk_0c095efe;
    case 0x0c095f00u: goto blk_0c095f00;
    case 0x0c095f02u: goto blk_0c095f02;
    case 0x0c095f38u: goto blk_0c095f38;
    case 0x0c095f3cu: goto blk_0c095f3c;
    case 0x0c095f3eu: goto blk_0c095f3e;
    case 0x0c095f40u: goto blk_0c095f40;
    case 0x0c095f42u: goto blk_0c095f42;
    case 0x0c095f44u: goto blk_0c095f44;
    case 0x0c095f46u: goto blk_0c095f46;
    case 0x0c095f48u: goto blk_0c095f48;
    case 0x0c095f4au: goto blk_0c095f4a;
    case 0x0c095f4cu: goto blk_0c095f4c;
    case 0x0c095f4eu: goto blk_0c095f4e;
    case 0x0c095f50u: goto blk_0c095f50;
    case 0x0c095f52u: goto blk_0c095f52;
    case 0x0c095f54u: goto blk_0c095f54;
    case 0x0c095f56u: goto blk_0c095f56;
    case 0x0c095f58u: goto blk_0c095f58;
    case 0x0c095f5au: goto blk_0c095f5a;
    case 0x0c095f5cu: goto blk_0c095f5c;
    case 0x0c095f5eu: goto blk_0c095f5e;
    case 0x0c095f60u: goto blk_0c095f60;
    case 0x0c095f62u: goto blk_0c095f62;
    case 0x0c095f64u: goto blk_0c095f64;
    case 0x0c095f66u: goto blk_0c095f66;
    case 0x0c095f68u: goto blk_0c095f68;
    case 0x0c095f6au: goto blk_0c095f6a;
    case 0x0c095f6cu: goto blk_0c095f6c;
    case 0x0c095f6eu: goto blk_0c095f6e;
    case 0x0c095f90u: goto blk_0c095f90;
    case 0x0c095f92u: goto blk_0c095f92;
    case 0x0c095f94u: goto blk_0c095f94;
    case 0x0c095f96u: goto blk_0c095f96;
    case 0x0c095f98u: goto blk_0c095f98;
    case 0x0c095f9au: goto blk_0c095f9a;
    case 0x0c095f9cu: goto blk_0c095f9c;
    case 0x0c095f9eu: goto blk_0c095f9e;
    case 0x0c095fa0u: goto blk_0c095fa0;
    case 0x0c095fa2u: goto blk_0c095fa2;
    case 0x0c095fa4u: goto blk_0c095fa4;
    case 0x0c095fa6u: goto blk_0c095fa6;
    case 0x0c095fa8u: goto blk_0c095fa8;
    case 0x0c095faau: goto blk_0c095faa;
    case 0x0c095facu: goto blk_0c095fac;
    case 0x0c095faeu: goto blk_0c095fae;
    case 0x0c095fb0u: goto blk_0c095fb0;
    case 0x0c095fb2u: goto blk_0c095fb2;
    case 0x0c095fb6u: goto blk_0c095fb6;
    case 0x0c095fb8u: goto blk_0c095fb8;
    case 0x0c095fbau: goto blk_0c095fba;
    case 0x0c095fbcu: goto blk_0c095fbc;
    case 0x0c095fbeu: goto blk_0c095fbe;
    case 0x0c095fc0u: goto blk_0c095fc0;
    case 0x0c095fc2u: goto blk_0c095fc2;
    case 0x0c095fc4u: goto blk_0c095fc4;
    case 0x0c095fc6u: goto blk_0c095fc6;
    case 0x0c095fc8u: goto blk_0c095fc8;
    case 0x0c095fcau: goto blk_0c095fca;
    case 0x0c095fccu: goto blk_0c095fcc;
    case 0x0c095fd0u: goto blk_0c095fd0;
    case 0x0c095fd2u: goto blk_0c095fd2;
    case 0x0c095fd4u: goto blk_0c095fd4;
    case 0x0c095fd6u: goto blk_0c095fd6;
    case 0x0c095fd8u: goto blk_0c095fd8;
    case 0x0c095fdau: goto blk_0c095fda;
    case 0x0c095fdcu: goto blk_0c095fdc;
    case 0x0c095fdeu: goto blk_0c095fde;
    case 0x0c095fe0u: goto blk_0c095fe0;
    case 0x0c095fe2u: goto blk_0c095fe2;
    case 0x0c095fe4u: goto blk_0c095fe4;
    case 0x0c095fe8u: goto blk_0c095fe8;
    case 0x0c096008u: goto blk_0c096008;
    case 0x0c096302u: goto blk_0c096302;
    case 0x0c096304u: goto blk_0c096304;
    case 0x0c096306u: goto blk_0c096306;
    case 0x0c096308u: goto blk_0c096308;
    case 0x0c09630au: goto blk_0c09630a;
    case 0x0c09630cu: goto blk_0c09630c;
    case 0x0c09630eu: goto blk_0c09630e;
    case 0x0c096310u: goto blk_0c096310;
    case 0x0c096312u: goto blk_0c096312;
    case 0x0c096314u: goto blk_0c096314;
    case 0x0c096316u: goto blk_0c096316;
    case 0x0c096318u: goto blk_0c096318;
    case 0x0c09631au: goto blk_0c09631a;
    case 0x0c09631cu: goto blk_0c09631c;
    case 0x0c09631eu: goto blk_0c09631e;
    case 0x0c096320u: goto blk_0c096320;
    default: goto done;
    }
blk_0c095e82: {
    pc=0x0c095e82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e82u) != 0x071au) goto yield;
    r7 = macl;
    cycles -= 1;
    goto blk_0c095e84;
}
blk_0c095e84: {
    pc=0x0c095e84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e84u) != 0x373cu) goto yield;
    r7 += r3;
    cycles -= 1;
    goto blk_0c095e86;
}
blk_0c095e86: {
    pc=0x0c095e86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e86u) != 0x6b72u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r7);
    cycles -= 1;
    goto blk_0c095e88;
}
blk_0c095e88: {
    pc=0x0c095e88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e88u) != 0xe000u) goto yield;
    r0 = 0;
    cycles -= 1;
    goto blk_0c095e8a;
}
blk_0c095e8a: {
    pc=0x0c095e8au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e8au) != 0xd566u) goto yield;
    if (!((uint32_t)(0x0c096024)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096024)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096024)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c096024);
    cycles -= 1;
    goto blk_0c095e8c;
}
blk_0c095e8c: {
    pc=0x0c095e8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e8cu) != 0x2b5bu) goto yield;
    r11 |= r5;
    cycles -= 1;
    goto blk_0c095e8e;
}
blk_0c095e8e: {
    pc=0x0c095e8eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e8eu) != 0x27b2u) goto yield;
    WRITE_L(r7, r11);
    cycles -= 1;
    goto blk_0c095e90;
}
blk_0c095e90: {
    pc=0x0c095e90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e90u) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c095e92;
}
blk_0c095e92: {
    pc=0x0c095e92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e92u) != 0x2790u) goto yield;
    WRITE_B(r7, (uint8_t)r9);
    cycles -= 1;
    goto blk_0c095e94;
}
blk_0c095e94: {
    pc=0x0c095e94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e94u) != 0x7737u) goto yield;
    r7 += 55;
    cycles -= 1;
    goto blk_0c095e96;
}
blk_0c095e96: {
    pc=0x0c095e96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e96u) != 0x2700u) goto yield;
    WRITE_B(r7, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c095e98;
}
blk_0c095e98: {
    pc=0x0c095e98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e98u) != 0x7789u) goto yield;
    r7 += -119;
    cycles -= 1;
    goto blk_0c095e9a;
}
blk_0c095e9a: {
    pc=0x0c095e9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e9au) != 0x5073u) goto yield;
    if (!((uint32_t)(r7 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7 + 0xc)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r7 + 0xc);
    cycles -= 1;
    goto blk_0c095e9c;
}
blk_0c095e9c: {
    pc=0x0c095e9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095e9cu) != 0x880cu) goto yield;
    t = (r0 == 12);
    cycles -= 1;
    goto blk_0c095e9e;
}
blk_0c095e9e: {
    pc=0x0c095e9eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095e9eu) != 0x8d1fu) goto yield;
    if (mmpork_hot_ext_op(0x0c095ea0u) != 0x880eu) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 14);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095ee0; }
    goto blk_0c095ea2;
}
blk_0c095ea2: {
    pc=0x0c095ea2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ea2u) != 0x890du) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c095ec0; }
    goto blk_0c095ea4;
}
blk_0c095ea4: {
    pc=0x0c095ea4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ea4u) != 0xe578u) goto yield;
    r5 = 120;
    cycles -= 1;
    pc=0x0c095ea6u; goto done;
}
blk_0c095ec0: {
    pc=0x0c095ec0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ec0u) != 0xd65au) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c09602c);
    cycles -= 1;
    goto blk_0c095ec2;
}
blk_0c095ec2: {
    pc=0x0c095ec2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ec2u) != 0xd15bu) goto yield;
    if (!((uint32_t)(0x0c096030)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096030)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096030)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c096030);
    cycles -= 1;
    goto blk_0c095ec4;
}
blk_0c095ec4: {
    pc=0x0c095ec4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ec4u) != 0x6062u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r6);
    cycles -= 1;
    goto blk_0c095ec6;
}
blk_0c095ec6: {
    pc=0x0c095ec6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ec6u) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c095ec8;
}
blk_0c095ec8: {
    pc=0x0c095ec8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ec8u) != 0x0a1cu) goto yield;
    r10 = (int32_t)(int8_t)READ_B(r0 + r1);
    cycles -= 1;
    goto blk_0c095eca;
}
blk_0c095eca: {
    pc=0x0c095ecau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ecau) != 0xd75au) goto yield;
    if (!((uint32_t)(0x0c096034)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096034)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096034)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c096034);
    cycles -= 1;
    goto blk_0c095ecc;
}
blk_0c095ecc: {
    pc=0x0c095eccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095eccu) != 0x64acu) goto yield;
    r4 = (uint8_t)r10;
    cycles -= 1;
    goto blk_0c095ece;
}
blk_0c095ece: {
    pc=0x0c095eceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095eceu) != 0x2448u) goto yield;
    t = (r4 & r4) == 0;
    cycles -= 1;
    goto blk_0c095ed0;
}
blk_0c095ed0: {
    pc=0x0c095ed0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ed0u) != 0x8de8u) goto yield;
    if (mmpork_hot_ext_op(0x0c095ed2u) != 0x27a0u) goto yield;
    const int taken = (t) != 0;
    WRITE_B(r7, (uint8_t)r10);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095ea4; }
    goto blk_0c095ed4;
}
blk_0c095ed4: {
    pc=0x0c095ed4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ed4u) != 0xd958u) goto yield;
    if (!((uint32_t)(0x0c096038)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096038)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096038)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c096038);
    cycles -= 1;
    goto blk_0c095ed6;
}
blk_0c095ed6: {
    pc=0x0c095ed6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ed6u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c095ed8u) != 0x0009u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c095edau;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c095ee0: {
    pc=0x0c095ee0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ee0u) != 0xd252u) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09602c)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c09602c);
    cycles -= 1;
    goto blk_0c095ee2;
}
blk_0c095ee2: {
    pc=0x0c095ee2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ee2u) != 0x6022u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r2);
    cycles -= 1;
    goto blk_0c095ee4;
}
blk_0c095ee4: {
    pc=0x0c095ee4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ee4u) != 0xd155u) goto yield;
    if (!((uint32_t)(0x0c09603c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09603c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09603c)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c09603c);
    cycles -= 1;
    goto blk_0c095ee6;
}
blk_0c095ee6: {
    pc=0x0c095ee6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095ee6u) != 0xafefu) goto yield;
    if (mmpork_hot_ext_op(0x0c095ee8u) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 3;
    goto blk_0c095ec8;
}
blk_0c095ef0: {
    pc=0x0c095ef0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ef0u) != 0xe478u) goto yield;
    r4 = 120;
    cycles -= 1;
    goto blk_0c095ef2;
}
blk_0c095ef2: {
    pc=0x0c095ef2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095ef2u) != 0x0847u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095ef4;
}
blk_0c095ef4: {
    pc=0x0c095ef4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ef4u) != 0xd346u) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c096010);
    cycles -= 1;
    goto blk_0c095ef6;
}
blk_0c095ef6: {
    pc=0x0c095ef6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ef6u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c095ef8;
}
blk_0c095ef8: {
    pc=0x0c095ef8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095ef8u) != 0x323cu) goto yield;
    r2 += r3;
    cycles -= 1;
    goto blk_0c095efa;
}
blk_0c095efa: {
    pc=0x0c095efau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095efau) != 0x5627u) goto yield;
    if (!((uint32_t)(r2 + 0x1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2 + 0x1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2 + 0x1c)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r2 + 0x1c);
    cycles -= 1;
    goto blk_0c095efc;
}
blk_0c095efc: {
    pc=0x0c095efcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095efcu) != 0xe300u) goto yield;
    r3 = 0;
    cycles -= 1;
    goto blk_0c095efe;
}
blk_0c095efe: {
    pc=0x0c095efeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095efeu) != 0x5029u) goto yield;
    if (!((uint32_t)(r2 + 0x24)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2 + 0x24)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2 + 0x24)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r2 + 0x24);
    cycles -= 1;
    goto blk_0c095f00;
}
blk_0c095f00: {
    pc=0x0c095f00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f00u) != 0x7607u) goto yield;
    r6 += 7;
    cycles -= 1;
    goto blk_0c095f02;
}
blk_0c095f02: {
    pc=0x0c095f02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f02u) != 0x7277u) goto yield;
    r2 += 119;
    cycles -= 1;
    pc=0x0c095f04u; goto done;
}
blk_0c095f38: {
    pc=0x0c095f38u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095f38u) != 0x8fbcu) goto yield;
    if (mmpork_hot_ext_op(0x0c095f3au) != 0x7574u) goto yield;
    const int taken = (!t) != 0;
    r5 += 116;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c095eb4u; goto done; }
    goto blk_0c095f3c;
}
blk_0c095f3c: {
    pc=0x0c095f3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f3cu) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c095f3e;
}
blk_0c095f3e: {
    pc=0x0c095f3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f3eu) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c095f40;
}
blk_0c095f40: {
    pc=0x0c095f40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f40u) != 0x2710u) goto yield;
    WRITE_B(r7, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c095f42;
}
blk_0c095f42: {
    pc=0x0c095f42u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095f42u) != 0x0947u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c095f44;
}
blk_0c095f44: {
    pc=0x0c095f44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f44u) != 0x77c0u) goto yield;
    r7 += -64;
    cycles -= 1;
    goto blk_0c095f46;
}
blk_0c095f46: {
    pc=0x0c095f46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f46u) != 0x6673u) goto yield;
    r6 = r7;
    cycles -= 1;
    goto blk_0c095f48;
}
blk_0c095f48: {
    pc=0x0c095f48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f48u) != 0x766cu) goto yield;
    r6 += 108;
    cycles -= 1;
    goto blk_0c095f4a;
}
blk_0c095f4a: {
    pc=0x0c095f4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f4au) != 0x6062u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r6);
    cycles -= 1;
    goto blk_0c095f4c;
}
blk_0c095f4c: {
    pc=0x0c095f4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f4cu) != 0x7776u) goto yield;
    r7 += 118;
    cycles -= 1;
    goto blk_0c095f4e;
}
blk_0c095f4e: {
    pc=0x0c095f4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f4eu) != 0xd233u) goto yield;
    if (!((uint32_t)(0x0c09601c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09601c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09601c)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c09601c);
    cycles -= 1;
    goto blk_0c095f50;
}
blk_0c095f50: {
    pc=0x0c095f50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f50u) != 0x091au) goto yield;
    r9 = macl;
    cycles -= 1;
    goto blk_0c095f52;
}
blk_0c095f52: {
    pc=0x0c095f52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f52u) != 0x0214u) goto yield;
    WRITE_B(r0 + r2, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c095f54;
}
blk_0c095f54: {
    pc=0x0c095f54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f54u) != 0x39acu) goto yield;
    r9 += r10;
    cycles -= 1;
    goto blk_0c095f56;
}
blk_0c095f56: {
    pc=0x0c095f56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f56u) != 0x6b70u) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c095f58;
}
blk_0c095f58: {
    pc=0x0c095f58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f58u) != 0x795eu) goto yield;
    r9 += 94;
    cycles -= 1;
    goto blk_0c095f5a;
}
blk_0c095f5a: {
    pc=0x0c095f5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f5au) != 0x6a91u) goto yield;
    r10 = (int32_t)(int16_t)READ_W(r9);
    cycles -= 1;
    goto blk_0c095f5c;
}
blk_0c095f5c: {
    pc=0x0c095f5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f5cu) != 0x67bcu) goto yield;
    r7 = (uint8_t)r11;
    cycles -= 1;
    goto blk_0c095f5e;
}
blk_0c095f5e: {
    pc=0x0c095f5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f5eu) != 0x6477u) goto yield;
    r4 = ~r7;
    cycles -= 1;
    goto blk_0c095f60;
}
blk_0c095f60: {
    pc=0x0c095f60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f60u) != 0xe810u) goto yield;
    r8 = 16;
    cycles -= 1;
    goto blk_0c095f62;
}
blk_0c095f62: {
    pc=0x0c095f62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f62u) != 0x24a9u) goto yield;
    r4 &= r10;
    cycles -= 1;
    goto blk_0c095f64;
}
blk_0c095f64: {
    pc=0x0c095f64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f64u) != 0x2682u) goto yield;
    WRITE_L(r6, r8);
    cycles -= 1;
    goto blk_0c095f66;
}
blk_0c095f66: {
    pc=0x0c095f66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f66u) != 0x2941u) goto yield;
    WRITE_W(r9, (uint16_t)r4);
    cycles -= 1;
    goto blk_0c095f68;
}
blk_0c095f68: {
    pc=0x0c095f68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f68u) != 0x6751u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r5);
    cycles -= 1;
    goto blk_0c095f6a;
}
blk_0c095f6a: {
    pc=0x0c095f6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f6au) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c095f6c;
}
blk_0c095f6c: {
    pc=0x0c095f6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f6cu) != 0x2571u) goto yield;
    WRITE_W(r5, (uint16_t)r7);
    cycles -= 1;
    goto blk_0c095f6e;
}
blk_0c095f6e: {
    pc=0x0c095f6eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095f6eu) != 0xad8du) goto yield;
    if (mmpork_hot_ext_op(0x0c095f70u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c095f90: {
    pc=0x0c095f90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f90u) != 0xe578u) goto yield;
    r5 = 120;
    cycles -= 1;
    goto blk_0c095f92;
}
blk_0c095f92: {
    pc=0x0c095f92u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095f92u) != 0x0957u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r5 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c095f94;
}
blk_0c095f94: {
    pc=0x0c095f94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f94u) != 0xd71eu) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c096010);
    cycles -= 1;
    goto blk_0c095f96;
}
blk_0c095f96: {
    pc=0x0c095f96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f96u) != 0x041au) goto yield;
    r4 = macl;
    cycles -= 1;
    goto blk_0c095f98;
}
blk_0c095f98: {
    pc=0x0c095f98u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095f98u) != 0x0857u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r5 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095f9a;
}
blk_0c095f9a: {
    pc=0x0c095f9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f9au) != 0x347cu) goto yield;
    r4 += r7;
    cycles -= 1;
    goto blk_0c095f9c;
}
blk_0c095f9c: {
    pc=0x0c095f9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f9cu) != 0x745eu) goto yield;
    r4 += 94;
    cycles -= 1;
    goto blk_0c095f9e;
}
blk_0c095f9e: {
    pc=0x0c095f9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095f9eu) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c095fa0;
}
blk_0c095fa0: {
    pc=0x0c095fa0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fa0u) != 0x327cu) goto yield;
    r2 += r7;
    cycles -= 1;
    goto blk_0c095fa2;
}
blk_0c095fa2: {
    pc=0x0c095fa2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fa2u) != 0x6523u) goto yield;
    r5 = r2;
    cycles -= 1;
    goto blk_0c095fa4;
}
blk_0c095fa4: {
    pc=0x0c095fa4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fa4u) != 0x7276u) goto yield;
    r2 += 118;
    cycles -= 1;
    goto blk_0c095fa6;
}
blk_0c095fa6: {
    pc=0x0c095fa6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fa6u) != 0x6320u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 1;
    goto blk_0c095fa8;
}
blk_0c095fa8: {
    pc=0x0c095fa8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fa8u) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c095faa;
}
blk_0c095faa: {
    pc=0x0c095faau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095faau) != 0x6941u) goto yield;
    r9 = (int32_t)(int16_t)READ_W(r4);
    cycles -= 1;
    goto blk_0c095fac;
}
blk_0c095fac: {
    pc=0x0c095facu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095facu) != 0x603cu) goto yield;
    r0 = (uint8_t)r3;
    cycles -= 1;
    goto blk_0c095fae;
}
blk_0c095fae: {
    pc=0x0c095faeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095faeu) != 0x7574u) goto yield;
    r5 += 116;
    cycles -= 1;
    goto blk_0c095fb0;
}
blk_0c095fb0: {
    pc=0x0c095fb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fb0u) != 0x2908u) goto yield;
    t = (r9 & r0) == 0;
    cycles -= 1;
    goto blk_0c095fb2;
}
blk_0c095fb2: {
    pc=0x0c095fb2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095fb2u) != 0x8ddcu) goto yield;
    if (mmpork_hot_ext_op(0x0c095fb4u) != 0x728au) goto yield;
    const int taken = (t) != 0;
    r2 += -118;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095f6e; }
    goto blk_0c095fb6;
}
blk_0c095fb6: {
    pc=0x0c095fb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fb6u) != 0x7240u) goto yield;
    r2 += 64;
    cycles -= 1;
    goto blk_0c095fb8;
}
blk_0c095fb8: {
    pc=0x0c095fb8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fb8u) != 0xe807u) goto yield;
    r8 = 7;
    cycles -= 1;
    goto blk_0c095fba;
}
blk_0c095fba: {
    pc=0x0c095fbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fbau) != 0x2280u) goto yield;
    WRITE_B(r2, (uint8_t)r8);
    cycles -= 1;
    goto blk_0c095fbc;
}
blk_0c095fbc: {
    pc=0x0c095fbcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fbcu) != 0x6b73u) goto yield;
    r11 = r7;
    cycles -= 1;
    goto blk_0c095fbe;
}
blk_0c095fbe: {
    pc=0x0c095fbeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fbeu) != 0x7b48u) goto yield;
    r11 += 72;
    cycles -= 1;
    goto blk_0c095fc0;
}
blk_0c095fc0: {
    pc=0x0c095fc0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fc0u) != 0x72c0u) goto yield;
    r2 += -64;
    cycles -= 1;
    goto blk_0c095fc2;
}
blk_0c095fc2: {
    pc=0x0c095fc2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fc2u) != 0x3b6cu) goto yield;
    r11 += r6;
    cycles -= 1;
    goto blk_0c095fc4;
}
blk_0c095fc4: {
    pc=0x0c095fc4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fc4u) != 0x12b9u) goto yield;
    WRITE_L(r2 + 0x24, r11);
    cycles -= 1;
    goto blk_0c095fc6;
}
blk_0c095fc6: {
    pc=0x0c095fc6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fc6u) != 0x9a21u) goto yield;
    r10 = (int32_t)(int16_t)READ_W_PC(0x0c09600c);
    cycles -= 1;
    goto blk_0c095fc8;
}
blk_0c095fc8: {
    pc=0x0c095fc8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fc8u) != 0x724cu) goto yield;
    r2 += 76;
    cycles -= 1;
    goto blk_0c095fca;
}
blk_0c095fca: {
    pc=0x0c095fcau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fcau) != 0x22a2u) goto yield;
    WRITE_L(r2, r10);
    cycles -= 1;
    goto blk_0c095fcc;
}
blk_0c095fcc: {
    pc=0x0c095fccu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095fccu) != 0xafccu) goto yield;
    if (mmpork_hot_ext_op(0x0c095fceu) != 0x22a6u) goto yield;
    r2 -= 4; WRITE_L(r2, r10);
    cycles -= 3;
    goto blk_0c095f68;
}
blk_0c095fd0: {
    pc=0x0c095fd0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fd0u) != 0xe078u) goto yield;
    r0 = 120;
    cycles -= 1;
    goto blk_0c095fd2;
}
blk_0c095fd2: {
    pc=0x0c095fd2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c095fd2u) != 0x0807u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c095fd4;
}
blk_0c095fd4: {
    pc=0x0c095fd4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fd4u) != 0xd20eu) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096010)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c096010);
    cycles -= 1;
    goto blk_0c095fd6;
}
blk_0c095fd6: {
    pc=0x0c095fd6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fd6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c095fd8;
}
blk_0c095fd8: {
    pc=0x0c095fd8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fd8u) != 0x332cu) goto yield;
    r3 += r2;
    cycles -= 1;
    goto blk_0c095fda;
}
blk_0c095fda: {
    pc=0x0c095fdau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fdau) != 0x6633u) goto yield;
    r6 = r3;
    cycles -= 1;
    goto blk_0c095fdc;
}
blk_0c095fdc: {
    pc=0x0c095fdcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fdcu) != 0x7648u) goto yield;
    r6 += 72;
    cycles -= 1;
    goto blk_0c095fde;
}
blk_0c095fde: {
    pc=0x0c095fdeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fdeu) != 0x6262u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r6);
    cycles -= 1;
    goto blk_0c095fe0;
}
blk_0c095fe0: {
    pc=0x0c095fe0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fe0u) != 0x72e0u) goto yield;
    r2 += -32;
    cycles -= 1;
    goto blk_0c095fe2;
}
blk_0c095fe2: {
    pc=0x0c095fe2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c095fe2u) != 0x2228u) goto yield;
    t = (r2 & r2) == 0;
    cycles -= 1;
    goto blk_0c095fe4;
}
blk_0c095fe4: {
    pc=0x0c095fe4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095fe4u) != 0x8fc3u) goto yield;
    if (mmpork_hot_ext_op(0x0c095fe6u) != 0x2622u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r6, r2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c095f6e; }
    goto blk_0c095fe8;
}
blk_0c095fe8: {
    pc=0x0c095fe8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c095fe8u) != 0xad50u) goto yield;
    if (mmpork_hot_ext_op(0x0c095feau) != 0x2322u) goto yield;
    WRITE_L(r3, r2);
    cycles -= 3;
    pc=0x0c095a8cu; goto done;
}
blk_0c096008: {
    pc=0x0c096008u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096008u) != 0xad63u) goto yield;
    if (mmpork_hot_ext_op(0x0c09600au) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 3;
    pc=0x0c095ad2u; goto done;
}
blk_0c096302: {
    pc=0x0c096302u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096302u) != 0xd07bu) goto yield;
    if (!((uint32_t)(0x0c0964f0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0964f0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0964f0)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0964f0);
    cycles -= 1;
    goto blk_0c096304;
}
blk_0c096304: {
    pc=0x0c096304u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096304u) != 0xea88u) goto yield;
    r10 = -120;
    cycles -= 1;
    goto blk_0c096306;
}
blk_0c096306: {
    pc=0x0c096306u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096306u) != 0x6302u) goto yield;
    if (!((uint32_t)(r0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r0);
    cycles -= 1;
    goto blk_0c096308;
}
blk_0c096308: {
    pc=0x0c096308u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096308u) != 0x323cu) goto yield;
    r2 += r3;
    cycles -= 1;
    goto blk_0c09630a;
}
blk_0c09630a: {
    pc=0x0c09630au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09630au) != 0x182cu) goto yield;
    WRITE_L(r8 + 0x30, r2);
    cycles -= 1;
    goto blk_0c09630c;
}
blk_0c09630c: {
    pc=0x0c09630cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09630cu) != 0xe006u) goto yield;
    r0 = 6;
    cycles -= 1;
    goto blk_0c09630e;
}
blk_0c09630e: {
    pc=0x0c09630eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09630eu) != 0x1899u) goto yield;
    WRITE_L(r8 + 0x24, r9);
    cycles -= 1;
    goto blk_0c096310;
}
blk_0c096310: {
    pc=0x0c096310u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096310u) != 0x7848u) goto yield;
    r8 += 72;
    cycles -= 1;
    goto blk_0c096312;
}
blk_0c096312: {
    pc=0x0c096312u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096312u) != 0x2842u) goto yield;
    WRITE_L(r8, r4);
    cycles -= 1;
    goto blk_0c096314;
}
blk_0c096314: {
    pc=0x0c096314u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096314u) != 0xd777u) goto yield;
    if (!((uint32_t)(0x0c0964f4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0964f4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0964f4)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0964f4);
    cycles -= 1;
    goto blk_0c096316;
}
blk_0c096316: {
    pc=0x0c096316u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096316u) != 0x7804u) goto yield;
    r8 += 4;
    cycles -= 1;
    goto blk_0c096318;
}
blk_0c096318: {
    pc=0x0c096318u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096318u) != 0x28a2u) goto yield;
    WRITE_L(r8, r10);
    cycles -= 1;
    goto blk_0c09631a;
}
blk_0c09631a: {
    pc=0x0c09631au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09631au) != 0x6672u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r7);
    cycles -= 1;
    goto blk_0c09631c;
}
blk_0c09631c: {
    pc=0x0c09631cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09631cu) != 0x7804u) goto yield;
    r8 += 4;
    cycles -= 1;
    goto blk_0c09631e;
}
blk_0c09631e: {
    pc=0x0c09631eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09631eu) != 0x9ce1u) goto yield;
    r12 = (int32_t)(int16_t)READ_W_PC(0x0c0964e4);
    cycles -= 1;
    goto blk_0c096320;
}
blk_0c096320: {
    pc=0x0c096320u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096320u) != 0x0607u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r6);
    cycles -= 2;
    pc=0x0c096322u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c096322(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c096322u: goto blk_0c096322;
    case 0x0c096324u: goto blk_0c096324;
    case 0x0c096326u: goto blk_0c096326;
    case 0x0c096328u: goto blk_0c096328;
    case 0x0c09632au: goto blk_0c09632a;
    case 0x0c09632cu: goto blk_0c09632c;
    case 0x0c09632eu: goto blk_0c09632e;
    case 0x0c096330u: goto blk_0c096330;
    case 0x0c096332u: goto blk_0c096332;
    case 0x0c0963d8u: goto blk_0c0963d8;
    case 0x0c0963dau: goto blk_0c0963da;
    case 0x0c0963dcu: goto blk_0c0963dc;
    case 0x0c0963deu: goto blk_0c0963de;
    case 0x0c0963e0u: goto blk_0c0963e0;
    case 0x0c0963e2u: goto blk_0c0963e2;
    case 0x0c0963e4u: goto blk_0c0963e4;
    case 0x0c0963e6u: goto blk_0c0963e6;
    case 0x0c0963e8u: goto blk_0c0963e8;
    case 0x0c0963eau: goto blk_0c0963ea;
    case 0x0c0963ecu: goto blk_0c0963ec;
    case 0x0c0963eeu: goto blk_0c0963ee;
    case 0x0c0963f0u: goto blk_0c0963f0;
    case 0x0c0963f2u: goto blk_0c0963f2;
    case 0x0c09644eu: goto blk_0c09644e;
    case 0x0c096450u: goto blk_0c096450;
    case 0x0c096452u: goto blk_0c096452;
    case 0x0c096454u: goto blk_0c096454;
    case 0x0c096456u: goto blk_0c096456;
    case 0x0c096458u: goto blk_0c096458;
    case 0x0c09645au: goto blk_0c09645a;
    case 0x0c09645cu: goto blk_0c09645c;
    case 0x0c09645eu: goto blk_0c09645e;
    case 0x0c096460u: goto blk_0c096460;
    case 0x0c096462u: goto blk_0c096462;
    case 0x0c096464u: goto blk_0c096464;
    case 0x0c096466u: goto blk_0c096466;
    case 0x0c096468u: goto blk_0c096468;
    case 0x0c09646au: goto blk_0c09646a;
    case 0x0c09646cu: goto blk_0c09646c;
    case 0x0c09646eu: goto blk_0c09646e;
    case 0x0c096470u: goto blk_0c096470;
    case 0x0c0966aeu: goto blk_0c0966ae;
    case 0x0c0966b0u: goto blk_0c0966b0;
    case 0x0c0966b2u: goto blk_0c0966b2;
    case 0x0c0966b6u: goto blk_0c0966b6;
    case 0x0c0966b8u: goto blk_0c0966b8;
    case 0x0c0966bau: goto blk_0c0966ba;
    case 0x0c0966bcu: goto blk_0c0966bc;
    case 0x0c0966beu: goto blk_0c0966be;
    case 0x0c0966eeu: goto blk_0c0966ee;
    case 0x0c0966f0u: goto blk_0c0966f0;
    case 0x0c0966f2u: goto blk_0c0966f2;
    case 0x0c0966f4u: goto blk_0c0966f4;
    case 0x0c0966f6u: goto blk_0c0966f6;
    case 0x0c0966f8u: goto blk_0c0966f8;
    case 0x0c0966fau: goto blk_0c0966fa;
    case 0x0c096778u: goto blk_0c096778;
    case 0x0c09677au: goto blk_0c09677a;
    case 0x0c09677cu: goto blk_0c09677c;
    case 0x0c09677eu: goto blk_0c09677e;
    case 0x0c096780u: goto blk_0c096780;
    case 0x0c09679cu: goto blk_0c09679c;
    case 0x0c09679eu: goto blk_0c09679e;
    case 0x0c0967a0u: goto blk_0c0967a0;
    case 0x0c0967a2u: goto blk_0c0967a2;
    case 0x0c096840u: goto blk_0c096840;
    case 0x0c096842u: goto blk_0c096842;
    case 0x0c096844u: goto blk_0c096844;
    case 0x0c096846u: goto blk_0c096846;
    case 0x0c096848u: goto blk_0c096848;
    case 0x0c09684au: goto blk_0c09684a;
    case 0x0c09684cu: goto blk_0c09684c;
    case 0x0c09684eu: goto blk_0c09684e;
    case 0x0c096850u: goto blk_0c096850;
    case 0x0c096852u: goto blk_0c096852;
    case 0x0c096854u: goto blk_0c096854;
    case 0x0c096856u: goto blk_0c096856;
    case 0x0c096858u: goto blk_0c096858;
    case 0x0c09685au: goto blk_0c09685a;
    case 0x0c09685cu: goto blk_0c09685c;
    case 0x0c096860u: goto blk_0c096860;
    case 0x0c096862u: goto blk_0c096862;
    case 0x0c096864u: goto blk_0c096864;
    case 0x0c096866u: goto blk_0c096866;
    case 0x0c096868u: goto blk_0c096868;
    case 0x0c09686au: goto blk_0c09686a;
    case 0x0c09686cu: goto blk_0c09686c;
    case 0x0c09686eu: goto blk_0c09686e;
    case 0x0c096870u: goto blk_0c096870;
    case 0x0c096872u: goto blk_0c096872;
    case 0x0c096874u: goto blk_0c096874;
    case 0x0c096876u: goto blk_0c096876;
    case 0x0c096878u: goto blk_0c096878;
    case 0x0c09687cu: goto blk_0c09687c;
    case 0x0c09687eu: goto blk_0c09687e;
    case 0x0c096880u: goto blk_0c096880;
    case 0x0c096882u: goto blk_0c096882;
    case 0x0c096884u: goto blk_0c096884;
    case 0x0c096886u: goto blk_0c096886;
    case 0x0c096888u: goto blk_0c096888;
    case 0x0c09688au: goto blk_0c09688a;
    case 0x0c09688cu: goto blk_0c09688c;
    case 0x0c09688eu: goto blk_0c09688e;
    case 0x0c096890u: goto blk_0c096890;
    case 0x0c0968a0u: goto blk_0c0968a0;
    case 0x0c0968a2u: goto blk_0c0968a2;
    case 0x0c0968a4u: goto blk_0c0968a4;
    case 0x0c0968a6u: goto blk_0c0968a6;
    case 0x0c0968a8u: goto blk_0c0968a8;
    case 0x0c0968aau: goto blk_0c0968aa;
    case 0x0c0968acu: goto blk_0c0968ac;
    case 0x0c0968aeu: goto blk_0c0968ae;
    case 0x0c0968b0u: goto blk_0c0968b0;
    case 0x0c0968b2u: goto blk_0c0968b2;
    case 0x0c0968b4u: goto blk_0c0968b4;
    case 0x0c0968b6u: goto blk_0c0968b6;
    case 0x0c0968b8u: goto blk_0c0968b8;
    case 0x0c0968bcu: goto blk_0c0968bc;
    case 0x0c0968beu: goto blk_0c0968be;
    case 0x0c0968c0u: goto blk_0c0968c0;
    case 0x0c0968c2u: goto blk_0c0968c2;
    case 0x0c0968c4u: goto blk_0c0968c4;
    case 0x0c0968c6u: goto blk_0c0968c6;
    case 0x0c0968c8u: goto blk_0c0968c8;
    case 0x0c0968d0u: goto blk_0c0968d0;
    case 0x0c0968d2u: goto blk_0c0968d2;
    case 0x0c0968d4u: goto blk_0c0968d4;
    case 0x0c0968d6u: goto blk_0c0968d6;
    default: goto done;
    }
blk_0c096322: {
    pc=0x0c096322u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096322u) != 0x28c2u) goto yield;
    WRITE_L(r8, r12);
    cycles -= 1;
    goto blk_0c096324;
}
blk_0c096324: {
    pc=0x0c096324u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096324u) != 0xd074u) goto yield;
    if (!((uint32_t)(0x0c0964f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0964f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0964f8)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0964f8);
    cycles -= 1;
    goto blk_0c096326;
}
blk_0c096326: {
    pc=0x0c096326u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096326u) != 0x7804u) goto yield;
    r8 += 4;
    cycles -= 1;
    goto blk_0c096328;
}
blk_0c096328: {
    pc=0x0c096328u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096328u) != 0x7c70u) goto yield;
    r12 += 112;
    cycles -= 1;
    goto blk_0c09632a;
}
blk_0c09632a: {
    pc=0x0c09632au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09632au) != 0x28c2u) goto yield;
    WRITE_L(r8, r12);
    cycles -= 1;
    goto blk_0c09632c;
}
blk_0c09632c: {
    pc=0x0c09632cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09632cu) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c09632e;
}
blk_0c09632e: {
    pc=0x0c09632eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09632eu) != 0x023du) goto yield;
    r2 = (int32_t)(int16_t)READ_W(r0 + r3);
    cycles -= 1;
    goto blk_0c096330;
}
blk_0c096330: {
    pc=0x0c096330u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096330u) != 0x78f0u) goto yield;
    r8 += -16;
    cycles -= 1;
    goto blk_0c096332;
}
blk_0c096332: {
    pc=0x0c096332u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096332u) != 0x2822u) goto yield;
    WRITE_L(r8, r2);
    cycles -= 1;
    pc=0x0c096334u; goto done;
}
blk_0c0963d8: {
    pc=0x0c0963d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963d8u) != 0x7348u) goto yield;
    r3 += 72;
    cycles -= 1;
    goto blk_0c0963da;
}
blk_0c0963da: {
    pc=0x0c0963dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963dau) != 0x550cu) goto yield;
    if (!((uint32_t)(r0 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + 0x30)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r0 + 0x30);
    cycles -= 1;
    goto blk_0c0963dc;
}
blk_0c0963dc: {
    pc=0x0c0963dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963dcu) != 0x37acu) goto yield;
    r7 += r10;
    cycles -= 1;
    goto blk_0c0963de;
}
blk_0c0963de: {
    pc=0x0c0963deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963deu) != 0x514eu) goto yield;
    if (!((uint32_t)(r4 + 0x38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4 + 0x38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4 + 0x38)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r4 + 0x38);
    cycles -= 1;
    goto blk_0c0963e0;
}
blk_0c0963e0: {
    pc=0x0c0963e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963e0u) != 0x336cu) goto yield;
    r3 += r6;
    cycles -= 1;
    goto blk_0c0963e2;
}
blk_0c0963e2: {
    pc=0x0c0963e2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963e2u) != 0x351cu) goto yield;
    r5 += r1;
    cycles -= 1;
    goto blk_0c0963e4;
}
blk_0c0963e4: {
    pc=0x0c0963e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963e4u) != 0x147bu) goto yield;
    WRITE_L(r4 + 0x2c, r7);
    cycles -= 1;
    goto blk_0c0963e6;
}
blk_0c0963e6: {
    pc=0x0c0963e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963e6u) != 0x145cu) goto yield;
    WRITE_L(r4 + 0x30, r5);
    cycles -= 1;
    goto blk_0c0963e8;
}
blk_0c0963e8: {
    pc=0x0c0963e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963e8u) != 0x1439u) goto yield;
    WRITE_L(r4 + 0x24, r3);
    cycles -= 1;
    goto blk_0c0963ea;
}
blk_0c0963ea: {
    pc=0x0c0963eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963eau) != 0x9c7du) goto yield;
    r12 = (int32_t)(int16_t)READ_W_PC(0x0c0964e8);
    cycles -= 1;
    goto blk_0c0963ec;
}
blk_0c0963ec: {
    pc=0x0c0963ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963ecu) != 0x7450u) goto yield;
    r4 += 80;
    cycles -= 1;
    goto blk_0c0963ee;
}
blk_0c0963ee: {
    pc=0x0c0963eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963eeu) != 0x24c2u) goto yield;
    WRITE_L(r4, r12);
    cycles -= 1;
    goto blk_0c0963f0;
}
blk_0c0963f0: {
    pc=0x0c0963f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0963f0u) != 0x24c6u) goto yield;
    r4 -= 4; WRITE_L(r4, r12);
    cycles -= 1;
    goto blk_0c0963f2;
}
blk_0c0963f2: {
    pc=0x0c0963f2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0963f2u) != 0xaf9fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0963f4u) != 0x24c6u) goto yield;
    r4 -= 4; WRITE_L(r4, r12);
    cycles -= 3;
    pc=0x0c096334u; goto done;
}
blk_0c09644e: {
    pc=0x0c09644eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09644eu) != 0x1e06u) goto yield;
    WRITE_L(r14 + 0x18, r0);
    cycles -= 1;
    goto blk_0c096450;
}
blk_0c096450: {
    pc=0x0c096450u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096450u) != 0x6500u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r0);
    cycles -= 1;
    goto blk_0c096452;
}
blk_0c096452: {
    pc=0x0c096452u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096452u) != 0x6033u) goto yield;
    r0 = r3;
    cycles -= 1;
    goto blk_0c096454;
}
blk_0c096454: {
    pc=0x0c096454u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096454u) != 0x300cu) goto yield;
    r0 += r0;
    cycles -= 1;
    goto blk_0c096456;
}
blk_0c096456: {
    pc=0x0c096456u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096456u) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c096458;
}
blk_0c096458: {
    pc=0x0c096458u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096458u) != 0x305cu) goto yield;
    r0 += r5;
    cycles -= 1;
    goto blk_0c09645a;
}
blk_0c09645a: {
    pc=0x0c09645au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09645au) != 0x4008u) goto yield;
    r0 <<= 2;
    cycles -= 1;
    goto blk_0c09645c;
}
blk_0c09645c: {
    pc=0x0c09645cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09645cu) != 0x00eeu) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r14)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r0 + r14);
    cycles -= 1;
    goto blk_0c09645e;
}
blk_0c09645e: {
    pc=0x0c09645eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09645eu) != 0xd42eu) goto yield;
    if (!((uint32_t)(0x0c096518)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096518)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096518)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c096518);
    cycles -= 1;
    goto blk_0c096460;
}
blk_0c096460: {
    pc=0x0c096460u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096460u) != 0x084cu) goto yield;
    r8 = (int32_t)(int8_t)READ_B(r0 + r4);
    cycles -= 1;
    goto blk_0c096462;
}
blk_0c096462: {
    pc=0x0c096462u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096462u) != 0x6a8cu) goto yield;
    r10 = (uint8_t)r8;
    cycles -= 1;
    goto blk_0c096464;
}
blk_0c096464: {
    pc=0x0c096464u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096464u) != 0x19a3u) goto yield;
    WRITE_L(r9 + 0xc, r10);
    cycles -= 1;
    goto blk_0c096466;
}
blk_0c096466: {
    pc=0x0c096466u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096466u) != 0xe410u) goto yield;
    r4 = 16;
    cycles -= 1;
    goto blk_0c096468;
}
blk_0c096468: {
    pc=0x0c096468u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096468u) != 0x57e6u) goto yield;
    if (!((uint32_t)(r14 + 0x18)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x18)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x18)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r14 + 0x18);
    cycles -= 1;
    goto blk_0c09646a;
}
blk_0c09646a: {
    pc=0x0c09646au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09646au) != 0xda2cu) goto yield;
    if (!((uint32_t)(0x0c09651c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09651c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09651c)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c09651c);
    cycles -= 1;
    goto blk_0c09646c;
}
blk_0c09646c: {
    pc=0x0c09646cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09646cu) != 0x77fbu) goto yield;
    r7 += -5;
    cycles -= 1;
    goto blk_0c09646e;
}
blk_0c09646e: {
    pc=0x0c09646eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09646eu) != 0x6875u) goto yield;
    r8 = (int32_t)(int16_t)READ_W(r7); r7 += 2;
    cycles -= 1;
    goto blk_0c096470;
}
blk_0c096470: {
    pc=0x0c096470u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096470u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096472u) != 0x1e76u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c096474u;
    WRITE_L(r14 + 0x18, r7);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0966ae: {
    pc=0x0c0966aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966aeu) != 0x6340u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c0966b0;
}
blk_0c0966b0: {
    pc=0x0c0966b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966b0u) != 0x2338u) goto yield;
    t = (r3 & r3) == 0;
    cycles -= 1;
    goto blk_0c0966b2;
}
blk_0c0966b2: {
    pc=0x0c0966b2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0966b2u) != 0x8d1cu) goto yield;
    if (mmpork_hot_ext_op(0x0c0966b4u) != 0xe578u) goto yield;
    const int taken = (t) != 0;
    r5 = 120;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0966ee; }
    goto blk_0c0966b6;
}
blk_0c0966b6: {
    pc=0x0c0966b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966b6u) != 0xd518u) goto yield;
    if (!((uint32_t)(0x0c096718)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096718)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096718)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c096718);
    cycles -= 1;
    goto blk_0c0966b8;
}
blk_0c0966b8: {
    pc=0x0c0966b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966b8u) != 0xe300u) goto yield;
    r3 = 0;
    cycles -= 1;
    goto blk_0c0966ba;
}
blk_0c0966ba: {
    pc=0x0c0966bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966bau) != 0x9726u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c09670a);
    cycles -= 1;
    goto blk_0c0966bc;
}
blk_0c0966bc: {
    pc=0x0c0966bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966bcu) != 0xe4f0u) goto yield;
    r4 = -16;
    cycles -= 1;
    goto blk_0c0966be;
}
blk_0c0966be: {
    pc=0x0c0966beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966beu) != 0xd217u) goto yield;
    if (!((uint32_t)(0x0c09671c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c09671c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c09671c)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c09671c);
    cycles -= 1;
    pc=0x0c0966c0u; goto done;
}
blk_0c0966ee: {
    pc=0x0c0966eeu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0966eeu) != 0x0857u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r5 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0966f0;
}
blk_0c0966f0: {
    pc=0x0c0966f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966f0u) != 0xd00bu) goto yield;
    if (!((uint32_t)(0x0c096720)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096720)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096720)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c096720);
    cycles -= 1;
    goto blk_0c0966f2;
}
blk_0c0966f2: {
    pc=0x0c0966f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966f2u) != 0xe304u) goto yield;
    r3 = 4;
    cycles -= 1;
    goto blk_0c0966f4;
}
blk_0c0966f4: {
    pc=0x0c0966f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966f4u) != 0x041au) goto yield;
    r4 = macl;
    cycles -= 1;
    goto blk_0c0966f6;
}
blk_0c0966f6: {
    pc=0x0c0966f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966f6u) != 0x024cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r4);
    cycles -= 1;
    goto blk_0c0966f8;
}
blk_0c0966f8: {
    pc=0x0c0966f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0966f8u) != 0x3236u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r3);
    cycles -= 1;
    goto blk_0c0966fa;
}
blk_0c0966fa: {
    pc=0x0c0966fau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0966fau) != 0x8929u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c096750u; goto done; }
    pc=0x0c0966fcu; goto done;
}
blk_0c096778: {
    pc=0x0c096778u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096778u) != 0x338cu) goto yield;
    r3 += r8;
    cycles -= 1;
    goto blk_0c09677a;
}
blk_0c09677a: {
    pc=0x0c09677au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09677au) != 0x435cu) goto yield;
    { uint32_t shift=r5 & 31; r3=((int32_t)r5>=0) ? (r3 << shift) : (shift ? ((uint32_t)((int32_t)r3 >> (32-shift))) : ((uint32_t)((int32_t)r3 >> 31))); }
    cycles -= 1;
    goto blk_0c09677c;
}
blk_0c09677c: {
    pc=0x0c09677cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09677cu) != 0x94b9u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0968f2);
    cycles -= 1;
    goto blk_0c09677e;
}
blk_0c09677e: {
    pc=0x0c09677eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09677eu) != 0x334cu) goto yield;
    r3 += r4;
    cycles -= 1;
    goto blk_0c096780;
}
blk_0c096780: {
    pc=0x0c096780u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096780u) != 0xafe6u) goto yield;
    if (mmpork_hot_ext_op(0x0c096782u) != 0x2631u) goto yield;
    WRITE_W(r6, (uint16_t)r3);
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c09679c: {
    pc=0x0c09679cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09679cu) != 0x2a0bu) goto yield;
    r10 |= r0;
    cycles -= 1;
    goto blk_0c09679e;
}
blk_0c09679e: {
    pc=0x0c09679eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09679eu) != 0x23a1u) goto yield;
    WRITE_W(r3, (uint16_t)r10);
    cycles -= 1;
    goto blk_0c0967a0;
}
blk_0c0967a0: {
    pc=0x0c0967a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0967a0u) != 0x2720u) goto yield;
    WRITE_B(r7, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c0967a2;
}
blk_0c0967a2: {
    pc=0x0c0967a2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0967a2u) != 0xafd5u) goto yield;
    if (mmpork_hot_ext_op(0x0c0967a4u) != 0x2560u) goto yield;
    WRITE_B(r5, (uint8_t)r6);
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096840: {
    pc=0x0c096840u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096840u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c096842;
}
blk_0c096842: {
    pc=0x0c096842u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096842u) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096844;
}
blk_0c096844: {
    pc=0x0c096844u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096844u) != 0xd02cu) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0968f8);
    cycles -= 1;
    goto blk_0c096846;
}
blk_0c096846: {
    pc=0x0c096846u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096846u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c096848;
}
blk_0c096848: {
    pc=0x0c096848u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096848u) != 0x320cu) goto yield;
    r2 += r0;
    cycles -= 1;
    goto blk_0c09684a;
}
blk_0c09684a: {
    pc=0x0c09684au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09684au) != 0x6823u) goto yield;
    r8 = r2;
    cycles -= 1;
    goto blk_0c09684c;
}
blk_0c09684c: {
    pc=0x0c09684cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09684cu) != 0x7260u) goto yield;
    r2 += 96;
    cycles -= 1;
    goto blk_0c09684e;
}
blk_0c09684e: {
    pc=0x0c09684eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09684eu) != 0x785eu) goto yield;
    r8 += 94;
    cycles -= 1;
    goto blk_0c096850;
}
blk_0c096850: {
    pc=0x0c096850u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096850u) != 0x6021u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c096852;
}
blk_0c096852: {
    pc=0x0c096852u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096852u) != 0x6381u) goto yield;
    r3 = (int32_t)(int16_t)READ_W(r8);
    cycles -= 1;
    goto blk_0c096854;
}
blk_0c096854: {
    pc=0x0c096854u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096854u) != 0xc903u) goto yield;
    r0 &= 0x03;
    cycles -= 1;
    goto blk_0c096856;
}
blk_0c096856: {
    pc=0x0c096856u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096856u) != 0x203bu) goto yield;
    r0 |= r3;
    cycles -= 1;
    goto blk_0c096858;
}
blk_0c096858: {
    pc=0x0c096858u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096858u) != 0x2801u) goto yield;
    WRITE_W(r8, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c09685a;
}
blk_0c09685a: {
    pc=0x0c09685au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09685au) != 0x7215u) goto yield;
    r2 += 21;
    cycles -= 1;
    goto blk_0c09685c;
}
blk_0c09685c: {
    pc=0x0c09685cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09685cu) != 0xafcbu) goto yield;
    if (mmpork_hot_ext_op(0x0c09685eu) != 0x6120u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 3;
    pc=0x0c0967f6u; goto done;
}
blk_0c096860: {
    pc=0x0c096860u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096860u) != 0xe678u) goto yield;
    r6 = 120;
    cycles -= 1;
    goto blk_0c096862;
}
blk_0c096862: {
    pc=0x0c096862u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096862u) != 0x0867u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r6 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096864;
}
blk_0c096864: {
    pc=0x0c096864u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096864u) != 0xd724u) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0968f8);
    cycles -= 1;
    goto blk_0c096866;
}
blk_0c096866: {
    pc=0x0c096866u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096866u) != 0xe40eu) goto yield;
    r4 = 14;
    cycles -= 1;
    goto blk_0c096868;
}
blk_0c096868: {
    pc=0x0c096868u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096868u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c09686a;
}
blk_0c09686a: {
    pc=0x0c09686au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09686au) != 0x337cu) goto yield;
    r3 += r7;
    cycles -= 1;
    goto blk_0c09686c;
}
blk_0c09686c: {
    pc=0x0c09686cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09686cu) != 0x6733u) goto yield;
    r7 = r3;
    cycles -= 1;
    goto blk_0c09686e;
}
blk_0c09686e: {
    pc=0x0c09686eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09686eu) != 0x7776u) goto yield;
    r7 += 118;
    cycles -= 1;
    goto blk_0c096870;
}
blk_0c096870: {
    pc=0x0c096870u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096870u) != 0x6970u) goto yield;
    r9 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c096872;
}
blk_0c096872: {
    pc=0x0c096872u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096872u) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c096874;
}
blk_0c096874: {
    pc=0x0c096874u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096874u) != 0x659cu) goto yield;
    r5 = (uint8_t)r9;
    cycles -= 1;
    goto blk_0c096876;
}
blk_0c096876: {
    pc=0x0c096876u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096876u) != 0x3546u) goto yield;
    t = ((uint32_t)r5 > (uint32_t)r4);
    cycles -= 1;
    goto blk_0c096878;
}
blk_0c096878: {
    pc=0x0c096878u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096878u) != 0x8fbfu) goto yield;
    if (mmpork_hot_ext_op(0x0c09687au) != 0x2790u) goto yield;
    const int taken = (!t) != 0;
    WRITE_B(r7, (uint8_t)r9);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0967fau; goto done; }
    goto blk_0c09687c;
}
blk_0c09687c: {
    pc=0x0c09687cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09687cu) != 0x6233u) goto yield;
    r2 = r3;
    cycles -= 1;
    goto blk_0c09687e;
}
blk_0c09687e: {
    pc=0x0c09687eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09687eu) != 0x7360u) goto yield;
    r3 += 96;
    cycles -= 1;
    goto blk_0c096880;
}
blk_0c096880: {
    pc=0x0c096880u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096880u) != 0xea00u) goto yield;
    r10 = 0;
    cycles -= 1;
    goto blk_0c096882;
}
blk_0c096882: {
    pc=0x0c096882u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096882u) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096884;
}
blk_0c096884: {
    pc=0x0c096884u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096884u) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c096886;
}
blk_0c096886: {
    pc=0x0c096886u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096886u) != 0x27a0u) goto yield;
    WRITE_B(r7, (uint8_t)r10);
    cycles -= 1;
    goto blk_0c096888;
}
blk_0c096888: {
    pc=0x0c096888u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096888u) != 0xc90cu) goto yield;
    r0 &= 0x0c;
    cycles -= 1;
    goto blk_0c09688a;
}
blk_0c09688a: {
    pc=0x0c09688au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09688au) != 0x6921u) goto yield;
    r9 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c09688c;
}
blk_0c09688c: {
    pc=0x0c09688cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09688cu) != 0x209bu) goto yield;
    r0 |= r9;
    cycles -= 1;
    goto blk_0c09688e;
}
blk_0c09688e: {
    pc=0x0c09688eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09688eu) != 0x2201u) goto yield;
    WRITE_W(r2, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c096890;
}
blk_0c096890: {
    pc=0x0c096890u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096890u) != 0xafe4u) goto yield;
    if (mmpork_hot_ext_op(0x0c096892u) != 0x7217u) goto yield;
    r2 += 23;
    cycles -= 3;
    goto blk_0c09685c;
}
blk_0c0968a0: {
    pc=0x0c0968a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968a0u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c0968a2;
}
blk_0c0968a2: {
    pc=0x0c0968a2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0968a2u) != 0x0837u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0968a4;
}
blk_0c0968a4: {
    pc=0x0c0968a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968a4u) != 0xd414u) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c0968f8);
    cycles -= 1;
    goto blk_0c0968a6;
}
blk_0c0968a6: {
    pc=0x0c0968a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968a6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0968a8;
}
blk_0c0968a8: {
    pc=0x0c0968a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968a8u) != 0x334cu) goto yield;
    r3 += r4;
    cycles -= 1;
    goto blk_0c0968aa;
}
blk_0c0968aa: {
    pc=0x0c0968aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968aau) != 0x6733u) goto yield;
    r7 = r3;
    cycles -= 1;
    goto blk_0c0968ac;
}
blk_0c0968ac: {
    pc=0x0c0968acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968acu) != 0x7776u) goto yield;
    r7 += 118;
    cycles -= 1;
    goto blk_0c0968ae;
}
blk_0c0968ae: {
    pc=0x0c0968aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968aeu) != 0x6270u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    goto blk_0c0968b0;
}
blk_0c0968b0: {
    pc=0x0c0968b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968b0u) != 0xe80eu) goto yield;
    r8 = 14;
    cycles -= 1;
    goto blk_0c0968b2;
}
blk_0c0968b2: {
    pc=0x0c0968b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968b2u) != 0x7201u) goto yield;
    r2 += 1;
    cycles -= 1;
    goto blk_0c0968b4;
}
blk_0c0968b4: {
    pc=0x0c0968b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968b4u) != 0x602cu) goto yield;
    r0 = (uint8_t)r2;
    cycles -= 1;
    goto blk_0c0968b6;
}
blk_0c0968b6: {
    pc=0x0c0968b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968b6u) != 0x3086u) goto yield;
    t = ((uint32_t)r0 > (uint32_t)r8);
    cycles -= 1;
    goto blk_0c0968b8;
}
blk_0c0968b8: {
    pc=0x0c0968b8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0968b8u) != 0x8f9fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0968bau) != 0x2720u) goto yield;
    const int taken = (!t) != 0;
    WRITE_B(r7, (uint8_t)r2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0967fau; goto done; }
    goto blk_0c0968bc;
}
blk_0c0968bc: {
    pc=0x0c0968bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968bcu) != 0x6233u) goto yield;
    r2 = r3;
    cycles -= 1;
    goto blk_0c0968be;
}
blk_0c0968be: {
    pc=0x0c0968beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968beu) != 0x7360u) goto yield;
    r3 += 96;
    cycles -= 1;
    goto blk_0c0968c0;
}
blk_0c0968c0: {
    pc=0x0c0968c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968c0u) != 0xe500u) goto yield;
    r5 = 0;
    cycles -= 1;
    goto blk_0c0968c2;
}
blk_0c0968c2: {
    pc=0x0c0968c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968c2u) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c0968c4;
}
blk_0c0968c4: {
    pc=0x0c0968c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968c4u) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c0968c6;
}
blk_0c0968c6: {
    pc=0x0c0968c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968c6u) != 0x2750u) goto yield;
    WRITE_B(r7, (uint8_t)r5);
    cycles -= 1;
    goto blk_0c0968c8;
}
blk_0c0968c8: {
    pc=0x0c0968c8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0968c8u) != 0xafdfu) goto yield;
    if (mmpork_hot_ext_op(0x0c0968cau) != 0xc930u) goto yield;
    r0 &= 0x30;
    cycles -= 3;
    goto blk_0c09688a;
}
blk_0c0968d0: {
    pc=0x0c0968d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968d0u) != 0xe678u) goto yield;
    r6 = 120;
    cycles -= 1;
    goto blk_0c0968d2;
}
blk_0c0968d2: {
    pc=0x0c0968d2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0968d2u) != 0x0867u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r6 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c0968d4;
}
blk_0c0968d4: {
    pc=0x0c0968d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968d4u) != 0xd708u) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0968f8)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0968f8);
    cycles -= 1;
    goto blk_0c0968d6;
}
blk_0c0968d6: {
    pc=0x0c0968d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968d6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    pc=0x0c0968d8u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0968d8(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0968d8u: goto blk_0c0968d8;
    case 0x0c0968dau: goto blk_0c0968da;
    case 0x0c0968dcu: goto blk_0c0968dc;
    case 0x0c0968deu: goto blk_0c0968de;
    case 0x0c0968e0u: goto blk_0c0968e0;
    case 0x0c0968e2u: goto blk_0c0968e2;
    case 0x0c0968e6u: goto blk_0c0968e6;
    case 0x0c0968e8u: goto blk_0c0968e8;
    case 0x0c0968eau: goto blk_0c0968ea;
    case 0x0c0968ecu: goto blk_0c0968ec;
    case 0x0c096910u: goto blk_0c096910;
    case 0x0c096912u: goto blk_0c096912;
    case 0x0c096914u: goto blk_0c096914;
    case 0x0c096916u: goto blk_0c096916;
    case 0x0c096918u: goto blk_0c096918;
    case 0x0c09691au: goto blk_0c09691a;
    case 0x0c09691cu: goto blk_0c09691c;
    case 0x0c09691eu: goto blk_0c09691e;
    case 0x0c096920u: goto blk_0c096920;
    case 0x0c096922u: goto blk_0c096922;
    case 0x0c096924u: goto blk_0c096924;
    case 0x0c096926u: goto blk_0c096926;
    case 0x0c09692au: goto blk_0c09692a;
    case 0x0c09692eu: goto blk_0c09692e;
    case 0x0c096930u: goto blk_0c096930;
    case 0x0c096932u: goto blk_0c096932;
    case 0x0c096934u: goto blk_0c096934;
    case 0x0c096936u: goto blk_0c096936;
    case 0x0c096938u: goto blk_0c096938;
    case 0x0c09693au: goto blk_0c09693a;
    case 0x0c09693cu: goto blk_0c09693c;
    case 0x0c096990u: goto blk_0c096990;
    case 0x0c0969acu: goto blk_0c0969ac;
    case 0x0c0969aeu: goto blk_0c0969ae;
    case 0x0c0969b0u: goto blk_0c0969b0;
    case 0x0c096a10u: goto blk_0c096a10;
    case 0x0c096a14u: goto blk_0c096a14;
    case 0x0c096a16u: goto blk_0c096a16;
    case 0x0c096a1au: goto blk_0c096a1a;
    case 0x0c096a1cu: goto blk_0c096a1c;
    case 0x0c096a1eu: goto blk_0c096a1e;
    case 0x0c096a20u: goto blk_0c096a20;
    case 0x0c096a22u: goto blk_0c096a22;
    case 0x0c096a24u: goto blk_0c096a24;
    case 0x0c096a26u: goto blk_0c096a26;
    case 0x0c096a2au: goto blk_0c096a2a;
    case 0x0c096a2cu: goto blk_0c096a2c;
    case 0x0c096a2eu: goto blk_0c096a2e;
    case 0x0c096a30u: goto blk_0c096a30;
    case 0x0c096a32u: goto blk_0c096a32;
    case 0x0c096a34u: goto blk_0c096a34;
    case 0x0c096a36u: goto blk_0c096a36;
    case 0x0c096a38u: goto blk_0c096a38;
    case 0x0c096a3cu: goto blk_0c096a3c;
    case 0x0c096a3eu: goto blk_0c096a3e;
    case 0x0c096a40u: goto blk_0c096a40;
    case 0x0c096a42u: goto blk_0c096a42;
    case 0x0c096a44u: goto blk_0c096a44;
    case 0x0c096a46u: goto blk_0c096a46;
    case 0x0c096a48u: goto blk_0c096a48;
    case 0x0c096a4au: goto blk_0c096a4a;
    case 0x0c096a4cu: goto blk_0c096a4c;
    case 0x0c096a4eu: goto blk_0c096a4e;
    case 0x0c096a50u: goto blk_0c096a50;
    case 0x0c096a52u: goto blk_0c096a52;
    case 0x0c096a60u: goto blk_0c096a60;
    case 0x0c096a62u: goto blk_0c096a62;
    case 0x0c096a64u: goto blk_0c096a64;
    case 0x0c096a66u: goto blk_0c096a66;
    case 0x0c096a68u: goto blk_0c096a68;
    case 0x0c096a6au: goto blk_0c096a6a;
    case 0x0c096a6cu: goto blk_0c096a6c;
    case 0x0c096a6eu: goto blk_0c096a6e;
    case 0x0c096a70u: goto blk_0c096a70;
    case 0x0c096a72u: goto blk_0c096a72;
    case 0x0c096a74u: goto blk_0c096a74;
    case 0x0c096a76u: goto blk_0c096a76;
    case 0x0c096a78u: goto blk_0c096a78;
    case 0x0c096a7au: goto blk_0c096a7a;
    case 0x0c096a7cu: goto blk_0c096a7c;
    case 0x0c096a7eu: goto blk_0c096a7e;
    case 0x0c096a80u: goto blk_0c096a80;
    case 0x0c096a82u: goto blk_0c096a82;
    case 0x0c096a84u: goto blk_0c096a84;
    case 0x0c096a86u: goto blk_0c096a86;
    case 0x0c096a88u: goto blk_0c096a88;
    case 0x0c096a90u: goto blk_0c096a90;
    case 0x0c096a92u: goto blk_0c096a92;
    case 0x0c096a94u: goto blk_0c096a94;
    case 0x0c096a96u: goto blk_0c096a96;
    case 0x0c096a98u: goto blk_0c096a98;
    case 0x0c096a9au: goto blk_0c096a9a;
    case 0x0c096a9cu: goto blk_0c096a9c;
    case 0x0c096a9eu: goto blk_0c096a9e;
    case 0x0c096aa0u: goto blk_0c096aa0;
    case 0x0c096aa4u: goto blk_0c096aa4;
    case 0x0c096aa6u: goto blk_0c096aa6;
    case 0x0c096aa8u: goto blk_0c096aa8;
    case 0x0c096aaau: goto blk_0c096aaa;
    case 0x0c096aacu: goto blk_0c096aac;
    case 0x0c096aaeu: goto blk_0c096aae;
    case 0x0c096ab0u: goto blk_0c096ab0;
    case 0x0c096ab4u: goto blk_0c096ab4;
    case 0x0c096ab6u: goto blk_0c096ab6;
    case 0x0c096ab8u: goto blk_0c096ab8;
    case 0x0c096abau: goto blk_0c096aba;
    case 0x0c096abcu: goto blk_0c096abc;
    case 0x0c096abeu: goto blk_0c096abe;
    case 0x0c096ac0u: goto blk_0c096ac0;
    case 0x0c096ad0u: goto blk_0c096ad0;
    case 0x0c096ad2u: goto blk_0c096ad2;
    case 0x0c096ad4u: goto blk_0c096ad4;
    case 0x0c096ad6u: goto blk_0c096ad6;
    case 0x0c096ad8u: goto blk_0c096ad8;
    case 0x0c096adau: goto blk_0c096ada;
    case 0x0c096adcu: goto blk_0c096adc;
    case 0x0c096adeu: goto blk_0c096ade;
    case 0x0c096b00u: goto blk_0c096b00;
    case 0x0c096b02u: goto blk_0c096b02;
    case 0x0c096b04u: goto blk_0c096b04;
    case 0x0c096b06u: goto blk_0c096b06;
    case 0x0c096b08u: goto blk_0c096b08;
    case 0x0c096b0cu: goto blk_0c096b0c;
    case 0x0c096b10u: goto blk_0c096b10;
    case 0x0c096b12u: goto blk_0c096b12;
    case 0x0c096b14u: goto blk_0c096b14;
    case 0x0c096b16u: goto blk_0c096b16;
    case 0x0c096b18u: goto blk_0c096b18;
    default: goto done;
    }
blk_0c0968d8: {
    pc=0x0c0968d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968d8u) != 0x337cu) goto yield;
    r3 += r7;
    cycles -= 1;
    goto blk_0c0968da;
}
blk_0c0968da: {
    pc=0x0c0968dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968dau) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c0968dc;
}
blk_0c0968dc: {
    pc=0x0c0968dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968dcu) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c0968de;
}
blk_0c0968de: {
    pc=0x0c0968deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968deu) != 0xc93fu) goto yield;
    r0 &= 0x3f;
    cycles -= 1;
    goto blk_0c0968e0;
}
blk_0c0968e0: {
    pc=0x0c0968e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968e0u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0968e2;
}
blk_0c0968e2: {
    pc=0x0c0968e2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0968e2u) != 0x8f55u) goto yield;
    if (mmpork_hot_ext_op(0x0c0968e4u) != 0x73a2u) goto yield;
    const int taken = (!t) != 0;
    r3 += -94;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096990; }
    goto blk_0c0968e6;
}
blk_0c0968e6: {
    pc=0x0c0968e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968e6u) != 0x6233u) goto yield;
    r2 = r3;
    cycles -= 1;
    goto blk_0c0968e8;
}
blk_0c0968e8: {
    pc=0x0c0968e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968e8u) != 0x7375u) goto yield;
    r3 += 117;
    cycles -= 1;
    goto blk_0c0968ea;
}
blk_0c0968ea: {
    pc=0x0c0968eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0968eau) != 0x2300u) goto yield;
    WRITE_B(r3, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0968ec;
}
blk_0c0968ec: {
    pc=0x0c0968ecu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0968ecu) != 0xafb6u) goto yield;
    if (mmpork_hot_ext_op(0x0c0968eeu) != 0x7274u) goto yield;
    r2 += 116;
    cycles -= 3;
    pc=0x0c09685cu; goto done;
}
blk_0c096910: {
    pc=0x0c096910u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096910u) != 0xe078u) goto yield;
    r0 = 120;
    cycles -= 1;
    goto blk_0c096912;
}
blk_0c096912: {
    pc=0x0c096912u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096912u) != 0x0807u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096914;
}
blk_0c096914: {
    pc=0x0c096914u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096914u) != 0xda74u) goto yield;
    if (!((uint32_t)(0x0c096ae8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096ae8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096ae8)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c096ae8);
    cycles -= 1;
    goto blk_0c096916;
}
blk_0c096916: {
    pc=0x0c096916u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096916u) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c096918;
}
blk_0c096918: {
    pc=0x0c096918u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096918u) != 0x36acu) goto yield;
    r6 += r10;
    cycles -= 1;
    goto blk_0c09691a;
}
blk_0c09691a: {
    pc=0x0c09691au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09691au) != 0x6263u) goto yield;
    r2 = r6;
    cycles -= 1;
    goto blk_0c09691c;
}
blk_0c09691c: {
    pc=0x0c09691cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09691cu) != 0x7275u) goto yield;
    r2 += 117;
    cycles -= 1;
    goto blk_0c09691e;
}
blk_0c09691e: {
    pc=0x0c09691eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09691eu) != 0x6320u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 1;
    goto blk_0c096920;
}
blk_0c096920: {
    pc=0x0c096920u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096920u) != 0x6763u) goto yield;
    r7 = r6;
    cycles -= 1;
    goto blk_0c096922;
}
blk_0c096922: {
    pc=0x0c096922u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096922u) != 0x613eu) goto yield;
    r1 = (int32_t)(int8_t)r3;
    cycles -= 1;
    goto blk_0c096924;
}
blk_0c096924: {
    pc=0x0c096924u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096924u) != 0x2118u) goto yield;
    t = (r1 & r1) == 0;
    cycles -= 1;
    goto blk_0c096926;
}
blk_0c096926: {
    pc=0x0c096926u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096926u) != 0x8d02u) goto yield;
    if (mmpork_hot_ext_op(0x0c096928u) != 0x7774u) goto yield;
    const int taken = (t) != 0;
    r7 += 116;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c09692e; }
    goto blk_0c09692a;
}
blk_0c09692a: {
    pc=0x0c09692au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09692au) != 0xaf6au) goto yield;
    if (mmpork_hot_ext_op(0x0c09692cu) != 0x6013u) goto yield;
    r0 = r1;
    cycles -= 3;
    pc=0x0c096802u; goto done;
}
blk_0c09692e: {
    pc=0x0c09692eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c09692eu) != 0x6763u) goto yield;
    r7 = r6;
    cycles -= 1;
    goto blk_0c096930;
}
blk_0c096930: {
    pc=0x0c096930u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096930u) != 0x775eu) goto yield;
    r7 += 94;
    cycles -= 1;
    goto blk_0c096932;
}
blk_0c096932: {
    pc=0x0c096932u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096932u) != 0x6071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096934;
}
blk_0c096934: {
    pc=0x0c096934u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096934u) != 0x98d5u) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c096ae2);
    cycles -= 1;
    goto blk_0c096936;
}
blk_0c096936: {
    pc=0x0c096936u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096936u) != 0x2088u) goto yield;
    t = (r0 & r8) == 0;
    cycles -= 1;
    goto blk_0c096938;
}
blk_0c096938: {
    pc=0x0c096938u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096938u) != 0x8b2au) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096990; }
    goto blk_0c09693a;
}
blk_0c09693a: {
    pc=0x0c09693au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09693au) != 0xcbc0u) goto yield;
    r0 |= 0xc0;
    cycles -= 3;
    goto blk_0c09693c;
}
blk_0c09693c: {
    pc=0x0c09693cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c09693cu) != 0xaf5au) goto yield;
    if (mmpork_hot_ext_op(0x0c09693eu) != 0x2701u) goto yield;
    WRITE_W(r7, (uint16_t)r0);
    cycles -= 3;
    pc=0x0c0967f4u; goto done;
}
blk_0c096990: {
    pc=0x0c096990u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096990u) != 0xaedeu) goto yield;
    if (mmpork_hot_ext_op(0x0c096992u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c0969ac: {
    pc=0x0c0969acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0969acu) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c0969ae;
}
blk_0c0969ae: {
    pc=0x0c0969aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0969aeu) != 0x2610u) goto yield;
    WRITE_B(r6, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c0969b0;
}
blk_0c0969b0: {
    pc=0x0c0969b0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0969b0u) != 0xaeceu) goto yield;
    if (mmpork_hot_ext_op(0x0c0969b2u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096a10: {
    pc=0x0c096a10u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a10u) != 0xa076u) goto yield;
    if (mmpork_hot_ext_op(0x0c096a12u) != 0x6973u) goto yield;
    r9 = r7;
    cycles -= 3;
    goto blk_0c096b00;
}
blk_0c096a14: {
    pc=0x0c096a14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a14u) != 0x3687u) goto yield;
    t = ((int32_t)r6 > (int32_t)r8);
    cycles -= 1;
    goto blk_0c096a16;
}
blk_0c096a16: {
    pc=0x0c096a16u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a16u) != 0x8d3bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096a18u) != 0x2668u) goto yield;
    const int taken = (t) != 0;
    t = (r6 & r6) == 0;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096a90; }
    goto blk_0c096a1a;
}
blk_0c096a1a: {
    pc=0x0c096a1au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a1au) != 0x8bc9u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0969b0; }
    goto blk_0c096a1c;
}
blk_0c096a1c: {
    pc=0x0c096a1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a1cu) != 0x6873u) goto yield;
    r8 = r7;
    cycles -= 1;
    goto blk_0c096a1e;
}
blk_0c096a1e: {
    pc=0x0c096a1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a1eu) != 0x7875u) goto yield;
    r8 += 117;
    cycles -= 1;
    goto blk_0c096a20;
}
blk_0c096a20: {
    pc=0x0c096a20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a20u) != 0x6980u) goto yield;
    r9 = (int32_t)(int8_t)READ_B(r8);
    cycles -= 1;
    goto blk_0c096a22;
}
blk_0c096a22: {
    pc=0x0c096a22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a22u) != 0x609eu) goto yield;
    r0 = (int32_t)(int8_t)r9;
    cycles -= 1;
    goto blk_0c096a24;
}
blk_0c096a24: {
    pc=0x0c096a24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a24u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096a26;
}
blk_0c096a26: {
    pc=0x0c096a26u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a26u) != 0x8d1bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096a28u) != 0x8801u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 1);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096a60; }
    goto blk_0c096a2a;
}
blk_0c096a2a: {
    pc=0x0c096a2au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a2au) != 0x8bc1u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0969b0; }
    goto blk_0c096a2c;
}
blk_0c096a2c: {
    pc=0x0c096a2cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a2cu) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c096a2e;
}
blk_0c096a2e: {
    pc=0x0c096a2eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a2eu) != 0x7248u) goto yield;
    r2 += 72;
    cycles -= 1;
    goto blk_0c096a30;
}
blk_0c096a30: {
    pc=0x0c096a30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a30u) != 0x6a22u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r2);
    cycles -= 1;
    goto blk_0c096a32;
}
blk_0c096a32: {
    pc=0x0c096a32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a32u) != 0x9958u) goto yield;
    r9 = (int32_t)(int16_t)READ_W_PC(0x0c096ae6);
    cycles -= 1;
    goto blk_0c096a34;
}
blk_0c096a34: {
    pc=0x0c096a34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a34u) != 0x7a10u) goto yield;
    r10 += 16;
    cycles -= 1;
    goto blk_0c096a36;
}
blk_0c096a36: {
    pc=0x0c096a36u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a36u) != 0x3a97u) goto yield;
    t = ((int32_t)r10 > (int32_t)r9);
    cycles -= 1;
    goto blk_0c096a38;
}
blk_0c096a38: {
    pc=0x0c096a38u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a38u) != 0x8fbau) goto yield;
    if (mmpork_hot_ext_op(0x0c096a3au) != 0x22a2u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r2, r10);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0969b0; }
    goto blk_0c096a3c;
}
blk_0c096a3c: {
    pc=0x0c096a3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a3cu) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c096a3e;
}
blk_0c096a3e: {
    pc=0x0c096a3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a3eu) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c096a40;
}
blk_0c096a40: {
    pc=0x0c096a40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a40u) != 0x2760u) goto yield;
    WRITE_B(r7, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c096a42;
}
blk_0c096a42: {
    pc=0x0c096a42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a42u) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096a44;
}
blk_0c096a44: {
    pc=0x0c096a44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a44u) != 0xe7bfu) goto yield;
    r7 = -65;
    cycles -= 1;
    goto blk_0c096a46;
}
blk_0c096a46: {
    pc=0x0c096a46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a46u) != 0x2709u) goto yield;
    r7 &= r0;
    cycles -= 1;
    goto blk_0c096a48;
}
blk_0c096a48: {
    pc=0x0c096a48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a48u) != 0x2371u) goto yield;
    WRITE_W(r3, (uint16_t)r7);
    cycles -= 1;
    goto blk_0c096a4a;
}
blk_0c096a4a: {
    pc=0x0c096a4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a4au) != 0x2860u) goto yield;
    WRITE_B(r8, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c096a4c;
}
blk_0c096a4c: {
    pc=0x0c096a4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a4cu) != 0x6353u) goto yield;
    r3 = r5;
    cycles -= 1;
    goto blk_0c096a4e;
}
blk_0c096a4e: {
    pc=0x0c096a4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a4eu) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c096a50;
}
blk_0c096a50: {
    pc=0x0c096a50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a50u) != 0x2430u) goto yield;
    WRITE_B(r4, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c096a52;
}
blk_0c096a52: {
    pc=0x0c096a52u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a52u) != 0xae7du) goto yield;
    if (mmpork_hot_ext_op(0x0c096a54u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096a60: {
    pc=0x0c096a60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a60u) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c096a62;
}
blk_0c096a62: {
    pc=0x0c096a62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a62u) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096a64;
}
blk_0c096a64: {
    pc=0x0c096a64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a64u) != 0xc940u) goto yield;
    r0 &= 0x40;
    cycles -= 1;
    goto blk_0c096a66;
}
blk_0c096a66: {
    pc=0x0c096a66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a66u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096a68;
}
blk_0c096a68: {
    pc=0x0c096a68u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a68u) != 0x89f3u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096a52; }
    goto blk_0c096a6a;
}
blk_0c096a6a: {
    pc=0x0c096a6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a6au) != 0x6572u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r7);
    cycles -= 1;
    goto blk_0c096a6c;
}
blk_0c096a6c: {
    pc=0x0c096a6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a6cu) != 0xe407u) goto yield;
    r4 = 7;
    cycles -= 1;
    goto blk_0c096a6e;
}
blk_0c096a6e: {
    pc=0x0c096a6eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a6eu) != 0xd121u) goto yield;
    if (!((uint32_t)(0x0c096af4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096af4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096af4)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c096af4);
    cycles -= 1;
    goto blk_0c096a70;
}
blk_0c096a70: {
    pc=0x0c096a70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a70u) != 0x6393u) goto yield;
    r3 = r9;
    cycles -= 1;
    goto blk_0c096a72;
}
blk_0c096a72: {
    pc=0x0c096a72u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a72u) != 0x251bu) goto yield;
    r5 |= r1;
    cycles -= 1;
    goto blk_0c096a74;
}
blk_0c096a74: {
    pc=0x0c096a74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a74u) != 0x2752u) goto yield;
    WRITE_L(r7, r5);
    cycles -= 1;
    goto blk_0c096a76;
}
blk_0c096a76: {
    pc=0x0c096a76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a76u) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c096a78;
}
blk_0c096a78: {
    pc=0x0c096a78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a78u) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c096a7a;
}
blk_0c096a7a: {
    pc=0x0c096a7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a7au) != 0x2740u) goto yield;
    WRITE_B(r7, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c096a7c;
}
blk_0c096a7c: {
    pc=0x0c096a7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a7cu) != 0x7708u) goto yield;
    r7 += 8;
    cycles -= 1;
    goto blk_0c096a7e;
}
blk_0c096a7e: {
    pc=0x0c096a7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a7eu) != 0x2762u) goto yield;
    WRITE_L(r7, r6);
    cycles -= 1;
    goto blk_0c096a80;
}
blk_0c096a80: {
    pc=0x0c096a80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a80u) != 0x902fu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c096ae2);
    cycles -= 1;
    goto blk_0c096a82;
}
blk_0c096a82: {
    pc=0x0c096a82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a82u) != 0x7704u) goto yield;
    r7 += 4;
    cycles -= 1;
    goto blk_0c096a84;
}
blk_0c096a84: {
    pc=0x0c096a84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a84u) != 0x2702u) goto yield;
    WRITE_L(r7, r0);
    cycles -= 1;
    goto blk_0c096a86;
}
blk_0c096a86: {
    pc=0x0c096a86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a86u) != 0x2830u) goto yield;
    WRITE_B(r8, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c096a88;
}
blk_0c096a88: {
    pc=0x0c096a88u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a88u) != 0xae62u) goto yield;
    if (mmpork_hot_ext_op(0x0c096a8au) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096a90: {
    pc=0x0c096a90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a90u) != 0x6063u) goto yield;
    r0 = r6;
    cycles -= 1;
    goto blk_0c096a92;
}
blk_0c096a92: {
    pc=0x0c096a92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a92u) != 0x8802u) goto yield;
    t = (r0 == 2);
    cycles -= 1;
    goto blk_0c096a94;
}
blk_0c096a94: {
    pc=0x0c096a94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096a94u) != 0x8bf8u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096a88; }
    goto blk_0c096a96;
}
blk_0c096a96: {
    pc=0x0c096a96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a96u) != 0x6673u) goto yield;
    r6 = r7;
    cycles -= 1;
    goto blk_0c096a98;
}
blk_0c096a98: {
    pc=0x0c096a98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a98u) != 0x7675u) goto yield;
    r6 += 117;
    cycles -= 1;
    goto blk_0c096a9a;
}
blk_0c096a9a: {
    pc=0x0c096a9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a9au) != 0x6260u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r6);
    cycles -= 1;
    goto blk_0c096a9c;
}
blk_0c096a9c: {
    pc=0x0c096a9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a9cu) != 0x602eu) goto yield;
    r0 = (int32_t)(int8_t)r2;
    cycles -= 1;
    goto blk_0c096a9e;
}
blk_0c096a9e: {
    pc=0x0c096a9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096a9eu) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096aa0;
}
blk_0c096aa0: {
    pc=0x0c096aa0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096aa0u) != 0x8d16u) goto yield;
    if (mmpork_hot_ext_op(0x0c096aa2u) != 0x8801u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 1);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096ad0; }
    goto blk_0c096aa4;
}
blk_0c096aa4: {
    pc=0x0c096aa4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096aa4u) != 0x8bf0u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096a88; }
    goto blk_0c096aa6;
}
blk_0c096aa6: {
    pc=0x0c096aa6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096aa6u) != 0x6973u) goto yield;
    r9 = r7;
    cycles -= 1;
    goto blk_0c096aa8;
}
blk_0c096aa8: {
    pc=0x0c096aa8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096aa8u) != 0x7948u) goto yield;
    r9 += 72;
    cycles -= 1;
    goto blk_0c096aaa;
}
blk_0c096aaa: {
    pc=0x0c096aaau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096aaau) != 0x6292u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r9);
    cycles -= 1;
    goto blk_0c096aac;
}
blk_0c096aac: {
    pc=0x0c096aacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096aacu) != 0x72f0u) goto yield;
    r2 += -16;
    cycles -= 1;
    goto blk_0c096aae;
}
blk_0c096aae: {
    pc=0x0c096aaeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096aaeu) != 0x2228u) goto yield;
    t = (r2 & r2) == 0;
    cycles -= 1;
    goto blk_0c096ab0;
}
blk_0c096ab0: {
    pc=0x0c096ab0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ab0u) != 0x8f01u) goto yield;
    if (mmpork_hot_ext_op(0x0c096ab2u) != 0x2922u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r9, r2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096ab6; }
    goto blk_0c096ab4;
}
blk_0c096ab4: {
    pc=0x0c096ab4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ab4u) != 0x2722u) goto yield;
    WRITE_L(r7, r2);
    cycles -= 1;
    goto blk_0c096ab6;
}
blk_0c096ab6: {
    pc=0x0c096ab6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ab6u) != 0x6a73u) goto yield;
    r10 = r7;
    cycles -= 1;
    goto blk_0c096ab8;
}
blk_0c096ab8: {
    pc=0x0c096ab8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ab8u) != 0x7a3fu) goto yield;
    r10 += 63;
    cycles -= 1;
    goto blk_0c096aba;
}
blk_0c096aba: {
    pc=0x0c096abau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096abau) != 0x61a0u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r10);
    cycles -= 1;
    goto blk_0c096abc;
}
blk_0c096abc: {
    pc=0x0c096abcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096abcu) != 0x773eu) goto yield;
    r7 += 62;
    cycles -= 1;
    goto blk_0c096abe;
}
blk_0c096abe: {
    pc=0x0c096abeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096abeu) != 0x71f0u) goto yield;
    r1 += -16;
    cycles -= 1;
    goto blk_0c096ac0;
}
blk_0c096ac0: {
    pc=0x0c096ac0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ac0u) != 0xae81u) goto yield;
    if (mmpork_hot_ext_op(0x0c096ac2u) != 0x2a10u) goto yield;
    WRITE_B(r10, (uint8_t)r1);
    cycles -= 3;
    pc=0x0c0967c6u; goto done;
}
blk_0c096ad0: {
    pc=0x0c096ad0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ad0u) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c096ad2;
}
blk_0c096ad2: {
    pc=0x0c096ad2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ad2u) != 0x6431u) goto yield;
    r4 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096ad4;
}
blk_0c096ad4: {
    pc=0x0c096ad4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ad4u) != 0x4411u) goto yield;
    t = ((int32_t)r4 >= 0);
    cycles -= 1;
    goto blk_0c096ad6;
}
blk_0c096ad6: {
    pc=0x0c096ad6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ad6u) != 0x89d7u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096a88; }
    goto blk_0c096ad8;
}
blk_0c096ad8: {
    pc=0x0c096ad8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ad8u) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c096ada;
}
blk_0c096ada: {
    pc=0x0c096adau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096adau) != 0xe507u) goto yield;
    r5 = 7;
    cycles -= 1;
    goto blk_0c096adc;
}
blk_0c096adc: {
    pc=0x0c096adcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096adcu) != 0x2750u) goto yield;
    WRITE_B(r7, (uint8_t)r5);
    cycles -= 1;
    goto blk_0c096ade;
}
blk_0c096ade: {
    pc=0x0c096adeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096adeu) != 0xaf65u) goto yield;
    if (mmpork_hot_ext_op(0x0c096ae0u) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 3;
    goto blk_0c0969ac;
}
blk_0c096b00: {
    pc=0x0c096b00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b00u) != 0x7975u) goto yield;
    r9 += 117;
    cycles -= 1;
    goto blk_0c096b02;
}
blk_0c096b02: {
    pc=0x0c096b02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b02u) != 0x6890u) goto yield;
    r8 = (int32_t)(int8_t)READ_B(r9);
    cycles -= 1;
    goto blk_0c096b04;
}
blk_0c096b04: {
    pc=0x0c096b04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b04u) != 0x608eu) goto yield;
    r0 = (int32_t)(int8_t)r8;
    cycles -= 1;
    goto blk_0c096b06;
}
blk_0c096b06: {
    pc=0x0c096b06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b06u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c096b08;
}
blk_0c096b08: {
    pc=0x0c096b08u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b08u) != 0x8d2au) goto yield;
    if (mmpork_hot_ext_op(0x0c096b0au) != 0x3067u) goto yield;
    const int taken = (t) != 0;
    t = ((int32_t)r0 > (int32_t)r6);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096b60u; goto done; }
    goto blk_0c096b0c;
}
blk_0c096b0c: {
    pc=0x0c096b0cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b0cu) != 0x8d18u) goto yield;
    if (mmpork_hot_ext_op(0x0c096b0eu) != 0x8802u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096b40u; goto done; }
    goto blk_0c096b10;
}
blk_0c096b10: {
    pc=0x0c096b10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b10u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096b12;
}
blk_0c096b12: {
    pc=0x0c096b12u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b12u) != 0x8bb9u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096a88; }
    goto blk_0c096b14;
}
blk_0c096b14: {
    pc=0x0c096b14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b14u) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c096b16;
}
blk_0c096b16: {
    pc=0x0c096b16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b16u) != 0x6031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096b18;
}
blk_0c096b18: {
    pc=0x0c096b18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b18u) != 0xc940u) goto yield;
    r0 &= 0x40;
    cycles -= 1;
    pc=0x0c096b1au; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c096b1a(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c096b1au: goto blk_0c096b1a;
    case 0x0c096b1cu: goto blk_0c096b1c;
    case 0x0c096b1eu: goto blk_0c096b1e;
    case 0x0c096b20u: goto blk_0c096b20;
    case 0x0c096b22u: goto blk_0c096b22;
    case 0x0c096b24u: goto blk_0c096b24;
    case 0x0c096b26u: goto blk_0c096b26;
    case 0x0c096b28u: goto blk_0c096b28;
    case 0x0c096b2au: goto blk_0c096b2a;
    case 0x0c096b2cu: goto blk_0c096b2c;
    case 0x0c096b2eu: goto blk_0c096b2e;
    case 0x0c096b30u: goto blk_0c096b30;
    case 0x0c096b32u: goto blk_0c096b32;
    case 0x0c096b34u: goto blk_0c096b34;
    case 0x0c096b40u: goto blk_0c096b40;
    case 0x0c096b42u: goto blk_0c096b42;
    case 0x0c096b44u: goto blk_0c096b44;
    case 0x0c096b46u: goto blk_0c096b46;
    case 0x0c096b48u: goto blk_0c096b48;
    case 0x0c096b4au: goto blk_0c096b4a;
    case 0x0c096b4cu: goto blk_0c096b4c;
    case 0x0c096b4eu: goto blk_0c096b4e;
    case 0x0c096b50u: goto blk_0c096b50;
    case 0x0c096b52u: goto blk_0c096b52;
    case 0x0c096b54u: goto blk_0c096b54;
    case 0x0c096b56u: goto blk_0c096b56;
    case 0x0c096b58u: goto blk_0c096b58;
    case 0x0c096b5au: goto blk_0c096b5a;
    case 0x0c096b60u: goto blk_0c096b60;
    case 0x0c096b62u: goto blk_0c096b62;
    case 0x0c096b64u: goto blk_0c096b64;
    case 0x0c096b66u: goto blk_0c096b66;
    case 0x0c096b68u: goto blk_0c096b68;
    case 0x0c096b6au: goto blk_0c096b6a;
    case 0x0c096b6cu: goto blk_0c096b6c;
    case 0x0c096b6eu: goto blk_0c096b6e;
    case 0x0c096b70u: goto blk_0c096b70;
    case 0x0c096b72u: goto blk_0c096b72;
    case 0x0c096bd0u: goto blk_0c096bd0;
    case 0x0c096bd2u: goto blk_0c096bd2;
    case 0x0c096bd4u: goto blk_0c096bd4;
    case 0x0c096bd6u: goto blk_0c096bd6;
    case 0x0c096bd8u: goto blk_0c096bd8;
    case 0x0c096bdau: goto blk_0c096bda;
    case 0x0c096bdcu: goto blk_0c096bdc;
    case 0x0c096bdeu: goto blk_0c096bde;
    case 0x0c096be0u: goto blk_0c096be0;
    case 0x0c096be2u: goto blk_0c096be2;
    case 0x0c096be4u: goto blk_0c096be4;
    case 0x0c096be6u: goto blk_0c096be6;
    case 0x0c096be8u: goto blk_0c096be8;
    case 0x0c096beau: goto blk_0c096bea;
    case 0x0c096beeu: goto blk_0c096bee;
    case 0x0c096bf0u: goto blk_0c096bf0;
    case 0x0c096bf2u: goto blk_0c096bf2;
    case 0x0c096bf4u: goto blk_0c096bf4;
    case 0x0c096bf6u: goto blk_0c096bf6;
    case 0x0c096bf8u: goto blk_0c096bf8;
    case 0x0c096bfau: goto blk_0c096bfa;
    case 0x0c096bfcu: goto blk_0c096bfc;
    case 0x0c096bfeu: goto blk_0c096bfe;
    case 0x0c096c00u: goto blk_0c096c00;
    case 0x0c096c02u: goto blk_0c096c02;
    case 0x0c096c04u: goto blk_0c096c04;
    case 0x0c096c06u: goto blk_0c096c06;
    case 0x0c096c10u: goto blk_0c096c10;
    case 0x0c096c12u: goto blk_0c096c12;
    case 0x0c096c14u: goto blk_0c096c14;
    case 0x0c096c16u: goto blk_0c096c16;
    case 0x0c096c18u: goto blk_0c096c18;
    case 0x0c096c1au: goto blk_0c096c1a;
    case 0x0c096c1cu: goto blk_0c096c1c;
    case 0x0c096c1eu: goto blk_0c096c1e;
    case 0x0c096c20u: goto blk_0c096c20;
    case 0x0c096c22u: goto blk_0c096c22;
    case 0x0c096c24u: goto blk_0c096c24;
    case 0x0c096c26u: goto blk_0c096c26;
    case 0x0c096c28u: goto blk_0c096c28;
    case 0x0c096c2au: goto blk_0c096c2a;
    case 0x0c096c2cu: goto blk_0c096c2c;
    case 0x0c096c2eu: goto blk_0c096c2e;
    case 0x0c096c32u: goto blk_0c096c32;
    case 0x0c096c34u: goto blk_0c096c34;
    case 0x0c096c36u: goto blk_0c096c36;
    case 0x0c096c40u: goto blk_0c096c40;
    case 0x0c096c42u: goto blk_0c096c42;
    case 0x0c096c44u: goto blk_0c096c44;
    case 0x0c096c46u: goto blk_0c096c46;
    case 0x0c096c48u: goto blk_0c096c48;
    case 0x0c096c4au: goto blk_0c096c4a;
    case 0x0c096c4cu: goto blk_0c096c4c;
    case 0x0c096c4eu: goto blk_0c096c4e;
    case 0x0c096c50u: goto blk_0c096c50;
    case 0x0c096c52u: goto blk_0c096c52;
    case 0x0c096c54u: goto blk_0c096c54;
    case 0x0c096c56u: goto blk_0c096c56;
    case 0x0c096c58u: goto blk_0c096c58;
    case 0x0c096c5cu: goto blk_0c096c5c;
    case 0x0c096c5eu: goto blk_0c096c5e;
    case 0x0c096c70u: goto blk_0c096c70;
    case 0x0c096c72u: goto blk_0c096c72;
    case 0x0c096c74u: goto blk_0c096c74;
    case 0x0c096c76u: goto blk_0c096c76;
    case 0x0c096c78u: goto blk_0c096c78;
    case 0x0c096c7au: goto blk_0c096c7a;
    case 0x0c096c7cu: goto blk_0c096c7c;
    case 0x0c096c7eu: goto blk_0c096c7e;
    case 0x0c096c80u: goto blk_0c096c80;
    case 0x0c096c82u: goto blk_0c096c82;
    case 0x0c096c84u: goto blk_0c096c84;
    case 0x0c096c86u: goto blk_0c096c86;
    case 0x0c096c88u: goto blk_0c096c88;
    case 0x0c096c8au: goto blk_0c096c8a;
    case 0x0c096c8eu: goto blk_0c096c8e;
    case 0x0c096c90u: goto blk_0c096c90;
    case 0x0c096c92u: goto blk_0c096c92;
    case 0x0c096c94u: goto blk_0c096c94;
    case 0x0c096c96u: goto blk_0c096c96;
    case 0x0c096c98u: goto blk_0c096c98;
    case 0x0c096c9au: goto blk_0c096c9a;
    case 0x0c096c9cu: goto blk_0c096c9c;
    case 0x0c096c9eu: goto blk_0c096c9e;
    case 0x0c096ca0u: goto blk_0c096ca0;
    case 0x0c096ca2u: goto blk_0c096ca2;
    case 0x0c096ca4u: goto blk_0c096ca4;
    case 0x0c096ca6u: goto blk_0c096ca6;
    case 0x0c096ceeu: goto blk_0c096cee;
    case 0x0c096cf0u: goto blk_0c096cf0;
    default: goto done;
    }
blk_0c096b1a: {
    pc=0x0c096b1au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b1au) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096b1c;
}
blk_0c096b1c: {
    pc=0x0c096b1cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b1cu) != 0x89b4u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c096a88u; goto done; }
    goto blk_0c096b1e;
}
blk_0c096b1e: {
    pc=0x0c096b1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b1eu) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c096b20;
}
blk_0c096b20: {
    pc=0x0c096b20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b20u) != 0x7760u) goto yield;
    r7 += 96;
    cycles -= 1;
    goto blk_0c096b22;
}
blk_0c096b22: {
    pc=0x0c096b22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b22u) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c096b24;
}
blk_0c096b24: {
    pc=0x0c096b24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b24u) != 0x6071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096b26;
}
blk_0c096b26: {
    pc=0x0c096b26u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b26u) != 0x6121u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c096b28;
}
blk_0c096b28: {
    pc=0x0c096b28u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b28u) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c096b2a;
}
blk_0c096b2a: {
    pc=0x0c096b2au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b2au) != 0x201bu) goto yield;
    r0 |= r1;
    cycles -= 1;
    goto blk_0c096b2c;
}
blk_0c096b2c: {
    pc=0x0c096b2cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b2cu) != 0x2201u) goto yield;
    WRITE_W(r2, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c096b2e;
}
blk_0c096b2e: {
    pc=0x0c096b2eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b2eu) != 0x6183u) goto yield;
    r1 = r8;
    cycles -= 1;
    goto blk_0c096b30;
}
blk_0c096b30: {
    pc=0x0c096b30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b30u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c096b32;
}
blk_0c096b32: {
    pc=0x0c096b32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b32u) != 0x2910u) goto yield;
    WRITE_B(r9, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c096b34;
}
blk_0c096b34: {
    pc=0x0c096b34u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b34u) != 0xae0cu) goto yield;
    if (mmpork_hot_ext_op(0x0c096b36u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096b40: {
    pc=0x0c096b40u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b40u) != 0x8bf8u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096b34; }
    goto blk_0c096b42;
}
blk_0c096b42: {
    pc=0x0c096b42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b42u) != 0x775eu) goto yield;
    r7 += 94;
    cycles -= 1;
    goto blk_0c096b44;
}
blk_0c096b44: {
    pc=0x0c096b44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b44u) != 0x6071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096b46;
}
blk_0c096b46: {
    pc=0x0c096b46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b46u) != 0xc902u) goto yield;
    r0 &= 0x02;
    cycles -= 1;
    goto blk_0c096b48;
}
blk_0c096b48: {
    pc=0x0c096b48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b48u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096b4a;
}
blk_0c096b4a: {
    pc=0x0c096b4au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b4au) != 0x8bf3u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096b34; }
    goto blk_0c096b4c;
}
blk_0c096b4c: {
    pc=0x0c096b4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b4cu) != 0x735eu) goto yield;
    r3 += 94;
    cycles -= 1;
    goto blk_0c096b4e;
}
blk_0c096b4e: {
    pc=0x0c096b4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b4eu) != 0x6131u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c096b50;
}
blk_0c096b50: {
    pc=0x0c096b50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b50u) != 0xe8bfu) goto yield;
    r8 = -65;
    cycles -= 1;
    goto blk_0c096b52;
}
blk_0c096b52: {
    pc=0x0c096b52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b52u) != 0x2819u) goto yield;
    r8 &= r1;
    cycles -= 1;
    goto blk_0c096b54;
}
blk_0c096b54: {
    pc=0x0c096b54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b54u) != 0x2381u) goto yield;
    WRITE_W(r3, (uint16_t)r8);
    cycles -= 1;
    goto blk_0c096b56;
}
blk_0c096b56: {
    pc=0x0c096b56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b56u) != 0xd670u) goto yield;
    if (!((uint32_t)(0x0c096d18)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d18)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d18)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c096d18);
    cycles -= 1;
    goto blk_0c096b58;
}
blk_0c096b58: {
    pc=0x0c096b58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b58u) != 0x2602u) goto yield;
    WRITE_L(r6, r0);
    cycles -= 1;
    goto blk_0c096b5a;
}
blk_0c096b5a: {
    pc=0x0c096b5au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b5au) != 0xaf77u) goto yield;
    if (mmpork_hot_ext_op(0x0c096b5cu) != 0x2900u) goto yield;
    WRITE_B(r9, (uint8_t)r0);
    cycles -= 3;
    pc=0x0c096a4cu; goto done;
}
blk_0c096b60: {
    pc=0x0c096b60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b60u) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c096b62;
}
blk_0c096b62: {
    pc=0x0c096b62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b62u) != 0x725eu) goto yield;
    r2 += 94;
    cycles -= 1;
    goto blk_0c096b64;
}
blk_0c096b64: {
    pc=0x0c096b64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b64u) != 0x6121u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r2);
    cycles -= 1;
    goto blk_0c096b66;
}
blk_0c096b66: {
    pc=0x0c096b66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b66u) != 0x6013u) goto yield;
    r0 = r1;
    cycles -= 1;
    goto blk_0c096b68;
}
blk_0c096b68: {
    pc=0x0c096b68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b68u) != 0xc901u) goto yield;
    r0 &= 0x01;
    cycles -= 1;
    goto blk_0c096b6a;
}
blk_0c096b6a: {
    pc=0x0c096b6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b6au) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096b6c;
}
blk_0c096b6c: {
    pc=0x0c096b6cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b6cu) != 0x8be2u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096b34; }
    goto blk_0c096b6e;
}
blk_0c096b6e: {
    pc=0x0c096b6eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b6eu) != 0x7760u) goto yield;
    r7 += 96;
    cycles -= 1;
    goto blk_0c096b70;
}
blk_0c096b70: {
    pc=0x0c096b70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096b70u) != 0x6071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096b72;
}
blk_0c096b72: {
    pc=0x0c096b72u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096b72u) != 0xafdau) goto yield;
    if (mmpork_hot_ext_op(0x0c096b74u) != 0xc902u) goto yield;
    r0 &= 0x02;
    cycles -= 3;
    goto blk_0c096b2a;
}
blk_0c096bd0: {
    pc=0x0c096bd0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bd0u) != 0xe778u) goto yield;
    r7 = 120;
    cycles -= 1;
    goto blk_0c096bd2;
}
blk_0c096bd2: {
    pc=0x0c096bd2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096bd2u) != 0x0577u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r5);
    cycles -= 2;
    goto blk_0c096bd4;
}
blk_0c096bd4: {
    pc=0x0c096bd4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bd4u) != 0xd651u) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c096d1c);
    cycles -= 1;
    goto blk_0c096bd6;
}
blk_0c096bd6: {
    pc=0x0c096bd6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bd6u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c096bd8;
}
blk_0c096bd8: {
    pc=0x0c096bd8u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096bd8u) != 0x0877u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096bda;
}
blk_0c096bda: {
    pc=0x0c096bdau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bdau) != 0x306cu) goto yield;
    r0 += r6;
    cycles -= 1;
    goto blk_0c096bdc;
}
blk_0c096bdc: {
    pc=0x0c096bdcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bdcu) != 0x705eu) goto yield;
    r0 += 94;
    cycles -= 1;
    goto blk_0c096bde;
}
blk_0c096bde: {
    pc=0x0c096bdeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bdeu) != 0x071au) goto yield;
    r7 = macl;
    cycles -= 1;
    goto blk_0c096be0;
}
blk_0c096be0: {
    pc=0x0c096be0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096be0u) != 0x376cu) goto yield;
    r7 += r6;
    cycles -= 1;
    goto blk_0c096be2;
}
blk_0c096be2: {
    pc=0x0c096be2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096be2u) != 0x775eu) goto yield;
    r7 += 94;
    cycles -= 1;
    goto blk_0c096be4;
}
blk_0c096be4: {
    pc=0x0c096be4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096be4u) != 0x6871u) goto yield;
    r8 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096be6;
}
blk_0c096be6: {
    pc=0x0c096be6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096be6u) != 0x6501u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r0);
    cycles -= 1;
    goto blk_0c096be8;
}
blk_0c096be8: {
    pc=0x0c096be8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096be8u) != 0x2588u) goto yield;
    t = (r5 & r8) == 0;
    cycles -= 1;
    goto blk_0c096bea;
}
blk_0c096bea: {
    pc=0x0c096beau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096beau) != 0x8dcfu) goto yield;
    if (mmpork_hot_ext_op(0x0c096becu) != 0x77a2u) goto yield;
    const int taken = (t) != 0;
    r7 += -94;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096b8cu; goto done; }
    goto blk_0c096bee;
}
blk_0c096bee: {
    pc=0x0c096beeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096beeu) != 0x6a72u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r7);
    cycles -= 1;
    goto blk_0c096bf0;
}
blk_0c096bf0: {
    pc=0x0c096bf0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bf0u) != 0xe407u) goto yield;
    r4 = 7;
    cycles -= 1;
    goto blk_0c096bf2;
}
blk_0c096bf2: {
    pc=0x0c096bf2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bf2u) != 0xd14du) goto yield;
    if (!((uint32_t)(0x0c096d28)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d28)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d28)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c096d28);
    cycles -= 1;
    goto blk_0c096bf4;
}
blk_0c096bf4: {
    pc=0x0c096bf4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bf4u) != 0xe300u) goto yield;
    r3 = 0;
    cycles -= 1;
    goto blk_0c096bf6;
}
blk_0c096bf6: {
    pc=0x0c096bf6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bf6u) != 0x2a1bu) goto yield;
    r10 |= r1;
    cycles -= 1;
    goto blk_0c096bf8;
}
blk_0c096bf8: {
    pc=0x0c096bf8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bf8u) != 0x27a2u) goto yield;
    WRITE_L(r7, r10);
    cycles -= 1;
    goto blk_0c096bfa;
}
blk_0c096bfa: {
    pc=0x0c096bfau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bfau) != 0x7740u) goto yield;
    r7 += 64;
    cycles -= 1;
    goto blk_0c096bfc;
}
blk_0c096bfc: {
    pc=0x0c096bfcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bfcu) != 0x2740u) goto yield;
    WRITE_B(r7, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c096bfe;
}
blk_0c096bfe: {
    pc=0x0c096bfeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096bfeu) != 0x770cu) goto yield;
    r7 += 12;
    cycles -= 1;
    goto blk_0c096c00;
}
blk_0c096c00: {
    pc=0x0c096c00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c00u) != 0x2732u) goto yield;
    WRITE_L(r7, r3);
    cycles -= 1;
    goto blk_0c096c02;
}
blk_0c096c02: {
    pc=0x0c096c02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c02u) != 0x2736u) goto yield;
    r7 -= 4; WRITE_L(r7, r3);
    cycles -= 1;
    goto blk_0c096c04;
}
blk_0c096c04: {
    pc=0x0c096c04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c04u) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c096c06;
}
blk_0c096c06: {
    pc=0x0c096c06u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c06u) != 0xae29u) goto yield;
    if (mmpork_hot_ext_op(0x0c096c08u) != 0x722cu) goto yield;
    r2 += 44;
    cycles -= 3;
    pc=0x0c09685cu; goto done;
}
blk_0c096c10: {
    pc=0x0c096c10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c10u) != 0xe578u) goto yield;
    r5 = 120;
    cycles -= 1;
    goto blk_0c096c12;
}
blk_0c096c12: {
    pc=0x0c096c12u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096c12u) != 0x0857u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r5 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096c14;
}
blk_0c096c14: {
    pc=0x0c096c14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c14u) != 0x917du) goto yield;
    r1 = (int32_t)(int16_t)READ_W_PC(0x0c096d12);
    cycles -= 1;
    goto blk_0c096c16;
}
blk_0c096c16: {
    pc=0x0c096c16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c16u) != 0xd841u) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c096d1c);
    cycles -= 1;
    goto blk_0c096c18;
}
blk_0c096c18: {
    pc=0x0c096c18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c18u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c096c1a;
}
blk_0c096c1a: {
    pc=0x0c096c1au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c1au) != 0x338cu) goto yield;
    r3 += r8;
    cycles -= 1;
    goto blk_0c096c1c;
}
blk_0c096c1c: {
    pc=0x0c096c1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c1cu) != 0x6233u) goto yield;
    r2 = r3;
    cycles -= 1;
    goto blk_0c096c1e;
}
blk_0c096c1e: {
    pc=0x0c096c1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c1eu) != 0x724cu) goto yield;
    r2 += 76;
    cycles -= 1;
    goto blk_0c096c20;
}
blk_0c096c20: {
    pc=0x0c096c20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c20u) != 0x6922u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r2);
    cycles -= 1;
    goto blk_0c096c22;
}
blk_0c096c22: {
    pc=0x0c096c22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c22u) != 0x7348u) goto yield;
    r3 += 72;
    cycles -= 1;
    goto blk_0c096c24;
}
blk_0c096c24: {
    pc=0x0c096c24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c24u) != 0x7910u) goto yield;
    r9 += 16;
    cycles -= 1;
    goto blk_0c096c26;
}
blk_0c096c26: {
    pc=0x0c096c26u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c26u) != 0x2292u) goto yield;
    WRITE_L(r2, r9);
    cycles -= 1;
    goto blk_0c096c28;
}
blk_0c096c28: {
    pc=0x0c096c28u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c28u) != 0x3910u) goto yield;
    t = (r9 == r1);
    cycles -= 1;
    goto blk_0c096c2a;
}
blk_0c096c2a: {
    pc=0x0c096c2au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c2au) != 0x2392u) goto yield;
    WRITE_L(r3, r9);
    cycles -= 1;
    goto blk_0c096c2c;
}
blk_0c096c2c: {
    pc=0x0c096c2cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c2cu) != 0x73b8u) goto yield;
    r3 += -72;
    cycles -= 1;
    goto blk_0c096c2e;
}
blk_0c096c2e: {
    pc=0x0c096c2eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c2eu) != 0x8fadu) goto yield;
    if (mmpork_hot_ext_op(0x0c096c30u) != 0x7340u) goto yield;
    const int taken = (!t) != 0;
    r3 += 64;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096b8cu; goto done; }
    goto blk_0c096c32;
}
blk_0c096c32: {
    pc=0x0c096c32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c32u) != 0x6233u) goto yield;
    r2 = r3;
    cycles -= 1;
    goto blk_0c096c34;
}
blk_0c096c34: {
    pc=0x0c096c34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c34u) != 0x2310u) goto yield;
    WRITE_B(r3, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c096c36;
}
blk_0c096c36: {
    pc=0x0c096c36u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c36u) != 0xae11u) goto yield;
    if (mmpork_hot_ext_op(0x0c096c38u) != 0x7234u) goto yield;
    r2 += 52;
    cycles -= 3;
    pc=0x0c09685cu; goto done;
}
blk_0c096c40: {
    pc=0x0c096c40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c40u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c096c42;
}
blk_0c096c42: {
    pc=0x0c096c42u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096c42u) != 0x0837u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096c44;
}
blk_0c096c44: {
    pc=0x0c096c44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c44u) != 0xda35u) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c096d1c);
    cycles -= 1;
    goto blk_0c096c46;
}
blk_0c096c46: {
    pc=0x0c096c46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c46u) != 0xe059u) goto yield;
    r0 = 89;
    cycles -= 1;
    goto blk_0c096c48;
}
blk_0c096c48: {
    pc=0x0c096c48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c48u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c096c4a;
}
blk_0c096c4a: {
    pc=0x0c096c4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c4au) != 0x33acu) goto yield;
    r3 += r10;
    cycles -= 1;
    goto blk_0c096c4c;
}
blk_0c096c4c: {
    pc=0x0c096c4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c4cu) != 0x6433u) goto yield;
    r4 = r3;
    cycles -= 1;
    goto blk_0c096c4e;
}
blk_0c096c4e: {
    pc=0x0c096c4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c4eu) != 0x7460u) goto yield;
    r4 += 96;
    cycles -= 1;
    goto blk_0c096c50;
}
blk_0c096c50: {
    pc=0x0c096c50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c50u) != 0x6741u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r4);
    cycles -= 1;
    goto blk_0c096c52;
}
blk_0c096c52: {
    pc=0x0c096c52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c52u) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c096c54;
}
blk_0c096c54: {
    pc=0x0c096c54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c54u) != 0x667fu) goto yield;
    r6 = (int32_t)(int16_t)r7;
    cycles -= 1;
    goto blk_0c096c56;
}
blk_0c096c56: {
    pc=0x0c096c56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c56u) != 0x3607u) goto yield;
    t = ((int32_t)r6 > (int32_t)r0);
    cycles -= 1;
    goto blk_0c096c58;
}
blk_0c096c58: {
    pc=0x0c096c58u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c58u) != 0x8f98u) goto yield;
    if (mmpork_hot_ext_op(0x0c096c5au) != 0x2471u) goto yield;
    const int taken = (!t) != 0;
    WRITE_W(r4, (uint16_t)r7);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096b8cu; goto done; }
    goto blk_0c096c5c;
}
blk_0c096c5c: {
    pc=0x0c096c5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c5cu) != 0x7340u) goto yield;
    r3 += 64;
    cycles -= 1;
    goto blk_0c096c5e;
}
blk_0c096c5e: {
    pc=0x0c096c5eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c5eu) != 0xafe8u) goto yield;
    if (mmpork_hot_ext_op(0x0c096c60u) != 0xe107u) goto yield;
    r1 = 7;
    cycles -= 3;
    goto blk_0c096c32;
}
blk_0c096c70: {
    pc=0x0c096c70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c70u) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c096c72;
}
blk_0c096c72: {
    pc=0x0c096c72u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096c72u) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096c74;
}
blk_0c096c74: {
    pc=0x0c096c74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c74u) != 0xd329u) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d1c)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c096d1c);
    cycles -= 1;
    goto blk_0c096c76;
}
blk_0c096c76: {
    pc=0x0c096c76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c76u) != 0x071au) goto yield;
    r7 = macl;
    cycles -= 1;
    goto blk_0c096c78;
}
blk_0c096c78: {
    pc=0x0c096c78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c78u) != 0x373cu) goto yield;
    r7 += r3;
    cycles -= 1;
    goto blk_0c096c7a;
}
blk_0c096c7a: {
    pc=0x0c096c7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c7au) != 0x6973u) goto yield;
    r9 = r7;
    cycles -= 1;
    goto blk_0c096c7c;
}
blk_0c096c7c: {
    pc=0x0c096c7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c7cu) != 0x794cu) goto yield;
    r9 += 76;
    cycles -= 1;
    goto blk_0c096c7e;
}
blk_0c096c7e: {
    pc=0x0c096c7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c7eu) != 0x6692u) goto yield;
    if (!((uint32_t)(r9)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r9);
    cycles -= 1;
    goto blk_0c096c80;
}
blk_0c096c80: {
    pc=0x0c096c80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c80u) != 0x7748u) goto yield;
    r7 += 72;
    cycles -= 1;
    goto blk_0c096c82;
}
blk_0c096c82: {
    pc=0x0c096c82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c82u) != 0x76f0u) goto yield;
    r6 += -16;
    cycles -= 1;
    goto blk_0c096c84;
}
blk_0c096c84: {
    pc=0x0c096c84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c84u) != 0x2962u) goto yield;
    WRITE_L(r9, r6);
    cycles -= 1;
    goto blk_0c096c86;
}
blk_0c096c86: {
    pc=0x0c096c86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c86u) != 0x2668u) goto yield;
    t = (r6 & r6) == 0;
    cycles -= 1;
    goto blk_0c096c88;
}
blk_0c096c88: {
    pc=0x0c096c88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c88u) != 0x2762u) goto yield;
    WRITE_L(r7, r6);
    cycles -= 1;
    goto blk_0c096c8a;
}
blk_0c096c8a: {
    pc=0x0c096c8au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096c8au) != 0x8f0cu) goto yield;
    if (mmpork_hot_ext_op(0x0c096c8cu) != 0x77b8u) goto yield;
    const int taken = (!t) != 0;
    r7 += -72;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096ca6; }
    goto blk_0c096c8e;
}
blk_0c096c8e: {
    pc=0x0c096c8eu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096c8eu) != 0x0527u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r5);
    cycles -= 2;
    goto blk_0c096c90;
}
blk_0c096c90: {
    pc=0x0c096c90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c90u) != 0x775eu) goto yield;
    r7 += 94;
    cycles -= 1;
    goto blk_0c096c92;
}
blk_0c096c92: {
    pc=0x0c096c92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c92u) != 0x6071u) goto yield;
    r0 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c096c94;
}
blk_0c096c94: {
    pc=0x0c096c94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c94u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c096c96;
}
blk_0c096c96: {
    pc=0x0c096c96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c96u) != 0x383cu) goto yield;
    r8 += r3;
    cycles -= 1;
    goto blk_0c096c98;
}
blk_0c096c98: {
    pc=0x0c096c98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c98u) != 0x785eu) goto yield;
    r8 += 94;
    cycles -= 1;
    goto blk_0c096c9a;
}
blk_0c096c9a: {
    pc=0x0c096c9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c9au) != 0x6581u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r8);
    cycles -= 1;
    goto blk_0c096c9c;
}
blk_0c096c9c: {
    pc=0x0c096c9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c9cu) != 0x6107u) goto yield;
    r1 = ~r0;
    cycles -= 1;
    goto blk_0c096c9e;
}
blk_0c096c9e: {
    pc=0x0c096c9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096c9eu) != 0x77a2u) goto yield;
    r7 += -94;
    cycles -= 1;
    goto blk_0c096ca0;
}
blk_0c096ca0: {
    pc=0x0c096ca0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ca0u) != 0x2159u) goto yield;
    r1 &= r5;
    cycles -= 1;
    goto blk_0c096ca2;
}
blk_0c096ca2: {
    pc=0x0c096ca2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ca2u) != 0x2811u) goto yield;
    WRITE_W(r8, (uint16_t)r1);
    cycles -= 1;
    goto blk_0c096ca4;
}
blk_0c096ca4: {
    pc=0x0c096ca4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ca4u) != 0x2762u) goto yield;
    WRITE_L(r7, r6);
    cycles -= 1;
    goto blk_0c096ca6;
}
blk_0c096ca6: {
    pc=0x0c096ca6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ca6u) != 0xad53u) goto yield;
    if (mmpork_hot_ext_op(0x0c096ca8u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c096750u; goto done;
}
blk_0c096cee: {
    pc=0x0c096ceeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ceeu) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c096cf0;
}
blk_0c096cf0: {
    pc=0x0c096cf0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cf0u) != 0x306cu) goto yield;
    r0 += r6;
    cycles -= 1;
    pc=0x0c096cf2u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c096cf2(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c096cf2u: goto blk_0c096cf2;
    case 0x0c096cf4u: goto blk_0c096cf4;
    case 0x0c096cf6u: goto blk_0c096cf6;
    case 0x0c096cf8u: goto blk_0c096cf8;
    case 0x0c096cfau: goto blk_0c096cfa;
    case 0x0c096cfcu: goto blk_0c096cfc;
    case 0x0c096cfeu: goto blk_0c096cfe;
    case 0x0c096d00u: goto blk_0c096d00;
    case 0x0c096d02u: goto blk_0c096d02;
    case 0x0c096d04u: goto blk_0c096d04;
    case 0x0c096d06u: goto blk_0c096d06;
    case 0x0c096d08u: goto blk_0c096d08;
    case 0x0c096d0au: goto blk_0c096d0a;
    case 0x0c096d0cu: goto blk_0c096d0c;
    case 0x0c096d0eu: goto blk_0c096d0e;
    case 0x0c096d40u: goto blk_0c096d40;
    case 0x0c096d42u: goto blk_0c096d42;
    case 0x0c096d44u: goto blk_0c096d44;
    case 0x0c096d46u: goto blk_0c096d46;
    case 0x0c096d48u: goto blk_0c096d48;
    case 0x0c096d4au: goto blk_0c096d4a;
    case 0x0c096d4cu: goto blk_0c096d4c;
    case 0x0c096d4eu: goto blk_0c096d4e;
    case 0x0c096d50u: goto blk_0c096d50;
    case 0x0c096d52u: goto blk_0c096d52;
    case 0x0c096d54u: goto blk_0c096d54;
    case 0x0c096d56u: goto blk_0c096d56;
    case 0x0c096d58u: goto blk_0c096d58;
    case 0x0c096d5au: goto blk_0c096d5a;
    case 0x0c096d5cu: goto blk_0c096d5c;
    case 0x0c096d5eu: goto blk_0c096d5e;
    case 0x0c096d60u: goto blk_0c096d60;
    case 0x0c096d62u: goto blk_0c096d62;
    case 0x0c096d64u: goto blk_0c096d64;
    case 0x0c096d66u: goto blk_0c096d66;
    case 0x0c096d68u: goto blk_0c096d68;
    case 0x0c096d6au: goto blk_0c096d6a;
    case 0x0c096d6cu: goto blk_0c096d6c;
    case 0x0c096d70u: goto blk_0c096d70;
    case 0x0c096d72u: goto blk_0c096d72;
    case 0x0c096d76u: goto blk_0c096d76;
    case 0x0c096d78u: goto blk_0c096d78;
    case 0x0c096d7au: goto blk_0c096d7a;
    case 0x0c096d7cu: goto blk_0c096d7c;
    case 0x0c096d7eu: goto blk_0c096d7e;
    case 0x0c096d80u: goto blk_0c096d80;
    case 0x0c096d82u: goto blk_0c096d82;
    case 0x0c096d84u: goto blk_0c096d84;
    case 0x0c096d86u: goto blk_0c096d86;
    case 0x0c096d88u: goto blk_0c096d88;
    case 0x0c096d8au: goto blk_0c096d8a;
    case 0x0c096d90u: goto blk_0c096d90;
    case 0x0c096d92u: goto blk_0c096d92;
    case 0x0c096d94u: goto blk_0c096d94;
    case 0x0c096d98u: goto blk_0c096d98;
    case 0x0c096d9au: goto blk_0c096d9a;
    case 0x0c096d9cu: goto blk_0c096d9c;
    case 0x0c096d9eu: goto blk_0c096d9e;
    case 0x0c096da0u: goto blk_0c096da0;
    case 0x0c096da2u: goto blk_0c096da2;
    case 0x0c096da4u: goto blk_0c096da4;
    case 0x0c096da6u: goto blk_0c096da6;
    case 0x0c096da8u: goto blk_0c096da8;
    case 0x0c096daau: goto blk_0c096daa;
    case 0x0c096dacu: goto blk_0c096dac;
    case 0x0c096daeu: goto blk_0c096dae;
    case 0x0c096e00u: goto blk_0c096e00;
    case 0x0c096e02u: goto blk_0c096e02;
    case 0x0c096e04u: goto blk_0c096e04;
    case 0x0c096e06u: goto blk_0c096e06;
    case 0x0c096e08u: goto blk_0c096e08;
    case 0x0c096e0au: goto blk_0c096e0a;
    case 0x0c096e0cu: goto blk_0c096e0c;
    case 0x0c096e0eu: goto blk_0c096e0e;
    case 0x0c096e90u: goto blk_0c096e90;
    case 0x0c096e92u: goto blk_0c096e92;
    case 0x0c096e94u: goto blk_0c096e94;
    case 0x0c096e96u: goto blk_0c096e96;
    case 0x0c096e9au: goto blk_0c096e9a;
    case 0x0c096e9cu: goto blk_0c096e9c;
    case 0x0c096e9eu: goto blk_0c096e9e;
    case 0x0c096ea0u: goto blk_0c096ea0;
    case 0x0c096ea2u: goto blk_0c096ea2;
    case 0x0c096ea4u: goto blk_0c096ea4;
    case 0x0c096ea6u: goto blk_0c096ea6;
    case 0x0c096eaau: goto blk_0c096eaa;
    case 0x0c096eacu: goto blk_0c096eac;
    case 0x0c096edau: goto blk_0c096eda;
    case 0x0c096edcu: goto blk_0c096edc;
    case 0x0c096edeu: goto blk_0c096ede;
    case 0x0c096ee0u: goto blk_0c096ee0;
    case 0x0c096ee2u: goto blk_0c096ee2;
    case 0x0c096ee4u: goto blk_0c096ee4;
    case 0x0c096ee6u: goto blk_0c096ee6;
    case 0x0c096ee8u: goto blk_0c096ee8;
    case 0x0c096eeau: goto blk_0c096eea;
    case 0x0c096eecu: goto blk_0c096eec;
    case 0x0c096eeeu: goto blk_0c096eee;
    case 0x0c096ef0u: goto blk_0c096ef0;
    case 0x0c096ef2u: goto blk_0c096ef2;
    case 0x0c096ef4u: goto blk_0c096ef4;
    case 0x0c096ef6u: goto blk_0c096ef6;
    case 0x0c0a7252u: goto blk_0c0a7252;
    case 0x0c0a7254u: goto blk_0c0a7254;
    case 0x0c0a7256u: goto blk_0c0a7256;
    case 0x0c0a7258u: goto blk_0c0a7258;
    case 0x0c0a725au: goto blk_0c0a725a;
    case 0x0c0a725cu: goto blk_0c0a725c;
    case 0x0c0a725eu: goto blk_0c0a725e;
    case 0x0c0a7262u: goto blk_0c0a7262;
    case 0x0c0a7264u: goto blk_0c0a7264;
    case 0x0c0a7266u: goto blk_0c0a7266;
    case 0x0c0a7268u: goto blk_0c0a7268;
    case 0x0c0a726au: goto blk_0c0a726a;
    case 0x0c0a726cu: goto blk_0c0a726c;
    case 0x0c0a726eu: goto blk_0c0a726e;
    case 0x0c0a7270u: goto blk_0c0a7270;
    case 0x0c0a7272u: goto blk_0c0a7272;
    case 0x0c0a7276u: goto blk_0c0a7276;
    case 0x0c0a7278u: goto blk_0c0a7278;
    case 0x0c0a727au: goto blk_0c0a727a;
    case 0x0c0a727cu: goto blk_0c0a727c;
    case 0x0c0a727eu: goto blk_0c0a727e;
    case 0x0c0a7280u: goto blk_0c0a7280;
    case 0x0c0a7282u: goto blk_0c0a7282;
    case 0x0c0a7284u: goto blk_0c0a7284;
    case 0x0c0a7288u: goto blk_0c0a7288;
    case 0x0c0a728au: goto blk_0c0a728a;
    default: goto done;
    }
blk_0c096cf2: {
    pc=0x0c096cf2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cf2u) != 0x5902u) goto yield;
    if (!((uint32_t)(r0 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + 0x8)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r0 + 0x8);
    cycles -= 1;
    goto blk_0c096cf4;
}
blk_0c096cf4: {
    pc=0x0c096cf4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cf4u) != 0xe603u) goto yield;
    r6 = 3;
    cycles -= 1;
    goto blk_0c096cf6;
}
blk_0c096cf6: {
    pc=0x0c096cf6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cf6u) != 0x4909u) goto yield;
    r9 >>= 2;
    cycles -= 1;
    goto blk_0c096cf8;
}
blk_0c096cf8: {
    pc=0x0c096cf8u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096cf8u) != 0x0937u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c096cfa;
}
blk_0c096cfa: {
    pc=0x0c096cfau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cfau) != 0xd00du) goto yield;
    if (!((uint32_t)(0x0c096d30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096d30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096d30)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c096d30);
    cycles -= 1;
    goto blk_0c096cfc;
}
blk_0c096cfc: {
    pc=0x0c096cfcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cfcu) != 0x071au) goto yield;
    r7 = macl;
    cycles -= 1;
    goto blk_0c096cfe;
}
blk_0c096cfe: {
    pc=0x0c096cfeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096cfeu) != 0x027cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r7);
    cycles -= 1;
    goto blk_0c096d00;
}
blk_0c096d00: {
    pc=0x0c096d00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d00u) != 0x692cu) goto yield;
    r9 = (uint8_t)r2;
    cycles -= 1;
    goto blk_0c096d02;
}
blk_0c096d02: {
    pc=0x0c096d02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d02u) != 0x6240u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c096d04;
}
blk_0c096d04: {
    pc=0x0c096d04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d04u) != 0x3266u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r6);
    cycles -= 1;
    goto blk_0c096d06;
}
blk_0c096d06: {
    pc=0x0c096d06u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d06u) != 0x89ceu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c096ca6u; goto done; }
    goto blk_0c096d08;
}
blk_0c096d08: {
    pc=0x0c096d08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d08u) != 0xc70au) goto yield;
    r0 = 0x0c096d34;
    cycles -= 1;
    goto blk_0c096d0a;
}
blk_0c096d0a: {
    pc=0x0c096d0au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d0au) != 0x322cu) goto yield;
    r2 += r2;
    cycles -= 1;
    goto blk_0c096d0c;
}
blk_0c096d0c: {
    pc=0x0c096d0cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d0cu) != 0x042du) goto yield;
    r4 = (int32_t)(int16_t)READ_W(r0 + r2);
    cycles -= 1;
    goto blk_0c096d0e;
}
blk_0c096d0e: {
    pc=0x0c096d0eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d0eu) != 0x0423u) goto yield;
    if (mmpork_hot_ext_op(0x0c096d10u) != 0x0009u) goto yield;
    const uint32_t target = r4 + 0x0c096d12u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c096d40: {
    pc=0x0c096d40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d40u) != 0xe378u) goto yield;
    r3 = 120;
    cycles -= 1;
    goto blk_0c096d42;
}
blk_0c096d42: {
    pc=0x0c096d42u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096d42u) != 0x0537u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r5);
    cycles -= 2;
    goto blk_0c096d44;
}
blk_0c096d44: {
    pc=0x0c096d44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d44u) != 0xd26du) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c096efc);
    cycles -= 1;
    goto blk_0c096d46;
}
blk_0c096d46: {
    pc=0x0c096d46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d46u) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c096d48;
}
blk_0c096d48: {
    pc=0x0c096d48u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096d48u) != 0x0837u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096d4a;
}
blk_0c096d4a: {
    pc=0x0c096d4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d4au) != 0x362cu) goto yield;
    r6 += r2;
    cycles -= 1;
    goto blk_0c096d4c;
}
blk_0c096d4c: {
    pc=0x0c096d4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d4cu) != 0x765eu) goto yield;
    r6 += 94;
    cycles -= 1;
    goto blk_0c096d4e;
}
blk_0c096d4e: {
    pc=0x0c096d4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d4eu) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c096d50;
}
blk_0c096d50: {
    pc=0x0c096d50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d50u) != 0x302cu) goto yield;
    r0 += r2;
    cycles -= 1;
    goto blk_0c096d52;
}
blk_0c096d52: {
    pc=0x0c096d52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d52u) != 0x705eu) goto yield;
    r0 += 94;
    cycles -= 1;
    goto blk_0c096d54;
}
blk_0c096d54: {
    pc=0x0c096d54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d54u) != 0x6761u) goto yield;
    r7 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c096d56;
}
blk_0c096d56: {
    pc=0x0c096d56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d56u) != 0x6501u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r0);
    cycles -= 1;
    goto blk_0c096d58;
}
blk_0c096d58: {
    pc=0x0c096d58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d58u) != 0x2758u) goto yield;
    t = (r7 & r5) == 0;
    cycles -= 1;
    goto blk_0c096d5a;
}
blk_0c096d5a: {
    pc=0x0c096d5au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d5au) != 0x89a4u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c096ca6u; goto done; }
    goto blk_0c096d5c;
}
blk_0c096d5c: {
    pc=0x0c096d5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d5cu) != 0xd568u) goto yield;
    if (!((uint32_t)(0x0c096f00)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f00)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f00)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c096f00);
    cycles -= 1;
    goto blk_0c096d5e;
}
blk_0c096d5e: {
    pc=0x0c096d5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d5eu) != 0x6452u) goto yield;
    if (!((uint32_t)(r5)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r5)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r5)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r5);
    cycles -= 1;
    goto blk_0c096d60;
}
blk_0c096d60: {
    pc=0x0c096d60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d60u) != 0x2448u) goto yield;
    t = (r4 & r4) == 0;
    cycles -= 1;
    goto blk_0c096d62;
}
blk_0c096d62: {
    pc=0x0c096d62u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d62u) != 0x8b05u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096d70; }
    goto blk_0c096d64;
}
blk_0c096d64: {
    pc=0x0c096d64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d64u) != 0xea78u) goto yield;
    r10 = 120;
    cycles -= 1;
    goto blk_0c096d66;
}
blk_0c096d66: {
    pc=0x0c096d66u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096d66u) != 0x08a7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r10 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096d68;
}
blk_0c096d68: {
    pc=0x0c096d68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d68u) != 0xd866u) goto yield;
    if (!((uint32_t)(0x0c096f04)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f04)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f04)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c096f04);
    cycles -= 1;
    goto blk_0c096d6a;
}
blk_0c096d6a: {
    pc=0x0c096d6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d6au) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c096d6c;
}
blk_0c096d6c: {
    pc=0x0c096d6cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d6cu) != 0xad76u) goto yield;
    if (mmpork_hot_ext_op(0x0c096d6eu) != 0x328cu) goto yield;
    r2 += r8;
    cycles -= 3;
    pc=0x0c09685cu; goto done;
}
blk_0c096d70: {
    pc=0x0c096d70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d70u) != 0xd065u) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c096f08);
    cycles -= 1;
    goto blk_0c096d72;
}
blk_0c096d72: {
    pc=0x0c096d72u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d72u) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096d74u) != 0x6493u) goto yield;
    const uint32_t target = r0;
    pr = 0x0c096d76u;
    r4 = r9;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c096d76: {
    pc=0x0c096d76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d76u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096d78;
}
blk_0c096d78: {
    pc=0x0c096d78u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d78u) != 0x8bf4u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c096d64; }
    goto blk_0c096d7a;
}
blk_0c096d7a: {
    pc=0x0c096d7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d7au) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c096d7c;
}
blk_0c096d7c: {
    pc=0x0c096d7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d7cu) != 0xd763u) goto yield;
    if (!((uint32_t)(0x0c096f0c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f0c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f0c)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c096f0c);
    cycles -= 1;
    goto blk_0c096d7e;
}
blk_0c096d7e: {
    pc=0x0c096d7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d7eu) != 0x6593u) goto yield;
    r5 = r9;
    cycles -= 1;
    goto blk_0c096d80;
}
blk_0c096d80: {
    pc=0x0c096d80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d80u) != 0x6fe3u) goto yield;
    r15 = r14;
    cycles -= 1;
    goto blk_0c096d82;
}
blk_0c096d82: {
    pc=0x0c096d82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d82u) != 0x4f26u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    pr = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096d84;
}
blk_0c096d84: {
    pc=0x0c096d84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d84u) != 0x6ef6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r14 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096d86;
}
blk_0c096d86: {
    pc=0x0c096d86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d86u) != 0x6af6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096d88;
}
blk_0c096d88: {
    pc=0x0c096d88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d88u) != 0x69f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096d8a;
}
blk_0c096d8a: {
    pc=0x0c096d8au;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096d8au) != 0x472bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096d8cu) != 0x68f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = r7;
    r8 = READ_L(r15); r15 += 4;
    cycles -= 2;
    pc = target; goto done;
}
blk_0c096d90: {
    pc=0x0c096d90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d90u) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c096d92;
}
blk_0c096d92: {
    pc=0x0c096d92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d92u) != 0xd95du) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f08)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c096f08);
    cycles -= 1;
    goto blk_0c096d94;
}
blk_0c096d94: {
    pc=0x0c096d94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d94u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096d96u) != 0x0009u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c096d98u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c096d98: {
    pc=0x0c096d98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d98u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c096d9a;
}
blk_0c096d9a: {
    pc=0x0c096d9au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096d9au) != 0x8b53u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c096e44u; goto done; }
    goto blk_0c096d9c;
}
blk_0c096d9c: {
    pc=0x0c096d9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096d9cu) != 0xe278u) goto yield;
    r2 = 120;
    cycles -= 1;
    goto blk_0c096d9e;
}
blk_0c096d9e: {
    pc=0x0c096d9eu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096d9eu) != 0x0827u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r8);
    cycles -= 2;
    goto blk_0c096da0;
}
blk_0c096da0: {
    pc=0x0c096da0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096da0u) != 0xd656u) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096efc)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c096efc);
    cycles -= 1;
    goto blk_0c096da2;
}
blk_0c096da2: {
    pc=0x0c096da2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096da2u) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c096da4;
}
blk_0c096da4: {
    pc=0x0c096da4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096da4u) != 0x326cu) goto yield;
    r2 += r6;
    cycles -= 1;
    goto blk_0c096da6;
}
blk_0c096da6: {
    pc=0x0c096da6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096da6u) != 0x6022u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r2);
    cycles -= 1;
    goto blk_0c096da8;
}
blk_0c096da8: {
    pc=0x0c096da8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096da8u) != 0xd159u) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c096f10);
    cycles -= 1;
    goto blk_0c096daa;
}
blk_0c096daa: {
    pc=0x0c096daau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096daau) != 0x201bu) goto yield;
    r0 |= r1;
    cycles -= 1;
    goto blk_0c096dac;
}
blk_0c096dac: {
    pc=0x0c096dacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096dacu) != 0x2202u) goto yield;
    WRITE_L(r2, r0);
    cycles -= 1;
    goto blk_0c096dae;
}
blk_0c096dae: {
    pc=0x0c096daeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096daeu) != 0xad55u) goto yield;
    if (mmpork_hot_ext_op(0x0c096db0u) != 0x7274u) goto yield;
    r2 += 116;
    cycles -= 3;
    pc=0x0c09685cu; goto done;
}
blk_0c096e00: {
    pc=0x0c096e00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e00u) != 0xd645u) goto yield;
    if (!((uint32_t)(0x0c096f18)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f18)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f18)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c096f18);
    cycles -= 1;
    goto blk_0c096e02;
}
blk_0c096e02: {
    pc=0x0c096e02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e02u) != 0x6483u) goto yield;
    r4 = r8;
    cycles -= 1;
    goto blk_0c096e04;
}
blk_0c096e04: {
    pc=0x0c096e04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e04u) != 0x6fe3u) goto yield;
    r15 = r14;
    cycles -= 1;
    goto blk_0c096e06;
}
blk_0c096e06: {
    pc=0x0c096e06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e06u) != 0x4f26u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    pr = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096e08;
}
blk_0c096e08: {
    pc=0x0c096e08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e08u) != 0x6ef6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r14 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096e0a;
}
blk_0c096e0a: {
    pc=0x0c096e0au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e0au) != 0x6af6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096e0c;
}
blk_0c096e0c: {
    pc=0x0c096e0cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e0cu) != 0x69f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    r9 = READ_L(r15); r15 += 4;
    cycles -= 1;
    goto blk_0c096e0e;
}
blk_0c096e0e: {
    pc=0x0c096e0eu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c096e0eu) != 0x462bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096e10u) != 0x68f6u) goto yield;
    if (!((uint32_t)(r15)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r15)!=0x0c1de160u)) goto yield;
    const uint32_t target = r6;
    r8 = READ_L(r15); r15 += 4;
    cycles -= 2;
    pc = target; goto done;
}
blk_0c096e90: {
    pc=0x0c096e90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e90u) != 0x694cu) goto yield;
    r9 = (uint8_t)r4;
    cycles -= 1;
    goto blk_0c096e92;
}
blk_0c096e92: {
    pc=0x0c096e92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e92u) != 0x160cu) goto yield;
    WRITE_L(r6 + 0x30, r0);
    cycles -= 1;
    goto blk_0c096e94;
}
blk_0c096e94: {
    pc=0x0c096e94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e94u) != 0x3976u) goto yield;
    t = ((uint32_t)r9 > (uint32_t)r7);
    cycles -= 1;
    goto blk_0c096e96;
}
blk_0c096e96: {
    pc=0x0c096e96u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096e96u) != 0x8fd5u) goto yield;
    if (mmpork_hot_ext_op(0x0c096e98u) != 0x2340u) goto yield;
    const int taken = (!t) != 0;
    WRITE_B(r3, (uint8_t)r4);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c096e44u; goto done; }
    goto blk_0c096e9a;
}
blk_0c096e9a: {
    pc=0x0c096e9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e9au) != 0x5763u) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6 + 0xc)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r6 + 0xc);
    cycles -= 1;
    goto blk_0c096e9c;
}
blk_0c096e9c: {
    pc=0x0c096e9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e9cu) != 0xe900u) goto yield;
    r9 = 0;
    cycles -= 1;
    goto blk_0c096e9e;
}
blk_0c096e9e: {
    pc=0x0c096e9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096e9eu) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c096ea0;
}
blk_0c096ea0: {
    pc=0x0c096ea0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ea0u) != 0xe50fu) goto yield;
    r5 = 15;
    cycles -= 1;
    goto blk_0c096ea2;
}
blk_0c096ea2: {
    pc=0x0c096ea2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ea2u) != 0x2390u) goto yield;
    WRITE_B(r3, (uint8_t)r9);
    cycles -= 1;
    goto blk_0c096ea4;
}
blk_0c096ea4: {
    pc=0x0c096ea4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ea4u) != 0x3756u) goto yield;
    t = ((uint32_t)r7 > (uint32_t)r5);
    cycles -= 1;
    goto blk_0c096ea6;
}
blk_0c096ea6: {
    pc=0x0c096ea6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ea6u) != 0x8fabu) goto yield;
    if (mmpork_hot_ext_op(0x0c096ea8u) != 0x1673u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r6 + 0xc, r7);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c096e00; }
    goto blk_0c096eaa;
}
blk_0c096eaa: {
    pc=0x0c096eaau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096eaau) != 0xe800u) goto yield;
    r8 = 0;
    cycles -= 1;
    goto blk_0c096eac;
}
blk_0c096eac: {
    pc=0x0c096eacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096eacu) != 0x2682u) goto yield;
    WRITE_L(r6, r8);
    cycles -= 1;
    pc=0x0c096eaeu; goto done;
}
blk_0c096eda: {
    pc=0x0c096edau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096edau) != 0x506eu) goto yield;
    if (!((uint32_t)(r6 + 0x38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6 + 0x38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6 + 0x38)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r6 + 0x38);
    cycles -= 1;
    goto blk_0c096edc;
}
blk_0c096edc: {
    pc=0x0c096edcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096edcu) != 0x587cu) goto yield;
    if (!((uint32_t)(r7 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7 + 0x30)!=0x0c1de160u)) goto yield;
    r8 = READ_L(r7 + 0x30);
    cycles -= 1;
    goto blk_0c096ede;
}
blk_0c096ede: {
    pc=0x0c096edeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096edeu) != 0x537du) goto yield;
    if (!((uint32_t)(r7 + 0x34)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7 + 0x34)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7 + 0x34)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r7 + 0x34);
    cycles -= 1;
    goto blk_0c096ee0;
}
blk_0c096ee0: {
    pc=0x0c096ee0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ee0u) != 0x380cu) goto yield;
    r8 += r0;
    cycles -= 1;
    goto blk_0c096ee2;
}
blk_0c096ee2: {
    pc=0x0c096ee2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ee2u) != 0x527eu) goto yield;
    if (!((uint32_t)(r7 + 0x38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7 + 0x38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7 + 0x38)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r7 + 0x38);
    cycles -= 1;
    goto blk_0c096ee4;
}
blk_0c096ee4: {
    pc=0x0c096ee4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ee4u) != 0x3a3cu) goto yield;
    r10 += r3;
    cycles -= 1;
    goto blk_0c096ee6;
}
blk_0c096ee6: {
    pc=0x0c096ee6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ee6u) != 0x6562u) goto yield;
    if (!((uint32_t)(r6)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r6)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r6);
    cycles -= 1;
    goto blk_0c096ee8;
}
blk_0c096ee8: {
    pc=0x0c096ee8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ee8u) != 0x302cu) goto yield;
    r0 += r2;
    cycles -= 1;
    goto blk_0c096eea;
}
blk_0c096eea: {
    pc=0x0c096eeau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096eeau) != 0xd109u) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c096f10)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c096f10);
    cycles -= 1;
    goto blk_0c096eec;
}
blk_0c096eec: {
    pc=0x0c096eecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096eecu) != 0x251bu) goto yield;
    r5 |= r1;
    cycles -= 1;
    goto blk_0c096eee;
}
blk_0c096eee: {
    pc=0x0c096eeeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096eeeu) != 0x168cu) goto yield;
    WRITE_L(r6 + 0x30, r8);
    cycles -= 1;
    goto blk_0c096ef0;
}
blk_0c096ef0: {
    pc=0x0c096ef0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ef0u) != 0x6143u) goto yield;
    r1 = r4;
    cycles -= 1;
    goto blk_0c096ef2;
}
blk_0c096ef2: {
    pc=0x0c096ef2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ef2u) != 0x16adu) goto yield;
    WRITE_L(r6 + 0x34, r10);
    cycles -= 1;
    goto blk_0c096ef4;
}
blk_0c096ef4: {
    pc=0x0c096ef4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c096ef4u) != 0x160eu) goto yield;
    WRITE_L(r6 + 0x38, r0);
    cycles -= 1;
    goto blk_0c096ef6;
}
blk_0c096ef6: {
    pc=0x0c096ef6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c096ef6u) != 0xae1bu) goto yield;
    if (mmpork_hot_ext_op(0x0c096ef8u) != 0x2652u) goto yield;
    WRITE_L(r6, r5);
    cycles -= 3;
    pc=0x0c096b30u; goto done;
}
blk_0c0a7252: {
    pc=0x0c0a7252u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7252u) != 0xe504u) goto yield;
    r5 = 4;
    cycles -= 1;
    goto blk_0c0a7254;
}
blk_0c0a7254: {
    pc=0x0c0a7254u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7254u) != 0x2f52u) goto yield;
    WRITE_L(r15, r5);
    cycles -= 1;
    goto blk_0c0a7256;
}
blk_0c0a7256: {
    pc=0x0c0a7256u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7256u) != 0x6793u) goto yield;
    r7 = r9;
    cycles -= 1;
    goto blk_0c0a7258;
}
blk_0c0a7258: {
    pc=0x0c0a7258u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7258u) != 0x65b3u) goto yield;
    r5 = r11;
    cycles -= 1;
    goto blk_0c0a725a;
}
blk_0c0a725a: {
    pc=0x0c0a725au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a725au) != 0xdb4fu) goto yield;
    if (!((uint32_t)(0x0c0a7398)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a7398)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a7398)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0a7398);
    cycles -= 1;
    goto blk_0c0a725c;
}
blk_0c0a725c: {
    pc=0x0c0a725cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a725cu) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0a725e;
}
blk_0c0a725e: {
    pc=0x0c0a725eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a725eu) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7260u) != 0x66d3u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0a7262u;
    r6 = r13;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a7262: {
    pc=0x0c0a7262u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7262u) != 0x60e2u) goto yield;
    if (!((uint32_t)(r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r14);
    cycles -= 1;
    goto blk_0c0a7264;
}
blk_0c0a7264: {
    pc=0x0c0a7264u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7264u) != 0x9886u) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0a7374);
    cycles -= 1;
    goto blk_0c0a7266;
}
blk_0c0a7266: {
    pc=0x0c0a7266u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7266u) != 0x0087u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r0);
    cycles -= 2;
    goto blk_0c0a7268;
}
blk_0c0a7268: {
    pc=0x0c0a7268u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7268u) != 0xd947u) goto yield;
    if (!((uint32_t)(0x0c0a7388)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a7388)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a7388)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0a7388);
    cycles -= 1;
    goto blk_0c0a726a;
}
blk_0c0a726a: {
    pc=0x0c0a726au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a726au) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0a726c;
}
blk_0c0a726c: {
    pc=0x0c0a726cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a726cu) != 0x339cu) goto yield;
    r3 += r9;
    cycles -= 1;
    goto blk_0c0a726e;
}
blk_0c0a726e: {
    pc=0x0c0a726eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a726eu) != 0x5034u) goto yield;
    if (!((uint32_t)(r3 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3 + 0x10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r3 + 0x10);
    cycles -= 1;
    goto blk_0c0a7270;
}
blk_0c0a7270: {
    pc=0x0c0a7270u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7270u) != 0x880fu) goto yield;
    t = (r0 == 15);
    cycles -= 1;
    goto blk_0c0a7272;
}
blk_0c0a7272: {
    pc=0x0c0a7272u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7272u) != 0x8dbau) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7274u) != 0x7f04u) goto yield;
    const int taken = (t) != 0;
    r15 += 4;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0a71eau; goto done; }
    goto blk_0c0a7276;
}
blk_0c0a7276: {
    pc=0x0c0a7276u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7276u) != 0x6b32u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r11 = READ_L(r3);
    cycles -= 1;
    goto blk_0c0a7278;
}
blk_0c0a7278: {
    pc=0x0c0a7278u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7278u) != 0xe00fu) goto yield;
    r0 = 15;
    cycles -= 1;
    goto blk_0c0a727a;
}
blk_0c0a727a: {
    pc=0x0c0a727au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a727au) != 0xd548u) goto yield;
    if (!((uint32_t)(0x0c0a739c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a739c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a739c)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0a739c);
    cycles -= 1;
    goto blk_0c0a727c;
}
blk_0c0a727c: {
    pc=0x0c0a727cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a727cu) != 0xda48u) goto yield;
    if (!((uint32_t)(0x0c0a73a0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a73a0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a73a0)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0a73a0);
    cycles -= 1;
    goto blk_0c0a727e;
}
blk_0c0a727e: {
    pc=0x0c0a727eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a727eu) != 0x2b59u) goto yield;
    r11 &= r5;
    cycles -= 1;
    goto blk_0c0a7280;
}
blk_0c0a7280: {
    pc=0x0c0a7280u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7280u) != 0x23b2u) goto yield;
    WRITE_L(r3, r11);
    cycles -= 1;
    goto blk_0c0a7282;
}
blk_0c0a7282: {
    pc=0x0c0a7282u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7282u) != 0x1304u) goto yield;
    WRITE_L(r3 + 0x10, r0);
    cycles -= 1;
    goto blk_0c0a7284;
}
blk_0c0a7284: {
    pc=0x0c0a7284u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7284u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7286u) != 0x64e2u) goto yield;
    if (!((uint32_t)(r14)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14)!=0x0c1de160u)) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0a7288u;
    r4 = READ_L(r14);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a7288: {
    pc=0x0c0a7288u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7288u) != 0x51e1u) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r14 + 0x4);
    cycles -= 1;
    goto blk_0c0a728a;
}
blk_0c0a728a: {
    pc=0x0c0a728au;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a728au) != 0x0187u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r1);
    cycles -= 2;
    pc=0x0c0a728cu; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0a728c(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0a728cu: goto blk_0c0a728c;
    case 0x0c0a728eu: goto blk_0c0a728e;
    case 0x0c0a7290u: goto blk_0c0a7290;
    case 0x0c0a7292u: goto blk_0c0a7292;
    case 0x0c0a7294u: goto blk_0c0a7294;
    case 0x0c0a7296u: goto blk_0c0a7296;
    case 0x0c0a7298u: goto blk_0c0a7298;
    case 0x0c0a729au: goto blk_0c0a729a;
    case 0x0c0a729cu: goto blk_0c0a729c;
    case 0x0c0a729eu: goto blk_0c0a729e;
    case 0x0c0a72a0u: goto blk_0c0a72a0;
    case 0x0c0a72a2u: goto blk_0c0a72a2;
    case 0x0c0a72a4u: goto blk_0c0a72a4;
    case 0x0c0a72a6u: goto blk_0c0a72a6;
    case 0x0c0a72a8u: goto blk_0c0a72a8;
    case 0x0c0a72aau: goto blk_0c0a72aa;
    case 0x0c0a76c8u: goto blk_0c0a76c8;
    case 0x0c0a76d4u: goto blk_0c0a76d4;
    case 0x0c0a7722u: goto blk_0c0a7722;
    case 0x0c0a7724u: goto blk_0c0a7724;
    case 0x0c0a7726u: goto blk_0c0a7726;
    case 0x0c0a7728u: goto blk_0c0a7728;
    case 0x0c0a772au: goto blk_0c0a772a;
    case 0x0c0a772cu: goto blk_0c0a772c;
    case 0x0c0a772eu: goto blk_0c0a772e;
    case 0x0c0a7770u: goto blk_0c0a7770;
    case 0x0c0a7772u: goto blk_0c0a7772;
    case 0x0c0a7774u: goto blk_0c0a7774;
    case 0x0c0a7776u: goto blk_0c0a7776;
    case 0x0c0a7778u: goto blk_0c0a7778;
    case 0x0c0a777au: goto blk_0c0a777a;
    case 0x0c0a777cu: goto blk_0c0a777c;
    case 0x0c0a777eu: goto blk_0c0a777e;
    case 0x0c0a7780u: goto blk_0c0a7780;
    case 0x0c0a7782u: goto blk_0c0a7782;
    case 0x0c0a7784u: goto blk_0c0a7784;
    case 0x0c0a7790u: goto blk_0c0a7790;
    case 0x0c0a7792u: goto blk_0c0a7792;
    case 0x0c0a77c2u: goto blk_0c0a77c2;
    case 0x0c0a77c4u: goto blk_0c0a77c4;
    case 0x0c0a77c6u: goto blk_0c0a77c6;
    case 0x0c0a77c8u: goto blk_0c0a77c8;
    case 0x0c0a77cau: goto blk_0c0a77ca;
    case 0x0c0a77ccu: goto blk_0c0a77cc;
    case 0x0c0a77ceu: goto blk_0c0a77ce;
    case 0x0c0a7870u: goto blk_0c0a7870;
    case 0x0c0a7872u: goto blk_0c0a7872;
    case 0x0c0a7874u: goto blk_0c0a7874;
    case 0x0c0a7876u: goto blk_0c0a7876;
    case 0x0c0a7878u: goto blk_0c0a7878;
    case 0x0c0a787au: goto blk_0c0a787a;
    case 0x0c0a787cu: goto blk_0c0a787c;
    case 0x0c0a787eu: goto blk_0c0a787e;
    case 0x0c0a7880u: goto blk_0c0a7880;
    case 0x0c0a7882u: goto blk_0c0a7882;
    case 0x0c0a7884u: goto blk_0c0a7884;
    case 0x0c0a7886u: goto blk_0c0a7886;
    case 0x0c0a7888u: goto blk_0c0a7888;
    case 0x0c0a788au: goto blk_0c0a788a;
    case 0x0c0a788cu: goto blk_0c0a788c;
    case 0x0c0a788eu: goto blk_0c0a788e;
    case 0x0c0a7890u: goto blk_0c0a7890;
    case 0x0c0a7892u: goto blk_0c0a7892;
    case 0x0c0a7894u: goto blk_0c0a7894;
    case 0x0c0a78f0u: goto blk_0c0a78f0;
    case 0x0c0a78f2u: goto blk_0c0a78f2;
    case 0x0c0a78f4u: goto blk_0c0a78f4;
    case 0x0c0a78f6u: goto blk_0c0a78f6;
    case 0x0c0a78f8u: goto blk_0c0a78f8;
    case 0x0c0a78fau: goto blk_0c0a78fa;
    case 0x0c0a78fcu: goto blk_0c0a78fc;
    case 0x0c0a78feu: goto blk_0c0a78fe;
    case 0x0c0a7900u: goto blk_0c0a7900;
    case 0x0c0a7902u: goto blk_0c0a7902;
    case 0x0c0a7904u: goto blk_0c0a7904;
    case 0x0c0a7906u: goto blk_0c0a7906;
    case 0x0c0a7908u: goto blk_0c0a7908;
    case 0x0c0a790au: goto blk_0c0a790a;
    case 0x0c0a790cu: goto blk_0c0a790c;
    case 0x0c0a7910u: goto blk_0c0a7910;
    case 0x0c0a7912u: goto blk_0c0a7912;
    case 0x0c0a7914u: goto blk_0c0a7914;
    case 0x0c0a7916u: goto blk_0c0a7916;
    case 0x0c0a7918u: goto blk_0c0a7918;
    case 0x0c0a791au: goto blk_0c0a791a;
    case 0x0c0a791cu: goto blk_0c0a791c;
    case 0x0c0a7920u: goto blk_0c0a7920;
    case 0x0c0a7922u: goto blk_0c0a7922;
    case 0x0c0a7924u: goto blk_0c0a7924;
    case 0x0c0a7956u: goto blk_0c0a7956;
    case 0x0c0a7ac8u: goto blk_0c0a7ac8;
    case 0x0c0a7acau: goto blk_0c0a7aca;
    case 0x0c0a7accu: goto blk_0c0a7acc;
    case 0x0c0a7aceu: goto blk_0c0a7ace;
    case 0x0c0a9080u: goto blk_0c0a9080;
    case 0x0c0a9082u: goto blk_0c0a9082;
    case 0x0c0a9084u: goto blk_0c0a9084;
    case 0x0c0a9086u: goto blk_0c0a9086;
    case 0x0c0a908au: goto blk_0c0a908a;
    case 0x0c0a908cu: goto blk_0c0a908c;
    case 0x0c0a908eu: goto blk_0c0a908e;
    case 0x0c0a9090u: goto blk_0c0a9090;
    case 0x0c0a90a4u: goto blk_0c0a90a4;
    case 0x0c0a90b4u: goto blk_0c0a90b4;
    case 0x0c0a90b6u: goto blk_0c0a90b6;
    case 0x0c0a90b8u: goto blk_0c0a90b8;
    case 0x0c0aa57eu: goto blk_0c0aa57e;
    case 0x0c0aa580u: goto blk_0c0aa580;
    case 0x0c0aa582u: goto blk_0c0aa582;
    case 0x0c0aa7f8u: goto blk_0c0aa7f8;
    case 0x0c0aa7fau: goto blk_0c0aa7fa;
    case 0x0c0aa8a8u: goto blk_0c0aa8a8;
    case 0x0c0aa8aau: goto blk_0c0aa8aa;
    case 0x0c0b0e82u: goto blk_0c0b0e82;
    case 0x0c0b0e84u: goto blk_0c0b0e84;
    case 0x0c0b0e86u: goto blk_0c0b0e86;
    case 0x0c0b0e88u: goto blk_0c0b0e88;
    case 0x0c0b0e8au: goto blk_0c0b0e8a;
    case 0x0c0b0e8cu: goto blk_0c0b0e8c;
    case 0x0c0b0e8eu: goto blk_0c0b0e8e;
    case 0x0c0b0e90u: goto blk_0c0b0e90;
    case 0x0c0b0e92u: goto blk_0c0b0e92;
    case 0x0c0b0e94u: goto blk_0c0b0e94;
    case 0x0c0b0e96u: goto blk_0c0b0e96;
    case 0x0c0b0e98u: goto blk_0c0b0e98;
    case 0x0c0b0e9au: goto blk_0c0b0e9a;
    case 0x0c0b0e9cu: goto blk_0c0b0e9c;
    case 0x0c0b13b0u: goto blk_0c0b13b0;
    default: goto done;
    }
blk_0c0a728c: {
    pc=0x0c0a728cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a728cu) != 0x9073u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0a7376);
    cycles -= 1;
    goto blk_0c0a728e;
}
blk_0c0a728e: {
    pc=0x0c0a728eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a728eu) != 0x041au) goto yield;
    r4 = macl;
    cycles -= 1;
    goto blk_0c0a7290;
}
blk_0c0a7290: {
    pc=0x0c0a7290u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7290u) != 0x349cu) goto yield;
    r4 += r9;
    cycles -= 1;
    goto blk_0c0a7292;
}
blk_0c0a7292: {
    pc=0x0c0a7292u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7292u) != 0x074eu) goto yield;
    if (!((uint32_t)(r0 + r4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r4)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r0 + r4);
    cycles -= 1;
    goto blk_0c0a7294;
}
blk_0c0a7294: {
    pc=0x0c0a7294u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7294u) != 0x6d43u) goto yield;
    r13 = r4;
    cycles -= 1;
    goto blk_0c0a7296;
}
blk_0c0a7296: {
    pc=0x0c0a7296u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7296u) != 0x966fu) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0a7378);
    cycles -= 1;
    goto blk_0c0a7298;
}
blk_0c0a7298: {
    pc=0x0c0a7298u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7298u) != 0x0787u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r7);
    cycles -= 2;
    goto blk_0c0a729a;
}
blk_0c0a729a: {
    pc=0x0c0a729au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a729au) != 0x3d6cu) goto yield;
    r13 += r6;
    cycles -= 1;
    goto blk_0c0a729c;
}
blk_0c0a729c: {
    pc=0x0c0a729cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a729cu) != 0x63d2u) goto yield;
    if (!((uint32_t)(r13)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r13)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r13)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r13);
    cycles -= 1;
    goto blk_0c0a729e;
}
blk_0c0a729e: {
    pc=0x0c0a729eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a729eu) != 0x021au) goto yield;
    r2 = macl;
    cycles -= 1;
    goto blk_0c0a72a0;
}
blk_0c0a72a0: {
    pc=0x0c0a72a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72a0u) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c0a72a2;
}
blk_0c0a72a2: {
    pc=0x0c0a72a2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72a2u) != 0x329cu) goto yield;
    r2 += r9;
    cycles -= 1;
    goto blk_0c0a72a4;
}
blk_0c0a72a4: {
    pc=0x0c0a72a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72a4u) != 0x326cu) goto yield;
    r2 += r6;
    cycles -= 1;
    goto blk_0c0a72a6;
}
blk_0c0a72a6: {
    pc=0x0c0a72a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72a6u) != 0x2d32u) goto yield;
    WRITE_L(r13, r3);
    cycles -= 1;
    goto blk_0c0a72a8;
}
blk_0c0a72a8: {
    pc=0x0c0a72a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72a8u) != 0x7203u) goto yield;
    r2 += 3;
    cycles -= 1;
    goto blk_0c0a72aa;
}
blk_0c0a72aa: {
    pc=0x0c0a72aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a72aau) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 1;
    pc=0x0c0a72acu; goto done;
}
blk_0c0a76c8: {
    pc=0x0c0a76c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a76c8u) != 0x8807u) goto yield;
    t = (r0 == 7);
    cycles -= 1;
    pc=0x0c0a76cau; goto done;
}
blk_0c0a76d4: {
    pc=0x0c0a76d4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a76d4u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a76d6u) != 0xe503u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0a76d8u;
    r5 = 3;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a7722: {
    pc=0x0c0a7722u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7722u) != 0x036cu) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r0 + r6);
    cycles -= 1;
    goto blk_0c0a7724;
}
blk_0c0a7724: {
    pc=0x0c0a7724u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7724u) != 0xe003u) goto yield;
    r0 = 3;
    cycles -= 1;
    goto blk_0c0a7726;
}
blk_0c0a7726: {
    pc=0x0c0a7726u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7726u) != 0x3306u) goto yield;
    t = ((uint32_t)r3 > (uint32_t)r0);
    cycles -= 1;
    goto blk_0c0a7728;
}
blk_0c0a7728: {
    pc=0x0c0a7728u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7728u) != 0x89f2u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0a7710u; goto done; }
    goto blk_0c0a772a;
}
blk_0c0a772a: {
    pc=0x0c0a772au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a772au) != 0xc702u) goto yield;
    r0 = 0x0c0a7734;
    cycles -= 1;
    goto blk_0c0a772c;
}
blk_0c0a772c: {
    pc=0x0c0a772cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a772cu) != 0x053cu) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0a772e;
}
blk_0c0a772e: {
    pc=0x0c0a772eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a772eu) != 0x0523u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7730u) != 0x0009u) goto yield;
    const uint32_t target = r5 + 0x0c0a7732u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a7770: {
    pc=0x0c0a7770u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7770u) != 0x9d51u) goto yield;
    r13 = (int32_t)(int16_t)READ_W_PC(0x0c0a7816);
    cycles -= 1;
    goto blk_0c0a7772;
}
blk_0c0a7772: {
    pc=0x0c0a7772u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7772u) != 0x0bd7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r13 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0a7774;
}
blk_0c0a7774: {
    pc=0x0c0a7774u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7774u) != 0xd32eu) goto yield;
    if (!((uint32_t)(0x0c0a7830)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a7830)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a7830)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c0a7830);
    cycles -= 1;
    goto blk_0c0a7776;
}
blk_0c0a7776: {
    pc=0x0c0a7776u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7776u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0a7778;
}
blk_0c0a7778: {
    pc=0x0c0a7778u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7778u) != 0x9a52u) goto yield;
    r10 = (int32_t)(int16_t)READ_W_PC(0x0c0a7820);
    cycles -= 1;
    goto blk_0c0a777a;
}
blk_0c0a777a: {
    pc=0x0c0a777au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a777au) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0a777c;
}
blk_0c0a777c: {
    pc=0x0c0a777cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a777cu) != 0x0cacu) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r0 + r10);
    cycles -= 1;
    goto blk_0c0a777e;
}
blk_0c0a777e: {
    pc=0x0c0a777eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a777eu) != 0x924eu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0a781e);
    cycles -= 1;
    goto blk_0c0a7780;
}
blk_0c0a7780: {
    pc=0x0c0a7780u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7780u) != 0x2cc8u) goto yield;
    t = (r12 & r12) == 0;
    cycles -= 1;
    goto blk_0c0a7782;
}
blk_0c0a7782: {
    pc=0x0c0a7782u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7782u) != 0x89edu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0a7760u; goto done; }
    goto blk_0c0a7784;
}
blk_0c0a7784: {
    pc=0x0c0a7784u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7784u) != 0xae77u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7786u) != 0x7e10u) goto yield;
    r14 += 16;
    cycles -= 3;
    pc=0x0c0a7476u; goto done;
}
blk_0c0a7790: {
    pc=0x0c0a7790u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7790u) != 0x9547u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0a7822);
    cycles -= 1;
    goto blk_0c0a7792;
}
blk_0c0a7792: {
    pc=0x0c0a7792u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7792u) != 0xafd7u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7794u) != 0x64b3u) goto yield;
    r4 = r11;
    cycles -= 3;
    pc=0x0c0a7744u; goto done;
}
blk_0c0a77c2: {
    pc=0x0c0a77c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77c2u) != 0x0d5cu) goto yield;
    r13 = (int32_t)(int8_t)READ_B(r0 + r5);
    cycles -= 1;
    goto blk_0c0a77c4;
}
blk_0c0a77c4: {
    pc=0x0c0a77c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77c4u) != 0x036cu) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r0 + r6);
    cycles -= 1;
    goto blk_0c0a77c6;
}
blk_0c0a77c6: {
    pc=0x0c0a77c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77c6u) != 0x2d38u) goto yield;
    t = (r13 & r3) == 0;
    cycles -= 1;
    goto blk_0c0a77c8;
}
blk_0c0a77c8: {
    pc=0x0c0a77c8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77c8u) != 0x89dcu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0a7784; }
    goto blk_0c0a77ca;
}
blk_0c0a77ca: {
    pc=0x0c0a77cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77cau) != 0x70dcu) goto yield;
    r0 += -36;
    cycles -= 1;
    goto blk_0c0a77cc;
}
blk_0c0a77cc: {
    pc=0x0c0a77ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77ccu) != 0xe201u) goto yield;
    r2 = 1;
    cycles -= 1;
    goto blk_0c0a77ce;
}
blk_0c0a77ce: {
    pc=0x0c0a77ceu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77ceu) != 0xaf85u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a77d0u) != 0x0625u) goto yield;
    WRITE_W(r0 + r6, (uint16_t)r2);
    cycles -= 3;
    pc=0x0c0a76dcu; goto done;
}
blk_0c0a7870: {
    pc=0x0c0a7870u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7870u) != 0x92a2u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0a79b8);
    cycles -= 1;
    goto blk_0c0a7872;
}
blk_0c0a7872: {
    pc=0x0c0a7872u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7872u) != 0x0927u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0a7874;
}
blk_0c0a7874: {
    pc=0x0c0a7874u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7874u) != 0xd754u) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0a79c8);
    cycles -= 1;
    goto blk_0c0a7876;
}
blk_0c0a7876: {
    pc=0x0c0a7876u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7876u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0a7878;
}
blk_0c0a7878: {
    pc=0x0c0a7878u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7878u) != 0x959fu) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0a79ba);
    cycles -= 1;
    goto blk_0c0a787a;
}
blk_0c0a787a: {
    pc=0x0c0a787au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a787au) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0a787c;
}
blk_0c0a787c: {
    pc=0x0c0a787cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a787cu) != 0x045cu) goto yield;
    r4 = (int32_t)(int8_t)READ_B(r0 + r5);
    cycles -= 1;
    goto blk_0c0a787e;
}
blk_0c0a787e: {
    pc=0x0c0a787eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a787eu) != 0x2448u) goto yield;
    t = (r4 & r4) == 0;
    cycles -= 1;
    goto blk_0c0a7880;
}
blk_0c0a7880: {
    pc=0x0c0a7880u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7880u) != 0x8928u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0a78d4u; goto done; }
    goto blk_0c0a7882;
}
blk_0c0a7882: {
    pc=0x0c0a7882u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7882u) != 0x0b27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0a7884;
}
blk_0c0a7884: {
    pc=0x0c0a7884u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7884u) != 0xd151u) goto yield;
    if (!((uint32_t)(0x0c0a79cc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a79cc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a79cc)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0a79cc);
    cycles -= 1;
    goto blk_0c0a7886;
}
blk_0c0a7886: {
    pc=0x0c0a7886u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7886u) != 0x0a1au) goto yield;
    r10 = macl;
    cycles -= 1;
    goto blk_0c0a7888;
}
blk_0c0a7888: {
    pc=0x0c0a7888u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7888u) != 0x3a7cu) goto yield;
    r10 += r7;
    cycles -= 1;
    goto blk_0c0a788a;
}
blk_0c0a788a: {
    pc=0x0c0a788au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a788au) != 0x60a2u) goto yield;
    if (!((uint32_t)(r10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r10);
    cycles -= 1;
    goto blk_0c0a788c;
}
blk_0c0a788c: {
    pc=0x0c0a788cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a788cu) != 0xe201u) goto yield;
    r2 = 1;
    cycles -= 1;
    goto blk_0c0a788e;
}
blk_0c0a788e: {
    pc=0x0c0a788eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a788eu) != 0x201bu) goto yield;
    r0 |= r1;
    cycles -= 1;
    goto blk_0c0a7890;
}
blk_0c0a7890: {
    pc=0x0c0a7890u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7890u) != 0x2a02u) goto yield;
    WRITE_L(r10, r0);
    cycles -= 1;
    goto blk_0c0a7892;
}
blk_0c0a7892: {
    pc=0x0c0a7892u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7892u) != 0x9093u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0a79bc);
    cycles -= 1;
    goto blk_0c0a7894;
}
blk_0c0a7894: {
    pc=0x0c0a7894u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7894u) != 0x0a25u) goto yield;
    WRITE_W(r0 + r10, (uint16_t)r2);
    cycles -= 1;
    pc=0x0c0a7896u; goto done;
}
blk_0c0a78f0: {
    pc=0x0c0a78f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78f0u) != 0x9262u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0a79b8);
    cycles -= 1;
    goto blk_0c0a78f2;
}
blk_0c0a78f2: {
    pc=0x0c0a78f2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78f2u) != 0x0927u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0a78f4;
}
blk_0c0a78f4: {
    pc=0x0c0a78f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78f4u) != 0xd334u) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a79c8)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c0a79c8);
    cycles -= 1;
    goto blk_0c0a78f6;
}
blk_0c0a78f6: {
    pc=0x0c0a78f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78f6u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0a78f8;
}
blk_0c0a78f8: {
    pc=0x0c0a78f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78f8u) != 0x955fu) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0a79ba);
    cycles -= 1;
    goto blk_0c0a78fa;
}
blk_0c0a78fa: {
    pc=0x0c0a78fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78fau) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0a78fc;
}
blk_0c0a78fc: {
    pc=0x0c0a78fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78fcu) != 0x0c5cu) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r0 + r5);
    cycles -= 1;
    goto blk_0c0a78fe;
}
blk_0c0a78fe: {
    pc=0x0c0a78feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a78feu) != 0x2cc8u) goto yield;
    t = (r12 & r12) == 0;
    cycles -= 1;
    goto blk_0c0a7900;
}
blk_0c0a7900: {
    pc=0x0c0a7900u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7900u) != 0x8906u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0a7910; }
    goto blk_0c0a7902;
}
blk_0c0a7902: {
    pc=0x0c0a7902u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7902u) != 0x0b27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0a7904;
}
blk_0c0a7904: {
    pc=0x0c0a7904u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7904u) != 0xeaffu) goto yield;
    r10 = -1;
    cycles -= 1;
    goto blk_0c0a7906;
}
blk_0c0a7906: {
    pc=0x0c0a7906u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7906u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0a7908;
}
blk_0c0a7908: {
    pc=0x0c0a7908u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7908u) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0a790a;
}
blk_0c0a790a: {
    pc=0x0c0a790au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a790au) != 0x72ccu) goto yield;
    r2 += -52;
    cycles -= 1;
    goto blk_0c0a790c;
}
blk_0c0a790c: {
    pc=0x0c0a790cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a790cu) != 0xafc3u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a790eu) != 0x02a5u) goto yield;
    WRITE_W(r0 + r2, (uint16_t)r10);
    cycles -= 3;
    pc=0x0c0a7896u; goto done;
}
blk_0c0a7910: {
    pc=0x0c0a7910u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7910u) != 0x0b27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0a7912;
}
blk_0c0a7912: {
    pc=0x0c0a7912u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7912u) != 0xe10eu) goto yield;
    r1 = 14;
    cycles -= 1;
    goto blk_0c0a7914;
}
blk_0c0a7914: {
    pc=0x0c0a7914u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7914u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0a7916;
}
blk_0c0a7916: {
    pc=0x0c0a7916u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7916u) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0a7918;
}
blk_0c0a7918: {
    pc=0x0c0a7918u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7918u) != 0x1014u) goto yield;
    WRITE_L(r0 + 0x10, r1);
    cycles -= 1;
    goto blk_0c0a791a;
}
blk_0c0a791a: {
    pc=0x0c0a791au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a791au) != 0xd02eu) goto yield;
    if (!((uint32_t)(0x0c0a79d4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a79d4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a79d4)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0a79d4);
    cycles -= 1;
    goto blk_0c0a791c;
}
blk_0c0a791c: {
    pc=0x0c0a791cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a791cu) != 0xada8u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a791eu) != 0x64b3u) goto yield;
    r4 = r11;
    cycles -= 3;
    pc=0x0c0a7470u; goto done;
}
blk_0c0a7920: {
    pc=0x0c0a7920u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7920u) != 0xdd2eu) goto yield;
    if (!((uint32_t)(0x0c0a79dc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a79dc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a79dc)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0a79dc);
    cycles -= 1;
    goto blk_0c0a7922;
}
blk_0c0a7922: {
    pc=0x0c0a7922u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7922u) != 0x9a49u) goto yield;
    r10 = (int32_t)(int16_t)READ_W_PC(0x0c0a79b8);
    cycles -= 1;
    goto blk_0c0a7924;
}
blk_0c0a7924: {
    pc=0x0c0a7924u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7924u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7926u) != 0x0009u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0a7928u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a7956: {
    pc=0x0c0a7956u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7956u) != 0x322cu) goto yield;
    r2 += r2;
    cycles -= 1;
    pc=0x0c0a7958u; goto done;
}
blk_0c0a7ac8: {
    pc=0x0c0a7ac8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7ac8u) != 0x8b4bu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0a7b62u; goto done; }
    goto blk_0c0a7aca;
}
blk_0c0a7aca: {
    pc=0x0c0a7acau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7acau) != 0x70dcu) goto yield;
    r0 += -36;
    cycles -= 1;
    goto blk_0c0a7acc;
}
blk_0c0a7acc: {
    pc=0x0c0a7accu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7accu) != 0xe1ffu) goto yield;
    r1 = -1;
    cycles -= 1;
    goto blk_0c0a7ace;
}
blk_0c0a7ace: {
    pc=0x0c0a7aceu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7aceu) != 0xafd7u) goto yield;
    if (mmpork_hot_ext_op(0x0c0a7ad0u) != 0x0815u) goto yield;
    WRITE_W(r0 + r8, (uint16_t)r1);
    cycles -= 3;
    pc=0x0c0a7a80u; goto done;
}
blk_0c0a9080: {
    pc=0x0c0a9080u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9080u) != 0x905du) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0a913e);
    cycles -= 1;
    goto blk_0c0a9082;
}
blk_0c0a9082: {
    pc=0x0c0a9082u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9082u) != 0x068du) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r0 + r8);
    cycles -= 1;
    goto blk_0c0a9084;
}
blk_0c0a9084: {
    pc=0x0c0a9084u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9084u) != 0xd835u) goto yield;
    if (!((uint32_t)(0x0c0a915c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0a915c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0a915c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0a915c);
    cycles -= 1;
    goto blk_0c0a9086;
}
blk_0c0a9086: {
    pc=0x0c0a9086u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9086u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9088u) != 0xe502u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0a908au;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a908a: {
    pc=0x0c0a908au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a908au) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0a908c;
}
blk_0c0a908c: {
    pc=0x0c0a908cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a908cu) != 0x89efu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0a906eu; goto done; }
    goto blk_0c0a908e;
}
blk_0c0a908e: {
    pc=0x0c0a908eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a908eu) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c0a9090;
}
blk_0c0a9090: {
    pc=0x0c0a9090u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9090u) != 0xafedu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a9092u) != 0x2910u) goto yield;
    WRITE_B(r9, (uint8_t)r1);
    cycles -= 3;
    pc=0x0c0a906eu; goto done;
}
blk_0c0a90a4: {
    pc=0x0c0a90a4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90a4u) != 0x4c0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90a6u) != 0xe53cu) goto yield;
    const uint32_t target = r12;
    pr = 0x0c0a90a8u;
    r5 = 60;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0a90b4: {
    pc=0x0c0a90b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90b4u) != 0x6190u) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r9);
    cycles -= 1;
    goto blk_0c0a90b6;
}
blk_0c0a90b6: {
    pc=0x0c0a90b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90b6u) != 0x2801u) goto yield;
    WRITE_W(r8, (uint16_t)r0);
    cycles -= 1;
    goto blk_0c0a90b8;
}
blk_0c0a90b8: {
    pc=0x0c0a90b8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90b8u) != 0xafeau) goto yield;
    if (mmpork_hot_ext_op(0x0c0a90bau) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 3;
    goto blk_0c0a9090;
}
blk_0c0aa57e: {
    pc=0x0c0aa57eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa57eu) != 0x6540u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c0aa580;
}
blk_0c0aa580: {
    pc=0x0c0aa580u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa580u) != 0x7501u) goto yield;
    r5 += 1;
    cycles -= 1;
    goto blk_0c0aa582;
}
blk_0c0aa582: {
    pc=0x0c0aa582u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa582u) != 0xafc9u) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa584u) != 0x2450u) goto yield;
    WRITE_B(r4, (uint8_t)r5);
    cycles -= 3;
    pc=0x0c0aa518u; goto done;
}
blk_0c0aa7f8: {
    pc=0x0c0aa7f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa7f8u) != 0x1f21u) goto yield;
    WRITE_L(r15 + 0x4, r2);
    cycles -= 1;
    goto blk_0c0aa7fa;
}
blk_0c0aa7fa: {
    pc=0x0c0aa7fau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa7fau) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa7fcu) != 0x578eu) goto yield;
    if (!((uint32_t)(r8 + 0x38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x38)!=0x0c1de160u)) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0aa7feu;
    r7 = READ_L(r8 + 0x38);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0aa8a8: {
    pc=0x0c0aa8a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa8a8u) != 0x1f21u) goto yield;
    WRITE_L(r15 + 0x4, r2);
    cycles -= 1;
    goto blk_0c0aa8aa;
}
blk_0c0aa8aa: {
    pc=0x0c0aa8aau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa8aau) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0aa8acu) != 0x579eu) goto yield;
    if (!((uint32_t)(r9 + 0x38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9 + 0x38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9 + 0x38)!=0x0c1de160u)) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0aa8aeu;
    r7 = READ_L(r9 + 0x38);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b0e82: {
    pc=0x0c0b0e82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e82u) != 0x66a3u) goto yield;
    r6 = r10;
    cycles -= 1;
    goto blk_0c0b0e84;
}
blk_0c0b0e84: {
    pc=0x0c0b0e84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e84u) != 0x7498u) goto yield;
    r4 += -104;
    cycles -= 1;
    goto blk_0c0b0e86;
}
blk_0c0b0e86: {
    pc=0x0c0b0e86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e86u) != 0x504cu) goto yield;
    if (!((uint32_t)(r4 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r4 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r4 + 0x30)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r4 + 0x30);
    cycles -= 1;
    goto blk_0c0b0e88;
}
blk_0c0b0e88: {
    pc=0x0c0b0e88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e88u) != 0xe507u) goto yield;
    r5 = 7;
    cycles -= 1;
    goto blk_0c0b0e8a;
}
blk_0c0b0e8a: {
    pc=0x0c0b0e8au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e8au) != 0x746cu) goto yield;
    r4 += 108;
    cycles -= 1;
    goto blk_0c0b0e8c;
}
blk_0c0b0e8c: {
    pc=0x0c0b0e8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e8cu) != 0x2402u) goto yield;
    WRITE_L(r4, r0);
    cycles -= 1;
    goto blk_0c0b0e8e;
}
blk_0c0b0e8e: {
    pc=0x0c0b0e8eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e8eu) != 0x906eu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0b0f6e);
    cycles -= 1;
    goto blk_0c0b0e90;
}
blk_0c0b0e90: {
    pc=0x0c0b0e90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e90u) != 0x7494u) goto yield;
    r4 += -108;
    cycles -= 1;
    goto blk_0c0b0e92;
}
blk_0c0b0e92: {
    pc=0x0c0b0e92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e92u) != 0x0414u) goto yield;
    WRITE_B(r0 + r4, (uint8_t)r1);
    cycles -= 1;
    goto blk_0c0b0e94;
}
blk_0c0b0e94: {
    pc=0x0c0b0e94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e94u) != 0xd839u) goto yield;
    if (!((uint32_t)(0x0c0b0f7c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b0f7c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b0f7c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b0f7c);
    cycles -= 1;
    goto blk_0c0b0e96;
}
blk_0c0b0e96: {
    pc=0x0c0b0e96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e96u) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c0b0e98;
}
blk_0c0b0e98: {
    pc=0x0c0b0e98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e98u) != 0x2f72u) goto yield;
    WRITE_L(r15, r7);
    cycles -= 1;
    goto blk_0c0b0e9a;
}
blk_0c0b0e9a: {
    pc=0x0c0b0e9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e9au) != 0x1fb1u) goto yield;
    WRITE_L(r15 + 0x4, r11);
    cycles -= 1;
    goto blk_0c0b0e9c;
}
blk_0c0b0e9c: {
    pc=0x0c0b0e9cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e9cu) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b0e9eu) != 0x67c3u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0b0ea0u;
    r7 = r12;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b13b0: {
    pc=0x0c0b13b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b13b0u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    pc=0x0c0b13b2u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0b13fe(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0b13feu: goto blk_0c0b13fe;
    case 0x0c0b1400u: goto blk_0c0b1400;
    case 0x0c0b1402u: goto blk_0c0b1402;
    case 0x0c0b141cu: goto blk_0c0b141c;
    case 0x0c0b141eu: goto blk_0c0b141e;
    case 0x0c0b1420u: goto blk_0c0b1420;
    case 0x0c0b1422u: goto blk_0c0b1422;
    case 0x0c0b1424u: goto blk_0c0b1424;
    case 0x0c0b1426u: goto blk_0c0b1426;
    case 0x0c0b1428u: goto blk_0c0b1428;
    case 0x0c0b142au: goto blk_0c0b142a;
    case 0x0c0b142cu: goto blk_0c0b142c;
    case 0x0c0b142eu: goto blk_0c0b142e;
    case 0x0c0b1430u: goto blk_0c0b1430;
    case 0x0c0b1432u: goto blk_0c0b1432;
    case 0x0c0b1434u: goto blk_0c0b1434;
    case 0x0c0b1436u: goto blk_0c0b1436;
    case 0x0c0b1438u: goto blk_0c0b1438;
    case 0x0c0b1468u: goto blk_0c0b1468;
    case 0x0c0b1470u: goto blk_0c0b1470;
    case 0x0c0b1472u: goto blk_0c0b1472;
    case 0x0c0b1474u: goto blk_0c0b1474;
    case 0x0c0b1486u: goto blk_0c0b1486;
    case 0x0c0b14b4u: goto blk_0c0b14b4;
    case 0x0c0b14b6u: goto blk_0c0b14b6;
    case 0x0c0b14b8u: goto blk_0c0b14b8;
    case 0x0c0b14bau: goto blk_0c0b14ba;
    case 0x0c0b14bcu: goto blk_0c0b14bc;
    case 0x0c0b14beu: goto blk_0c0b14be;
    case 0x0c0b14c0u: goto blk_0c0b14c0;
    case 0x0c0b14c2u: goto blk_0c0b14c2;
    case 0x0c0b14c4u: goto blk_0c0b14c4;
    case 0x0c0b14c6u: goto blk_0c0b14c6;
    case 0x0c0b14c8u: goto blk_0c0b14c8;
    case 0x0c0b14e0u: goto blk_0c0b14e0;
    case 0x0c0b14e2u: goto blk_0c0b14e2;
    case 0x0c0b14e4u: goto blk_0c0b14e4;
    case 0x0c0b157cu: goto blk_0c0b157c;
    case 0x0c0b1594u: goto blk_0c0b1594;
    case 0x0c0b1596u: goto blk_0c0b1596;
    case 0x0c0b1598u: goto blk_0c0b1598;
    case 0x0c0b159au: goto blk_0c0b159a;
    case 0x0c0b15e0u: goto blk_0c0b15e0;
    case 0x0c0b15e2u: goto blk_0c0b15e2;
    case 0x0c0b15e4u: goto blk_0c0b15e4;
    case 0x0c0b15e6u: goto blk_0c0b15e6;
    case 0x0c0b15e8u: goto blk_0c0b15e8;
    case 0x0c0b15eau: goto blk_0c0b15ea;
    case 0x0c0b15ecu: goto blk_0c0b15ec;
    case 0x0c0b15eeu: goto blk_0c0b15ee;
    case 0x0c0b1626u: goto blk_0c0b1626;
    case 0x0c0b162au: goto blk_0c0b162a;
    case 0x0c0b162cu: goto blk_0c0b162c;
    case 0x0c0b1664u: goto blk_0c0b1664;
    case 0x0c0b1666u: goto blk_0c0b1666;
    case 0x0c0b1668u: goto blk_0c0b1668;
    case 0x0c0b166au: goto blk_0c0b166a;
    case 0x0c0b1676u: goto blk_0c0b1676;
    case 0x0c0b16a4u: goto blk_0c0b16a4;
    case 0x0c0b16a6u: goto blk_0c0b16a6;
    case 0x0c0b16a8u: goto blk_0c0b16a8;
    case 0x0c0b16aau: goto blk_0c0b16aa;
    case 0x0c0b16acu: goto blk_0c0b16ac;
    case 0x0c0b16aeu: goto blk_0c0b16ae;
    case 0x0c0b16b0u: goto blk_0c0b16b0;
    case 0x0c0b16b2u: goto blk_0c0b16b2;
    case 0x0c0b16b4u: goto blk_0c0b16b4;
    case 0x0c0b16b6u: goto blk_0c0b16b6;
    case 0x0c0b16b8u: goto blk_0c0b16b8;
    case 0x0c0b1770u: goto blk_0c0b1770;
    case 0x0c0b178eu: goto blk_0c0b178e;
    case 0x0c0b1790u: goto blk_0c0b1790;
    case 0x0c0b1792u: goto blk_0c0b1792;
    case 0x0c0b1794u: goto blk_0c0b1794;
    case 0x0c0b1796u: goto blk_0c0b1796;
    case 0x0c0b1798u: goto blk_0c0b1798;
    case 0x0c0b1a90u: goto blk_0c0b1a90;
    case 0x0c0b1a92u: goto blk_0c0b1a92;
    case 0x0c0b1a94u: goto blk_0c0b1a94;
    case 0x0c0b1b90u: goto blk_0c0b1b90;
    case 0x0c0b1b92u: goto blk_0c0b1b92;
    case 0x0c0b1b94u: goto blk_0c0b1b94;
    case 0x0c0b1bdcu: goto blk_0c0b1bdc;
    case 0x0c0b1bdeu: goto blk_0c0b1bde;
    case 0x0c0b1be2u: goto blk_0c0b1be2;
    case 0x0c0b1bf0u: goto blk_0c0b1bf0;
    case 0x0c0b1bf2u: goto blk_0c0b1bf2;
    case 0x0c0b1bf4u: goto blk_0c0b1bf4;
    case 0x0c0b1bf6u: goto blk_0c0b1bf6;
    case 0x0c0b1c50u: goto blk_0c0b1c50;
    case 0x0c0b1c52u: goto blk_0c0b1c52;
    case 0x0c0b1c54u: goto blk_0c0b1c54;
    case 0x0c0b1c8au: goto blk_0c0b1c8a;
    case 0x0c0b1c8cu: goto blk_0c0b1c8c;
    case 0x0c0b1c8eu: goto blk_0c0b1c8e;
    case 0x0c0b1c90u: goto blk_0c0b1c90;
    case 0x0c0b1c92u: goto blk_0c0b1c92;
    case 0x0c0b1e7au: goto blk_0c0b1e7a;
    case 0x0c0b1ea4u: goto blk_0c0b1ea4;
    case 0x0c0b2000u: goto blk_0c0b2000;
    case 0x0c0b2002u: goto blk_0c0b2002;
    case 0x0c0b2004u: goto blk_0c0b2004;
    case 0x0c0b2006u: goto blk_0c0b2006;
    case 0x0c0b2020u: goto blk_0c0b2020;
    case 0x0c0b2022u: goto blk_0c0b2022;
    case 0x0c0b2024u: goto blk_0c0b2024;
    case 0x0c0b2026u: goto blk_0c0b2026;
    case 0x0c0b2028u: goto blk_0c0b2028;
    case 0x0c0b202au: goto blk_0c0b202a;
    case 0x0c0b202cu: goto blk_0c0b202c;
    case 0x0c0b202eu: goto blk_0c0b202e;
    case 0x0c0b2040u: goto blk_0c0b2040;
    case 0x0c0b2042u: goto blk_0c0b2042;
    case 0x0c0b2044u: goto blk_0c0b2044;
    case 0x0c0b2046u: goto blk_0c0b2046;
    case 0x0c0b2048u: goto blk_0c0b2048;
    case 0x0c0b204au: goto blk_0c0b204a;
    case 0x0c0b204cu: goto blk_0c0b204c;
    case 0x0c0b21f0u: goto blk_0c0b21f0;
    case 0x0c0b21f2u: goto blk_0c0b21f2;
    case 0x0c0b21f4u: goto blk_0c0b21f4;
    case 0x0c0b21f6u: goto blk_0c0b21f6;
    case 0x0c0b21f8u: goto blk_0c0b21f8;
    case 0x0c0b21fau: goto blk_0c0b21fa;
    case 0x0c0b21fcu: goto blk_0c0b21fc;
    case 0x0c0b21feu: goto blk_0c0b21fe;
    case 0x0c0b2200u: goto blk_0c0b2200;
    case 0x0c0b2202u: goto blk_0c0b2202;
    default: goto done;
    }
blk_0c0b13fe: {
    pc=0x0c0b13feu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b13feu) != 0x8bdbu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0b13b8u; goto done; }
    goto blk_0c0b1400;
}
blk_0c0b1400: {
    pc=0x0c0b1400u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1400u) != 0xe44au) goto yield;
    r4 = 74;
    cycles -= 1;
    goto blk_0c0b1402;
}
blk_0c0b1402: {
    pc=0x0c0b1402u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1402u) != 0xd04du) goto yield;
    if (!((uint32_t)(0x0c0b1538)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1538)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1538)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0b1538);
    cycles -= 1;
    pc=0x0c0b1404u; goto done;
}
blk_0c0b141c: {
    pc=0x0c0b141cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b141cu) != 0x697cu) goto yield;
    r9 = (uint8_t)r7;
    cycles -= 1;
    goto blk_0c0b141e;
}
blk_0c0b141e: {
    pc=0x0c0b141eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b141eu) != 0x9587u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0b1530);
    cycles -= 1;
    goto blk_0c0b1420;
}
blk_0c0b1420: {
    pc=0x0c0b1420u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1420u) != 0x6083u) goto yield;
    r0 = r8;
    cycles -= 1;
    goto blk_0c0b1422;
}
blk_0c0b1422: {
    pc=0x0c0b1422u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1422u) != 0x025cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r5);
    cycles -= 1;
    goto blk_0c0b1424;
}
blk_0c0b1424: {
    pc=0x0c0b1424u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1424u) != 0x642cu) goto yield;
    r4 = (uint8_t)r2;
    cycles -= 1;
    goto blk_0c0b1426;
}
blk_0c0b1426: {
    pc=0x0c0b1426u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1426u) != 0x0467u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r6 * (uint64_t)(uint32_t)r4);
    cycles -= 2;
    goto blk_0c0b1428;
}
blk_0c0b1428: {
    pc=0x0c0b1428u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1428u) != 0xd044u) goto yield;
    if (!((uint32_t)(0x0c0b153c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b153c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b153c)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0b153c);
    cycles -= 1;
    goto blk_0c0b142a;
}
blk_0c0b142a: {
    pc=0x0c0b142au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b142au) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0b142c;
}
blk_0c0b142c: {
    pc=0x0c0b142cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b142cu) != 0x0b3cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0b142e;
}
blk_0c0b142e: {
    pc=0x0c0b142eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b142eu) != 0x6dbcu) goto yield;
    r13 = (uint8_t)r11;
    cycles -= 1;
    goto blk_0c0b1430;
}
blk_0c0b1430: {
    pc=0x0c0b1430u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1430u) != 0x39d0u) goto yield;
    t = (r9 == r13);
    cycles -= 1;
    goto blk_0c0b1432;
}
blk_0c0b1432: {
    pc=0x0c0b1432u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1432u) != 0x8955u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0b14e0; }
    goto blk_0c0b1434;
}
blk_0c0b1434: {
    pc=0x0c0b1434u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1434u) != 0xdd42u) goto yield;
    if (!((uint32_t)(0x0c0b1540)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1540)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1540)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0b1540);
    cycles -= 1;
    goto blk_0c0b1436;
}
blk_0c0b1436: {
    pc=0x0c0b1436u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1436u) != 0xd843u) goto yield;
    if (!((uint32_t)(0x0c0b1544)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1544)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1544)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b1544);
    cycles -= 1;
    goto blk_0c0b1438;
}
blk_0c0b1438: {
    pc=0x0c0b1438u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1438u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b143au) != 0x64a3u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0b143cu;
    r4 = r10;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1468: {
    pc=0x0c0b1468u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1468u) != 0xeb00u) goto yield;
    r11 = 0;
    cycles -= 1;
    pc=0x0c0b146au; goto done;
}
blk_0c0b1470: {
    pc=0x0c0b1470u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1470u) != 0x3dc2u) goto yield;
    t = ((uint32_t)r13 >= (uint32_t)r12);
    cycles -= 1;
    goto blk_0c0b1472;
}
blk_0c0b1472: {
    pc=0x0c0b1472u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1472u) != 0x8be7u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0b1444u; goto done; }
    goto blk_0c0b1474;
}
blk_0c0b1474: {
    pc=0x0c0b1474u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1474u) != 0xafbdu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1476u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0b13f2u; goto done;
}
blk_0c0b1486: {
    pc=0x0c0b1486u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1486u) != 0x3c7cu) goto yield;
    r12 += r7;
    cycles -= 1;
    pc=0x0c0b1488u; goto done;
}
blk_0c0b14b4: {
    pc=0x0c0b14b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14b4u) != 0x4718u) goto yield;
    r7 <<= 8;
    cycles -= 1;
    goto blk_0c0b14b6;
}
blk_0c0b14b6: {
    pc=0x0c0b14b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14b6u) != 0x568cu) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r8 + 0x30);
    cycles -= 1;
    goto blk_0c0b14b8;
}
blk_0c0b14b8: {
    pc=0x0c0b14b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14b8u) != 0x642cu) goto yield;
    r4 = (uint8_t)r2;
    cycles -= 1;
    goto blk_0c0b14ba;
}
blk_0c0b14ba: {
    pc=0x0c0b14bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14bau) != 0x7410u) goto yield;
    r4 += 16;
    cycles -= 1;
    goto blk_0c0b14bc;
}
blk_0c0b14bc: {
    pc=0x0c0b14bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14bcu) != 0xd024u) goto yield;
    if (!((uint32_t)(0x0c0b1550)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1550)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1550)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0b1550);
    cycles -= 1;
    goto blk_0c0b14be;
}
blk_0c0b14be: {
    pc=0x0c0b14beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14beu) != 0x367cu) goto yield;
    r6 += r7;
    cycles -= 1;
    goto blk_0c0b14c0;
}
blk_0c0b14c0: {
    pc=0x0c0b14c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14c0u) != 0x2f42u) goto yield;
    WRITE_L(r15, r4);
    cycles -= 1;
    goto blk_0c0b14c2;
}
blk_0c0b14c2: {
    pc=0x0c0b14c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14c2u) != 0x671cu) goto yield;
    r7 = (uint8_t)r1;
    cycles -= 1;
    goto blk_0c0b14c4;
}
blk_0c0b14c4: {
    pc=0x0c0b14c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14c4u) != 0x1f31u) goto yield;
    WRITE_L(r15 + 0x4, r3);
    cycles -= 1;
    goto blk_0c0b14c6;
}
blk_0c0b14c6: {
    pc=0x0c0b14c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14c6u) != 0x7902u) goto yield;
    r9 += 2;
    cycles -= 1;
    goto blk_0c0b14c8;
}
blk_0c0b14c8: {
    pc=0x0c0b14c8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14c8u) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14cau) != 0x6482u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    const uint32_t target = r0;
    pr = 0x0c0b14ccu;
    r4 = READ_L(r8);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b14e0: {
    pc=0x0c0b14e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14e0u) != 0xdb1cu) goto yield;
    if (!((uint32_t)(0x0c0b1554)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1554)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1554)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0b1554);
    cycles -= 1;
    goto blk_0c0b14e2;
}
blk_0c0b14e2: {
    pc=0x0c0b14e2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14e2u) != 0xdd1du) goto yield;
    if (!((uint32_t)(0x0c0b1558)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1558)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1558)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0b1558);
    cycles -= 1;
    goto blk_0c0b14e4;
}
blk_0c0b14e4: {
    pc=0x0c0b14e4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14e4u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b14e6u) != 0x64a3u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0b14e8u;
    r4 = r10;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b157c: {
    pc=0x0c0b157cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b157cu) != 0xe701u) goto yield;
    r7 = 1;
    cycles -= 1;
    pc=0x0c0b157eu; goto done;
}
blk_0c0b1594: {
    pc=0x0c0b1594u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1594u) != 0x7860u) goto yield;
    r8 += 96;
    cycles -= 1;
    goto blk_0c0b1596;
}
blk_0c0b1596: {
    pc=0x0c0b1596u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1596u) != 0xda5eu) goto yield;
    if (!((uint32_t)(0x0c0b1710)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1710)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1710)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0b1710);
    cycles -= 1;
    goto blk_0c0b1598;
}
blk_0c0b1598: {
    pc=0x0c0b1598u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1598u) != 0x7768u) goto yield;
    r7 += 104;
    cycles -= 1;
    goto blk_0c0b159a;
}
blk_0c0b159a: {
    pc=0x0c0b159au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b159au) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b159cu) != 0x6582u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0b159eu;
    r5 = READ_L(r8);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b15e0: {
    pc=0x0c0b15e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15e0u) != 0x53d4u) goto yield;
    if (!((uint32_t)(r13 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r13 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r13 + 0x10)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r13 + 0x10);
    cycles -= 1;
    goto blk_0c0b15e2;
}
blk_0c0b15e2: {
    pc=0x0c0b15e2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15e2u) != 0xea00u) goto yield;
    r10 = 0;
    cycles -= 1;
    goto blk_0c0b15e4;
}
blk_0c0b15e4: {
    pc=0x0c0b15e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15e4u) != 0xd64eu) goto yield;
    if (!((uint32_t)(0x0c0b1720)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1720)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1720)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c0b1720);
    cycles -= 1;
    goto blk_0c0b15e6;
}
blk_0c0b15e6: {
    pc=0x0c0b15e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15e6u) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c0b15e8;
}
blk_0c0b15e8: {
    pc=0x0c0b15e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15e8u) != 0x276bu) goto yield;
    r7 |= r6;
    cycles -= 1;
    goto blk_0c0b15ea;
}
blk_0c0b15ea: {
    pc=0x0c0b15eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15eau) != 0xdb4eu) goto yield;
    if (!((uint32_t)(0x0c0b1724)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1724)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1724)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0b1724);
    cycles -= 1;
    goto blk_0c0b15ec;
}
blk_0c0b15ec: {
    pc=0x0c0b15ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15ecu) != 0x2d72u) goto yield;
    WRITE_L(r13, r7);
    cycles -= 1;
    goto blk_0c0b15ee;
}
blk_0c0b15ee: {
    pc=0x0c0b15eeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15eeu) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b15f0u) != 0x1d34u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0b15f2u;
    WRITE_L(r13 + 0x10, r3);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1626: {
    pc=0x0c0b1626u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1626u) != 0x25b0u) goto yield;
    WRITE_B(r5, (uint8_t)r11);
    cycles -= 1;
    pc=0x0c0b1628u; goto done;
}
blk_0c0b162a: {
    pc=0x0c0b162au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b162au) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b162c;
}
blk_0c0b162c: {
    pc=0x0c0b162cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b162cu) != 0x4c0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b162eu) != 0xed00u) goto yield;
    const uint32_t target = r12;
    pr = 0x0c0b1630u;
    r13 = 0;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1664: {
    pc=0x0c0b1664u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1664u) != 0x3dc2u) goto yield;
    t = ((uint32_t)r13 >= (uint32_t)r12);
    cycles -= 1;
    goto blk_0c0b1666;
}
blk_0c0b1666: {
    pc=0x0c0b1666u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1666u) != 0x8be7u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0b1638u; goto done; }
    goto blk_0c0b1668;
}
blk_0c0b1668: {
    pc=0x0c0b1668u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1668u) != 0x7e0cu) goto yield;
    r14 += 12;
    cycles -= 1;
    goto blk_0c0b166a;
}
blk_0c0b166a: {
    pc=0x0c0b166au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b166au) != 0xaea6u) goto yield;
    if (mmpork_hot_ext_op(0x0c0b166cu) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0b13bau; goto done;
}
blk_0c0b1676: {
    pc=0x0c0b1676u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1676u) != 0x3c7cu) goto yield;
    r12 += r7;
    cycles -= 1;
    pc=0x0c0b1678u; goto done;
}
blk_0c0b16a4: {
    pc=0x0c0b16a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16a4u) != 0x670cu) goto yield;
    r7 = (uint8_t)r0;
    cycles -= 1;
    goto blk_0c0b16a6;
}
blk_0c0b16a6: {
    pc=0x0c0b16a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16a6u) != 0x902fu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0b1708);
    cycles -= 1;
    goto blk_0c0b16a8;
}
blk_0c0b16a8: {
    pc=0x0c0b16a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16a8u) != 0xe420u) goto yield;
    r4 = 32;
    cycles -= 1;
    goto blk_0c0b16aa;
}
blk_0c0b16aa: {
    pc=0x0c0b16aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16aau) != 0x038cu) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0b16ac;
}
blk_0c0b16ac: {
    pc=0x0c0b16acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16acu) != 0x7902u) goto yield;
    r9 += 2;
    cycles -= 1;
    goto blk_0c0b16ae;
}
blk_0c0b16ae: {
    pc=0x0c0b16aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16aeu) != 0x623cu) goto yield;
    r2 = (uint8_t)r3;
    cycles -= 1;
    goto blk_0c0b16b0;
}
blk_0c0b16b0: {
    pc=0x0c0b16b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16b0u) != 0x7210u) goto yield;
    r2 += 16;
    cycles -= 1;
    goto blk_0c0b16b2;
}
blk_0c0b16b2: {
    pc=0x0c0b16b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16b2u) != 0xd022u) goto yield;
    if (!((uint32_t)(0x0c0b173c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b173c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b173c)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0b173c);
    cycles -= 1;
    goto blk_0c0b16b4;
}
blk_0c0b16b4: {
    pc=0x0c0b16b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16b4u) != 0x2f22u) goto yield;
    WRITE_L(r15, r2);
    cycles -= 1;
    goto blk_0c0b16b6;
}
blk_0c0b16b6: {
    pc=0x0c0b16b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16b6u) != 0x1f41u) goto yield;
    WRITE_L(r15 + 0x4, r4);
    cycles -= 1;
    goto blk_0c0b16b8;
}
blk_0c0b16b8: {
    pc=0x0c0b16b8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16b8u) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b16bau) != 0x6482u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    const uint32_t target = r0;
    pr = 0x0c0b16bcu;
    r4 = READ_L(r8);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1770: {
    pc=0x0c0b1770u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1770u) != 0x09b7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r11 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    pc=0x0c0b1772u; goto done;
}
blk_0c0b178e: {
    pc=0x0c0b178eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b178eu) != 0x38ccu) goto yield;
    r8 += r12;
    cycles -= 1;
    goto blk_0c0b1790;
}
blk_0c0b1790: {
    pc=0x0c0b1790u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1790u) != 0x5784u) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c1de160u)) goto yield;
    r7 = READ_L(r8 + 0x10);
    cycles -= 1;
    goto blk_0c0b1792;
}
blk_0c0b1792: {
    pc=0x0c0b1792u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1792u) != 0x068du) goto yield;
    r6 = (int32_t)(int16_t)READ_W(r0 + r8);
    cycles -= 1;
    goto blk_0c0b1794;
}
blk_0c0b1794: {
    pc=0x0c0b1794u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1794u) != 0xda55u) goto yield;
    if (!((uint32_t)(0x0c0b18ec)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b18ec)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b18ec)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0b18ec);
    cycles -= 1;
    goto blk_0c0b1796;
}
blk_0c0b1796: {
    pc=0x0c0b1796u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1796u) != 0x376cu) goto yield;
    r7 += r6;
    cycles -= 1;
    goto blk_0c0b1798;
}
blk_0c0b1798: {
    pc=0x0c0b1798u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1798u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b179au) != 0x1874u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0b179cu;
    WRITE_L(r8 + 0x10, r7);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1a90: {
    pc=0x0c0b1a90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1a90u) != 0xdb69u) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0b1c38);
    cycles -= 1;
    goto blk_0c0b1a92;
}
blk_0c0b1a92: {
    pc=0x0c0b1a92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1a92u) != 0xd86au) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b1c3c);
    cycles -= 1;
    goto blk_0c0b1a94;
}
blk_0c0b1a94: {
    pc=0x0c0b1a94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1a94u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1a96u) != 0x64a3u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0b1a98u;
    r4 = r10;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1b90: {
    pc=0x0c0b1b90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1b90u) != 0xd929u) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1c38)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0b1c38);
    cycles -= 1;
    goto blk_0c0b1b92;
}
blk_0c0b1b92: {
    pc=0x0c0b1b92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1b92u) != 0xd82au) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1c3c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b1c3c);
    cycles -= 1;
    goto blk_0c0b1b94;
}
blk_0c0b1b94: {
    pc=0x0c0b1b94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1b94u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1b96u) != 0x64a3u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0b1b98u;
    r4 = r10;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1bdc: {
    pc=0x0c0b1bdcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bdcu) != 0x2678u) goto yield;
    t = (r6 & r7) == 0;
    cycles -= 1;
    goto blk_0c0b1bde;
}
blk_0c0b1bde: {
    pc=0x0c0b1bdeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bdeu) != 0x8f07u) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1be0u) != 0xe101u) goto yield;
    const int taken = (!t) != 0;
    r1 = 1;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0b1bf0; }
    goto blk_0c0b1be2;
}
blk_0c0b1be2: {
    pc=0x0c0b1be2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1be2u) != 0x9221u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0b1c28);
    cycles -= 1;
    pc=0x0c0b1be4u; goto done;
}
blk_0c0b1bf0: {
    pc=0x0c0b1bf0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bf0u) != 0xdd15u) goto yield;
    if (!((uint32_t)(0x0c0b1c48)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1c48)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1c48)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0b1c48);
    cycles -= 1;
    goto blk_0c0b1bf2;
}
blk_0c0b1bf2: {
    pc=0x0c0b1bf2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bf2u) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b1bf4;
}
blk_0c0b1bf4: {
    pc=0x0c0b1bf4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bf4u) != 0xe53cu) goto yield;
    r5 = 60;
    cycles -= 1;
    goto blk_0c0b1bf6;
}
blk_0c0b1bf6: {
    pc=0x0c0b1bf6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bf6u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1bf8u) != 0xe614u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0b1bfau;
    r6 = 20;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1c50: {
    pc=0x0c0b1c50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c50u) != 0xd871u) goto yield;
    if (!((uint32_t)(0x0c0b1e18)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b1e18)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b1e18)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b1e18);
    cycles -= 1;
    goto blk_0c0b1c52;
}
blk_0c0b1c52: {
    pc=0x0c0b1c52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c52u) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b1c54;
}
blk_0c0b1c54: {
    pc=0x0c0b1c54u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c54u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c56u) != 0xe504u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0b1c58u;
    r5 = 4;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1c8a: {
    pc=0x0c0b1c8au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c8au) != 0x7b02u) goto yield;
    r11 += 2;
    cycles -= 1;
    goto blk_0c0b1c8c;
}
blk_0c0b1c8c: {
    pc=0x0c0b1c8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c8cu) != 0x1f62u) goto yield;
    WRITE_L(r15 + 0x8, r6);
    cycles -= 1;
    goto blk_0c0b1c8e;
}
blk_0c0b1c8e: {
    pc=0x0c0b1c8eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c8eu) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b1c90;
}
blk_0c0b1c90: {
    pc=0x0c0b1c90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c90u) != 0x2f22u) goto yield;
    WRITE_L(r15, r2);
    cycles -= 1;
    goto blk_0c0b1c92;
}
blk_0c0b1c92: {
    pc=0x0c0b1c92u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c92u) != 0x430bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1c94u) != 0x6693u) goto yield;
    const uint32_t target = r3;
    pr = 0x0c0b1c96u;
    r6 = r9;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b1e7a: {
    pc=0x0c0b1e7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1e7au) != 0x6903u) goto yield;
    r9 = r0;
    cycles -= 1;
    pc=0x0c0b1e7cu; goto done;
}
blk_0c0b1ea4: {
    pc=0x0c0b1ea4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b1ea4u) != 0x2652u) goto yield;
    WRITE_L(r6, r5);
    cycles -= 1;
    pc=0x0c0b1ea6u; goto done;
}
blk_0c0b2000: {
    pc=0x0c0b2000u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2000u) != 0x364cu) goto yield;
    r6 += r4;
    cycles -= 1;
    goto blk_0c0b2002;
}
blk_0c0b2002: {
    pc=0x0c0b2002u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2002u) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b2004;
}
blk_0c0b2004: {
    pc=0x0c0b2004u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2004u) != 0xda42u) goto yield;
    if (!((uint32_t)(0x0c0b2110)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b2110)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b2110)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0b2110);
    cycles -= 1;
    goto blk_0c0b2006;
}
blk_0c0b2006: {
    pc=0x0c0b2006u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2006u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2008u) != 0x1864u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0b200au;
    WRITE_L(r8 + 0x10, r6);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0b2020: {
    pc=0x0c0b2020u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2020u) != 0x9067u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0b20f2);
    cycles -= 1;
    goto blk_0c0b2022;
}
blk_0c0b2022: {
    pc=0x0c0b2022u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2022u) != 0x058cu) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0b2024;
}
blk_0c0b2024: {
    pc=0x0c0b2024u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2024u) != 0x0cbcu) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r0 + r11);
    cycles -= 1;
    goto blk_0c0b2026;
}
blk_0c0b2026: {
    pc=0x0c0b2026u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2026u) != 0x25c8u) goto yield;
    t = (r5 & r12) == 0;
    cycles -= 1;
    goto blk_0c0b2028;
}
blk_0c0b2028: {
    pc=0x0c0b2028u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2028u) != 0x8940u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0b20acu; goto done; }
    goto blk_0c0b202a;
}
blk_0c0b202a: {
    pc=0x0c0b202au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b202au) != 0x70dcu) goto yield;
    r0 += -36;
    cycles -= 1;
    goto blk_0c0b202c;
}
blk_0c0b202c: {
    pc=0x0c0b202cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b202cu) != 0xe1ffu) goto yield;
    r1 = -1;
    cycles -= 1;
    goto blk_0c0b202e;
}
blk_0c0b202e: {
    pc=0x0c0b202eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b202eu) != 0xafdfu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2030u) != 0x0b15u) goto yield;
    WRITE_W(r0 + r11, (uint16_t)r1);
    cycles -= 3;
    pc=0x0c0b1ff0u; goto done;
}
blk_0c0b2040: {
    pc=0x0c0b2040u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2040u) != 0x9057u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0b20f2);
    cycles -= 1;
    goto blk_0c0b2042;
}
blk_0c0b2042: {
    pc=0x0c0b2042u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2042u) != 0x078cu) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0b2044;
}
blk_0c0b2044: {
    pc=0x0c0b2044u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2044u) != 0x08bcu) goto yield;
    r8 = (int32_t)(int8_t)READ_B(r0 + r11);
    cycles -= 1;
    goto blk_0c0b2046;
}
blk_0c0b2046: {
    pc=0x0c0b2046u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2046u) != 0x2788u) goto yield;
    t = (r7 & r8) == 0;
    cycles -= 1;
    goto blk_0c0b2048;
}
blk_0c0b2048: {
    pc=0x0c0b2048u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2048u) != 0x8930u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0b20acu; goto done; }
    goto blk_0c0b204a;
}
blk_0c0b204a: {
    pc=0x0c0b204au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b204au) != 0x70dcu) goto yield;
    r0 += -36;
    cycles -= 1;
    goto blk_0c0b204c;
}
blk_0c0b204c: {
    pc=0x0c0b204cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b204cu) != 0xafefu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b204eu) != 0xe101u) goto yield;
    r1 = 1;
    cycles -= 3;
    goto blk_0c0b202e;
}
blk_0c0b21f0: {
    pc=0x0c0b21f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21f0u) != 0x4108u) goto yield;
    r1 <<= 2;
    cycles -= 1;
    goto blk_0c0b21f2;
}
blk_0c0b21f2: {
    pc=0x0c0b21f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21f2u) != 0x73f0u) goto yield;
    r3 += -16;
    cycles -= 1;
    goto blk_0c0b21f4;
}
blk_0c0b21f4: {
    pc=0x0c0b21f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21f4u) != 0x311cu) goto yield;
    r1 += r1;
    cycles -= 1;
    goto blk_0c0b21f6;
}
blk_0c0b21f6: {
    pc=0x0c0b21f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21f6u) != 0x6d3fu) goto yield;
    r13 = (int32_t)(int16_t)r3;
    cycles -= 1;
    goto blk_0c0b21f8;
}
blk_0c0b21f8: {
    pc=0x0c0b21f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21f8u) != 0x71e8u) goto yield;
    r1 += -24;
    cycles -= 1;
    goto blk_0c0b21fa;
}
blk_0c0b21fa: {
    pc=0x0c0b21fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21fau) != 0xd834u) goto yield;
    if (!((uint32_t)(0x0c0b22cc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b22cc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b22cc)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0b22cc);
    cycles -= 1;
    goto blk_0c0b21fc;
}
blk_0c0b21fc: {
    pc=0x0c0b21fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21fcu) != 0x651fu) goto yield;
    r5 = (int32_t)(int16_t)r1;
    cycles -= 1;
    goto blk_0c0b21fe;
}
blk_0c0b21fe: {
    pc=0x0c0b21feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b21feu) != 0xdb34u) goto yield;
    if (!((uint32_t)(0x0c0b22d0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0b22d0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0b22d0)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0b22d0);
    cycles -= 1;
    goto blk_0c0b2200;
}
blk_0c0b2200: {
    pc=0x0c0b2200u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2200u) != 0x64a3u) goto yield;
    r4 = r10;
    cycles -= 1;
    goto blk_0c0b2202;
}
blk_0c0b2202: {
    pc=0x0c0b2202u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2202u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0b2204u) != 0x1e52u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0b2206u;
    WRITE_L(r14 + 0x8, r5);
    cycles -= 3;
    pc = target; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0b22aa(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0b22aau: goto blk_0c0b22aa;
    case 0x0c0b22acu: goto blk_0c0b22ac;
    case 0x0c0b22aeu: goto blk_0c0b22ae;
    case 0x0c0b22b0u: goto blk_0c0b22b0;
    case 0x0c0b22b2u: goto blk_0c0b22b2;
    case 0x0c0b22b4u: goto blk_0c0b22b4;
    case 0x0c0bc738u: goto blk_0c0bc738;
    case 0x0c0bc73au: goto blk_0c0bc73a;
    case 0x0c0bc73cu: goto blk_0c0bc73c;
    case 0x0c0bc87au: goto blk_0c0bc87a;
    case 0x0c0bc87cu: goto blk_0c0bc87c;
    case 0x0c0bc87eu: goto blk_0c0bc87e;
    case 0x0c0bc9ceu: goto blk_0c0bc9ce;
    case 0x0c0bc9d0u: goto blk_0c0bc9d0;
    case 0x0c0bc9d2u: goto blk_0c0bc9d2;
    case 0x0c0bc9d4u: goto blk_0c0bc9d4;
    case 0x0c0bc9d6u: goto blk_0c0bc9d6;
    case 0x0c0bc9d8u: goto blk_0c0bc9d8;
    case 0x0c0bc9dau: goto blk_0c0bc9da;
    case 0x0c0bc9dcu: goto blk_0c0bc9dc;
    case 0x0c0bc9deu: goto blk_0c0bc9de;
    case 0x0c0bcafau: goto blk_0c0bcafa;
    case 0x0c0bcafcu: goto blk_0c0bcafc;
    case 0x0c0bcafeu: goto blk_0c0bcafe;
    case 0x0c0bcb00u: goto blk_0c0bcb00;
    case 0x0c0bcb02u: goto blk_0c0bcb02;
    case 0x0c0bcb04u: goto blk_0c0bcb04;
    case 0x0c0bcb06u: goto blk_0c0bcb06;
    case 0x0c0bcb08u: goto blk_0c0bcb08;
    case 0x0c0bcb10u: goto blk_0c0bcb10;
    case 0x0c0bcb12u: goto blk_0c0bcb12;
    case 0x0c0bcb14u: goto blk_0c0bcb14;
    case 0x0c0bcb34u: goto blk_0c0bcb34;
    case 0x0c0bcb36u: goto blk_0c0bcb36;
    case 0x0c0bcb38u: goto blk_0c0bcb38;
    case 0x0c0bcb3au: goto blk_0c0bcb3a;
    case 0x0c0bcb3cu: goto blk_0c0bcb3c;
    case 0x0c0bcb3eu: goto blk_0c0bcb3e;
    case 0x0c0bcb40u: goto blk_0c0bcb40;
    case 0x0c0bcb42u: goto blk_0c0bcb42;
    case 0x0c0bcb44u: goto blk_0c0bcb44;
    case 0x0c0bcb46u: goto blk_0c0bcb46;
    case 0x0c0bcb48u: goto blk_0c0bcb48;
    case 0x0c0bcb56u: goto blk_0c0bcb56;
    case 0x0c0bcb58u: goto blk_0c0bcb58;
    case 0x0c0bcb5au: goto blk_0c0bcb5a;
    case 0x0c0bcb5cu: goto blk_0c0bcb5c;
    case 0x0c0bcb5eu: goto blk_0c0bcb5e;
    case 0x0c0bcb62u: goto blk_0c0bcb62;
    case 0x0c0bcb64u: goto blk_0c0bcb64;
    case 0x0c0bcb66u: goto blk_0c0bcb66;
    case 0x0c0bcb8cu: goto blk_0c0bcb8c;
    case 0x0c0bcb8eu: goto blk_0c0bcb8e;
    case 0x0c0bcc20u: goto blk_0c0bcc20;
    case 0x0c0bcc22u: goto blk_0c0bcc22;
    case 0x0c0bcc24u: goto blk_0c0bcc24;
    case 0x0c0bcc26u: goto blk_0c0bcc26;
    case 0x0c0bcc28u: goto blk_0c0bcc28;
    case 0x0c0bcc50u: goto blk_0c0bcc50;
    case 0x0c0bcc52u: goto blk_0c0bcc52;
    case 0x0c0bcc54u: goto blk_0c0bcc54;
    case 0x0c0bcc56u: goto blk_0c0bcc56;
    case 0x0c0bcc58u: goto blk_0c0bcc58;
    case 0x0c0bcc5au: goto blk_0c0bcc5a;
    case 0x0c0bcc5cu: goto blk_0c0bcc5c;
    case 0x0c0bcc5eu: goto blk_0c0bcc5e;
    case 0x0c0bcc60u: goto blk_0c0bcc60;
    case 0x0c0bcc62u: goto blk_0c0bcc62;
    case 0x0c0bcc64u: goto blk_0c0bcc64;
    case 0x0c0bcc66u: goto blk_0c0bcc66;
    case 0x0c0bcc68u: goto blk_0c0bcc68;
    case 0x0c0bcc6au: goto blk_0c0bcc6a;
    case 0x0c0bcc6cu: goto blk_0c0bcc6c;
    case 0x0c0bcc6eu: goto blk_0c0bcc6e;
    case 0x0c0bcc70u: goto blk_0c0bcc70;
    case 0x0c0bcc72u: goto blk_0c0bcc72;
    case 0x0c0bcc74u: goto blk_0c0bcc74;
    case 0x0c0bcc76u: goto blk_0c0bcc76;
    case 0x0c0bcc78u: goto blk_0c0bcc78;
    case 0x0c0bcc7au: goto blk_0c0bcc7a;
    case 0x0c0bcc7cu: goto blk_0c0bcc7c;
    case 0x0c0bcc7eu: goto blk_0c0bcc7e;
    case 0x0c0bcc80u: goto blk_0c0bcc80;
    case 0x0c0bcca0u: goto blk_0c0bcca0;
    case 0x0c0bcca2u: goto blk_0c0bcca2;
    case 0x0c0bcca4u: goto blk_0c0bcca4;
    case 0x0c0bccd0u: goto blk_0c0bccd0;
    case 0x0c0bccd2u: goto blk_0c0bccd2;
    case 0x0c0bccd4u: goto blk_0c0bccd4;
    case 0x0c0bccd6u: goto blk_0c0bccd6;
    case 0x0c0bccd8u: goto blk_0c0bccd8;
    case 0x0c0bccdau: goto blk_0c0bccda;
    case 0x0c0bccdcu: goto blk_0c0bccdc;
    case 0x0c0bccdeu: goto blk_0c0bccde;
    case 0x0c0bcce0u: goto blk_0c0bcce0;
    case 0x0c0bcce2u: goto blk_0c0bcce2;
    case 0x0c0bcce4u: goto blk_0c0bcce4;
    case 0x0c0bcce6u: goto blk_0c0bcce6;
    case 0x0c0bcd30u: goto blk_0c0bcd30;
    case 0x0c0bcd32u: goto blk_0c0bcd32;
    case 0x0c0bcd34u: goto blk_0c0bcd34;
    case 0x0c0bcd36u: goto blk_0c0bcd36;
    case 0x0c0bcdb0u: goto blk_0c0bcdb0;
    case 0x0c0bcdb2u: goto blk_0c0bcdb2;
    case 0x0c0bcdb4u: goto blk_0c0bcdb4;
    case 0x0c0bcdb6u: goto blk_0c0bcdb6;
    case 0x0c0bcdb8u: goto blk_0c0bcdb8;
    case 0x0c0bcdbau: goto blk_0c0bcdba;
    case 0x0c0bcdbcu: goto blk_0c0bcdbc;
    case 0x0c0bcdbeu: goto blk_0c0bcdbe;
    case 0x0c0bcdc0u: goto blk_0c0bcdc0;
    case 0x0c0bcdc2u: goto blk_0c0bcdc2;
    case 0x0c0bcdc6u: goto blk_0c0bcdc6;
    case 0x0c0bcdc8u: goto blk_0c0bcdc8;
    case 0x0c0bcdcau: goto blk_0c0bcdca;
    case 0x0c0bcdccu: goto blk_0c0bcdcc;
    case 0x0c0bcdceu: goto blk_0c0bcdce;
    case 0x0c0bcdd0u: goto blk_0c0bcdd0;
    case 0x0c0bcdd2u: goto blk_0c0bcdd2;
    case 0x0c0bceaeu: goto blk_0c0bceae;
    case 0x0c0bcec0u: goto blk_0c0bcec0;
    case 0x0c0bcec2u: goto blk_0c0bcec2;
    case 0x0c0bcec4u: goto blk_0c0bcec4;
    case 0x0c0bcec6u: goto blk_0c0bcec6;
    case 0x0c0bcec8u: goto blk_0c0bcec8;
    case 0x0c0bcecau: goto blk_0c0bceca;
    case 0x0c0bceccu: goto blk_0c0bcecc;
    case 0x0c0bceceu: goto blk_0c0bcece;
    default: goto done;
    }
blk_0c0b22aa: {
    pc=0x0c0b22aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22aau) != 0x624bu) goto yield;
    r2 = -r4;
    cycles -= 1;
    goto blk_0c0b22ac;
}
blk_0c0b22ac: {
    pc=0x0c0b22acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22acu) != 0x3bbcu) goto yield;
    r11 += r11;
    cycles -= 1;
    goto blk_0c0b22ae;
}
blk_0c0b22ae: {
    pc=0x0c0b22aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22aeu) != 0x72f0u) goto yield;
    r2 += -16;
    cycles -= 1;
    goto blk_0c0b22b0;
}
blk_0c0b22b0: {
    pc=0x0c0b22b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22b0u) != 0x61bbu) goto yield;
    r1 = -r11;
    cycles -= 1;
    goto blk_0c0b22b2;
}
blk_0c0b22b2: {
    pc=0x0c0b22b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22b2u) != 0x6d2fu) goto yield;
    r13 = (int32_t)(int16_t)r2;
    cycles -= 1;
    goto blk_0c0b22b4;
}
blk_0c0b22b4: {
    pc=0x0c0b22b4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22b4u) != 0xafa1u) goto yield;
    if (mmpork_hot_ext_op(0x0c0b22b6u) != 0x7118u) goto yield;
    r1 += 24;
    cycles -= 3;
    pc=0x0c0b21fau; goto done;
}
blk_0c0bc738: {
    pc=0x0c0bc738u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc738u) != 0x1fa1u) goto yield;
    WRITE_L(r15 + 0x4, r10);
    cycles -= 1;
    goto blk_0c0bc73a;
}
blk_0c0bc73a: {
    pc=0x0c0bc73au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc73au) != 0x64b3u) goto yield;
    r4 = r11;
    cycles -= 1;
    goto blk_0c0bc73c;
}
blk_0c0bc73c: {
    pc=0x0c0bc73cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc73cu) != 0x410bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc73eu) != 0x57e1u) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1de160u)) goto yield;
    const uint32_t target = r1;
    pr = 0x0c0bc740u;
    r7 = READ_L(r14 + 0x4);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bc87a: {
    pc=0x0c0bc87au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc87au) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c0bc87c;
}
blk_0c0bc87c: {
    pc=0x0c0bc87cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc87cu) != 0x2780u) goto yield;
    WRITE_B(r7, (uint8_t)r8);
    cycles -= 1;
    goto blk_0c0bc87e;
}
blk_0c0bc87e: {
    pc=0x0c0bc87eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc87eu) != 0x2390u) goto yield;
    WRITE_B(r3, (uint8_t)r9);
    cycles -= 1;
    pc=0x0c0bc880u; goto done;
}
blk_0c0bc9ce: {
    pc=0x0c0bc9ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9ceu) != 0x0a1au) goto yield;
    r10 = macl;
    cycles -= 1;
    goto blk_0c0bc9d0;
}
blk_0c0bc9d0: {
    pc=0x0c0bc9d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9d0u) != 0x7201u) goto yield;
    r2 += 1;
    cycles -= 1;
    goto blk_0c0bc9d2;
}
blk_0c0bc9d2: {
    pc=0x0c0bc9d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9d2u) != 0x3a3cu) goto yield;
    r10 += r3;
    cycles -= 1;
    goto blk_0c0bc9d4;
}
blk_0c0bc9d4: {
    pc=0x0c0bc9d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9d4u) != 0x2d20u) goto yield;
    WRITE_B(r13, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c0bc9d6;
}
blk_0c0bc9d6: {
    pc=0x0c0bc9d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9d6u) != 0x3a8cu) goto yield;
    r10 += r8;
    cycles -= 1;
    goto blk_0c0bc9d8;
}
blk_0c0bc9d8: {
    pc=0x0c0bc9d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9d8u) != 0x7a01u) goto yield;
    r10 += 1;
    cycles -= 1;
    goto blk_0c0bc9da;
}
blk_0c0bc9da: {
    pc=0x0c0bc9dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9dau) != 0x66a0u) goto yield;
    r6 = (int32_t)(int8_t)READ_B(r10);
    cycles -= 1;
    goto blk_0c0bc9dc;
}
blk_0c0bc9dc: {
    pc=0x0c0bc9dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9dcu) != 0x7601u) goto yield;
    r6 += 1;
    cycles -= 1;
    goto blk_0c0bc9de;
}
blk_0c0bc9de: {
    pc=0x0c0bc9deu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9deu) != 0xadedu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bc9e0u) != 0x2a60u) goto yield;
    WRITE_B(r10, (uint8_t)r6);
    cycles -= 3;
    pc=0x0c0bc5bcu; goto done;
}
blk_0c0bcafa: {
    pc=0x0c0bcafau;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcafau) != 0x0957u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r5 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcafc;
}
blk_0c0bcafc: {
    pc=0x0c0bcafcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcafcu) != 0xdb3eu) goto yield;
    if (!((uint32_t)(0x0c0bcbf8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcbf8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcbf8)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bcbf8);
    cycles -= 1;
    goto blk_0c0bcafe;
}
blk_0c0bcafe: {
    pc=0x0c0bcafeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcafeu) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bcb00;
}
blk_0c0bcb00: {
    pc=0x0c0bcb00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb00u) != 0x33bcu) goto yield;
    r3 += r11;
    cycles -= 1;
    goto blk_0c0bcb02;
}
blk_0c0bcb02: {
    pc=0x0c0bcb02u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb02u) != 0x7343u) goto yield;
    r3 += 67;
    cycles -= 1;
    goto blk_0c0bcb04;
}
blk_0c0bcb04: {
    pc=0x0c0bcb04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb04u) != 0x6a30u) goto yield;
    r10 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0bcb06;
}
blk_0c0bcb06: {
    pc=0x0c0bcb06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb06u) != 0x23a4u) goto yield;
    r3 -= 1; WRITE_B(r3, (uint8_t)r10);
    cycles -= 1;
    goto blk_0c0bcb08;
}
blk_0c0bcb08: {
    pc=0x0c0bcb08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb08u) != 0x23a4u) goto yield;
    r3 -= 1; WRITE_B(r3, (uint8_t)r10);
    cycles -= 1;
    pc=0x0c0bcb0au; goto done;
}
blk_0c0bcb10: {
    pc=0x0c0bcb10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb10u) != 0xdb3cu) goto yield;
    if (!((uint32_t)(0x0c0bcc04)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcc04)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcc04)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bcc04);
    cycles -= 1;
    goto blk_0c0bcb12;
}
blk_0c0bcb12: {
    pc=0x0c0bcb12u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb12u) != 0xe457u) goto yield;
    r4 = 87;
    cycles -= 1;
    goto blk_0c0bcb14;
}
blk_0c0bcb14: {
    pc=0x0c0bcb14u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb14u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb16u) != 0x7843u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0bcb18u;
    r8 += 67;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bcb34: {
    pc=0x0c0bcb34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb34u) != 0xe400u) goto yield;
    r4 = 0;
    cycles -= 1;
    goto blk_0c0bcb36;
}
blk_0c0bcb36: {
    pc=0x0c0bcb36u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb36u) != 0xd134u) goto yield;
    if (!((uint32_t)(0x0c0bcc08)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcc08)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcc08)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0bcc08);
    cycles -= 1;
    goto blk_0c0bcb38;
}
blk_0c0bcb38: {
    pc=0x0c0bcb38u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb38u) != 0x2019u) goto yield;
    r0 &= r1;
    cycles -= 1;
    goto blk_0c0bcb3a;
}
blk_0c0bcb3a: {
    pc=0x0c0bcb3au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb3au) != 0x6730u) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r3);
    cycles -= 1;
    goto blk_0c0bcb3c;
}
blk_0c0bcb3c: {
    pc=0x0c0bcb3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb3cu) != 0x2802u) goto yield;
    WRITE_L(r8, r0);
    cycles -= 1;
    goto blk_0c0bcb3e;
}
blk_0c0bcb3e: {
    pc=0x0c0bcb3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb3eu) != 0x7701u) goto yield;
    r7 += 1;
    cycles -= 1;
    goto blk_0c0bcb40;
}
blk_0c0bcb40: {
    pc=0x0c0bcb40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb40u) != 0x7854u) goto yield;
    r8 += 84;
    cycles -= 1;
    goto blk_0c0bcb42;
}
blk_0c0bcb42: {
    pc=0x0c0bcb42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb42u) != 0x2842u) goto yield;
    WRITE_L(r8, r4);
    cycles -= 1;
    goto blk_0c0bcb44;
}
blk_0c0bcb44: {
    pc=0x0c0bcb44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb44u) != 0x2640u) goto yield;
    WRITE_B(r6, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c0bcb46;
}
blk_0c0bcb46: {
    pc=0x0c0bcb46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb46u) != 0x2a40u) goto yield;
    WRITE_B(r10, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c0bcb48;
}
blk_0c0bcb48: {
    pc=0x0c0bcb48u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb48u) != 0xafd6u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb4au) != 0x2370u) goto yield;
    WRITE_B(r3, (uint8_t)r7);
    cycles -= 3;
    pc=0x0c0bcaf8u; goto done;
}
blk_0c0bcb56: {
    pc=0x0c0bcb56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb56u) != 0x954au) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bcbee);
    cycles -= 1;
    goto blk_0c0bcb58;
}
blk_0c0bcb58: {
    pc=0x0c0bcb58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb58u) != 0x76fcu) goto yield;
    r6 += -4;
    cycles -= 1;
    goto blk_0c0bcb5a;
}
blk_0c0bcb5a: {
    pc=0x0c0bcb5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb5au) != 0x626cu) goto yield;
    r2 = (uint8_t)r6;
    cycles -= 1;
    goto blk_0c0bcb5c;
}
blk_0c0bcb5c: {
    pc=0x0c0bcb5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb5cu) != 0x3256u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r5);
    cycles -= 1;
    goto blk_0c0bcb5e;
}
blk_0c0bcb5e: {
    pc=0x0c0bcb5eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb5eu) != 0x8dcbu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb60u) != 0x2360u) goto yield;
    const int taken = (t) != 0;
    WRITE_B(r3, (uint8_t)r6);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0bcaf8u; goto done; }
    goto blk_0c0bcb62;
}
blk_0c0bcb62: {
    pc=0x0c0bcb62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb62u) != 0xe880u) goto yield;
    r8 = -128;
    cycles -= 1;
    goto blk_0c0bcb64;
}
blk_0c0bcb64: {
    pc=0x0c0bcb64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb64u) != 0x2380u) goto yield;
    WRITE_B(r3, (uint8_t)r8);
    cycles -= 1;
    goto blk_0c0bcb66;
}
blk_0c0bcb66: {
    pc=0x0c0bcb66u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb66u) != 0xafdau) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb68u) != 0x6173u) goto yield;
    r1 = r7;
    cycles -= 3;
    pc=0x0c0bcb1eu; goto done;
}
blk_0c0bcb8c: {
    pc=0x0c0bcb8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb8cu) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c0bcb8e;
}
blk_0c0bcb8e: {
    pc=0x0c0bcb8eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb8eu) != 0xaf7fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcb90u) != 0x2610u) goto yield;
    WRITE_B(r6, (uint8_t)r1);
    cycles -= 3;
    pc=0x0c0bca90u; goto done;
}
blk_0c0bcc20: {
    pc=0x0c0bcc20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc20u) != 0x92dau) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdd8);
    cycles -= 1;
    goto blk_0c0bcc22;
}
blk_0c0bcc22: {
    pc=0x0c0bcc22u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc22u) != 0x0927u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcc24;
}
blk_0c0bcc24: {
    pc=0x0c0bcc24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc24u) != 0xdb72u) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bcdf0);
    cycles -= 1;
    goto blk_0c0bcc26;
}
blk_0c0bcc26: {
    pc=0x0c0bcc26u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc26u) != 0x90d8u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdda);
    cycles -= 1;
    goto blk_0c0bcc28;
}
blk_0c0bcc28: {
    pc=0x0c0bcc28u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc28u) != 0x051au) goto yield;
    r5 = macl;
    cycles -= 1;
    pc=0x0c0bcc2au; goto done;
}
blk_0c0bcc50: {
    pc=0x0c0bcc50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc50u) != 0x90c2u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdd8);
    cycles -= 1;
    goto blk_0c0bcc52;
}
blk_0c0bcc52: {
    pc=0x0c0bcc52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc52u) != 0xea00u) goto yield;
    r10 = 0;
    cycles -= 1;
    goto blk_0c0bcc54;
}
blk_0c0bcc54: {
    pc=0x0c0bcc54u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc54u) != 0x0907u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcc56;
}
blk_0c0bcc56: {
    pc=0x0c0bcc56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc56u) != 0xd366u) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c0bcdf0);
    cycles -= 1;
    goto blk_0c0bcc58;
}
blk_0c0bcc58: {
    pc=0x0c0bcc58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc58u) != 0x97c0u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bcddc);
    cycles -= 1;
    goto blk_0c0bcc5a;
}
blk_0c0bcc5a: {
    pc=0x0c0bcc5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc5au) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bcc5c;
}
blk_0c0bcc5c: {
    pc=0x0c0bcc5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc5cu) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0bcc5e;
}
blk_0c0bcc5e: {
    pc=0x0c0bcc5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc5eu) != 0x07a4u) goto yield;
    WRITE_B(r0 + r7, (uint8_t)r10);
    cycles -= 1;
    goto blk_0c0bcc60;
}
blk_0c0bcc60: {
    pc=0x0c0bcc60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc60u) != 0x770cu) goto yield;
    r7 += 12;
    cycles -= 1;
    goto blk_0c0bcc62;
}
blk_0c0bcc62: {
    pc=0x0c0bcc62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc62u) != 0x047cu) goto yield;
    r4 = (int32_t)(int8_t)READ_B(r0 + r7);
    cycles -= 1;
    goto blk_0c0bcc64;
}
blk_0c0bcc64: {
    pc=0x0c0bcc64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc64u) != 0x98bbu) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdde);
    cycles -= 1;
    goto blk_0c0bcc66;
}
blk_0c0bcc66: {
    pc=0x0c0bcc66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc66u) != 0x7401u) goto yield;
    r4 += 1;
    cycles -= 1;
    goto blk_0c0bcc68;
}
blk_0c0bcc68: {
    pc=0x0c0bcc68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc68u) != 0x0744u) goto yield;
    WRITE_B(r0 + r7, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c0bcc6a;
}
blk_0c0bcc6a: {
    pc=0x0c0bcc6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc6au) != 0x380cu) goto yield;
    r8 += r0;
    cycles -= 1;
    goto blk_0c0bcc6c;
}
blk_0c0bcc6c: {
    pc=0x0c0bcc6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc6cu) != 0x6080u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r8);
    cycles -= 1;
    goto blk_0c0bcc6e;
}
blk_0c0bcc6e: {
    pc=0x0c0bcc6eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc6eu) != 0xcb30u) goto yield;
    r0 |= 0x30;
    cycles -= 3;
    goto blk_0c0bcc70;
}
blk_0c0bcc70: {
    pc=0x0c0bcc70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc70u) != 0x2800u) goto yield;
    WRITE_B(r8, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0bcc72;
}
blk_0c0bcc72: {
    pc=0x0c0bcc72u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc72u) != 0x7ffcu) goto yield;
    r15 += -4;
    cycles -= 1;
    goto blk_0c0bcc74;
}
blk_0c0bcc74: {
    pc=0x0c0bcc74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc74u) != 0xeb50u) goto yield;
    r11 = 80;
    cycles -= 1;
    goto blk_0c0bcc76;
}
blk_0c0bcc76: {
    pc=0x0c0bcc76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc76u) != 0x2fb2u) goto yield;
    WRITE_L(r15, r11);
    cycles -= 1;
    goto blk_0c0bcc78;
}
blk_0c0bcc78: {
    pc=0x0c0bcc78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc78u) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c0bcc7a;
}
blk_0c0bcc7a: {
    pc=0x0c0bcc7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc7au) != 0xd55eu) goto yield;
    if (!((uint32_t)(0x0c0bcdf4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf4)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bcdf4);
    cycles -= 1;
    goto blk_0c0bcc7c;
}
blk_0c0bcc7c: {
    pc=0x0c0bcc7cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc7cu) != 0xda5eu) goto yield;
    if (!((uint32_t)(0x0c0bcdf8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf8)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bcdf8);
    cycles -= 1;
    goto blk_0c0bcc7e;
}
blk_0c0bcc7e: {
    pc=0x0c0bcc7eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc7eu) != 0xd65fu) goto yield;
    if (!((uint32_t)(0x0c0bcdfc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdfc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdfc)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c0bcdfc);
    cycles -= 1;
    goto blk_0c0bcc80;
}
blk_0c0bcc80: {
    pc=0x0c0bcc80u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc80u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcc82u) != 0xe710u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bcc84u;
    r7 = 16;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bcca0: {
    pc=0x0c0bcca0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcca0u) != 0x969au) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdd8);
    cycles -= 1;
    goto blk_0c0bcca2;
}
blk_0c0bcca2: {
    pc=0x0c0bcca2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcca2u) != 0x0967u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r6 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcca4;
}
blk_0c0bcca4: {
    pc=0x0c0bcca4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcca4u) != 0xd252u) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c0bcdf0);
    cycles -= 1;
    pc=0x0c0bcca6u; goto done;
}
blk_0c0bccd0: {
    pc=0x0c0bccd0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccd0u) != 0x9882u) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdd8);
    cycles -= 1;
    goto blk_0c0bccd2;
}
blk_0c0bccd2: {
    pc=0x0c0bccd2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccd2u) != 0x0987u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bccd4;
}
blk_0c0bccd4: {
    pc=0x0c0bccd4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccd4u) != 0xd446u) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c0bcdf0);
    cycles -= 1;
    goto blk_0c0bccd6;
}
blk_0c0bccd6: {
    pc=0x0c0bccd6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccd6u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c0bccd8;
}
blk_0c0bccd8: {
    pc=0x0c0bccd8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccd8u) != 0x9082u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bcde0);
    cycles -= 1;
    goto blk_0c0bccda;
}
blk_0c0bccda: {
    pc=0x0c0bccdau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccdau) != 0x384cu) goto yield;
    r8 += r4;
    cycles -= 1;
    goto blk_0c0bccdc;
}
blk_0c0bccdc: {
    pc=0x0c0bccdcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccdcu) != 0x0a8eu) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r0 + r8);
    cycles -= 1;
    goto blk_0c0bccde;
}
blk_0c0bccde: {
    pc=0x0c0bccdeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bccdeu) != 0x2aa8u) goto yield;
    t = (r10 & r10) == 0;
    cycles -= 1;
    goto blk_0c0bcce0;
}
blk_0c0bcce0: {
    pc=0x0c0bcce0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcce0u) != 0x8906u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bccf0u; goto done; }
    goto blk_0c0bcce2;
}
blk_0c0bcce2: {
    pc=0x0c0bcce2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcce2u) != 0x937fu) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c0bcde4);
    cycles -= 1;
    goto blk_0c0bcce4;
}
blk_0c0bcce4: {
    pc=0x0c0bcce4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcce4u) != 0x3a3cu) goto yield;
    r10 += r3;
    cycles -= 1;
    goto blk_0c0bcce6;
}
blk_0c0bcce6: {
    pc=0x0c0bcce6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcce6u) != 0x08a6u) goto yield;
    WRITE_L(r0 + r8, r10);
    cycles -= 1;
    pc=0x0c0bcce8u; goto done;
}
blk_0c0bcd30: {
    pc=0x0c0bcd30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcd30u) != 0xda36u) goto yield;
    if (!((uint32_t)(0x0c0bce0c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bce0c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bce0c)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bce0c);
    cycles -= 1;
    goto blk_0c0bcd32;
}
blk_0c0bcd32: {
    pc=0x0c0bcd32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcd32u) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c0bcd34;
}
blk_0c0bcd34: {
    pc=0x0c0bcd34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcd34u) != 0xe53cu) goto yield;
    r5 = 60;
    cycles -= 1;
    goto blk_0c0bcd36;
}
blk_0c0bcd36: {
    pc=0x0c0bcd36u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcd36u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcd38u) != 0xe61eu) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bcd3au;
    r6 = 30;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bcdb0: {
    pc=0x0c0bcdb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdb0u) != 0x9412u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdd8);
    cycles -= 1;
    goto blk_0c0bcdb2;
}
blk_0c0bcdb2: {
    pc=0x0c0bcdb2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdb2u) != 0x0947u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r4 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcdb4;
}
blk_0c0bcdb4: {
    pc=0x0c0bcdb4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdb4u) != 0xd70eu) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcdf0)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bcdf0);
    cycles -= 1;
    goto blk_0c0bcdb6;
}
blk_0c0bcdb6: {
    pc=0x0c0bcdb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdb6u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bcdb8;
}
blk_0c0bcdb8: {
    pc=0x0c0bcdb8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdb8u) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bcdba;
}
blk_0c0bcdba: {
    pc=0x0c0bcdbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdbau) != 0x7054u) goto yield;
    r0 += 84;
    cycles -= 1;
    goto blk_0c0bcdbc;
}
blk_0c0bcdbc: {
    pc=0x0c0bcdbcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdbcu) != 0x6102u) goto yield;
    if (!((uint32_t)(r0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r0);
    cycles -= 1;
    goto blk_0c0bcdbe;
}
blk_0c0bcdbe: {
    pc=0x0c0bcdbeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdbeu) != 0x9615u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bcdec);
    cycles -= 1;
    goto blk_0c0bcdc0;
}
blk_0c0bcdc0: {
    pc=0x0c0bcdc0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdc0u) != 0x3166u) goto yield;
    t = ((uint32_t)r1 > (uint32_t)r6);
    cycles -= 1;
    goto blk_0c0bcdc2;
}
blk_0c0bcdc2: {
    pc=0x0c0bcdc2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdc2u) != 0x8f04u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdc4u) != 0x70acu) goto yield;
    const int taken = (!t) != 0;
    r0 += -84;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bcdce; }
    goto blk_0c0bcdc6;
}
blk_0c0bcdc6: {
    pc=0x0c0bcdc6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdc6u) != 0x980eu) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0bcde6);
    cycles -= 1;
    goto blk_0c0bcdc8;
}
blk_0c0bcdc8: {
    pc=0x0c0bcdc8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdc8u) != 0x038cu) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0bcdca;
}
blk_0c0bcdca: {
    pc=0x0c0bcdcau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdcau) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c0bcdcc;
}
blk_0c0bcdcc: {
    pc=0x0c0bcdccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdccu) != 0x0834u) goto yield;
    WRITE_B(r0 + r8, (uint8_t)r3);
    cycles -= 1;
    goto blk_0c0bcdce;
}
blk_0c0bcdce: {
    pc=0x0c0bcdceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdceu) != 0x920bu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bcde8);
    cycles -= 1;
    goto blk_0c0bcdd0;
}
blk_0c0bcdd0: {
    pc=0x0c0bcdd0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdd0u) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c0bcdd2;
}
blk_0c0bcdd2: {
    pc=0x0c0bcdd2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcdd2u) != 0x0214u) goto yield;
    WRITE_B(r0 + r2, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c0bcdd4u; goto done;
}
blk_0c0bceae: {
    pc=0x0c0bceaeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bceaeu) != 0x0323u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bceb0u) != 0x0009u) goto yield;
    const uint32_t target = r3 + 0x0c0bceb2u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bcec0: {
    pc=0x0c0bcec0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcec0u) != 0x9265u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf8e);
    cycles -= 1;
    goto blk_0c0bcec2;
}
blk_0c0bcec2: {
    pc=0x0c0bcec2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcec2u) != 0xea00u) goto yield;
    r10 = 0;
    cycles -= 1;
    goto blk_0c0bcec4;
}
blk_0c0bcec4: {
    pc=0x0c0bcec4u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcec4u) != 0x0927u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcec6;
}
blk_0c0bcec6: {
    pc=0x0c0bcec6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcec6u) != 0xd037u) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bcfa4);
    cycles -= 1;
    goto blk_0c0bcec8;
}
blk_0c0bcec8: {
    pc=0x0c0bcec8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcec8u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bceca;
}
blk_0c0bceca: {
    pc=0x0c0bcecau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcecau) != 0x330cu) goto yield;
    r3 += r0;
    cycles -= 1;
    goto blk_0c0bcecc;
}
blk_0c0bcecc: {
    pc=0x0c0bceccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bceccu) != 0x9563u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf96);
    cycles -= 1;
    goto blk_0c0bcece;
}
blk_0c0bcece: {
    pc=0x0c0bceceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bceceu) != 0x6033u) goto yield;
    r0 = r3;
    cycles -= 1;
    pc=0x0c0bced0u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0bced0(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0bced0u: goto blk_0c0bced0;
    case 0x0c0bced2u: goto blk_0c0bced2;
    case 0x0c0bced4u: goto blk_0c0bced4;
    case 0x0c0bced6u: goto blk_0c0bced6;
    case 0x0c0bced8u: goto blk_0c0bced8;
    case 0x0c0bcedau: goto blk_0c0bceda;
    case 0x0c0bcedcu: goto blk_0c0bcedc;
    case 0x0c0bcedeu: goto blk_0c0bcede;
    case 0x0c0bcee0u: goto blk_0c0bcee0;
    case 0x0c0bcee2u: goto blk_0c0bcee2;
    case 0x0c0bcef0u: goto blk_0c0bcef0;
    case 0x0c0bcef2u: goto blk_0c0bcef2;
    case 0x0c0bcef4u: goto blk_0c0bcef4;
    case 0x0c0bcef6u: goto blk_0c0bcef6;
    case 0x0c0bcef8u: goto blk_0c0bcef8;
    case 0x0c0bcefau: goto blk_0c0bcefa;
    case 0x0c0bcefcu: goto blk_0c0bcefc;
    case 0x0c0bcf60u: goto blk_0c0bcf60;
    case 0x0c0bcf62u: goto blk_0c0bcf62;
    case 0x0c0bcf64u: goto blk_0c0bcf64;
    case 0x0c0bcf66u: goto blk_0c0bcf66;
    case 0x0c0bcf68u: goto blk_0c0bcf68;
    case 0x0c0bcf6au: goto blk_0c0bcf6a;
    case 0x0c0bcf6cu: goto blk_0c0bcf6c;
    case 0x0c0bcf6eu: goto blk_0c0bcf6e;
    case 0x0c0bcf70u: goto blk_0c0bcf70;
    case 0x0c0bcf72u: goto blk_0c0bcf72;
    case 0x0c0bcf74u: goto blk_0c0bcf74;
    case 0x0c0bcf76u: goto blk_0c0bcf76;
    case 0x0c0bcf78u: goto blk_0c0bcf78;
    case 0x0c0bcf80u: goto blk_0c0bcf80;
    case 0x0c0bcf82u: goto blk_0c0bcf82;
    case 0x0c0bcf84u: goto blk_0c0bcf84;
    case 0x0c0bcf86u: goto blk_0c0bcf86;
    case 0x0c0bcf88u: goto blk_0c0bcf88;
    case 0x0c0bcf8au: goto blk_0c0bcf8a;
    case 0x0c0bcfd2u: goto blk_0c0bcfd2;
    case 0x0c0bcfd4u: goto blk_0c0bcfd4;
    case 0x0c0bcfd6u: goto blk_0c0bcfd6;
    case 0x0c0bcfd8u: goto blk_0c0bcfd8;
    case 0x0c0bcfdau: goto blk_0c0bcfda;
    case 0x0c0bcfdcu: goto blk_0c0bcfdc;
    case 0x0c0bcfdeu: goto blk_0c0bcfde;
    case 0x0c0bcfe0u: goto blk_0c0bcfe0;
    case 0x0c0bcfe2u: goto blk_0c0bcfe2;
    case 0x0c0bcfe4u: goto blk_0c0bcfe4;
    case 0x0c0bcfe6u: goto blk_0c0bcfe6;
    case 0x0c0bcfe8u: goto blk_0c0bcfe8;
    case 0x0c0bcfeau: goto blk_0c0bcfea;
    case 0x0c0bcff2u: goto blk_0c0bcff2;
    case 0x0c0bcff4u: goto blk_0c0bcff4;
    case 0x0c0bd000u: goto blk_0c0bd000;
    case 0x0c0bd002u: goto blk_0c0bd002;
    case 0x0c0bd004u: goto blk_0c0bd004;
    case 0x0c0bd006u: goto blk_0c0bd006;
    case 0x0c0bd008u: goto blk_0c0bd008;
    case 0x0c0bd00au: goto blk_0c0bd00a;
    case 0x0c0bd00eu: goto blk_0c0bd00e;
    case 0x0c0bd012u: goto blk_0c0bd012;
    case 0x0c0bd014u: goto blk_0c0bd014;
    case 0x0c0bd016u: goto blk_0c0bd016;
    case 0x0c0bd018u: goto blk_0c0bd018;
    case 0x0c0bd01au: goto blk_0c0bd01a;
    case 0x0c0bd01cu: goto blk_0c0bd01c;
    case 0x0c0bd01eu: goto blk_0c0bd01e;
    case 0x0c0bd020u: goto blk_0c0bd020;
    case 0x0c0bd022u: goto blk_0c0bd022;
    case 0x0c0bd024u: goto blk_0c0bd024;
    case 0x0c0bd026u: goto blk_0c0bd026;
    case 0x0c0bd030u: goto blk_0c0bd030;
    case 0x0c0bd032u: goto blk_0c0bd032;
    case 0x0c0bd034u: goto blk_0c0bd034;
    case 0x0c0bd036u: goto blk_0c0bd036;
    case 0x0c0bd038u: goto blk_0c0bd038;
    case 0x0c0bd03au: goto blk_0c0bd03a;
    case 0x0c0bd03cu: goto blk_0c0bd03c;
    case 0x0c0bd03eu: goto blk_0c0bd03e;
    case 0x0c0bd040u: goto blk_0c0bd040;
    case 0x0c0bd050u: goto blk_0c0bd050;
    case 0x0c0bd052u: goto blk_0c0bd052;
    case 0x0c0bd054u: goto blk_0c0bd054;
    case 0x0c0bd056u: goto blk_0c0bd056;
    case 0x0c0bd058u: goto blk_0c0bd058;
    case 0x0c0bd05au: goto blk_0c0bd05a;
    case 0x0c0bd05cu: goto blk_0c0bd05c;
    case 0x0c0bd05eu: goto blk_0c0bd05e;
    case 0x0c0bd0f0u: goto blk_0c0bd0f0;
    case 0x0c0bd0f2u: goto blk_0c0bd0f2;
    case 0x0c0bd0f4u: goto blk_0c0bd0f4;
    case 0x0c0bd0f6u: goto blk_0c0bd0f6;
    case 0x0c0bd0f8u: goto blk_0c0bd0f8;
    case 0x0c0bd0fau: goto blk_0c0bd0fa;
    case 0x0c0bd0fcu: goto blk_0c0bd0fc;
    case 0x0c0bd0feu: goto blk_0c0bd0fe;
    case 0x0c0bd100u: goto blk_0c0bd100;
    case 0x0c0bd102u: goto blk_0c0bd102;
    case 0x0c0bd104u: goto blk_0c0bd104;
    case 0x0c0bd106u: goto blk_0c0bd106;
    case 0x0c0bd108u: goto blk_0c0bd108;
    case 0x0c0bd10au: goto blk_0c0bd10a;
    case 0x0c0bd10cu: goto blk_0c0bd10c;
    case 0x0c0bd10eu: goto blk_0c0bd10e;
    case 0x0c0bd110u: goto blk_0c0bd110;
    case 0x0c0bd112u: goto blk_0c0bd112;
    case 0x0c0bd114u: goto blk_0c0bd114;
    case 0x0c0bd116u: goto blk_0c0bd116;
    case 0x0c0bd118u: goto blk_0c0bd118;
    case 0x0c0bd11au: goto blk_0c0bd11a;
    case 0x0c0bd11cu: goto blk_0c0bd11c;
    case 0x0c0bd11eu: goto blk_0c0bd11e;
    case 0x0c0bd120u: goto blk_0c0bd120;
    case 0x0c0bd122u: goto blk_0c0bd122;
    case 0x0c0bd124u: goto blk_0c0bd124;
    case 0x0c0bd126u: goto blk_0c0bd126;
    case 0x0c0bd128u: goto blk_0c0bd128;
    case 0x0c0bd12au: goto blk_0c0bd12a;
    case 0x0c0bd12cu: goto blk_0c0bd12c;
    case 0x0c0bd12eu: goto blk_0c0bd12e;
    case 0x0c0bd130u: goto blk_0c0bd130;
    case 0x0c0bd132u: goto blk_0c0bd132;
    case 0x0c0bd140u: goto blk_0c0bd140;
    case 0x0c0bd142u: goto blk_0c0bd142;
    case 0x0c0bd144u: goto blk_0c0bd144;
    case 0x0c0bd146u: goto blk_0c0bd146;
    case 0x0c0bd148u: goto blk_0c0bd148;
    case 0x0c0bd14au: goto blk_0c0bd14a;
    case 0x0c0bd14cu: goto blk_0c0bd14c;
    case 0x0c0bd14eu: goto blk_0c0bd14e;
    default: goto done;
    }
blk_0c0bced0: {
    pc=0x0c0bced0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bced0u) != 0x9b62u) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf98);
    cycles -= 1;
    goto blk_0c0bced2;
}
blk_0c0bced2: {
    pc=0x0c0bced2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bced2u) != 0x05a5u) goto yield;
    WRITE_W(r0 + r5, (uint16_t)r10);
    cycles -= 1;
    goto blk_0c0bced4;
}
blk_0c0bced4: {
    pc=0x0c0bced4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bced4u) != 0x3b3cu) goto yield;
    r11 += r3;
    cycles -= 1;
    goto blk_0c0bced6;
}
blk_0c0bced6: {
    pc=0x0c0bced6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bced6u) != 0x60b0u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r11);
    cycles -= 1;
    goto blk_0c0bced8;
}
blk_0c0bced8: {
    pc=0x0c0bced8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bced8u) != 0xcb0cu) goto yield;
    r0 |= 0x0c;
    cycles -= 3;
    goto blk_0c0bceda;
}
blk_0c0bceda: {
    pc=0x0c0bcedau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcedau) != 0x2b00u) goto yield;
    WRITE_B(r11, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0bcedc;
}
blk_0c0bcedc: {
    pc=0x0c0bcedcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcedcu) != 0x905du) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf9a);
    cycles -= 1;
    goto blk_0c0bcede;
}
blk_0c0bcede: {
    pc=0x0c0bcedeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcedeu) != 0x013cu) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0bcee0;
}
blk_0c0bcee0: {
    pc=0x0c0bcee0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcee0u) != 0x7101u) goto yield;
    r1 += 1;
    cycles -= 1;
    goto blk_0c0bcee2;
}
blk_0c0bcee2: {
    pc=0x0c0bcee2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcee2u) != 0x0314u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c0bcee4u; goto done;
}
blk_0c0bcef0: {
    pc=0x0c0bcef0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcef0u) != 0xd72eu) goto yield;
    if (!((uint32_t)(0x0c0bcfac)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcfac)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcfac)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bcfac);
    cycles -= 1;
    goto blk_0c0bcef2;
}
blk_0c0bcef2: {
    pc=0x0c0bcef2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcef2u) != 0x7ffcu) goto yield;
    r15 += -4;
    cycles -= 1;
    goto blk_0c0bcef4;
}
blk_0c0bcef4: {
    pc=0x0c0bcef4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcef4u) != 0x6571u) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r7);
    cycles -= 1;
    goto blk_0c0bcef6;
}
blk_0c0bcef6: {
    pc=0x0c0bcef6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcef6u) != 0xe650u) goto yield;
    r6 = 80;
    cycles -= 1;
    goto blk_0c0bcef8;
}
blk_0c0bcef8: {
    pc=0x0c0bcef8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcef8u) != 0x2f62u) goto yield;
    WRITE_L(r15, r6);
    cycles -= 1;
    goto blk_0c0bcefa;
}
blk_0c0bcefa: {
    pc=0x0c0bcefau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcefau) != 0x4528u) goto yield;
    r5 <<= 16;
    cycles -= 1;
    goto blk_0c0bcefc;
}
blk_0c0bcefc: {
    pc=0x0c0bcefcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcefcu) != 0xaebeu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcefeu) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 3;
    pc=0x0c0bcc7cu; goto done;
}
blk_0c0bcf60: {
    pc=0x0c0bcf60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf60u) != 0x9315u) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf8e);
    cycles -= 1;
    goto blk_0c0bcf62;
}
blk_0c0bcf62: {
    pc=0x0c0bcf62u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf62u) != 0x0937u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcf64;
}
blk_0c0bcf64: {
    pc=0x0c0bcf64u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf64u) != 0xd80fu) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bcfa4)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bcfa4);
    cycles -= 1;
    goto blk_0c0bcf66;
}
blk_0c0bcf66: {
    pc=0x0c0bcf66u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf66u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bcf68;
}
blk_0c0bcf68: {
    pc=0x0c0bcf68u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf68u) != 0x9713u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf92);
    cycles -= 1;
    goto blk_0c0bcf6a;
}
blk_0c0bcf6a: {
    pc=0x0c0bcf6au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf6au) != 0x338cu) goto yield;
    r3 += r8;
    cycles -= 1;
    goto blk_0c0bcf6c;
}
blk_0c0bcf6c: {
    pc=0x0c0bcf6cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf6cu) != 0x373cu) goto yield;
    r7 += r3;
    cycles -= 1;
    goto blk_0c0bcf6e;
}
blk_0c0bcf6e: {
    pc=0x0c0bcf6eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf6eu) != 0x6272u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r7);
    cycles -= 1;
    goto blk_0c0bcf70;
}
blk_0c0bcf70: {
    pc=0x0c0bcf70u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf70u) != 0x4215u) goto yield;
    t = ((int32_t)r2 > 0);
    cycles -= 1;
    goto blk_0c0bcf72;
}
blk_0c0bcf72: {
    pc=0x0c0bcf72u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf72u) != 0x8b05u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bcf80; }
    goto blk_0c0bcf74;
}
blk_0c0bcf74: {
    pc=0x0c0bcf74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf74u) != 0x9514u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bcfa0);
    cycles -= 1;
    goto blk_0c0bcf76;
}
blk_0c0bcf76: {
    pc=0x0c0bcf76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf76u) != 0x325cu) goto yield;
    r2 += r5;
    cycles -= 1;
    goto blk_0c0bcf78;
}
blk_0c0bcf78: {
    pc=0x0c0bcf78u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf78u) != 0x2722u) goto yield;
    WRITE_L(r7, r2);
    cycles -= 1;
    pc=0x0c0bcf7au; goto done;
}
blk_0c0bcf80: {
    pc=0x0c0bcf80u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf80u) != 0x9206u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bcf90);
    cycles -= 1;
    goto blk_0c0bcf82;
}
blk_0c0bcf82: {
    pc=0x0c0bcf82u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf82u) != 0xe500u) goto yield;
    r5 = 0;
    cycles -= 1;
    goto blk_0c0bcf84;
}
blk_0c0bcf84: {
    pc=0x0c0bcf84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf84u) != 0x323cu) goto yield;
    r2 += r3;
    cycles -= 1;
    goto blk_0c0bcf86;
}
blk_0c0bcf86: {
    pc=0x0c0bcf86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf86u) != 0x7202u) goto yield;
    r2 += 2;
    cycles -= 1;
    goto blk_0c0bcf88;
}
blk_0c0bcf88: {
    pc=0x0c0bcf88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf88u) != 0x2752u) goto yield;
    WRITE_L(r7, r5);
    cycles -= 1;
    goto blk_0c0bcf8a;
}
blk_0c0bcf8a: {
    pc=0x0c0bcf8au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf8au) != 0xaecau) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcf8cu) != 0x2250u) goto yield;
    WRITE_B(r2, (uint8_t)r5);
    cycles -= 3;
    pc=0x0c0bcd22u; goto done;
}
blk_0c0bcfd2: {
    pc=0x0c0bcfd2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfd2u) != 0x003cu) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0bcfd4;
}
blk_0c0bcfd4: {
    pc=0x0c0bcfd4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfd4u) != 0xc930u) goto yield;
    r0 &= 0x30;
    cycles -= 1;
    goto blk_0c0bcfd6;
}
blk_0c0bcfd6: {
    pc=0x0c0bcfd6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfd6u) != 0x8830u) goto yield;
    t = (r0 == 48);
    cycles -= 1;
    goto blk_0c0bcfd8;
}
blk_0c0bcfd8: {
    pc=0x0c0bcfd8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfd8u) != 0x890au) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bcff0u; goto done; }
    goto blk_0c0bcfda;
}
blk_0c0bcfda: {
    pc=0x0c0bcfdau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfdau) != 0x9b72u) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0c2);
    cycles -= 1;
    goto blk_0c0bcfdc;
}
blk_0c0bcfdc: {
    pc=0x0c0bcfdcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfdcu) != 0xe600u) goto yield;
    r6 = 0;
    cycles -= 1;
    goto blk_0c0bcfde;
}
blk_0c0bcfde: {
    pc=0x0c0bcfdeu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfdeu) != 0x09b7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r11 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bcfe0;
}
blk_0c0bcfe0: {
    pc=0x0c0bcfe0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfe0u) != 0xd53bu) goto yield;
    if (!((uint32_t)(0x0c0bd0d0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd0d0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd0d0)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bd0d0);
    cycles -= 1;
    goto blk_0c0bcfe2;
}
blk_0c0bcfe2: {
    pc=0x0c0bcfe2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfe2u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bcfe4;
}
blk_0c0bcfe4: {
    pc=0x0c0bcfe4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfe4u) != 0x350cu) goto yield;
    r5 += r0;
    cycles -= 1;
    goto blk_0c0bcfe6;
}
blk_0c0bcfe6: {
    pc=0x0c0bcfe6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfe6u) != 0x906du) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0c4);
    cycles -= 1;
    goto blk_0c0bcfe8;
}
blk_0c0bcfe8: {
    pc=0x0c0bcfe8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfe8u) != 0x0564u) goto yield;
    WRITE_B(r0 + r5, (uint8_t)r6);
    cycles -= 1;
    goto blk_0c0bcfea;
}
blk_0c0bcfea: {
    pc=0x0c0bcfeau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfeau) != 0xad51u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcfecu) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0bca90u; goto done;
}
blk_0c0bcff2: {
    pc=0x0c0bcff2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcff2u) != 0x7301u) goto yield;
    r3 += 1;
    cycles -= 1;
    goto blk_0c0bcff4;
}
blk_0c0bcff4: {
    pc=0x0c0bcff4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcff4u) != 0xaff1u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bcff6u) != 0x2730u) goto yield;
    WRITE_B(r7, (uint8_t)r3);
    cycles -= 3;
    goto blk_0c0bcfda;
}
blk_0c0bd000: {
    pc=0x0c0bd000u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd000u) != 0x7502u) goto yield;
    r5 += 2;
    cycles -= 1;
    goto blk_0c0bd002;
}
blk_0c0bd002: {
    pc=0x0c0bd002u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd002u) != 0x6750u) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r5);
    cycles -= 1;
    goto blk_0c0bd004;
}
blk_0c0bd004: {
    pc=0x0c0bd004u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd004u) != 0x617eu) goto yield;
    r1 = (int32_t)(int8_t)r7;
    cycles -= 1;
    goto blk_0c0bd006;
}
blk_0c0bd006: {
    pc=0x0c0bd006u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd006u) != 0x6013u) goto yield;
    r0 = r1;
    cycles -= 1;
    goto blk_0c0bd008;
}
blk_0c0bd008: {
    pc=0x0c0bd008u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd008u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c0bd00a;
}
blk_0c0bd00a: {
    pc=0x0c0bd00au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd00au) != 0x8d21u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd00cu) != 0x3147u) goto yield;
    const int taken = (t) != 0;
    t = ((int32_t)r1 > (int32_t)r4);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bd050; }
    goto blk_0c0bd00e;
}
blk_0c0bd00e: {
    pc=0x0c0bd00eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd00eu) != 0x8d0fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd010u) != 0x8802u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bd030; }
    goto blk_0c0bd012;
}
blk_0c0bd012: {
    pc=0x0c0bd012u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd012u) != 0x2118u) goto yield;
    t = (r1 & r1) == 0;
    cycles -= 1;
    goto blk_0c0bd014;
}
blk_0c0bd014: {
    pc=0x0c0bd014u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd014u) != 0x8be9u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bcfea; }
    goto blk_0c0bd016;
}
blk_0c0bd016: {
    pc=0x0c0bd016u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd016u) != 0x9656u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0c6);
    cycles -= 1;
    goto blk_0c0bd018;
}
blk_0c0bd018: {
    pc=0x0c0bd018u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd018u) != 0x363cu) goto yield;
    r6 += r3;
    cycles -= 1;
    goto blk_0c0bd01a;
}
blk_0c0bd01a: {
    pc=0x0c0bd01au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd01au) != 0x6060u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r6);
    cycles -= 1;
    goto blk_0c0bd01c;
}
blk_0c0bd01c: {
    pc=0x0c0bd01cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd01cu) != 0xcb30u) goto yield;
    r0 |= 0x30;
    cycles -= 3;
    goto blk_0c0bd01e;
}
blk_0c0bd01e: {
    pc=0x0c0bd01eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd01eu) != 0x2600u) goto yield;
    WRITE_B(r6, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0bd020;
}
blk_0c0bd020: {
    pc=0x0c0bd020u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd020u) != 0x6273u) goto yield;
    r2 = r7;
    cycles -= 1;
    goto blk_0c0bd022;
}
blk_0c0bd022: {
    pc=0x0c0bd022u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd022u) != 0x7201u) goto yield;
    r2 += 1;
    cycles -= 1;
    goto blk_0c0bd024;
}
blk_0c0bd024: {
    pc=0x0c0bd024u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd024u) != 0x2520u) goto yield;
    WRITE_B(r5, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c0bd026;
}
blk_0c0bd026: {
    pc=0x0c0bd026u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd026u) != 0xad33u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd028u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0bca90u; goto done;
}
blk_0c0bd030: {
    pc=0x0c0bd030u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd030u) != 0x8bf9u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd026; }
    goto blk_0c0bd032;
}
blk_0c0bd032: {
    pc=0x0c0bd032u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd032u) != 0xe700u) goto yield;
    r7 = 0;
    cycles -= 1;
    goto blk_0c0bd034;
}
blk_0c0bd034: {
    pc=0x0c0bd034u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd034u) != 0x9447u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0c6);
    cycles -= 1;
    goto blk_0c0bd036;
}
blk_0c0bd036: {
    pc=0x0c0bd036u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd036u) != 0x343cu) goto yield;
    r4 += r3;
    cycles -= 1;
    goto blk_0c0bd038;
}
blk_0c0bd038: {
    pc=0x0c0bd038u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd038u) != 0x6040u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r4);
    cycles -= 1;
    goto blk_0c0bd03a;
}
blk_0c0bd03a: {
    pc=0x0c0bd03au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd03au) != 0x6123u) goto yield;
    r1 = r2;
    cycles -= 1;
    goto blk_0c0bd03c;
}
blk_0c0bd03c: {
    pc=0x0c0bd03cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd03cu) != 0xc9cfu) goto yield;
    r0 &= 0xcf;
    cycles -= 1;
    goto blk_0c0bd03e;
}
blk_0c0bd03e: {
    pc=0x0c0bd03eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd03eu) != 0x2400u) goto yield;
    WRITE_B(r4, (uint8_t)r0);
    cycles -= 1;
    goto blk_0c0bd040;
}
blk_0c0bd040: {
    pc=0x0c0bd040u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd040u) != 0xada4u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd042u) != 0x2570u) goto yield;
    WRITE_B(r5, (uint8_t)r7);
    cycles -= 3;
    pc=0x0c0bcb8cu; goto done;
}
blk_0c0bd050: {
    pc=0x0c0bd050u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd050u) != 0x903au) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0c8);
    cycles -= 1;
    goto blk_0c0bd052;
}
blk_0c0bd052: {
    pc=0x0c0bd052u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd052u) != 0x0b3cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0bd054;
}
blk_0c0bd054: {
    pc=0x0c0bd054u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd054u) != 0x7b01u) goto yield;
    r11 += 1;
    cycles -= 1;
    goto blk_0c0bd056;
}
blk_0c0bd056: {
    pc=0x0c0bd056u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd056u) != 0x03b4u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r11);
    cycles -= 1;
    goto blk_0c0bd058;
}
blk_0c0bd058: {
    pc=0x0c0bd058u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd058u) != 0x61bcu) goto yield;
    r1 = (uint8_t)r11;
    cycles -= 1;
    goto blk_0c0bd05a;
}
blk_0c0bd05a: {
    pc=0x0c0bd05au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd05au) != 0x9036u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd0ca);
    cycles -= 1;
    goto blk_0c0bd05c;
}
blk_0c0bd05c: {
    pc=0x0c0bd05cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd05cu) != 0x3106u) goto yield;
    t = ((uint32_t)r1 > (uint32_t)r0);
    cycles -= 1;
    goto blk_0c0bd05e;
}
blk_0c0bd05e: {
    pc=0x0c0bd05eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd05eu) != 0x89dfu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd020; }
    pc=0x0c0bd060u; goto done;
}
blk_0c0bd0f0: {
    pc=0x0c0bd0f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0f0u) != 0x9bb4u) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd0f2;
}
blk_0c0bd0f2: {
    pc=0x0c0bd0f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0f2u) != 0xea00u) goto yield;
    r10 = 0;
    cycles -= 1;
    goto blk_0c0bd0f4;
}
blk_0c0bd0f4: {
    pc=0x0c0bd0f4u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0f4u) != 0x09b7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r11 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd0f6;
}
blk_0c0bd0f6: {
    pc=0x0c0bd0f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0f6u) != 0xd85fu) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd0f8;
}
blk_0c0bd0f8: {
    pc=0x0c0bd0f8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0f8u) != 0x94b1u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25e);
    cycles -= 1;
    goto blk_0c0bd0fa;
}
blk_0c0bd0fa: {
    pc=0x0c0bd0fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0fau) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bd0fc;
}
blk_0c0bd0fc: {
    pc=0x0c0bd0fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0fcu) != 0x308cu) goto yield;
    r0 += r8;
    cycles -= 1;
    goto blk_0c0bd0fe;
}
blk_0c0bd0fe: {
    pc=0x0c0bd0feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd0feu) != 0x04a5u) goto yield;
    WRITE_W(r0 + r4, (uint16_t)r10);
    cycles -= 1;
    goto blk_0c0bd100;
}
blk_0c0bd100: {
    pc=0x0c0bd100u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd100u) != 0x740bu) goto yield;
    r4 += 11;
    cycles -= 1;
    goto blk_0c0bd102;
}
blk_0c0bd102: {
    pc=0x0c0bd102u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd102u) != 0x024cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r4);
    cycles -= 1;
    goto blk_0c0bd104;
}
blk_0c0bd104: {
    pc=0x0c0bd104u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd104u) != 0x7201u) goto yield;
    r2 += 1;
    cycles -= 1;
    goto blk_0c0bd106;
}
blk_0c0bd106: {
    pc=0x0c0bd106u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd106u) != 0x0424u) goto yield;
    WRITE_B(r0 + r4, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c0bd108;
}
blk_0c0bd108: {
    pc=0x0c0bd108u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd108u) != 0x90a8u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd10a;
}
blk_0c0bd10a: {
    pc=0x0c0bd10au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd10au) != 0x7ffcu) goto yield;
    r15 += -4;
    cycles -= 1;
    goto blk_0c0bd10c;
}
blk_0c0bd10c: {
    pc=0x0c0bd10cu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd10cu) != 0x0907u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd10e;
}
blk_0c0bd10e: {
    pc=0x0c0bd10eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd10eu) != 0xd559u) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd110;
}
blk_0c0bd110: {
    pc=0x0c0bd110u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd110u) != 0xe650u) goto yield;
    r6 = 80;
    cycles -= 1;
    goto blk_0c0bd112;
}
blk_0c0bd112: {
    pc=0x0c0bd112u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd112u) != 0x0a1au) goto yield;
    r10 = macl;
    cycles -= 1;
    goto blk_0c0bd114;
}
blk_0c0bd114: {
    pc=0x0c0bd114u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd114u) != 0x90a4u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd260);
    cycles -= 1;
    goto blk_0c0bd116;
}
blk_0c0bd116: {
    pc=0x0c0bd116u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd116u) != 0x3a5cu) goto yield;
    r10 += r5;
    cycles -= 1;
    goto blk_0c0bd118;
}
blk_0c0bd118: {
    pc=0x0c0bd118u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd118u) != 0x00acu) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r0 + r10);
    cycles -= 1;
    goto blk_0c0bd11a;
}
blk_0c0bd11a: {
    pc=0x0c0bd11au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd11au) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c0bd11c;
}
blk_0c0bd11c: {
    pc=0x0c0bd11cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd11cu) != 0xc940u) goto yield;
    r0 &= 0x40;
    cycles -= 1;
    goto blk_0c0bd11e;
}
blk_0c0bd11e: {
    pc=0x0c0bd11eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd11eu) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0bd120;
}
blk_0c0bd120: {
    pc=0x0c0bd120u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd120u) != 0x0029u) goto yield;
    r0 = t;
    cycles -= 1;
    goto blk_0c0bd122;
}
blk_0c0bd122: {
    pc=0x0c0bd122u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd122u) != 0xd755u) goto yield;
    if (!((uint32_t)(0x0c0bd278)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd278)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd278)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bd278);
    cycles -= 1;
    goto blk_0c0bd124;
}
blk_0c0bd124: {
    pc=0x0c0bd124u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd124u) != 0xca01u) goto yield;
    r0 ^= 0x01;
    cycles -= 1;
    goto blk_0c0bd126;
}
blk_0c0bd126: {
    pc=0x0c0bd126u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd126u) != 0x300cu) goto yield;
    r0 += r0;
    cycles -= 1;
    goto blk_0c0bd128;
}
blk_0c0bd128: {
    pc=0x0c0bd128u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd128u) != 0x057du) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r0 + r7);
    cycles -= 1;
    goto blk_0c0bd12a;
}
blk_0c0bd12a: {
    pc=0x0c0bd12au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd12au) != 0xd854u) goto yield;
    if (!((uint32_t)(0x0c0bd27c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd27c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd27c)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bd27c);
    cycles -= 1;
    goto blk_0c0bd12c;
}
blk_0c0bd12c: {
    pc=0x0c0bd12cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd12cu) != 0x4528u) goto yield;
    r5 <<= 16;
    cycles -= 1;
    goto blk_0c0bd12e;
}
blk_0c0bd12e: {
    pc=0x0c0bd12eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd12eu) != 0x2f62u) goto yield;
    WRITE_L(r15, r6);
    cycles -= 1;
    goto blk_0c0bd130;
}
blk_0c0bd130: {
    pc=0x0c0bd130u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd130u) != 0xd653u) goto yield;
    if (!((uint32_t)(0x0c0bd280)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd280)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd280)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c0bd280);
    cycles -= 1;
    goto blk_0c0bd132;
}
blk_0c0bd132: {
    pc=0x0c0bd132u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd132u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd134u) != 0xe710u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0bd136u;
    r7 = 16;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd140: {
    pc=0x0c0bd140u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd140u) != 0x9b8cu) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd142;
}
blk_0c0bd142: {
    pc=0x0c0bd142u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd142u) != 0x09b7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r11 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd144;
}
blk_0c0bd144: {
    pc=0x0c0bd144u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd144u) != 0xd24bu) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd146;
}
blk_0c0bd146: {
    pc=0x0c0bd146u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd146u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c0bd148;
}
blk_0c0bd148: {
    pc=0x0c0bd148u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd148u) != 0x908cu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd264);
    cycles -= 1;
    goto blk_0c0bd14a;
}
blk_0c0bd14a: {
    pc=0x0c0bd14au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd14au) != 0x382cu) goto yield;
    r8 += r2;
    cycles -= 1;
    goto blk_0c0bd14c;
}
blk_0c0bd14c: {
    pc=0x0c0bd14cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd14cu) != 0x028eu) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r8)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0 + r8);
    cycles -= 1;
    goto blk_0c0bd14e;
}
blk_0c0bd14e: {
    pc=0x0c0bd14eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd14eu) != 0xd44du) goto yield;
    if (!((uint32_t)(0x0c0bd284)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd284)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd284)!=0x0c1de160u)) goto yield;
    r4 = READ_L_PC(0x0c0bd284);
    cycles -= 1;
    pc=0x0c0bd150u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0bd150(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0bd150u: goto blk_0c0bd150;
    case 0x0c0bd1a0u: goto blk_0c0bd1a0;
    case 0x0c0bd1a2u: goto blk_0c0bd1a2;
    case 0x0c0bd1a4u: goto blk_0c0bd1a4;
    case 0x0c0bd1a6u: goto blk_0c0bd1a6;
    case 0x0c0bd1a8u: goto blk_0c0bd1a8;
    case 0x0c0bd1aau: goto blk_0c0bd1aa;
    case 0x0c0bd1acu: goto blk_0c0bd1ac;
    case 0x0c0bd1aeu: goto blk_0c0bd1ae;
    case 0x0c0bd1b0u: goto blk_0c0bd1b0;
    case 0x0c0bd1b2u: goto blk_0c0bd1b2;
    case 0x0c0bd1b4u: goto blk_0c0bd1b4;
    case 0x0c0bd1b8u: goto blk_0c0bd1b8;
    case 0x0c0bd1bau: goto blk_0c0bd1ba;
    case 0x0c0bd1bcu: goto blk_0c0bd1bc;
    case 0x0c0bd1beu: goto blk_0c0bd1be;
    case 0x0c0bd1d0u: goto blk_0c0bd1d0;
    case 0x0c0bd1d2u: goto blk_0c0bd1d2;
    case 0x0c0bd1d4u: goto blk_0c0bd1d4;
    case 0x0c0bd1e0u: goto blk_0c0bd1e0;
    case 0x0c0bd1e2u: goto blk_0c0bd1e2;
    case 0x0c0bd1e4u: goto blk_0c0bd1e4;
    case 0x0c0bd1e6u: goto blk_0c0bd1e6;
    case 0x0c0bd1e8u: goto blk_0c0bd1e8;
    case 0x0c0bd1eau: goto blk_0c0bd1ea;
    case 0x0c0bd1ecu: goto blk_0c0bd1ec;
    case 0x0c0bd1eeu: goto blk_0c0bd1ee;
    case 0x0c0bd1f0u: goto blk_0c0bd1f0;
    case 0x0c0bd1f2u: goto blk_0c0bd1f2;
    case 0x0c0bd1f4u: goto blk_0c0bd1f4;
    case 0x0c0bd1f6u: goto blk_0c0bd1f6;
    case 0x0c0bd1f8u: goto blk_0c0bd1f8;
    case 0x0c0bd1fau: goto blk_0c0bd1fa;
    case 0x0c0bd1fcu: goto blk_0c0bd1fc;
    case 0x0c0bd1feu: goto blk_0c0bd1fe;
    case 0x0c0bd200u: goto blk_0c0bd200;
    case 0x0c0bd202u: goto blk_0c0bd202;
    case 0x0c0bd220u: goto blk_0c0bd220;
    case 0x0c0bd222u: goto blk_0c0bd222;
    case 0x0c0bd224u: goto blk_0c0bd224;
    case 0x0c0bd226u: goto blk_0c0bd226;
    case 0x0c0bd230u: goto blk_0c0bd230;
    case 0x0c0bd232u: goto blk_0c0bd232;
    case 0x0c0bd234u: goto blk_0c0bd234;
    case 0x0c0bd236u: goto blk_0c0bd236;
    case 0x0c0bd238u: goto blk_0c0bd238;
    case 0x0c0bd23au: goto blk_0c0bd23a;
    case 0x0c0bd23cu: goto blk_0c0bd23c;
    case 0x0c0bd23eu: goto blk_0c0bd23e;
    case 0x0c0bd240u: goto blk_0c0bd240;
    case 0x0c0bd242u: goto blk_0c0bd242;
    case 0x0c0bd246u: goto blk_0c0bd246;
    case 0x0c0bd248u: goto blk_0c0bd248;
    case 0x0c0bd24au: goto blk_0c0bd24a;
    case 0x0c0bd24cu: goto blk_0c0bd24c;
    case 0x0c0bd24eu: goto blk_0c0bd24e;
    case 0x0c0bd250u: goto blk_0c0bd250;
    case 0x0c0bd252u: goto blk_0c0bd252;
    case 0x0c0bd254u: goto blk_0c0bd254;
    case 0x0c0bd256u: goto blk_0c0bd256;
    case 0x0c0bd258u: goto blk_0c0bd258;
    case 0x0c0bd402u: goto blk_0c0bd402;
    case 0x0c0bd440u: goto blk_0c0bd440;
    case 0x0c0bd442u: goto blk_0c0bd442;
    case 0x0c0bd46au: goto blk_0c0bd46a;
    case 0x0c0bd46cu: goto blk_0c0bd46c;
    case 0x0c0bd4a0u: goto blk_0c0bd4a0;
    case 0x0c0bd4a2u: goto blk_0c0bd4a2;
    case 0x0c0bd4b0u: goto blk_0c0bd4b0;
    case 0x0c0bd4b2u: goto blk_0c0bd4b2;
    case 0x0c0bd4b4u: goto blk_0c0bd4b4;
    case 0x0c0bd4c0u: goto blk_0c0bd4c0;
    case 0x0c0bd4c2u: goto blk_0c0bd4c2;
    case 0x0c0bd4c4u: goto blk_0c0bd4c4;
    case 0x0c0bd584u: goto blk_0c0bd584;
    case 0x0c0bd586u: goto blk_0c0bd586;
    case 0x0c0bd588u: goto blk_0c0bd588;
    case 0x0c0bd58au: goto blk_0c0bd58a;
    case 0x0c0bd58cu: goto blk_0c0bd58c;
    case 0x0c0bd660u: goto blk_0c0bd660;
    case 0x0c0bd662u: goto blk_0c0bd662;
    case 0x0c0bd664u: goto blk_0c0bd664;
    case 0x0c0bd666u: goto blk_0c0bd666;
    case 0x0c0bd668u: goto blk_0c0bd668;
    case 0x0c0bd66au: goto blk_0c0bd66a;
    case 0x0c0bd66cu: goto blk_0c0bd66c;
    case 0x0c0bd66eu: goto blk_0c0bd66e;
    case 0x0c0bd670u: goto blk_0c0bd670;
    case 0x0c0bd672u: goto blk_0c0bd672;
    case 0x0c0bd674u: goto blk_0c0bd674;
    case 0x0c0bd676u: goto blk_0c0bd676;
    case 0x0c0bd678u: goto blk_0c0bd678;
    case 0x0c0bd67au: goto blk_0c0bd67a;
    case 0x0c0bd67cu: goto blk_0c0bd67c;
    case 0x0c0bd67eu: goto blk_0c0bd67e;
    case 0x0c0bd680u: goto blk_0c0bd680;
    case 0x0c0bd682u: goto blk_0c0bd682;
    case 0x0c0bd684u: goto blk_0c0bd684;
    case 0x0c0bd686u: goto blk_0c0bd686;
    case 0x0c0bd688u: goto blk_0c0bd688;
    case 0x0c0bd68au: goto blk_0c0bd68a;
    case 0x0c0bd68cu: goto blk_0c0bd68c;
    case 0x0c0bd68eu: goto blk_0c0bd68e;
    case 0x0c0bd692u: goto blk_0c0bd692;
    case 0x0c0bd694u: goto blk_0c0bd694;
    case 0x0c0bd73cu: goto blk_0c0bd73c;
    case 0x0c0bd7d0u: goto blk_0c0bd7d0;
    case 0x0c0bd7d2u: goto blk_0c0bd7d2;
    case 0x0c0bd7d4u: goto blk_0c0bd7d4;
    case 0x0c0bd7d6u: goto blk_0c0bd7d6;
    case 0x0c0bd7d8u: goto blk_0c0bd7d8;
    case 0x0c0bd7dau: goto blk_0c0bd7da;
    case 0x0c0bd7dcu: goto blk_0c0bd7dc;
    case 0x0c0bd7deu: goto blk_0c0bd7de;
    case 0x0c0bd7e0u: goto blk_0c0bd7e0;
    case 0x0c0bd7e2u: goto blk_0c0bd7e2;
    case 0x0c0bd7e4u: goto blk_0c0bd7e4;
    case 0x0c0bd7e6u: goto blk_0c0bd7e6;
    case 0x0c0bd7e8u: goto blk_0c0bd7e8;
    case 0x0c0bd7eau: goto blk_0c0bd7ea;
    case 0x0c0bd7ecu: goto blk_0c0bd7ec;
    case 0x0c0bd7eeu: goto blk_0c0bd7ee;
    case 0x0c0bd860u: goto blk_0c0bd860;
    case 0x0c0bd862u: goto blk_0c0bd862;
    case 0x0c0bd864u: goto blk_0c0bd864;
    case 0x0c0bd866u: goto blk_0c0bd866;
    case 0x0c0bd868u: goto blk_0c0bd868;
    case 0x0c0bd86au: goto blk_0c0bd86a;
    default: goto done;
    }
blk_0c0bd150: {
    pc=0x0c0bd150u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd150u) != 0x3247u) goto yield;
    t = ((int32_t)r2 > (int32_t)r4);
    cycles -= 1;
    pc=0x0c0bd152u; goto done;
}
blk_0c0bd1a0: {
    pc=0x0c0bd1a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1a0u) != 0x975cu) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd1a2;
}
blk_0c0bd1a2: {
    pc=0x0c0bd1a2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1a2u) != 0x0977u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r7 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd1a4;
}
blk_0c0bd1a4: {
    pc=0x0c0bd1a4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1a4u) != 0xd833u) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd1a6;
}
blk_0c0bd1a6: {
    pc=0x0c0bd1a6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1a6u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bd1a8;
}
blk_0c0bd1a8: {
    pc=0x0c0bd1a8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1a8u) != 0x975cu) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bd264);
    cycles -= 1;
    goto blk_0c0bd1aa;
}
blk_0c0bd1aa: {
    pc=0x0c0bd1aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1aau) != 0x338cu) goto yield;
    r3 += r8;
    cycles -= 1;
    goto blk_0c0bd1ac;
}
blk_0c0bd1ac: {
    pc=0x0c0bd1acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1acu) != 0x373cu) goto yield;
    r7 += r3;
    cycles -= 1;
    goto blk_0c0bd1ae;
}
blk_0c0bd1ae: {
    pc=0x0c0bd1aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1aeu) != 0x6272u) goto yield;
    if (!((uint32_t)(r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r7)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r7);
    cycles -= 1;
    goto blk_0c0bd1b0;
}
blk_0c0bd1b0: {
    pc=0x0c0bd1b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1b0u) != 0x4215u) goto yield;
    t = ((int32_t)r2 > 0);
    cycles -= 1;
    goto blk_0c0bd1b2;
}
blk_0c0bd1b2: {
    pc=0x0c0bd1b2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1b2u) != 0x8b01u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd1b8; }
    goto blk_0c0bd1b4;
}
blk_0c0bd1b4: {
    pc=0x0c0bd1b4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1b4u) != 0xaedeu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1b6u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0bcf74u; goto done;
}
blk_0c0bd1b8: {
    pc=0x0c0bd1b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1b8u) != 0xe000u) goto yield;
    r0 = 0;
    cycles -= 1;
    goto blk_0c0bd1ba;
}
blk_0c0bd1ba: {
    pc=0x0c0bd1bau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1bau) != 0x2702u) goto yield;
    WRITE_L(r7, r0);
    cycles -= 1;
    goto blk_0c0bd1bc;
}
blk_0c0bd1bc: {
    pc=0x0c0bd1bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1bcu) != 0x9051u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd262);
    cycles -= 1;
    goto blk_0c0bd1be;
}
blk_0c0bd1be: {
    pc=0x0c0bd1beu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1beu) != 0xae8fu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1c0u) != 0x013cu) goto yield;
    r1 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 3;
    pc=0x0c0bcee0u; goto done;
}
blk_0c0bd1d0: {
    pc=0x0c0bd1d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1d0u) != 0xdb2du) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bd288);
    cycles -= 1;
    goto blk_0c0bd1d2;
}
blk_0c0bd1d2: {
    pc=0x0c0bd1d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1d2u) != 0x6493u) goto yield;
    r4 = r9;
    cycles -= 1;
    goto blk_0c0bd1d4;
}
blk_0c0bd1d4: {
    pc=0x0c0bd1d4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1d4u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1d6u) != 0xe578u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0bd1d8u;
    r5 = 120;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd1e0: {
    pc=0x0c0bd1e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1e0u) != 0x9a3cu) goto yield;
    r10 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd1e2;
}
blk_0c0bd1e2: {
    pc=0x0c0bd1e2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1e2u) != 0x09a7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r10 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd1e4;
}
blk_0c0bd1e4: {
    pc=0x0c0bd1e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1e4u) != 0xd623u) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r6 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd1e6;
}
blk_0c0bd1e6: {
    pc=0x0c0bd1e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1e6u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c0bd1e8;
}
blk_0c0bd1e8: {
    pc=0x0c0bd1e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1e8u) != 0x9b40u) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bd26c);
    cycles -= 1;
    goto blk_0c0bd1ea;
}
blk_0c0bd1ea: {
    pc=0x0c0bd1eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1eau) != 0x386cu) goto yield;
    r8 += r6;
    cycles -= 1;
    goto blk_0c0bd1ec;
}
blk_0c0bd1ec: {
    pc=0x0c0bd1ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1ecu) != 0x3b8cu) goto yield;
    r11 += r8;
    cycles -= 1;
    goto blk_0c0bd1ee;
}
blk_0c0bd1ee: {
    pc=0x0c0bd1eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1eeu) != 0x6ab3u) goto yield;
    r10 = r11;
    cycles -= 1;
    goto blk_0c0bd1f0;
}
blk_0c0bd1f0: {
    pc=0x0c0bd1f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1f0u) != 0x7a02u) goto yield;
    r10 += 2;
    cycles -= 1;
    goto blk_0c0bd1f2;
}
blk_0c0bd1f2: {
    pc=0x0c0bd1f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1f2u) != 0x62a0u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r10);
    cycles -= 1;
    goto blk_0c0bd1f4;
}
blk_0c0bd1f4: {
    pc=0x0c0bd1f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1f4u) != 0x602eu) goto yield;
    r0 = (int32_t)(int8_t)r2;
    cycles -= 1;
    goto blk_0c0bd1f6;
}
blk_0c0bd1f6: {
    pc=0x0c0bd1f6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1f6u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0bd1f8;
}
blk_0c0bd1f8: {
    pc=0x0c0bd1f8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1f8u) != 0x8912u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd220; }
    goto blk_0c0bd1fa;
}
blk_0c0bd1fa: {
    pc=0x0c0bd1fau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1fau) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c0bd1fc;
}
blk_0c0bd1fc: {
    pc=0x0c0bd1fcu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1fcu) != 0x8b05u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bd20au; goto done; }
    goto blk_0c0bd1fe;
}
blk_0c0bd1fe: {
    pc=0x0c0bd1feu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd1feu) != 0xd022u) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd288)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bd288);
    cycles -= 1;
    goto blk_0c0bd200;
}
blk_0c0bd200: {
    pc=0x0c0bd200u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd200u) != 0x9532u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bd268);
    cycles -= 1;
    goto blk_0c0bd202;
}
blk_0c0bd202: {
    pc=0x0c0bd202u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd202u) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd204u) != 0x6493u) goto yield;
    const uint32_t target = r0;
    pr = 0x0c0bd206u;
    r4 = r9;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd220: {
    pc=0x0c0bd220u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd220u) != 0x9125u) goto yield;
    r1 = (int32_t)(int16_t)READ_W_PC(0x0c0bd26e);
    cycles -= 1;
    goto blk_0c0bd222;
}
blk_0c0bd222: {
    pc=0x0c0bd222u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd222u) != 0x318cu) goto yield;
    r1 += r8;
    cycles -= 1;
    goto blk_0c0bd224;
}
blk_0c0bd224: {
    pc=0x0c0bd224u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd224u) != 0x6010u) goto yield;
    r0 = (int32_t)(int8_t)READ_B(r1);
    cycles -= 1;
    goto blk_0c0bd226;
}
blk_0c0bd226: {
    pc=0x0c0bd226u;
    if (cycles < 5) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd226u) != 0xadb7u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd228u) != 0xcb0cu) goto yield;
    r0 |= 0x0c;
    cycles -= 5;
    pc=0x0c0bcd98u; goto done;
}
blk_0c0bd230: {
    pc=0x0c0bd230u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd230u) != 0x9014u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd25c);
    cycles -= 1;
    goto blk_0c0bd232;
}
blk_0c0bd232: {
    pc=0x0c0bd232u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd232u) != 0x0907u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r9);
    cycles -= 2;
    goto blk_0c0bd234;
}
blk_0c0bd234: {
    pc=0x0c0bd234u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd234u) != 0xd50fu) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd274)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bd274);
    cycles -= 1;
    goto blk_0c0bd236;
}
blk_0c0bd236: {
    pc=0x0c0bd236u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd236u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bd238;
}
blk_0c0bd238: {
    pc=0x0c0bd238u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd238u) != 0x335cu) goto yield;
    r3 += r5;
    cycles -= 1;
    goto blk_0c0bd23a;
}
blk_0c0bd23a: {
    pc=0x0c0bd23au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd23au) != 0x7354u) goto yield;
    r3 += 84;
    cycles -= 1;
    goto blk_0c0bd23c;
}
blk_0c0bd23c: {
    pc=0x0c0bd23cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd23cu) != 0x6132u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r1 = READ_L(r3);
    cycles -= 1;
    goto blk_0c0bd23e;
}
blk_0c0bd23e: {
    pc=0x0c0bd23eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd23eu) != 0x9717u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bd270);
    cycles -= 1;
    goto blk_0c0bd240;
}
blk_0c0bd240: {
    pc=0x0c0bd240u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd240u) != 0x3176u) goto yield;
    t = ((uint32_t)r1 > (uint32_t)r7);
    cycles -= 1;
    goto blk_0c0bd242;
}
blk_0c0bd242: {
    pc=0x0c0bd242u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd242u) != 0x8f07u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd244u) != 0x73acu) goto yield;
    const int taken = (!t) != 0;
    r3 += -84;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bd254; }
    goto blk_0c0bd246;
}
blk_0c0bd246: {
    pc=0x0c0bd246u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd246u) != 0x9014u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd272);
    cycles -= 1;
    goto blk_0c0bd248;
}
blk_0c0bd248: {
    pc=0x0c0bd248u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd248u) != 0xe400u) goto yield;
    r4 = 0;
    cycles -= 1;
    goto blk_0c0bd24a;
}
blk_0c0bd24a: {
    pc=0x0c0bd24au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd24au) != 0x0346u) goto yield;
    WRITE_L(r0 + r3, r4);
    cycles -= 1;
    goto blk_0c0bd24c;
}
blk_0c0bd24c: {
    pc=0x0c0bd24cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd24cu) != 0x701cu) goto yield;
    r0 += 28;
    cycles -= 1;
    goto blk_0c0bd24e;
}
blk_0c0bd24e: {
    pc=0x0c0bd24eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd24eu) != 0x0b3cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0bd250;
}
blk_0c0bd250: {
    pc=0x0c0bd250u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd250u) != 0x7b01u) goto yield;
    r11 += 1;
    cycles -= 1;
    goto blk_0c0bd252;
}
blk_0c0bd252: {
    pc=0x0c0bd252u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd252u) != 0x03b4u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r11);
    cycles -= 1;
    goto blk_0c0bd254;
}
blk_0c0bd254: {
    pc=0x0c0bd254u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd254u) != 0x9205u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bd262);
    cycles -= 1;
    goto blk_0c0bd256;
}
blk_0c0bd256: {
    pc=0x0c0bd256u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd256u) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c0bd258;
}
blk_0c0bd258: {
    pc=0x0c0bd258u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd258u) != 0xadbbu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd25au) != 0x6033u) goto yield;
    r0 = r3;
    cycles -= 3;
    pc=0x0c0bcdd2u; goto done;
}
blk_0c0bd402: {
    pc=0x0c0bd402u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd402u) != 0x70bcu) goto yield;
    r0 += -68;
    cycles -= 1;
    pc=0x0c0bd404u; goto done;
}
blk_0c0bd440: {
    pc=0x0c0bd440u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd440u) != 0xd870u) goto yield;
    if (!((uint32_t)(0x0c0bd604)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd604)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd604)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bd604);
    cycles -= 1;
    goto blk_0c0bd442;
}
blk_0c0bd442: {
    pc=0x0c0bd442u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd442u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd444u) != 0xe400u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0bd446u;
    r4 = 0;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd46a: {
    pc=0x0c0bd46au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd46au) != 0x2cc8u) goto yield;
    t = (r12 & r12) == 0;
    cycles -= 1;
    goto blk_0c0bd46c;
}
blk_0c0bd46c: {
    pc=0x0c0bd46cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd46cu) != 0x8918u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd4a0; }
    pc=0x0c0bd46eu; goto done;
}
blk_0c0bd4a0: {
    pc=0x0c0bd4a0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4a0u) != 0xd05bu) goto yield;
    if (!((uint32_t)(0x0c0bd610)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd610)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd610)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bd610);
    cycles -= 1;
    goto blk_0c0bd4a2;
}
blk_0c0bd4a2: {
    pc=0x0c0bd4a2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4a2u) != 0xe451u) goto yield;
    r4 = 81;
    cycles -= 1;
    pc=0x0c0bd4a4u; goto done;
}
blk_0c0bd4b0: {
    pc=0x0c0bd4b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4b0u) != 0xd958u) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0bd614);
    cycles -= 1;
    goto blk_0c0bd4b2;
}
blk_0c0bd4b2: {
    pc=0x0c0bd4b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4b2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bd4b4;
}
blk_0c0bd4b4: {
    pc=0x0c0bd4b4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4b4u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4b6u) != 0xe51eu) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0bd4b8u;
    r5 = 30;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd4c0: {
    pc=0x0c0bd4c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4c0u) != 0xda54u) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd614)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bd614);
    cycles -= 1;
    goto blk_0c0bd4c2;
}
blk_0c0bd4c2: {
    pc=0x0c0bd4c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4c2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bd4c4;
}
blk_0c0bd4c4: {
    pc=0x0c0bd4c4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4c4u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd4c6u) != 0xe502u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bd4c8u;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd584: {
    pc=0x0c0bd584u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd584u) != 0x1f21u) goto yield;
    WRITE_L(r15 + 0x4, r2);
    cycles -= 1;
    goto blk_0c0bd586;
}
blk_0c0bd586: {
    pc=0x0c0bd586u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd586u) != 0x1f32u) goto yield;
    WRITE_L(r15 + 0x8, r3);
    cycles -= 1;
    goto blk_0c0bd588;
}
blk_0c0bd588: {
    pc=0x0c0bd588u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd588u) != 0x6482u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r8);
    cycles -= 1;
    goto blk_0c0bd58a;
}
blk_0c0bd58a: {
    pc=0x0c0bd58au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd58au) != 0x558bu) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r8 + 0x2c);
    cycles -= 1;
    goto blk_0c0bd58c;
}
blk_0c0bd58c: {
    pc=0x0c0bd58cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd58cu) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd58eu) != 0x568cu) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1de160u)) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bd590u;
    r6 = READ_L(r8 + 0x30);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd660: {
    pc=0x0c0bd660u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd660u) != 0x93d7u) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c0bd812);
    cycles -= 1;
    goto blk_0c0bd662;
}
blk_0c0bd662: {
    pc=0x0c0bd662u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd662u) != 0x0c37u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bd664;
}
blk_0c0bd664: {
    pc=0x0c0bd664u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd664u) != 0xd26fu) goto yield;
    if (!((uint32_t)(0x0c0bd824)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd824)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd824)!=0x0c1de160u)) goto yield;
    r2 = READ_L_PC(0x0c0bd824);
    cycles -= 1;
    goto blk_0c0bd666;
}
blk_0c0bd666: {
    pc=0x0c0bd666u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd666u) != 0xd570u) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bd828);
    cycles -= 1;
    goto blk_0c0bd668;
}
blk_0c0bd668: {
    pc=0x0c0bd668u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd668u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bd66a;
}
blk_0c0bd66a: {
    pc=0x0c0bd66au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd66au) != 0x6422u) goto yield;
    if (!((uint32_t)(r2)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r2)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r2);
    cycles -= 1;
    goto blk_0c0bd66c;
}
blk_0c0bd66c: {
    pc=0x0c0bd66cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd66cu) != 0x335cu) goto yield;
    r3 += r5;
    cycles -= 1;
    goto blk_0c0bd66e;
}
blk_0c0bd66e: {
    pc=0x0c0bd66eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd66eu) != 0xd76fu) goto yield;
    if (!((uint32_t)(0x0c0bd82c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd82c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd82c)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bd82c);
    cycles -= 1;
    goto blk_0c0bd670;
}
blk_0c0bd670: {
    pc=0x0c0bd670u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd670u) != 0x523du) goto yield;
    if (!((uint32_t)(r3 + 0x34)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3 + 0x34)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3 + 0x34)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r3 + 0x34);
    cycles -= 1;
    goto blk_0c0bd672;
}
blk_0c0bd672: {
    pc=0x0c0bd672u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd672u) != 0x3748u) goto yield;
    r7 -= r4;
    cycles -= 1;
    goto blk_0c0bd674;
}
blk_0c0bd674: {
    pc=0x0c0bd674u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd674u) != 0x3273u) goto yield;
    t = ((int32_t)r2 >= (int32_t)r7);
    cycles -= 1;
    goto blk_0c0bd676;
}
blk_0c0bd676: {
    pc=0x0c0bd676u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd676u) != 0x8b03u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd680; }
    goto blk_0c0bd678;
}
blk_0c0bd678: {
    pc=0x0c0bd678u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd678u) != 0x9bccu) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bd814);
    cycles -= 1;
    goto blk_0c0bd67a;
}
blk_0c0bd67a: {
    pc=0x0c0bd67au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd67au) != 0x3b2cu) goto yield;
    r11 += r2;
    cycles -= 1;
    goto blk_0c0bd67c;
}
blk_0c0bd67c: {
    pc=0x0c0bd67cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd67cu) != 0x13bdu) goto yield;
    WRITE_L(r3 + 0x34, r11);
    cycles -= 1;
    goto blk_0c0bd67e;
}
blk_0c0bd67e: {
    pc=0x0c0bd67eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd67eu) != 0x62b3u) goto yield;
    r2 = r11;
    cycles -= 1;
    goto blk_0c0bd680;
}
blk_0c0bd680: {
    pc=0x0c0bd680u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd680u) != 0x5d3bu) goto yield;
    if (!((uint32_t)(r3 + 0x2c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3 + 0x2c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3 + 0x2c)!=0x0c1de160u)) goto yield;
    r13 = READ_L(r3 + 0x2c);
    cycles -= 1;
    goto blk_0c0bd682;
}
blk_0c0bd682: {
    pc=0x0c0bd682u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd682u) != 0x3d2cu) goto yield;
    r13 += r2;
    cycles -= 1;
    goto blk_0c0bd684;
}
blk_0c0bd684: {
    pc=0x0c0bd684u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd684u) != 0x13dbu) goto yield;
    WRITE_L(r3 + 0x2c, r13);
    cycles -= 1;
    goto blk_0c0bd686;
}
blk_0c0bd686: {
    pc=0x0c0bd686u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd686u) != 0x732cu) goto yield;
    r3 += 44;
    cycles -= 1;
    goto blk_0c0bd688;
}
blk_0c0bd688: {
    pc=0x0c0bd688u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd688u) != 0x6131u) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r3);
    cycles -= 1;
    goto blk_0c0bd68a;
}
blk_0c0bd68a: {
    pc=0x0c0bd68au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd68au) != 0x98c4u) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0bd816);
    cycles -= 1;
    goto blk_0c0bd68c;
}
blk_0c0bd68c: {
    pc=0x0c0bd68cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd68cu) != 0x3183u) goto yield;
    t = ((int32_t)r1 >= (int32_t)r8);
    cycles -= 1;
    goto blk_0c0bd68e;
}
blk_0c0bd68e: {
    pc=0x0c0bd68eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd68eu) != 0x8db0u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd690u) != 0x73d4u) goto yield;
    const int taken = (t) != 0;
    r3 += -44;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0bd5f2u; goto done; }
    goto blk_0c0bd692;
}
blk_0c0bd692: {
    pc=0x0c0bd692u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd692u) != 0xe900u) goto yield;
    r9 = 0;
    cycles -= 1;
    goto blk_0c0bd694;
}
blk_0c0bd694: {
    pc=0x0c0bd694u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd694u) != 0xaee3u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd696u) != 0x2392u) goto yield;
    WRITE_L(r3, r9);
    cycles -= 3;
    pc=0x0c0bd45eu; goto done;
}
blk_0c0bd73c: {
    pc=0x0c0bd73cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd73cu) != 0x8814u) goto yield;
    t = (r0 == 20);
    cycles -= 1;
    pc=0x0c0bd73eu; goto done;
}
blk_0c0bd7d0: {
    pc=0x0c0bd7d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7d0u) != 0x981fu) goto yield;
    r8 = (int32_t)(int16_t)READ_W_PC(0x0c0bd812);
    cycles -= 1;
    goto blk_0c0bd7d2;
}
blk_0c0bd7d2: {
    pc=0x0c0bd7d2u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7d2u) != 0x0c87u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r8 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bd7d4;
}
blk_0c0bd7d4: {
    pc=0x0c0bd7d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7d4u) != 0xd014u) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd828)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bd828);
    cycles -= 1;
    goto blk_0c0bd7d6;
}
blk_0c0bd7d6: {
    pc=0x0c0bd7d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7d6u) != 0x081au) goto yield;
    r8 = macl;
    cycles -= 1;
    goto blk_0c0bd7d8;
}
blk_0c0bd7d8: {
    pc=0x0c0bd7d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7d8u) != 0x380cu) goto yield;
    r8 += r0;
    cycles -= 1;
    goto blk_0c0bd7da;
}
blk_0c0bd7da: {
    pc=0x0c0bd7dau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7dau) != 0x9721u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bd820);
    cycles -= 1;
    goto blk_0c0bd7dc;
}
blk_0c0bd7dc: {
    pc=0x0c0bd7dcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7dcu) != 0x6083u) goto yield;
    r0 = r8;
    cycles -= 1;
    goto blk_0c0bd7de;
}
blk_0c0bd7de: {
    pc=0x0c0bd7deu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7deu) != 0x0a7cu) goto yield;
    r10 = (int32_t)(int8_t)READ_B(r0 + r7);
    cycles -= 1;
    goto blk_0c0bd7e0;
}
blk_0c0bd7e0: {
    pc=0x0c0bd7e0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7e0u) != 0x2aa8u) goto yield;
    t = (r10 & r10) == 0;
    cycles -= 1;
    goto blk_0c0bd7e2;
}
blk_0c0bd7e2: {
    pc=0x0c0bd7e2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7e2u) != 0x8bf3u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bd7ccu; goto done; }
    goto blk_0c0bd7e4;
}
blk_0c0bd7e4: {
    pc=0x0c0bd7e4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7e4u) != 0xe44cu) goto yield;
    r4 = 76;
    cycles -= 1;
    goto blk_0c0bd7e6;
}
blk_0c0bd7e6: {
    pc=0x0c0bd7e6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7e6u) != 0x9019u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd81c);
    cycles -= 1;
    goto blk_0c0bd7e8;
}
blk_0c0bd7e8: {
    pc=0x0c0bd7e8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7e8u) != 0x058cu) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0bd7ea;
}
blk_0c0bd7ea: {
    pc=0x0c0bd7eau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7eau) != 0xdb19u) goto yield;
    if (!((uint32_t)(0x0c0bd850)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd850)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd850)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bd850);
    cycles -= 1;
    goto blk_0c0bd7ec;
}
blk_0c0bd7ec: {
    pc=0x0c0bd7ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7ecu) != 0x7501u) goto yield;
    r5 += 1;
    cycles -= 1;
    goto blk_0c0bd7ee;
}
blk_0c0bd7ee: {
    pc=0x0c0bd7eeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7eeu) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd7f0u) != 0x0854u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0bd7f2u;
    WRITE_B(r0 + r8, (uint8_t)r5);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bd860: {
    pc=0x0c0bd860u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd860u) != 0x9251u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bd906);
    cycles -= 1;
    goto blk_0c0bd862;
}
blk_0c0bd862: {
    pc=0x0c0bd862u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd862u) != 0x0c27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bd864;
}
blk_0c0bd864: {
    pc=0x0c0bd864u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd864u) != 0xd32au) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c0bd910);
    cycles -= 1;
    goto blk_0c0bd866;
}
blk_0c0bd866: {
    pc=0x0c0bd866u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd866u) != 0x924fu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bd908);
    cycles -= 1;
    goto blk_0c0bd868;
}
blk_0c0bd868: {
    pc=0x0c0bd868u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd868u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bd86a;
}
blk_0c0bd86a: {
    pc=0x0c0bd86au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd86au) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    pc=0x0c0bd86cu; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0bd86c(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0bd86cu: goto blk_0c0bd86c;
    case 0x0c0bd86eu: goto blk_0c0bd86e;
    case 0x0c0bd870u: goto blk_0c0bd870;
    case 0x0c0bd872u: goto blk_0c0bd872;
    case 0x0c0bd874u: goto blk_0c0bd874;
    case 0x0c0bd876u: goto blk_0c0bd876;
    case 0x0c0bd878u: goto blk_0c0bd878;
    case 0x0c0bd880u: goto blk_0c0bd880;
    case 0x0c0bd882u: goto blk_0c0bd882;
    case 0x0c0bd884u: goto blk_0c0bd884;
    case 0x0c0bd886u: goto blk_0c0bd886;
    case 0x0c0bd888u: goto blk_0c0bd888;
    case 0x0c0bd88au: goto blk_0c0bd88a;
    case 0x0c0bd88cu: goto blk_0c0bd88c;
    case 0x0c0bd88eu: goto blk_0c0bd88e;
    case 0x0c0bd890u: goto blk_0c0bd890;
    case 0x0c0bd892u: goto blk_0c0bd892;
    case 0x0c0bd894u: goto blk_0c0bd894;
    case 0x0c0bd930u: goto blk_0c0bd930;
    case 0x0c0bd990u: goto blk_0c0bd990;
    case 0x0c0bd992u: goto blk_0c0bd992;
    case 0x0c0bdaf0u: goto blk_0c0bdaf0;
    case 0x0c0bdaf2u: goto blk_0c0bdaf2;
    case 0x0c0bdaf4u: goto blk_0c0bdaf4;
    case 0x0c0bdaf6u: goto blk_0c0bdaf6;
    case 0x0c0bdb40u: goto blk_0c0bdb40;
    case 0x0c0bdb42u: goto blk_0c0bdb42;
    case 0x0c0bdb44u: goto blk_0c0bdb44;
    case 0x0c0bdb46u: goto blk_0c0bdb46;
    case 0x0c0bdb48u: goto blk_0c0bdb48;
    case 0x0c0bdb4au: goto blk_0c0bdb4a;
    case 0x0c0bdb4cu: goto blk_0c0bdb4c;
    case 0x0c0bdb4eu: goto blk_0c0bdb4e;
    case 0x0c0bdb50u: goto blk_0c0bdb50;
    case 0x0c0bdb52u: goto blk_0c0bdb52;
    case 0x0c0bdb54u: goto blk_0c0bdb54;
    case 0x0c0bdb56u: goto blk_0c0bdb56;
    case 0x0c0bdb58u: goto blk_0c0bdb58;
    case 0x0c0bdb5au: goto blk_0c0bdb5a;
    case 0x0c0bdb5cu: goto blk_0c0bdb5c;
    case 0x0c0bdb5eu: goto blk_0c0bdb5e;
    case 0x0c0bdb60u: goto blk_0c0bdb60;
    case 0x0c0bdb62u: goto blk_0c0bdb62;
    case 0x0c0bdbc8u: goto blk_0c0bdbc8;
    case 0x0c0bdbcau: goto blk_0c0bdbca;
    case 0x0c0bdc7au: goto blk_0c0bdc7a;
    case 0x0c0bdca8u: goto blk_0c0bdca8;
    case 0x0c0bdcaau: goto blk_0c0bdcaa;
    case 0x0c0bdcacu: goto blk_0c0bdcac;
    case 0x0c0bdcaeu: goto blk_0c0bdcae;
    case 0x0c0bdcb0u: goto blk_0c0bdcb0;
    case 0x0c0bdcb2u: goto blk_0c0bdcb2;
    case 0x0c0bdcb4u: goto blk_0c0bdcb4;
    case 0x0c0bdcb6u: goto blk_0c0bdcb6;
    case 0x0c0bdcb8u: goto blk_0c0bdcb8;
    case 0x0c0bdcbcu: goto blk_0c0bdcbc;
    case 0x0c0bdcbeu: goto blk_0c0bdcbe;
    case 0x0c0bdcc0u: goto blk_0c0bdcc0;
    case 0x0c0bdcc2u: goto blk_0c0bdcc2;
    case 0x0c0bdcc4u: goto blk_0c0bdcc4;
    case 0x0c0bdcc6u: goto blk_0c0bdcc6;
    case 0x0c0bde94u: goto blk_0c0bde94;
    case 0x0c0bde96u: goto blk_0c0bde96;
    case 0x0c0bde98u: goto blk_0c0bde98;
    case 0x0c0be042u: goto blk_0c0be042;
    case 0x0c0be172u: goto blk_0c0be172;
    case 0x0c0be174u: goto blk_0c0be174;
    case 0x0c0be176u: goto blk_0c0be176;
    case 0x0c0be178u: goto blk_0c0be178;
    case 0x0c0be17cu: goto blk_0c0be17c;
    case 0x0c0be17eu: goto blk_0c0be17e;
    case 0x0c0be180u: goto blk_0c0be180;
    case 0x0c0be1b0u: goto blk_0c0be1b0;
    case 0x0c0be1b2u: goto blk_0c0be1b2;
    case 0x0c0be1b4u: goto blk_0c0be1b4;
    case 0x0c0be1b6u: goto blk_0c0be1b6;
    case 0x0c0be1b8u: goto blk_0c0be1b8;
    case 0x0c0be1bau: goto blk_0c0be1ba;
    case 0x0c0be1bcu: goto blk_0c0be1bc;
    case 0x0c0be1beu: goto blk_0c0be1be;
    case 0x0c0be1c0u: goto blk_0c0be1c0;
    case 0x0c0be1c2u: goto blk_0c0be1c2;
    case 0x0c0be1c4u: goto blk_0c0be1c4;
    case 0x0c0be1c6u: goto blk_0c0be1c6;
    case 0x0c0be1c8u: goto blk_0c0be1c8;
    case 0x0c0be1cau: goto blk_0c0be1ca;
    case 0x0c0be1ccu: goto blk_0c0be1cc;
    case 0x0c0be1ceu: goto blk_0c0be1ce;
    case 0x0c0be1d0u: goto blk_0c0be1d0;
    case 0x0c0be1d2u: goto blk_0c0be1d2;
    case 0x0c0be1d4u: goto blk_0c0be1d4;
    case 0x0c0be1d6u: goto blk_0c0be1d6;
    case 0x0c0be1d8u: goto blk_0c0be1d8;
    case 0x0c0be27cu: goto blk_0c0be27c;
    case 0x0c0be27eu: goto blk_0c0be27e;
    case 0x0c0be290u: goto blk_0c0be290;
    case 0x0c0be292u: goto blk_0c0be292;
    case 0x0c0be294u: goto blk_0c0be294;
    case 0x0c0be340u: goto blk_0c0be340;
    case 0x0c0be796u: goto blk_0c0be796;
    case 0x0c0be8fcu: goto blk_0c0be8fc;
    case 0x0c0bea8cu: goto blk_0c0bea8c;
    case 0x0c0bea8eu: goto blk_0c0bea8e;
    case 0x0c0bea90u: goto blk_0c0bea90;
    case 0x0c0bea92u: goto blk_0c0bea92;
    case 0x0c0bea94u: goto blk_0c0bea94;
    case 0x0c0bea98u: goto blk_0c0bea98;
    case 0x0c0bea9au: goto blk_0c0bea9a;
    case 0x0c0beae0u: goto blk_0c0beae0;
    case 0x0c0beae2u: goto blk_0c0beae2;
    case 0x0c0beae4u: goto blk_0c0beae4;
    case 0x0c0beb10u: goto blk_0c0beb10;
    case 0x0c0beb30u: goto blk_0c0beb30;
    case 0x0c0beb32u: goto blk_0c0beb32;
    case 0x0c0beb34u: goto blk_0c0beb34;
    case 0x0c0beb36u: goto blk_0c0beb36;
    case 0x0c0beb38u: goto blk_0c0beb38;
    case 0x0c0beb3au: goto blk_0c0beb3a;
    case 0x0c0beb9cu: goto blk_0c0beb9c;
    case 0x0c0beba0u: goto blk_0c0beba0;
    case 0x0c0beba2u: goto blk_0c0beba2;
    case 0x0c0beba4u: goto blk_0c0beba4;
    case 0x0c0bec00u: goto blk_0c0bec00;
    case 0x0c0bec02u: goto blk_0c0bec02;
    case 0x0c0bec04u: goto blk_0c0bec04;
    case 0x0c0bec06u: goto blk_0c0bec06;
    case 0x0c0bec08u: goto blk_0c0bec08;
    case 0x0c0bec0au: goto blk_0c0bec0a;
    default: goto done;
    }
blk_0c0bd86c: {
    pc=0x0c0bd86cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd86cu) != 0xec01u) goto yield;
    r12 = 1;
    cycles -= 1;
    goto blk_0c0bd86e;
}
blk_0c0bd86e: {
    pc=0x0c0bd86eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd86eu) != 0x02c4u) goto yield;
    WRITE_B(r0 + r2, (uint8_t)r12);
    cycles -= 1;
    goto blk_0c0bd870;
}
blk_0c0bd870: {
    pc=0x0c0bd870u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd870u) != 0x72fcu) goto yield;
    r2 += -4;
    cycles -= 1;
    goto blk_0c0bd872;
}
blk_0c0bd872: {
    pc=0x0c0bd872u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd872u) != 0x0a2cu) goto yield;
    r10 = (int32_t)(int8_t)READ_B(r0 + r2);
    cycles -= 1;
    goto blk_0c0bd874;
}
blk_0c0bd874: {
    pc=0x0c0bd874u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd874u) != 0x7a01u) goto yield;
    r10 += 1;
    cycles -= 1;
    goto blk_0c0bd876;
}
blk_0c0bd876: {
    pc=0x0c0bd876u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd876u) != 0x02a4u) goto yield;
    WRITE_B(r0 + r2, (uint8_t)r10);
    cycles -= 1;
    goto blk_0c0bd878;
}
blk_0c0bd878: {
    pc=0x0c0bd878u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd878u) != 0xae03u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd87au) != 0x7e2cu) goto yield;
    r14 += 44;
    cycles -= 3;
    pc=0x0c0bd482u; goto done;
}
blk_0c0bd880: {
    pc=0x0c0bd880u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd880u) != 0x9041u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bd906);
    cycles -= 1;
    goto blk_0c0bd882;
}
blk_0c0bd882: {
    pc=0x0c0bd882u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd882u) != 0x0c07u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r0 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bd884;
}
blk_0c0bd884: {
    pc=0x0c0bd884u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd884u) != 0xd722u) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bd910)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bd910);
    cycles -= 1;
    goto blk_0c0bd886;
}
blk_0c0bd886: {
    pc=0x0c0bd886u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd886u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bd888;
}
blk_0c0bd888: {
    pc=0x0c0bd888u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd888u) != 0x913eu) goto yield;
    r1 = (int32_t)(int16_t)READ_W_PC(0x0c0bd908);
    cycles -= 1;
    goto blk_0c0bd88a;
}
blk_0c0bd88a: {
    pc=0x0c0bd88au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd88au) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bd88c;
}
blk_0c0bd88c: {
    pc=0x0c0bd88cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd88cu) != 0x021cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r1);
    cycles -= 1;
    goto blk_0c0bd88e;
}
blk_0c0bd88e: {
    pc=0x0c0bd88eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd88eu) != 0x2228u) goto yield;
    t = (r2 & r2) == 0;
    cycles -= 1;
    goto blk_0c0bd890;
}
blk_0c0bd890: {
    pc=0x0c0bd890u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd890u) != 0x8bf2u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bd878; }
    goto blk_0c0bd892;
}
blk_0c0bd892: {
    pc=0x0c0bd892u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd892u) != 0x71fcu) goto yield;
    r1 += -4;
    cycles -= 1;
    goto blk_0c0bd894;
}
blk_0c0bd894: {
    pc=0x0c0bd894u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd894u) != 0x0124u) goto yield;
    WRITE_B(r0 + r1, (uint8_t)r2);
    cycles -= 1;
    pc=0x0c0bd896u; goto done;
}
blk_0c0bd930: {
    pc=0x0c0bd930u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd930u) != 0x92adu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bda8e);
    cycles -= 1;
    pc=0x0c0bd932u; goto done;
}
blk_0c0bd990: {
    pc=0x0c0bd990u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd990u) != 0xda47u) goto yield;
    if (!((uint32_t)(0x0c0bdab0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bdab0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bdab0)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bdab0);
    cycles -= 1;
    goto blk_0c0bd992;
}
blk_0c0bd992: {
    pc=0x0c0bd992u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bd992u) != 0x9580u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bda96);
    cycles -= 1;
    pc=0x0c0bd994u; goto done;
}
blk_0c0bdaf0: {
    pc=0x0c0bdaf0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdaf0u) != 0xda55u) goto yield;
    if (!((uint32_t)(0x0c0bdc48)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bdc48)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bdc48)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bdc48);
    cycles -= 1;
    goto blk_0c0bdaf2;
}
blk_0c0bdaf2: {
    pc=0x0c0bdaf2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdaf2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bdaf4;
}
blk_0c0bdaf4: {
    pc=0x0c0bdaf4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdaf4u) != 0x96a1u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bdc3a);
    cycles -= 1;
    goto blk_0c0bdaf6;
}
blk_0c0bdaf6: {
    pc=0x0c0bdaf6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdaf6u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdaf8u) != 0xe504u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bdafau;
    r5 = 4;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bdb40: {
    pc=0x0c0bdb40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb40u) != 0x927cu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bdc3c);
    cycles -= 1;
    goto blk_0c0bdb42;
}
blk_0c0bdb42: {
    pc=0x0c0bdb42u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb42u) != 0x0b27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0bdb44;
}
blk_0c0bdb44: {
    pc=0x0c0bdb44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb44u) != 0xd741u) goto yield;
    if (!((uint32_t)(0x0c0bdc4c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bdc4c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bdc4c)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bdc4c);
    cycles -= 1;
    goto blk_0c0bdb46;
}
blk_0c0bdb46: {
    pc=0x0c0bdb46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb46u) != 0x0a1au) goto yield;
    r10 = macl;
    cycles -= 1;
    goto blk_0c0bdb48;
}
blk_0c0bdb48: {
    pc=0x0c0bdb48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb48u) != 0x3a7cu) goto yield;
    r10 += r7;
    cycles -= 1;
    goto blk_0c0bdb4a;
}
blk_0c0bdb4a: {
    pc=0x0c0bdb4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb4au) != 0x50a4u) goto yield;
    if (!((uint32_t)(r10 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r10 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r10 + 0x10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r10 + 0x10);
    cycles -= 1;
    goto blk_0c0bdb4c;
}
blk_0c0bdb4c: {
    pc=0x0c0bdb4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb4cu) != 0x8813u) goto yield;
    t = (r0 == 19);
    cycles -= 1;
    goto blk_0c0bdb4e;
}
blk_0c0bdb4e: {
    pc=0x0c0bdb4eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb4eu) != 0x8909u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bdb64u; goto done; }
    goto blk_0c0bdb50;
}
blk_0c0bdb50: {
    pc=0x0c0bdb50u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb50u) != 0x0c27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bdb52;
}
blk_0c0bdb52: {
    pc=0x0c0bdb52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb52u) != 0xd13fu) goto yield;
    if (!((uint32_t)(0x0c0bdc50)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bdc50)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bdc50)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0bdc50);
    cycles -= 1;
    goto blk_0c0bdb54;
}
blk_0c0bdb54: {
    pc=0x0c0bdb54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb54u) != 0xe500u) goto yield;
    r5 = 0;
    cycles -= 1;
    goto blk_0c0bdb56;
}
blk_0c0bdb56: {
    pc=0x0c0bdb56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb56u) != 0x0c1au) goto yield;
    r12 = macl;
    cycles -= 1;
    goto blk_0c0bdb58;
}
blk_0c0bdb58: {
    pc=0x0c0bdb58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb58u) != 0x3c7cu) goto yield;
    r12 += r7;
    cycles -= 1;
    goto blk_0c0bdb5a;
}
blk_0c0bdb5a: {
    pc=0x0c0bdb5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb5au) != 0x63c2u) goto yield;
    if (!((uint32_t)(r12)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r12)!=0x0c1de160u)) goto yield;
    r3 = READ_L(r12);
    cycles -= 1;
    goto blk_0c0bdb5c;
}
blk_0c0bdb5c: {
    pc=0x0c0bdb5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb5cu) != 0x906fu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bdc3e);
    cycles -= 1;
    goto blk_0c0bdb5e;
}
blk_0c0bdb5e: {
    pc=0x0c0bdb5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb5eu) != 0x2319u) goto yield;
    r3 &= r1;
    cycles -= 1;
    goto blk_0c0bdb60;
}
blk_0c0bdb60: {
    pc=0x0c0bdb60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb60u) != 0x2c32u) goto yield;
    WRITE_L(r12, r3);
    cycles -= 1;
    goto blk_0c0bdb62;
}
blk_0c0bdb62: {
    pc=0x0c0bdb62u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdb62u) != 0x0c54u) goto yield;
    WRITE_B(r0 + r12, (uint8_t)r5);
    cycles -= 1;
    pc=0x0c0bdb64u; goto done;
}
blk_0c0bdbc8: {
    pc=0x0c0bdbc8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdbc8u) != 0x305cu) goto yield;
    r0 += r5;
    cycles -= 1;
    goto blk_0c0bdbca;
}
blk_0c0bdbca: {
    pc=0x0c0bdbcau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdbcau) != 0x4c0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdbccu) != 0x1d04u) goto yield;
    const uint32_t target = r12;
    pr = 0x0c0bdbceu;
    WRITE_L(r13 + 0x10, r0);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bdc7a: {
    pc=0x0c0bdc7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdc7au) != 0x6b03u) goto yield;
    r11 = r0;
    cycles -= 1;
    pc=0x0c0bdc7cu; goto done;
}
blk_0c0bdca8: {
    pc=0x0c0bdca8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdca8u) != 0xd744u) goto yield;
    if (!((uint32_t)(0x0c0bddbc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bddbc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bddbc)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bddbc);
    cycles -= 1;
    goto blk_0c0bdcaa;
}
blk_0c0bdcaa: {
    pc=0x0c0bdcaau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcaau) != 0x927cu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bdda6);
    cycles -= 1;
    goto blk_0c0bdcac;
}
blk_0c0bdcac: {
    pc=0x0c0bdcacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcacu) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bdcae;
}
blk_0c0bdcae: {
    pc=0x0c0bdcaeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcaeu) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bdcb0;
}
blk_0c0bdcb0: {
    pc=0x0c0bdcb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcb0u) != 0x052du) goto yield;
    r5 = (int32_t)(int16_t)READ_W(r0 + r2);
    cycles -= 1;
    goto blk_0c0bdcb2;
}
blk_0c0bdcb2: {
    pc=0x0c0bdcb2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcb2u) != 0x5204u) goto yield;
    if (!((uint32_t)(r0 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + 0x10)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r0 + 0x10);
    cycles -= 1;
    goto blk_0c0bdcb4;
}
blk_0c0bdcb4: {
    pc=0x0c0bdcb4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcb4u) != 0x325cu) goto yield;
    r2 += r5;
    cycles -= 1;
    goto blk_0c0bdcb6;
}
blk_0c0bdcb6: {
    pc=0x0c0bdcb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcb6u) != 0x2228u) goto yield;
    t = (r2 & r2) == 0;
    cycles -= 1;
    goto blk_0c0bdcb8;
}
blk_0c0bdcb8: {
    pc=0x0c0bdcb8u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcb8u) != 0x8f05u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcbau) != 0x1024u) goto yield;
    const int taken = (!t) != 0;
    WRITE_L(r0 + 0x10, r2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bdcc6; }
    goto blk_0c0bdcbc;
}
blk_0c0bdcbc: {
    pc=0x0c0bdcbcu;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcbcu) != 0x0b37u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0bdcbe;
}
blk_0c0bdcbe: {
    pc=0x0c0bdcbeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcbeu) != 0x9373u) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c0bdda8);
    cycles -= 1;
    goto blk_0c0bdcc0;
}
blk_0c0bdcc0: {
    pc=0x0c0bdcc0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcc0u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bdcc2;
}
blk_0c0bdcc2: {
    pc=0x0c0bdcc2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcc2u) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bdcc4;
}
blk_0c0bdcc4: {
    pc=0x0c0bdcc4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcc4u) != 0x0324u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r2);
    cycles -= 1;
    goto blk_0c0bdcc6;
}
blk_0c0bdcc6: {
    pc=0x0c0bdcc6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcc6u) != 0xad50u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bdcc8u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    pc=0x0c0bd76au; goto done;
}
blk_0c0bde94: {
    pc=0x0c0bde94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bde94u) != 0x2852u) goto yield;
    WRITE_L(r8, r5);
    cycles -= 1;
    goto blk_0c0bde96;
}
blk_0c0bde96: {
    pc=0x0c0bde96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bde96u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bde98;
}
blk_0c0bde98: {
    pc=0x0c0bde98u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bde98u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bde9au) != 0x1874u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bde9cu;
    WRITE_L(r8 + 0x10, r7);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0be042: {
    pc=0x0c0be042u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be042u) != 0x73bcu) goto yield;
    r3 += -68;
    cycles -= 1;
    pc=0x0c0be044u; goto done;
}
blk_0c0be172: {
    pc=0x0c0be172u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be172u) != 0x338cu) goto yield;
    r3 += r8;
    cycles -= 1;
    goto blk_0c0be174;
}
blk_0c0be174: {
    pc=0x0c0be174u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be174u) != 0x5033u) goto yield;
    if (!((uint32_t)(r3 + 0xc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3 + 0xc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3 + 0xc)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r3 + 0xc);
    cycles -= 1;
    goto blk_0c0be176;
}
blk_0c0be176: {
    pc=0x0c0be176u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be176u) != 0x8810u) goto yield;
    t = (r0 == 16);
    cycles -= 1;
    goto blk_0c0be178;
}
blk_0c0be178: {
    pc=0x0c0be178u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0be178u) != 0x8d1au) goto yield;
    if (mmpork_hot_ext_op(0x0c0be17au) != 0x8811u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 17);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0be1b0; }
    goto blk_0c0be17c;
}
blk_0c0be17c: {
    pc=0x0c0be17cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0be17cu) != 0x8badu) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0be0dau; goto done; }
    goto blk_0c0be17e;
}
blk_0c0be17e: {
    pc=0x0c0be17eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be17eu) != 0xea7fu) goto yield;
    r10 = 127;
    cycles -= 1;
    goto blk_0c0be180;
}
blk_0c0be180: {
    pc=0x0c0be180u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be180u) != 0x9630u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0be1e4);
    cycles -= 1;
    pc=0x0c0be182u; goto done;
}
blk_0c0be1b0: {
    pc=0x0c0be1b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1b0u) != 0x9618u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0be1e4);
    cycles -= 1;
    goto blk_0c0be1b2;
}
blk_0c0be1b2: {
    pc=0x0c0be1b2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1b2u) != 0x363cu) goto yield;
    r6 += r3;
    cycles -= 1;
    goto blk_0c0be1b4;
}
blk_0c0be1b4: {
    pc=0x0c0be1b4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1b4u) != 0x6261u) goto yield;
    r2 = (int32_t)(int16_t)READ_W(r6);
    cycles -= 1;
    goto blk_0c0be1b6;
}
blk_0c0be1b6: {
    pc=0x0c0be1b6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1b6u) != 0x9d1cu) goto yield;
    r13 = (int32_t)(int16_t)READ_W_PC(0x0c0be1f2);
    cycles -= 1;
    goto blk_0c0be1b8;
}
blk_0c0be1b8: {
    pc=0x0c0be1b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1b8u) != 0x32d7u) goto yield;
    t = ((int32_t)r2 > (int32_t)r13);
    cycles -= 1;
    goto blk_0c0be1ba;
}
blk_0c0be1ba: {
    pc=0x0c0be1bau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1bau) != 0x8902u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0be1c2; }
    goto blk_0c0be1bc;
}
blk_0c0be1bc: {
    pc=0x0c0be1bcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1bcu) != 0x9413u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0be1e6);
    cycles -= 1;
    goto blk_0c0be1be;
}
blk_0c0be1be: {
    pc=0x0c0be1beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1beu) != 0x2641u) goto yield;
    WRITE_W(r6, (uint16_t)r4);
    cycles -= 1;
    goto blk_0c0be1c0;
}
blk_0c0be1c0: {
    pc=0x0c0be1c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1c0u) != 0x6243u) goto yield;
    r2 = r4;
    cycles -= 1;
    goto blk_0c0be1c2;
}
blk_0c0be1c2: {
    pc=0x0c0be1c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1c2u) != 0x9517u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0be1f4);
    cycles -= 1;
    goto blk_0c0be1c4;
}
blk_0c0be1c4: {
    pc=0x0c0be1c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1c4u) != 0x6b2fu) goto yield;
    r11 = (int32_t)(int16_t)r2;
    cycles -= 1;
    goto blk_0c0be1c6;
}
blk_0c0be1c6: {
    pc=0x0c0be1c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1c6u) != 0x675fu) goto yield;
    r7 = (int32_t)(int16_t)r5;
    cycles -= 1;
    goto blk_0c0be1c8;
}
blk_0c0be1c8: {
    pc=0x0c0be1c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1c8u) != 0x3b77u) goto yield;
    t = ((int32_t)r11 > (int32_t)r7);
    cycles -= 1;
    goto blk_0c0be1ca;
}
blk_0c0be1ca: {
    pc=0x0c0be1cau;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1cau) != 0x8b01u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0be1d0; }
    goto blk_0c0be1cc;
}
blk_0c0be1cc: {
    pc=0x0c0be1ccu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1ccu) != 0x2671u) goto yield;
    WRITE_W(r6, (uint16_t)r7);
    cycles -= 1;
    goto blk_0c0be1ce;
}
blk_0c0be1ce: {
    pc=0x0c0be1ceu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1ceu) != 0x6253u) goto yield;
    r2 = r5;
    cycles -= 1;
    goto blk_0c0be1d0;
}
blk_0c0be1d0: {
    pc=0x0c0be1d0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1d0u) != 0x9111u) goto yield;
    r1 = (int32_t)(int16_t)READ_W_PC(0x0c0be1f6);
    cycles -= 1;
    goto blk_0c0be1d2;
}
blk_0c0be1d2: {
    pc=0x0c0be1d2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1d2u) != 0x662fu) goto yield;
    r6 = (int32_t)(int16_t)r2;
    cycles -= 1;
    goto blk_0c0be1d4;
}
blk_0c0be1d4: {
    pc=0x0c0be1d4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1d4u) != 0x361cu) goto yield;
    r6 += r1;
    cycles -= 1;
    goto blk_0c0be1d6;
}
blk_0c0be1d6: {
    pc=0x0c0be1d6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1d6u) != 0x4621u) goto yield;
    t = r6 & 1; r6 = (uint32_t)((int32_t)r6 >> 1);
    cycles -= 1;
    goto blk_0c0be1d8;
}
blk_0c0be1d8: {
    pc=0x0c0be1d8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be1d8u) != 0x4621u) goto yield;
    t = r6 & 1; r6 = (uint32_t)((int32_t)r6 >> 1);
    cycles -= 1;
    pc=0x0c0be1dau; goto done;
}
blk_0c0be27c: {
    pc=0x0c0be27cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be27cu) != 0x7a01u) goto yield;
    r10 += 1;
    cycles -= 1;
    goto blk_0c0be27e;
}
blk_0c0be27e: {
    pc=0x0c0be27eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be27eu) != 0x27a0u) goto yield;
    WRITE_B(r7, (uint8_t)r10);
    cycles -= 1;
    pc=0x0c0be280u; goto done;
}
blk_0c0be290: {
    pc=0x0c0be290u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be290u) != 0xda33u) goto yield;
    if (!((uint32_t)(0x0c0be360)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0be360)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0be360)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0be360);
    cycles -= 1;
    goto blk_0c0be292;
}
blk_0c0be292: {
    pc=0x0c0be292u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be292u) != 0xdb34u) goto yield;
    if (!((uint32_t)(0x0c0be364)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0be364)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0be364)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0be364);
    cycles -= 1;
    goto blk_0c0be294;
}
blk_0c0be294: {
    pc=0x0c0be294u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0be294u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0be296u) != 0x64c3u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0be298u;
    r4 = r12;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0be340: {
    pc=0x0c0be340u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be340u) != 0x1204u) goto yield;
    WRITE_L(r2 + 0x10, r0);
    cycles -= 1;
    pc=0x0c0be342u; goto done;
}
blk_0c0be796: {
    pc=0x0c0be796u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0be796u) != 0x0c37u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    pc=0x0c0be798u; goto done;
}
blk_0c0be8fc: {
    pc=0x0c0be8fcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0be8fcu) != 0x78bcu) goto yield;
    r8 += -68;
    cycles -= 1;
    pc=0x0c0be8feu; goto done;
}
blk_0c0bea8c: {
    pc=0x0c0bea8cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea8cu) != 0x5054u) goto yield;
    if (!((uint32_t)(r5 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r5 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r5 + 0x10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r5 + 0x10);
    cycles -= 1;
    goto blk_0c0bea8e;
}
blk_0c0bea8e: {
    pc=0x0c0bea8eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea8eu) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0bea90;
}
blk_0c0bea90: {
    pc=0x0c0bea90u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea90u) != 0x8d4eu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea92u) != 0x8818u) goto yield;
    const int taken = (t) != 0;
    t = (r0 == 24);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0beb30; }
    goto blk_0c0bea94;
}
blk_0c0bea92: {
    pc=0x0c0bea92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea92u) != 0x8818u) goto yield;
    t = (r0 == 24);
    cycles -= 1;
    goto blk_0c0bea94;
}
blk_0c0bea94: {
    pc=0x0c0bea94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea94u) != 0x8d24u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea96u) != 0x64c3u) goto yield;
    const int taken = (t) != 0;
    r4 = r12;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0beae0; }
    goto blk_0c0bea98;
}
blk_0c0bea98: {
    pc=0x0c0bea98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea98u) != 0xda49u) goto yield;
    if (!((uint32_t)(0x0c0bebc0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bebc0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bebc0)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bebc0);
    cycles -= 1;
    goto blk_0c0bea9a;
}
blk_0c0bea9a: {
    pc=0x0c0bea9au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea9au) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bea9cu) != 0xe503u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bea9eu;
    r5 = 3;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0beae0: {
    pc=0x0c0beae0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beae0u) != 0x976cu) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bebbc);
    cycles -= 1;
    goto blk_0c0beae2;
}
blk_0c0beae2: {
    pc=0x0c0beae2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beae2u) != 0x375cu) goto yield;
    r7 += r5;
    cycles -= 1;
    goto blk_0c0beae4;
}
blk_0c0beae4: {
    pc=0x0c0beae4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beae4u) != 0x6270u) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r7);
    cycles -= 1;
    pc=0x0c0beae6u; goto done;
}
blk_0c0beb10: {
    pc=0x0c0beb10u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb10u) != 0xafc7u) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb12u) != 0x0515u) goto yield;
    WRITE_W(r0 + r5, (uint16_t)r1);
    cycles -= 3;
    pc=0x0c0beaa2u; goto done;
}
blk_0c0beb30: {
    pc=0x0c0beb30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb30u) != 0x9043u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bebba);
    cycles -= 1;
    goto blk_0c0beb32;
}
blk_0c0beb32: {
    pc=0x0c0beb32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb32u) != 0x0d3cu) goto yield;
    r13 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0beb34;
}
blk_0c0beb34: {
    pc=0x0c0beb34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb34u) != 0x4d11u) goto yield;
    t = ((int32_t)r13 >= 0);
    cycles -= 1;
    goto blk_0c0beb36;
}
blk_0c0beb36: {
    pc=0x0c0beb36u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb36u) != 0x89f7u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0beb28u; goto done; }
    goto blk_0c0beb38;
}
blk_0c0beb38: {
    pc=0x0c0beb38u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb38u) != 0x70d9u) goto yield;
    r0 += -39;
    cycles -= 1;
    goto blk_0c0beb3a;
}
blk_0c0beb3a: {
    pc=0x0c0beb3au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb3au) != 0xafe9u) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb3cu) != 0xe101u) goto yield;
    r1 = 1;
    cycles -= 3;
    goto blk_0c0beb10;
}
blk_0c0beb9c: {
    pc=0x0c0beb9cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb9cu) != 0xa138u) goto yield;
    if (mmpork_hot_ext_op(0x0c0beb9eu) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 3;
    pc=0x0c0bee10u; goto done;
}
blk_0c0beba0: {
    pc=0x0c0beba0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beba0u) != 0x5294u) goto yield;
    if (!((uint32_t)(r9 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r9 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r9 + 0x10)!=0x0c1de160u)) goto yield;
    r2 = READ_L(r9 + 0x10);
    cycles -= 1;
    goto blk_0c0beba2;
}
blk_0c0beba2: {
    pc=0x0c0beba2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beba2u) != 0xe613u) goto yield;
    r6 = 19;
    cycles -= 1;
    goto blk_0c0beba4;
}
blk_0c0beba4: {
    pc=0x0c0beba4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beba4u) != 0x3266u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r6);
    cycles -= 1;
    pc=0x0c0beba6u; goto done;
}
blk_0c0bec00: {
    pc=0x0c0bec00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec00u) != 0x92b7u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bed72);
    cycles -= 1;
    goto blk_0c0bec02;
}
blk_0c0bec02: {
    pc=0x0c0bec02u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec02u) != 0x0c27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bec04;
}
blk_0c0bec04: {
    pc=0x0c0bec04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec04u) != 0xd75fu) goto yield;
    if (!((uint32_t)(0x0c0bed84)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bed84)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bed84)!=0x0c1de160u)) goto yield;
    r7 = READ_L_PC(0x0c0bed84);
    cycles -= 1;
    goto blk_0c0bec06;
}
blk_0c0bec06: {
    pc=0x0c0bec06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec06u) != 0x031au) goto yield;
    r3 = macl;
    cycles -= 1;
    goto blk_0c0bec08;
}
blk_0c0bec08: {
    pc=0x0c0bec08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec08u) != 0x96b4u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bed74);
    cycles -= 1;
    goto blk_0c0bec0a;
}
blk_0c0bec0a: {
    pc=0x0c0bec0au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec0au) != 0x337cu) goto yield;
    r3 += r7;
    cycles -= 1;
    pc=0x0c0bec0cu; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0bec0c(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0bec0cu: goto blk_0c0bec0c;
    case 0x0c0bec0eu: goto blk_0c0bec0e;
    case 0x0c0bec10u: goto blk_0c0bec10;
    case 0x0c0bec12u: goto blk_0c0bec12;
    case 0x0c0bec14u: goto blk_0c0bec14;
    case 0x0c0bec18u: goto blk_0c0bec18;
    case 0x0c0bec1au: goto blk_0c0bec1a;
    case 0x0c0bec1cu: goto blk_0c0bec1c;
    case 0x0c0bec1eu: goto blk_0c0bec1e;
    case 0x0c0bec20u: goto blk_0c0bec20;
    case 0x0c0bec22u: goto blk_0c0bec22;
    case 0x0c0bec24u: goto blk_0c0bec24;
    case 0x0c0bec26u: goto blk_0c0bec26;
    case 0x0c0bec30u: goto blk_0c0bec30;
    case 0x0c0bec32u: goto blk_0c0bec32;
    case 0x0c0bec34u: goto blk_0c0bec34;
    case 0x0c0bec36u: goto blk_0c0bec36;
    case 0x0c0bec38u: goto blk_0c0bec38;
    case 0x0c0bec3au: goto blk_0c0bec3a;
    case 0x0c0bec3cu: goto blk_0c0bec3c;
    case 0x0c0bec3eu: goto blk_0c0bec3e;
    case 0x0c0bec40u: goto blk_0c0bec40;
    case 0x0c0bec42u: goto blk_0c0bec42;
    case 0x0c0bec44u: goto blk_0c0bec44;
    case 0x0c0bec46u: goto blk_0c0bec46;
    case 0x0c0bec48u: goto blk_0c0bec48;
    case 0x0c0bec4au: goto blk_0c0bec4a;
    case 0x0c0bec4cu: goto blk_0c0bec4c;
    case 0x0c0bec4eu: goto blk_0c0bec4e;
    case 0x0c0bec50u: goto blk_0c0bec50;
    case 0x0c0bec52u: goto blk_0c0bec52;
    case 0x0c0bec54u: goto blk_0c0bec54;
    case 0x0c0bec56u: goto blk_0c0bec56;
    case 0x0c0bec58u: goto blk_0c0bec58;
    case 0x0c0bec5au: goto blk_0c0bec5a;
    case 0x0c0bec5cu: goto blk_0c0bec5c;
    case 0x0c0bec5eu: goto blk_0c0bec5e;
    case 0x0c0bec60u: goto blk_0c0bec60;
    case 0x0c0bec90u: goto blk_0c0bec90;
    case 0x0c0bec92u: goto blk_0c0bec92;
    case 0x0c0bec94u: goto blk_0c0bec94;
    case 0x0c0becb0u: goto blk_0c0becb0;
    case 0x0c0becb2u: goto blk_0c0becb2;
    case 0x0c0becb4u: goto blk_0c0becb4;
    case 0x0c0bedc0u: goto blk_0c0bedc0;
    case 0x0c0bedc2u: goto blk_0c0bedc2;
    case 0x0c0bedc4u: goto blk_0c0bedc4;
    case 0x0c0bedf0u: goto blk_0c0bedf0;
    case 0x0c0bedf2u: goto blk_0c0bedf2;
    case 0x0c0bedf4u: goto blk_0c0bedf4;
    case 0x0c0bee10u: goto blk_0c0bee10;
    case 0x0c0bee12u: goto blk_0c0bee12;
    case 0x0c0bee14u: goto blk_0c0bee14;
    case 0x0c0bee16u: goto blk_0c0bee16;
    case 0x0c0bee18u: goto blk_0c0bee18;
    case 0x0c0bee8au: goto blk_0c0bee8a;
    case 0x0c0beef0u: goto blk_0c0beef0;
    case 0x0c0beef2u: goto blk_0c0beef2;
    case 0x0c0beef4u: goto blk_0c0beef4;
    case 0x0c0beef6u: goto blk_0c0beef6;
    case 0x0c0beef8u: goto blk_0c0beef8;
    case 0x0c0beefau: goto blk_0c0beefa;
    case 0x0c0beefcu: goto blk_0c0beefc;
    case 0x0c0beefeu: goto blk_0c0beefe;
    case 0x0c0bef00u: goto blk_0c0bef00;
    case 0x0c0bef02u: goto blk_0c0bef02;
    case 0x0c0bef3au: goto blk_0c0bef3a;
    case 0x0c0bef3cu: goto blk_0c0bef3c;
    case 0x0c0bef3eu: goto blk_0c0bef3e;
    case 0x0c0bef40u: goto blk_0c0bef40;
    case 0x0c0bef42u: goto blk_0c0bef42;
    case 0x0c0bef44u: goto blk_0c0bef44;
    case 0x0c0bef46u: goto blk_0c0bef46;
    case 0x0c0bef48u: goto blk_0c0bef48;
    case 0x0c0bef4au: goto blk_0c0bef4a;
    case 0x0c0befe8u: goto blk_0c0befe8;
    case 0x0c0bf000u: goto blk_0c0bf000;
    case 0x0c0bf002u: goto blk_0c0bf002;
    case 0x0c0bf004u: goto blk_0c0bf004;
    case 0x0c0bf030u: goto blk_0c0bf030;
    case 0x0c0bf032u: goto blk_0c0bf032;
    case 0x0c0bf09cu: goto blk_0c0bf09c;
    case 0x0c0bf09eu: goto blk_0c0bf09e;
    case 0x0c0bf0a0u: goto blk_0c0bf0a0;
    case 0x0c0bf0aau: goto blk_0c0bf0aa;
    case 0x0c0bf0acu: goto blk_0c0bf0ac;
    case 0x0c0bf0aeu: goto blk_0c0bf0ae;
    case 0x0c0bf0b0u: goto blk_0c0bf0b0;
    case 0x0c0bf1ecu: goto blk_0c0bf1ec;
    case 0x0c0bf1eeu: goto blk_0c0bf1ee;
    case 0x0c0bf1f0u: goto blk_0c0bf1f0;
    case 0x0c0bf1f2u: goto blk_0c0bf1f2;
    case 0x0c0bf312u: goto blk_0c0bf312;
    case 0x0c0bf314u: goto blk_0c0bf314;
    case 0x0c0bf316u: goto blk_0c0bf316;
    case 0x0c0bf346u: goto blk_0c0bf346;
    case 0x0c0bf348u: goto blk_0c0bf348;
    case 0x0c0bf34au: goto blk_0c0bf34a;
    case 0x0c0bf34cu: goto blk_0c0bf34c;
    case 0x0c0bf34eu: goto blk_0c0bf34e;
    case 0x0c0bf350u: goto blk_0c0bf350;
    case 0x0c0bf352u: goto blk_0c0bf352;
    case 0x0c0bf354u: goto blk_0c0bf354;
    case 0x0c0bf356u: goto blk_0c0bf356;
    case 0x0c0bf358u: goto blk_0c0bf358;
    case 0x0c0bf35au: goto blk_0c0bf35a;
    case 0x0c0bf35cu: goto blk_0c0bf35c;
    case 0x0c0bf410u: goto blk_0c0bf410;
    case 0x0c0bf412u: goto blk_0c0bf412;
    case 0x0c0bf416u: goto blk_0c0bf416;
    case 0x0c0bf41au: goto blk_0c0bf41a;
    case 0x0c0bf41cu: goto blk_0c0bf41c;
    case 0x0c0bf41eu: goto blk_0c0bf41e;
    case 0x0c0bf420u: goto blk_0c0bf420;
    case 0x0c0bf422u: goto blk_0c0bf422;
    case 0x0c0bf4beu: goto blk_0c0bf4be;
    case 0x0c0bf4c0u: goto blk_0c0bf4c0;
    case 0x0c0bf4c2u: goto blk_0c0bf4c2;
    case 0x0c0bf4c4u: goto blk_0c0bf4c4;
    case 0x0c0bf4c6u: goto blk_0c0bf4c6;
    case 0x0c0bf4c8u: goto blk_0c0bf4c8;
    case 0x0c0bf4cau: goto blk_0c0bf4ca;
    case 0x0c0bf4ccu: goto blk_0c0bf4cc;
    case 0x0c0bf520u: goto blk_0c0bf520;
    case 0x0c0bf522u: goto blk_0c0bf522;
    case 0x0c0bf524u: goto blk_0c0bf524;
    case 0x0c0bf526u: goto blk_0c0bf526;
    case 0x0c0bf528u: goto blk_0c0bf528;
    default: goto done;
    }
blk_0c0bec0c: {
    pc=0x0c0bec0cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec0cu) != 0x363cu) goto yield;
    r6 += r3;
    cycles -= 1;
    goto blk_0c0bec0e;
}
blk_0c0bec0e: {
    pc=0x0c0bec0eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec0eu) != 0x6560u) goto yield;
    r5 = (int32_t)(int8_t)READ_B(r6);
    cycles -= 1;
    goto blk_0c0bec10;
}
blk_0c0bec10: {
    pc=0x0c0bec10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec10u) != 0x605eu) goto yield;
    r0 = (int32_t)(int8_t)r5;
    cycles -= 1;
    goto blk_0c0bec12;
}
blk_0c0bec12: {
    pc=0x0c0bec12u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec12u) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0bec14;
}
blk_0c0bec14: {
    pc=0x0c0bec14u;
    if (cycles < 4) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec14u) != 0x8d0cu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec16u) != 0x0b27u) goto yield;
    const int taken = (t) != 0;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 3 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bec30; }
    goto blk_0c0bec18;
}
blk_0c0bec18: {
    pc=0x0c0bec18u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec18u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c0bec1a;
}
blk_0c0bec1a: {
    pc=0x0c0bec1au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec1au) != 0x8b05u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bec28u; goto done; }
    goto blk_0c0bec1c;
}
blk_0c0bec1c: {
    pc=0x0c0bec1cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec1cu) != 0xec00u) goto yield;
    r12 = 0;
    cycles -= 1;
    goto blk_0c0bec1e;
}
blk_0c0bec1e: {
    pc=0x0c0bec1eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec1eu) != 0x93aau) goto yield;
    r3 = (int32_t)(int16_t)READ_W_PC(0x0c0bed76);
    cycles -= 1;
    goto blk_0c0bec20;
}
blk_0c0bec20: {
    pc=0x0c0bec20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec20u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bec22;
}
blk_0c0bec22: {
    pc=0x0c0bec22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec22u) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bec24;
}
blk_0c0bec24: {
    pc=0x0c0bec24u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec24u) != 0x03c4u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r12);
    cycles -= 1;
    goto blk_0c0bec26;
}
blk_0c0bec26: {
    pc=0x0c0bec26u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec26u) != 0x26c0u) goto yield;
    WRITE_B(r6, (uint8_t)r12);
    cycles -= 1;
    pc=0x0c0bec28u; goto done;
}
blk_0c0bec30: {
    pc=0x0c0bec30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec30u) != 0x94a1u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0bed76);
    cycles -= 1;
    goto blk_0c0bec32;
}
blk_0c0bec32: {
    pc=0x0c0bec32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec32u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bec34;
}
blk_0c0bec34: {
    pc=0x0c0bec34u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec34u) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bec36;
}
blk_0c0bec36: {
    pc=0x0c0bec36u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec36u) != 0x0b4cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r4);
    cycles -= 1;
    goto blk_0c0bec38;
}
blk_0c0bec38: {
    pc=0x0c0bec38u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec38u) != 0x2bb8u) goto yield;
    t = (r11 & r11) == 0;
    cycles -= 1;
    goto blk_0c0bec3a;
}
blk_0c0bec3a: {
    pc=0x0c0bec3au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec3au) != 0x89f5u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bec28u; goto done; }
    goto blk_0c0bec3c;
}
blk_0c0bec3c: {
    pc=0x0c0bec3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec3cu) != 0x6953u) goto yield;
    r9 = r5;
    cycles -= 1;
    goto blk_0c0bec3e;
}
blk_0c0bec3e: {
    pc=0x0c0bec3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec3eu) != 0x909bu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bed78);
    cycles -= 1;
    goto blk_0c0bec40;
}
blk_0c0bec40: {
    pc=0x0c0bec40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec40u) != 0x0a3eu) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r3)!=0x0c1de160u)) goto yield;
    r10 = READ_L(r0 + r3);
    cycles -= 1;
    goto blk_0c0bec42;
}
blk_0c0bec42: {
    pc=0x0c0bec42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec42u) != 0x7901u) goto yield;
    r9 += 1;
    cycles -= 1;
    goto blk_0c0bec44;
}
blk_0c0bec44: {
    pc=0x0c0bec44u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec44u) != 0x0a27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r10);
    cycles -= 2;
    goto blk_0c0bec46;
}
blk_0c0bec46: {
    pc=0x0c0bec46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec46u) != 0x6832u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r8 = READ_L(r3);
    cycles -= 1;
    goto blk_0c0bec48;
}
blk_0c0bec48: {
    pc=0x0c0bec48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec48u) != 0xe501u) goto yield;
    r5 = 1;
    cycles -= 1;
    goto blk_0c0bec4a;
}
blk_0c0bec4a: {
    pc=0x0c0bec4au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec4au) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bec4c;
}
blk_0c0bec4c: {
    pc=0x0c0bec4cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec4cu) != 0x9295u) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bed7a);
    cycles -= 1;
    goto blk_0c0bec4e;
}
blk_0c0bec4e: {
    pc=0x0c0bec4eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec4eu) != 0x307cu) goto yield;
    r0 += r7;
    cycles -= 1;
    goto blk_0c0bec50;
}
blk_0c0bec50: {
    pc=0x0c0bec50u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec50u) != 0x072cu) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r0 + r2);
    cycles -= 1;
    goto blk_0c0bec52;
}
blk_0c0bec52: {
    pc=0x0c0bec52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec52u) != 0x9093u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bed7c);
    cycles -= 1;
    goto blk_0c0bec54;
}
blk_0c0bec54: {
    pc=0x0c0bec54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec54u) != 0xd14cu) goto yield;
    if (!((uint32_t)(0x0c0bed88)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bed88)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bed88)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0bed88);
    cycles -= 1;
    goto blk_0c0bec56;
}
blk_0c0bec56: {
    pc=0x0c0bec56u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec56u) != 0x0374u) goto yield;
    WRITE_B(r0 + r3, (uint8_t)r7);
    cycles -= 1;
    goto blk_0c0bec58;
}
blk_0c0bec58: {
    pc=0x0c0bec58u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec58u) != 0x281bu) goto yield;
    r8 |= r1;
    cycles -= 1;
    goto blk_0c0bec5a;
}
blk_0c0bec5a: {
    pc=0x0c0bec5au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec5au) != 0x70e8u) goto yield;
    r0 += -24;
    cycles -= 1;
    goto blk_0c0bec5c;
}
blk_0c0bec5c: {
    pc=0x0c0bec5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec5cu) != 0x2382u) goto yield;
    WRITE_L(r3, r8);
    cycles -= 1;
    goto blk_0c0bec5e;
}
blk_0c0bec5e: {
    pc=0x0c0bec5eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec5eu) != 0x2690u) goto yield;
    WRITE_B(r6, (uint8_t)r9);
    cycles -= 1;
    goto blk_0c0bec60;
}
blk_0c0bec60: {
    pc=0x0c0bec60u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec60u) != 0x0355u) goto yield;
    WRITE_W(r0 + r3, (uint16_t)r5);
    cycles -= 1;
    pc=0x0c0bec62u; goto done;
}
blk_0c0bec90: {
    pc=0x0c0bec90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec90u) != 0xdd40u) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bed94);
    cycles -= 1;
    goto blk_0c0bec92;
}
blk_0c0bec92: {
    pc=0x0c0bec92u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec92u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bec94;
}
blk_0c0bec94: {
    pc=0x0c0bec94u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec94u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bec96u) != 0xe503u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bec98u;
    r5 = 3;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0becb0: {
    pc=0x0c0becb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0becb0u) != 0xd838u) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bed94)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bed94);
    cycles -= 1;
    goto blk_0c0becb2;
}
blk_0c0becb2: {
    pc=0x0c0becb2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0becb2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0becb4;
}
blk_0c0becb4: {
    pc=0x0c0becb4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0becb4u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0becb6u) != 0xe502u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0becb8u;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bedc0: {
    pc=0x0c0bedc0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedc0u) != 0xd967u) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0bef60);
    cycles -= 1;
    goto blk_0c0bedc2;
}
blk_0c0bedc2: {
    pc=0x0c0bedc2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedc2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bedc4;
}
blk_0c0bedc4: {
    pc=0x0c0bedc4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedc4u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedc6u) != 0xe502u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0bedc8u;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bedf0: {
    pc=0x0c0bedf0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedf0u) != 0xdb5bu) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1de160u)) goto yield;
    r11 = READ_L_PC(0x0c0bef60);
    cycles -= 1;
    goto blk_0c0bedf2;
}
blk_0c0bedf2: {
    pc=0x0c0bedf2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedf2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bedf4;
}
blk_0c0bedf4: {
    pc=0x0c0bedf4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedf4u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bedf6u) != 0xe502u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0bedf8u;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bee10: {
    pc=0x0c0bee10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee10u) != 0xd556u) goto yield;
    if (!((uint32_t)(0x0c0bef6c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bef6c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bef6c)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bef6c);
    cycles -= 1;
    goto blk_0c0bee12;
}
blk_0c0bee12: {
    pc=0x0c0bee12u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee12u) != 0x2569u) goto yield;
    r5 &= r6;
    cycles -= 1;
    goto blk_0c0bee14;
}
blk_0c0bee14: {
    pc=0x0c0bee14u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee14u) != 0xdd52u) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bef60)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bef60);
    cycles -= 1;
    goto blk_0c0bee16;
}
blk_0c0bee16: {
    pc=0x0c0bee16u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee16u) != 0x2952u) goto yield;
    WRITE_L(r9, r5);
    cycles -= 1;
    goto blk_0c0bee18;
}
blk_0c0bee18: {
    pc=0x0c0bee18u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee18u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee1au) != 0xe502u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bee1cu;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bee8a: {
    pc=0x0c0bee8au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee8au) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bee8cu) != 0x5ae1u) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x4)!=0x0c1de160u)) goto yield;
    const uint32_t target = r0;
    pr = 0x0c0bee8eu;
    r10 = READ_L(r14 + 0x4);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0beef0: {
    pc=0x0c0beef0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beef0u) != 0x9031u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bef56);
    cycles -= 1;
    goto blk_0c0beef2;
}
blk_0c0beef2: {
    pc=0x0c0beef2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beef2u) != 0xe507u) goto yield;
    r5 = 7;
    cycles -= 1;
    goto blk_0c0beef4;
}
blk_0c0beef4: {
    pc=0x0c0beef4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beef4u) != 0x028cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0beef6;
}
blk_0c0beef6: {
    pc=0x0c0beef6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beef6u) != 0x9a2bu) goto yield;
    r10 = (int32_t)(int16_t)READ_W_PC(0x0c0bef50);
    cycles -= 1;
    goto blk_0c0beef8;
}
blk_0c0beef8: {
    pc=0x0c0beef8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beef8u) != 0x642cu) goto yield;
    r4 = (uint8_t)r2;
    cycles -= 1;
    goto blk_0c0beefa;
}
blk_0c0beefa: {
    pc=0x0c0beefau;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0beefau) != 0x0ca7u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r10 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0beefc;
}
blk_0c0beefc: {
    pc=0x0c0beefcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beefcu) != 0xd027u) goto yield;
    if (!((uint32_t)(0x0c0bef9c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bef9c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bef9c)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bef9c);
    cycles -= 1;
    goto blk_0c0beefe;
}
blk_0c0beefe: {
    pc=0x0c0beefeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0beefeu) != 0x1f41u) goto yield;
    WRITE_L(r15 + 0x4, r4);
    cycles -= 1;
    goto blk_0c0bef00;
}
blk_0c0bef00: {
    pc=0x0c0bef00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef00u) != 0x0a1au) goto yield;
    r10 = macl;
    cycles -= 1;
    goto blk_0c0bef02;
}
blk_0c0bef02: {
    pc=0x0c0bef02u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef02u) != 0x400bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef04u) != 0x6482u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    const uint32_t target = r0;
    pr = 0x0c0bef06u;
    r4 = READ_L(r8);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bef3a: {
    pc=0x0c0bef3au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef3au) != 0x326cu) goto yield;
    r2 += r6;
    cycles -= 1;
    goto blk_0c0bef3c;
}
blk_0c0bef3c: {
    pc=0x0c0bef3cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef3cu) != 0x900eu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bef5c);
    cycles -= 1;
    goto blk_0c0bef3e;
}
blk_0c0bef3e: {
    pc=0x0c0bef3eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef3eu) != 0x328cu) goto yield;
    r2 += r8;
    cycles -= 1;
    goto blk_0c0bef40;
}
blk_0c0bef40: {
    pc=0x0c0bef40u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef40u) != 0x6c20u) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r2);
    cycles -= 1;
    goto blk_0c0bef42;
}
blk_0c0bef42: {
    pc=0x0c0bef42u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef42u) != 0x0b9cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r9);
    cycles -= 1;
    goto blk_0c0bef44;
}
blk_0c0bef44: {
    pc=0x0c0bef44u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef44u) != 0x2cbbu) goto yield;
    r12 |= r11;
    cycles -= 1;
    goto blk_0c0bef46;
}
blk_0c0bef46: {
    pc=0x0c0bef46u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef46u) != 0x22c0u) goto yield;
    WRITE_B(r2, (uint8_t)r12);
    cycles -= 1;
    goto blk_0c0bef48;
}
blk_0c0bef48: {
    pc=0x0c0bef48u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef48u) != 0x9701u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bef4e);
    cycles -= 1;
    goto blk_0c0bef4a;
}
blk_0c0bef4a: {
    pc=0x0c0bef4au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef4au) != 0x0723u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bef4cu) != 0x7201u) goto yield;
    const uint32_t target = r7 + 0x0c0bef4eu;
    r2 += 1;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0befe8: {
    pc=0x0c0befe8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0befe8u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    pc=0x0c0befeau; goto done;
}
blk_0c0bf000: {
    pc=0x0c0bf000u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf000u) != 0x3dacu) goto yield;
    r13 += r10;
    cycles -= 1;
    goto blk_0c0bf002;
}
blk_0c0bf002: {
    pc=0x0c0bf002u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf002u) != 0x01ddu) goto yield;
    r1 = (int32_t)(int16_t)READ_W(r0 + r13);
    cycles -= 1;
    goto blk_0c0bf004;
}
blk_0c0bf004: {
    pc=0x0c0bf004u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf004u) != 0xdc4fu) goto yield;
    if (!((uint32_t)(0x0c0bf144)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf144)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf144)!=0x0c1de160u)) goto yield;
    r12 = READ_L_PC(0x0c0bf144);
    cycles -= 1;
    pc=0x0c0bf006u; goto done;
}
blk_0c0bf030: {
    pc=0x0c0bf030u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf030u) != 0x9079u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bf126);
    cycles -= 1;
    goto blk_0c0bf032;
}
blk_0c0bf032: {
    pc=0x0c0bf032u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf032u) != 0x063cu) goto yield;
    r6 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    pc=0x0c0bf034u; goto done;
}
blk_0c0bf09c: {
    pc=0x0c0bf09cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf09cu) != 0x0b3cu) goto yield;
    r11 = (int32_t)(int8_t)READ_B(r0 + r3);
    cycles -= 1;
    goto blk_0c0bf09e;
}
blk_0c0bf09e: {
    pc=0x0c0bf09eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf09eu) != 0x2cb8u) goto yield;
    t = (r12 & r11) == 0;
    cycles -= 1;
    goto blk_0c0bf0a0;
}
blk_0c0bf0a0: {
    pc=0x0c0bf0a0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf0a0u) != 0x8b03u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bf0aa; }
    pc=0x0c0bf0a2u; goto done;
}
blk_0c0bf0aa: {
    pc=0x0c0bf0aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf0aau) != 0x6532u) goto yield;
    if (!((uint32_t)(r3)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r3)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r3);
    cycles -= 1;
    goto blk_0c0bf0ac;
}
blk_0c0bf0ac: {
    pc=0x0c0bf0acu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf0acu) != 0xd126u) goto yield;
    if (!((uint32_t)(0x0c0bf148)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf148)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf148)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0bf148);
    cycles -= 1;
    goto blk_0c0bf0ae;
}
blk_0c0bf0ae: {
    pc=0x0c0bf0aeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf0aeu) != 0x251bu) goto yield;
    r5 |= r1;
    cycles -= 1;
    goto blk_0c0bf0b0;
}
blk_0c0bf0b0: {
    pc=0x0c0bf0b0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf0b0u) != 0x2352u) goto yield;
    WRITE_L(r3, r5);
    cycles -= 1;
    pc=0x0c0bf0b2u; goto done;
}
blk_0c0bf1ec: {
    pc=0x0c0bf1ecu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf1ecu) != 0x89efu) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bf1ceu; goto done; }
    goto blk_0c0bf1ee;
}
blk_0c0bf1ee: {
    pc=0x0c0bf1eeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf1eeu) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bf1f0;
}
blk_0c0bf1f0: {
    pc=0x0c0bf1f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf1f0u) != 0xd933u) goto yield;
    if (!((uint32_t)(0x0c0bf2c0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf2c0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf2c0)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0bf2c0);
    cycles -= 1;
    goto blk_0c0bf1f2;
}
blk_0c0bf1f2: {
    pc=0x0c0bf1f2u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf1f2u) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf1f4u) != 0xe578u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0bf1f6u;
    r5 = 120;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf312: {
    pc=0x0c0bf312u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf312u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bf314;
}
blk_0c0bf314: {
    pc=0x0c0bf314u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf314u) != 0xdd2bu) goto yield;
    if (!((uint32_t)(0x0c0bf3c4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf3c4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf3c4)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bf3c4);
    cycles -= 1;
    goto blk_0c0bf316;
}
blk_0c0bf316: {
    pc=0x0c0bf316u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf316u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf318u) != 0xe53cu) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bf31au;
    r5 = 60;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf346: {
    pc=0x0c0bf346u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf346u) != 0x8802u) goto yield;
    t = (r0 == 2);
    cycles -= 1;
    goto blk_0c0bf348;
}
blk_0c0bf348: {
    pc=0x0c0bf348u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf348u) != 0x8b33u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bf3b2u; goto done; }
    goto blk_0c0bf34a;
}
blk_0c0bf34a: {
    pc=0x0c0bf34au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf34au) != 0x7ff8u) goto yield;
    r15 += -8;
    cycles -= 1;
    goto blk_0c0bf34c;
}
blk_0c0bf34c: {
    pc=0x0c0bf34cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf34cu) != 0xd01fu) goto yield;
    if (!((uint32_t)(0x0c0bf3cc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf3cc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf3cc)!=0x0c1de160u)) goto yield;
    r0 = READ_L_PC(0x0c0bf3cc);
    cycles -= 1;
    goto blk_0c0bf34e;
}
blk_0c0bf34e: {
    pc=0x0c0bf34eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf34eu) != 0xe974u) goto yield;
    r9 = 116;
    cycles -= 1;
    goto blk_0c0bf350;
}
blk_0c0bf350: {
    pc=0x0c0bf350u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf350u) != 0x2f92u) goto yield;
    WRITE_L(r15, r9);
    cycles -= 1;
    goto blk_0c0bf352;
}
blk_0c0bf352: {
    pc=0x0c0bf352u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf352u) != 0x1f01u) goto yield;
    WRITE_L(r15 + 0x4, r0);
    cycles -= 1;
    goto blk_0c0bf354;
}
blk_0c0bf354: {
    pc=0x0c0bf354u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf354u) != 0x6482u) goto yield;
    if (!((uint32_t)(r8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r8);
    cycles -= 1;
    goto blk_0c0bf356;
}
blk_0c0bf356: {
    pc=0x0c0bf356u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf356u) != 0x558bu) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x2c)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r8 + 0x2c);
    cycles -= 1;
    goto blk_0c0bf358;
}
blk_0c0bf358: {
    pc=0x0c0bf358u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf358u) != 0x568cu) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x30)!=0x0c1de160u)) goto yield;
    r6 = READ_L(r8 + 0x30);
    cycles -= 1;
    goto blk_0c0bf35a;
}
blk_0c0bf35a: {
    pc=0x0c0bf35au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf35au) != 0xd81du) goto yield;
    if (!((uint32_t)(0x0c0bf3d0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf3d0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf3d0)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bf3d0);
    cycles -= 1;
    goto blk_0c0bf35c;
}
blk_0c0bf35c: {
    pc=0x0c0bf35cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf35cu) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf35eu) != 0xe700u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0bf360u;
    r7 = 0;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf410: {
    pc=0x0c0bf410u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf410u) != 0x30a7u) goto yield;
    t = ((int32_t)r0 > (int32_t)r10);
    cycles -= 1;
    goto blk_0c0bf412;
}
blk_0c0bf412: {
    pc=0x0c0bf412u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf412u) != 0x8f02u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf414u) != 0x8802u) goto yield;
    const int taken = (!t) != 0;
    t = (r0 == 2);
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bf41a; }
    goto blk_0c0bf416;
}
blk_0c0bf416: {
    pc=0x0c0bf416u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf416u) != 0xa083u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf418u) != 0x0009u) goto yield;
    ; /* nop */
    cycles -= 3;
    goto blk_0c0bf520;
}
blk_0c0bf41a: {
    pc=0x0c0bf41au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf41au) != 0x2008u) goto yield;
    t = (r0 & r0) == 0;
    cycles -= 1;
    goto blk_0c0bf41c;
}
blk_0c0bf41c: {
    pc=0x0c0bf41cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf41cu) != 0x8bc9u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bf3b2u; goto done; }
    goto blk_0c0bf41e;
}
blk_0c0bf41e: {
    pc=0x0c0bf41eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf41eu) != 0xda5fu) goto yield;
    if (!((uint32_t)(0x0c0bf59c)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf59c)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf59c)!=0x0c1de160u)) goto yield;
    r10 = READ_L_PC(0x0c0bf59c);
    cycles -= 1;
    goto blk_0c0bf420;
}
blk_0c0bf420: {
    pc=0x0c0bf420u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf420u) != 0xd85fu) goto yield;
    if (!((uint32_t)(0x0c0bf5a0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf5a0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf5a0)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bf5a0);
    cycles -= 1;
    goto blk_0c0bf422;
}
blk_0c0bf422: {
    pc=0x0c0bf422u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf422u) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf424u) != 0x64c3u) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bf426u;
    r4 = r12;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf4be: {
    pc=0x0c0bf4beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4beu) != 0x4328u) goto yield;
    r3 <<= 16;
    cycles -= 1;
    goto blk_0c0bf4c0;
}
blk_0c0bf4c0: {
    pc=0x0c0bf4c0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4c0u) != 0x1f62u) goto yield;
    WRITE_L(r15 + 0x8, r6);
    cycles -= 1;
    goto blk_0c0bf4c2;
}
blk_0c0bf4c2: {
    pc=0x0c0bf4c2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4c2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bf4c4;
}
blk_0c0bf4c4: {
    pc=0x0c0bf4c4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4c4u) != 0x2f32u) goto yield;
    WRITE_L(r15, r3);
    cycles -= 1;
    goto blk_0c0bf4c6;
}
blk_0c0bf4c6: {
    pc=0x0c0bf4c6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4c6u) != 0x65e3u) goto yield;
    r5 = r14;
    cycles -= 1;
    goto blk_0c0bf4c8;
}
blk_0c0bf4c8: {
    pc=0x0c0bf4c8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4c8u) != 0x1f01u) goto yield;
    WRITE_L(r15 + 0x4, r0);
    cycles -= 1;
    goto blk_0c0bf4ca;
}
blk_0c0bf4ca: {
    pc=0x0c0bf4cau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4cau) != 0x78eeu) goto yield;
    r8 += -18;
    cycles -= 1;
    goto blk_0c0bf4cc;
}
blk_0c0bf4cc: {
    pc=0x0c0bf4ccu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4ccu) != 0x4a0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf4ceu) != 0x56e2u) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r14 + 0x8)!=0x0c1de160u)) goto yield;
    const uint32_t target = r10;
    pr = 0x0c0bf4d0u;
    r6 = READ_L(r14 + 0x8);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf520: {
    pc=0x0c0bf520u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf520u) != 0x8b11u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bf546u; goto done; }
    goto blk_0c0bf522;
}
blk_0c0bf522: {
    pc=0x0c0bf522u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf522u) != 0x64b2u) goto yield;
    if (!((uint32_t)(r11)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r11)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r11)!=0x0c1de160u)) goto yield;
    r4 = READ_L(r11);
    cycles -= 1;
    goto blk_0c0bf524;
}
blk_0c0bf524: {
    pc=0x0c0bf524u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf524u) != 0xe332u) goto yield;
    r3 = 50;
    cycles -= 1;
    goto blk_0c0bf526;
}
blk_0c0bf526: {
    pc=0x0c0bf526u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf526u) != 0xd52au) goto yield;
    if (!((uint32_t)(0x0c0bf5d0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf5d0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf5d0)!=0x0c1de160u)) goto yield;
    r5 = READ_L_PC(0x0c0bf5d0);
    cycles -= 1;
    goto blk_0c0bf528;
}
blk_0c0bf528: {
    pc=0x0c0bf528u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf528u) != 0xe013u) goto yield;
    r0 = 19;
    cycles -= 1;
    pc=0x0c0bf52au; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

static void mmpork_hot_ext_0c0bf52a(Sh3VM *vm) {
    uint32_t r0=vm->r[0], r1=vm->r[1], r2=vm->r[2], r3=vm->r[3], r4=vm->r[4], r5=vm->r[5], r6=vm->r[6], r7=vm->r[7], r8=vm->r[8], r9=vm->r[9], r10=vm->r[10], r11=vm->r[11], r12=vm->r[12], r13=vm->r[13], r14=vm->r[14], r15=vm->r[15];
    uint32_t pr=vm->pr, sr=vm->sr, gbr=vm->gbr, vbr=vm->vbr, mach=vm->mach, macl=vm->macl, t=vm->t;
    int32_t cycles=vm->cycles;
    uint32_t pc=vm->pc, yielded=0;
    switch (pc) {
    case 0x0c0bf52au: goto blk_0c0bf52a;
    case 0x0c0bf52cu: goto blk_0c0bf52c;
    case 0x0c0bf52eu: goto blk_0c0bf52e;
    case 0x0c0bf530u: goto blk_0c0bf530;
    case 0x0c0bf532u: goto blk_0c0bf532;
    case 0x0c0bf534u: goto blk_0c0bf534;
    case 0x0c0bf536u: goto blk_0c0bf536;
    case 0x0c0bf538u: goto blk_0c0bf538;
    case 0x0c0bf53cu: goto blk_0c0bf53c;
    case 0x0c0bf53eu: goto blk_0c0bf53e;
    case 0x0c0bf540u: goto blk_0c0bf540;
    case 0x0c0bf542u: goto blk_0c0bf542;
    case 0x0c0bf544u: goto blk_0c0bf544;
    case 0x0c0bf69au: goto blk_0c0bf69a;
    case 0x0c0bf6ecu: goto blk_0c0bf6ec;
    case 0x0c0bf6eeu: goto blk_0c0bf6ee;
    case 0x0c0bf6f0u: goto blk_0c0bf6f0;
    case 0x0c0bf6f2u: goto blk_0c0bf6f2;
    case 0x0c0bf6f4u: goto blk_0c0bf6f4;
    case 0x0c0bf700u: goto blk_0c0bf700;
    case 0x0c0bf844u: goto blk_0c0bf844;
    case 0x0c0bf846u: goto blk_0c0bf846;
    case 0x0c0bf848u: goto blk_0c0bf848;
    case 0x0c0bf84au: goto blk_0c0bf84a;
    case 0x0c0bf84cu: goto blk_0c0bf84c;
    case 0x0c0bf910u: goto blk_0c0bf910;
    case 0x0c0bf912u: goto blk_0c0bf912;
    case 0x0c0bf914u: goto blk_0c0bf914;
    case 0x0c0bf9b8u: goto blk_0c0bf9b8;
    case 0x0c0bfa84u: goto blk_0c0bfa84;
    case 0x0c0bfa86u: goto blk_0c0bfa86;
    case 0x0c0bfa88u: goto blk_0c0bfa88;
    case 0x0c0bfa8au: goto blk_0c0bfa8a;
    case 0x0c0bfb30u: goto blk_0c0bfb30;
    case 0x0c0bfb32u: goto blk_0c0bfb32;
    case 0x0c0bfb34u: goto blk_0c0bfb34;
    case 0x0c0bfcb6u: goto blk_0c0bfcb6;
    case 0x0c0bfcb8u: goto blk_0c0bfcb8;
    case 0x0c0bfcbau: goto blk_0c0bfcba;
    case 0x0c0bfcbcu: goto blk_0c0bfcbc;
    case 0x0c0bfe52u: goto blk_0c0bfe52;
    case 0x0c0bfe54u: goto blk_0c0bfe54;
    case 0x0c0bfe56u: goto blk_0c0bfe56;
    case 0x0c0bfe5cu: goto blk_0c0bfe5c;
    case 0x0c0bfe5eu: goto blk_0c0bfe5e;
    case 0x0c0bfe72u: goto blk_0c0bfe72;
    case 0x0c0bfe74u: goto blk_0c0bfe74;
    case 0x0c0bfe76u: goto blk_0c0bfe76;
    case 0x0c0bfe78u: goto blk_0c0bfe78;
    case 0x0c0bfe7au: goto blk_0c0bfe7a;
    case 0x0c0bfeb0u: goto blk_0c0bfeb0;
    case 0x0c0bfeb2u: goto blk_0c0bfeb2;
    case 0x0c0bfeb4u: goto blk_0c0bfeb4;
    case 0x0c0bff00u: goto blk_0c0bff00;
    case 0x0c0bff02u: goto blk_0c0bff02;
    case 0x0c0bff04u: goto blk_0c0bff04;
    case 0x0c0bff06u: goto blk_0c0bff06;
    case 0x0c0bff08u: goto blk_0c0bff08;
    case 0x0c0bff0au: goto blk_0c0bff0a;
    case 0x0c0bff0cu: goto blk_0c0bff0c;
    case 0x0c0bff0eu: goto blk_0c0bff0e;
    case 0x0c0bff10u: goto blk_0c0bff10;
    case 0x0c0bff12u: goto blk_0c0bff12;
    case 0x0c0bff20u: goto blk_0c0bff20;
    case 0x0c0bff22u: goto blk_0c0bff22;
    case 0x0c0bff24u: goto blk_0c0bff24;
    case 0x0c0bff90u: goto blk_0c0bff90;
    case 0x0c0bff92u: goto blk_0c0bff92;
    case 0x0c0bff94u: goto blk_0c0bff94;
    case 0x0c0bff96u: goto blk_0c0bff96;
    case 0x0c0bff98u: goto blk_0c0bff98;
    case 0x0c0bff9au: goto blk_0c0bff9a;
    case 0x0c0bff9cu: goto blk_0c0bff9c;
    case 0x0c0bff9eu: goto blk_0c0bff9e;
    case 0x0c0bffa0u: goto blk_0c0bffa0;
    case 0x0c0bffa2u: goto blk_0c0bffa2;
    case 0x0c0bffa4u: goto blk_0c0bffa4;
    case 0x0c0bffa6u: goto blk_0c0bffa6;
    case 0x0c0bffaau: goto blk_0c0bffaa;
    case 0x0c0bffacu: goto blk_0c0bffac;
    case 0x0c0bffaeu: goto blk_0c0bffae;
    case 0x0c0bffb0u: goto blk_0c0bffb0;
    case 0x0c0bffb2u: goto blk_0c0bffb2;
    case 0x0c0bffb4u: goto blk_0c0bffb4;
    case 0x0c0bffb6u: goto blk_0c0bffb6;
    case 0x0c0bffb8u: goto blk_0c0bffb8;
    case 0x0c0bffbau: goto blk_0c0bffba;
    case 0x0c0bffbcu: goto blk_0c0bffbc;
    case 0x0c0bffbeu: goto blk_0c0bffbe;
    case 0x0c0bffc0u: goto blk_0c0bffc0;
    case 0x0c0c01f0u: goto blk_0c0c01f0;
    case 0x0c0d4274u: goto blk_0c0d4274;
    case 0x0c0d4276u: goto blk_0c0d4276;
    case 0x0c0d4278u: goto blk_0c0d4278;
    case 0x0c0d428cu: goto blk_0c0d428c;
    case 0x0c0dc6aau: goto blk_0c0dc6aa;
    case 0x0c0dc6beu: goto blk_0c0dc6be;
    default: goto done;
    }
blk_0c0bf52a: {
    pc=0x0c0bf52au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf52au) != 0x9734u) goto yield;
    r7 = (int32_t)(int16_t)READ_W_PC(0x0c0bf596);
    cycles -= 1;
    goto blk_0c0bf52c;
}
blk_0c0bf52c: {
    pc=0x0c0bf52cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf52cu) != 0x2459u) goto yield;
    r4 &= r5;
    cycles -= 1;
    goto blk_0c0bf52e;
}
blk_0c0bf52e: {
    pc=0x0c0bf52eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf52eu) != 0x247bu) goto yield;
    r4 |= r7;
    cycles -= 1;
    goto blk_0c0bf530;
}
blk_0c0bf530: {
    pc=0x0c0bf530u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf530u) != 0xdd28u) goto yield;
    if (!((uint32_t)(0x0c0bf5d4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf5d4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf5d4)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bf5d4);
    cycles -= 1;
    goto blk_0c0bf532;
}
blk_0c0bf532: {
    pc=0x0c0bf532u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf532u) != 0x2b42u) goto yield;
    WRITE_L(r11, r4);
    cycles -= 1;
    goto blk_0c0bf534;
}
blk_0c0bf534: {
    pc=0x0c0bf534u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf534u) != 0x1b33u) goto yield;
    WRITE_L(r11 + 0xc, r3);
    cycles -= 1;
    goto blk_0c0bf536;
}
blk_0c0bf536: {
    pc=0x0c0bf536u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf536u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bf538;
}
blk_0c0bf538: {
    pc=0x0c0bf538u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf538u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf53au) != 0x1b04u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bf53cu;
    WRITE_L(r11 + 0x10, r0);
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf53c: {
    pc=0x0c0bf53cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf53cu) != 0x902cu) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bf598);
    cycles -= 1;
    goto blk_0c0bf53e;
}
blk_0c0bf53e: {
    pc=0x0c0bf53eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf53eu) != 0xecffu) goto yield;
    r12 = -1;
    cycles -= 1;
    goto blk_0c0bf540;
}
blk_0c0bf540: {
    pc=0x0c0bf540u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf540u) != 0x0bc5u) goto yield;
    WRITE_W(r0 + r11, (uint16_t)r12);
    cycles -= 1;
    goto blk_0c0bf542;
}
blk_0c0bf542: {
    pc=0x0c0bf542u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf542u) != 0xe100u) goto yield;
    r1 = 0;
    cycles -= 1;
    goto blk_0c0bf544;
}
blk_0c0bf544: {
    pc=0x0c0bf544u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf544u) != 0x2810u) goto yield;
    WRITE_B(r8, (uint8_t)r1);
    cycles -= 1;
    pc=0x0c0bf546u; goto done;
}
blk_0c0bf69a: {
    pc=0x0c0bf69au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf69au) != 0x6b03u) goto yield;
    r11 = r0;
    cycles -= 1;
    pc=0x0c0bf69cu; goto done;
}
blk_0c0bf6ec: {
    pc=0x0c0bf6ecu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf6ecu) != 0x2338u) goto yield;
    t = (r3 & r3) == 0;
    cycles -= 1;
    goto blk_0c0bf6ee;
}
blk_0c0bf6ee: {
    pc=0x0c0bf6eeu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf6eeu) != 0x8b07u) goto yield;
    const int taken = (!t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { goto blk_0c0bf700; }
    goto blk_0c0bf6f0;
}
blk_0c0bf6f0: {
    pc=0x0c0bf6f0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf6f0u) != 0xdc31u) goto yield;
    if (!((uint32_t)(0x0c0bf7b8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bf7b8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bf7b8)!=0x0c1de160u)) goto yield;
    r12 = READ_L_PC(0x0c0bf7b8);
    cycles -= 1;
    goto blk_0c0bf6f2;
}
blk_0c0bf6f2: {
    pc=0x0c0bf6f2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf6f2u) != 0x27c9u) goto yield;
    r7 &= r12;
    cycles -= 1;
    goto blk_0c0bf6f4;
}
blk_0c0bf6f4: {
    pc=0x0c0bf6f4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf6f4u) != 0x2872u) goto yield;
    WRITE_L(r8, r7);
    cycles -= 1;
    pc=0x0c0bf6f6u; goto done;
}
blk_0c0bf700: {
    pc=0x0c0bf700u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf700u) != 0x5084u) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r8 + 0x10)!=0x0c1de160u)) goto yield;
    r0 = READ_L(r8 + 0x10);
    cycles -= 1;
    pc=0x0c0bf702u; goto done;
}
blk_0c0bf844: {
    pc=0x0c0bf844u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf844u) != 0x057eu) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(r0 + r7)!=0x0c1de160u)) goto yield;
    r5 = READ_L(r0 + r7);
    cycles -= 1;
    goto blk_0c0bf846;
}
blk_0c0bf846: {
    pc=0x0c0bf846u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf846u) != 0x0537u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r3 * (uint64_t)(uint32_t)r5);
    cycles -= 2;
    goto blk_0c0bf848;
}
blk_0c0bf848: {
    pc=0x0c0bf848u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf848u) != 0x061au) goto yield;
    r6 = macl;
    cycles -= 1;
    goto blk_0c0bf84a;
}
blk_0c0bf84a: {
    pc=0x0c0bf84au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf84au) != 0x36bcu) goto yield;
    r6 += r11;
    cycles -= 1;
    goto blk_0c0bf84c;
}
blk_0c0bf84c: {
    pc=0x0c0bf84cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf84cu) != 0x7644u) goto yield;
    r6 += 68;
    cycles -= 1;
    pc=0x0c0bf84eu; goto done;
}
blk_0c0bf910: {
    pc=0x0c0bf910u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf910u) != 0xd849u) goto yield;
    if (!((uint32_t)(0x0c0bfa38)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bfa38)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bfa38)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bfa38);
    cycles -= 1;
    goto blk_0c0bf912;
}
blk_0c0bf912: {
    pc=0x0c0bf912u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf912u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bf914;
}
blk_0c0bf914: {
    pc=0x0c0bf914u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf914u) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf916u) != 0xe510u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0bf918u;
    r5 = 16;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bf9b8: {
    pc=0x0c0bf9b8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bf9b8u) != 0x31dcu) goto yield;
    r1 += r13;
    cycles -= 1;
    pc=0x0c0bf9bau; goto done;
}
blk_0c0bfa84: {
    pc=0x0c0bfa84u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfa84u) != 0x6390u) goto yield;
    r3 = (int32_t)(int8_t)READ_B(r9);
    cycles -= 1;
    goto blk_0c0bfa86;
}
blk_0c0bfa86: {
    pc=0x0c0bfa86u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfa86u) != 0x603eu) goto yield;
    r0 = (int32_t)(int8_t)r3;
    cycles -= 1;
    goto blk_0c0bfa88;
}
blk_0c0bfa88: {
    pc=0x0c0bfa88u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfa88u) != 0x8801u) goto yield;
    t = (r0 == 1);
    cycles -= 1;
    goto blk_0c0bfa8a;
}
blk_0c0bfa8a: {
    pc=0x0c0bfa8au;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfa8au) != 0x8d51u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfa8cu) != 0xe701u) goto yield;
    const int taken = (t) != 0;
    r7 = 1;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { goto blk_0c0bfb30; }
    pc=0x0c0bfa8eu; goto done;
}
blk_0c0bfb30: {
    pc=0x0c0bfb30u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfb30u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bfb32;
}
blk_0c0bfb32: {
    pc=0x0c0bfb32u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfb32u) != 0xdc2au) goto yield;
    if (!((uint32_t)(0x0c0bfbdc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bfbdc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bfbdc)!=0x0c1de160u)) goto yield;
    r12 = READ_L_PC(0x0c0bfbdc);
    cycles -= 1;
    goto blk_0c0bfb34;
}
blk_0c0bfb34: {
    pc=0x0c0bfb34u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfb34u) != 0x4c0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfb36u) != 0xe53cu) goto yield;
    const uint32_t target = r12;
    pr = 0x0c0bfb38u;
    r5 = 60;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bfcb6: {
    pc=0x0c0bfcb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfcb6u) != 0xd13eu) goto yield;
    if (!((uint32_t)(0x0c0bfdb0)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bfdb0)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bfdb0)!=0x0c1de160u)) goto yield;
    r1 = READ_L_PC(0x0c0bfdb0);
    cycles -= 1;
    goto blk_0c0bfcb8;
}
blk_0c0bfcb8: {
    pc=0x0c0bfcb8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfcb8u) != 0x26bbu) goto yield;
    r6 |= r11;
    cycles -= 1;
    goto blk_0c0bfcba;
}
blk_0c0bfcba: {
    pc=0x0c0bfcbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfcbau) != 0x2619u) goto yield;
    r6 &= r1;
    cycles -= 1;
    goto blk_0c0bfcbc;
}
blk_0c0bfcbc: {
    pc=0x0c0bfcbcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfcbcu) != 0x2362u) goto yield;
    WRITE_L(r3, r6);
    cycles -= 1;
    pc=0x0c0bfcbeu; goto done;
}
blk_0c0bfe52: {
    pc=0x0c0bfe52u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe52u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bfe54;
}
blk_0c0bfe54: {
    pc=0x0c0bfe54u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe54u) != 0x9b01u) goto yield;
    r11 = (int32_t)(int16_t)READ_W_PC(0x0c0bfe5a);
    cycles -= 1;
    goto blk_0c0bfe56;
}
blk_0c0bfe56: {
    pc=0x0c0bfe56u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe56u) != 0x0b23u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe58u) != 0x0009u) goto yield;
    const uint32_t target = r11 + 0x0c0bfe5au;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bfe5c: {
    pc=0x0c0bfe5cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe5cu) != 0xd90eu) goto yield;
    if (!((uint32_t)(0x0c0bfe98)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bfe98)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bfe98)!=0x0c1de160u)) goto yield;
    r9 = READ_L_PC(0x0c0bfe98);
    cycles -= 1;
    goto blk_0c0bfe5e;
}
blk_0c0bfe5e: {
    pc=0x0c0bfe5eu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe5eu) != 0x490bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe60u) != 0xe502u) goto yield;
    const uint32_t target = r9;
    pr = 0x0c0bfe62u;
    r5 = 2;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bfe72: {
    pc=0x0c0bfe72u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe72u) != 0x028cu) goto yield;
    r2 = (int32_t)(int8_t)READ_B(r0 + r8);
    cycles -= 1;
    goto blk_0c0bfe74;
}
blk_0c0bfe74: {
    pc=0x0c0bfe74u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe74u) != 0xe803u) goto yield;
    r8 = 3;
    cycles -= 1;
    goto blk_0c0bfe76;
}
blk_0c0bfe76: {
    pc=0x0c0bfe76u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe76u) != 0x3286u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r8);
    cycles -= 1;
    goto blk_0c0bfe78;
}
blk_0c0bfe78: {
    pc=0x0c0bfe78u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe78u) != 0x8937u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bfeeau; goto done; }
    goto blk_0c0bfe7a;
}
blk_0c0bfe7a: {
    pc=0x0c0bfe7au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfe7au) != 0xc708u) goto yield;
    r0 = 0x0c0bfe9c;
    cycles -= 1;
    pc=0x0c0bfe7cu; goto done;
}
blk_0c0bfeb0: {
    pc=0x0c0bfeb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfeb0u) != 0xdd48u) goto yield;
    if (!((uint32_t)(0x0c0bffd4)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bffd4)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bffd4)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bffd4);
    cycles -= 1;
    goto blk_0c0bfeb2;
}
blk_0c0bfeb2: {
    pc=0x0c0bfeb2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfeb2u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bfeb4;
}
blk_0c0bfeb4: {
    pc=0x0c0bfeb4u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfeb4u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bfeb6u) != 0xe578u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bfeb8u;
    r5 = 120;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bff00: {
    pc=0x0c0bff00u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff00u) != 0x9663u) goto yield;
    r6 = (int32_t)(int16_t)READ_W_PC(0x0c0bffca);
    cycles -= 1;
    goto blk_0c0bff02;
}
blk_0c0bff02: {
    pc=0x0c0bff02u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff02u) != 0x0c67u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r6 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bff04;
}
blk_0c0bff04: {
    pc=0x0c0bff04u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff04u) != 0xd834u) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c1de160u)) goto yield;
    r8 = READ_L_PC(0x0c0bffd8);
    cycles -= 1;
    goto blk_0c0bff06;
}
blk_0c0bff06: {
    pc=0x0c0bff06u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff06u) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bff08;
}
blk_0c0bff08: {
    pc=0x0c0bff08u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff08u) != 0x9462u) goto yield;
    r4 = (int32_t)(int16_t)READ_W_PC(0x0c0bffd0);
    cycles -= 1;
    goto blk_0c0bff0a;
}
blk_0c0bff0a: {
    pc=0x0c0bff0au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff0au) != 0x308cu) goto yield;
    r0 += r8;
    cycles -= 1;
    goto blk_0c0bff0c;
}
blk_0c0bff0c: {
    pc=0x0c0bff0cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff0cu) != 0x074cu) goto yield;
    r7 = (int32_t)(int8_t)READ_B(r0 + r4);
    cycles -= 1;
    goto blk_0c0bff0e;
}
blk_0c0bff0e: {
    pc=0x0c0bff0eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff0eu) != 0x925eu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bffce);
    cycles -= 1;
    goto blk_0c0bff10;
}
blk_0c0bff10: {
    pc=0x0c0bff10u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff10u) != 0x2778u) goto yield;
    t = (r7 & r7) == 0;
    cycles -= 1;
    goto blk_0c0bff12;
}
blk_0c0bff12: {
    pc=0x0c0bff12u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff12u) != 0x8914u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0bff3eu; goto done; }
    pc=0x0c0bff14u; goto done;
}
blk_0c0bff20: {
    pc=0x0c0bff20u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff20u) != 0xdd2eu) goto yield;
    if (!((uint32_t)(0x0c0bffdc)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bffdc)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bffdc)!=0x0c1de160u)) goto yield;
    r13 = READ_L_PC(0x0c0bffdc);
    cycles -= 1;
    goto blk_0c0bff22;
}
blk_0c0bff22: {
    pc=0x0c0bff22u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff22u) != 0x64c3u) goto yield;
    r4 = r12;
    cycles -= 1;
    goto blk_0c0bff24;
}
blk_0c0bff24: {
    pc=0x0c0bff24u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff24u) != 0x4d0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff26u) != 0xe510u) goto yield;
    const uint32_t target = r13;
    pr = 0x0c0bff28u;
    r5 = 16;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0bff90: {
    pc=0x0c0bff90u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff90u) != 0x921bu) goto yield;
    r2 = (int32_t)(int16_t)READ_W_PC(0x0c0bffca);
    cycles -= 1;
    goto blk_0c0bff92;
}
blk_0c0bff92: {
    pc=0x0c0bff92u;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff92u) != 0x0c27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r12);
    cycles -= 2;
    goto blk_0c0bff94;
}
blk_0c0bff94: {
    pc=0x0c0bff94u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff94u) != 0xd310u) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c002310u)) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c1d1346u)) goto yield;
    if (!((uint32_t)(0x0c0bffd8)!=0x0c1de160u)) goto yield;
    r3 = READ_L_PC(0x0c0bffd8);
    cycles -= 1;
    goto blk_0c0bff96;
}
blk_0c0bff96: {
    pc=0x0c0bff96u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff96u) != 0x071au) goto yield;
    r7 = macl;
    cycles -= 1;
    goto blk_0c0bff98;
}
blk_0c0bff98: {
    pc=0x0c0bff98u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff98u) != 0x373cu) goto yield;
    r7 += r3;
    cycles -= 1;
    goto blk_0c0bff9a;
}
blk_0c0bff9a: {
    pc=0x0c0bff9au;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff9au) != 0x9517u) goto yield;
    r5 = (int32_t)(int16_t)READ_W_PC(0x0c0bffcc);
    cycles -= 1;
    goto blk_0c0bff9c;
}
blk_0c0bff9c: {
    pc=0x0c0bff9cu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff9cu) != 0x6173u) goto yield;
    r1 = r7;
    cycles -= 1;
    goto blk_0c0bff9e;
}
blk_0c0bff9e: {
    pc=0x0c0bff9eu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bff9eu) != 0x315cu) goto yield;
    r1 += r5;
    cycles -= 1;
    goto blk_0c0bffa0;
}
blk_0c0bffa0: {
    pc=0x0c0bffa0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffa0u) != 0x7103u) goto yield;
    r1 += 3;
    cycles -= 1;
    goto blk_0c0bffa2;
}
blk_0c0bffa2: {
    pc=0x0c0bffa2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffa2u) != 0x6610u) goto yield;
    r6 = (int32_t)(int8_t)READ_B(r1);
    cycles -= 1;
    goto blk_0c0bffa4;
}
blk_0c0bffa4: {
    pc=0x0c0bffa4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffa4u) != 0x2668u) goto yield;
    t = (r6 & r6) == 0;
    cycles -= 1;
    goto blk_0c0bffa6;
}
blk_0c0bffa6: {
    pc=0x0c0bffa6u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffa6u) != 0x8fb5u) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffa8u) != 0x71fdu) goto yield;
    const int taken = (!t) != 0;
    r1 += -3;
    cycles -= 2 + (taken ? 1 : 0);
    if (taken) { pc=0x0c0bff14u; goto done; }
    goto blk_0c0bffaa;
}
blk_0c0bffaa: {
    pc=0x0c0bffaau;
    if (cycles < 2) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffaau) != 0x0b27u) goto yield;
    macl = (uint32_t)((uint64_t)(uint32_t)r2 * (uint64_t)(uint32_t)r11);
    cycles -= 2;
    goto blk_0c0bffac;
}
blk_0c0bffac: {
    pc=0x0c0bffacu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffacu) != 0x6c10u) goto yield;
    r12 = (int32_t)(int8_t)READ_B(r1);
    cycles -= 1;
    goto blk_0c0bffae;
}
blk_0c0bffae: {
    pc=0x0c0bffaeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffaeu) != 0x001au) goto yield;
    r0 = macl;
    cycles -= 1;
    goto blk_0c0bffb0;
}
blk_0c0bffb0: {
    pc=0x0c0bffb0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffb0u) != 0x303cu) goto yield;
    r0 += r3;
    cycles -= 1;
    goto blk_0c0bffb2;
}
blk_0c0bffb2: {
    pc=0x0c0bffb2u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffb2u) != 0x305cu) goto yield;
    r0 += r5;
    cycles -= 1;
    goto blk_0c0bffb4;
}
blk_0c0bffb4: {
    pc=0x0c0bffb4u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffb4u) != 0x7003u) goto yield;
    r0 += 3;
    cycles -= 1;
    goto blk_0c0bffb6;
}
blk_0c0bffb6: {
    pc=0x0c0bffb6u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffb6u) != 0x6d00u) goto yield;
    r13 = (int32_t)(int8_t)READ_B(r0);
    cycles -= 1;
    goto blk_0c0bffb8;
}
blk_0c0bffb8: {
    pc=0x0c0bffb8u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffb8u) != 0x64c7u) goto yield;
    r4 = ~r12;
    cycles -= 1;
    goto blk_0c0bffba;
}
blk_0c0bffba: {
    pc=0x0c0bffbau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffbau) != 0x24d9u) goto yield;
    r4 &= r13;
    cycles -= 1;
    goto blk_0c0bffbc;
}
blk_0c0bffbc: {
    pc=0x0c0bffbcu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffbcu) != 0x2040u) goto yield;
    WRITE_B(r0, (uint8_t)r4);
    cycles -= 1;
    goto blk_0c0bffbe;
}
blk_0c0bffbe: {
    pc=0x0c0bffbeu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffbeu) != 0x9006u) goto yield;
    r0 = (int32_t)(int16_t)READ_W_PC(0x0c0bffce);
    cycles -= 1;
    goto blk_0c0bffc0;
}
blk_0c0bffc0: {
    pc=0x0c0bffc0u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0bffc0u) != 0x0764u) goto yield;
    WRITE_B(r0 + r7, (uint8_t)r6);
    cycles -= 1;
    pc=0x0c0bffc2u; goto done;
}
blk_0c0c01f0: {
    pc=0x0c0c01f0u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0c01f0u) != 0x4b0bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0c01f2u) != 0x64c3u) goto yield;
    const uint32_t target = r11;
    pr = 0x0c0c01f4u;
    r4 = r12;
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0d4274: {
    pc=0x0c0d4274u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0d4274u) != 0x327cu) goto yield;
    r2 += r7;
    cycles -= 1;
    goto blk_0c0d4276;
}
blk_0c0d4276: {
    pc=0x0c0d4276u;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0d4276u) != 0x3236u) goto yield;
    t = ((uint32_t)r2 > (uint32_t)r3);
    cycles -= 1;
    goto blk_0c0d4278;
}
blk_0c0d4278: {
    pc=0x0c0d4278u;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0d4278u) != 0x89c7u) goto yield;
    const int taken = (t) != 0;
    cycles -= 1 + (taken ? 2 : 0);
    if (taken) { pc=0x0c0d420au; goto done; }
    pc=0x0c0d427au; goto done;
}
blk_0c0d428c: {
    pc=0x0c0d428cu;
    if (cycles < 3) goto yield;
    if (mmpork_hot_ext_op(0x0c0d428cu) != 0x480bu) goto yield;
    if (mmpork_hot_ext_op(0x0c0d428eu) != 0x0009u) goto yield;
    const uint32_t target = r8;
    pr = 0x0c0d4290u;
    ; /* nop */
    cycles -= 3;
    pc = target; goto done;
}
blk_0c0dc6aa: {
    pc=0x0c0dc6aau;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0dc6aau) != 0x6ef3u) goto yield;
    r14 = r15;
    cycles -= 1;
    pc=0x0c0dc6acu; goto done;
}
blk_0c0dc6be: {
    pc=0x0c0dc6beu;
    if (cycles < 1) goto yield;
    if (mmpork_hot_ext_op(0x0c0dc6beu) != 0x0029u) goto yield;
    r0 = t;
    cycles -= 1;
    pc=0x0c0dc6c0u; goto done;
}
yield: yielded = 1;
done:
    vm->r[0]=r0; vm->r[1]=r1; vm->r[2]=r2; vm->r[3]=r3; vm->r[4]=r4; vm->r[5]=r5; vm->r[6]=r6; vm->r[7]=r7; vm->r[8]=r8; vm->r[9]=r9; vm->r[10]=r10; vm->r[11]=r11; vm->r[12]=r12; vm->r[13]=r13; vm->r[14]=r14; vm->r[15]=r15;
    vm->pr=pr; vm->sr=sr; vm->gbr=gbr; vm->vbr=vbr; vm->mach=mach; vm->macl=macl; vm->t=t;
    vm->pc=pc; vm->cycles=cycles; vm->exit_code=yielded;
}

void sh3_register_mmpork_hot_blocks_ext(void) {
    if (!g_ram_blocks[0x3cf81u]) g_ram_blocks[0x3cf81u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cf83u]) g_ram_blocks[0x3cf83u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cf9eu]) g_ram_blocks[0x3cf9eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfa8u]) g_ram_blocks[0x3cfa8u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfa9u]) g_ram_blocks[0x3cfa9u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfaau]) g_ram_blocks[0x3cfaau] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfabu]) g_ram_blocks[0x3cfabu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfacu]) g_ram_blocks[0x3cfacu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfadu]) g_ram_blocks[0x3cfadu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfaeu]) g_ram_blocks[0x3cfaeu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfafu]) g_ram_blocks[0x3cfafu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb0u]) g_ram_blocks[0x3cfb0u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb1u]) g_ram_blocks[0x3cfb1u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb2u]) g_ram_blocks[0x3cfb2u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb3u]) g_ram_blocks[0x3cfb3u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb4u]) g_ram_blocks[0x3cfb4u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb5u]) g_ram_blocks[0x3cfb5u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb6u]) g_ram_blocks[0x3cfb6u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb7u]) g_ram_blocks[0x3cfb7u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb8u]) g_ram_blocks[0x3cfb8u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfb9u]) g_ram_blocks[0x3cfb9u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbau]) g_ram_blocks[0x3cfbau] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbbu]) g_ram_blocks[0x3cfbbu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbcu]) g_ram_blocks[0x3cfbcu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbdu]) g_ram_blocks[0x3cfbdu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbeu]) g_ram_blocks[0x3cfbeu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfbfu]) g_ram_blocks[0x3cfbfu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc0u]) g_ram_blocks[0x3cfc0u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc1u]) g_ram_blocks[0x3cfc1u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc2u]) g_ram_blocks[0x3cfc2u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc3u]) g_ram_blocks[0x3cfc3u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc4u]) g_ram_blocks[0x3cfc4u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc5u]) g_ram_blocks[0x3cfc5u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc6u]) g_ram_blocks[0x3cfc6u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3cfc7u]) g_ram_blocks[0x3cfc7u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d119u]) g_ram_blocks[0x3d119u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d13eu]) g_ram_blocks[0x3d13eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d18bu]) g_ram_blocks[0x3d18bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d191u]) g_ram_blocks[0x3d191u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9dau]) g_ram_blocks[0x3d9dau] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9dbu]) g_ram_blocks[0x3d9dbu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9dcu]) g_ram_blocks[0x3d9dcu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9ddu]) g_ram_blocks[0x3d9ddu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9deu]) g_ram_blocks[0x3d9deu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9dfu]) g_ram_blocks[0x3d9dfu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e0u]) g_ram_blocks[0x3d9e0u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e1u]) g_ram_blocks[0x3d9e1u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e2u]) g_ram_blocks[0x3d9e2u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e3u]) g_ram_blocks[0x3d9e3u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e4u]) g_ram_blocks[0x3d9e4u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e5u]) g_ram_blocks[0x3d9e5u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e6u]) g_ram_blocks[0x3d9e6u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e7u]) g_ram_blocks[0x3d9e7u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e8u]) g_ram_blocks[0x3d9e8u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9e9u]) g_ram_blocks[0x3d9e9u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9eau]) g_ram_blocks[0x3d9eau] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9ebu]) g_ram_blocks[0x3d9ebu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3d9ecu]) g_ram_blocks[0x3d9ecu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0au]) g_ram_blocks[0x3da0au] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0bu]) g_ram_blocks[0x3da0bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0cu]) g_ram_blocks[0x3da0cu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0du]) g_ram_blocks[0x3da0du] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0eu]) g_ram_blocks[0x3da0eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da0fu]) g_ram_blocks[0x3da0fu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da10u]) g_ram_blocks[0x3da10u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da11u]) g_ram_blocks[0x3da11u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da12u]) g_ram_blocks[0x3da12u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da13u]) g_ram_blocks[0x3da13u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da14u]) g_ram_blocks[0x3da14u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da15u]) g_ram_blocks[0x3da15u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da16u]) g_ram_blocks[0x3da16u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da17u]) g_ram_blocks[0x3da17u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da18u]) g_ram_blocks[0x3da18u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da19u]) g_ram_blocks[0x3da19u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1au]) g_ram_blocks[0x3da1au] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1bu]) g_ram_blocks[0x3da1bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1cu]) g_ram_blocks[0x3da1cu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1du]) g_ram_blocks[0x3da1du] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1eu]) g_ram_blocks[0x3da1eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da1fu]) g_ram_blocks[0x3da1fu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da20u]) g_ram_blocks[0x3da20u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da21u]) g_ram_blocks[0x3da21u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da22u]) g_ram_blocks[0x3da22u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da23u]) g_ram_blocks[0x3da23u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da24u]) g_ram_blocks[0x3da24u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da25u]) g_ram_blocks[0x3da25u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da45u]) g_ram_blocks[0x3da45u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da46u]) g_ram_blocks[0x3da46u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da47u]) g_ram_blocks[0x3da47u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da48u]) g_ram_blocks[0x3da48u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da49u]) g_ram_blocks[0x3da49u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4au]) g_ram_blocks[0x3da4au] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4bu]) g_ram_blocks[0x3da4bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4cu]) g_ram_blocks[0x3da4cu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4du]) g_ram_blocks[0x3da4du] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4eu]) g_ram_blocks[0x3da4eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da4fu]) g_ram_blocks[0x3da4fu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da51u]) g_ram_blocks[0x3da51u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da52u]) g_ram_blocks[0x3da52u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da53u]) g_ram_blocks[0x3da53u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da54u]) g_ram_blocks[0x3da54u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da55u]) g_ram_blocks[0x3da55u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da56u]) g_ram_blocks[0x3da56u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da57u]) g_ram_blocks[0x3da57u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da58u]) g_ram_blocks[0x3da58u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da59u]) g_ram_blocks[0x3da59u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5au]) g_ram_blocks[0x3da5au] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5bu]) g_ram_blocks[0x3da5bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5cu]) g_ram_blocks[0x3da5cu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5du]) g_ram_blocks[0x3da5du] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5eu]) g_ram_blocks[0x3da5eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da5fu]) g_ram_blocks[0x3da5fu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da60u]) g_ram_blocks[0x3da60u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da61u]) g_ram_blocks[0x3da61u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da62u]) g_ram_blocks[0x3da62u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da63u]) g_ram_blocks[0x3da63u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da65u]) g_ram_blocks[0x3da65u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da66u]) g_ram_blocks[0x3da66u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da67u]) g_ram_blocks[0x3da67u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da68u]) g_ram_blocks[0x3da68u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da69u]) g_ram_blocks[0x3da69u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6au]) g_ram_blocks[0x3da6au] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6bu]) g_ram_blocks[0x3da6bu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6cu]) g_ram_blocks[0x3da6cu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6du]) g_ram_blocks[0x3da6du] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6eu]) g_ram_blocks[0x3da6eu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da6fu]) g_ram_blocks[0x3da6fu] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da70u]) g_ram_blocks[0x3da70u] = mmpork_hot_ext_0c079f02;
    if (!g_ram_blocks[0x3da71u]) g_ram_blocks[0x3da71u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da72u]) g_ram_blocks[0x3da72u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da73u]) g_ram_blocks[0x3da73u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da74u]) g_ram_blocks[0x3da74u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da75u]) g_ram_blocks[0x3da75u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da76u]) g_ram_blocks[0x3da76u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da77u]) g_ram_blocks[0x3da77u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da78u]) g_ram_blocks[0x3da78u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da79u]) g_ram_blocks[0x3da79u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7au]) g_ram_blocks[0x3da7au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7bu]) g_ram_blocks[0x3da7bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7cu]) g_ram_blocks[0x3da7cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7du]) g_ram_blocks[0x3da7du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7eu]) g_ram_blocks[0x3da7eu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da7fu]) g_ram_blocks[0x3da7fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da80u]) g_ram_blocks[0x3da80u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da81u]) g_ram_blocks[0x3da81u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da82u]) g_ram_blocks[0x3da82u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da83u]) g_ram_blocks[0x3da83u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da84u]) g_ram_blocks[0x3da84u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da85u]) g_ram_blocks[0x3da85u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da86u]) g_ram_blocks[0x3da86u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da87u]) g_ram_blocks[0x3da87u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da88u]) g_ram_blocks[0x3da88u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da89u]) g_ram_blocks[0x3da89u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8au]) g_ram_blocks[0x3da8au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8bu]) g_ram_blocks[0x3da8bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8cu]) g_ram_blocks[0x3da8cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8du]) g_ram_blocks[0x3da8du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8eu]) g_ram_blocks[0x3da8eu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da8fu]) g_ram_blocks[0x3da8fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da90u]) g_ram_blocks[0x3da90u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da91u]) g_ram_blocks[0x3da91u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da92u]) g_ram_blocks[0x3da92u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da93u]) g_ram_blocks[0x3da93u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da94u]) g_ram_blocks[0x3da94u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da95u]) g_ram_blocks[0x3da95u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da96u]) g_ram_blocks[0x3da96u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da97u]) g_ram_blocks[0x3da97u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da98u]) g_ram_blocks[0x3da98u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da99u]) g_ram_blocks[0x3da99u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9au]) g_ram_blocks[0x3da9au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9bu]) g_ram_blocks[0x3da9bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9cu]) g_ram_blocks[0x3da9cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9du]) g_ram_blocks[0x3da9du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9eu]) g_ram_blocks[0x3da9eu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3da9fu]) g_ram_blocks[0x3da9fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa0u]) g_ram_blocks[0x3daa0u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa1u]) g_ram_blocks[0x3daa1u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa2u]) g_ram_blocks[0x3daa2u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa3u]) g_ram_blocks[0x3daa3u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa4u]) g_ram_blocks[0x3daa4u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa5u]) g_ram_blocks[0x3daa5u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa6u]) g_ram_blocks[0x3daa6u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa7u]) g_ram_blocks[0x3daa7u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa8u]) g_ram_blocks[0x3daa8u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daa9u]) g_ram_blocks[0x3daa9u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daaau]) g_ram_blocks[0x3daaau] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daabu]) g_ram_blocks[0x3daabu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daacu]) g_ram_blocks[0x3daacu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daadu]) g_ram_blocks[0x3daadu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daaeu]) g_ram_blocks[0x3daaeu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3daafu]) g_ram_blocks[0x3daafu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab0u]) g_ram_blocks[0x3dab0u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab1u]) g_ram_blocks[0x3dab1u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab2u]) g_ram_blocks[0x3dab2u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab3u]) g_ram_blocks[0x3dab3u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab4u]) g_ram_blocks[0x3dab4u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab5u]) g_ram_blocks[0x3dab5u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab6u]) g_ram_blocks[0x3dab6u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab7u]) g_ram_blocks[0x3dab7u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab8u]) g_ram_blocks[0x3dab8u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dab9u]) g_ram_blocks[0x3dab9u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dabau]) g_ram_blocks[0x3dabau] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dabbu]) g_ram_blocks[0x3dabbu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dabcu]) g_ram_blocks[0x3dabcu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dabdu]) g_ram_blocks[0x3dabdu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dabfu]) g_ram_blocks[0x3dabfu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dac1u]) g_ram_blocks[0x3dac1u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dac2u]) g_ram_blocks[0x3dac2u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dac3u]) g_ram_blocks[0x3dac3u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dac5u]) g_ram_blocks[0x3dac5u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3dac6u]) g_ram_blocks[0x3dac6u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db10u]) g_ram_blocks[0x3db10u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db11u]) g_ram_blocks[0x3db11u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db12u]) g_ram_blocks[0x3db12u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db13u]) g_ram_blocks[0x3db13u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db14u]) g_ram_blocks[0x3db14u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db15u]) g_ram_blocks[0x3db15u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db16u]) g_ram_blocks[0x3db16u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db17u]) g_ram_blocks[0x3db17u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db18u]) g_ram_blocks[0x3db18u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db19u]) g_ram_blocks[0x3db19u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1au]) g_ram_blocks[0x3db1au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1bu]) g_ram_blocks[0x3db1bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1cu]) g_ram_blocks[0x3db1cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1du]) g_ram_blocks[0x3db1du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1eu]) g_ram_blocks[0x3db1eu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db1fu]) g_ram_blocks[0x3db1fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db20u]) g_ram_blocks[0x3db20u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db21u]) g_ram_blocks[0x3db21u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db22u]) g_ram_blocks[0x3db22u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db23u]) g_ram_blocks[0x3db23u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db24u]) g_ram_blocks[0x3db24u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db25u]) g_ram_blocks[0x3db25u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db26u]) g_ram_blocks[0x3db26u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db27u]) g_ram_blocks[0x3db27u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db28u]) g_ram_blocks[0x3db28u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db29u]) g_ram_blocks[0x3db29u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db2au]) g_ram_blocks[0x3db2au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db2bu]) g_ram_blocks[0x3db2bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db2cu]) g_ram_blocks[0x3db2cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db2du]) g_ram_blocks[0x3db2du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db2fu]) g_ram_blocks[0x3db2fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db30u]) g_ram_blocks[0x3db30u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db33u]) g_ram_blocks[0x3db33u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db34u]) g_ram_blocks[0x3db34u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db38u]) g_ram_blocks[0x3db38u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db39u]) g_ram_blocks[0x3db39u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3au]) g_ram_blocks[0x3db3au] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3bu]) g_ram_blocks[0x3db3bu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3cu]) g_ram_blocks[0x3db3cu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3du]) g_ram_blocks[0x3db3du] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3eu]) g_ram_blocks[0x3db3eu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db3fu]) g_ram_blocks[0x3db3fu] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db40u]) g_ram_blocks[0x3db40u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db41u]) g_ram_blocks[0x3db41u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db42u]) g_ram_blocks[0x3db42u] = mmpork_hot_ext_0c07b4e2;
    if (!g_ram_blocks[0x3db43u]) g_ram_blocks[0x3db43u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db44u]) g_ram_blocks[0x3db44u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db45u]) g_ram_blocks[0x3db45u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db46u]) g_ram_blocks[0x3db46u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db47u]) g_ram_blocks[0x3db47u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db48u]) g_ram_blocks[0x3db48u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db49u]) g_ram_blocks[0x3db49u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4au]) g_ram_blocks[0x3db4au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4bu]) g_ram_blocks[0x3db4bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4cu]) g_ram_blocks[0x3db4cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4du]) g_ram_blocks[0x3db4du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4eu]) g_ram_blocks[0x3db4eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db4fu]) g_ram_blocks[0x3db4fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db58u]) g_ram_blocks[0x3db58u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db59u]) g_ram_blocks[0x3db59u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5au]) g_ram_blocks[0x3db5au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5bu]) g_ram_blocks[0x3db5bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5cu]) g_ram_blocks[0x3db5cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5du]) g_ram_blocks[0x3db5du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5eu]) g_ram_blocks[0x3db5eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db5fu]) g_ram_blocks[0x3db5fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db60u]) g_ram_blocks[0x3db60u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db61u]) g_ram_blocks[0x3db61u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db62u]) g_ram_blocks[0x3db62u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db63u]) g_ram_blocks[0x3db63u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db64u]) g_ram_blocks[0x3db64u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db65u]) g_ram_blocks[0x3db65u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db66u]) g_ram_blocks[0x3db66u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db67u]) g_ram_blocks[0x3db67u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db68u]) g_ram_blocks[0x3db68u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db69u]) g_ram_blocks[0x3db69u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6au]) g_ram_blocks[0x3db6au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6bu]) g_ram_blocks[0x3db6bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6cu]) g_ram_blocks[0x3db6cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6du]) g_ram_blocks[0x3db6du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6eu]) g_ram_blocks[0x3db6eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db6fu]) g_ram_blocks[0x3db6fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db70u]) g_ram_blocks[0x3db70u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db71u]) g_ram_blocks[0x3db71u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db72u]) g_ram_blocks[0x3db72u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db73u]) g_ram_blocks[0x3db73u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db74u]) g_ram_blocks[0x3db74u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db75u]) g_ram_blocks[0x3db75u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db76u]) g_ram_blocks[0x3db76u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db77u]) g_ram_blocks[0x3db77u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db80u]) g_ram_blocks[0x3db80u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db81u]) g_ram_blocks[0x3db81u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db82u]) g_ram_blocks[0x3db82u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db83u]) g_ram_blocks[0x3db83u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db84u]) g_ram_blocks[0x3db84u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db85u]) g_ram_blocks[0x3db85u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db86u]) g_ram_blocks[0x3db86u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db87u]) g_ram_blocks[0x3db87u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db88u]) g_ram_blocks[0x3db88u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db89u]) g_ram_blocks[0x3db89u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8au]) g_ram_blocks[0x3db8au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8bu]) g_ram_blocks[0x3db8bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8cu]) g_ram_blocks[0x3db8cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8du]) g_ram_blocks[0x3db8du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8eu]) g_ram_blocks[0x3db8eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db8fu]) g_ram_blocks[0x3db8fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db90u]) g_ram_blocks[0x3db90u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db91u]) g_ram_blocks[0x3db91u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db92u]) g_ram_blocks[0x3db92u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db93u]) g_ram_blocks[0x3db93u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db94u]) g_ram_blocks[0x3db94u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db95u]) g_ram_blocks[0x3db95u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x3db96u]) g_ram_blocks[0x3db96u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x4557au]) g_ram_blocks[0x4557au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x456a6u]) g_ram_blocks[0x456a6u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x456a7u]) g_ram_blocks[0x456a7u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x456a8u]) g_ram_blocks[0x456a8u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f6du]) g_ram_blocks[0x45f6du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f6eu]) g_ram_blocks[0x45f6eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f6fu]) g_ram_blocks[0x45f6fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f70u]) g_ram_blocks[0x45f70u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f71u]) g_ram_blocks[0x45f71u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f72u]) g_ram_blocks[0x45f72u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f73u]) g_ram_blocks[0x45f73u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f74u]) g_ram_blocks[0x45f74u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f78u]) g_ram_blocks[0x45f78u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f79u]) g_ram_blocks[0x45f79u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7au]) g_ram_blocks[0x45f7au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7bu]) g_ram_blocks[0x45f7bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7cu]) g_ram_blocks[0x45f7cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7du]) g_ram_blocks[0x45f7du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7eu]) g_ram_blocks[0x45f7eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f7fu]) g_ram_blocks[0x45f7fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f80u]) g_ram_blocks[0x45f80u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f81u]) g_ram_blocks[0x45f81u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f82u]) g_ram_blocks[0x45f82u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f83u]) g_ram_blocks[0x45f83u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f84u]) g_ram_blocks[0x45f84u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f85u]) g_ram_blocks[0x45f85u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f86u]) g_ram_blocks[0x45f86u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f87u]) g_ram_blocks[0x45f87u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f88u]) g_ram_blocks[0x45f88u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f89u]) g_ram_blocks[0x45f89u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8au]) g_ram_blocks[0x45f8au] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8bu]) g_ram_blocks[0x45f8bu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8cu]) g_ram_blocks[0x45f8cu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8du]) g_ram_blocks[0x45f8du] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8eu]) g_ram_blocks[0x45f8eu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f8fu]) g_ram_blocks[0x45f8fu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f90u]) g_ram_blocks[0x45f90u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f91u]) g_ram_blocks[0x45f91u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45f92u]) g_ram_blocks[0x45f92u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fbdu]) g_ram_blocks[0x45fbdu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fbeu]) g_ram_blocks[0x45fbeu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fbfu]) g_ram_blocks[0x45fbfu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fc0u]) g_ram_blocks[0x45fc0u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fc1u]) g_ram_blocks[0x45fc1u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fcau]) g_ram_blocks[0x45fcau] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fcbu]) g_ram_blocks[0x45fcbu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fccu]) g_ram_blocks[0x45fccu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fcdu]) g_ram_blocks[0x45fcdu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fceu]) g_ram_blocks[0x45fceu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fcfu]) g_ram_blocks[0x45fcfu] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd0u]) g_ram_blocks[0x45fd0u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd1u]) g_ram_blocks[0x45fd1u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd2u]) g_ram_blocks[0x45fd2u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd3u]) g_ram_blocks[0x45fd3u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd4u]) g_ram_blocks[0x45fd4u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd5u]) g_ram_blocks[0x45fd5u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd6u]) g_ram_blocks[0x45fd6u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd7u]) g_ram_blocks[0x45fd7u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd8u]) g_ram_blocks[0x45fd8u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fd9u]) g_ram_blocks[0x45fd9u] = mmpork_hot_ext_0c07b686;
    if (!g_ram_blocks[0x45fdau]) g_ram_blocks[0x45fdau] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x45fdbu]) g_ram_blocks[0x45fdbu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x45fdcu]) g_ram_blocks[0x45fdcu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x45fddu]) g_ram_blocks[0x45fddu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x45fdeu]) g_ram_blocks[0x45fdeu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x46053u]) g_ram_blocks[0x46053u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x46054u]) g_ram_blocks[0x46054u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x46055u]) g_ram_blocks[0x46055u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x46899u]) g_ram_blocks[0x46899u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47378u]) g_ram_blocks[0x47378u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47379u]) g_ram_blocks[0x47379u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4737au]) g_ram_blocks[0x4737au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47399u]) g_ram_blocks[0x47399u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473f8u]) g_ram_blocks[0x473f8u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473f9u]) g_ram_blocks[0x473f9u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473fau]) g_ram_blocks[0x473fau] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473fbu]) g_ram_blocks[0x473fbu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473fcu]) g_ram_blocks[0x473fcu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473fdu]) g_ram_blocks[0x473fdu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473feu]) g_ram_blocks[0x473feu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x473ffu]) g_ram_blocks[0x473ffu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47400u]) g_ram_blocks[0x47400u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47401u]) g_ram_blocks[0x47401u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47402u]) g_ram_blocks[0x47402u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47403u]) g_ram_blocks[0x47403u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47404u]) g_ram_blocks[0x47404u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47405u]) g_ram_blocks[0x47405u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47406u]) g_ram_blocks[0x47406u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47407u]) g_ram_blocks[0x47407u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47408u]) g_ram_blocks[0x47408u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47409u]) g_ram_blocks[0x47409u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4740au]) g_ram_blocks[0x4740au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4740bu]) g_ram_blocks[0x4740bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4740cu]) g_ram_blocks[0x4740cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4740du]) g_ram_blocks[0x4740du] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4740eu]) g_ram_blocks[0x4740eu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47429u]) g_ram_blocks[0x47429u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742au]) g_ram_blocks[0x4742au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742bu]) g_ram_blocks[0x4742bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742cu]) g_ram_blocks[0x4742cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742du]) g_ram_blocks[0x4742du] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742eu]) g_ram_blocks[0x4742eu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4742fu]) g_ram_blocks[0x4742fu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47430u]) g_ram_blocks[0x47430u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47431u]) g_ram_blocks[0x47431u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47432u]) g_ram_blocks[0x47432u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47433u]) g_ram_blocks[0x47433u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x47435u]) g_ram_blocks[0x47435u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474b3u]) g_ram_blocks[0x474b3u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474b4u]) g_ram_blocks[0x474b4u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474b5u]) g_ram_blocks[0x474b5u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474b6u]) g_ram_blocks[0x474b6u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474b7u]) g_ram_blocks[0x474b7u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474cau]) g_ram_blocks[0x474cau] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474cbu]) g_ram_blocks[0x474cbu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x474ebu]) g_ram_blocks[0x474ebu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e4u]) g_ram_blocks[0x4a3e4u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e5u]) g_ram_blocks[0x4a3e5u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e6u]) g_ram_blocks[0x4a3e6u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e7u]) g_ram_blocks[0x4a3e7u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e8u]) g_ram_blocks[0x4a3e8u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3e9u]) g_ram_blocks[0x4a3e9u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a3fdu]) g_ram_blocks[0x4a3fdu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a428u]) g_ram_blocks[0x4a428u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a429u]) g_ram_blocks[0x4a429u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42au]) g_ram_blocks[0x4a42au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42bu]) g_ram_blocks[0x4a42bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42cu]) g_ram_blocks[0x4a42cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42du]) g_ram_blocks[0x4a42du] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42eu]) g_ram_blocks[0x4a42eu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a42fu]) g_ram_blocks[0x4a42fu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a430u]) g_ram_blocks[0x4a430u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a431u]) g_ram_blocks[0x4a431u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a432u]) g_ram_blocks[0x4a432u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a433u]) g_ram_blocks[0x4a433u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a434u]) g_ram_blocks[0x4a434u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a435u]) g_ram_blocks[0x4a435u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a438u]) g_ram_blocks[0x4a438u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a439u]) g_ram_blocks[0x4a439u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43au]) g_ram_blocks[0x4a43au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43bu]) g_ram_blocks[0x4a43bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43cu]) g_ram_blocks[0x4a43cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43du]) g_ram_blocks[0x4a43du] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43eu]) g_ram_blocks[0x4a43eu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a43fu]) g_ram_blocks[0x4a43fu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a440u]) g_ram_blocks[0x4a440u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a441u]) g_ram_blocks[0x4a441u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a442u]) g_ram_blocks[0x4a442u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a444u]) g_ram_blocks[0x4a444u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a448u]) g_ram_blocks[0x4a448u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a449u]) g_ram_blocks[0x4a449u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44au]) g_ram_blocks[0x4a44au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44bu]) g_ram_blocks[0x4a44bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44cu]) g_ram_blocks[0x4a44cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44du]) g_ram_blocks[0x4a44du] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44eu]) g_ram_blocks[0x4a44eu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a44fu]) g_ram_blocks[0x4a44fu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a450u]) g_ram_blocks[0x4a450u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a451u]) g_ram_blocks[0x4a451u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a452u]) g_ram_blocks[0x4a452u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a453u]) g_ram_blocks[0x4a453u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a454u]) g_ram_blocks[0x4a454u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a455u]) g_ram_blocks[0x4a455u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a456u]) g_ram_blocks[0x4a456u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a457u]) g_ram_blocks[0x4a457u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a458u]) g_ram_blocks[0x4a458u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a460u]) g_ram_blocks[0x4a460u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a461u]) g_ram_blocks[0x4a461u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a462u]) g_ram_blocks[0x4a462u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a463u]) g_ram_blocks[0x4a463u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a464u]) g_ram_blocks[0x4a464u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a465u]) g_ram_blocks[0x4a465u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a466u]) g_ram_blocks[0x4a466u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a467u]) g_ram_blocks[0x4a467u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a468u]) g_ram_blocks[0x4a468u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a469u]) g_ram_blocks[0x4a469u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a46au]) g_ram_blocks[0x4a46au] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a46bu]) g_ram_blocks[0x4a46bu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a46cu]) g_ram_blocks[0x4a46cu] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a470u]) g_ram_blocks[0x4a470u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a471u]) g_ram_blocks[0x4a471u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a472u]) g_ram_blocks[0x4a472u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a473u]) g_ram_blocks[0x4a473u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a474u]) g_ram_blocks[0x4a474u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a475u]) g_ram_blocks[0x4a475u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a476u]) g_ram_blocks[0x4a476u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a477u]) g_ram_blocks[0x4a477u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a478u]) g_ram_blocks[0x4a478u] = mmpork_hot_ext_0c08bfb4;
    if (!g_ram_blocks[0x4a479u]) g_ram_blocks[0x4a479u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a47au]) g_ram_blocks[0x4a47au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a47bu]) g_ram_blocks[0x4a47bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a47cu]) g_ram_blocks[0x4a47cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a47du]) g_ram_blocks[0x4a47du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a47eu]) g_ram_blocks[0x4a47eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a49cu]) g_ram_blocks[0x4a49cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a49du]) g_ram_blocks[0x4a49du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a49eu]) g_ram_blocks[0x4a49eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a49fu]) g_ram_blocks[0x4a49fu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4a0u]) g_ram_blocks[0x4a4a0u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4a1u]) g_ram_blocks[0x4a4a1u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4a2u]) g_ram_blocks[0x4a4a2u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b2u]) g_ram_blocks[0x4a4b2u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b3u]) g_ram_blocks[0x4a4b3u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b4u]) g_ram_blocks[0x4a4b4u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b5u]) g_ram_blocks[0x4a4b5u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b7u]) g_ram_blocks[0x4a4b7u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b8u]) g_ram_blocks[0x4a4b8u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4b9u]) g_ram_blocks[0x4a4b9u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4bau]) g_ram_blocks[0x4a4bau] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4bbu]) g_ram_blocks[0x4a4bbu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4bcu]) g_ram_blocks[0x4a4bcu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4bdu]) g_ram_blocks[0x4a4bdu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4beu]) g_ram_blocks[0x4a4beu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4c0u]) g_ram_blocks[0x4a4c0u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4c1u]) g_ram_blocks[0x4a4c1u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4c2u]) g_ram_blocks[0x4a4c2u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4c3u]) g_ram_blocks[0x4a4c3u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4c8u]) g_ram_blocks[0x4a4c8u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4f8u]) g_ram_blocks[0x4a4f8u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4f9u]) g_ram_blocks[0x4a4f9u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4fau]) g_ram_blocks[0x4a4fau] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4fbu]) g_ram_blocks[0x4a4fbu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4fcu]) g_ram_blocks[0x4a4fcu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4fdu]) g_ram_blocks[0x4a4fdu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4feu]) g_ram_blocks[0x4a4feu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a4ffu]) g_ram_blocks[0x4a4ffu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a500u]) g_ram_blocks[0x4a500u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a508u]) g_ram_blocks[0x4a508u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a509u]) g_ram_blocks[0x4a509u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50au]) g_ram_blocks[0x4a50au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50bu]) g_ram_blocks[0x4a50bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50cu]) g_ram_blocks[0x4a50cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50du]) g_ram_blocks[0x4a50du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50eu]) g_ram_blocks[0x4a50eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a50fu]) g_ram_blocks[0x4a50fu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a510u]) g_ram_blocks[0x4a510u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a518u]) g_ram_blocks[0x4a518u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a519u]) g_ram_blocks[0x4a519u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51au]) g_ram_blocks[0x4a51au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51bu]) g_ram_blocks[0x4a51bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51cu]) g_ram_blocks[0x4a51cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51du]) g_ram_blocks[0x4a51du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51eu]) g_ram_blocks[0x4a51eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a51fu]) g_ram_blocks[0x4a51fu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a520u]) g_ram_blocks[0x4a520u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8d5u]) g_ram_blocks[0x4a8d5u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8d6u]) g_ram_blocks[0x4a8d6u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8d7u]) g_ram_blocks[0x4a8d7u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8d8u]) g_ram_blocks[0x4a8d8u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8d9u]) g_ram_blocks[0x4a8d9u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8dau]) g_ram_blocks[0x4a8dau] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8dbu]) g_ram_blocks[0x4a8dbu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8dcu]) g_ram_blocks[0x4a8dcu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8ddu]) g_ram_blocks[0x4a8ddu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8deu]) g_ram_blocks[0x4a8deu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8dfu]) g_ram_blocks[0x4a8dfu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e0u]) g_ram_blocks[0x4a8e0u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e1u]) g_ram_blocks[0x4a8e1u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e2u]) g_ram_blocks[0x4a8e2u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e3u]) g_ram_blocks[0x4a8e3u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e4u]) g_ram_blocks[0x4a8e4u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e5u]) g_ram_blocks[0x4a8e5u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e6u]) g_ram_blocks[0x4a8e6u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e7u]) g_ram_blocks[0x4a8e7u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8e9u]) g_ram_blocks[0x4a8e9u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8eau]) g_ram_blocks[0x4a8eau] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8f8u]) g_ram_blocks[0x4a8f8u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8f9u]) g_ram_blocks[0x4a8f9u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8fau]) g_ram_blocks[0x4a8fau] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8fbu]) g_ram_blocks[0x4a8fbu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8fcu]) g_ram_blocks[0x4a8fcu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8fdu]) g_ram_blocks[0x4a8fdu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8feu]) g_ram_blocks[0x4a8feu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a8ffu]) g_ram_blocks[0x4a8ffu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a900u]) g_ram_blocks[0x4a900u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a901u]) g_ram_blocks[0x4a901u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a908u]) g_ram_blocks[0x4a908u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a909u]) g_ram_blocks[0x4a909u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a90au]) g_ram_blocks[0x4a90au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a90bu]) g_ram_blocks[0x4a90bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92au]) g_ram_blocks[0x4a92au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92bu]) g_ram_blocks[0x4a92bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92cu]) g_ram_blocks[0x4a92cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92du]) g_ram_blocks[0x4a92du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92eu]) g_ram_blocks[0x4a92eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a92fu]) g_ram_blocks[0x4a92fu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a930u]) g_ram_blocks[0x4a930u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a931u]) g_ram_blocks[0x4a931u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a932u]) g_ram_blocks[0x4a932u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a933u]) g_ram_blocks[0x4a933u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a934u]) g_ram_blocks[0x4a934u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a936u]) g_ram_blocks[0x4a936u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a937u]) g_ram_blocks[0x4a937u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a938u]) g_ram_blocks[0x4a938u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a939u]) g_ram_blocks[0x4a939u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93au]) g_ram_blocks[0x4a93au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93bu]) g_ram_blocks[0x4a93bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93cu]) g_ram_blocks[0x4a93cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93du]) g_ram_blocks[0x4a93du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93eu]) g_ram_blocks[0x4a93eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a93fu]) g_ram_blocks[0x4a93fu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a940u]) g_ram_blocks[0x4a940u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a941u]) g_ram_blocks[0x4a941u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a942u]) g_ram_blocks[0x4a942u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a943u]) g_ram_blocks[0x4a943u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a944u]) g_ram_blocks[0x4a944u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a945u]) g_ram_blocks[0x4a945u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a946u]) g_ram_blocks[0x4a946u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a947u]) g_ram_blocks[0x4a947u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a948u]) g_ram_blocks[0x4a948u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a949u]) g_ram_blocks[0x4a949u] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a94au]) g_ram_blocks[0x4a94au] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a94bu]) g_ram_blocks[0x4a94bu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a94cu]) g_ram_blocks[0x4a94cu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a94du]) g_ram_blocks[0x4a94du] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a94eu]) g_ram_blocks[0x4a94eu] = mmpork_hot_ext_0c0948f2;
    if (!g_ram_blocks[0x4a97au]) g_ram_blocks[0x4a97au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4a97bu]) g_ram_blocks[0x4a97bu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4a97cu]) g_ram_blocks[0x4a97cu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4a97du]) g_ram_blocks[0x4a97du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4a97eu]) g_ram_blocks[0x4a97eu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac2au]) g_ram_blocks[0x4ac2au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac3bu]) g_ram_blocks[0x4ac3bu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac3cu]) g_ram_blocks[0x4ac3cu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac3du]) g_ram_blocks[0x4ac3du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac3eu]) g_ram_blocks[0x4ac3eu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac3fu]) g_ram_blocks[0x4ac3fu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac40u]) g_ram_blocks[0x4ac40u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac41u]) g_ram_blocks[0x4ac41u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac42u]) g_ram_blocks[0x4ac42u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac43u]) g_ram_blocks[0x4ac43u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac45u]) g_ram_blocks[0x4ac45u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac46u]) g_ram_blocks[0x4ac46u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac47u]) g_ram_blocks[0x4ac47u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac48u]) g_ram_blocks[0x4ac48u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac49u]) g_ram_blocks[0x4ac49u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac4au]) g_ram_blocks[0x4ac4au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac54u]) g_ram_blocks[0x4ac54u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac55u]) g_ram_blocks[0x4ac55u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac56u]) g_ram_blocks[0x4ac56u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac57u]) g_ram_blocks[0x4ac57u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac58u]) g_ram_blocks[0x4ac58u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac59u]) g_ram_blocks[0x4ac59u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac5au]) g_ram_blocks[0x4ac5au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac5bu]) g_ram_blocks[0x4ac5bu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac5cu]) g_ram_blocks[0x4ac5cu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac5du]) g_ram_blocks[0x4ac5du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac5eu]) g_ram_blocks[0x4ac5eu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac6du]) g_ram_blocks[0x4ac6du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac6eu]) g_ram_blocks[0x4ac6eu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac6fu]) g_ram_blocks[0x4ac6fu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac70u]) g_ram_blocks[0x4ac70u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac71u]) g_ram_blocks[0x4ac71u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac73u]) g_ram_blocks[0x4ac73u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac74u]) g_ram_blocks[0x4ac74u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac82u]) g_ram_blocks[0x4ac82u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac83u]) g_ram_blocks[0x4ac83u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac84u]) g_ram_blocks[0x4ac84u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac85u]) g_ram_blocks[0x4ac85u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac86u]) g_ram_blocks[0x4ac86u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac87u]) g_ram_blocks[0x4ac87u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac88u]) g_ram_blocks[0x4ac88u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac89u]) g_ram_blocks[0x4ac89u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac8au]) g_ram_blocks[0x4ac8au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac8bu]) g_ram_blocks[0x4ac8bu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac8cu]) g_ram_blocks[0x4ac8cu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ac8du]) g_ram_blocks[0x4ac8du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb0u]) g_ram_blocks[0x4acb0u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb1u]) g_ram_blocks[0x4acb1u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb2u]) g_ram_blocks[0x4acb2u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb3u]) g_ram_blocks[0x4acb3u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb4u]) g_ram_blocks[0x4acb4u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb5u]) g_ram_blocks[0x4acb5u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb6u]) g_ram_blocks[0x4acb6u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb7u]) g_ram_blocks[0x4acb7u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb8u]) g_ram_blocks[0x4acb8u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acb9u]) g_ram_blocks[0x4acb9u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acbau]) g_ram_blocks[0x4acbau] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc0u]) g_ram_blocks[0x4acc0u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc1u]) g_ram_blocks[0x4acc1u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc2u]) g_ram_blocks[0x4acc2u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc3u]) g_ram_blocks[0x4acc3u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc4u]) g_ram_blocks[0x4acc4u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc5u]) g_ram_blocks[0x4acc5u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc6u]) g_ram_blocks[0x4acc6u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc7u]) g_ram_blocks[0x4acc7u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc8u]) g_ram_blocks[0x4acc8u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acc9u]) g_ram_blocks[0x4acc9u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4accbu]) g_ram_blocks[0x4accbu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd0u]) g_ram_blocks[0x4acd0u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd1u]) g_ram_blocks[0x4acd1u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd2u]) g_ram_blocks[0x4acd2u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd3u]) g_ram_blocks[0x4acd3u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd4u]) g_ram_blocks[0x4acd4u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd5u]) g_ram_blocks[0x4acd5u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd6u]) g_ram_blocks[0x4acd6u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd7u]) g_ram_blocks[0x4acd7u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd8u]) g_ram_blocks[0x4acd8u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acd9u]) g_ram_blocks[0x4acd9u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acdau]) g_ram_blocks[0x4acdau] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acdbu]) g_ram_blocks[0x4acdbu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acdcu]) g_ram_blocks[0x4acdcu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acddu]) g_ram_blocks[0x4acddu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acdeu]) g_ram_blocks[0x4acdeu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace0u]) g_ram_blocks[0x4ace0u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace1u]) g_ram_blocks[0x4ace1u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace2u]) g_ram_blocks[0x4ace2u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace3u]) g_ram_blocks[0x4ace3u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace4u]) g_ram_blocks[0x4ace4u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace5u]) g_ram_blocks[0x4ace5u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace6u]) g_ram_blocks[0x4ace6u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace7u]) g_ram_blocks[0x4ace7u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace8u]) g_ram_blocks[0x4ace8u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ace9u]) g_ram_blocks[0x4ace9u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4aceau]) g_ram_blocks[0x4aceau] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acebu]) g_ram_blocks[0x4acebu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acecu]) g_ram_blocks[0x4acecu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf0u]) g_ram_blocks[0x4acf0u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf1u]) g_ram_blocks[0x4acf1u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf2u]) g_ram_blocks[0x4acf2u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf3u]) g_ram_blocks[0x4acf3u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf4u]) g_ram_blocks[0x4acf4u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf5u]) g_ram_blocks[0x4acf5u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf6u]) g_ram_blocks[0x4acf6u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf7u]) g_ram_blocks[0x4acf7u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4acf8u]) g_ram_blocks[0x4acf8u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad00u]) g_ram_blocks[0x4ad00u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad01u]) g_ram_blocks[0x4ad01u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad42u]) g_ram_blocks[0x4ad42u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad50u]) g_ram_blocks[0x4ad50u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad51u]) g_ram_blocks[0x4ad51u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad52u]) g_ram_blocks[0x4ad52u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad53u]) g_ram_blocks[0x4ad53u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad54u]) g_ram_blocks[0x4ad54u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad55u]) g_ram_blocks[0x4ad55u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad57u]) g_ram_blocks[0x4ad57u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad58u]) g_ram_blocks[0x4ad58u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad59u]) g_ram_blocks[0x4ad59u] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5au]) g_ram_blocks[0x4ad5au] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5bu]) g_ram_blocks[0x4ad5bu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5cu]) g_ram_blocks[0x4ad5cu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5du]) g_ram_blocks[0x4ad5du] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5eu]) g_ram_blocks[0x4ad5eu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad5fu]) g_ram_blocks[0x4ad5fu] = mmpork_hot_ext_0c0952f4;
    if (!g_ram_blocks[0x4ad60u]) g_ram_blocks[0x4ad60u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad61u]) g_ram_blocks[0x4ad61u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad62u]) g_ram_blocks[0x4ad62u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad63u]) g_ram_blocks[0x4ad63u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad64u]) g_ram_blocks[0x4ad64u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad65u]) g_ram_blocks[0x4ad65u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad66u]) g_ram_blocks[0x4ad66u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad67u]) g_ram_blocks[0x4ad67u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad68u]) g_ram_blocks[0x4ad68u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad69u]) g_ram_blocks[0x4ad69u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad70u]) g_ram_blocks[0x4ad70u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad71u]) g_ram_blocks[0x4ad71u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad72u]) g_ram_blocks[0x4ad72u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad73u]) g_ram_blocks[0x4ad73u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad74u]) g_ram_blocks[0x4ad74u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad75u]) g_ram_blocks[0x4ad75u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad76u]) g_ram_blocks[0x4ad76u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad77u]) g_ram_blocks[0x4ad77u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad78u]) g_ram_blocks[0x4ad78u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad79u]) g_ram_blocks[0x4ad79u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad83u]) g_ram_blocks[0x4ad83u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad84u]) g_ram_blocks[0x4ad84u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad85u]) g_ram_blocks[0x4ad85u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad87u]) g_ram_blocks[0x4ad87u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad88u]) g_ram_blocks[0x4ad88u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad89u]) g_ram_blocks[0x4ad89u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8au]) g_ram_blocks[0x4ad8au] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8bu]) g_ram_blocks[0x4ad8bu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8cu]) g_ram_blocks[0x4ad8cu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8du]) g_ram_blocks[0x4ad8du] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8eu]) g_ram_blocks[0x4ad8eu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad8fu]) g_ram_blocks[0x4ad8fu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad90u]) g_ram_blocks[0x4ad90u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad91u]) g_ram_blocks[0x4ad91u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad92u]) g_ram_blocks[0x4ad92u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad93u]) g_ram_blocks[0x4ad93u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad95u]) g_ram_blocks[0x4ad95u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad96u]) g_ram_blocks[0x4ad96u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad97u]) g_ram_blocks[0x4ad97u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad98u]) g_ram_blocks[0x4ad98u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad99u]) g_ram_blocks[0x4ad99u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9au]) g_ram_blocks[0x4ad9au] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9bu]) g_ram_blocks[0x4ad9bu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9cu]) g_ram_blocks[0x4ad9cu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9du]) g_ram_blocks[0x4ad9du] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9eu]) g_ram_blocks[0x4ad9eu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ad9fu]) g_ram_blocks[0x4ad9fu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada0u]) g_ram_blocks[0x4ada0u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada1u]) g_ram_blocks[0x4ada1u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada2u]) g_ram_blocks[0x4ada2u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada3u]) g_ram_blocks[0x4ada3u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada8u]) g_ram_blocks[0x4ada8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ada9u]) g_ram_blocks[0x4ada9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adaau]) g_ram_blocks[0x4adaau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adabu]) g_ram_blocks[0x4adabu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adacu]) g_ram_blocks[0x4adacu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adadu]) g_ram_blocks[0x4adadu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adaeu]) g_ram_blocks[0x4adaeu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb0u]) g_ram_blocks[0x4adb0u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb1u]) g_ram_blocks[0x4adb1u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb2u]) g_ram_blocks[0x4adb2u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb3u]) g_ram_blocks[0x4adb3u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb4u]) g_ram_blocks[0x4adb4u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb5u]) g_ram_blocks[0x4adb5u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb6u]) g_ram_blocks[0x4adb6u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb7u]) g_ram_blocks[0x4adb7u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb8u]) g_ram_blocks[0x4adb8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adb9u]) g_ram_blocks[0x4adb9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adbau]) g_ram_blocks[0x4adbau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adbbu]) g_ram_blocks[0x4adbbu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adbcu]) g_ram_blocks[0x4adbcu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adbdu]) g_ram_blocks[0x4adbdu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adbeu]) g_ram_blocks[0x4adbeu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adecu]) g_ram_blocks[0x4adecu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4adedu]) g_ram_blocks[0x4adedu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae0du]) g_ram_blocks[0x4ae0du] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae0fu]) g_ram_blocks[0x4ae0fu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae74u]) g_ram_blocks[0x4ae74u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae75u]) g_ram_blocks[0x4ae75u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae90u]) g_ram_blocks[0x4ae90u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae91u]) g_ram_blocks[0x4ae91u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae92u]) g_ram_blocks[0x4ae92u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae93u]) g_ram_blocks[0x4ae93u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae94u]) g_ram_blocks[0x4ae94u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4ae95u]) g_ram_blocks[0x4ae95u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aea7u]) g_ram_blocks[0x4aea7u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aea8u]) g_ram_blocks[0x4aea8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aea9u]) g_ram_blocks[0x4aea9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeaau]) g_ram_blocks[0x4aeaau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeabu]) g_ram_blocks[0x4aeabu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb0u]) g_ram_blocks[0x4aeb0u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb1u]) g_ram_blocks[0x4aeb1u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb2u]) g_ram_blocks[0x4aeb2u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb3u]) g_ram_blocks[0x4aeb3u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb4u]) g_ram_blocks[0x4aeb4u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb6u]) g_ram_blocks[0x4aeb6u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb8u]) g_ram_blocks[0x4aeb8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeb9u]) g_ram_blocks[0x4aeb9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebau]) g_ram_blocks[0x4aebau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebbu]) g_ram_blocks[0x4aebbu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebcu]) g_ram_blocks[0x4aebcu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebdu]) g_ram_blocks[0x4aebdu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebeu]) g_ram_blocks[0x4aebeu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aebfu]) g_ram_blocks[0x4aebfu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aec8u]) g_ram_blocks[0x4aec8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aec9u]) g_ram_blocks[0x4aec9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aecau]) g_ram_blocks[0x4aecau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aecbu]) g_ram_blocks[0x4aecbu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeccu]) g_ram_blocks[0x4aeccu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aecdu]) g_ram_blocks[0x4aecdu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeceu]) g_ram_blocks[0x4aeceu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aecfu]) g_ram_blocks[0x4aecfu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aed8u]) g_ram_blocks[0x4aed8u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aed9u]) g_ram_blocks[0x4aed9u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aedau]) g_ram_blocks[0x4aedau] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aedbu]) g_ram_blocks[0x4aedbu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aedcu]) g_ram_blocks[0x4aedcu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aeddu]) g_ram_blocks[0x4aeddu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aedeu]) g_ram_blocks[0x4aedeu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aedfu]) g_ram_blocks[0x4aedfu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4aee0u]) g_ram_blocks[0x4aee0u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af10u]) g_ram_blocks[0x4af10u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af11u]) g_ram_blocks[0x4af11u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af12u]) g_ram_blocks[0x4af12u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af3du]) g_ram_blocks[0x4af3du] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af3eu]) g_ram_blocks[0x4af3eu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af3fu]) g_ram_blocks[0x4af3fu] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af40u]) g_ram_blocks[0x4af40u] = mmpork_hot_ext_0c095ac0;
    if (!g_ram_blocks[0x4af41u]) g_ram_blocks[0x4af41u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af42u]) g_ram_blocks[0x4af42u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af43u]) g_ram_blocks[0x4af43u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af44u]) g_ram_blocks[0x4af44u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af45u]) g_ram_blocks[0x4af45u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af46u]) g_ram_blocks[0x4af46u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af47u]) g_ram_blocks[0x4af47u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af48u]) g_ram_blocks[0x4af48u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af49u]) g_ram_blocks[0x4af49u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4au]) g_ram_blocks[0x4af4au] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4bu]) g_ram_blocks[0x4af4bu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4cu]) g_ram_blocks[0x4af4cu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4du]) g_ram_blocks[0x4af4du] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4eu]) g_ram_blocks[0x4af4eu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af4fu]) g_ram_blocks[0x4af4fu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af51u]) g_ram_blocks[0x4af51u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af52u]) g_ram_blocks[0x4af52u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af60u]) g_ram_blocks[0x4af60u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af61u]) g_ram_blocks[0x4af61u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af62u]) g_ram_blocks[0x4af62u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af63u]) g_ram_blocks[0x4af63u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af64u]) g_ram_blocks[0x4af64u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af65u]) g_ram_blocks[0x4af65u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af66u]) g_ram_blocks[0x4af66u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af67u]) g_ram_blocks[0x4af67u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af68u]) g_ram_blocks[0x4af68u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af6au]) g_ram_blocks[0x4af6au] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af6bu]) g_ram_blocks[0x4af6bu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af70u]) g_ram_blocks[0x4af70u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af71u]) g_ram_blocks[0x4af71u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af72u]) g_ram_blocks[0x4af72u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af73u]) g_ram_blocks[0x4af73u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af78u]) g_ram_blocks[0x4af78u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af79u]) g_ram_blocks[0x4af79u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7au]) g_ram_blocks[0x4af7au] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7bu]) g_ram_blocks[0x4af7bu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7cu]) g_ram_blocks[0x4af7cu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7du]) g_ram_blocks[0x4af7du] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7eu]) g_ram_blocks[0x4af7eu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af7fu]) g_ram_blocks[0x4af7fu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af80u]) g_ram_blocks[0x4af80u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af81u]) g_ram_blocks[0x4af81u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af9cu]) g_ram_blocks[0x4af9cu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af9eu]) g_ram_blocks[0x4af9eu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4af9fu]) g_ram_blocks[0x4af9fu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa0u]) g_ram_blocks[0x4afa0u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa1u]) g_ram_blocks[0x4afa1u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa2u]) g_ram_blocks[0x4afa2u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa3u]) g_ram_blocks[0x4afa3u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa4u]) g_ram_blocks[0x4afa4u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa5u]) g_ram_blocks[0x4afa5u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa6u]) g_ram_blocks[0x4afa6u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa7u]) g_ram_blocks[0x4afa7u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa8u]) g_ram_blocks[0x4afa8u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afa9u]) g_ram_blocks[0x4afa9u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afaau]) g_ram_blocks[0x4afaau] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afabu]) g_ram_blocks[0x4afabu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afacu]) g_ram_blocks[0x4afacu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afadu]) g_ram_blocks[0x4afadu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afaeu]) g_ram_blocks[0x4afaeu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afafu]) g_ram_blocks[0x4afafu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb0u]) g_ram_blocks[0x4afb0u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb1u]) g_ram_blocks[0x4afb1u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb2u]) g_ram_blocks[0x4afb2u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb3u]) g_ram_blocks[0x4afb3u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb4u]) g_ram_blocks[0x4afb4u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb5u]) g_ram_blocks[0x4afb5u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb6u]) g_ram_blocks[0x4afb6u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afb7u]) g_ram_blocks[0x4afb7u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afc8u]) g_ram_blocks[0x4afc8u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afc9u]) g_ram_blocks[0x4afc9u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afcau]) g_ram_blocks[0x4afcau] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afcbu]) g_ram_blocks[0x4afcbu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afccu]) g_ram_blocks[0x4afccu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afcdu]) g_ram_blocks[0x4afcdu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afceu]) g_ram_blocks[0x4afceu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afcfu]) g_ram_blocks[0x4afcfu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd0u]) g_ram_blocks[0x4afd0u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd1u]) g_ram_blocks[0x4afd1u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd2u]) g_ram_blocks[0x4afd2u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd3u]) g_ram_blocks[0x4afd3u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd4u]) g_ram_blocks[0x4afd4u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd5u]) g_ram_blocks[0x4afd5u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd6u]) g_ram_blocks[0x4afd6u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd7u]) g_ram_blocks[0x4afd7u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd8u]) g_ram_blocks[0x4afd8u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afd9u]) g_ram_blocks[0x4afd9u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afdbu]) g_ram_blocks[0x4afdbu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afdcu]) g_ram_blocks[0x4afdcu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afddu]) g_ram_blocks[0x4afddu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afdeu]) g_ram_blocks[0x4afdeu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afdfu]) g_ram_blocks[0x4afdfu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe0u]) g_ram_blocks[0x4afe0u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe1u]) g_ram_blocks[0x4afe1u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe2u]) g_ram_blocks[0x4afe2u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe3u]) g_ram_blocks[0x4afe3u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe4u]) g_ram_blocks[0x4afe4u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe5u]) g_ram_blocks[0x4afe5u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe6u]) g_ram_blocks[0x4afe6u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe8u]) g_ram_blocks[0x4afe8u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afe9u]) g_ram_blocks[0x4afe9u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afeau]) g_ram_blocks[0x4afeau] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afebu]) g_ram_blocks[0x4afebu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afecu]) g_ram_blocks[0x4afecu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afedu]) g_ram_blocks[0x4afedu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afeeu]) g_ram_blocks[0x4afeeu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4afefu]) g_ram_blocks[0x4afefu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4aff0u]) g_ram_blocks[0x4aff0u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4aff1u]) g_ram_blocks[0x4aff1u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4aff2u]) g_ram_blocks[0x4aff2u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4aff4u]) g_ram_blocks[0x4aff4u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b004u]) g_ram_blocks[0x4b004u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b181u]) g_ram_blocks[0x4b181u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b182u]) g_ram_blocks[0x4b182u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b183u]) g_ram_blocks[0x4b183u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b184u]) g_ram_blocks[0x4b184u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b185u]) g_ram_blocks[0x4b185u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b186u]) g_ram_blocks[0x4b186u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b187u]) g_ram_blocks[0x4b187u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b188u]) g_ram_blocks[0x4b188u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b189u]) g_ram_blocks[0x4b189u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18au]) g_ram_blocks[0x4b18au] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18bu]) g_ram_blocks[0x4b18bu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18cu]) g_ram_blocks[0x4b18cu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18du]) g_ram_blocks[0x4b18du] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18eu]) g_ram_blocks[0x4b18eu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b18fu]) g_ram_blocks[0x4b18fu] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b190u]) g_ram_blocks[0x4b190u] = mmpork_hot_ext_0c095e82;
    if (!g_ram_blocks[0x4b191u]) g_ram_blocks[0x4b191u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b192u]) g_ram_blocks[0x4b192u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b193u]) g_ram_blocks[0x4b193u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b194u]) g_ram_blocks[0x4b194u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b195u]) g_ram_blocks[0x4b195u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b196u]) g_ram_blocks[0x4b196u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b197u]) g_ram_blocks[0x4b197u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b198u]) g_ram_blocks[0x4b198u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b199u]) g_ram_blocks[0x4b199u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1ecu]) g_ram_blocks[0x4b1ecu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1edu]) g_ram_blocks[0x4b1edu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1eeu]) g_ram_blocks[0x4b1eeu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1efu]) g_ram_blocks[0x4b1efu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f0u]) g_ram_blocks[0x4b1f0u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f1u]) g_ram_blocks[0x4b1f1u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f2u]) g_ram_blocks[0x4b1f2u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f3u]) g_ram_blocks[0x4b1f3u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f4u]) g_ram_blocks[0x4b1f4u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f5u]) g_ram_blocks[0x4b1f5u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f6u]) g_ram_blocks[0x4b1f6u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f7u]) g_ram_blocks[0x4b1f7u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f8u]) g_ram_blocks[0x4b1f8u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b1f9u]) g_ram_blocks[0x4b1f9u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b227u]) g_ram_blocks[0x4b227u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b228u]) g_ram_blocks[0x4b228u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b229u]) g_ram_blocks[0x4b229u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22au]) g_ram_blocks[0x4b22au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22bu]) g_ram_blocks[0x4b22bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22cu]) g_ram_blocks[0x4b22cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22du]) g_ram_blocks[0x4b22du] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22eu]) g_ram_blocks[0x4b22eu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b22fu]) g_ram_blocks[0x4b22fu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b230u]) g_ram_blocks[0x4b230u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b231u]) g_ram_blocks[0x4b231u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b232u]) g_ram_blocks[0x4b232u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b233u]) g_ram_blocks[0x4b233u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b234u]) g_ram_blocks[0x4b234u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b235u]) g_ram_blocks[0x4b235u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b236u]) g_ram_blocks[0x4b236u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b237u]) g_ram_blocks[0x4b237u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b238u]) g_ram_blocks[0x4b238u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b357u]) g_ram_blocks[0x4b357u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b358u]) g_ram_blocks[0x4b358u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b359u]) g_ram_blocks[0x4b359u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b35bu]) g_ram_blocks[0x4b35bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b35cu]) g_ram_blocks[0x4b35cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b35du]) g_ram_blocks[0x4b35du] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b35eu]) g_ram_blocks[0x4b35eu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b35fu]) g_ram_blocks[0x4b35fu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b377u]) g_ram_blocks[0x4b377u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b378u]) g_ram_blocks[0x4b378u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b379u]) g_ram_blocks[0x4b379u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b37au]) g_ram_blocks[0x4b37au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b37bu]) g_ram_blocks[0x4b37bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b37cu]) g_ram_blocks[0x4b37cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b37du]) g_ram_blocks[0x4b37du] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3bcu]) g_ram_blocks[0x4b3bcu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3bdu]) g_ram_blocks[0x4b3bdu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3beu]) g_ram_blocks[0x4b3beu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3bfu]) g_ram_blocks[0x4b3bfu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3c0u]) g_ram_blocks[0x4b3c0u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3ceu]) g_ram_blocks[0x4b3ceu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3cfu]) g_ram_blocks[0x4b3cfu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3d0u]) g_ram_blocks[0x4b3d0u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b3d1u]) g_ram_blocks[0x4b3d1u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b420u]) g_ram_blocks[0x4b420u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b421u]) g_ram_blocks[0x4b421u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b422u]) g_ram_blocks[0x4b422u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b423u]) g_ram_blocks[0x4b423u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b424u]) g_ram_blocks[0x4b424u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b425u]) g_ram_blocks[0x4b425u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b426u]) g_ram_blocks[0x4b426u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b427u]) g_ram_blocks[0x4b427u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b428u]) g_ram_blocks[0x4b428u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b429u]) g_ram_blocks[0x4b429u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b42au]) g_ram_blocks[0x4b42au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b42bu]) g_ram_blocks[0x4b42bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b42cu]) g_ram_blocks[0x4b42cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b42du]) g_ram_blocks[0x4b42du] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b42eu]) g_ram_blocks[0x4b42eu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b430u]) g_ram_blocks[0x4b430u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b431u]) g_ram_blocks[0x4b431u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b432u]) g_ram_blocks[0x4b432u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b433u]) g_ram_blocks[0x4b433u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b434u]) g_ram_blocks[0x4b434u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b435u]) g_ram_blocks[0x4b435u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b436u]) g_ram_blocks[0x4b436u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b437u]) g_ram_blocks[0x4b437u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b438u]) g_ram_blocks[0x4b438u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b439u]) g_ram_blocks[0x4b439u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b43au]) g_ram_blocks[0x4b43au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b43bu]) g_ram_blocks[0x4b43bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b43cu]) g_ram_blocks[0x4b43cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b43eu]) g_ram_blocks[0x4b43eu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b43fu]) g_ram_blocks[0x4b43fu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b440u]) g_ram_blocks[0x4b440u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b441u]) g_ram_blocks[0x4b441u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b442u]) g_ram_blocks[0x4b442u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b443u]) g_ram_blocks[0x4b443u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b444u]) g_ram_blocks[0x4b444u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b445u]) g_ram_blocks[0x4b445u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b446u]) g_ram_blocks[0x4b446u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b447u]) g_ram_blocks[0x4b447u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b448u]) g_ram_blocks[0x4b448u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b450u]) g_ram_blocks[0x4b450u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b451u]) g_ram_blocks[0x4b451u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b452u]) g_ram_blocks[0x4b452u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b453u]) g_ram_blocks[0x4b453u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b454u]) g_ram_blocks[0x4b454u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b455u]) g_ram_blocks[0x4b455u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b456u]) g_ram_blocks[0x4b456u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b457u]) g_ram_blocks[0x4b457u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b458u]) g_ram_blocks[0x4b458u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b459u]) g_ram_blocks[0x4b459u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b45au]) g_ram_blocks[0x4b45au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b45bu]) g_ram_blocks[0x4b45bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b45cu]) g_ram_blocks[0x4b45cu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b45eu]) g_ram_blocks[0x4b45eu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b45fu]) g_ram_blocks[0x4b45fu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b460u]) g_ram_blocks[0x4b460u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b461u]) g_ram_blocks[0x4b461u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b462u]) g_ram_blocks[0x4b462u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b463u]) g_ram_blocks[0x4b463u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b464u]) g_ram_blocks[0x4b464u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b468u]) g_ram_blocks[0x4b468u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b469u]) g_ram_blocks[0x4b469u] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b46au]) g_ram_blocks[0x4b46au] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b46bu]) g_ram_blocks[0x4b46bu] = mmpork_hot_ext_0c096322;
    if (!g_ram_blocks[0x4b46cu]) g_ram_blocks[0x4b46cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b46du]) g_ram_blocks[0x4b46du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b46eu]) g_ram_blocks[0x4b46eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b46fu]) g_ram_blocks[0x4b46fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b470u]) g_ram_blocks[0x4b470u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b471u]) g_ram_blocks[0x4b471u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b473u]) g_ram_blocks[0x4b473u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b474u]) g_ram_blocks[0x4b474u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b475u]) g_ram_blocks[0x4b475u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b476u]) g_ram_blocks[0x4b476u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b488u]) g_ram_blocks[0x4b488u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b489u]) g_ram_blocks[0x4b489u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48au]) g_ram_blocks[0x4b48au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48bu]) g_ram_blocks[0x4b48bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48cu]) g_ram_blocks[0x4b48cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48du]) g_ram_blocks[0x4b48du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48eu]) g_ram_blocks[0x4b48eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b48fu]) g_ram_blocks[0x4b48fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b490u]) g_ram_blocks[0x4b490u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b491u]) g_ram_blocks[0x4b491u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b492u]) g_ram_blocks[0x4b492u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b493u]) g_ram_blocks[0x4b493u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b495u]) g_ram_blocks[0x4b495u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b497u]) g_ram_blocks[0x4b497u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b498u]) g_ram_blocks[0x4b498u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b499u]) g_ram_blocks[0x4b499u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b49au]) g_ram_blocks[0x4b49au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b49bu]) g_ram_blocks[0x4b49bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b49cu]) g_ram_blocks[0x4b49cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b49du]) g_ram_blocks[0x4b49du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b49eu]) g_ram_blocks[0x4b49eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b4c8u]) g_ram_blocks[0x4b4c8u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b4d6u]) g_ram_blocks[0x4b4d6u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b4d7u]) g_ram_blocks[0x4b4d7u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b4d8u]) g_ram_blocks[0x4b4d8u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b508u]) g_ram_blocks[0x4b508u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b50au]) g_ram_blocks[0x4b50au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b50bu]) g_ram_blocks[0x4b50bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b50du]) g_ram_blocks[0x4b50du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b50eu]) g_ram_blocks[0x4b50eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b50fu]) g_ram_blocks[0x4b50fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b510u]) g_ram_blocks[0x4b510u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b511u]) g_ram_blocks[0x4b511u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b512u]) g_ram_blocks[0x4b512u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b513u]) g_ram_blocks[0x4b513u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b515u]) g_ram_blocks[0x4b515u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b516u]) g_ram_blocks[0x4b516u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b517u]) g_ram_blocks[0x4b517u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b518u]) g_ram_blocks[0x4b518u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b519u]) g_ram_blocks[0x4b519u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b51au]) g_ram_blocks[0x4b51au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b51bu]) g_ram_blocks[0x4b51bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b51cu]) g_ram_blocks[0x4b51cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b51eu]) g_ram_blocks[0x4b51eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b51fu]) g_ram_blocks[0x4b51fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b520u]) g_ram_blocks[0x4b520u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b521u]) g_ram_blocks[0x4b521u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b522u]) g_ram_blocks[0x4b522u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b523u]) g_ram_blocks[0x4b523u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b524u]) g_ram_blocks[0x4b524u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b525u]) g_ram_blocks[0x4b525u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b526u]) g_ram_blocks[0x4b526u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b527u]) g_ram_blocks[0x4b527u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b528u]) g_ram_blocks[0x4b528u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b529u]) g_ram_blocks[0x4b529u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b530u]) g_ram_blocks[0x4b530u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b531u]) g_ram_blocks[0x4b531u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b532u]) g_ram_blocks[0x4b532u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b533u]) g_ram_blocks[0x4b533u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b534u]) g_ram_blocks[0x4b534u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b535u]) g_ram_blocks[0x4b535u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b536u]) g_ram_blocks[0x4b536u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b537u]) g_ram_blocks[0x4b537u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b538u]) g_ram_blocks[0x4b538u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b539u]) g_ram_blocks[0x4b539u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53au]) g_ram_blocks[0x4b53au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53bu]) g_ram_blocks[0x4b53bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53cu]) g_ram_blocks[0x4b53cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53du]) g_ram_blocks[0x4b53du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53eu]) g_ram_blocks[0x4b53eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b53fu]) g_ram_blocks[0x4b53fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b540u]) g_ram_blocks[0x4b540u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b541u]) g_ram_blocks[0x4b541u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b542u]) g_ram_blocks[0x4b542u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b543u]) g_ram_blocks[0x4b543u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b544u]) g_ram_blocks[0x4b544u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b548u]) g_ram_blocks[0x4b548u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b549u]) g_ram_blocks[0x4b549u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54au]) g_ram_blocks[0x4b54au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54bu]) g_ram_blocks[0x4b54bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54cu]) g_ram_blocks[0x4b54cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54du]) g_ram_blocks[0x4b54du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54eu]) g_ram_blocks[0x4b54eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b54fu]) g_ram_blocks[0x4b54fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b550u]) g_ram_blocks[0x4b550u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b552u]) g_ram_blocks[0x4b552u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b553u]) g_ram_blocks[0x4b553u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b554u]) g_ram_blocks[0x4b554u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b555u]) g_ram_blocks[0x4b555u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b556u]) g_ram_blocks[0x4b556u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b557u]) g_ram_blocks[0x4b557u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b558u]) g_ram_blocks[0x4b558u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55au]) g_ram_blocks[0x4b55au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55bu]) g_ram_blocks[0x4b55bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55cu]) g_ram_blocks[0x4b55cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55du]) g_ram_blocks[0x4b55du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55eu]) g_ram_blocks[0x4b55eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b55fu]) g_ram_blocks[0x4b55fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b560u]) g_ram_blocks[0x4b560u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b568u]) g_ram_blocks[0x4b568u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b569u]) g_ram_blocks[0x4b569u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56au]) g_ram_blocks[0x4b56au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56bu]) g_ram_blocks[0x4b56bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56cu]) g_ram_blocks[0x4b56cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56du]) g_ram_blocks[0x4b56du] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56eu]) g_ram_blocks[0x4b56eu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b56fu]) g_ram_blocks[0x4b56fu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b580u]) g_ram_blocks[0x4b580u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b581u]) g_ram_blocks[0x4b581u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b582u]) g_ram_blocks[0x4b582u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b583u]) g_ram_blocks[0x4b583u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b584u]) g_ram_blocks[0x4b584u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b586u]) g_ram_blocks[0x4b586u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b588u]) g_ram_blocks[0x4b588u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b589u]) g_ram_blocks[0x4b589u] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b58au]) g_ram_blocks[0x4b58au] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b58bu]) g_ram_blocks[0x4b58bu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b58cu]) g_ram_blocks[0x4b58cu] = mmpork_hot_ext_0c0968d8;
    if (!g_ram_blocks[0x4b58du]) g_ram_blocks[0x4b58du] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b58eu]) g_ram_blocks[0x4b58eu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b58fu]) g_ram_blocks[0x4b58fu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b590u]) g_ram_blocks[0x4b590u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b591u]) g_ram_blocks[0x4b591u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b592u]) g_ram_blocks[0x4b592u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b593u]) g_ram_blocks[0x4b593u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b594u]) g_ram_blocks[0x4b594u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b595u]) g_ram_blocks[0x4b595u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b596u]) g_ram_blocks[0x4b596u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b597u]) g_ram_blocks[0x4b597u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b598u]) g_ram_blocks[0x4b598u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b599u]) g_ram_blocks[0x4b599u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b59au]) g_ram_blocks[0x4b59au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a0u]) g_ram_blocks[0x4b5a0u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a1u]) g_ram_blocks[0x4b5a1u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a2u]) g_ram_blocks[0x4b5a2u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a3u]) g_ram_blocks[0x4b5a3u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a4u]) g_ram_blocks[0x4b5a4u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a5u]) g_ram_blocks[0x4b5a5u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a6u]) g_ram_blocks[0x4b5a6u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a7u]) g_ram_blocks[0x4b5a7u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a8u]) g_ram_blocks[0x4b5a8u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5a9u]) g_ram_blocks[0x4b5a9u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5aau]) g_ram_blocks[0x4b5aau] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5abu]) g_ram_blocks[0x4b5abu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5acu]) g_ram_blocks[0x4b5acu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5adu]) g_ram_blocks[0x4b5adu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b0u]) g_ram_blocks[0x4b5b0u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b1u]) g_ram_blocks[0x4b5b1u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b2u]) g_ram_blocks[0x4b5b2u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b3u]) g_ram_blocks[0x4b5b3u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b4u]) g_ram_blocks[0x4b5b4u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b5u]) g_ram_blocks[0x4b5b5u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b6u]) g_ram_blocks[0x4b5b6u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b7u]) g_ram_blocks[0x4b5b7u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b8u]) g_ram_blocks[0x4b5b8u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5b9u]) g_ram_blocks[0x4b5b9u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5e8u]) g_ram_blocks[0x4b5e8u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5e9u]) g_ram_blocks[0x4b5e9u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5eau]) g_ram_blocks[0x4b5eau] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5ebu]) g_ram_blocks[0x4b5ebu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5ecu]) g_ram_blocks[0x4b5ecu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5edu]) g_ram_blocks[0x4b5edu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5eeu]) g_ram_blocks[0x4b5eeu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5efu]) g_ram_blocks[0x4b5efu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f0u]) g_ram_blocks[0x4b5f0u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f1u]) g_ram_blocks[0x4b5f1u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f2u]) g_ram_blocks[0x4b5f2u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f3u]) g_ram_blocks[0x4b5f3u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f4u]) g_ram_blocks[0x4b5f4u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f5u]) g_ram_blocks[0x4b5f5u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f7u]) g_ram_blocks[0x4b5f7u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f8u]) g_ram_blocks[0x4b5f8u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5f9u]) g_ram_blocks[0x4b5f9u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5fau]) g_ram_blocks[0x4b5fau] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5fbu]) g_ram_blocks[0x4b5fbu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5fcu]) g_ram_blocks[0x4b5fcu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5fdu]) g_ram_blocks[0x4b5fdu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5feu]) g_ram_blocks[0x4b5feu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b5ffu]) g_ram_blocks[0x4b5ffu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b600u]) g_ram_blocks[0x4b600u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b601u]) g_ram_blocks[0x4b601u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b602u]) g_ram_blocks[0x4b602u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b603u]) g_ram_blocks[0x4b603u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b608u]) g_ram_blocks[0x4b608u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b609u]) g_ram_blocks[0x4b609u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60au]) g_ram_blocks[0x4b60au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60bu]) g_ram_blocks[0x4b60bu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60cu]) g_ram_blocks[0x4b60cu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60du]) g_ram_blocks[0x4b60du] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60eu]) g_ram_blocks[0x4b60eu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b60fu]) g_ram_blocks[0x4b60fu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b610u]) g_ram_blocks[0x4b610u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b611u]) g_ram_blocks[0x4b611u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b612u]) g_ram_blocks[0x4b612u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b613u]) g_ram_blocks[0x4b613u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b614u]) g_ram_blocks[0x4b614u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b615u]) g_ram_blocks[0x4b615u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b616u]) g_ram_blocks[0x4b616u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b617u]) g_ram_blocks[0x4b617u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b619u]) g_ram_blocks[0x4b619u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b61au]) g_ram_blocks[0x4b61au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b61bu]) g_ram_blocks[0x4b61bu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b620u]) g_ram_blocks[0x4b620u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b621u]) g_ram_blocks[0x4b621u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b622u]) g_ram_blocks[0x4b622u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b623u]) g_ram_blocks[0x4b623u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b624u]) g_ram_blocks[0x4b624u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b625u]) g_ram_blocks[0x4b625u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b626u]) g_ram_blocks[0x4b626u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b627u]) g_ram_blocks[0x4b627u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b628u]) g_ram_blocks[0x4b628u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b629u]) g_ram_blocks[0x4b629u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b62au]) g_ram_blocks[0x4b62au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b62bu]) g_ram_blocks[0x4b62bu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b62cu]) g_ram_blocks[0x4b62cu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b62eu]) g_ram_blocks[0x4b62eu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b62fu]) g_ram_blocks[0x4b62fu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b638u]) g_ram_blocks[0x4b638u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b639u]) g_ram_blocks[0x4b639u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63au]) g_ram_blocks[0x4b63au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63bu]) g_ram_blocks[0x4b63bu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63cu]) g_ram_blocks[0x4b63cu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63du]) g_ram_blocks[0x4b63du] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63eu]) g_ram_blocks[0x4b63eu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b63fu]) g_ram_blocks[0x4b63fu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b640u]) g_ram_blocks[0x4b640u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b641u]) g_ram_blocks[0x4b641u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b642u]) g_ram_blocks[0x4b642u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b643u]) g_ram_blocks[0x4b643u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b644u]) g_ram_blocks[0x4b644u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b645u]) g_ram_blocks[0x4b645u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b647u]) g_ram_blocks[0x4b647u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b648u]) g_ram_blocks[0x4b648u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b649u]) g_ram_blocks[0x4b649u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64au]) g_ram_blocks[0x4b64au] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64bu]) g_ram_blocks[0x4b64bu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64cu]) g_ram_blocks[0x4b64cu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64du]) g_ram_blocks[0x4b64du] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64eu]) g_ram_blocks[0x4b64eu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b64fu]) g_ram_blocks[0x4b64fu] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b650u]) g_ram_blocks[0x4b650u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b651u]) g_ram_blocks[0x4b651u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b652u]) g_ram_blocks[0x4b652u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b653u]) g_ram_blocks[0x4b653u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b677u]) g_ram_blocks[0x4b677u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b678u]) g_ram_blocks[0x4b678u] = mmpork_hot_ext_0c096b1a;
    if (!g_ram_blocks[0x4b679u]) g_ram_blocks[0x4b679u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67au]) g_ram_blocks[0x4b67au] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67bu]) g_ram_blocks[0x4b67bu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67cu]) g_ram_blocks[0x4b67cu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67du]) g_ram_blocks[0x4b67du] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67eu]) g_ram_blocks[0x4b67eu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b67fu]) g_ram_blocks[0x4b67fu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b680u]) g_ram_blocks[0x4b680u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b681u]) g_ram_blocks[0x4b681u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b682u]) g_ram_blocks[0x4b682u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b683u]) g_ram_blocks[0x4b683u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b684u]) g_ram_blocks[0x4b684u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b685u]) g_ram_blocks[0x4b685u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b686u]) g_ram_blocks[0x4b686u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b687u]) g_ram_blocks[0x4b687u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a0u]) g_ram_blocks[0x4b6a0u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a1u]) g_ram_blocks[0x4b6a1u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a2u]) g_ram_blocks[0x4b6a2u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a3u]) g_ram_blocks[0x4b6a3u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a4u]) g_ram_blocks[0x4b6a4u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a5u]) g_ram_blocks[0x4b6a5u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a6u]) g_ram_blocks[0x4b6a6u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a7u]) g_ram_blocks[0x4b6a7u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a8u]) g_ram_blocks[0x4b6a8u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6a9u]) g_ram_blocks[0x4b6a9u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6aau]) g_ram_blocks[0x4b6aau] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6abu]) g_ram_blocks[0x4b6abu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6acu]) g_ram_blocks[0x4b6acu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6adu]) g_ram_blocks[0x4b6adu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6aeu]) g_ram_blocks[0x4b6aeu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6afu]) g_ram_blocks[0x4b6afu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b0u]) g_ram_blocks[0x4b6b0u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b1u]) g_ram_blocks[0x4b6b1u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b2u]) g_ram_blocks[0x4b6b2u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b3u]) g_ram_blocks[0x4b6b3u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b4u]) g_ram_blocks[0x4b6b4u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b5u]) g_ram_blocks[0x4b6b5u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b6u]) g_ram_blocks[0x4b6b6u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b8u]) g_ram_blocks[0x4b6b8u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6b9u]) g_ram_blocks[0x4b6b9u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6bbu]) g_ram_blocks[0x4b6bbu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6bcu]) g_ram_blocks[0x4b6bcu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6bdu]) g_ram_blocks[0x4b6bdu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6beu]) g_ram_blocks[0x4b6beu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6bfu]) g_ram_blocks[0x4b6bfu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c0u]) g_ram_blocks[0x4b6c0u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c1u]) g_ram_blocks[0x4b6c1u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c2u]) g_ram_blocks[0x4b6c2u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c3u]) g_ram_blocks[0x4b6c3u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c4u]) g_ram_blocks[0x4b6c4u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c5u]) g_ram_blocks[0x4b6c5u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c8u]) g_ram_blocks[0x4b6c8u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6c9u]) g_ram_blocks[0x4b6c9u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6cau]) g_ram_blocks[0x4b6cau] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6ccu]) g_ram_blocks[0x4b6ccu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6cdu]) g_ram_blocks[0x4b6cdu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6ceu]) g_ram_blocks[0x4b6ceu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6cfu]) g_ram_blocks[0x4b6cfu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d0u]) g_ram_blocks[0x4b6d0u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d1u]) g_ram_blocks[0x4b6d1u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d2u]) g_ram_blocks[0x4b6d2u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d3u]) g_ram_blocks[0x4b6d3u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d4u]) g_ram_blocks[0x4b6d4u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d5u]) g_ram_blocks[0x4b6d5u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d6u]) g_ram_blocks[0x4b6d6u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b6d7u]) g_ram_blocks[0x4b6d7u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b700u]) g_ram_blocks[0x4b700u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b701u]) g_ram_blocks[0x4b701u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b702u]) g_ram_blocks[0x4b702u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b703u]) g_ram_blocks[0x4b703u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b704u]) g_ram_blocks[0x4b704u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b705u]) g_ram_blocks[0x4b705u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b706u]) g_ram_blocks[0x4b706u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b707u]) g_ram_blocks[0x4b707u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b748u]) g_ram_blocks[0x4b748u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b749u]) g_ram_blocks[0x4b749u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b74au]) g_ram_blocks[0x4b74au] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b74bu]) g_ram_blocks[0x4b74bu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b74du]) g_ram_blocks[0x4b74du] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b74eu]) g_ram_blocks[0x4b74eu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b74fu]) g_ram_blocks[0x4b74fu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b750u]) g_ram_blocks[0x4b750u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b751u]) g_ram_blocks[0x4b751u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b752u]) g_ram_blocks[0x4b752u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b753u]) g_ram_blocks[0x4b753u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b755u]) g_ram_blocks[0x4b755u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b756u]) g_ram_blocks[0x4b756u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b76du]) g_ram_blocks[0x4b76du] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b76eu]) g_ram_blocks[0x4b76eu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b76fu]) g_ram_blocks[0x4b76fu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b770u]) g_ram_blocks[0x4b770u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b771u]) g_ram_blocks[0x4b771u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b772u]) g_ram_blocks[0x4b772u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b773u]) g_ram_blocks[0x4b773u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b774u]) g_ram_blocks[0x4b774u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b775u]) g_ram_blocks[0x4b775u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b776u]) g_ram_blocks[0x4b776u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b777u]) g_ram_blocks[0x4b777u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b778u]) g_ram_blocks[0x4b778u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b779u]) g_ram_blocks[0x4b779u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b77au]) g_ram_blocks[0x4b77au] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x4b77bu]) g_ram_blocks[0x4b77bu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53929u]) g_ram_blocks[0x53929u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392au]) g_ram_blocks[0x5392au] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392bu]) g_ram_blocks[0x5392bu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392cu]) g_ram_blocks[0x5392cu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392du]) g_ram_blocks[0x5392du] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392eu]) g_ram_blocks[0x5392eu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5392fu]) g_ram_blocks[0x5392fu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53931u]) g_ram_blocks[0x53931u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53932u]) g_ram_blocks[0x53932u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53933u]) g_ram_blocks[0x53933u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53934u]) g_ram_blocks[0x53934u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53935u]) g_ram_blocks[0x53935u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53936u]) g_ram_blocks[0x53936u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53937u]) g_ram_blocks[0x53937u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53938u]) g_ram_blocks[0x53938u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53939u]) g_ram_blocks[0x53939u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5393bu]) g_ram_blocks[0x5393bu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5393cu]) g_ram_blocks[0x5393cu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5393du]) g_ram_blocks[0x5393du] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5393eu]) g_ram_blocks[0x5393eu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x5393fu]) g_ram_blocks[0x5393fu] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53940u]) g_ram_blocks[0x53940u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53941u]) g_ram_blocks[0x53941u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53942u]) g_ram_blocks[0x53942u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53944u]) g_ram_blocks[0x53944u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53945u]) g_ram_blocks[0x53945u] = mmpork_hot_ext_0c096cf2;
    if (!g_ram_blocks[0x53946u]) g_ram_blocks[0x53946u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53947u]) g_ram_blocks[0x53947u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53948u]) g_ram_blocks[0x53948u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53949u]) g_ram_blocks[0x53949u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394au]) g_ram_blocks[0x5394au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394bu]) g_ram_blocks[0x5394bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394cu]) g_ram_blocks[0x5394cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394du]) g_ram_blocks[0x5394du] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394eu]) g_ram_blocks[0x5394eu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5394fu]) g_ram_blocks[0x5394fu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53950u]) g_ram_blocks[0x53950u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53951u]) g_ram_blocks[0x53951u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53952u]) g_ram_blocks[0x53952u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53953u]) g_ram_blocks[0x53953u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53954u]) g_ram_blocks[0x53954u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53955u]) g_ram_blocks[0x53955u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b64u]) g_ram_blocks[0x53b64u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b6au]) g_ram_blocks[0x53b6au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b91u]) g_ram_blocks[0x53b91u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b92u]) g_ram_blocks[0x53b92u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b93u]) g_ram_blocks[0x53b93u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b94u]) g_ram_blocks[0x53b94u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b95u]) g_ram_blocks[0x53b95u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b96u]) g_ram_blocks[0x53b96u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53b97u]) g_ram_blocks[0x53b97u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bb8u]) g_ram_blocks[0x53bb8u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bb9u]) g_ram_blocks[0x53bb9u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbau]) g_ram_blocks[0x53bbau] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbbu]) g_ram_blocks[0x53bbbu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbcu]) g_ram_blocks[0x53bbcu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbdu]) g_ram_blocks[0x53bbdu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbeu]) g_ram_blocks[0x53bbeu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bbfu]) g_ram_blocks[0x53bbfu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bc0u]) g_ram_blocks[0x53bc0u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bc1u]) g_ram_blocks[0x53bc1u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bc2u]) g_ram_blocks[0x53bc2u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bc8u]) g_ram_blocks[0x53bc8u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53bc9u]) g_ram_blocks[0x53bc9u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be1u]) g_ram_blocks[0x53be1u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be2u]) g_ram_blocks[0x53be2u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be3u]) g_ram_blocks[0x53be3u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be4u]) g_ram_blocks[0x53be4u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be5u]) g_ram_blocks[0x53be5u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be6u]) g_ram_blocks[0x53be6u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53be7u]) g_ram_blocks[0x53be7u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c38u]) g_ram_blocks[0x53c38u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c39u]) g_ram_blocks[0x53c39u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3au]) g_ram_blocks[0x53c3au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3bu]) g_ram_blocks[0x53c3bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3cu]) g_ram_blocks[0x53c3cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3du]) g_ram_blocks[0x53c3du] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3eu]) g_ram_blocks[0x53c3eu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c3fu]) g_ram_blocks[0x53c3fu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c40u]) g_ram_blocks[0x53c40u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c41u]) g_ram_blocks[0x53c41u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c42u]) g_ram_blocks[0x53c42u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c43u]) g_ram_blocks[0x53c43u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c44u]) g_ram_blocks[0x53c44u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c45u]) g_ram_blocks[0x53c45u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c46u]) g_ram_blocks[0x53c46u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c47u]) g_ram_blocks[0x53c47u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c48u]) g_ram_blocks[0x53c48u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c49u]) g_ram_blocks[0x53c49u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c4au]) g_ram_blocks[0x53c4au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c78u]) g_ram_blocks[0x53c78u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c79u]) g_ram_blocks[0x53c79u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7au]) g_ram_blocks[0x53c7au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7bu]) g_ram_blocks[0x53c7bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7cu]) g_ram_blocks[0x53c7cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7du]) g_ram_blocks[0x53c7du] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7eu]) g_ram_blocks[0x53c7eu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c7fu]) g_ram_blocks[0x53c7fu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c80u]) g_ram_blocks[0x53c80u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c81u]) g_ram_blocks[0x53c81u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c82u]) g_ram_blocks[0x53c82u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c83u]) g_ram_blocks[0x53c83u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c84u]) g_ram_blocks[0x53c84u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c85u]) g_ram_blocks[0x53c85u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c86u]) g_ram_blocks[0x53c86u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c88u]) g_ram_blocks[0x53c88u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c89u]) g_ram_blocks[0x53c89u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c8au]) g_ram_blocks[0x53c8au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c8bu]) g_ram_blocks[0x53c8bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c8cu]) g_ram_blocks[0x53c8cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c8du]) g_ram_blocks[0x53c8du] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c8eu]) g_ram_blocks[0x53c8eu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c90u]) g_ram_blocks[0x53c90u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c91u]) g_ram_blocks[0x53c91u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53c92u]) g_ram_blocks[0x53c92u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53cabu]) g_ram_blocks[0x53cabu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53d64u]) g_ram_blocks[0x53d64u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53d65u]) g_ram_blocks[0x53d65u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53d66u]) g_ram_blocks[0x53d66u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x53d67u]) g_ram_blocks[0x53d67u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54840u]) g_ram_blocks[0x54840u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54841u]) g_ram_blocks[0x54841u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54842u]) g_ram_blocks[0x54842u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54843u]) g_ram_blocks[0x54843u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54845u]) g_ram_blocks[0x54845u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54846u]) g_ram_blocks[0x54846u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54847u]) g_ram_blocks[0x54847u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54848u]) g_ram_blocks[0x54848u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x54852u]) g_ram_blocks[0x54852u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5485au]) g_ram_blocks[0x5485au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5485bu]) g_ram_blocks[0x5485bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5485cu]) g_ram_blocks[0x5485cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x552bfu]) g_ram_blocks[0x552bfu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x552c0u]) g_ram_blocks[0x552c0u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x552c1u]) g_ram_blocks[0x552c1u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x553fcu]) g_ram_blocks[0x553fcu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x553fdu]) g_ram_blocks[0x553fdu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x55454u]) g_ram_blocks[0x55454u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x55455u]) g_ram_blocks[0x55455u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58741u]) g_ram_blocks[0x58741u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58742u]) g_ram_blocks[0x58742u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58743u]) g_ram_blocks[0x58743u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58744u]) g_ram_blocks[0x58744u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58745u]) g_ram_blocks[0x58745u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58746u]) g_ram_blocks[0x58746u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58747u]) g_ram_blocks[0x58747u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58748u]) g_ram_blocks[0x58748u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x58749u]) g_ram_blocks[0x58749u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5874au]) g_ram_blocks[0x5874au] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5874bu]) g_ram_blocks[0x5874bu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5874cu]) g_ram_blocks[0x5874cu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5874du]) g_ram_blocks[0x5874du] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x5874eu]) g_ram_blocks[0x5874eu] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x589d8u]) g_ram_blocks[0x589d8u] = mmpork_hot_ext_0c0a728c;
    if (!g_ram_blocks[0x589ffu]) g_ram_blocks[0x589ffu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a00u]) g_ram_blocks[0x58a00u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a01u]) g_ram_blocks[0x58a01u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a0eu]) g_ram_blocks[0x58a0eu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a0fu]) g_ram_blocks[0x58a0fu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a10u]) g_ram_blocks[0x58a10u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a11u]) g_ram_blocks[0x58a11u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a12u]) g_ram_blocks[0x58a12u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a13u]) g_ram_blocks[0x58a13u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a14u]) g_ram_blocks[0x58a14u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a15u]) g_ram_blocks[0x58a15u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a16u]) g_ram_blocks[0x58a16u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a17u]) g_ram_blocks[0x58a17u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a18u]) g_ram_blocks[0x58a18u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a19u]) g_ram_blocks[0x58a19u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a1au]) g_ram_blocks[0x58a1au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a1bu]) g_ram_blocks[0x58a1bu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a1cu]) g_ram_blocks[0x58a1cu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a34u]) g_ram_blocks[0x58a34u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a38u]) g_ram_blocks[0x58a38u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a39u]) g_ram_blocks[0x58a39u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a3au]) g_ram_blocks[0x58a3au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a43u]) g_ram_blocks[0x58a43u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5au]) g_ram_blocks[0x58a5au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5bu]) g_ram_blocks[0x58a5bu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5cu]) g_ram_blocks[0x58a5cu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5du]) g_ram_blocks[0x58a5du] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5eu]) g_ram_blocks[0x58a5eu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a5fu]) g_ram_blocks[0x58a5fu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a60u]) g_ram_blocks[0x58a60u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a61u]) g_ram_blocks[0x58a61u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a62u]) g_ram_blocks[0x58a62u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a63u]) g_ram_blocks[0x58a63u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a64u]) g_ram_blocks[0x58a64u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a70u]) g_ram_blocks[0x58a70u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a71u]) g_ram_blocks[0x58a71u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58a72u]) g_ram_blocks[0x58a72u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58abeu]) g_ram_blocks[0x58abeu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58acau]) g_ram_blocks[0x58acau] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58acbu]) g_ram_blocks[0x58acbu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58accu]) g_ram_blocks[0x58accu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58acdu]) g_ram_blocks[0x58acdu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af0u]) g_ram_blocks[0x58af0u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af1u]) g_ram_blocks[0x58af1u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af2u]) g_ram_blocks[0x58af2u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af3u]) g_ram_blocks[0x58af3u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af4u]) g_ram_blocks[0x58af4u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af5u]) g_ram_blocks[0x58af5u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af6u]) g_ram_blocks[0x58af6u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58af7u]) g_ram_blocks[0x58af7u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b13u]) g_ram_blocks[0x58b13u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b15u]) g_ram_blocks[0x58b15u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b16u]) g_ram_blocks[0x58b16u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b32u]) g_ram_blocks[0x58b32u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b33u]) g_ram_blocks[0x58b33u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b34u]) g_ram_blocks[0x58b34u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b35u]) g_ram_blocks[0x58b35u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b3bu]) g_ram_blocks[0x58b3bu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b52u]) g_ram_blocks[0x58b52u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b53u]) g_ram_blocks[0x58b53u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b54u]) g_ram_blocks[0x58b54u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b55u]) g_ram_blocks[0x58b55u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b56u]) g_ram_blocks[0x58b56u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b57u]) g_ram_blocks[0x58b57u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b58u]) g_ram_blocks[0x58b58u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b59u]) g_ram_blocks[0x58b59u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b5au]) g_ram_blocks[0x58b5au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b5bu]) g_ram_blocks[0x58b5bu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58b5cu]) g_ram_blocks[0x58b5cu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bb8u]) g_ram_blocks[0x58bb8u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bc7u]) g_ram_blocks[0x58bc7u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bc8u]) g_ram_blocks[0x58bc8u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bc9u]) g_ram_blocks[0x58bc9u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bcau]) g_ram_blocks[0x58bcau] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bcbu]) g_ram_blocks[0x58bcbu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58bccu]) g_ram_blocks[0x58bccu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58d48u]) g_ram_blocks[0x58d48u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58d49u]) g_ram_blocks[0x58d49u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58d4au]) g_ram_blocks[0x58d4au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58dc8u]) g_ram_blocks[0x58dc8u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58dc9u]) g_ram_blocks[0x58dc9u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58dcau]) g_ram_blocks[0x58dcau] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58deeu]) g_ram_blocks[0x58deeu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58defu]) g_ram_blocks[0x58defu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58df1u]) g_ram_blocks[0x58df1u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58df8u]) g_ram_blocks[0x58df8u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58df9u]) g_ram_blocks[0x58df9u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58dfau]) g_ram_blocks[0x58dfau] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58dfbu]) g_ram_blocks[0x58dfbu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e28u]) g_ram_blocks[0x58e28u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e29u]) g_ram_blocks[0x58e29u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e2au]) g_ram_blocks[0x58e2au] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e45u]) g_ram_blocks[0x58e45u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e46u]) g_ram_blocks[0x58e46u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e47u]) g_ram_blocks[0x58e47u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e48u]) g_ram_blocks[0x58e48u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58e49u]) g_ram_blocks[0x58e49u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58f3du]) g_ram_blocks[0x58f3du] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x58f52u]) g_ram_blocks[0x58f52u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59000u]) g_ram_blocks[0x59000u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59001u]) g_ram_blocks[0x59001u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59002u]) g_ram_blocks[0x59002u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59003u]) g_ram_blocks[0x59003u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59010u]) g_ram_blocks[0x59010u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59011u]) g_ram_blocks[0x59011u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59012u]) g_ram_blocks[0x59012u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59013u]) g_ram_blocks[0x59013u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59014u]) g_ram_blocks[0x59014u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59015u]) g_ram_blocks[0x59015u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59016u]) g_ram_blocks[0x59016u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59017u]) g_ram_blocks[0x59017u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59020u]) g_ram_blocks[0x59020u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59021u]) g_ram_blocks[0x59021u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59022u]) g_ram_blocks[0x59022u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59023u]) g_ram_blocks[0x59023u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59024u]) g_ram_blocks[0x59024u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59025u]) g_ram_blocks[0x59025u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59026u]) g_ram_blocks[0x59026u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590f8u]) g_ram_blocks[0x590f8u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590f9u]) g_ram_blocks[0x590f9u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590fau]) g_ram_blocks[0x590fau] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590fbu]) g_ram_blocks[0x590fbu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590fcu]) g_ram_blocks[0x590fcu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590fdu]) g_ram_blocks[0x590fdu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590feu]) g_ram_blocks[0x590feu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x590ffu]) g_ram_blocks[0x590ffu] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59100u]) g_ram_blocks[0x59100u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59101u]) g_ram_blocks[0x59101u] = mmpork_hot_ext_0c0b13fe;
    if (!g_ram_blocks[0x59155u]) g_ram_blocks[0x59155u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x59156u]) g_ram_blocks[0x59156u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x59157u]) g_ram_blocks[0x59157u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x59158u]) g_ram_blocks[0x59158u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x59159u]) g_ram_blocks[0x59159u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5915au]) g_ram_blocks[0x5915au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e39cu]) g_ram_blocks[0x5e39cu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e39du]) g_ram_blocks[0x5e39du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e39eu]) g_ram_blocks[0x5e39eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e43du]) g_ram_blocks[0x5e43du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e43eu]) g_ram_blocks[0x5e43eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e43fu]) g_ram_blocks[0x5e43fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4e7u]) g_ram_blocks[0x5e4e7u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4e8u]) g_ram_blocks[0x5e4e8u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4e9u]) g_ram_blocks[0x5e4e9u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4eau]) g_ram_blocks[0x5e4eau] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4ebu]) g_ram_blocks[0x5e4ebu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4ecu]) g_ram_blocks[0x5e4ecu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4edu]) g_ram_blocks[0x5e4edu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4eeu]) g_ram_blocks[0x5e4eeu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e4efu]) g_ram_blocks[0x5e4efu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e57du]) g_ram_blocks[0x5e57du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e57eu]) g_ram_blocks[0x5e57eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e57fu]) g_ram_blocks[0x5e57fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e580u]) g_ram_blocks[0x5e580u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e581u]) g_ram_blocks[0x5e581u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e582u]) g_ram_blocks[0x5e582u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e583u]) g_ram_blocks[0x5e583u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e584u]) g_ram_blocks[0x5e584u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e588u]) g_ram_blocks[0x5e588u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e589u]) g_ram_blocks[0x5e589u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e58au]) g_ram_blocks[0x5e58au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59au]) g_ram_blocks[0x5e59au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59bu]) g_ram_blocks[0x5e59bu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59cu]) g_ram_blocks[0x5e59cu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59du]) g_ram_blocks[0x5e59du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59eu]) g_ram_blocks[0x5e59eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e59fu]) g_ram_blocks[0x5e59fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5a0u]) g_ram_blocks[0x5e5a0u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5a1u]) g_ram_blocks[0x5e5a1u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5a2u]) g_ram_blocks[0x5e5a2u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5a3u]) g_ram_blocks[0x5e5a3u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5a4u]) g_ram_blocks[0x5e5a4u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5abu]) g_ram_blocks[0x5e5abu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5acu]) g_ram_blocks[0x5e5acu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5adu]) g_ram_blocks[0x5e5adu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5aeu]) g_ram_blocks[0x5e5aeu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5afu]) g_ram_blocks[0x5e5afu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5b1u]) g_ram_blocks[0x5e5b1u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5b2u]) g_ram_blocks[0x5e5b2u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5b3u]) g_ram_blocks[0x5e5b3u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5c6u]) g_ram_blocks[0x5e5c6u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e5c7u]) g_ram_blocks[0x5e5c7u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e610u]) g_ram_blocks[0x5e610u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e611u]) g_ram_blocks[0x5e611u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e612u]) g_ram_blocks[0x5e612u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e613u]) g_ram_blocks[0x5e613u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e614u]) g_ram_blocks[0x5e614u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e628u]) g_ram_blocks[0x5e628u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e629u]) g_ram_blocks[0x5e629u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62au]) g_ram_blocks[0x5e62au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62bu]) g_ram_blocks[0x5e62bu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62cu]) g_ram_blocks[0x5e62cu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62du]) g_ram_blocks[0x5e62du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62eu]) g_ram_blocks[0x5e62eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e62fu]) g_ram_blocks[0x5e62fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e630u]) g_ram_blocks[0x5e630u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e631u]) g_ram_blocks[0x5e631u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e632u]) g_ram_blocks[0x5e632u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e633u]) g_ram_blocks[0x5e633u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e634u]) g_ram_blocks[0x5e634u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e635u]) g_ram_blocks[0x5e635u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e636u]) g_ram_blocks[0x5e636u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e637u]) g_ram_blocks[0x5e637u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e638u]) g_ram_blocks[0x5e638u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e639u]) g_ram_blocks[0x5e639u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63au]) g_ram_blocks[0x5e63au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63bu]) g_ram_blocks[0x5e63bu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63cu]) g_ram_blocks[0x5e63cu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63du]) g_ram_blocks[0x5e63du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63eu]) g_ram_blocks[0x5e63eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e63fu]) g_ram_blocks[0x5e63fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e640u]) g_ram_blocks[0x5e640u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e650u]) g_ram_blocks[0x5e650u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e651u]) g_ram_blocks[0x5e651u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e652u]) g_ram_blocks[0x5e652u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e668u]) g_ram_blocks[0x5e668u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e669u]) g_ram_blocks[0x5e669u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66au]) g_ram_blocks[0x5e66au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66bu]) g_ram_blocks[0x5e66bu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66cu]) g_ram_blocks[0x5e66cu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66du]) g_ram_blocks[0x5e66du] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66eu]) g_ram_blocks[0x5e66eu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e66fu]) g_ram_blocks[0x5e66fu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e670u]) g_ram_blocks[0x5e670u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e671u]) g_ram_blocks[0x5e671u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e672u]) g_ram_blocks[0x5e672u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e673u]) g_ram_blocks[0x5e673u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e698u]) g_ram_blocks[0x5e698u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e699u]) g_ram_blocks[0x5e699u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e69au]) g_ram_blocks[0x5e69au] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e69bu]) g_ram_blocks[0x5e69bu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6d8u]) g_ram_blocks[0x5e6d8u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6d9u]) g_ram_blocks[0x5e6d9u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6dau]) g_ram_blocks[0x5e6dau] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6dbu]) g_ram_blocks[0x5e6dbu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6dcu]) g_ram_blocks[0x5e6dcu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6ddu]) g_ram_blocks[0x5e6ddu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6deu]) g_ram_blocks[0x5e6deu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6dfu]) g_ram_blocks[0x5e6dfu] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e0u]) g_ram_blocks[0x5e6e0u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e1u]) g_ram_blocks[0x5e6e1u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e3u]) g_ram_blocks[0x5e6e3u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e4u]) g_ram_blocks[0x5e6e4u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e5u]) g_ram_blocks[0x5e6e5u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e6u]) g_ram_blocks[0x5e6e6u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e7u]) g_ram_blocks[0x5e6e7u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e8u]) g_ram_blocks[0x5e6e8u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e6e9u]) g_ram_blocks[0x5e6e9u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e757u]) g_ram_blocks[0x5e757u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e760u]) g_ram_blocks[0x5e760u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e761u]) g_ram_blocks[0x5e761u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e762u]) g_ram_blocks[0x5e762u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e763u]) g_ram_blocks[0x5e763u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e764u]) g_ram_blocks[0x5e764u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e765u]) g_ram_blocks[0x5e765u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e766u]) g_ram_blocks[0x5e766u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e767u]) g_ram_blocks[0x5e767u] = mmpork_hot_ext_0c0b22aa;
    if (!g_ram_blocks[0x5e768u]) g_ram_blocks[0x5e768u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e769u]) g_ram_blocks[0x5e769u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76au]) g_ram_blocks[0x5e76au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76bu]) g_ram_blocks[0x5e76bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76cu]) g_ram_blocks[0x5e76cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76du]) g_ram_blocks[0x5e76du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76eu]) g_ram_blocks[0x5e76eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e76fu]) g_ram_blocks[0x5e76fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e770u]) g_ram_blocks[0x5e770u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e771u]) g_ram_blocks[0x5e771u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e778u]) g_ram_blocks[0x5e778u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e779u]) g_ram_blocks[0x5e779u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e77au]) g_ram_blocks[0x5e77au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e77bu]) g_ram_blocks[0x5e77bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e77cu]) g_ram_blocks[0x5e77cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e77du]) g_ram_blocks[0x5e77du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e77eu]) g_ram_blocks[0x5e77eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b0u]) g_ram_blocks[0x5e7b0u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b1u]) g_ram_blocks[0x5e7b1u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b2u]) g_ram_blocks[0x5e7b2u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b3u]) g_ram_blocks[0x5e7b3u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b4u]) g_ram_blocks[0x5e7b4u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b5u]) g_ram_blocks[0x5e7b5u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b6u]) g_ram_blocks[0x5e7b6u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b7u]) g_ram_blocks[0x5e7b7u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b8u]) g_ram_blocks[0x5e7b8u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7b9u]) g_ram_blocks[0x5e7b9u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7bau]) g_ram_blocks[0x5e7bau] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7bbu]) g_ram_blocks[0x5e7bbu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7bcu]) g_ram_blocks[0x5e7bcu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c0u]) g_ram_blocks[0x5e7c0u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c1u]) g_ram_blocks[0x5e7c1u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c2u]) g_ram_blocks[0x5e7c2u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c3u]) g_ram_blocks[0x5e7c3u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c4u]) g_ram_blocks[0x5e7c4u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7c5u]) g_ram_blocks[0x5e7c5u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7e9u]) g_ram_blocks[0x5e7e9u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7eau]) g_ram_blocks[0x5e7eau] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7ebu]) g_ram_blocks[0x5e7ebu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7ecu]) g_ram_blocks[0x5e7ecu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7edu]) g_ram_blocks[0x5e7edu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7eeu]) g_ram_blocks[0x5e7eeu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7efu]) g_ram_blocks[0x5e7efu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f0u]) g_ram_blocks[0x5e7f0u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f1u]) g_ram_blocks[0x5e7f1u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f2u]) g_ram_blocks[0x5e7f2u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f3u]) g_ram_blocks[0x5e7f3u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f4u]) g_ram_blocks[0x5e7f4u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f5u]) g_ram_blocks[0x5e7f5u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7f9u]) g_ram_blocks[0x5e7f9u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e7fau]) g_ram_blocks[0x5e7fau] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e800u]) g_ram_blocks[0x5e800u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e801u]) g_ram_blocks[0x5e801u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e802u]) g_ram_blocks[0x5e802u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e803u]) g_ram_blocks[0x5e803u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e804u]) g_ram_blocks[0x5e804u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e805u]) g_ram_blocks[0x5e805u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e807u]) g_ram_blocks[0x5e807u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e809u]) g_ram_blocks[0x5e809u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80au]) g_ram_blocks[0x5e80au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80bu]) g_ram_blocks[0x5e80bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80cu]) g_ram_blocks[0x5e80cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80du]) g_ram_blocks[0x5e80du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80eu]) g_ram_blocks[0x5e80eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e80fu]) g_ram_blocks[0x5e80fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e810u]) g_ram_blocks[0x5e810u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e811u]) g_ram_blocks[0x5e811u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e812u]) g_ram_blocks[0x5e812u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e813u]) g_ram_blocks[0x5e813u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e818u]) g_ram_blocks[0x5e818u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e819u]) g_ram_blocks[0x5e819u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81au]) g_ram_blocks[0x5e81au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81bu]) g_ram_blocks[0x5e81bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81cu]) g_ram_blocks[0x5e81cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81du]) g_ram_blocks[0x5e81du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81eu]) g_ram_blocks[0x5e81eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e81fu]) g_ram_blocks[0x5e81fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e820u]) g_ram_blocks[0x5e820u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e828u]) g_ram_blocks[0x5e828u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e829u]) g_ram_blocks[0x5e829u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82au]) g_ram_blocks[0x5e82au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82bu]) g_ram_blocks[0x5e82bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82cu]) g_ram_blocks[0x5e82cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82du]) g_ram_blocks[0x5e82du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82eu]) g_ram_blocks[0x5e82eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e82fu]) g_ram_blocks[0x5e82fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e878u]) g_ram_blocks[0x5e878u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e879u]) g_ram_blocks[0x5e879u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87au]) g_ram_blocks[0x5e87au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87bu]) g_ram_blocks[0x5e87bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87cu]) g_ram_blocks[0x5e87cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87du]) g_ram_blocks[0x5e87du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87eu]) g_ram_blocks[0x5e87eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e87fu]) g_ram_blocks[0x5e87fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e880u]) g_ram_blocks[0x5e880u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e881u]) g_ram_blocks[0x5e881u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e882u]) g_ram_blocks[0x5e882u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e883u]) g_ram_blocks[0x5e883u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e884u]) g_ram_blocks[0x5e884u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e885u]) g_ram_blocks[0x5e885u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e886u]) g_ram_blocks[0x5e886u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e887u]) g_ram_blocks[0x5e887u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e888u]) g_ram_blocks[0x5e888u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e889u]) g_ram_blocks[0x5e889u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88au]) g_ram_blocks[0x5e88au] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88bu]) g_ram_blocks[0x5e88bu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88cu]) g_ram_blocks[0x5e88cu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88du]) g_ram_blocks[0x5e88du] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88eu]) g_ram_blocks[0x5e88eu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e88fu]) g_ram_blocks[0x5e88fu] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e890u]) g_ram_blocks[0x5e890u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e891u]) g_ram_blocks[0x5e891u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e892u]) g_ram_blocks[0x5e892u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e893u]) g_ram_blocks[0x5e893u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e894u]) g_ram_blocks[0x5e894u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e895u]) g_ram_blocks[0x5e895u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e896u]) g_ram_blocks[0x5e896u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e897u]) g_ram_blocks[0x5e897u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e898u]) g_ram_blocks[0x5e898u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e899u]) g_ram_blocks[0x5e899u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a0u]) g_ram_blocks[0x5e8a0u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a1u]) g_ram_blocks[0x5e8a1u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a2u]) g_ram_blocks[0x5e8a2u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a3u]) g_ram_blocks[0x5e8a3u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a4u]) g_ram_blocks[0x5e8a4u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a5u]) g_ram_blocks[0x5e8a5u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a6u]) g_ram_blocks[0x5e8a6u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a7u]) g_ram_blocks[0x5e8a7u] = mmpork_hot_ext_0c0bced0;
    if (!g_ram_blocks[0x5e8a8u]) g_ram_blocks[0x5e8a8u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d0u]) g_ram_blocks[0x5e8d0u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d1u]) g_ram_blocks[0x5e8d1u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d2u]) g_ram_blocks[0x5e8d2u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d3u]) g_ram_blocks[0x5e8d3u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d4u]) g_ram_blocks[0x5e8d4u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d5u]) g_ram_blocks[0x5e8d5u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d6u]) g_ram_blocks[0x5e8d6u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d7u]) g_ram_blocks[0x5e8d7u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d8u]) g_ram_blocks[0x5e8d8u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8d9u]) g_ram_blocks[0x5e8d9u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8dau]) g_ram_blocks[0x5e8dau] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8dcu]) g_ram_blocks[0x5e8dcu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8ddu]) g_ram_blocks[0x5e8ddu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8deu]) g_ram_blocks[0x5e8deu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8dfu]) g_ram_blocks[0x5e8dfu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8e8u]) g_ram_blocks[0x5e8e8u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8e9u]) g_ram_blocks[0x5e8e9u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8eau]) g_ram_blocks[0x5e8eau] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f0u]) g_ram_blocks[0x5e8f0u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f1u]) g_ram_blocks[0x5e8f1u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f2u]) g_ram_blocks[0x5e8f2u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f3u]) g_ram_blocks[0x5e8f3u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f4u]) g_ram_blocks[0x5e8f4u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f5u]) g_ram_blocks[0x5e8f5u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f6u]) g_ram_blocks[0x5e8f6u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f7u]) g_ram_blocks[0x5e8f7u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f8u]) g_ram_blocks[0x5e8f8u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8f9u]) g_ram_blocks[0x5e8f9u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8fau]) g_ram_blocks[0x5e8fau] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8fbu]) g_ram_blocks[0x5e8fbu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8fcu]) g_ram_blocks[0x5e8fcu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8fdu]) g_ram_blocks[0x5e8fdu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8feu]) g_ram_blocks[0x5e8feu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e8ffu]) g_ram_blocks[0x5e8ffu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e900u]) g_ram_blocks[0x5e900u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e901u]) g_ram_blocks[0x5e901u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e910u]) g_ram_blocks[0x5e910u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e911u]) g_ram_blocks[0x5e911u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e912u]) g_ram_blocks[0x5e912u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e913u]) g_ram_blocks[0x5e913u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e918u]) g_ram_blocks[0x5e918u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e919u]) g_ram_blocks[0x5e919u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91au]) g_ram_blocks[0x5e91au] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91bu]) g_ram_blocks[0x5e91bu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91cu]) g_ram_blocks[0x5e91cu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91du]) g_ram_blocks[0x5e91du] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91eu]) g_ram_blocks[0x5e91eu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e91fu]) g_ram_blocks[0x5e91fu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e920u]) g_ram_blocks[0x5e920u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e921u]) g_ram_blocks[0x5e921u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e923u]) g_ram_blocks[0x5e923u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e924u]) g_ram_blocks[0x5e924u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e925u]) g_ram_blocks[0x5e925u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e926u]) g_ram_blocks[0x5e926u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e927u]) g_ram_blocks[0x5e927u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e928u]) g_ram_blocks[0x5e928u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e929u]) g_ram_blocks[0x5e929u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e92au]) g_ram_blocks[0x5e92au] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e92bu]) g_ram_blocks[0x5e92bu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5e92cu]) g_ram_blocks[0x5e92cu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea01u]) g_ram_blocks[0x5ea01u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea20u]) g_ram_blocks[0x5ea20u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea21u]) g_ram_blocks[0x5ea21u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea35u]) g_ram_blocks[0x5ea35u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea36u]) g_ram_blocks[0x5ea36u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea50u]) g_ram_blocks[0x5ea50u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea51u]) g_ram_blocks[0x5ea51u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea58u]) g_ram_blocks[0x5ea58u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea59u]) g_ram_blocks[0x5ea59u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea5au]) g_ram_blocks[0x5ea5au] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea60u]) g_ram_blocks[0x5ea60u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea61u]) g_ram_blocks[0x5ea61u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ea62u]) g_ram_blocks[0x5ea62u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eac2u]) g_ram_blocks[0x5eac2u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eac3u]) g_ram_blocks[0x5eac3u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eac4u]) g_ram_blocks[0x5eac4u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eac5u]) g_ram_blocks[0x5eac5u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eac6u]) g_ram_blocks[0x5eac6u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb30u]) g_ram_blocks[0x5eb30u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb31u]) g_ram_blocks[0x5eb31u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb32u]) g_ram_blocks[0x5eb32u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb33u]) g_ram_blocks[0x5eb33u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb34u]) g_ram_blocks[0x5eb34u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb35u]) g_ram_blocks[0x5eb35u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb36u]) g_ram_blocks[0x5eb36u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb37u]) g_ram_blocks[0x5eb37u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb38u]) g_ram_blocks[0x5eb38u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb39u]) g_ram_blocks[0x5eb39u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3au]) g_ram_blocks[0x5eb3au] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3bu]) g_ram_blocks[0x5eb3bu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3cu]) g_ram_blocks[0x5eb3cu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3du]) g_ram_blocks[0x5eb3du] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3eu]) g_ram_blocks[0x5eb3eu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb3fu]) g_ram_blocks[0x5eb3fu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb40u]) g_ram_blocks[0x5eb40u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb41u]) g_ram_blocks[0x5eb41u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb42u]) g_ram_blocks[0x5eb42u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb43u]) g_ram_blocks[0x5eb43u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb44u]) g_ram_blocks[0x5eb44u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb45u]) g_ram_blocks[0x5eb45u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb46u]) g_ram_blocks[0x5eb46u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb47u]) g_ram_blocks[0x5eb47u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb49u]) g_ram_blocks[0x5eb49u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb4au]) g_ram_blocks[0x5eb4au] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5eb9eu]) g_ram_blocks[0x5eb9eu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebe8u]) g_ram_blocks[0x5ebe8u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebe9u]) g_ram_blocks[0x5ebe9u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebeau]) g_ram_blocks[0x5ebeau] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebebu]) g_ram_blocks[0x5ebebu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebecu]) g_ram_blocks[0x5ebecu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebedu]) g_ram_blocks[0x5ebedu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebeeu]) g_ram_blocks[0x5ebeeu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebefu]) g_ram_blocks[0x5ebefu] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf0u]) g_ram_blocks[0x5ebf0u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf1u]) g_ram_blocks[0x5ebf1u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf2u]) g_ram_blocks[0x5ebf2u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf3u]) g_ram_blocks[0x5ebf3u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf4u]) g_ram_blocks[0x5ebf4u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf5u]) g_ram_blocks[0x5ebf5u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf6u]) g_ram_blocks[0x5ebf6u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ebf7u]) g_ram_blocks[0x5ebf7u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec30u]) g_ram_blocks[0x5ec30u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec31u]) g_ram_blocks[0x5ec31u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec32u]) g_ram_blocks[0x5ec32u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec33u]) g_ram_blocks[0x5ec33u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec34u]) g_ram_blocks[0x5ec34u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec35u]) g_ram_blocks[0x5ec35u] = mmpork_hot_ext_0c0bd150;
    if (!g_ram_blocks[0x5ec36u]) g_ram_blocks[0x5ec36u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec37u]) g_ram_blocks[0x5ec37u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec38u]) g_ram_blocks[0x5ec38u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec39u]) g_ram_blocks[0x5ec39u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec3au]) g_ram_blocks[0x5ec3au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec3bu]) g_ram_blocks[0x5ec3bu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec3cu]) g_ram_blocks[0x5ec3cu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec40u]) g_ram_blocks[0x5ec40u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec41u]) g_ram_blocks[0x5ec41u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec42u]) g_ram_blocks[0x5ec42u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec43u]) g_ram_blocks[0x5ec43u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec44u]) g_ram_blocks[0x5ec44u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec45u]) g_ram_blocks[0x5ec45u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec46u]) g_ram_blocks[0x5ec46u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec47u]) g_ram_blocks[0x5ec47u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec48u]) g_ram_blocks[0x5ec48u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec49u]) g_ram_blocks[0x5ec49u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec4au]) g_ram_blocks[0x5ec4au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ec98u]) g_ram_blocks[0x5ec98u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ecc8u]) g_ram_blocks[0x5ecc8u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ecc9u]) g_ram_blocks[0x5ecc9u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ed78u]) g_ram_blocks[0x5ed78u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ed79u]) g_ram_blocks[0x5ed79u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ed7au]) g_ram_blocks[0x5ed7au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ed7bu]) g_ram_blocks[0x5ed7bu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda0u]) g_ram_blocks[0x5eda0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda1u]) g_ram_blocks[0x5eda1u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda2u]) g_ram_blocks[0x5eda2u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda3u]) g_ram_blocks[0x5eda3u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda4u]) g_ram_blocks[0x5eda4u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda5u]) g_ram_blocks[0x5eda5u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda6u]) g_ram_blocks[0x5eda6u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda7u]) g_ram_blocks[0x5eda7u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda8u]) g_ram_blocks[0x5eda8u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5eda9u]) g_ram_blocks[0x5eda9u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edaau]) g_ram_blocks[0x5edaau] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edabu]) g_ram_blocks[0x5edabu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edacu]) g_ram_blocks[0x5edacu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edadu]) g_ram_blocks[0x5edadu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edaeu]) g_ram_blocks[0x5edaeu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edafu]) g_ram_blocks[0x5edafu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edb0u]) g_ram_blocks[0x5edb0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5edb1u]) g_ram_blocks[0x5edb1u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ede4u]) g_ram_blocks[0x5ede4u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ede5u]) g_ram_blocks[0x5ede5u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee3du]) g_ram_blocks[0x5ee3du] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee54u]) g_ram_blocks[0x5ee54u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee55u]) g_ram_blocks[0x5ee55u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee56u]) g_ram_blocks[0x5ee56u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee57u]) g_ram_blocks[0x5ee57u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee58u]) g_ram_blocks[0x5ee58u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee59u]) g_ram_blocks[0x5ee59u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee5au]) g_ram_blocks[0x5ee5au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee5bu]) g_ram_blocks[0x5ee5bu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee5cu]) g_ram_blocks[0x5ee5cu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee5eu]) g_ram_blocks[0x5ee5eu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee5fu]) g_ram_blocks[0x5ee5fu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee60u]) g_ram_blocks[0x5ee60u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee61u]) g_ram_blocks[0x5ee61u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee62u]) g_ram_blocks[0x5ee62u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ee63u]) g_ram_blocks[0x5ee63u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ef4au]) g_ram_blocks[0x5ef4au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ef4bu]) g_ram_blocks[0x5ef4bu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5ef4cu]) g_ram_blocks[0x5ef4cu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f021u]) g_ram_blocks[0x5f021u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0b9u]) g_ram_blocks[0x5f0b9u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0bau]) g_ram_blocks[0x5f0bau] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0bbu]) g_ram_blocks[0x5f0bbu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0bcu]) g_ram_blocks[0x5f0bcu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0beu]) g_ram_blocks[0x5f0beu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0bfu]) g_ram_blocks[0x5f0bfu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0c0u]) g_ram_blocks[0x5f0c0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0d8u]) g_ram_blocks[0x5f0d8u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0d9u]) g_ram_blocks[0x5f0d9u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0dau]) g_ram_blocks[0x5f0dau] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0dbu]) g_ram_blocks[0x5f0dbu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0dcu]) g_ram_blocks[0x5f0dcu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0ddu]) g_ram_blocks[0x5f0ddu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0deu]) g_ram_blocks[0x5f0deu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0dfu]) g_ram_blocks[0x5f0dfu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e0u]) g_ram_blocks[0x5f0e0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e1u]) g_ram_blocks[0x5f0e1u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e2u]) g_ram_blocks[0x5f0e2u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e3u]) g_ram_blocks[0x5f0e3u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e4u]) g_ram_blocks[0x5f0e4u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e5u]) g_ram_blocks[0x5f0e5u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e6u]) g_ram_blocks[0x5f0e6u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e7u]) g_ram_blocks[0x5f0e7u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e8u]) g_ram_blocks[0x5f0e8u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0e9u]) g_ram_blocks[0x5f0e9u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0eau]) g_ram_blocks[0x5f0eau] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0ebu]) g_ram_blocks[0x5f0ebu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f0ecu]) g_ram_blocks[0x5f0ecu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f13eu]) g_ram_blocks[0x5f13eu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f13fu]) g_ram_blocks[0x5f13fu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f148u]) g_ram_blocks[0x5f148u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f149u]) g_ram_blocks[0x5f149u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f14au]) g_ram_blocks[0x5f14au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f1a0u]) g_ram_blocks[0x5f1a0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f3cbu]) g_ram_blocks[0x5f3cbu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f47eu]) g_ram_blocks[0x5f47eu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f546u]) g_ram_blocks[0x5f546u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f547u]) g_ram_blocks[0x5f547u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f548u]) g_ram_blocks[0x5f548u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f549u]) g_ram_blocks[0x5f549u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f54au]) g_ram_blocks[0x5f54au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f54cu]) g_ram_blocks[0x5f54cu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f54du]) g_ram_blocks[0x5f54du] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f570u]) g_ram_blocks[0x5f570u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f571u]) g_ram_blocks[0x5f571u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f572u]) g_ram_blocks[0x5f572u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f588u]) g_ram_blocks[0x5f588u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f598u]) g_ram_blocks[0x5f598u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f599u]) g_ram_blocks[0x5f599u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f59au]) g_ram_blocks[0x5f59au] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f59bu]) g_ram_blocks[0x5f59bu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f59cu]) g_ram_blocks[0x5f59cu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f59du]) g_ram_blocks[0x5f59du] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f5ceu]) g_ram_blocks[0x5f5ceu] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f5d0u]) g_ram_blocks[0x5f5d0u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f5d1u]) g_ram_blocks[0x5f5d1u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f5d2u]) g_ram_blocks[0x5f5d2u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f600u]) g_ram_blocks[0x5f600u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f601u]) g_ram_blocks[0x5f601u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f602u]) g_ram_blocks[0x5f602u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f603u]) g_ram_blocks[0x5f603u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f604u]) g_ram_blocks[0x5f604u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f605u]) g_ram_blocks[0x5f605u] = mmpork_hot_ext_0c0bd86c;
    if (!g_ram_blocks[0x5f606u]) g_ram_blocks[0x5f606u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f607u]) g_ram_blocks[0x5f607u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f608u]) g_ram_blocks[0x5f608u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f609u]) g_ram_blocks[0x5f609u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f60au]) g_ram_blocks[0x5f60au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f60cu]) g_ram_blocks[0x5f60cu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f60du]) g_ram_blocks[0x5f60du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f60eu]) g_ram_blocks[0x5f60eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f60fu]) g_ram_blocks[0x5f60fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f610u]) g_ram_blocks[0x5f610u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f611u]) g_ram_blocks[0x5f611u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f612u]) g_ram_blocks[0x5f612u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f613u]) g_ram_blocks[0x5f613u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f618u]) g_ram_blocks[0x5f618u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f619u]) g_ram_blocks[0x5f619u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61au]) g_ram_blocks[0x5f61au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61bu]) g_ram_blocks[0x5f61bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61cu]) g_ram_blocks[0x5f61cu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61du]) g_ram_blocks[0x5f61du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61eu]) g_ram_blocks[0x5f61eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f61fu]) g_ram_blocks[0x5f61fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f620u]) g_ram_blocks[0x5f620u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f621u]) g_ram_blocks[0x5f621u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f622u]) g_ram_blocks[0x5f622u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f623u]) g_ram_blocks[0x5f623u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f624u]) g_ram_blocks[0x5f624u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f625u]) g_ram_blocks[0x5f625u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f626u]) g_ram_blocks[0x5f626u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f627u]) g_ram_blocks[0x5f627u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f628u]) g_ram_blocks[0x5f628u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f629u]) g_ram_blocks[0x5f629u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62au]) g_ram_blocks[0x5f62au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62bu]) g_ram_blocks[0x5f62bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62cu]) g_ram_blocks[0x5f62cu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62du]) g_ram_blocks[0x5f62du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62eu]) g_ram_blocks[0x5f62eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f62fu]) g_ram_blocks[0x5f62fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f630u]) g_ram_blocks[0x5f630u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f648u]) g_ram_blocks[0x5f648u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f649u]) g_ram_blocks[0x5f649u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f64au]) g_ram_blocks[0x5f64au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f658u]) g_ram_blocks[0x5f658u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f659u]) g_ram_blocks[0x5f659u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f65au]) g_ram_blocks[0x5f65au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6e0u]) g_ram_blocks[0x5f6e0u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6e1u]) g_ram_blocks[0x5f6e1u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6e2u]) g_ram_blocks[0x5f6e2u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6f8u]) g_ram_blocks[0x5f6f8u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6f9u]) g_ram_blocks[0x5f6f9u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f6fau]) g_ram_blocks[0x5f6fau] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f708u]) g_ram_blocks[0x5f708u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f709u]) g_ram_blocks[0x5f709u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f70au]) g_ram_blocks[0x5f70au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f70bu]) g_ram_blocks[0x5f70bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f70cu]) g_ram_blocks[0x5f70cu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f745u]) g_ram_blocks[0x5f745u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f778u]) g_ram_blocks[0x5f778u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f779u]) g_ram_blocks[0x5f779u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77au]) g_ram_blocks[0x5f77au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77bu]) g_ram_blocks[0x5f77bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77cu]) g_ram_blocks[0x5f77cu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77du]) g_ram_blocks[0x5f77du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77eu]) g_ram_blocks[0x5f77eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f77fu]) g_ram_blocks[0x5f77fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f780u]) g_ram_blocks[0x5f780u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f781u]) g_ram_blocks[0x5f781u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f79du]) g_ram_blocks[0x5f79du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f79eu]) g_ram_blocks[0x5f79eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f79fu]) g_ram_blocks[0x5f79fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a0u]) g_ram_blocks[0x5f7a0u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a1u]) g_ram_blocks[0x5f7a1u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a2u]) g_ram_blocks[0x5f7a2u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a3u]) g_ram_blocks[0x5f7a3u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a4u]) g_ram_blocks[0x5f7a4u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7a5u]) g_ram_blocks[0x5f7a5u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f7f4u]) g_ram_blocks[0x5f7f4u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f800u]) g_ram_blocks[0x5f800u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f801u]) g_ram_blocks[0x5f801u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f802u]) g_ram_blocks[0x5f802u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f818u]) g_ram_blocks[0x5f818u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f819u]) g_ram_blocks[0x5f819u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f84eu]) g_ram_blocks[0x5f84eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f84fu]) g_ram_blocks[0x5f84fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f850u]) g_ram_blocks[0x5f850u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f855u]) g_ram_blocks[0x5f855u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f856u]) g_ram_blocks[0x5f856u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f857u]) g_ram_blocks[0x5f857u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f858u]) g_ram_blocks[0x5f858u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f8f6u]) g_ram_blocks[0x5f8f6u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f8f7u]) g_ram_blocks[0x5f8f7u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f8f8u]) g_ram_blocks[0x5f8f8u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f8f9u]) g_ram_blocks[0x5f8f9u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f989u]) g_ram_blocks[0x5f989u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f98au]) g_ram_blocks[0x5f98au] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f98bu]) g_ram_blocks[0x5f98bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a3u]) g_ram_blocks[0x5f9a3u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a4u]) g_ram_blocks[0x5f9a4u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a5u]) g_ram_blocks[0x5f9a5u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a6u]) g_ram_blocks[0x5f9a6u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a7u]) g_ram_blocks[0x5f9a7u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a8u]) g_ram_blocks[0x5f9a8u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9a9u]) g_ram_blocks[0x5f9a9u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9aau]) g_ram_blocks[0x5f9aau] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9abu]) g_ram_blocks[0x5f9abu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9acu]) g_ram_blocks[0x5f9acu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9adu]) g_ram_blocks[0x5f9adu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5f9aeu]) g_ram_blocks[0x5f9aeu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa08u]) g_ram_blocks[0x5fa08u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa09u]) g_ram_blocks[0x5fa09u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa0bu]) g_ram_blocks[0x5fa0bu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa0du]) g_ram_blocks[0x5fa0du] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa0eu]) g_ram_blocks[0x5fa0eu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa0fu]) g_ram_blocks[0x5fa0fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa10u]) g_ram_blocks[0x5fa10u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa11u]) g_ram_blocks[0x5fa11u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa5fu]) g_ram_blocks[0x5fa5fu] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa60u]) g_ram_blocks[0x5fa60u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa61u]) g_ram_blocks[0x5fa61u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa62u]) g_ram_blocks[0x5fa62u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa63u]) g_ram_blocks[0x5fa63u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa64u]) g_ram_blocks[0x5fa64u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa65u]) g_ram_blocks[0x5fa65u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa66u]) g_ram_blocks[0x5fa66u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa90u]) g_ram_blocks[0x5fa90u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa91u]) g_ram_blocks[0x5fa91u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa92u]) g_ram_blocks[0x5fa92u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa93u]) g_ram_blocks[0x5fa93u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa94u]) g_ram_blocks[0x5fa94u] = mmpork_hot_ext_0c0bec0c;
    if (!g_ram_blocks[0x5fa95u]) g_ram_blocks[0x5fa95u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa96u]) g_ram_blocks[0x5fa96u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa97u]) g_ram_blocks[0x5fa97u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa98u]) g_ram_blocks[0x5fa98u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa99u]) g_ram_blocks[0x5fa99u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa9au]) g_ram_blocks[0x5fa9au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa9bu]) g_ram_blocks[0x5fa9bu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa9cu]) g_ram_blocks[0x5fa9cu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa9eu]) g_ram_blocks[0x5fa9eu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fa9fu]) g_ram_blocks[0x5fa9fu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5faa0u]) g_ram_blocks[0x5faa0u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5faa1u]) g_ram_blocks[0x5faa1u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5faa2u]) g_ram_blocks[0x5faa2u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb4du]) g_ram_blocks[0x5fb4du] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb76u]) g_ram_blocks[0x5fb76u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb77u]) g_ram_blocks[0x5fb77u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb78u]) g_ram_blocks[0x5fb78u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb79u]) g_ram_blocks[0x5fb79u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb7au]) g_ram_blocks[0x5fb7au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fb80u]) g_ram_blocks[0x5fb80u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc22u]) g_ram_blocks[0x5fc22u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc23u]) g_ram_blocks[0x5fc23u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc24u]) g_ram_blocks[0x5fc24u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc25u]) g_ram_blocks[0x5fc25u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc26u]) g_ram_blocks[0x5fc26u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc88u]) g_ram_blocks[0x5fc88u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc89u]) g_ram_blocks[0x5fc89u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fc8au]) g_ram_blocks[0x5fc8au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fcdcu]) g_ram_blocks[0x5fcdcu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd42u]) g_ram_blocks[0x5fd42u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd43u]) g_ram_blocks[0x5fd43u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd44u]) g_ram_blocks[0x5fd44u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd45u]) g_ram_blocks[0x5fd45u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd98u]) g_ram_blocks[0x5fd98u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd99u]) g_ram_blocks[0x5fd99u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fd9au]) g_ram_blocks[0x5fd9au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fe5bu]) g_ram_blocks[0x5fe5bu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fe5cu]) g_ram_blocks[0x5fe5cu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fe5du]) g_ram_blocks[0x5fe5du] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5fe5eu]) g_ram_blocks[0x5fe5eu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff29u]) g_ram_blocks[0x5ff29u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff2au]) g_ram_blocks[0x5ff2au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff2bu]) g_ram_blocks[0x5ff2bu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff2eu]) g_ram_blocks[0x5ff2eu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff2fu]) g_ram_blocks[0x5ff2fu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff39u]) g_ram_blocks[0x5ff39u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff3au]) g_ram_blocks[0x5ff3au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff3bu]) g_ram_blocks[0x5ff3bu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff3cu]) g_ram_blocks[0x5ff3cu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff3du]) g_ram_blocks[0x5ff3du] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff58u]) g_ram_blocks[0x5ff58u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff59u]) g_ram_blocks[0x5ff59u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff5au]) g_ram_blocks[0x5ff5au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff80u]) g_ram_blocks[0x5ff80u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff81u]) g_ram_blocks[0x5ff81u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff82u]) g_ram_blocks[0x5ff82u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff83u]) g_ram_blocks[0x5ff83u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff84u]) g_ram_blocks[0x5ff84u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff85u]) g_ram_blocks[0x5ff85u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff86u]) g_ram_blocks[0x5ff86u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff87u]) g_ram_blocks[0x5ff87u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff88u]) g_ram_blocks[0x5ff88u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff89u]) g_ram_blocks[0x5ff89u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff90u]) g_ram_blocks[0x5ff90u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff91u]) g_ram_blocks[0x5ff91u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ff92u]) g_ram_blocks[0x5ff92u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffc8u]) g_ram_blocks[0x5ffc8u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffc9u]) g_ram_blocks[0x5ffc9u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffcau]) g_ram_blocks[0x5ffcau] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffcbu]) g_ram_blocks[0x5ffcbu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffccu]) g_ram_blocks[0x5ffccu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffcdu]) g_ram_blocks[0x5ffcdu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffceu]) g_ram_blocks[0x5ffceu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffcfu]) g_ram_blocks[0x5ffcfu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd0u]) g_ram_blocks[0x5ffd0u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd1u]) g_ram_blocks[0x5ffd1u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd2u]) g_ram_blocks[0x5ffd2u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd3u]) g_ram_blocks[0x5ffd3u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd5u]) g_ram_blocks[0x5ffd5u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd6u]) g_ram_blocks[0x5ffd6u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd7u]) g_ram_blocks[0x5ffd7u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd8u]) g_ram_blocks[0x5ffd8u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffd9u]) g_ram_blocks[0x5ffd9u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffdau]) g_ram_blocks[0x5ffdau] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffdbu]) g_ram_blocks[0x5ffdbu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffdcu]) g_ram_blocks[0x5ffdcu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffddu]) g_ram_blocks[0x5ffddu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffdeu]) g_ram_blocks[0x5ffdeu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffdfu]) g_ram_blocks[0x5ffdfu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x5ffe0u]) g_ram_blocks[0x5ffe0u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x600f8u]) g_ram_blocks[0x600f8u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6a13au]) g_ram_blocks[0x6a13au] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6a13bu]) g_ram_blocks[0x6a13bu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6a13cu]) g_ram_blocks[0x6a13cu] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6a146u]) g_ram_blocks[0x6a146u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6e355u]) g_ram_blocks[0x6e355u] = mmpork_hot_ext_0c0bf52a;
    if (!g_ram_blocks[0x6e35fu]) g_ram_blocks[0x6e35fu] = mmpork_hot_ext_0c0bf52a;
}
#ifdef __cplusplus
}
#endif
