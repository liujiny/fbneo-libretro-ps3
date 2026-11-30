#!/usr/bin/env python3
"""Experimental removal of untouched context-field round trips in RAM-only regions.
Requires context storage disjoint from guest RAM and guards/helpers not aliasing it.
Never apply to canonical blocks with MMIO callbacks.
"""
import re

def prune(body):
    start=body.index('dispatch:');end=body.index('yield: yielded=1;')
    execution=body[start:end]
    assert 'uint8_t *const battle_memory=g_main_ram;' in body[:start]
    assert not re.search(r'\bctx\b',execution)
    fields={**{'r%d'%i:'r[%d]'%i for i in range(16)},**{x:x for x in ('sr','gbr','pr','mach','macl','vbr','t')}}
    unused=[name for name in fields if not re.search(r'\b'+name+r'\b',execution)]
    prefix=body[:start];tail=body[end:]
    for name in unused:
        initial=name+'=ctx->'+fields[name]
        assert prefix.count(initial)==1
        # Preserve the types and initialization order of all remaining fields.
        def decl(m):
            pieces=m[1].split(', ')
            if initial not in pieces:return m[0]
            pieces.remove(initial)
            return ' uint32_t '+', '.join(pieces)+';' if pieces else ''
        prefix,n=re.subn(r' uint32_t ([^;\n]+);',decl,prefix)
        assert initial not in prefix
        line=' ctx->'+fields[name]+'='+name+';\n'
        assert tail.count(line)==1
        tail=tail.replace(line,'',1)
    return prefix+execution+tail,unused
