#!/usr/bin/env python3
"""AOT straight-line traces using production instruction helpers and scheduling.

Each instruction still fetches and validates its own opcode, samples IRQs and
advances timers exactly as Sh3Run_normal. No VM handoff is added. We omit the
static-entry lookup only at internal addresses absent from the immutable table.
Changed opcodes execute once through the generic decoder and leave the trace.
"""
import argparse
import pathlib
import re
import tempfile
from build_native_page import decoder_oracle, ROOT
from test_static_timer_handoff import source, function
from sh3_lifter import Sh3Lifter
from sh3_opcodes import decode_insn

ALLOWED = {'mov.l','mov.w','mov.b','mov','add','sub','and','or','xor','tst',
           'shll','shll2','shll8','shll16','shlr','shlr2','shlr8','shlr16',
           'nop','cmp/eq','cmp/hs','cmp/gt','cmp/ge','cmp/hi','extu.b','extu.w',
           'exts.b','exts.w','neg','not','swap.b','swap.w'}


def select(profile, table, limit=12, length=16):
    counts = {int(pc,16):int(n) for pc,n in
              re.findall(r'^pc ([0-9a-f]+) (\d+)$',profile,re.M)}
    entries = {int(pc,16) for pc in re.findall(r'case 0x([0-9a-fA-F]+)u?:',table)}
    mapping, names, decoder = decoder_oracle()
    with tempfile.TemporaryDirectory(prefix='sh3-trace-image-') as temp:
        lifter = Sh3Lifter(str(ROOT/'roms/ddpdfk/ddpdfk_program.bin'),
                          str(ROOT/'roms/ddpdfk/ddpdfk_ram_init.bin'),temp)
        candidates = []
        for pc in counts:
            if not 0x0c000002 <= pc < 0x0cffffe0 or pc in entries:
                continue
            if decode_insn(pc-2,lifter.get_opcode(pc-2)).is_delay_slot:
                continue
            insns = []
            for off in range(length):
                address = pc+off*2
                op = lifter.get_opcode(address)
                insn = decode_insn(address,op)
                if address in entries or insn.is_branch or not mapping[op] or \
                   insn.mnemonic.split()[0] not in ALLOWED:
                    break
                insns.append((address,op,mapping[op]))
            if len(insns) >= 4:
                candidates.append((sum(counts.get(i[0],0) for i in insns),pc,insns))
    selected, used = [], set()
    for _,pc,insns in sorted(candidates,reverse=True):
        if any(i[0] in used for i in insns):
            continue
        selected.append(insns)
        used.update(i[0] for i in insns)
        if len(selected) == limit:
            break
    return selected, sum(counts.get(pc,0) for pc in used), names, decoder


def emit(selected, batch_timers=False, outline=False):
    first = min(t[0][0] for t in selected)
    last = max(t[0][0] for t in selected)
    text = '''/* Experimental native-state AOT traces; generated, no guest image. */
#ifndef SH3_NATIVE_TRACES_GENERATED_H
#define SH3_NATIVE_TRACES_GENERATED_H
'''
    if batch_timers:
        text += '''#include "sh3_static_deadline.h"
static int sh3_native_deferred_cycles;
static bool sh3_native_defer_timers;
static void sh3_native_trace_flush()
{
    const int elapsed = sh3_native_deferred_cycles;
    sh3_native_deferred_cycles = 0;
    sh3_native_defer_timers = false;
    if (elapsed) sh4_run_timers(elapsed);
}
static bool sh3_native_trace_quiet(int cycles)
{
    if (m_test_irq || m_cpu_off) return false;
    for (int i=0; i<3; ++i)
        if (!sh3_static_timer_quiet(cycles, m_timer[i].running,
            m_timer[i].time_current, m_timer[i].time_trig,
            m_timer[i].prescale_counter, m_timer[i].timer_prescaler,
            m_ratio)) return false;
    for (int i=0; i<4; ++i)
        if (sh3_static_direct_timer_allowance(cycles, m_dma_timer[i].running,
            m_dma_timer[i].time_current, m_dma_timer[i].time_trig) != cycles)
            return false;
    return sh3_static_direct_timer_allowance(cycles, cave_blitter_delay.running,
        cave_blitter_delay.time_current, cave_blitter_delay.time_trig) == cycles;
}
'''
        # Only cloned trace helpers use these wrappers. The ordinary runner
        # and its memory helpers pay no new branch when traces are disabled.
        for op,ctype in (('RB','UINT8'),('RW','UINT16'),('RL','UINT32')):
            text += '''static inline %s sh3_native_trace_%s(UINT32 address)
{
    UINT32 physical = address < 0xe0000000u ? address & AM : address;
    if (sh3_native_defer_timers &&
        (uintptr_t)MemMapR[physical >> SH3_SHIFT] < SH3_MAXHANDLER)
        sh3_native_trace_flush();
    return %s(address);
}
''' % (ctype,op,op)
        for op,ctype in (('WB','UINT8'),('WW','UINT16'),('WL','UINT32')):
            text += '''static inline void sh3_native_trace_%s(UINT32 address, %s value)
{
    UINT32 physical = address < 0xe0000000u ? address & AM : address;
    if (sh3_native_defer_timers &&
        (uintptr_t)MemMapW[physical >> SH3_SHIFT] < SH3_MAXHANDLER)
        sh3_native_trace_flush();
    %s(address, value);
}
''' % (op,ctype,op)
        for helper in sorted(set(h for t in selected for _,_,h in t)):
            body = function(source,'static inline void '+helper+'(')
            assert not re.search(r'EAT|m_sh4_icount|sh3_total_cycles',body), helper
            assert not re.search(r'\b(m_timer|m_dma_timer|cave_blitter_delay)\b',body), helper
            body = body.replace('void '+helper+'(', 'void sh3_native_trace_'+helper+'(',1)
            body = re.sub(r'\b(RB|RW|RL|WB|WW|WL)\(',r'sh3_native_trace_\1(',body)
            text += body
    text += '''
static inline void sh3_native_trace_finish(INT32 before, UINT32 pc)
{
'''
    if batch_timers:
        text += '''    if (sh3_native_defer_timers) {
        EAT(1);
        ++sh3_native_deferred_cycles;
        return;
    }
'''
    text += '''
    if (m_test_irq && !m_delay) sh4_check_pending_irq();
    EAT(1);
    sh4_run_timers(sh3_total_cycles - before);
#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE
    if (!(++sh3_static_profile_sample_tick & 255))
        sh3_static_profile_record(pc, 2);
#endif
}
'''
    text += '''static inline bool sh3_native_trace_region(UINT32 pc)
{
    return ((pc & AM) - 0x%08xu) <= 0x%xu;
}
''' % (first,last-first)
    if not outline:
        text += '''static bool sh3_run_native_trace(bool stop_on_static)
{
    const UINT32 entry = m_pc;
    switch (entry & AM) {
'''
    for insns in sorted(selected):
        if outline:
            text += ('static __attribute__((noinline)) bool sh3_native_trace_%08x(bool stop_on_static)\n'
                     '{\n    const UINT32 entry = m_pc;\n') % insns[0][0]
        else:
            text += '    case 0x%08xu:\n' % insns[0][0]
        if batch_timers:
            text += '        sh3_native_deferred_cycles = 0;\n'
            text += '        sh3_native_defer_timers = sh3_native_trace_quiet(%d);\n' % len(insns)
        for i,(pc,op,helper) in enumerate(insns):
            if i:
                text += ('        if (m_sh4_icount <= 0 || m_delay || m_pc != entry+%du ||\n'
                         '            (stop_on_static && m_cpu_off)) return true;\n') % (i*2)
            text += '''        {
            const INT32 before = sh3_total_cycles;
            const UINT32 fetch_pc = m_pc & AM;
            const UINT16 opcode = sh3_cpu_readop16(fetch_pc);
#ifdef __PS3__
            sh3_trace_pc(fetch_pc, opcode);
#endif
            m_pc += 2;
            m_ppc = m_pc;
'''
            text += '            if (opcode == 0x%04xu) %s(0x%04xu);\n' % (
                op,('sh3_native_trace_'+helper) if batch_timers else helper,op)
            text += '''            else {
'''
            if batch_timers:
                text += '                sh3_native_trace_flush();\n'
            text += '''
                execute_one(opcode);
                sh3_native_trace_finish(before, fetch_pc);
                return true;
            }
            sh3_native_trace_finish(before, fetch_pc);
        }
'''
        text += '        return true;\n'
        if outline:
            text += '}\n'
    if outline:
        text += '''static inline bool sh3_run_native_trace(bool stop_on_static)
{
    switch (m_pc & AM) {
'''
        for insns in sorted(selected):
            text += '    case 0x%08xu: return sh3_native_trace_%08x(stop_on_static);\n' % (
                insns[0][0],insns[0][0])
    text += '    }\n    return false;\n}\n#endif\n'
    if batch_timers:
        text = text.replace('return true;', '{ sh3_native_trace_flush(); return true; }')
        # Above replacement also applies to a possible quiet helper return;
        # quiet() returns expressions/false only, never a literal true.
        text = text.replace('#define SH3_NATIVE_TRACES_GENERATED_H',
            '#define SH3_NATIVE_TRACES_GENERATED_H\n'
            '#if defined(SH3_STATIC_PROFILE) && SH3_STATIC_PROFILE\n'
            '#error Batched trace profiling requires a separate instruction counter\n#endif')
    return text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('profile',type=pathlib.Path)
    ap.add_argument('dispatcher',type=pathlib.Path)
    ap.add_argument('out',type=pathlib.Path)
    ap.add_argument('--limit',type=int,default=12)
    ap.add_argument('--batch-timers',action='store_true')
    ap.add_argument('--outline-traces',action='store_true')
    args = ap.parse_args()
    selected,count,_,_ = select(args.profile.read_text(),args.dispatcher.read_text(),args.limit)
    args.out.mkdir(parents=True,exist_ok=True)
    (args.out/'sh3_native_traces_generated.h').write_text(
        emit(selected,args.batch_timers,args.outline_traces))
    print('Traces=%d instructions=%d represented_native_samples=%d' %
          (len(selected),sum(map(len,selected)),count))


if __name__ == '__main__':
    main()
