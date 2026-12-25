#!/usr/bin/env python3
"""
Generate static ARM946E-S (ARM32 + Thumb) recompiler C files for KOV3
into standalone/gen_kov3/ from roms/kov3/kov3_arm_dec.bin, kov3_int.bin,
and kov3_hot_pcs.txt.
"""
import os
import struct
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
ROM_DIR = ROOT / "roms/kov3"
OUT_DIR = ROOT / "standalone/gen_kov3"
NUM_SHARDS = 8
MAX_BLOCKS = 12000  # Base 7,310 + live top_fb_pcs + 6-hop ext-ROM direct-branch closure (hits >= 100)
CLOSURE_SEED_MIN_HITS = 100
CLOSURE_MAX_HOPS = 6
EXT_ROM_BASE = 0x10000000

# Mandatory hot fallback Thumb PCs captured from real PS3 kov3_perf.txt runs
EXTRA_SEEDS = (
    0x1003DD65, 0x10097D2F, 0x1003E395, 0x100BB477,
    0x100040FB, 0x1008562D, 0x100855D5, 0x10085671,
    0x1008198D, 0x1003DCBB, 0x1003DA57, 0x1003DE0B,
    # Round 2 live top_fb_pcs (10,941-frame PS3 kov3_perf.txt, ext-ROM Thumb only)
    0x10097D4D, 0x1003DAB7, 0x1003DD89, 0x1010356B,
    0x1010355D, 0x100046D7, 0x1000466B, 0x1010352F,
    0x10003049, 0x100BD127, 0x10006AAF, 0x10006ACB,
)


def read_u32_le(buf: bytes, off: int) -> int:
    return struct.unpack_from("<I", buf, off)[0]


def read_u16_le(buf: bytes, off: int) -> int:
    return struct.unpack_from("<H", buf, off)[0]


def sext(val: int, bits: int) -> int:
    sign = 1 << (bits - 1)
    return (val & (sign - 1)) - (val & sign)


class RomImage:
    def __init__(self, int_rom: bytes, arm_rom: bytes):
        self.int_rom = int_rom
        self.arm_rom = arm_rom

    def can_fetch(self, pc: int) -> bool:
        if 0x00000000 <= pc < len(self.int_rom) - 3:
            return True
        if 0x10000000 <= pc < 0x10000000 + len(self.arm_rom) - 3:
            return True
        return False

    def u32(self, pc: int) -> int:
        if pc < len(self.int_rom):
            return read_u32_le(self.int_rom, pc)
        return read_u32_le(self.arm_rom, pc - 0x10000000)

    def u16(self, pc: int) -> int:
        if pc < len(self.int_rom):
            return read_u16_le(self.int_rom, pc)
        return read_u16_le(self.arm_rom, pc - 0x10000000)


def emit_arm_shift_imm(rm_expr: str, stype: int, simm: int, carry_expr: str) -> tuple[str, str]:
    """Return (val_expr, carry_expr) for immediate shift."""
    if stype == 0:  # LSL
        if simm == 0:
            return rm_expr, carry_expr
        return f"({rm_expr} << {simm})", f"(({rm_expr} >> {32 - simm}) & 1u)"
    elif stype == 1:  # LSR
        if simm == 0:
            return "0u", f"(({rm_expr} >> 31) & 1u)"
        return f"({rm_expr} >> {simm})", f"(({rm_expr} >> {simm - 1}) & 1u)"
    elif stype == 2:  # ASR
        if simm == 0:
            return f"((uint32_t)((int32_t){rm_expr} >> 31))", f"(({rm_expr} >> 31) & 1u)"
        return f"((uint32_t)((int32_t){rm_expr} >> {simm}))", f"(({rm_expr} >> {simm - 1}) & 1u)"
    else:  # ROR / RRX
        if simm == 0:
            return f"(({carry_expr} << 31) | ({rm_expr} >> 1))", f"({rm_expr} & 1u)"
        return f"(({rm_expr} >> {simm}) | ({rm_expr} << {32 - simm}))", f"(({rm_expr} >> {simm - 1}) & 1u)"


def decode_arm_block(rom: RomImage, start_pc: int, max_insns: int = 48) -> tuple[list[str], list[int], int]:
    """Decode one ARM32 basic block starting at start_pc."""
    lines: list[str] = []
    targets: list[int] = []
    pc = start_pc
    cyc = 0
    count = 0

    def reg_r(idx: int, cur_pc: int) -> str:
        if idx == 15:
            return f"0x{(cur_pc + 8) & 0xffffffff:08x}u"
        return f"r{idx}"

    while count < max_insns and rom.can_fetch(pc):
        insn = rom.u32(pc)
        cond = (insn >> 28) & 0xF
        next_pc = pc + 4
        cyc += 3
        count += 1

        if cond == 0xF:
            # ARMv5TE BLX imm (unconditional)
            if (insn & 0xFE000000) == 0xFA000000:
                imm24 = sext(insn & 0xFFFFFF, 24)
                h = (insn >> 23) & 2
                tgt = (pc + 8 + (imm24 << 2) + h) & 0xFFFFFFFE
                lines.append(f"    r14 = 0x{next_pc:08x}u;")
                lines.append("    cpsr |= 0x20u;")
                lines.append(f"    vm->pc = 0x{tgt:08x}u;")
                targets.append(tgt | 1)
                break
            if count == 1:
                lines.append(f"    vm->pc = 0x{pc:08x}u; vm->exit_code = 1; goto out;")
                cyc -= 3
            else:
                lines.append(f"    vm->pc = 0x{pc:08x}u;")
                cyc -= 3
            break

        # Check instruction class
        handled = False
        is_term = False
        body: list[str] = []

        # 1. BX / BLX Rm
        if (insn & 0x0FFFFFF0) == 0x012FFF10 or (insn & 0x0FFFFFF0) == 0x012FFF30:
            rm = insn & 0xF
            is_blx = (insn & 0x20) != 0
            rm_e = reg_r(rm, pc)
            body.append(f"    uint32_t tgt = {rm_e};")
            if is_blx:
                body.append(f"    r14 = 0x{next_pc:08x}u;")
            body.append("    if (tgt & 1u) cpsr |= 0x20u; else cpsr &= ~0x20u;")
            body.append("    vm->pc = tgt & ~1u;")
            handled = True
            is_term = True

        # 2. CLZ
        elif (insn & 0x0FFF0FF0) == 0x016F0F10:
            rd = (insn >> 12) & 0xF
            rm = insn & 0xF
            if rd != 15 and rm != 15:
                body.append(f"    r{rd} = r{rm} ? (uint32_t)__builtin_clz(r{rm}) : 32u;")
                handled = True

        # 3. B / BL
        elif (insn & 0x0E000000) == 0x0A000000:
            link = (insn >> 24) & 1
            imm24 = sext(insn & 0xFFFFFF, 24)
            tgt = (pc + 8 + (imm24 << 2)) & 0xFFFFFFFF
            if link:
                body.append(f"    r14 = 0x{next_pc:08x}u;")
            body.append(f"    vm->pc = 0x{tgt:08x}u;")
            targets.append(tgt)
            handled = True
            is_term = True

        # 4. Multiply (MUL, MLA, UMULL, UMLAL, SMULL, SMLAL)
        elif (insn & 0x0F0000F0) == 0x00000090 and (insn & 0x0FE00000) in (
            0x00000000, 0x00200000, 0x00800000, 0x00A00000, 0x00C00000, 0x00E00000
        ):
            s_bit = (insn >> 20) & 1
            op = (insn >> 21) & 0xF
            rd = (insn >> 16) & 0xF
            rn = (insn >> 12) & 0xF
            rs = (insn >> 8) & 0xF
            rm = insn & 0xF
            if 15 not in (rd, rn, rs, rm):
                if op == 0:  # MUL
                    body.append(f"    r{rd} = r{rm} * r{rs};")
                    if s_bit:
                        body.append(f"    cpsr = (cpsr & ~0xC0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u);")
                    handled = True
                elif op == 1:  # MLA
                    body.append(f"    r{rd} = r{rm} * r{rs} + r{rn};")
                    if s_bit:
                        body.append(f"    cpsr = (cpsr & ~0xC0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u);")
                    handled = True
                elif op in (4, 5, 6, 7):  # UMULL/UMLAL/SMULL/SMLAL
                    is_signed = op >= 6
                    is_acc = (op & 1) != 0
                    cast = "(int64_t)(int32_t)" if is_signed else "(uint64_t)"
                    acc_expr = f" + (((uint64_t)r{rd} << 32) | r{rn})" if is_acc else ""
                    body.append(f"    {{ uint64_t res = (uint64_t)({cast}r{rm} * {cast}r{rs}){acc_expr};")
                    body.append(f"      r{rn} = (uint32_t)res; r{rd} = (uint32_t)(res >> 32);")
                    if s_bit:
                        body.append("      cpsr = (cpsr & ~0xC0000000u) | ((uint32_t)(res >> 32) & 0x80000000u) | (res ? 0u : 0x40000000u);")
                    body.append("    }")
                    handled = True

        # 5. Halfword / Signed Byte / Signed Halfword Load/Store
        elif (insn & 0x0E000090) == 0x00000090 and (insn & 0x00000060) != 0:
            p_bit = (insn >> 24) & 1
            u_bit = (insn >> 23) & 1
            i_bit = (insn >> 22) & 1
            w_bit = (insn >> 21) & 1
            l_bit = (insn >> 20) & 1
            rn = (insn >> 16) & 0xF
            rd = (insn >> 12) & 0xF
            sh = (insn >> 5) & 3
            if rd != 15 and not (w_bit and rn == 15):
                if i_bit:
                    off = ((insn >> 4) & 0xF0) | (insn & 0xF)
                    off_e = f"0x{off:x}u"
                else:
                    rm = insn & 0xF
                    if rm == 15:
                        off_e = f"0x{(pc + 8) & 0xffffffff:08x}u"
                    else:
                        off_e = f"r{rm}"
                base_e = reg_r(rn, pc)
                sign_op = "+" if u_bit else "-"
                ea_e = f"({base_e} {sign_op} {off_e})" if p_bit else base_e
                wb_e = f"({base_e} {sign_op} {off_e})"
                body.append(f"    {{ uint32_t ea = {ea_e};")
                if not p_bit or w_bit:
                    if rn != 15 and (not l_bit or rn != rd):
                        body.append(f"      r{rn} = {wb_e};")
                if l_bit:
                    if sh == 1:
                        body.append(f"      r{rd} = arm9_read16(vm, ea);")
                    elif sh == 2:
                        body.append(f"      r{rd} = (uint32_t)(int32_t)(int8_t)arm9_read8(vm, ea);")
                    else:
                        body.append(f"      r{rd} = (uint32_t)(int32_t)(int16_t)arm9_read16(vm, ea);")
                else:
                    if sh == 1:
                        body.append(f"      arm9_write16(vm, ea, (uint16_t)r{rd});")
                body.append("    }")
                if sh in (1, 2, 3) and (l_bit or sh == 1):
                    handled = True

        # 6. Data Processing (ALU)
        elif (insn & 0x0C000000) == 0x00000000:
            op = (insn >> 21) & 0xF
            s_bit = (insn >> 20) & 1
            rn = (insn >> 16) & 0xF
            rd = (insn >> 12) & 0xF
            i_bit = (insn >> 25) & 1
            # Exclude PSR transfers (TST/TEQ/CMP/CMN with S=0)
            is_psr = (op in (8, 9, 10, 11) and s_bit == 0)
            # Exclude register-shift when Rm/Rn/Rs is R15 (rare), or S=1 with Rd==15
            if not is_psr and not (rd == 15 and s_bit):
                carry_var = "((cpsr >> 29) & 1u)"
                if i_bit:
                    imm8 = insn & 0xFF
                    rot = ((insn >> 8) & 0xF) * 2
                    val = ((imm8 >> rot) | (imm8 << (32 - rot))) & 0xFFFFFFFF if rot else imm8
                    op2_e = f"0x{val:08x}u"
                    sc_e = f"{(val >> 31) & 1}u" if rot else carry_var
                    shift_ok = True
                else:
                    rm = insn & 0xF
                    stype = (insn >> 5) & 3
                    if (insn & 0x10) == 0:
                        simm = (insn >> 7) & 0x1F
                        op2_e, sc_e = emit_arm_shift_imm(reg_r(rm, pc), stype, simm, carry_var)
                        shift_ok = True
                    else:
                        rs = (insn >> 8) & 0xF
                        if rm != 15 and rs != 15 and rn != 15:
                            body.append(f"    uint32_t op2, sc; arm9_reg_shift(r{rm}, r{rs} & 0xFFu, {stype}, {carry_var}, &op2, &sc);")
                            op2_e = "op2"
                            sc_e = "sc"
                            shift_ok = True
                        else:
                            shift_ok = False

                if shift_ok:
                    rn_e = reg_r(rn, pc)
                    if op in (0, 1, 8, 9, 12, 13, 14, 15):  # Logical
                        if op in (0, 8):
                            res_e = f"({rn_e} & {op2_e})"
                        elif op in (1, 9):
                            res_e = f"({rn_e} ^ {op2_e})"
                        elif op == 12:
                            res_e = f"({rn_e} | {op2_e})"
                        elif op == 13:
                            res_e = f"({op2_e})"
                        elif op == 14:
                            res_e = f"({rn_e} & ~({op2_e}))"
                        else:
                            res_e = f"(~({op2_e}))"
                        body.append(f"    uint32_t sc_val = {sc_e}; uint32_t res = {res_e};")
                        if s_bit:
                            body.append("    cpsr = (cpsr & ~0xE0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (sc_val << 29);")
                        if op not in (8, 9):
                            if rd == 15:
                                body.append("    vm->pc = res & ~3u;")
                                is_term = True
                            else:
                                body.append(f"    r{rd} = res;")
                        handled = True
                    else:  # Arithmetic (SUB, RSB, ADD, ADC, SBC, RSC, CMP, CMN)
                        if op in (4, 11):  # ADD / CMN
                            body.append(f"    uint32_t a = {rn_e}, b = {op2_e}; uint64_t sum = (uint64_t)a + b; uint32_t res = (uint32_t)sum;")
                            if s_bit:
                                body.append("    uint32_t c = (uint32_t)(sum >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        elif op == 5:  # ADC
                            body.append(f"    uint32_t a = {rn_e}, b = {op2_e}, cin = {carry_var}; uint64_t sum = (uint64_t)a + b + cin; uint32_t res = (uint32_t)sum;")
                            if s_bit:
                                body.append("    uint32_t c = (uint32_t)(sum >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        elif op in (2, 10):  # SUB / CMP
                            body.append(f"    uint32_t a = {rn_e}, b = {op2_e}; uint32_t res = a - b;")
                            if s_bit:
                                body.append("    uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        elif op == 3:  # RSB
                            body.append(f"    uint32_t a = {op2_e}, b = {rn_e}; uint32_t res = a - b;")
                            if s_bit:
                                body.append("    uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        elif op == 6:  # SBC
                            body.append(f"    uint32_t a = {rn_e}, b = {op2_e}, borrow = 1u - {carry_var}; uint64_t diff = (uint64_t)a - b - borrow; uint32_t res = (uint32_t)diff;")
                            if s_bit:
                                body.append("    uint32_t c = (diff <= 0xFFFFFFFFull) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        else:  # RSC (op == 7)
                            body.append(f"    uint32_t a = {op2_e}, b = {rn_e}, borrow = 1u - {carry_var}; uint64_t diff = (uint64_t)a - b - borrow; uint32_t res = (uint32_t)diff;")
                            if s_bit:
                                body.append("    uint32_t c = (diff <= 0xFFFFFFFFull) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u;")
                                body.append("    cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28);")
                        if op not in (10, 11):
                            if rd == 15:
                                body.append("    vm->pc = res & ~3u;")
                                is_term = True
                            else:
                                body.append(f"    r{rd} = res;")
                        handled = True

        # 7. LDR / STR / LDRB / STRB
        elif (insn & 0x0C000000) == 0x04000000:
            i_bit = (insn >> 25) & 1
            p_bit = (insn >> 24) & 1
            u_bit = (insn >> 23) & 1
            b_bit = (insn >> 22) & 1
            w_bit = (insn >> 21) & 1
            l_bit = (insn >> 20) & 1
            rn = (insn >> 16) & 0xF
            rd = (insn >> 12) & 0xF
            # Skip user-mode post-indexed T-bit (!p && w) or register-shift with bit 4 set
            if not ((not p_bit) and w_bit) and not (i_bit and (insn & 0x10)):
                if not i_bit:
                    off_e = f"0x{insn & 0xFFF:x}u"
                else:
                    rm = insn & 0xF
                    stype = (insn >> 5) & 3
                    simm = (insn >> 7) & 0x1F
                    off_e, _ = emit_arm_shift_imm(reg_r(rm, pc), stype, simm, "((cpsr >> 29) & 1u)")
                base_e = reg_r(rn, pc)
                sign_op = "+" if u_bit else "-"
                ea_e = f"({base_e} {sign_op} {off_e})" if p_bit else base_e
                wb_e = f"({base_e} {sign_op} {off_e})"
                body.append(f"    uint32_t ea = {ea_e};")
                if (not p_bit or w_bit) and rn != 15 and (not l_bit or rn != rd):
                    body.append(f"    r{rn} = {wb_e};")
                if l_bit:
                    if b_bit:
                        body.append(f"    uint32_t val = arm9_read8(vm, ea);")
                    else:
                        body.append(f"    uint32_t val = arm9_read32(vm, ea);")
                    if rd == 15:
                        body.append("    if (val & 1u) cpsr |= 0x20u; else cpsr &= ~0x20u;")
                        body.append("    vm->pc = val & ~1u;")
                        is_term = True
                    else:
                        body.append(f"    r{rd} = val;")
                else:
                    val_e = f"0x{(pc + 12) & 0xffffffff:08x}u" if rd == 15 else f"r{rd}"
                    if b_bit:
                        body.append(f"    arm9_write8(vm, ea, (uint8_t){val_e});")
                    else:
                        body.append(f"    arm9_write32(vm, ea, {val_e});")
                handled = True

        # 8. LDM / STM (without S bit)
        elif (insn & 0x0E000000) == 0x08000000 and not (insn & (1 << 22)):
            p_bit = (insn >> 24) & 1
            u_bit = (insn >> 23) & 1
            w_bit = (insn >> 21) & 1
            l_bit = (insn >> 20) & 1
            rn = (insn >> 16) & 0xF
            rlist = insn & 0xFFFF
            if rn != 15 and rlist != 0 and not ((not l_bit) and (rlist & 0x8000)):
                nbits = bin(rlist).count("1")
                if u_bit:
                    start_off = 4 if p_bit else 0
                    wb_off = nbits * 4
                else:
                    start_off = -(nbits * 4) if p_bit else -(nbits * 4) + 4
                    wb_off = -(nbits * 4)
                body.append(f"    uint32_t addr = (r{rn} + {start_off}) & ~3u;")
                if w_bit and not (l_bit and (rlist & (1 << rn))):
                    body.append(f"    r{rn} += {wb_off};")
                off = 0
                for reg_i in range(16):
                    if rlist & (1 << reg_i):
                        if l_bit:
                            if reg_i == 15:
                                body.append(f"    {{ uint32_t npc = arm9_read32(vm, addr + {off}); if (npc & 1u) cpsr |= 0x20u; else cpsr &= ~0x20u; vm->pc = npc & ~1u; }}")
                                is_term = True
                            else:
                                body.append(f"    r{reg_i} = arm9_read32(vm, addr + {off});")
                        else:
                            body.append(f"    arm9_write32(vm, addr + {off}, r{reg_i});")
                        off += 4
                if w_bit and l_bit and (rlist & (1 << rn)):
                    # Writeback only if rn was not overwritten? ARM rule: if rn in rlist on LDM, loaded value wins
                    pass
                handled = True

        if not handled:
            if count == 1:
                lines.append(f"    vm->pc = 0x{pc:08x}u; vm->exit_code = 1; goto out;")
                cyc -= 3
            else:
                lines.append(f"    vm->pc = 0x{pc:08x}u;")
                cyc -= 3
            break

        if cond != 0xE:
            lines.append(f"    if (arm9_cond_ok(cpsr, {cond})) {{")
            for b in body:
                lines.append("    " + b)
            if is_term:
                lines.append(f"    }} else {{ vm->pc = 0x{next_pc:08x}u; }}")
                targets.append(next_pc)
                break
            lines.append("    }")
        else:
            lines.append("    {")
            for b in body:
                lines.append("    " + b)
            lines.append("    }")
            if is_term:
                break

        pc = next_pc
    else:
        lines.append(f"    vm->pc = 0x{pc:08x}u;")

    return lines, targets, cyc


def thumb_alu_flags_nz(reg: str) -> str:
    return f"cpsr = (cpsr & ~0xC0000000u) | ({reg} & 0x80000000u) | ({reg} ? 0u : 0x40000000u);"


def decode_thumb_block(rom: RomImage, start_pc: int, max_insns: int = 48) -> tuple[list[str], list[int], int]:
    """Decode one Thumb basic block starting at start_pc (even address)."""
    lines: list[str] = []
    targets: list[int] = []
    pc = start_pc
    cyc = 0
    count = 0

    while count < max_insns and rom.can_fetch(pc):
        insn = rom.u16(pc)
        next_pc = pc + 2
        cyc += 2
        count += 1
        top3 = (insn >> 13) & 7
        top5 = (insn >> 11) & 0x1F
        handled = False
        is_term = False

        # 1. Shift imm (000xx, xx != 11)
        if top3 == 0 and ((insn >> 11) & 3) != 3:
            op = (insn >> 11) & 3
            imm5 = (insn >> 6) & 0x1F
            rs = (insn >> 3) & 7
            rd = insn & 7
            if op == 0:  # LSL
                if imm5 == 0:
                    lines.append(f"    r{rd} = r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
                else:
                    lines.append(f"    {{ uint32_t v = r{rs}; uint32_t c = (v >> {32 - imm5}) & 1u; r{rd} = v << {imm5}; cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }}")
            elif op == 1:  # LSR
                if imm5 == 0:
                    lines.append(f"    {{ uint32_t c = (r{rs} >> 31) & 1u; r{rd} = 0u; cpsr = (cpsr & ~0xE0000000u) | 0x40000000u | (c << 29); }}")
                else:
                    lines.append(f"    {{ uint32_t v = r{rs}; uint32_t c = (v >> {imm5 - 1}) & 1u; r{rd} = v >> {imm5}; cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }}")
            else:  # ASR
                if imm5 == 0:
                    lines.append(f"    {{ uint32_t c = (r{rs} >> 31) & 1u; r{rd} = c ? 0xFFFFFFFFu : 0u; cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }}")
                else:
                    lines.append(f"    {{ uint32_t v = r{rs}; uint32_t c = (v >> {imm5 - 1}) & 1u; r{rd} = (uint32_t)((int32_t)v >> {imm5}); cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }}")
            handled = True

        # 2. ADD/SUB reg/imm3 (00011)
        elif top5 == 3:
            is_imm = (insn >> 10) & 1
            is_sub = (insn >> 9) & 1
            rn_imm = (insn >> 6) & 7
            rs = (insn >> 3) & 7
            rd = insn & 7
            b_e = f"{rn_imm}u" if is_imm else f"r{rn_imm}"
            if not is_sub:
                lines.append(f"    {{ uint32_t a = r{rs}, b = {b_e}; uint64_t s = (uint64_t)a + b; uint32_t res = (uint32_t)s; r{rd} = res; uint32_t c = (uint32_t)(s >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            else:
                lines.append(f"    {{ uint32_t a = r{rs}, b = {b_e}; uint32_t res = a - b; r{rd} = res; uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            handled = True

        # 3. MOV/CMP/ADD/SUB imm8 (001xx)
        elif top3 == 1:
            op = (insn >> 11) & 3
            rd = (insn >> 8) & 7
            imm8 = insn & 0xFF
            if op == 0:  # MOV
                lines.append(f"    r{rd} = 0x{imm8:02x}u; {thumb_alu_flags_nz(f'r{rd}')}")
            elif op == 1:  # CMP
                lines.append(f"    {{ uint32_t a = r{rd}, b = 0x{imm8:02x}u; uint32_t res = a - b; uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 2:  # ADD
                lines.append(f"    {{ uint32_t a = r{rd}, b = 0x{imm8:02x}u; uint64_t s = (uint64_t)a + b; uint32_t res = (uint32_t)s; r{rd} = res; uint32_t c = (uint32_t)(s >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            else:  # SUB
                lines.append(f"    {{ uint32_t a = r{rd}, b = 0x{imm8:02x}u; uint32_t res = a - b; r{rd} = res; uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            handled = True

        # 4. ALU ops (010000)
        elif (insn >> 10) == 0x10:
            op = (insn >> 6) & 0xF
            rs = (insn >> 3) & 7
            rd = insn & 7
            if op == 0:
                lines.append(f"    r{rd} &= r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            elif op == 1:
                lines.append(f"    r{rd} ^= r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            elif op == 2:  # LSL
                lines.append(f"    {{ uint32_t sh = r{rs} & 0xFFu; if (sh) {{ uint32_t c = (sh <= 32) ? ((r{rd} >> (32 - sh)) & 1u) : 0u; r{rd} = (sh < 32) ? (r{rd} << sh) : 0u; cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }} else {{ {thumb_alu_flags_nz(f'r{rd}')} }} }}")
            elif op == 3:  # LSR
                lines.append(f"    {{ uint32_t sh = r{rs} & 0xFFu; if (sh) {{ uint32_t c = (sh <= 32) ? ((r{rd} >> (sh - 1)) & 1u) : 0u; r{rd} = (sh < 32) ? (r{rd} >> sh) : 0u; cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }} else {{ {thumb_alu_flags_nz(f'r{rd}')} }} }}")
            elif op == 4:  # ASR
                lines.append(f"    {{ uint32_t sh = r{rs} & 0xFFu; if (sh) {{ uint32_t c = (sh < 32) ? ((r{rd} >> (sh - 1)) & 1u) : ((r{rd} >> 31) & 1u); r{rd} = (sh < 32) ? (uint32_t)((int32_t)r{rd} >> sh) : (uint32_t)((int32_t)r{rd} >> 31); cpsr = (cpsr & ~0xE0000000u) | (r{rd} & 0x80000000u) | (r{rd} ? 0u : 0x40000000u) | (c << 29); }} else {{ {thumb_alu_flags_nz(f'r{rd}')} }} }}")
            elif op == 5:  # ADC
                lines.append(f"    {{ uint32_t a = r{rd}, b = r{rs}, cin = (cpsr >> 29) & 1u; uint64_t s = (uint64_t)a + b + cin; uint32_t res = (uint32_t)s; r{rd} = res; uint32_t c = (uint32_t)(s >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 6:  # SBC
                lines.append(f"    {{ uint32_t a = r{rd}, b = r{rs}, brw = 1u - ((cpsr >> 29) & 1u); uint64_t d = (uint64_t)a - b - brw; uint32_t res = (uint32_t)d; r{rd} = res; uint32_t c = (d <= 0xFFFFFFFFull) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 7:  # ROR
                lines.append(f"    {{ uint32_t sh = r{rs} & 0xFFu; if (sh) {{ uint32_t s5 = sh & 31u; uint32_t res = s5 ? ((r{rd} >> s5) | (r{rd} << (32 - s5))) : r{rd}; uint32_t c = (res >> 31) & 1u; r{rd} = res; cpsr = (cpsr & ~0xE0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29); }} else {{ {thumb_alu_flags_nz(f'r{rd}')} }} }}")
            elif op == 8:  # TST
                lines.append(f"    {{ uint32_t res = r{rd} & r{rs}; {thumb_alu_flags_nz('res')} }}")
            elif op == 9:  # NEG
                lines.append(f"    {{ uint32_t b = r{rs}; uint32_t res = 0u - b; r{rd} = res; uint32_t c = (b == 0u) ? 1u : 0u; uint32_t v = ((b & res) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 10:  # CMP
                lines.append(f"    {{ uint32_t a = r{rd}, b = r{rs}; uint32_t res = a - b; uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 11:  # CMN
                lines.append(f"    {{ uint32_t a = r{rd}, b = r{rs}; uint64_t s = (uint64_t)a + b; uint32_t res = (uint32_t)s; uint32_t c = (uint32_t)(s >> 32); uint32_t v = ((~(a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
            elif op == 12:
                lines.append(f"    r{rd} |= r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            elif op == 13:
                lines.append(f"    r{rd} *= r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            elif op == 14:
                lines.append(f"    r{rd} &= ~r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            else:
                lines.append(f"    r{rd} = ~r{rs}; {thumb_alu_flags_nz(f'r{rd}')}")
            handled = True

        # 5. Hi-reg ops / BX / BLX (010001)
        elif (insn >> 10) == 0x11:
            op = (insn >> 8) & 3
            h1 = (insn >> 7) & 1
            h2 = (insn >> 6) & 1
            rs = ((insn >> 3) & 7) | (h2 << 3)
            rd = (insn & 7) | (h1 << 3)
            rs_e = f"0x{(pc + 4) & 0xffffffff:08x}u" if rs == 15 else f"r{rs}"
            if op == 3:  # BX / BLX
                lines.append(f"    uint32_t tgt = {rs_e};")
                if h1:
                    lines.append(f"    r14 = 0x{next_pc | 1:08x}u;")
                lines.append("    if (tgt & 1u) cpsr |= 0x20u; else cpsr &= ~0x20u;")
                lines.append("    vm->pc = tgt & ~1u;")
                handled = True
                is_term = True
            elif op == 0:  # ADD
                if rd == 15:
                    lines.append(f"    vm->pc = (0x{(pc + 4) & 0xffffffff:08x}u + {rs_e}) & ~1u;")
                    is_term = True
                else:
                    lines.append(f"    r{rd} += {rs_e};")
                handled = True
            elif op == 1:  # CMP
                rd_e = f"0x{(pc + 4) & 0xffffffff:08x}u" if rd == 15 else f"r{rd}"
                lines.append(f"    {{ uint32_t a = {rd_e}, b = {rs_e}; uint32_t res = a - b; uint32_t c = (a >= b) ? 1u : 0u; uint32_t v = (((a ^ b) & (a ^ res)) >> 31) & 1u; cpsr = (cpsr & ~0xF0000000u) | (res & 0x80000000u) | (res ? 0u : 0x40000000u) | (c << 29) | (v << 28); }}")
                handled = True
            else:  # MOV
                if rd == 15:
                    lines.append(f"    vm->pc = ({rs_e}) & ~1u;")
                    is_term = True
                else:
                    lines.append(f"    r{rd} = {rs_e};")
                handled = True

        # 6. LDR Rd, [PC, #imm8*4]
        elif top5 == 9:
            rd = (insn >> 8) & 7
            ea = ((pc + 4) & ~3) + ((insn & 0xFF) << 2)
            lines.append(f"    r{rd} = arm9_read32(vm, 0x{ea:08x}u);")
            handled = True

        # 7/8. LDR/STR/LDRH/STRH/LDRB/STRB/LDSB/LDSH reg-offset (0101)
        elif (insn >> 12) == 5:
            op = (insn >> 9) & 7
            rm = (insn >> 6) & 7
            rn = (insn >> 3) & 7
            rd = insn & 7
            ea_e = f"(r{rn} + r{rm})"
            if op == 0:
                lines.append(f"    arm9_write32(vm, {ea_e}, r{rd});")
            elif op == 1:
                lines.append(f"    arm9_write16(vm, {ea_e}, (uint16_t)r{rd});")
            elif op == 2:
                lines.append(f"    arm9_write8(vm, {ea_e}, (uint8_t)r{rd});")
            elif op == 3:
                lines.append(f"    r{rd} = (uint32_t)(int32_t)(int8_t)arm9_read8(vm, {ea_e});")
            elif op == 4:
                lines.append(f"    r{rd} = arm9_read32(vm, {ea_e});")
            elif op == 5:
                lines.append(f"    r{rd} = arm9_read16(vm, {ea_e});")
            elif op == 6:
                lines.append(f"    r{rd} = arm9_read8(vm, {ea_e});")
            else:
                lines.append(f"    r{rd} = (uint32_t)(int32_t)(int16_t)arm9_read16(vm, {ea_e});")
            handled = True

        # 9. LDR/STR/LDRB/STRB imm5 (011xx)
        elif top3 == 3:
            b_bit = (insn >> 12) & 1
            l_bit = (insn >> 11) & 1
            imm5 = (insn >> 6) & 0x1F
            rn = (insn >> 3) & 7
            rd = insn & 7
            off = imm5 if b_bit else (imm5 << 2)
            ea_e = f"(r{rn} + 0x{off:x}u)"
            if l_bit:
                lines.append(f"    r{rd} = {'arm9_read8' if b_bit else 'arm9_read32'}(vm, {ea_e});")
            else:
                lines.append(f"    {'arm9_write8' if b_bit else 'arm9_write32'}(vm, {ea_e}, {'(uint8_t)' if b_bit else ''}r{rd});")
            handled = True

        # 10. LDRH/STRH imm5 (1000x)
        elif (insn >> 12) == 8:
            l_bit = (insn >> 11) & 1
            imm5 = ((insn >> 6) & 0x1F) << 1
            rn = (insn >> 3) & 7
            rd = insn & 7
            if l_bit:
                lines.append(f"    r{rd} = arm9_read16(vm, r{rn} + 0x{imm5:x}u);")
            else:
                lines.append(f"    arm9_write16(vm, r{rn} + 0x{imm5:x}u, (uint16_t)r{rd});")
            handled = True

        # 11. SP-rel LDR/STR (1001x)
        elif (insn >> 12) == 9:
            l_bit = (insn >> 11) & 1
            rd = (insn >> 8) & 7
            off = (insn & 0xFF) << 2
            if l_bit:
                lines.append(f"    r{rd} = arm9_read32(vm, r13 + 0x{off:x}u);")
            else:
                lines.append(f"    arm9_write32(vm, r13 + 0x{off:x}u, r{rd});")
            handled = True

        # 12. ADD Rd, PC/SP, #imm8*4 (1010x)
        elif (insn >> 12) == 0xA:
            sp_bit = (insn >> 11) & 1
            rd = (insn >> 8) & 7
            off = (insn & 0xFF) << 2
            if sp_bit:
                lines.append(f"    r{rd} = r13 + 0x{off:x}u;")
            else:
                lines.append(f"    r{rd} = 0x{((pc + 4) & ~3) + off:08x}u;")
            handled = True

        # 13. ADD/SUB SP, #imm7*4 (1011 0000)
        elif (insn >> 8) == 0xB0:
            sub = (insn >> 7) & 1
            off = (insn & 0x7F) << 2
            lines.append(f"    r13 {'-=' if sub else '+='} 0x{off:x}u;")
            handled = True

        # 14. PUSH / POP (1011 x10x)
        elif (insn & 0xF600) == 0xB400:
            l_bit = (insn >> 11) & 1
            r_bit = (insn >> 8) & 1
            rlist = insn & 0xFF
            if l_bit:
                lines.append("    { uint32_t sp = r13;")
                for reg_i in range(8):
                    if rlist & (1 << reg_i):
                        lines.append(f"      r{reg_i} = arm9_read32(vm, sp); sp += 4;")
                if r_bit:
                    lines.append("      uint32_t npc = arm9_read32(vm, sp); sp += 4;")
                    lines.append("      if (npc & 1u) cpsr |= 0x20u; else cpsr &= ~0x20u;")
                    lines.append("      vm->pc = npc & ~1u;")
                    is_term = True
                lines.append("      r13 = sp; }")
            else:
                nbits = bin(rlist).count("1") + r_bit
                lines.append(f"    {{ uint32_t sp = r13 - {nbits * 4}; r13 = sp;")
                for reg_i in range(8):
                    if rlist & (1 << reg_i):
                        lines.append(f"      arm9_write32(vm, sp, r{reg_i}); sp += 4;")
                if r_bit:
                    lines.append("      arm9_write32(vm, sp, r14);")
                lines.append("    }")
            handled = True

        # 15. LDMIA / STMIA (1100x)
        elif (insn >> 12) == 0xC:
            l_bit = (insn >> 11) & 1
            rn = (insn >> 8) & 7
            rlist = insn & 0xFF
            if rlist:
                lines.append(f"    {{ uint32_t a = r{rn};")
                for reg_i in range(8):
                    if rlist & (1 << reg_i):
                        if l_bit:
                            lines.append(f"      r{reg_i} = arm9_read32(vm, a); a += 4;")
                        else:
                            lines.append(f"      arm9_write32(vm, a, r{reg_i}); a += 4;")
                if not (l_bit and (rlist & (1 << rn))):
                    lines.append(f"      r{rn} = a;")
                lines.append("    }")
                handled = True

        # 16. B<cond> (1101 cccc, cccc < 14)
        elif (insn >> 12) == 0xD and ((insn >> 8) & 0xF) < 14:
            cond = (insn >> 8) & 0xF
            off = sext(insn & 0xFF, 8) << 1
            tgt = (pc + 4 + off) & 0xFFFFFFFE
            lines.append(f"    if (arm9_cond_ok(cpsr, {cond})) {{ vm->pc = 0x{tgt:08x}u; }} else {{ vm->pc = 0x{next_pc:08x}u; }}")
            targets.append(tgt | 1)
            targets.append(next_pc | 1)
            handled = True
            is_term = True

        # 18. B imm11 (11100)
        elif top5 == 0x1C:
            off = sext(insn & 0x7FF, 11) << 1
            tgt = (pc + 4 + off) & 0xFFFFFFFE
            lines.append(f"    vm->pc = 0x{tgt:08x}u;")
            targets.append(tgt | 1)
            handled = True
            is_term = True

        # 19. BL / BLX pair (11110 + 11111/11101)
        elif top5 == 0x1E and rom.can_fetch(next_pc):
            insn2 = rom.u16(next_pc)
            top5_2 = (insn2 >> 11) & 0x1F
            if top5_2 in (0x1F, 0x1D):
                hi = sext(insn & 0x7FF, 11) << 12
                lo = (insn2 & 0x7FF) << 1
                tgt = (pc + 4 + hi + lo) & 0xFFFFFFFE
                lines.append(f"    r14 = 0x{(next_pc + 2) | 1:08x}u;")
                if top5_2 == 0x1D:  # BLX (switches to ARM32!)
                    tgt &= 0xFFFFFFFC
                    lines.append("    cpsr &= ~0x20u;")
                    lines.append(f"    vm->pc = 0x{tgt:08x}u;")
                    targets.append(tgt)
                else:
                    lines.append(f"    vm->pc = 0x{tgt:08x}u;")
                    targets.append(tgt | 1)
                cyc += 2
                count += 1
                handled = True
                is_term = True

        if not handled:
            if count == 1:
                lines.append(f"    vm->pc = 0x{pc:08x}u; vm->exit_code = 1; goto out;")
                cyc -= 2
            else:
                lines.append(f"    vm->pc = 0x{pc:08x}u;")
                cyc -= 2
            break

        if is_term:
            break
        pc = next_pc
    else:
        lines.append(f"    vm->pc = 0x{pc:08x}u;")

    return lines, targets, cyc


def main() -> None:
    int_rom = (ROM_DIR / "kov3_int.bin").read_bytes()
    arm_rom = (ROM_DIR / "kov3_arm_dec.bin").read_bytes()
    rom = RomImage(int_rom, arm_rom)

    hot_rows = []
    for l in (ROM_DIR / "kov3_hot_pcs.txt").read_text().splitlines():
        l = l.strip()
        if not l or l.startswith("#"):
            continue
        pc_s, hits_s = l.split()
        pc_t = int(pc_s, 16)
        if rom.can_fetch(pc_t & ~1):
            hot_rows.append((int(hits_s), pc_t))
    hot_rows.sort(reverse=True)
    def decode_checked(pc_t: int) -> tuple[bool, list[int]]:
        if pc_t & 1:
            body, tgts, cyc = decode_thumb_block(rom, pc_t & ~1)
        else:
            body, tgts, cyc = decode_arm_block(rom, pc_t)
        if cyc <= 0 or any("exit_code = 1" in ln for ln in body):
            return False, tgts
        return True, tgts

    blocks: list[int] = [pc_t for _, pc_t in hot_rows[:MAX_BLOCKS]]
    block_set: set[int] = set(blocks)

    # First preserve exact HEAD 4-hop closure from hits >= 1000 (including existing int_rom blocks)
    # so zero previously verified blocks are ever dropped.
    base_frontier = {pc_t for hits, pc_t in hot_rows if hits >= 1000 and pc_t in block_set}
    for _hop in range(4):
        if not base_frontier or len(blocks) >= MAX_BLOCKS:
            break
        nxt: set[int] = set()
        for pc_t in base_frontier:
            if pc_t & 1:
                _, tgts, _ = decode_thumb_block(rom, pc_t & ~1)
            else:
                _, tgts, _ = decode_arm_block(rom, pc_t)
            for t in tgts:
                if t not in block_set and rom.can_fetch(t & ~1):
                    nxt.add(t)
        for t in sorted(nxt):
            if len(blocks) >= MAX_BLOCKS:
                break
            block_set.add(t)
            blocks.append(t)
        base_frontier = nxt

    # Add real-PS3 top_fb_pcs seeds (strictly external arm_rom >= 0x10000000, non-zero cycles only)
    added_extra = 0
    for pc_t in EXTRA_SEEDS:
        if pc_t >= EXT_ROM_BASE and pc_t not in block_set and rom.can_fetch(pc_t & ~1):
            ok, _ = decode_checked(pc_t)
            if ok:
                block_set.add(pc_t)
                blocks.append(pc_t)
                added_extra += 1

    # Expand 6-hop direct-branch closure strictly within external arm_rom (>= 0x10000000):
    # - Never add new int_rom (< 0x10000000) blocks beyond the verified baseline.
    # - Never chase r14/LR blindly (Thumb switch-table helpers place jump-table data at r14).
    # - Reject 0-cycle / unhandled (exit_code = 1) blocks.
    frontier = {pc_t for pc_t in EXTRA_SEEDS if pc_t >= EXT_ROM_BASE and pc_t in block_set}
    frontier |= {pc_t for hits, pc_t in hot_rows if hits >= CLOSURE_SEED_MIN_HITS and pc_t >= EXT_ROM_BASE and pc_t in block_set}
    added_closure = 0
    for _hop in range(CLOSURE_MAX_HOPS):
        if not frontier or len(blocks) >= MAX_BLOCKS:
            break
        nxt = set()
        for pc_t in frontier:
            _, tgts = decode_checked(pc_t)
            for t in tgts:
                if t >= EXT_ROM_BASE and t not in block_set and rom.can_fetch(t & ~1):
                    ok, _ = decode_checked(t)
                    if ok:
                        nxt.add(t)
        for t in sorted(nxt):
            if len(blocks) >= MAX_BLOCKS:
                break
            block_set.add(t)
            blocks.append(t)
            added_closure += 1
        frontier = nxt
    print(
        f"ARM9 closure (EXTRA=+{added_extra}/{len(EXTRA_SEEDS)}, ext-ROM hits>={CLOSURE_SEED_MIN_HITS}, "
        f"{CLOSURE_MAX_HOPS} hops, no new int_rom/0-cyc): +{added_closure} blocks -> {len(blocks)} total"
    )

    OUT_DIR.mkdir(parents=True, exist_ok=True)

    # Write arm9_types.h
    types_h = """#ifndef KOV3_ARM9_TYPES_H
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
    uint32_t v;
    __builtin_memcpy(&v, base + (uintptr_t)off, sizeof(v));
#ifdef WORDS_BIGENDIAN
#if defined(__GNUC__) && !defined(__SNC__)
    return __builtin_bswap32(v);
#else
    return arm9_bswap32(v);
#endif
#else
    return v;
#endif
}

static inline uint16_t arm9_load16_le(const uint8_t *base, uint32_t off) {
    uint16_t v;
    __builtin_memcpy(&v, base + (uintptr_t)off, sizeof(v));
#ifdef WORDS_BIGENDIAN
#if defined(__GNUC__) && !defined(__SNC__)
    return __builtin_bswap16(v);
#else
    return arm9_bswap16(v);
#endif
#else
    return v;
#endif
}

static inline void arm9_store32_le(uint8_t *base, uint32_t off, uint32_t val) {
#ifdef WORDS_BIGENDIAN
#if defined(__GNUC__) && !defined(__SNC__)
    uint32_t v = __builtin_bswap32(val);
#else
    uint32_t v = arm9_bswap32(val);
#endif
#else
    uint32_t v = val;
#endif
    __builtin_memcpy(base + (uintptr_t)off, &v, sizeof(v));
}

static inline void arm9_store16_le(uint8_t *base, uint32_t off, uint16_t val) {
#ifdef WORDS_BIGENDIAN
#if defined(__GNUC__) && !defined(__SNC__)
    uint16_t v = __builtin_bswap16(val);
#else
    uint16_t v = arm9_bswap16(val);
#endif
#else
    uint16_t v = val;
#endif
    __builtin_memcpy(base + (uintptr_t)off, &v, sizeof(v));
}

static inline uint32_t arm9_read32(Arm9VM *vm, uint32_t addr) {
    addr &= 0x7FFFFFFFu;
    uint32_t rot = (addr & 3u) * 8u;
    uint32_t a = addr & ~3u;
    uint32_t res;
    if (__builtin_expect((a & 0x7FF80000u) == 0x20000000u, 1)) {
        res = arm9_load32_le(vm->arm_ram, a & 0x0007FFFFu);
        if (__builtin_expect(a == 0x200000B4u && res == 0u && vm->pc >= 0x10007298u && vm->pc <= 0x1000729eu, 0)) {
            if (arm9_load32_le(vm->arm_ram, 0x00B8u) == 0u) {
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
        *cout = (sh < 32u) ? ((val >> (sh - 1u)) & 1u) : ((val >> 31) & 1u);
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
"""
    (OUT_DIR / "arm9_types.h").write_text(types_h, encoding="utf-8")

    # Assign blocks to shards by contiguous sorted PC ranges for maximum same-shard
    # sibling tail-call chaining (~79.5% vs ~10.3% under i%8 round-robin) and I-cache locality.
    blocks_sorted = sorted(blocks)
    n_blocks = len(blocks_sorted)
    shard_blocks: list[list[int]] = [[] for _ in range(NUM_SHARDS)]
    pc_to_shard: dict[int, int] = {}
    for i, pc_t in enumerate(blocks_sorted):
        sh = (i * NUM_SHARDS) // n_blocks
        shard_blocks[sh].append(pc_t)
        pc_to_shard[pc_t] = sh

    for sh in range(NUM_SHARDS):
        c_lines = [
            '#include "arm9_types.h"',
            '#if defined(__GNUC__)',
            '#define ARM9_BLK_ATTR __attribute__((noinline))',
            '#else',
            '#define ARM9_BLK_ATTR',
            '#endif',
            "",
        ]
        for pc_t in shard_blocks[sh]:
            c_lines.append(f"ARM9_BLK_ATTR void arm9_blk_{pc_t:08x}(Arm9VM *vm);")
        c_lines.append("")

        for pc_t in shard_blocks[sh]:
            is_thumb = (pc_t & 1) != 0
            if is_thumb:
                body, targets, cyc = decode_thumb_block(rom, pc_t & ~1)
            else:
                body, targets, cyc = decode_arm_block(rom, pc_t)

            # Determine used registers for dead-reg pruning
            code_str = "\n".join(body)
            used_regs = [r for r in range(15) if f"r{r}" in code_str]

            c_lines.append(f"ARM9_BLK_ATTR void arm9_blk_{pc_t:08x}(Arm9VM *vm) {{")
            if used_regs:
                decls = ", ".join(f"r{r} = vm->r[{r}]" for r in used_regs)
                c_lines.append(f"    uint32_t {decls};")
            c_lines.append("    uint32_t cpsr = vm->cpsr;")
            c_lines.extend(body)
            if used_regs:
                stores = " ".join(f"vm->r[{r}] = r{r};" for r in used_regs)
                c_lines.append(f"    {stores}")
            c_lines.append("    vm->cpsr = cpsr;")
            c_lines.append(f"    vm->cycles -= {cyc};")
            if "goto out;" in code_str:
                c_lines.append("    goto done_ret;")
                c_lines.append("out:")
                if used_regs:
                    c_lines.append(f"    {' '.join(f'vm->r[{r}] = r{r};' for r in used_regs)}")
                c_lines.append("    vm->cpsr = cpsr;")
                c_lines.append(f"    vm->cycles -= {cyc};")
                c_lines.append("    return;")
                c_lines.append("done_ret:")
            # Direct same-shard chaining
            same_shard_tgts = sorted({t for t in targets if pc_to_shard.get(t) == sh})
            if same_shard_tgts:
                c_lines.append("    if (__builtin_expect(vm->cycles > 0 && !vm->exit_code, 1)) {")
                c_lines.append("        const uint32_t npc_t = vm->pc | ((cpsr >> 5) & 1u);")
                for t in same_shard_tgts:
                    c_lines.append(f"        if (npc_t == 0x{t:08x}u) return arm9_blk_{t:08x}(vm);")
                c_lines.append("    }")
            c_lines.append("}")
            c_lines.append("")
        (OUT_DIR / f"arm9_code_{sh}.c").write_text("\n".join(c_lines), encoding="utf-8")

    # Write arm9_dispatch_table.c (32768-slot open-addressed hash table + 2048-slot L1)
    disp = ['#include "arm9_types.h"', ""]
    for pc_t in blocks:
        disp.append(f"extern void arm9_blk_{pc_t:08x}(Arm9VM *vm);")
    disp.append("")
    disp.append("typedef struct { uint32_t pc_t; Arm9BlockFn fn; } Arm9HashSlot;")
    disp.append("static Arm9HashSlot s_arm9_hash[32768];")
    disp.append("static Arm9HashSlot s_arm9_l1[2048];")
    disp.append("static int s_arm9_hash_ready = 0;")
    disp.append("static const struct { uint32_t pc_t; Arm9BlockFn fn; } s_arm9_init[] = {")
    for pc_t in blocks:
        disp.append(f"    {{ 0x{pc_t:08x}u, arm9_blk_{pc_t:08x} }},")
    disp.append("};")
    disp.append("""
static void arm9_hash_init(void) {
    for (size_t i = 0; i < sizeof(s_arm9_init) / sizeof(s_arm9_init[0]); ++i) {
        uint32_t k = s_arm9_init[i].pc_t;
        uint32_t idx = ((k >> 1) * 2654435761u) & 32767u;
        while (s_arm9_hash[idx].pc_t) idx = (idx + 1u) & 32767u;
        s_arm9_hash[idx].pc_t = k;
        s_arm9_hash[idx].fn = s_arm9_init[i].fn;
    }
    s_arm9_hash_ready = 1;
}

Arm9BlockFn arm9_find_block(uint32_t pc_t) {
    uint32_t l1 = ((pc_t >> 1) ^ (pc_t >> 12)) & 2047u;
    if (__builtin_expect(s_arm9_l1[l1].pc_t == pc_t, 1)) return s_arm9_l1[l1].fn;
    if (__builtin_expect(!s_arm9_hash_ready, 0)) arm9_hash_init();
    uint32_t idx = ((pc_t >> 1) * 2654435761u) & 32767u;
    while (s_arm9_hash[idx].pc_t) {
        if (s_arm9_hash[idx].pc_t == pc_t) {
            s_arm9_l1[l1].pc_t = pc_t;
            s_arm9_l1[l1].fn = s_arm9_hash[idx].fn;
            return s_arm9_hash[idx].fn;
        }
        idx = (idx + 1u) & 32767u;
    }
    return NULL;
}
""")
    (OUT_DIR / "arm9_dispatch_table.c").write_text("\n".join(disp), encoding="utf-8")
    print(f"Generated {len(blocks)} ARM9 blocks across {NUM_SHARDS} shards in {OUT_DIR}")


if __name__ == "__main__":
    main()
