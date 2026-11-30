#!/usr/bin/env python3
"""Real generated copy block + production scheduler/native instruction helpers.

Both paths settle a pending delay slot at the comparison boundary, as the
static scheduler promises. Production timers and their deadline gate are used.
"""
import io
import pathlib
import subprocess
import tempfile
from sh3_lifter import Sh3Lifter
from test_static_timer_handoff import ROOT, source, function, code as fixture


with tempfile.TemporaryDirectory(prefix='sh3-precise-copy-') as temp:
    lifter = Sh3Lifter(str(ROOT/'roms/ddpdfk/ddpdfk_program.bin'),
                      str(ROOT/'roms/ddpdfk/ddpdfk_ram_init.bin'), temp,
                      precise_loop_budget=True)
    lifter.add_entry_point(0x0c1d7958)
    lifter.trace_all_blocks()
    generated = io.StringIO()
    lifter.emit_c_block(generated, lifter.blocks[0x0c1d7958])
    code = fixture.split('static uint64_t run(')[0]
    # Use the real prescaled/direct timer implementations and deadline gate.
    timer_struct = source[source.index('struct sh4_dtimer\n'):source.index('static sh4_dtimer m_timer[3];')]
    timers = '''
#define SCAN_VAR(x) ((void)0)
#define ratio_multi 100000
static int m_ratio=2;
''' + timer_struct + '''
static sh4_dtimer m_timer[3],m_dma_timer[4],cave_blitter_delay;
static unsigned timer_mode;
static void expire(int) {
 ++m_r[3]; pending=1; sh4_exception_recompute();
 m_timer[0].start(period,0,1,1);
}
''' + function(source, 'static void sh4_run_timers(INT32 cycles)')
    # ticks is an independent elapsed-time observer, not the peripheral state.
    timers = timers.replace('static void sh4_run_timers(INT32 cycles) {',
                            'static void sh4_run_timers(INT32 cycles) { ticks+=cycles;')
    code = code.replace(function(code, 'static void sh4_run_timers(int cycles)').strip(), timers)
    prelude = r'''
typedef uint8_t UINT8; typedef int8_t INT8; typedef int16_t INT16;
#define T 1u
#define Rn ((opcode>>8)&15)
#define Rm ((opcode>>4)&15)
#define BUSY_LOOP_HACKS 0
static unsigned char mem[2048];
static uint64_t accesses;
static unsigned rb(unsigned a) {
 unsigned v=mem[a&2047]; accesses=(accesses^a^v)*1099511628211ULL; return v;
}
static void wb(unsigned a,unsigned v) {
 accesses=(accesses^a^v^0x80000000u)*1099511628211ULL; mem[a&2047]=v;
}
#define RB(a) rb(a)
#define WB(a,v) wb(a,v)
#undef READ_B
#undef WRITE_B
#define READ_B(a) rb(a)
#define WRITE_B(a,v) wb(a,v)
'''
    prelude += '\n'.join(function(source, 'static inline void '+n+'(')
                         for n in ['MOVBP', 'MOVBS', 'DT', 'BFS'])
    code = code.replace('static void execute_one(UINT16 op)',
                        prelude+'\nstatic void execute_one(UINT16 op)', 1)
    old = function(code, 'static void execute_one(UINT16 op)').strip()
    code = code.replace(old, r'''
static void execute_one(UINT16 op) {
 switch(op) {
 case 0: MOVBP(0x6054);break;
 case 1: MOVBS(0x2400);break;
 case 2: DT(0x4610);break;
 case 3: BFS(0x8ffb);break;
 case 4: ++m_r[4];break;
 default: break; // NOP landing region after the loop
 }
}
''')
    code = code.replace(function(code, 'static UINT16 sh3_cpu_readop16(').strip(), '''
static UINT16 sh3_cpu_readop16(UINT32 pc) {
 static const UINT16 ops[5]={0x6054,0x2400,0x4610,0x8ffb,0x7401};
 return pc>=0xc1d7958 && pc<0xc1d7962 ? ops[(pc-0xc1d7958)/2] : 0x0009;
}''')
    for a, b in [('case 0:', 'case 0x6054:'), ('case 1:', 'case 0x2400:'),
                 ('case 2:', 'case 0x4610:'), ('case 3:', 'case 0x8ffb:'),
                 ('case 4:', 'case 0x7401:')]:
        code = code.replace(a, b)
    old = function(code, 'static void one_instruction(').strip()
    code = code.replace(old, generated.getvalue())
    old = function(code, 'sh3_block_fn sh3_find_block(').strip()
    code = code.replace(old, '''sh3_block_fn sh3_find_block(uint32_t pc) {
 return pc==0xc1d7958 ? block_0c1d7958 : NULL;
}''')
    code = code.replace('static int Sh3Run_static(int cycles)',
                        '#include "sh3_static_deadline.h"\n' +
                        function(source, 'static int sh3_static_copy_allowance(int limit)') +
                        '\nstatic int Sh3Run_static(int cycles)', 1)
    code += r'''
static uint64_t run(bool aot,unsigned count,int delta,int budget) {
 memset(&g_vm,0,sizeof(g_vm)); memset(m_r,0,sizeof(m_r));
 memset(m_rbnk,0,sizeof(m_rbnk));
 m_pc=0xc1d7958; m_sr=MD; m_delay=0; m_cpu_off=0;
 m_pr=m_gbr=m_vbr=m_mach=m_macl=m_spc=m_ssr=m_sgr=m_ea=m_ppc=0;
 m_r[4]=0xc000200+delta; m_r[5]=0xc000200; m_r[6]=count;
 sh3_total_cycles=m_sh4_icount=sh3_end_run=0;
 ticks=reads=irq_count=0; pending=m_test_irq=0;
 period=timer_mode ? timer_mode : 1000000;
 for(int i=0;i<3;i++) { m_timer[i].init(i,NULL); m_timer[i].set_prescaler(3); }
 for(int i=0;i<4;i++) m_dma_timer[i].init(i,NULL);
 cave_blitter_delay.init(0,NULL);
 m_timer[0].timer_exec=expire; m_timer[0].start(period,0,1,1);
 observations=1469598103934665603ULL; accesses=0;
 for(unsigned i=0;i<2048;i++) mem[i]=(i*29+count)&255;
 for(int slice=0;slice<4;slice++) {
  int done=aot?Sh3Run_static(budget):Sh3Run_normal(budget);
  // Compare the established settled-delay contract, including cycle overrun.
  while(m_delay) done+=Sh3Run_normal(1);
  observe(done); observe(m_pc); observe(m_delay); observe(m_sr);
  observe(ticks); observe(sh3_total_cycles);
  observe(m_timer[0].time_current); observe(m_timer[0].prescale_counter);
  observe(irq_count); observe(pending); observe(m_test_irq);
  for(unsigned i=0;i<16;i++)observe(m_r[i]);
  observe(accesses); observe(accesses>>32);
  for(unsigned i=0;i<2048;i++)observe(mem[i]);
 }
 return observations;
}
int main() {
 unsigned cases=0;
 for(timer_mode=0;timer_mode<=12;timer_mode++)
 for(unsigned count=0;count<17;count++)for(int delta=-2;delta<=2;delta++)
 for(int budget=1;budget<=48;budget++) {
  uint64_t ref=run(false,count,delta,budget),actual=run(true,count,delta,budget);
  if(ref!=actual) {
   fprintf(stderr,"FAIL timer=%u count=%u delta=%d budget=%d\n",timer_mode,count,delta,budget);
   return 1;
  }
  ++cases;
 }
 printf("PASS %u four-slice cases: generated block, production scheduler/timers, native helpers, RAM, IRQ and cycle overrun\n",cases);
 pending=m_test_irq=0; m_cpu_off=0;
 for(int i=0;i<3;i++) { m_timer[i].stop(); m_timer[i].prescale_counter=0; }
 g_vm.r[5]=0xc000200; g_vm.r[4]=0xc000300;
 if(sh3_static_copy_allowance(80)!=80) return 2;
 g_vm.r[5]=0x04000000;
 if(sh3_static_copy_allowance(80)!=0) return 3;
 g_vm.r[5]=0xcffffff;
 if(sh3_static_copy_allowance(80)>=6) return 4;
 g_vm.r[5]=0xc000200; g_vm.r[4]=0xc1d7958;
 if(sh3_static_copy_allowance(80)!=0) return 5;
 g_vm.r[4]=0xc1d7957;
 if(sh3_static_copy_allowance(80)>=6) return 6;
 g_vm.r[4]=0xc000300; m_test_irq=1;
 if(sh3_static_copy_allowance(80)!=0) return 7;
 puts("PASS RAM boundary, MMIO, self-modification and pending-IRQ rejection guards");
}
'''
    exe = str(pathlib.Path(temp)/'test')
    subprocess.run(['c++', '-O2', '-std=gnu++98', '-DSH3_STATIC_REC=1',
                    '-DSH3_STATIC_FALLBACK_BATCH=1', '-DSH3_STATIC_NATIVE_SPAN=1',
                    '-DSH3_STATIC_MISS_CACHE=1', '-DSH3_STATIC_TIMER_SYNC=1',
                    '-DSH3_STATIC_BUDGET_YIELD=1', '-I'+str(ROOT/'tools/sh3rec'),
                    '-DSH3_STATIC_PRECISE_COPY=1', '-I'+str(ROOT/'src/cpu/sh4'),
                    '-x', 'c++', '-', '-o', exe], input=code, text=True, check=True)
    subprocess.run([exe], check=True, timeout=30)
