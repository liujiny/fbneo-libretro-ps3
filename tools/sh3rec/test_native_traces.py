#!/usr/bin/env python3
"""Differential scheduling test: actual native loop/helpers and generated traces.

RAM and IRQ callbacks are deterministic observers. They deliberately burn
cycles, change PC/registers, stop the CPU and patch upcoming instructions.
Compare every instruction's fetch, memory and timer events, not just final PC.
"""
import pathlib
import subprocess
import tempfile
import sys
from build_native_traces import ROOT, select, emit
from test_static_timer_handoff import source, function

profile=(ROOT/'reports/bench/ddpdfk_20261114_210044_profile.txt').read_text()
table=(ROOT/'build-cellsdk-sh3rec-precisecopy-20261114/sh3_dispatch_table.c').read_text()
traces,_,_,_=select(profile,table)
ops={op:helper for trace in traces for _,op,helper in trace}
helpers=set(ops.values()) | {'BRA','NOP'}
code=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t UINT8; typedef uint16_t UINT16; typedef uint32_t UINT32;
typedef int8_t INT8; typedef int16_t INT16; typedef int32_t INT32;
#define AM 0x1fffffffu
#define T 1u
#define Rn ((opcode>>8)&15)
#define Rm ((opcode>>4)&15)
#define BUSY_LOOP_HACKS 0
#define EAT(c) {m_sh4_icount-=(c);sh3_total_cycles+=(c);}
static UINT32 m_r[16],m_pc,m_ppc,m_delay,m_ea,m_sr;
static INT32 m_sh4_icount,sh3_total_cycles,sh3_end_run,m_cpu_off,m_test_irq;
static unsigned mode,period,ticks,reads,writes,irqs,fetches;
static unsigned entry_pc,patch_pc,patch_op,trace_length;
static unsigned char ram[4096];
static uint64_t events;
static void mix(unsigned x){events=(events^x)*1099511628211ULL;}
static void sh4_check_pending_irq(){
 ++irqs;mix(m_pc);mix(ticks);mix(m_sr);m_test_irq=0;m_r[2]^=m_pc;
 if(mode==1)m_pc=entry_pc;
 if(mode==2)m_pc+=2;
}
static void sh4_run_timers(INT32 cycles){
 unsigned before=ticks;ticks+=cycles;
 mix(cycles);mix(m_pc);mix(m_delay);mix(m_ppc);mix(m_sr);mix(m_ea);
 mix(m_sh4_icount);mix(sh3_total_cycles);
 for(unsigned i=0;i<16;i++)mix(m_r[i]);
 if(before/period!=ticks/period){
  m_test_irq=1;
  if(mode==3)m_cpu_off=1;
  if(mode==4)m_pc=entry_pc+2;
 }
}
static unsigned memory_read(unsigned a,unsigned size){
 ++reads;unsigned v=0;
 for(unsigned i=0;i<size;i++)v=(v<<8)|ram[(a+i)&4095];
 mix(a);mix(size);mix(v);mix(m_pc);mix(ticks);
 if(mode==6){EAT(2);}
 if(mode==7){EAT(m_sh4_icount>0?m_sh4_icount:1);}
 return v;
}
static void memory_write(unsigned a,unsigned v,unsigned size){
 ++writes;mix(a);mix(size|256);mix(v);mix(m_pc);mix(ticks);
 for(unsigned i=0;i<size;i++)ram[(a+i)&4095]=(v>>(8*(size-1-i)))&255;
 if(mode==5){patch_pc=(entry_pc&AM)+2*(writes%trace_length);patch_op=0xaffc;}
}
#define RB(a) memory_read(a,1)
#define RW(a) memory_read(a,2)
#define RL(a) memory_read(a,4)
#define WB(a,v) memory_write(a,v,1)
#define WW(a,v) memory_write(a,v,2)
#define WL(a,v) memory_write(a,v,4)
static UINT16 sh3_cpu_readop16(UINT32 pc){
 ++fetches;mix(pc);
 if(pc==patch_pc){mix(patch_op);return patch_op;}
 UINT16 op=9;
 switch(pc){
'''
for pc,op,_ in sorted(i for trace in traces for i in trace):
    code+='case 0x%08xu:op=0x%04xu;break;\n'%(pc,op)
code+='}\nmix(op);return op;\n}\n'
code+='\n'.join(function(source,'static inline void '+n+'(') for n in sorted(helpers))
code+='static void execute_one(UINT16 opcode){if((opcode&0xf000)==0xa000){BRA(opcode);return;}switch(opcode){\n'
for op,helper in sorted(ops.items()):
    code+='case 0x%04x:%s(opcode);break;\n'%(op,helper)
code+='default:NOP(opcode);break;}}\n'
code+='''static bool sh3_static_resume_at(UINT32 pc){switch(pc & AM){
'''
import re
for pc in sorted(set(re.findall(r'case 0x([0-9a-f]+)u?:',table))):
    code+='case 0x%su:return true;\n'%pc
code+='}return false;}\n'+emit(traces)
code+=function(source,'static int Sh3Run_normal(')
code+='static const unsigned entries[]={'+','.join(hex(t[0][0]) for t in traces)+'};\n'
code+='static const unsigned lengths[]={'+','.join(str(len(t)) for t in traces)+'};\n'
code+=r'''
static uint64_t run(unsigned trace,unsigned alias,int budget,unsigned mutation,bool stop){
 entry_pc=entries[trace]|alias;trace_length=lengths[trace];
 for(unsigned i=0;i<4096;i++)ram[i]=(i*17+trace*13)&255;
 for(unsigned i=0;i<16;i++)m_r[i]=0xc010000u+i*32+trace*8;
 m_pc=entry_pc;m_ppc=m_ea=0;m_delay=0;m_sr=trace&1;
 m_cpu_off=m_test_irq=sh3_total_cycles=m_sh4_icount=sh3_end_run=0;
 ticks=reads=writes=irqs=fetches=0;
 patch_pc=mutation<trace_length?entries[trace]+mutation*2:0;
 patch_op=mutation&1?0xaffc:9;
 events=1469598103934665603ULL;
 for(unsigned slice=0;slice<4;slice++){
  int done=Sh3Run_normal(budget,stop);
  mix(done);mix(m_pc);mix(m_delay);mix(m_cpu_off);mix(m_test_irq);
  mix(reads);mix(writes);mix(irqs);mix(fetches);
 }
 for(unsigned i=0;i<4096;i++)mix(ram[i]);
 return events;
}
int main(){
 unsigned cases=0;
 for(unsigned t=0;t<sizeof(entries)/sizeof(entries[0]);t++)
 for(mode=0;mode<8;mode++)for(period=1;period<=13;period+=3)
 for(int budget=0;budget<=19;budget++)
 for(unsigned alias=0;alias<3;alias++)
 for(unsigned mutation=0;mutation<=lengths[t];mutation++)
 for(unsigned stop=0;stop<2;stop++){
  uint64_t hash=run(t,alias==1?0x80000000u:alias==2?0xa0000000u:0,budget,mutation,stop);
  printf("%u %016llx\n",cases++,(unsigned long long)hash);
 }
}
'''
batch_timers = '--batch-timers' in sys.argv
outline = '--outline-traces' in sys.argv
if batch_timers:
    code = code.replace(emit(traces), emit(traces, True, outline))
    timers = source[source.index('struct sh4_dtimer\n'):source.index('static sh4_dtimer m_timer[3];')]
    real_timers = '''
#define SCAN_VAR(x) ((void)0)
#define ratio_multi 100000
static int m_ratio=2;
''' + timers + '''
static sh4_dtimer m_timer[3],m_dma_timer[4],cave_blitter_delay;
static unsigned quiet_hits;
static void expire(int which){
 mix(which);mix(ticks);
 for(int i=0;i<3;i++){mix(m_timer[i].time_current);mix(m_timer[i].prescale_counter);}
 for(int i=0;i<4;i++)mix(m_dma_timer[i].time_current);
 mix(cave_blitter_delay.time_current);
 m_test_irq=1;
 if(mode==3)m_cpu_off=1;
 if(mode==4)m_pc=entry_pc+2;
 if(which<3)m_timer[which].start(period+which,which,1,1);
}
''' + function(source, 'static void sh4_run_timers(INT32 cycles)')
    real_timers = real_timers.replace('static void sh4_run_timers(INT32 cycles) {',
                                     'static void sh4_run_timers(INT32 cycles) { ticks+=cycles;')
    code = code.replace(function(code,'static void sh4_run_timers(INT32 cycles)').strip(),real_timers)
    # Direct RAM is not allowed to observe peripheral time. Device handlers
    # are, and modes 6/7 classify all memory accesses as device accesses.
    code = code.replace('mix(m_pc);mix(ticks);\n if(mode==6)',
                        'mix(m_pc);if(mode>=6)mix(ticks);\n if(mode==6)')
    code = code.replace('mix(v);mix(m_pc);mix(ticks);\n for(unsigned i=0;i<size',
                        'mix(v);mix(m_pc);if(mode>=6)mix(ticks);\n for(unsigned i=0;i<size')
    mapping = '''
#define SH3_SHIFT 16
#define SH3_MAXHANDLER 8
struct MemoryMapObserver {
 UINT8 *operator[](unsigned) const {return mode>=6 ? (UINT8*)0 : (UINT8*)4096;}
};
static MemoryMapObserver MemMapR,MemMapW;
'''
    code = code.replace('#define RB(a)',mapping+'\n#define RB(a)',1)
    init = '''
 for(int i=0;i<3;i++){
  m_timer[i].init(i,expire);m_timer[i].set_prescaler(4+4*i);
  m_timer[i].start(period+5*i,i,i<2,1);
 }
 for(int i=0;i<4;i++){
  m_dma_timer[i].init(3+i,expire);
  m_dma_timer[i].start(period+3+i,3+i,(mode&1) && i==0,0);
 }
 cave_blitter_delay.init(7,expire);
 cave_blitter_delay.start(period+6,7,mode&2,0);
'''
    code = code.replace('ticks=reads=writes=irqs=fetches=0;',
                        'ticks=reads=writes=irqs=fetches=0;'+init)
    code = code.replace('mix(reads);mix(writes);mix(irqs);mix(fetches);', '''
  mix(reads);mix(writes);mix(irqs);mix(fetches);mix(ticks);mix(sh3_total_cycles);
  mix(m_ppc);mix(m_ea);mix(m_sr);
  for(unsigned i=0;i<16;i++)mix(m_r[i]);
  for(unsigned i=0;i<3;i++){
   mix(m_timer[i].time_current);mix(m_timer[i].time_trig);
   mix(m_timer[i].prescale_counter);mix(m_timer[i].running);
  }
  for(unsigned i=0;i<4;i++){
   mix(m_dma_timer[i].time_current);mix(m_dma_timer[i].time_trig);mix(m_dma_timer[i].running);
  }
  mix(cave_blitter_delay.time_current);mix(cave_blitter_delay.running);
''')
    code = re.sub(r'(sh3_native_defer_timers = sh3_native_trace_quiet\(\d+\);)',
                  r'\1 if(sh3_native_defer_timers) ++quiet_hits;',code)
    code = code.replace('  printf("%u %016llx\\n",cases++,(unsigned long long)hash);\n }\n}',
                        '  printf("%u %016llx\\n",cases++,(unsigned long long)hash);\n }\n'
                        '#if SH3_STATIC_NATIVE_TRACES\n'
                        ' if(!quiet_hits)return 9;\n'
                        ' fprintf(stderr,"quiet trace entries=%u\\n",quiet_hits);\n'
                        '#endif\n}')
elif outline:
    code = code.replace(emit(traces), emit(traces, False, True))
with tempfile.TemporaryDirectory(prefix='sh3-native-traces-test-') as temp:
    outputs=[]
    for enabled in (0,1):
        exe=str(pathlib.Path(temp)/('test'+str(enabled)))
        subprocess.run(['c++','-O2','-std=gnu++98','-DSH3_STATIC_NATIVE_SPAN=1',
                        '-I'+str(ROOT/'src/cpu/sh4'),
                        '-DSH3_STATIC_NATIVE_TRACES='+str(enabled),'-x','c++','-','-o',exe],
                       input=code,text=True,check=True)
        outputs.append(subprocess.check_output([exe],timeout=120))
    if outputs[0]!=outputs[1]:
        for a,b in zip(outputs[0].splitlines(),outputs[1].splitlines()):
            if a!=b:
                raise AssertionError('first state/event divergence: %r vs %r'%(a,b))
        raise AssertionError('Different output lengths')
    print('PASS %d production native-loop/helper state and event comparisons'%len(outputs[0].splitlines()))
