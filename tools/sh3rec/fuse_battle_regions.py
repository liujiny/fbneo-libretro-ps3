#!/usr/bin/env python3
"""Experimental region fusion. Preserves original instructions and yield exits.
Input partitions are profiling candidates, not proof that fusion improves speed.
"""
import argparse,json,re,hashlib
from pathlib import Path

def extract(source,name):
 start=source.index('void '+name+'(sh3_context_t *ctx) {')
 pos=source.index('{',start); depth=1;end=pos+1
 while depth:
  depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return start,end,source[pos+1:end-1]

def fuse(source,groups,single_dispatch=False):
 replacements=[]; appended=[]; declarations=[];details=[]
 for index,group in enumerate(groups):
  if len(group)<2:continue
  name='battle_fused_'+str(index); declarations.append('void '+name+'(sh3_context_t *ctx);')
  pieces=[];routing=[];common=None;tail=None;total=0
  for region in group:
   start,end,body=extract(source,region)
   prefix,rest=body.split('dispatch:\n',1)
   # Drop only the original entry validator; validate each entered region below.
   prefix=re.sub(r'#if SH3_BATTLE_PAGE_CACHE\n.*?\n#endif\n','',prefix,count=1,flags=re.S)
   assert '_valid()' not in prefix
   if common is None:common=prefix
   else:assert common==prefix, 'different register prologue'
   code,epilogue=rest.split('yield: yielded=1;\ndone:',1)
   if tail is None:tail=epilogue
   else:assert tail==epilogue, 'different writeback'
   cases=re.findall(r'case 0x([0-9a-f]{8})u: goto block_([0-9a-f]{8});',code)
   assert cases and all(a==b for a,b in cases)
   total+=len(cases)
   routing.extend(' case 0x'+a+'u: '+('target=&&block_'+a+'; ' if single_dispatch else '')+'goto enter_'+region+';' for a,b in cases)
   old='default: BATTLE_EXIT(dispatch_reason,dispatch_from,pc); goto done;'
   assert code.count(old)==1
   if single_dispatch:
    code=code[code.index('\nblock_'):]
    code=re.sub(r'\bgoto dispatch;', 'goto fused_dispatch;',code)
    entry='goto *target;\n'
   else:
    code=code.replace(old,'default: goto fused_dispatch;')
    code=re.sub(r'\bgoto dispatch;', 'goto dispatch_'+region+';',code)
    entry='dispatch_'+region+':\n'
   pieces.append('enter_'+region+':\n#if SH3_BATTLE_PAGE_CACHE\n if(!'+region+'_valid()){BATTLE_EXIT(4,pc,pc);goto yield;}\n#endif\n'+entry+code)
   replacements.append((start,end,'void '+region+'(sh3_context_t *ctx) { '+name+'(ctx); }'))
  appended.append('void '+name+'(sh3_context_t *ctx) {\n'+common+('\n void *target=0;\n' if single_dispatch else '')+'\nfused_dispatch:\n switch(pc) {\n'+'\n'.join(routing)+'\n default: BATTLE_EXIT(dispatch_reason,dispatch_from,pc); goto done;\n }\n'+'\n'.join(pieces)+'\nyield: yielded=1;\ndone:'+tail+'}\n')
  details.append(dict(name=name,regions=group,labels=total))
 for start,end,replacement in sorted(replacements,reverse=True):source=source[:start]+replacement+source[end:]
 # Keep definitions within the original translation unit; linkage matches wrappers.
 at=source.index('#undef BATTLE_')
 source=source[:at]+'\n'.join(appended)+'\n'+source[at:]
 source='\n'.join(declarations)+'\n'+source
 # Declarations need sh3_context_t: insert after original header instead.
 declarations_text='\n'.join(declarations)+'\n'
 source=source[len(declarations_text):]
 first=source.index('void battle_')
 source=source[:first]+declarations_text+source[first:]
 return source,details

def use_offset_tables(source, details):
 """Keep label differences in rodata instead of one TOC pointer per label."""
 for group in details:
  start,end,body=extract(source,group['name'])
  labels=re.findall(r'target=&&block_([0-9a-f]{8});',body)
  assert len(labels)==group['labels'] and len(set(labels))==len(labels)
  indices={pc:i for i,pc in enumerate(labels)}
  assert body.count('void *target=0;')==1
  table='unsigned target=0;\n static const int target_offsets[] = {\n'
  table+=',\n'.join('(int)((char*)&&block_'+pc+'-(char*)&&fused_dispatch)' for pc in labels)
  table+='\n };'
  body=body.replace('void *target=0;',table)
  body=re.sub(r'target=&&block_([0-9a-f]{8});',lambda m:'target='+str(indices[m[1]])+';',body)
  body=body.replace('goto *target;','goto *(void*)((char*)&&fused_dispatch+target_offsets[target]);')
  source=source[:start]+'void '+group['name']+'(sh3_context_t *ctx) {'+body+'}'+source[end:]
 return source

if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('source',type=Path);ap.add_argument('partition',type=Path);ap.add_argument('output',type=Path);ap.add_argument('--cap',type=int,default=4);ap.add_argument('--single-dispatch',action='store_true');ap.add_argument('--offset-table',action='store_true');a=ap.parse_args()
 if a.offset_table and not a.single_dispatch:ap.error('--offset-table requires --single-dispatch')
 assert not a.output.exists(), 'fresh output required'
 groups=next(p['groups'] for p in json.loads(a.partition.read_text())['partitions'] if p['max_regions']==a.cap)
 source=a.source.read_text();result,details=fuse(source,groups,a.single_dispatch)
 if a.offset_table:result=use_offset_tables(result,details)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(result)
 a.output.with_suffix('.fusion.json').write_text(json.dumps(dict(status='EXPERIMENTAL_NOT_VALIDATED',single_dispatch=a.single_dispatch,offset_table=a.offset_table,input_sha256=hashlib.sha256(source.encode()).hexdigest(),output_sha256=hashlib.sha256(result.encode()).hexdigest(),groups=details),indent=2)+'\n')
 print('fused groups:',len(details),'labels:',sum(d['labels'] for d in details))
