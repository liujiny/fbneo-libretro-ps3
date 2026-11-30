#!/usr/bin/env python3
"""Check event-free allowances against the production timer implementation."""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
source = (ROOT/'src/cpu/sh4/sh4.cpp').read_text()
timer = source[source.index('struct sh4_dtimer\n'):source.index('static sh4_dtimer m_timer[3];')]
code = r'''
#include "sh3_static_deadline.h"
#include <stdio.h>
typedef uint32_t UINT32; typedef int32_t INT32;
#define SCAN_VAR(x) ((void)0)
#define ratio_multi 100000
static int m_ratio;
static unsigned fired;
static void callback(int) { ++fired; }
static uint32_t rng=12345;
static uint32_t next() { rng=rng*1664525+1013904223; return rng; }
''' + timer + r'''
int main() {
 for(unsigned i=0;i<100000;i++) {
  sh4_dtimer t; t.init(0,callback);
  m_ratio=1+next()%100000;
  t.timer_prescaler=1+next()%1000000;
  t.prescale_counter=next()%t.timer_prescaler;
  t.running=(next()>>16)&1; t.retrig=0;
  t.time_trig=1+next()%128; t.time_current=next()%t.time_trig;
  int limit=1+next()%64;
  int allowed=sh3_static_timer_allowance(limit,t.running,t.time_current,
      t.time_trig,t.prescale_counter,t.timer_prescaler,m_ratio);
  if(allowed<0 || allowed>limit) return 1;
  if(sh3_static_timer_quiet(limit,t.running,t.time_current,t.time_trig,
       t.prescale_counter,t.timer_prescaler,m_ratio)!=(allowed==limit)) return 7;
  sh4_dtimer single=t, batch=t;
  fired=0; for(int j=0;j<allowed;j++)single.run_prescale(1);
  if(fired) return 2;
  batch.run_prescale(allowed);
  if(fired || single.time_current!=batch.time_current ||
     single.prescale_counter!=batch.prescale_counter || single.running!=batch.running) return 3;
  if(allowed<limit && t.running) {
   single.run_prescale(1);
   if(!fired) return 4; // allowance should end just before the first event
  }
  allowed=sh3_static_direct_timer_allowance(limit,t.running,t.time_current,t.time_trig);
  single=t; batch=t; fired=0;
  for(int j=0;j<allowed;j++)single.run(1);
  batch.run(allowed);
  if(fired || single.time_current!=batch.time_current) return 5;
 }
 for(unsigned i=0;i<120000;i++) {
  sh4_dtimer t; t.init(0,callback);
  m_ratio=1+next()%600000;
  const int horizon=sh3_static_timer_horizon(m_ratio);
  if(!horizon) continue;
  if((uint64_t)horizon*m_ratio>0x7fffffffULL) return 9;
  t.timer_prescaler=1+next()%1000000;
  t.prescale_counter=next()%t.timer_prescaler;
  t.running=(next()>>16)&1;
  t.retrig=0; t.time_trig=1+next()%100000;
  t.time_current=next()%t.time_trig;
  const int allowance=sh3_static_timer_allowance(horizon,t.running,t.time_current,
      t.time_trig,t.prescale_counter,t.timer_prescaler,m_ratio);
  sh4_dtimer immediate=t, deferred=t;
  int remaining=allowance;
  fired=0;
  while(remaining) {
   int step=1+next()%8192;
   if(step>remaining) step=remaining;
   immediate.run_prescale(step);
   remaining-=step;
  }
  if(allowance) deferred.run_prescale(allowance);
  if(fired || immediate.time_current!=deferred.time_current ||
     immediate.prescale_counter!=deferred.prescale_counter ||
     immediate.running!=deferred.running) return 10;
 }
 for(unsigned i=0;i<300000;i++) {
  int limit=1+(next()&0x7ffffffe), ratio=1+(next()&0x7ffffffe);
  int prescaler=1+(next()&0x7ffffffe), running=(next()>>16)&1;
  uint32_t current=next(),trigger=next(),remainder=next();
  bool want=sh3_static_timer_allowance(limit,running,current,trigger,
      remainder,prescaler,ratio)==limit;
  if(sh3_static_timer_quiet(limit,running,current,trigger,
       remainder,prescaler,ratio)!=want)return 8;
 }
 if(sh3_static_timer_allowance(100,1,4,4,0,3,2)!=0 ||
    sh3_static_timer_allowance(100,1,0,4,3,3,2)!=0 ||
    sh3_static_timer_allowance(100,1,0,4,0,0,2)!=0 ||
    sh3_static_timer_allowance(100,1,0,4,0,3,0)!=0 ||
    sh3_static_direct_timer_allowance(100,1,0xffffffffu,1)!=0) return 6;
 puts("PASS 100000 production timer cases, 300000 full-range quiet predicates, 120000 horizon cases, invalid/overdue guards");
}
'''
with tempfile.TemporaryDirectory(prefix='sh3-deadline-') as temp:
    exe = str(pathlib.Path(temp)/'test')
    subprocess.run(['c++', '-O2', '-std=gnu++98', '-I'+str(ROOT/'src/cpu/sh4'),
                    '-x', 'c++', '-', '-o', exe], input=code, text=True, check=True)
    subprocess.run([exe], check=True, timeout=30)
