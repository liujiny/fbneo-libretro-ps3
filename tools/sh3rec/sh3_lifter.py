#!/usr/bin/env python3
"""
sh3_lifter.py - SH-3 (Hitachi SH7709S) to Native C Static Recompiler Lifter Framework
Targeting PS3 Cell PPU (PowerPC 64-bit, Big-Endian) via PSL1GHT / Cell SDK Toolchain.

Key Design Elements:
  1. Zero Byte-Swapping: Memory accesses to Work RAM (0x0C000000) and ROM (0x00000000)
     are 100% Big-Endian native pointer dereferences on PowerPC.
  2. Local Register Promotion: Basic block functions promote R0..R15, PR, T to C local
     variables, allowing ppu-gcc -O3 to bind them directly to PPU GPRs r14..r31.
  3. Precise Delay Slot Semantics:
     - Branch condition / target address is latched BEFORE delay slot execution.
     - Delay slot instruction executes.
     - Latched target address is committed to ctx->pc.
  4. Direct O(1) Function Pointer Dispatch Table:
     - Global linear array g_block_dispatch[pc >> 1] eliminates JIT runtime hash lookups.
"""

import os
import sys
import struct
from collections import deque
from sh3_opcodes import decode_insn, DecodedInsn


class BasicBlock:
    def __init__(self, start_pc):
        self.start_pc = start_pc
        self.insns = []            # List of DecodedInsn
        self.branch_insn = None    # DecodedInsn of the branch (if any)
        self.delay_insn = None     # DecodedInsn of the delay slot (if any)
        self.cycles = 0            # Accumulated cycle cost
        self.fallthrough_pc = None # Target PC if execution continues linearly
        self.target_pc = None      # Target PC of direct branch


class Sh3Lifter:
    def __init__(self, rom_path, ram_path=None, out_dir="standalone/gen",
                 precise_loop_budget=False):
        self.out_dir = out_dir
        # Experimental: requires the runtime's native-yield handling. It
        # bounds whole iterations only; timer/MMIO safety is the caller's job.
        self.precise_loop_budget = precise_loop_budget
        os.makedirs(self.out_dir, exist_ok=True)

        with open(rom_path, "rb") as f:
            self.rom = f.read()
        self.rom_size = len(self.rom)
        self.rom_words = struct.unpack(f">{self.rom_size // 2}H", self.rom)

        self.ram = b""
        self.ram_size = 0
        self.ram_words = ()
        if ram_path and os.path.exists(ram_path):
            with open(ram_path, "rb") as f:
                self.ram = f.read()
            self.ram_size = len(self.ram)
            if self.ram_size >= 0x700 and self.rom_size >= 0x210:
                ram_ba = bytearray(self.ram)
                ram_ba[0x100:0x110] = self.rom[0x1dc:0x1ec]
                ram_ba[0x400:0x410] = self.rom[0x1ec:0x1fc]
                ram_ba[0x600:0x614] = self.rom[0x1fc:0x210]
                self.ram = bytes(ram_ba)
            self.ram_words = struct.unpack(f">{self.ram_size // 2}H", self.ram)

        self.blocks = {}          # norm_pc -> BasicBlock
        self.entry_points = set() # Set of discovered code entry PCs

    def get_opcode(self, pc):
        """Fetch 16-bit Big-Endian opcode at virtual address pc."""
        norm = pc & 0x1FFFFFFF
        if norm >= 0x0C000000:
            off = norm - 0x0C000000
            if 0 <= off + 1 < self.ram_size:
                return self.ram_words[off // 2]
        elif 0 <= norm + 1 < self.rom_size:
            return self.rom_words[norm // 2]
        return 0

    def add_entry_point(self, pc):
        norm = pc & 0x1FFFFFFF
        if (norm & 1) == 0:
            self.entry_points.add(norm)

    def load_block_list(self, list_path):
        print(f"[LIFTER] Loading targeted block list from {list_path}...")
        with open(list_path, "r") as f:
            for line in f:
                line = line.strip()
                if line:
                    pc = int(line, 16) & 0x1FFFFFFF
                    # Filter out instructions inside tight loops that must not be split
                    if 0x0c1d1ccc <= pc <= 0x0c1d1e14:
                        continue
                    if pc == 0x0c1d14ac or pc == 0x0c1d14ae or pc == 0x0c1d14b0:
                        continue
                    if 0x0c000700 <= pc <= 0x0c002000 and (pc & 0xff) == 0:
                        continue
                    self.add_entry_point(pc)

        # Add essential vectors
        self.add_entry_point(0x00000000)
        self.add_entry_point(0x0C000100)
        self.add_entry_point(0x0C000400)
        self.add_entry_point(0x0C000600)
        self.add_entry_point(0x0C1E3C70)
        self.add_entry_point(0x0C1D14A4)
        self.add_entry_point(0x0C1D14AA)
        self.add_entry_point(0x0C1D14B2)
        self.add_entry_point(0x0C1D1C9C)
        self.add_entry_point(0x0C1D1CB6)
        self.add_entry_point(0x0C1D1CC0)
        self.add_entry_point(0x0C1D1CCA)
        self.add_entry_point(0x0C1D1E48)
        self.add_entry_point(0x0C1D1E4A)
        self.add_entry_point(0x0C1D1E52)

        # Add ISR vectors from vector table at 0x0c001000
        if self.ram_size >= 0x2000:
            off = 0x1000
            for i in range(0, 0x1000, 4):
                val = struct.unpack(">I", self.ram[off+i:off+i+4])[0]
                if val != 0:
                    self.add_entry_point(val & 0x1FFFFFFF)

        print(f"[LIFTER] Loaded {len(self.entry_points):,} targeted blocks.")

    def scan_entry_points(self):
        """Initial discovery of vectors and literal pool pointers."""
        print("[LIFTER] Discovering code entry points...")
        # Known Cave CV1000 SH-3 vectors
        self.add_entry_point(0x00000000) # Reset Vector
        self.add_entry_point(0x0C000100) # TLB Miss Vector
        self.add_entry_point(0x0C000400) # Exception Vector
        self.add_entry_point(0x0C000600) # Interrupt Vector
        self.add_entry_point(0x0C1E3C70) # Fastboot main loop entry
        self.add_entry_point(0x0C002AC4) # Decompressor
        self.add_entry_point(0x0C002310) # Slice / Timer interrupt handler
        self.add_entry_point(0x0C1DE164) # Post-decompress main game entry
        self.add_entry_point(0x0C002A30) # Uncached P2 mirror entry
        self.add_entry_point(0x0C1D14A4)
        self.add_entry_point(0x0C1D14AA)
        self.add_entry_point(0x0C1D14B2)
        self.add_entry_point(0x0C1D1C9C)
        self.add_entry_point(0x0C1D1CB6)
        self.add_entry_point(0x0C1D1CC0)
        self.add_entry_point(0x0C1D1CCA)
        self.add_entry_point(0x0C1D1E48)
        self.add_entry_point(0x0C1D1E4A)
        self.add_entry_point(0x0C1D1E52)

        # Scan interrupt vector table at 0x0c001000
        if self.ram_size >= 0x2000:
            off = 0x1000
            for i in range(0, 0x1000, 4):
                val = struct.unpack(">I", self.ram[off+i:off+i+4])[0]
                if val != 0:
                    self.add_entry_point(val & 0x1FFFFFFF)

        # Scan ROM literal pools for valid function pointers
        scan_rom_len = min(0x80000, self.rom_size)
        u32_count = scan_rom_len // 4
        rom_ptrs = struct.unpack(f">{u32_count}I", self.rom[:scan_rom_len])
        for ptr in rom_ptrs:
            phys = ptr & 0x1FFFFFFF
            if (phys & 1) == 0:
                if (0 <= phys < scan_rom_len) or (0x0C000000 <= phys < 0x0C800000):
                    self.add_entry_point(phys)

        # Scan RAM initial snapshot literal pools
        if self.ram_size > 0:
            scan_ram_len = min(0x400000, self.ram_size)
            ram_ptrs = struct.unpack(f">{scan_ram_len // 4}I", self.ram[:scan_ram_len])
            for ptr in ram_ptrs:
                phys = ptr & 0x1FFFFFFF
                if (phys & 1) == 0:
                    if (0 <= phys < scan_rom_len) or (0x0C000000 <= phys < 0x0C800000):
                        self.add_entry_point(phys)

        print(f"[LIFTER] Found {len(self.entry_points):,} candidate entry points.")

    def trace_all_blocks(self):
        """Perform recursive disassembly to discover Basic Blocks."""
        print("[LIFTER] Tracing control flow graph (CFG)...")
        queue = deque(sorted(self.entry_points))
        visited_pcs = set()

        while queue:
            start_pc = queue.popleft()
            norm_pc = start_pc & 0x1FFFFFFF
            if norm_pc in self.blocks:
                continue

            bb = BasicBlock(norm_pc)
            curr = norm_pc
            is_ram = curr >= 0x0C000000
            max_limit = (0x0C000000 + self.ram_size) if is_ram else self.rom_size

            while curr < max_limit:
                if curr != norm_pc and (curr in self.blocks or curr in self.entry_points):
                    # Merge with existing block or entry point
                    bb.fallthrough_pc = curr
                    break

                visited_pcs.add(curr)
                op = self.get_opcode(curr)
                insn = decode_insn(curr, op)

                if "unknown" in insn.mnemonic or op == 0x0000:
                    # Illegal opcode or literal pool data
                    break

                bb.insns.append(insn)
                bb.cycles += insn.cycles

                if insn.is_branch:
                    # Check for closed while/until loop pattern:
                    # e.g., bt <exit>; nop; bra <start_pc>; nop
                    if (insn.mnemonic.startswith("bt") or insn.mnemonic.startswith("bf")) and not insn.is_delay_slot:
                        next_pc = curr + 2
                        next_op = self.get_opcode(next_pc)
                        next_insn = decode_insn(next_pc, next_op)
                        bra_cand_pc = next_pc
                        bra_cand = next_insn
                        has_intervening_nop = False
                        if bra_cand.mnemonic == "nop":
                            has_intervening_nop = True
                            bra_cand_pc = next_pc + 2
                            bra_cand = decode_insn(bra_cand_pc, self.get_opcode(bra_cand_pc))

                        if bra_cand.mnemonic.startswith("bra ") and bra_cand.branch_target is not None:
                            if (bra_cand.branch_target & 0x1FFFFFFF) == norm_pc:
                                # We found a closed loop!
                                exit_target = insn.branch_target & 0x1FFFFFFF
                                bb.has_closed_loop = True
                                bb.loop_exit_target = exit_target
                                bb.loop_exit_cond = insn.mnemonic
                                bb.loop_exit_insn = insn
                                if has_intervening_nop:
                                    bb.insns.append(next_insn)
                                    bb.cycles += next_insn.cycles
                                    visited_pcs.add(next_pc)
                                bb.branch_insn = bra_cand
                                bb.target_pc = norm_pc
                                bb.cycles += bra_cand.cycles
                                visited_pcs.add(bra_cand_pc)
                                delay_pc = bra_cand_pc + 2
                                delay_op = self.get_opcode(delay_pc)
                                delay_insn = decode_insn(delay_pc, delay_op)
                                bb.delay_insn = delay_insn
                                bb.cycles += delay_insn.cycles
                                visited_pcs.add(delay_pc)
                                bb.fallthrough_pc = exit_target
                                self.entry_points.add(exit_target)
                                if exit_target not in self.blocks:
                                    queue.append(exit_target)
                                break

                    bb.branch_insn = insn
                    if insn.is_delay_slot:
                        delay_pc = curr + 2
                        delay_op = self.get_opcode(delay_pc)
                        delay_insn = decode_insn(delay_pc, delay_op)
                        bb.delay_insn = delay_insn
                        bb.cycles += delay_insn.cycles
                        visited_pcs.add(delay_pc)

                    # Enqueue branch target
                    if insn.branch_target is not None:
                        bt = insn.branch_target & 0x1FFFFFFF
                        bb.target_pc = bt
                        self.entry_points.add(bt)
                        if bt not in self.blocks:
                            queue.append(bt)

                    # Enqueue fallthrough target for calls and conditional branches
                    if insn.is_call or insn.mnemonic.startswith("bt") or insn.mnemonic.startswith("bf"):
                        fall = (curr + (4 if insn.is_delay_slot else 2)) & 0x1FFFFFFF
                        bb.fallthrough_pc = fall
                        self.entry_points.add(fall)
                        if fall not in self.blocks:
                            queue.append(fall)
                    break

                curr += 2
                if len(bb.insns) >= 256:
                    # Cap block length to avoid excessive register pressure
                    fall = curr & 0x1FFFFFFF
                    bb.fallthrough_pc = fall
                    self.entry_points.add(fall)
                    if fall not in self.blocks:
                        queue.append(fall)
                    break

            if bb.insns:
                self.blocks[norm_pc] = bb

        print(f"[LIFTER] Traced {len(self.blocks):,} unique Basic Blocks.")

    def emit_c_block(self, f, bb):
        """Emit optimized C code for a single Basic Block."""
        pc = bb.start_pc
        f.write(f"/* Block 0x{pc:08x}: {len(bb.insns)} instructions, {bb.cycles} cycles */\n")
        f.write(f"void block_{pc:08x}(sh3_context_t *ctx) {{\n")

        # Promote registers to C local variables for PPU-GCC register allocation
        f.write("    uint32_t r0 = ctx->r[0],   r1 = ctx->r[1],   r2 = ctx->r[2],   r3 = ctx->r[3];\n")
        f.write("    uint32_t r4 = ctx->r[4],   r5 = ctx->r[5],   r6 = ctx->r[6],   r7 = ctx->r[7];\n")
        f.write("    uint32_t r8 = ctx->r[8],   r9 = ctx->r[9],   r10 = ctx->r[10], r11 = ctx->r[11];\n")
        f.write("    uint32_t r12 = ctx->r[12], r13 = ctx->r[13], r14 = ctx->r[14], r15 = ctx->r[15];\n")
        f.write("    uint32_t pr = ctx->pr, gbr = ctx->gbr, vbr = ctx->vbr, sr = ctx->sr;\n")
        f.write("    uint32_t mach = ctx->mach, macl = ctx->macl, t = ctx->t;\n\n")

        # Closed while/until loop with local goto loop_start
        if getattr(bb, 'has_closed_loop', False):
            f.write("loop_start:\n")
            for insn in bb.insns:
                if insn == bb.loop_exit_insn:
                    exit_target = bb.loop_exit_target
                    cond = "t" if bb.loop_exit_cond.startswith("bt") else "!t"
                    f.write(f"    /* Loop exit: {insn.pc:08x}: {insn.mnemonic} */\n")
                    f.write(f"    if ({cond}) {{\n")
                    f.write(f"        ctx->pc = 0x{exit_target:08x}u;\n")
                    f.write(f"        goto block_exit;\n")
                    f.write(f"    }}\n")
                elif insn == bb.branch_insn:
                    break
                else:
                    f.write(f"    /* {insn.pc:08x}: {insn.mnemonic} */\n")
                    f.write(f"    {insn.c_code}\n")

            d_insn = bb.delay_insn
            if d_insn:
                f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                f.write(f"    {d_insn.c_code}\n")
            f.write(f"    ctx->cycles -= {bb.cycles};\n")
            f.write(f"    if (__builtin_expect(ctx->cycles > 0, 1)) goto loop_start;\n")
            f.write(f"    ctx->pc = 0x{bb.start_pc:08x}u;\n")
            f.write(f"    goto block_done;\n")
            f.write("block_exit:\n")
            f.write(f"    ctx->cycles -= {bb.cycles};\n")
            f.write("block_done:\n")
            f.write("    ctx->r[0] = r0;   ctx->r[1] = r1;   ctx->r[2] = r2;   ctx->r[3] = r3;\n")
            f.write("    ctx->r[4] = r4;   ctx->r[5] = r5;   ctx->r[6] = r6;   ctx->r[7] = r7;\n")
            f.write("    ctx->r[8] = r8;   ctx->r[9] = r9;   ctx->r[10] = r10; ctx->r[11] = r11;\n")
            f.write("    ctx->r[12] = r12; ctx->r[13] = r13; ctx->r[14] = r14; ctx->r[15] = r15;\n")
            f.write("    ctx->pr = pr; ctx->gbr = gbr; ctx->vbr = vbr; ctx->sr = sr;\n")
            f.write("    ctx->mach = mach; ctx->macl = macl; ctx->t = t;\n")
            f.write("}\n\n")
            return

        # Emit non-branch instructions
        b_insn = bb.branch_insn
        d_insn = bb.delay_insn

        has_self_loop = False
        if b_insn and b_insn.branch_target is not None:
            if (b_insn.branch_target & 0x1FFFFFFF) == pc:
                has_self_loop = True

        if has_self_loop:
            f.write("loop_start:\n")

        bounded_loop = (self.precise_loop_budget and has_self_loop and
                        b_insn.mnemonic.startswith(('bt/s', 'bf/s')))
        if bounded_loop:
            # Keep branch-local declarations scoped so the early yield is
            # valid GNU C++98 as well as C. Never execute half an iteration.
            f.write("    {\n")
            f.write(f"    if (ctx->cycles < {bb.cycles + 1}) {{\n")
            f.write(f"        ctx->pc = 0x{pc:08x}u;\n")
            f.write("        ctx->exit_code = 1; /* native remainder */\n")
            f.write("        goto loop_done;\n    }\n")

        for insn in bb.insns:
            if insn == bb.branch_insn:
                break
            f.write(f"    /* {insn.pc:08x}: {insn.mnemonic} */\n")
            f.write(f"    {insn.c_code}\n")

        # Emit branch and delay slot logic
        if b_insn:
            f.write(f"\n    /* Branch: {b_insn.pc:08x}: {b_insn.mnemonic} */\n")
            mnem = b_insn.mnemonic

            if mnem.startswith("trapa "):
                f.write(f"    {b_insn.c_code}\n")
                f.write(f"    ctx->pc = 0x{(b_insn.pc + 2) & 0x1FFFFFFF:08x}u;\n")

            elif mnem.startswith("bt/s"): # Conditional branch with delay slot
                target = b_insn.branch_target & 0x1FFFFFFF
                fall = (b_insn.pc + 4) & 0x1FFFFFFF
                f.write(f"    uint32_t cond_taken = t;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                if has_self_loop:
                    f.write(f"    ctx->cycles -= {bb.cycles} + cond_taken;\n")
                    f.write(f"    if (cond_taken) {{\n")
                    f.write(f"        if (__builtin_expect(ctx->cycles > 0, 1)) goto loop_start;\n")
                    f.write(f"        ctx->pc = 0x{target:08x}u;\n")
                    f.write(f"    }} else {{\n")
                    f.write(f"        ctx->pc = 0x{fall:08x}u;\n")
                    f.write(f"    }}\n")
                else:
                    f.write("    ctx->cycles -= cond_taken;\n")
                    f.write(f"    ctx->pc = cond_taken ? 0x{target:08x}u : 0x{fall:08x}u;\n")

            elif mnem.startswith("bf/s"): # Conditional branch with delay slot
                target = b_insn.branch_target & 0x1FFFFFFF
                fall = (b_insn.pc + 4) & 0x1FFFFFFF
                f.write(f"    uint32_t cond_taken = !t;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                if has_self_loop:
                    f.write(f"    ctx->cycles -= {bb.cycles} + cond_taken;\n")
                    f.write(f"    if (cond_taken) {{\n")
                    f.write(f"        if (__builtin_expect(ctx->cycles > 0, 1)) goto loop_start;\n")
                    f.write(f"        ctx->pc = 0x{target:08x}u;\n")
                    f.write(f"    }} else {{\n")
                    f.write(f"        ctx->pc = 0x{fall:08x}u;\n")
                    f.write(f"    }}\n")
                else:
                    f.write("    ctx->cycles -= cond_taken;\n")
                    f.write(f"    ctx->pc = cond_taken ? 0x{target:08x}u : 0x{fall:08x}u;\n")

            elif mnem.startswith("bt"): # Conditional branch (no delay slot)
                target = b_insn.branch_target & 0x1FFFFFFF
                fall = (b_insn.pc + 2) & 0x1FFFFFFF
                f.write(f"    ctx->pc = t ? 0x{target:08x}u : 0x{fall:08x}u;\n")

            elif mnem.startswith("bf"): # Conditional branch (no delay slot)
                target = b_insn.branch_target & 0x1FFFFFFF
                fall = (b_insn.pc + 2) & 0x1FFFFFFF
                f.write(f"    ctx->pc = !t ? 0x{target:08x}u : 0x{fall:08x}u;\n")

            elif mnem.startswith("bra "): # Unconditional PC-relative branch
                target = b_insn.branch_target & 0x1FFFFFFF
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = 0x{target:08x}u;\n")

            elif mnem.startswith("bsr "): # Subroutine call
                target = b_insn.branch_target & 0x1FFFFFFF
                ret_pc = (b_insn.pc + 4) & 0x1FFFFFFF
                f.write(f"    pr = 0x{ret_pc:08x}u;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = 0x{target:08x}u;\n")

            elif mnem.startswith("braf"): # Dynamic branch PC + 4 + Rn
                rn = (b_insn.op >> 8) & 0xF
                f.write(f"    uint32_t target_pc = (0x{(b_insn.pc + 4) & 0x1FFFFFFF:08x}u + r{rn}) & 0x1FFFFFFFu;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")

            elif mnem.startswith("bsrf"): # Dynamic call PC + 4 + Rn
                rn = (b_insn.op >> 8) & 0xF
                ret_pc = (b_insn.pc + 4) & 0x1FFFFFFF
                f.write(f"    uint32_t target_pc = (0x{ret_pc:08x}u + r{rn}) & 0x1FFFFFFFu;\n")
                f.write(f"    pr = 0x{ret_pc:08x}u;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")

            elif mnem.startswith("jmp"): # Indirect jump @Rn
                rn = (b_insn.op >> 8) & 0xF
                f.write(f"    uint32_t target_pc = r{rn} & 0x1FFFFFFFu;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")

            elif mnem.startswith("jsr"): # Indirect call @Rn
                rn = (b_insn.op >> 8) & 0xF
                ret_pc = (b_insn.pc + 4) & 0x1FFFFFFF
                f.write(f"    uint32_t target_pc = r{rn} & 0x1FFFFFFFu;\n")
                f.write(f"    pr = 0x{ret_pc:08x}u;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")

            elif mnem == "rts": # Subroutine return
                f.write(f"    uint32_t target_pc = pr & 0x1FFFFFFFu;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")

            elif mnem == "rte": # Return from exception
                f.write(f"    uint32_t target_pc = ctx->spc & 0x1FFFFFFFu;\n")
                f.write(f"    if ((sr ^ ctx->ssr) & (1u << 29)) {{\n")
                f.write(f"        uint32_t b_tmp;\n")
                for r_idx in range(8):
                    f.write(f"        b_tmp = ctx->r_bank[{r_idx}]; ctx->r_bank[{r_idx}] = r{r_idx}; r{r_idx} = b_tmp;\n")
                f.write(f"    }}\n")
                f.write(f"    sr = ctx->ssr; t = sr & 1;\n")
                if d_insn:
                    f.write(f"    /* Delay slot: {d_insn.pc:08x}: {d_insn.mnemonic} */\n")
                    f.write(f"    {d_insn.c_code}\n")
                f.write(f"    ctx->pc = target_pc;\n")
        elif bb.fallthrough_pc:
            f.write(f"\n    /* Fallthrough */\n")
            f.write(f"    ctx->pc = 0x{bb.fallthrough_pc:08x}u;\n")

        # Write back local variables to the context struct
        if bounded_loop:
            f.write("    }\nloop_done:\n")
        # Delayed conditional self-loops already charge each iteration above.
        if not (has_self_loop and b_insn.mnemonic.startswith(('bt/s', 'bf/s'))):
            f.write(f"\n    ctx->cycles -= {bb.cycles};\n")
        f.write("    ctx->r[0] = r0;   ctx->r[1] = r1;   ctx->r[2] = r2;   ctx->r[3] = r3;\n")
        f.write("    ctx->r[4] = r4;   ctx->r[5] = r5;   ctx->r[6] = r6;   ctx->r[7] = r7;\n")
        f.write("    ctx->r[8] = r8;   ctx->r[9] = r9;   ctx->r[10] = r10; ctx->r[11] = r11;\n")
        f.write("    ctx->r[12] = r12; ctx->r[13] = r13; ctx->r[14] = r14; ctx->r[15] = r15;\n")
        f.write("    ctx->pr = pr; ctx->gbr = gbr; ctx->vbr = vbr; ctx->sr = sr;\n")
        f.write("    ctx->mach = mach; ctx->macl = macl; ctx->t = t;\n")
        f.write("}\n\n")

    def emit_source_files(self, num_files=8):
        """Partition compiled blocks into C source files and emit the master dispatch table."""
        print(f"[LIFTER] Emitting C source files partitioned across {num_files} translation units...")
        sorted_pcs = sorted(self.blocks.keys())
        total_blocks = len(sorted_pcs)
        chunk_size = (total_blocks + num_files - 1) // num_files

        for file_idx in range(num_files):
            file_pcs = sorted_pcs[file_idx * chunk_size : (file_idx + 1) * chunk_size]
            if not file_pcs:
                continue

            c_filename = f"sh3_code_{file_idx}.c"
            c_path = os.path.join(self.out_dir, c_filename)

            with open(c_path, "w") as f:
                f.write('/* Generated by sh3_lifter.py for PS3 Cell PPU */\n')
                f.write('#include "sh3_context.h"\n\n')

                f.write('#ifdef __cplusplus\nextern "C" {\n#endif\n\n')

                for pc in file_pcs:
                    self.emit_c_block(f, self.blocks[pc])

                f.write('\n#ifdef __cplusplus\n}\n#endif\n')

            print(f"[LIFTER] Written {c_filename} ({len(file_pcs):,} functions)")

        # Master Dispatcher using Switch-Case (0 Bytes BSS overhead!)
        tbl_path = os.path.join(self.out_dir, "sh3_dispatch_table.c")
        with open(tbl_path, "w") as f:
            f.write('/* Master Switch-Case Block Dispatcher for PS3 Static Recompiler */\n')
            f.write('#include "sh3_context.h"\n\n')
            f.write('#ifdef __cplusplus\nextern "C" {\n#endif\n\n')

            for pc in sorted_pcs:
                f.write(f"void block_{pc:08x}(sh3_context_t *ctx);\n")

            f.write("\nsh3_block_fn sh3_find_block(uint32_t pc) {\n")
            f.write("    switch (pc & 0x1FFFFFFFu) {\n")
            for pc in sorted_pcs:
                f.write(f"        case 0x{pc:08x}u: return block_{pc:08x};\n")

            # A block is valid only at its exact guest entry PC. Interior
            # entries and other vectors must fall back, not restart a block.

            f.write("        default: return NULL;\n")
            f.write("    }\n")
            f.write("}\n\n")

            f.write("void sh3_init_dispatch_table(void) {\n")
            f.write("    /* Zero BSS initialization needed for switch-case dispatcher */\n")
            f.write("}\n\n")
            f.write('#ifdef __cplusplus\n}\n#endif\n')

        print(f"[LIFTER] Master dispatch table written to: {tbl_path}")
        print("[LIFTER] Recompilation phase completed successfully.")

    def emit_battle_superblocks(self, pcs, group_size=128, **options):
        """Opt-in guarded combat translation; canonical blocks stay unchanged.

        Uses a deadline supplied by the CPU scheduler. RAM-only instruction
        paths keep architectural registers in locals across direct C labels.
        MMIO, unsupported instructions and modified code yield before execution.
        """
        from battle_superblocks import emit
        return emit(self, pcs, group_size, **options)


if __name__ == "__main__":
    rom = sys.argv[1] if len(sys.argv) > 1 else "roms/ddpdfk/ddpdfk_program.bin"
    ram = sys.argv[2] if len(sys.argv) > 2 else "roms/ddpdfk/ddpdfk_ram_init.bin"
    out = sys.argv[3] if len(sys.argv) > 3 else "standalone/gen"
    block_list = sys.argv[4] if len(sys.argv) > 4 else None

    print("=" * 65)
    print(" SH-3 to Native C Static Recompiler Lifter (PS3 Cell PPU)")
    print("=" * 65)
    lifter = Sh3Lifter(rom, ram, out)
    if block_list and os.path.exists(block_list):
        lifter.load_block_list(block_list)
    else:
        lifter.scan_entry_points()
    lifter.trace_all_blocks()
    lifter.emit_source_files(num_files=1)
    print("=" * 65)
