#!/usr/bin/env python3
"""Experimental straight-line budget fast copies, with exact original slow paths."""
import re

def optimize(body, cap=8, minimum=4):
    assert cap>=minimum>=2
    matches=list(re.finditer(r'^block_([0-9a-f]{8}): \{',body,re.M))
    end=body.index('yield: yielded=1;')
    blocks={};eligible={}
    for i,m in enumerate(matches):
        pc=int(m[1],16);stop=matches[i+1].start() if i+1<len(matches) else end
        text=body[m.start():stop];blocks[pc]=(m.start(),stop,text)
        cost=re.search(r' if\(cycles<(\d+)\) \{ BATTLE_EXIT\(3,pc,pc\); goto yield; \}\n',text)
        tail=re.search(r' cycles-=(\d+);\ngoto block_([0-9a-f]{8});\n\}',text)
        if cost and tail and cost[1]==tail[1] and int(tail[2],16)==pc+2 and ' BATTLE_COUNT(1);' in text and text.count('cycles')==2:
            eligible[pc]=int(cost[1])
    remaining=set(eligible);groups=[]
    while remaining:
        p=min(remaining);run=[]
        while p in remaining:
            remaining.remove(p);run.append(p);p+=2
        for i in range(0,len(run),cap):
            group=run[i:i+cap]
            if len(group)>=minimum:groups.append(group)
    replacements=[];fast=[]
    for group in groups:
        suffix=0;costs={}
        for pc in reversed(group):suffix+=eligible[pc];costs[pc]=suffix
        for pc in group:
            start,stop,text=blocks[pc]
            opening='block_%08x: {\n'%pc
            assert text.startswith(opening)
            replacements.append((start,stop,text.replace(opening,opening+' if(cycles>=%d)goto budget_fast_%08x;\n'%(costs[pc],pc),1)))
            copy=text.replace(opening,'budget_fast_%08x: {\n'%pc,1)
            copy,n=re.subn(r' if\(cycles<\d+\) \{ BATTLE_EXIT\(3,pc,pc\); goto yield; \}\n','',copy,count=1)
            assert n==1
            if pc+2 in group:
                copy=copy.replace('goto block_%08x;'%(pc+2),'goto budget_fast_%08x;'%(pc+2))
            fast.append(copy)
    result=body
    for a,b,text in sorted(replacements,reverse=True):result=result[:a]+text+result[b:]
    at=result.index('yield: yielded=1;');result=result[:at]+''.join(fast)+result[at:]
    return result,dict(cap=cap,groups=len(groups),cloned_instructions=sum(map(len,groups)),group_pcs=groups)
