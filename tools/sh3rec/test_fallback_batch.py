#!/usr/bin/env python3
"""Differential test of production native/static scheduling and VM handoff.

Instruction/device callbacks are synthetic, not a replacement SH3 decoder.
They exercise delayed branches, per-instruction timers/IRQ, budget-sensitive
device burns, CPU-off, static entries and register state across slice boundaries.
"""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
native = (ROOT/'src/cpu/sh4/sh4.cpp').read_text()
common = (ROOT/'src/cpu/sh4/sh4comn.inc').read_text()


def function(source, signature):
    start = source.index(signature)
    brace = source.index('{', start)
    while ';' in source[start:brace]:
        start = source.index(signature, start + len(signature))
        brace = source.index('{', start)
    depth, end = 1, brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end] + '\n'


prefix = r'''
#include "sh3_context.h"
#include <stdio.h>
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
#define EAT(c) { m_sh4_icount -= (c); sh3_total_cycles += (c); }
static Sh3VM g_vm;
static UINT32 m_pc,m_pr,m_sr,m_gbr,m_vbr,m_mach,m_macl,m_spc,m_ssr,m_sgr;
static UINT32 m_r[16],m_rbnk[2][8],m_delay,m_ea,m_ppc,m_m[2],m_sh3internal_upper[2];
static INT32 m_sh4_icount,sh3_total_cycles,sh3_end_run,m_cpu_off;
static int m_cpu_type=3,m_test_irq,pending,scenario;
static unsigned normal_calls,imports,exports,lookups;
static unsigned ram[64],ticks,irq_events;
static unsigned long long events;
#ifndef SH3_TEST_FIXED_BURN
#define SH3_TEST_FIXED_BURN 0
#endif
static int fixed_burn=SH3_TEST_FIXED_BURN;
static bool sh3_static_resume_at(UINT32 pc);
static void mix(unsigned x) { events=(events^x)*1099511628211ULL; }
static void sh4_exception_recompute() { m_test_irq=pending && !(m_sr&BL); }
static void sh4_check_pending_irq() {
    if(m_test_irq) { ++irq_events; ++m_r[7]; pending=0; m_test_irq=0; }
}
static void sh4_run_timers(int cycles) {
    unsigned prev=ticks; ticks+=cycles;
    if(prev/17!=ticks/17) { pending=1; sh4_exception_recompute(); }
    mix(m_pc); mix(m_delay); mix(m_sr); mix(sh3_total_cycles); mix(ticks);
    for(int i=0;i<16;i++) mix(m_r[i]);
}
static UINT16 sh3_cpu_readop16(UINT32 pc) { return (pc>>1)&255; }
static void execute_one(UINT16 op) {
    unsigned n=(op>>3)&15, slot=op&7;
    switch(slot) {
    case 0: m_r[n]+=op+1; break;
    case 1: m_r[n]^=ram[(op+scenario)&63]; break;
    case 2: // Branch targets vary; slot 3 never branches.
        m_delay=m_pc; m_pc=m_vbr+((m_r[n]+scenario)&127)*4; EAT(1); break;
    case 3: ++m_r[n]; break;
    case 4: ram[(op+scenario)&63]+=m_r[n]; EAT(2); break;
    case 5: m_sr^=1; break;
    case 6: if((scenario&31)==0) m_cpu_off=1; break;
    case 7: { // A device that burns the *remaining* native-call budget.
        int burn = fixed_burn ? 2 : (m_sh4_icount>0 ? m_sh4_icount : 1);
        EAT(burn); break;
    }
    }
}
static void sh3_record_miss(uint32_t) {}
static void fake_block(sh3_context_t *ctx) {
    ctx->r[1]+=3; ctx->r[8]^=ctx->r[1]; ctx->t=ctx->r[1]&1;
    ctx->pc=(ctx->pc+4)&AM; ctx->cycles-=2;
}
static sh3_block_fn sh3_find_block(uint32_t pc) {
    ++lookups;
    return ((pc&0x1fff0000u)==0x0c000000u) && ((pc&31)==0) ? fake_block : NULL;
}
'''.replace('static sh3_block_fn sh3_find_block', 'sh3_block_fn sh3_find_block')
body = prefix
body += function(common, 'static void sh4_change_register_bank(int to)')
body += function(native, 'static inline void TRAPA(const UINT16 opcode)')
for signature, counter in (
    ('static int Sh3Run_normal(', 'normal_calls'),
    ('static void sh3_static_import_state()', 'imports'),
    ('static void sh3_static_export_state()', 'exports'),
):
    text = function(native, signature)
    pos = text.index('{') + 1
    body += text[:pos] + '++'+counter+';' + text[pos:]
body += '#if SH3_STATIC_FALLBACK_BATCH\n'
body += function(native, 'static bool sh3_static_resume_at(UINT32 pc)')
body += '\n#endif\n'
body += function(native, 'static int Sh3Run_static(int cycles)')
body += r'''
static unsigned long long idle_budget_control(bool use_static) {
    scenario=2; fixed_burn=0;
    memset(&g_vm,0,sizeof(g_vm)); memset(m_r,0,sizeof(m_r));
    memset(m_rbnk,0,sizeof(m_rbnk));
    m_pc=0xc10000e; m_vbr=0xc100000; m_sr=MD; m_delay=0; m_ea=0; m_ppc=0;
    m_pr=0; m_gbr=0; m_mach=0; m_macl=0; m_ssr=0; m_spc=0; m_sgr=0;
    m_cpu_off=0; pending=0; m_test_irq=0; sh3_total_cycles=0; ticks=0; irq_events=0;
    int done=use_static?Sh3Run_static(100):Sh3Run_normal(100);
    events=1469598103934665603ULL;
    mix(done); mix(m_pc); mix(m_sr); mix(m_delay); mix(sh3_total_cycles);
    mix(ticks); mix(m_test_irq); mix(irq_events); mix(m_ppc); mix(m_ea);
    for(int i=0;i<16;i++) mix(m_r[i]);
    return events;
}
int main() {
    for(scenario=0;scenario<256;scenario++) {
        memset(&g_vm,0,sizeof(g_vm)); memset(m_rbnk,0,sizeof(m_rbnk));
        memset(m_sh3internal_upper,0,sizeof(m_sh3internal_upper));
        for(unsigned i=0;i<16;i++) m_r[i]=scenario*17+i;
        for(unsigned i=0;i<64;i++) ram[i]=scenario*23+i;
        m_vbr=0xc000000+((scenario&1)?0:0x100000);
        m_pc=m_vbr+(scenario&31)*2; m_sr=MD;
        m_pr=0x0c000100; m_gbr=0xc001000;
        m_mach=3; m_macl=5; m_ssr=7; m_spc=0xc000020;
        m_delay=0; m_ppc=0; m_ea=0; m_sgr=0;
        m_sh4_icount=0; sh3_total_cycles=0; sh3_end_run=0;
        m_cpu_off=0; m_test_irq=0; pending=0; ticks=0; irq_events=0;
        events=1469598103934665603ULL;
        for(int slice=0;slice<32;slice++) {
            if(slice%7==0) m_cpu_off=0;
            if(slice==3 && !m_cpu_off) { m_delay=m_pc; m_pc=m_vbr+0x100; }
            int budget=1+((scenario*31+slice*13)%97);
            int done=Sh3Run_static(budget);
            mix(done); mix(m_pc); mix(m_sr); mix(m_delay); mix(sh3_total_cycles);
            mix(m_pr); mix(m_gbr); mix(m_vbr); mix(m_mach); mix(m_macl);
            mix(m_ssr); mix(m_spc); mix(m_sgr); mix(m_ea); mix(m_ppc);
            mix(m_cpu_off); mix(m_test_irq); mix(irq_events);
            for(int i=0;i<16;i++) mix(m_r[i]);
            for(int i=0;i<8;i++) mix(m_rbnk[(m_sr&sRB)?0:1][i]);
            for(int i=0;i<64;i++) mix(ram[i]);
            printf("%d %d %016llx\n",scenario,slice,events);
        }
    }
#if defined(SH3_STATIC_NATIVE_SPAN) && SH3_STATIC_NATIVE_SPAN
    unsigned long long reference=idle_budget_control(false);
    if(reference!=idle_budget_control(true)) return 3;
    fputs("PASS idle remaining-budget behavior matches the original full-slice executor\n",stderr);
#endif
    printf("METRICS %u %u %u %u\n",normal_calls,imports,exports,lookups);
}
'''

with tempfile.TemporaryDirectory(prefix='sh3-fallback-batch-') as tmp:
    results = []
    for enabled,cache in ((0,0), (1,0), (1,1)):
        exe = str(pathlib.Path(tmp)/('test'+str(enabled)+str(cache)))
        subprocess.run(['c++','-O2','-std=gnu++98','-DSH3_STATIC_REC=1',
                        '-DSH3_STATIC_FALLBACK_BATCH='+str(enabled),
                        '-DSH3_STATIC_MISS_CACHE='+str(cache),
                        '-I'+str(ROOT/'tools/sh3rec'),'-x','c++','-','-o',exe],
                       input=body,text=True,check=True)
        lines = subprocess.check_output([exe],text=True,timeout=30).splitlines()
        results.append((lines[:-1], list(map(int,lines[-1].split()[1:]))))
    a, b, c = results
    assert a[0] == b[0], next(((i,x,y) for i,(x,y) in enumerate(zip(a[0],b[0])) if x!=y), 'different length')
    assert a[1][0] == b[1][0], 'native-call budget changed'
    assert b[1][1] < a[1][1] and b[1][2] < a[1][2], 'no handoff reduction'
    assert a[0] == c[0] and b[1][:3] == c[1][:3], 'cache changed scheduling'
    assert c[1][3] < b[1][3], 'cache did not reduce table lookups'
    print('PASS: 8192 slice states and per-instruction timer/IRQ event digests identical')
    print('native calls/imports/exports/lookups:', a[1], '->', b[1], '->', c[1])
    strict=[]
    for span,cache in ((0,0),(1,0),(1,1)):
        exe=str(pathlib.Path(tmp)/('span'+str(span)+str(cache)))
        subprocess.run(['c++','-O2','-std=gnu++98','-DSH3_STATIC_REC=1',
                        '-DSH3_STATIC_FALLBACK_BATCH=1','-DSH3_TEST_FIXED_BURN=1',
                        '-DSH3_STATIC_NATIVE_SPAN='+str(span),
                        '-DSH3_STATIC_MISS_CACHE='+str(cache),
                        '-I'+str(ROOT/'tools/sh3rec'),'-x','c++','-','-o',exe],
                       input=body,text=True,check=True)
        strict.append(subprocess.check_output([exe],text=True,timeout=30).splitlines()[:-1])
    assert strict[0]==strict[1]==strict[2], 'full native span/cache changed fixed-budget-independent instruction/timer state'
    print('PASS: native spans retain 8192 non-idle slice/event digests')
