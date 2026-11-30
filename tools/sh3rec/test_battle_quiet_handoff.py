#!/usr/bin/env python3
"""Compare production region handoffs with/without register-copy elision.

Use the existing MMIO/IRQ observer harness. Alternate RAM-only regions and
canonical blocks whose bridge observes native registers; compare full observer
digests, timer state, registers and cycle charges over short slice boundaries.
"""
import importlib.util
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('handoff',Path(__file__).with_name('test_static_timer_handoff.py'))
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
code=h.code[:h.code.index('int main() {')]
code=code.replace('static unsigned ticks,period,static_length,reads,irq_count;',
'''static unsigned ticks,period,static_length,reads,irq_count;
static bool sh3_battle_enabled;
static unsigned test_mode;
#define DRV_NAME 0
static const char *BurnDrvGetTextA(int){return "ddpdfk";}
static int sh3_static_copy_allowance(int){return 0;}
static int sh3_battle_allowance(int limit){
    if(m_test_irq || m_cpu_off)return 0;
    unsigned n=period-ticks%period-1;
    return n<(unsigned)limit?(int)n:limit;
}
static Sh3BlockFn sh3_find_battle(uint32_t pc);
''')
code=code.replace('sh3_block_fn sh3_find_block(uint32_t pc) {',
'''static void canonical_instruction(sh3_context_t *ctx) {
    observe(m_r[1]); observe(m_pc); observe(m_sr); observe(ticks);
    one_instruction(ctx);
}
Sh3BlockFn sh3_find_battle(uint32_t pc) {
    unsigned index=(pc-0xc000000)/2;
    return pc>=0xc000000 && index<static_length && index%5!=0 ? one_instruction:NULL;
}
sh3_block_fn sh3_find_block(uint32_t pc) {''')
code=code.replace('? one_instruction : NULL;', '? canonical_instruction : NULL;')
code=code.replace('++ctx->r[1]; ctx->pc+=2; --ctx->cycles;',
'''++ctx->r[1]; ctx->pc+=2; --ctx->cycles;
    ctx->t^=1; ctx->sr^=0x300; ctx->gbr+=4; ctx->mach+=3;
    if(test_mode==1)ctx->sr^=BL;
    if(test_mode==2)ctx->sr^=sRB;
''')
code+=r'''
int main(){
 unsigned cases=0; uint64_t digest=1469598103934665603ULL;
 for(test_mode=0;test_mode<3;++test_mode)
 for(static_length=1;static_length<=64;++static_length)
 for(period=1;period<=32;++period)for(int budget=1;budget<=64;++budget){
    digest=(digest^run(true,budget))*1099511628211ULL; ++cases;
 }
 printf("cases=%u digest=%016llx\n",cases,(unsigned long long)digest);
}
'''
results=[]
with tempfile.TemporaryDirectory(prefix='battle-quiet-') as temp:
    for quiet in (0,1):
        exe=str(Path(temp)/('test'+str(quiet)))
        flags=['SH3_STATIC_REC','SH3_STATIC_TIMER_SYNC','SH3_STATIC_BUDGET_YIELD',
               'SH3_STATIC_PRECISE_COPY','SH3_STATIC_FALLBACK_BATCH','SH3_STATIC_NATIVE_SPAN',
               'SH3_STATIC_MISS_CACHE','SH3_BATTLE_CHAINS']
        subprocess.run(['g++','-O2','-std=gnu++98']+['-D'+f+'=1' for f in flags]+
                       ['-DSH3_BATTLE_QUIET_HANDOFF='+str(quiet),'-I'+str(root/'tools/sh3rec'),
                        '-x','c++','-','-o',exe],input=code,text=True,check=True)
        out=subprocess.check_output([exe],text=True);results.append(out);print('quiet='+str(quiet),out.strip())
if results[0]!=results[1]:raise SystemExit('FAIL: observer digest mismatch')
print('PASS: production handoff observers identical')
