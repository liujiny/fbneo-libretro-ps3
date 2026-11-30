#!/usr/bin/env python3
"""Exercise production scheduling with single-instruction static blocks.

Synthetic MMIO/IRQ observers expose stale timer state across AOT/native
handoffs. This is not proof of intra-block timing for longer generated blocks.
"""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
source = (ROOT / 'src/cpu/sh4/sh4.cpp').read_text()
common = (ROOT / 'src/cpu/sh4/sh4comn.inc').read_text()


def function(text, signature):
    start = text.index(signature)
    brace = text.index('{', start)
    while ';' in text[start:brace]:
        start = text.index(signature, start + len(signature))
        brace = text.index('{', start)
    depth, end = 1, brace + 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[start:end] + '\n'


code = r'''
#include "sh3_context.h"
#include <stdio.h>
typedef uint16_t UINT16; typedef uint32_t UINT32; typedef int32_t INT32;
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
static int m_cpu_type=3,m_test_irq,pending;
static unsigned ticks,period,static_length,reads,irq_count;
static uint64_t observations;
static bool sh3_static_resume_at(UINT32 pc);
static void observe(unsigned x) { observations=(observations^x)*1099511628211ULL; }
static void sh4_exception_recompute() { m_test_irq=pending && !(m_sr&BL); }
static void sh4_check_pending_irq() {
    observe(m_pc); observe(ticks); observe(sh3_total_cycles); observe(m_r[1]);
    m_r[2]^=m_pc;
    ++irq_count; pending=0; m_test_irq=0;
}
static void sh4_run_timers(int cycles) {
    unsigned before=ticks; ticks+=cycles;
    if(before/period!=ticks/period) {
        ++m_r[3]; pending=1; sh4_exception_recompute();
    }
}
static UINT16 sh3_cpu_readop16(UINT32 pc) { return (pc-0xc000000)/2; }
static void execute_one(UINT16 op) {
    if(op < static_length) ++m_r[1];
    else { observe(ticks); observe(sh3_total_cycles); ++reads; m_r[0]=ticks; }
}
static void one_instruction(sh3_context_t *ctx) {
    ++ctx->r[1]; ctx->pc+=2; --ctx->cycles;
}
sh3_block_fn sh3_find_block(uint32_t pc) {
    return pc>=0xc000000 && pc<0xc000000+2*static_length ? one_instruction : NULL;
}
static void sh3_record_miss(uint32_t) {}
'''
code += function(common, 'static void sh4_change_register_bank(int to)')
code += function(source, 'static inline void TRAPA(const UINT16 opcode)')
for signature in ('static int Sh3Run_normal(',
                  'static void sh3_static_import_state()',
                  'static void sh3_static_export_state()',
                  'static bool sh3_static_resume_at(UINT32 pc)',
                  'static int Sh3Run_static(int cycles)'):
    code += function(source, signature)
code += r'''
static uint64_t run(bool aot,int budget) {
    memset(&g_vm,0,sizeof(g_vm)); memset(m_r,0,sizeof(m_r));
    memset(m_rbnk,0,sizeof(m_rbnk));
    m_pc=0xc000000; m_sr=MD; m_delay=0; m_cpu_off=0;
    m_pr=m_gbr=m_vbr=m_mach=m_macl=m_spc=m_ssr=m_sgr=m_ea=m_ppc=0;
    sh3_total_cycles=m_sh4_icount=sh3_end_run=0;
    ticks=reads=irq_count=0; pending=m_test_irq=0;
    observations=1469598103934665603ULL;
    // Multiple calls cover an IRQ raised at the preceding slice's end.
    for(int slice=0;slice<4;slice++) {
        int done=aot?Sh3Run_static(budget):Sh3Run_normal(budget);
        observe(done); observe(m_pc); observe(ticks); observe(sh3_total_cycles);
        observe(m_r[0]); observe(m_r[1]); observe(reads); observe(irq_count);
        observe(m_r[2]); observe(m_r[3]);
        observe(m_test_irq); observe(pending);
    }
    return observations;
}
int main() {
    unsigned cases=0,mismatches=0;
    for(static_length=1;static_length<=4;static_length++)
    for(period=1;period<=16;period++)for(int budget=1;budget<=64;budget++) {
        uint64_t reference=run(false,budget), actual=run(true,budget);
        if(reference!=actual) {
            if(!mismatches) printf("first divergence: static=%u period=%u budget=%d\n",
                                   static_length,period,budget);
            ++mismatches;
        }
        ++cases;
    }
    printf("cases=%u mismatches=%u\n",cases,mismatches);
    return mismatches?1:0;
}
'''
def main():
    with tempfile.TemporaryDirectory(prefix='sh3-timer-handoff-') as temp:
        for sync in (0, 1):
            exe = str(pathlib.Path(temp) / ('sync' + str(sync)))
            subprocess.run(['c++', '-O2', '-std=gnu++98', '-DSH3_STATIC_REC=1',
                            '-DSH3_STATIC_FALLBACK_BATCH=1', '-DSH3_STATIC_NATIVE_SPAN=1',
                            '-DSH3_STATIC_MISS_CACHE=1', '-DSH3_STATIC_TIMER_SYNC='+str(sync),
                            '-I'+str(ROOT/'tools/sh3rec'), '-x', 'c++', '-', '-o', exe],
                           input=code, text=True, check=True)
            result = subprocess.run([exe], capture_output=True, text=True, timeout=30)
            print('timer_sync='+str(sync), result.stdout.strip())
            assert result.returncode == (1 if sync == 0 else 0), result.stderr
    print('PASS: stale timer regression reproduced; experimental block sync matches native observers')


if __name__ == '__main__':
    main()
