#!/usr/bin/env python3
"""Check that TRAPA hands off at its own PC, after preceding guest effects."""
import io
import pathlib
import struct
import subprocess
import tempfile

from sh3_lifter import Sh3Lifter
from sh3_emitter import SH3Emitter

root = pathlib.Path(__file__).resolve().parents[2]


def function(source, signature):
    start = source.index(signature)
    brace = source.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


with tempfile.TemporaryDirectory(prefix='sh3-trapa-regression-') as temp:
    rom = pathlib.Path(temp) / 'trap.bin'
    # mov #7,r0; trapa #15; mov #99,r0; rts; nop
    rom.write_bytes(struct.pack('>6H', 0xe007, 0xc30f, 0xe063, 0x000b, 0x0009, 0x0009))
    lifter = Sh3Lifter(str(rom), out_dir=temp)
    lifter.add_entry_point(0)
    lifter.trace_all_blocks()
    bb = lifter.blocks[0]
    assert len(bb.insns) == 2, 'TRAPA must terminate the current block'
    assert bb.fallthrough_pc == 4, 'handler return must resume after TRAPA'
    output = io.StringIO()
    lifter.emit_c_block(output, bb)
    source = '#include "sh3_context.h"\n' + output.getvalue() + '''
int main(void) {
    sh3_context_t c; memset(&c,0,sizeof(c)); c.cycles=100;
    block_00000000(&c);
    return !(c.r[0]==7 && c.pc==4 && c.exit_code==0x10f && c.cycles==91);
}
'''
    exe = str(pathlib.Path(temp) / 'trap_test')
    subprocess.run(['cc', '-O2', '-std=c99', '-I'+str(root/'tools/sh3rec'),
                    '-x', 'c', '-', '-o', exe], input=source, text=True, check=True)
    subprocess.run([exe], check=True)

    emitter = SH3Emitter(rom, rom, temp)
    emitter.scan_all_code()
    emitter.emit_c_code(num_files=1)
    source = '''
#include "sh3_types.h"
int main(void) {
    Sh3VM vm = {0};
    vm.cycles = 100;
    sh3_init_dispatch_table();
    sh3_find_block(0)(&vm);
    return !(vm.r[0] == 7 && vm.pc == 4 && vm.exit_code == 0x10f && vm.cycles == 91);
}
'''
    subprocess.run(['cc', '-O2', '-std=c99', '-I'+temp, '-x', 'c', '-',
                    str(pathlib.Path(temp) / 'sh3_code_0.c'),
                    str(pathlib.Path(temp) / 'sh3_dispatch_table.c'), '-o', exe],
                   input=source, text=True, check=True)
    subprocess.run([exe], check=True)

    # Exercise the actual dispatcher handoff with the native exception entry,
    # bank switch and import/export functions, rather than a second trap model.
    native = (root/'src/cpu/sh4/sh4.cpp').read_text()
    common = (root/'src/cpu/sh4/sh4comn.inc').read_text()
    handoff = function(native, 'if ((g_vm.exit_code & 0xffffff00u) == 0x100u)')
    source = '''
#include "sh3_context.h"
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef int32_t INT32;
#define AM 0x1fffffffu
#define MD (1u<<30)
#define sRB (1u<<29)
#define BL (1u<<28)
#define CPU_TYPE_SH4 4
#define SH3_TRA_ADDR 0
#define SH3_EXPEVT_ADDR 1
#define TRA 0
#define EXPEVT 1
static Sh3VM g_vm;
static UINT32 m_pc,m_pr,m_sr,m_gbr,m_vbr,m_mach,m_macl,m_spc,m_ssr,m_sgr;
static UINT32 m_r[16],m_rbnk[2][8],m_delay,m_m[2],m_sh3internal_upper[2];
static INT32 m_sh4_icount,sh3_total_cycles;
static int m_cpu_type=3,irq_recomputes;
static void sh4_exception_recompute(void) { ++irq_recomputes; }
'''
    source += function(common, 'static void sh4_change_register_bank(int to)')
    source += function(native, 'static inline void TRAPA(const UINT16 opcode)')
    source += function(native, 'static void sh3_static_import_state()')
    source += function(native, 'static void sh3_static_export_state()')
    source += output.getvalue()
    source += 'static void handoff(void) {' + handoff + '}\n'
    source += '''
int main(void) {
    for (int bank=0;bank<2;bank++) {
        memset(&g_vm,0,sizeof(g_vm));
        g_vm.sr=0x40000001u | (bank ? sRB : 0); g_vm.t=1;
        g_vm.vbr=0x0c000000; g_vm.r[15]=0x0cffff00;
        g_vm.r_bank[0]=0x222; g_vm.cycles=100;
        m_sh4_icount=77; sh3_total_cycles=99; irq_recomputes=0;
        block_00000000(&g_vm); handoff();
        if(g_vm.pc!=0x0c000100 || g_vm.spc!=4 ||
           g_vm.ssr!=(0x40000001u | (bank ? sRB : 0)) ||
           g_vm.sr!=0x70000001u || g_vm.r[0]!=(bank ? 7u : 0x222u) ||
           g_vm.r_bank[0]!=(bank ? 0x222u : 7u) || m_sgr!=0x0cffff00 ||
           m_sh3internal_upper[SH3_TRA_ADDR]!=60 ||
           m_sh3internal_upper[SH3_EXPEVT_ADDR]!=0x160 ||
           g_vm.cycles!=91 || m_sh4_icount!=77 || sh3_total_cycles!=99 ||
           g_vm.exit_code!=0 || irq_recomputes!=1) return 1;
    }
    return 0;
}
'''
    subprocess.run(['cc', '-O2', '-std=c99', '-I'+str(root/'tools/sh3rec'),
                    '-x', 'c', '-', '-o', exe], input=source, text=True, check=True)
    subprocess.run([exe], check=True)
print('PASS: TRAPA block boundary and native exception handoff (both banks, cycles, TRA/EXPEVT/SSR/SPC/SGR)')
