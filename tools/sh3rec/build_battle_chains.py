#!/usr/bin/env python3
"""Build opt-in combat regions alongside the accepted canonical translations."""
import argparse,pathlib,re,json
from sh3_lifter import Sh3Lifter

ROOT=pathlib.Path(__file__).resolve().parents[2]
ap=argparse.ArgumentParser()
ap.add_argument('out',type=pathlib.Path)
ap.add_argument('profiles',type=pathlib.Path,nargs='+')
ap.add_argument('--game',choices=('ddpdfk','mmpork'),default='ddpdfk')
ap.add_argument('--limit',type=int,default=0)
ap.add_argument('--group-size',type=int,default=128)
ap.add_argument('--exit-profile',type=pathlib.Path)
ap.add_argument('--indirect-chain',action='store_true')
ap.add_argument('--ram-alias',action='store_true')
ap.add_argument('--div1',action='store_true')
ap.add_argument('--direct-ram',action='store_true')
ap.add_argument('--ram',type=pathlib.Path)
ap.add_argument('--branch-profile',type=pathlib.Path,help='three columns: PC taken not-taken')
a=ap.parse_args();a.out.mkdir(parents=True,exist_ok=True)
rows={}
for p in a.profiles:
    for pc,count,ticks in re.findall(r'^([0-9a-f]{8}) (\d+) (\d+)$',p.read_text(),re.M):
        pc=int(pc,16)
        if pc in rows:raise ValueError('overlapping profile shards')
        rows[pc]=(int(count),int(ticks))
pcs=sorted(rows,key=lambda p:rows[p][0],reverse=True)
if a.limit:pcs=pcs[:a.limit]
roms=ROOT/'roms'/a.game
ram=a.ram or roms/(a.game+'_ram_init.bin')
l=Sh3Lifter(str(roms/(a.game+'_program.bin')),str(ram),str(a.out))
options={'ram_size':0x800000,'idle_words':(0x0c002310,0x0c1d1346,0x0c1de160)} if a.game=='mmpork' else {}
hints={}
if a.branch_profile:
    for line in a.branch_profile.read_text().splitlines():
        pc, taken, missed = line.split()
        pc, taken, missed = int(pc,16), int(taken), int(missed)
        assert min(taken, missed) >= 0
        total = taken + missed
        if total >= 256 and 100 * max(taken, missed) >= 97 * total:
            hints[pc] = taken > missed
code,table,nodes=l.emit_battle_superblocks(pcs,a.group_size,
    counts={p:v[0] for p,v in rows.items()},
    exit_profile=a.exit_profile.read_text() if a.exit_profile else None,
    indirect_chain=a.indirect_chain,ram_alias=a.ram_alias,allow_div1=a.div1,direct_ram=a.direct_ram,branch_hints=hints,**options)
base=ROOT/'build-cellsdk-sh3rec-precisecopy-20261114'
if a.game=='mmpork':
    (a.out/'mmpork_battle_regions.cpp').write_text(code)
    (a.out/'mmpork_battle_dispatch.cpp').write_text(table)
else:
    (a.out/'sh3_code_0.c').write_text((base/'sh3_code_0.c').read_text()+code)
    (a.out/'sh3_dispatch_table.c').write_text((base/'sh3_dispatch_table.c').read_text()+table)
metadata={'game':a.game,'ram':str(ram),'profile_instructions':sum(v[0] for v in rows.values()),
 'eligible_instructions':sum(rows[p][0] for p in nodes),'nodes':len(nodes),
 'branch_hints':{f'{pc:08x}': value for pc,value in hints.items() if pc in nodes},
 'group_size':a.group_size,'pcs':sorted(nodes),'inputs':[str(p) for p in a.profiles],
 'exit_profile':str(a.exit_profile) if a.exit_profile else None,'indirect_chain':a.indirect_chain,
 'ram_alias':a.ram_alias,'div1':a.div1,'direct_ram':a.direct_ram}
(a.out/'battle_manifest.json').write_text(json.dumps(metadata,indent=2)+'\n')
print({k:v for k,v in metadata.items() if k not in ('pcs','inputs')})
