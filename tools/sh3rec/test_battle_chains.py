#!/usr/bin/env python3
"""Execute actual region output vs native helpers, including branch delay slots."""
import argparse,pathlib,re,sys,subprocess,tempfile
from sh3_lifter import Sh3Lifter
from battle_superblocks import node
from build_native_page import decoder_oracle
from test_static_timer_handoff import ROOT,source,function

ap=argparse.ArgumentParser()
ap.add_argument('profile',type=pathlib.Path)
ap.add_argument('--ram', type=pathlib.Path)
ap.add_argument('--prebuilt-region-source',type=pathlib.Path)
ap.add_argument('--prebuilt-dispatch-table',type=pathlib.Path)
ap.add_argument('--fuse-regions',type=int,default=0,help='experimental fusion group size for native differential test')
ap.add_argument('--all-selected',action='store_true',help='test the actual top-20000 selection at boundary budgets')
ap.add_argument('--game',choices=('ddpdfk','mmpork'),default='ddpdfk')
ap.add_argument('--limit',type=int,default=20000,help='selection limit; 0 includes every observed PC')
ap.add_argument('--group-size',type=int,default=128)
ap.add_argument('--exit-profile',type=pathlib.Path)
ap.add_argument('--indirect-chain',action='store_true')
ap.add_argument('--ram-alias',action='store_true')
ap.add_argument('--page-cache',action='store_true')
ap.add_argument('--word-track',action='store_true')
ap.add_argument('--div1',action='store_true')
ap.add_argument('--direct-ram',action='store_true')
ap.add_argument('--compact-code-guard',action='store_true')
ap.add_argument('--folded-ram-guard',action='store_true')
ap.add_argument('--dense-budgets',action='store_true',help='test every budget 0..32 even for all-selected')
ap.add_argument('--budget', type=int, action='append',
                help='test this cycle budget, repeat for multiple budgets')
ap.add_argument('--reference-region-source',type=pathlib.Path)
ap.add_argument('--reference-region-name')
args=ap.parse_args()
if args.budget is not None and (args.dense_budgets or any(b < 0 or b > 4096 for b in args.budget)):
    ap.error('--budget requires 0..4096 and cannot be combined with --dense-budgets')
if bool(args.reference_region_source)!=bool(args.reference_region_name):
    ap.error("reference source and name must be provided together")
if args.compact_code_guard and not (args.page_cache and args.word_track and args.direct_ram):
    ap.error('--compact-code-guard requires --page-cache --word-track --direct-ram')
roms=ROOT/'roms'/args.game
ram=args.ram or roms/(args.game+'_ram_init.bin')
l=Sh3Lifter(str(roms/(args.game+'_program.bin')),str(ram),'/tmp/sh3-battle-chain-check')
options={'ram_size':0x800000,'idle_words':(0x0c002310,0x0c1d1346,0x0c1de160)} if args.game=='mmpork' else {}
rows=[(int(pc,16),int(n)) for pc,n in re.findall(r'^([0-9a-f]{8}) (\d+) \d+$',args.profile.read_text(),re.M)]
# A bounded connected sample: highest-frequency PCs plus their neighbours.
selected=set()
ranked=sorted(rows,key=lambda v:v[1],reverse=True)
if args.all_selected:
    ranked=ranked[:args.limit] if args.limit else ranked
else:
    ranked=ranked[:100]
for pc,n in ranked:
    selected.update([pc] if args.all_selected else range(pc,pc+32,2))
region,table,nodes=l.emit_battle_superblocks(selected,args.group_size,
    counts=dict(rows),exit_profile=args.exit_profile.read_text() if args.exit_profile else None,
    indirect_chain=args.indirect_chain,ram_alias=args.ram_alias,allow_div1=args.div1,direct_ram=args.direct_ram,**options)
if args.prebuilt_region_source:
    if not args.prebuilt_dispatch_table or args.fuse_regions:
        ap.error('prebuilt source requires dispatch table and must already be fused')
    region=args.prebuilt_region_source.read_text()
    region=region[region.index('#include "sh3_battle_ram.h"'):]
    table=args.prebuilt_dispatch_table.read_text()
    marker='extern "C" {'
    first=table.index(marker)
    second=table.find(marker,first+len(marker))
    table=table[second if second >= 0 else first:]
    pcs=[int(p,16) for p in re.findall(r'^block_([0-9a-f]{8}):',region,re.M)]
    assert len(pcs)==len(set(pcs))
    nodes={p:node(l,p,allow_div1=args.div1) for p in pcs}
    assert all(nodes.values()), 'prebuilt instruction unsupported by oracle'
    print('Exact prebuilt battle source:',len(nodes),'instruction entries',flush=True)
mp,_,_=decoder_oracle()
ops={l.get_opcode(pc) for pc in nodes}
ops.update(l.get_opcode(pc+2) for pc,(ins,_,delay) in nodes.items() if delay)
fixture=(ROOT/'tools/sh3rec/test_battle_instructions.py').read_text().split("code=r'''",1)[1].split("'''",1)[0]
fixture=fixture.replace('m_pc,m_ppc,m_ea;', 'm_pc,m_ppc,m_ea,m_delay;')
fixture+='#define BUSY_LOOP_HACKS 0\n'
if args.direct_ram:
    fixture+='uint8_t *g_main_ram=ram;\n'
    for op in ('READ_B','READ_W','READ_L','READ_W_PC','READ_L_PC'):
        fixture+='#define BATTLE_%s(a) %s(a)\n'%(op,op)
    for op in ('WRITE_B','WRITE_W','WRITE_L'):
        fixture+='#define BATTLE_%s(a,v) %s(a,v)\n'%(op,op)
code=fixture+'\n'.join(function(source,'void '+h+'(') for h in sorted({mp[o] for o in ops}))
code+='static void native(unsigned op){switch(op){\n'
for op in ops:code+='case 0x%04x:%s(op);break;\n'%(op,mp[op])
code+='default:fprintf(stderr,"unexpected opcode %04x\\n",op);exit(2);}\n EAT(1);}\n'
fetchpcs=set(nodes)|{pc+2 for pc,(ins,_,d) in nodes.items() if d}
code+='static unsigned modified_pc=0;\nstatic uint16_t fetch(unsigned pc){if(pc==modified_pc)return 0xffff;switch(pc){\n'
for pc in sorted(fetchpcs):code+='case 0x%08xu:return 0x%04x;\n'%(pc,l.get_opcode(pc))
code+='}return 9;}\n'
region=region.replace('return *(volatile uint16_t*)(g_main_ram+(pc-0x0c000000u));','return fetch(pc);')
if args.fuse_regions:
    from fuse_battle_regions import fuse
    names=re.findall(r'void (battle_[0-9a-f]+)\(sh3_context_t \*ctx\) \{',region)
    groups=[names[i:i+args.fuse_regions] for i in range(0,len(names),args.fuse_regions)]
    region,details=fuse(region,groups)
    print('Fusion native differential:',len(details),'groups',flush=True)
if args.reference_region_source:
    from fuse_battle_regions import extract
    reference=args.reference_region_source.read_text()
    begin,end,_=extract(reference,args.reference_region_name)
    reference=reference[begin:end].replace('void '+args.reference_region_name+'(', 'void battle_original_reference(',1)
    at=region.index('#undef BATTLE_')
    region=region[:at]+reference+'\n'+region[at:]
    print('Exact original-region comparison:',args.reference_region_name,flush=True)
code+=region+table
code+='static unsigned entries[]={'+','.join(hex(p) for p in nodes)+'};\n'
if args.page_cache:
    code+='''static void test_code_cache() {
      sh3_context_t c={0};
      for(unsigned i=0;i<sizeof(entries)/sizeof(*entries);i+=37){
        c.pc=entries[i];c.cycles=0;sh3_find_battle(c.pc)(&c);
        modified_pc=c.pc;sh3_battle_code_write(c.pc|0x80000000u,2);
        c.cycles=8;c.exit_code=0;sh3_find_battle(c.pc)(&c);
        if(c.cycles!=8 || c.exit_code!=1)abort();
        modified_pc=0;sh3_battle_code_invalidate_all();
      }
      uint64_t epoch=sh3_battle_code_epoch;
      sh3_battle_code_write(0xec000000u,4);
      if(epoch!=sh3_battle_code_epoch)abort();
      unsigned p=entries[0];
      if(battle_writable(p,2) || battle_writable(p|0xa0000000u,2))abort();
      if(!sh3_battle_code_address(p-1,2) || !sh3_battle_code_address(p+1,1))abort();
#if SH3_BATTLE_WORD_TRACK
      bool data_tested=false;
      for(unsigned a=p&~4095u;a<(p|4095u);a+=2)if(!sh3_battle_code_address(a,2)){
        epoch=sh3_battle_code_epoch;sh3_battle_code_write(a,2);
        if(epoch!=sh3_battle_code_epoch)abort();data_tested=true;break;
      }
      if(!data_tested)abort();
#endif
    }\n'''
code+=r'''
static unsigned seed=1234567;
static unsigned rnd(){seed=seed*1664525u+1013904223u;return seed;}
int main(){unsigned tests=0;for(unsigned i=0;i<65536;i++)saved[i]=rnd()>>16;
for(unsigned k=0;k<sizeof(entries)/sizeof(*entries);k++)for(int budget=0;budget<32;budget++)for(unsigned trial=0;trial<4;trial++){
 sh3_context_t a={0},b; for(int i=0;i<16;i++)a.r[i]=0x0c010000u+(rnd()&0xfffcu);
 a.sr=rnd();a.t=a.sr&1;a.pr=entries[(k+1)%(sizeof(entries)/sizeof(*entries))];a.gbr=0x0c018000;a.vbr=rnd();a.mach=rnd();a.macl=rnd();a.cycles=budget;a.pc=entries[k];b=a;
 memcpy(ram,saved,sizeof(ram));sh3_find_battle(b.pc)(&b);memcpy(expected,ram,sizeof(ram));
 int consumed=budget-b.cycles;
 memcpy(m_r,a.r,sizeof(m_r));m_sr=a.sr;m_pr=a.pr;m_gbr=a.gbr;m_vbr=a.vbr;m_mach=a.mach;m_macl=a.macl;
 m_pc=a.pc;m_ppc=m_pc;m_delay=0;m_sh4_icount=budget;sh3_total_cycles=0;
 memcpy(ram,saved,sizeof(ram));
 while(sh3_total_cycles<consumed){unsigned op;if(m_delay){op=fetch(m_delay);m_delay=0;m_ppc=m_pc;}else{op=fetch(m_pc);m_pc+=2;m_ppc=m_pc;}native(op);}
 memcpy(a.r,m_r,sizeof(m_r));a.sr=m_sr;a.t=m_sr&1;a.pr=m_pr;a.gbr=m_gbr;a.vbr=m_vbr;a.mach=m_mach;a.macl=m_macl;a.cycles=m_sh4_icount;a.pc=m_pc;a.exit_code=b.exit_code;
 b.sr=(b.sr&~1u)|(b.t&1);
 if(m_delay||memcmp(&a,&b,sizeof(a))||memcmp(ram,expected,sizeof(ram))){
 fprintf(stderr,"FAIL pc=%08x budget=%d trial=%u consumed=%d delay=%08x next=%08x/%08x cycles=%d/%d\n",entries[k],budget,trial,consumed,m_delay,a.pc,b.pc,a.cycles,b.cycles);return 1;}
 ++tests;
}printf("PASS %u actual-region cases: registers, cycles, branches/delay slots, memory, RAM guards\n",tests);}
'''
code='#include <stdlib.h>\n'+code
if args.budget is not None:
    budgets=','.join(str(b) for b in sorted(set(args.budget)))
    code=code.replace('int main(){unsigned tests=0;', f'int main(){{const int budgets[]={{{budgets}}}; unsigned tests=0;')
    code=code.replace('for(int budget=0;budget<32;budget++)for(unsigned trial=0;trial<4;trial++){',
        'for(unsigned j=0;j<sizeof(budgets)/sizeof(*budgets);j++)for(unsigned trial=0;trial<4;trial++){\n const int budget=budgets[j];')
elif args.all_selected:
    code=code.replace('budget<32;budget++','budget<=32;budget++' if args.dense_budgets else 'budget<=32;budget+=8')
if args.all_selected:
    code=code.replace('trial<4','trial<2')
if args.reference_region_source:
    code=code.replace('static unsigned seed=1234567;', 'static unsigned char reference_memory[sizeof(ram)];\nstatic unsigned seed=1234567;')
    original='memcpy(ram,saved,sizeof(ram));sh3_find_battle(b.pc)(&b);memcpy(expected,ram,sizeof(ram));'
    replacement="""sh3_context_t reference=a;
 bool compare_original=sh3_find_battle(a.pc)==%s;
 if(compare_original){memcpy(ram,saved,sizeof(ram));battle_original_reference(&reference);memcpy(reference_memory,ram,sizeof(ram));}
 memcpy(ram,saved,sizeof(ram));sh3_find_battle(b.pc)(&b);
 if(compare_original&&(memcmp(&reference,&b,sizeof(b))||memcmp(reference_memory,ram,sizeof(ram)))){
 fprintf(stderr,"REFERENCE FAIL pc=%%08x budget=%%d trial=%%u\\n",entries[k],budget,trial);return 3;}
 memcpy(expected,ram,sizeof(ram));"""%args.reference_region_name
    assert original in code
    code=code.replace(original,replacement,1)
if args.ram_alias:
    code=code.replace('0x0c010000u+(rnd()&0xfffcu)',
        '((trial&1)?0xac010000u:0x8c010000u)+(rnd()&0xfffcu)')
    code=code.replace('a.gbr=0x0c018000','a.gbr=(trial&1)?0xac018000u:0x8c018000u')
if args.page_cache:
    code='#define SH3_BATTLE_PAGE_CACHE 1\n'+code
    code=code.replace('int main(){', 'int main(){test_code_cache();', 1)
if args.word_track:
    code='#define SH3_BATTLE_WORD_TRACK 1\n'+code
if args.folded_ram_guard:
    code='#define SH3_BATTLE_FOLDED_RAM_GUARD 1\n'+code
if args.compact_code_guard:
    code='#define SH3_BATTLE_COMPACT_CODE_GUARD 1\n'+code
with tempfile.TemporaryDirectory(prefix='battle-chains-') as tmp:
    exe=str(pathlib.Path(tmp)/'test')
    subprocess.run(['c++','-O2','-std=gnu++98','-I'+str(ROOT/'tools/sh3rec'),'-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
