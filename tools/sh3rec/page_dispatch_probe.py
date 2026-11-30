#!/usr/bin/env python3
"""Experimental exact PC dispatch replacement; preserves region and instruction bodies."""
import re

def replace_dispatch(body, shift):
    assert shift in (5,6,7,8)
    match=re.search(r'dispatch:\n switch\(pc\) \{\n(.*?)\n \}',body,re.S)
    assert match, "original dispatch not found"
    cases=re.findall(r' case 0x([0-9a-f]{8})u: goto block_([0-9a-f]{8});',match[1])
    assert cases and all(a==b for a,b in cases)
    assert len(cases)==len(set(a for a,b in cases))
    pcs={int(a,16):a for a,b in cases}
    assert all(pc%2==0 for pc in pcs)
    default='default: BATTLE_EXIT(dispatch_reason,dispatch_from,pc); goto done;'
    assert default in match[1]
    pages=sorted({pc>>shift for pc in pcs})
    slots=1<<(shift-1)
    rows=[]
    for page in pages:
        labels=['block_'+pcs[(page<<shift)+2*i] if (page<<shift)+2*i in pcs else 'dispatch_miss' for i in range(slots)]
        rows.append('{'+','.join('(int)((char*)&&'+label+'-(char*)&&dispatch)' for label in labels)+'}')
    text='dispatch: {\n unsigned row;\n static const int offsets['+str(len(pages))+']['+str(slots)+']={\n'+',\n'.join(rows)+'\n };\n'
    text+=' if(pc&1u)goto dispatch_miss;\n switch(pc>>'+str(shift)+') {\n'
    text+='\n'.join(' case 0x%xu: row=%d; break;'%(page,i) for i,page in enumerate(pages))
    text+='\n default: goto dispatch_miss;\n }\n goto *(void*)((char*)&&dispatch+offsets[row][(pc&'+str((1<<shift)-1)+'u)>>1]);\n}\ndispatch_miss: BATTLE_EXIT(dispatch_reason,dispatch_from,pc); goto done;'
    return body[:match.start()]+text+body[match.end():]
