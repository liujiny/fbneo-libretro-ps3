"""Guarded, deadline-bounded AOT regions, with one architectural commit per exit.

These are opt-in generated candidates, NOT a replacement for validated output.
Every guest memory operation is preflighted before any register modification.
Timer deadline and IRQ ownership belong to Sh3Run_static. No MMIO in a region.
"""
import re
from collections import Counter, defaultdict
from sh3_opcodes import decode_insn


def ordinary(lifter, pc, delay=False, allow_div1=False, idle_words=(0x0c002310,)):
    op = lifter.get_opcode(pc)
    ins = decode_insn(pc, op)
    code = ins.c_code
    if ins.is_branch or 'ctx->' in code or 'unknown' in ins.mnemonic:
        return None
    # MAC saturation and multi-read aliasing require a separate audited path.
    if ins.mnemonic.startswith(('mac.', 'sleep')) or (ins.mnemonic.startswith('div1') and not allow_div1):
        return None
    if delay and ('_PC(' in code or ins.mnemonic.startswith('mova')):
        return None
    n, m, low = (op >> 8) & 15, (op >> 4) & 15, op & 15
    if op & 0xff00 == 0xcb00:
        ins.cycles=3  # Match the production executor's ORI cycle charge.
    if op >> 12 == 4 and low in (12,13):
        right = '(uint32_t)((int32_t)r%d >> (32-shift))'%n if low==12 else 'r%d >> (32-shift)'%n
        zero = '(uint32_t)((int32_t)r%d >> 31)'%n if low==12 else '0'
        code = '{ uint32_t shift=r%d & 31; r%d=((int32_t)r%d>=0) ? (r%d << shift) : (shift ? (%s) : (%s)); }'%(m,n,m,n,right,zero)
    # Architectural aliases: latch store data before predecrement; do not
    # postincrement a load destination which aliases its address register.
    if op >> 12 == 2 and low in (4, 5, 6) and n == m:
        code = 'uint32_t old_value = r%d; ' % m + code
        code = code.replace('(uint8_t)r%d)' % m, '(uint8_t)old_value)')
        code = code.replace('(uint16_t)r%d)' % m, '(uint16_t)old_value)')
        if low == 6: code = code.replace(', r%d)' % m, ', old_value)')
    if op >> 12 == 6 and low in (4, 5, 6) and n == m:
        code = re.sub(r' r%d \+= [124];' % m, '', code)
    guards = []
    for rw, width, literal, addr in re.findall(r'(READ|WRITE)_([BWL])(_PC)?\(([^,()]+)', code):
        size = {'B':1, 'W':2, 'L':4}[width]
        addr = addr.strip().rstrip(')')
        for reg, amount in re.findall(r'r(\d+) -= (\d+);', code.split('WRITE_')[0]):
            addr = re.sub(r'\br%s\b'%reg, '(r%s - %s)'%(reg, amount), addr)
        guards.append('battle_ram((uint32_t)(%s), %d)' % (addr, size))
        if rw=='WRITE':
            guards.append('battle_writable((uint32_t)(%s), %d)' % (addr,size))
        if rw=='READ' and size==4:
            # Preserve the runtime's slice-burning idle read behavior.
            for idle in idle_words:
                guards.append('(uint32_t)(%s)!=0x%08xu'%(addr,idle))
    if sum(g.startswith('battle_ram') for g in guards) != len(re.findall(r'\b(?:READ|WRITE)_[BWL](?:_PC)?\(', code)):
        return None
    if ins.mnemonic.startswith('dt '):
        # Keep native busy-loop acceleration (it burns a whole slice) intact only
        # when the branch target has no payload and delay slot is a NOP.
        next_op = lifter.get_opcode(pc + 2)
        if next_op == 0x8bfd:
            guards.append('(battle_opcode(0x%08xu)!=0x8bfdu)' % (pc + 2))
        elif next_op == 0x8ffd and lifter.get_opcode(pc + 4) == 0x0009:
            guards.append('(battle_opcode(0x%08xu)!=0x8ffdu || battle_opcode(0x%08xu)!=0x0009u)' % (pc + 2, pc + 4))
        elif next_op == 0x8ffc and lifter.get_opcode(pc + 4) == 0x0009 and lifter.get_opcode(pc - 2) == 0x0009:
            guards.append('(battle_opcode(0x%08xu)!=0x8ffcu || battle_opcode(0x%08xu)!=0x0009u)' % (pc + 2, pc + 4))
    return ins, code, guards


def node(lifter, pc, allow_div1=False, idle_words=(0x0c002310,)):
    ins = decode_insn(pc, lifter.get_opcode(pc))
    if not ins.is_branch:
        item = ordinary(lifter, pc, allow_div1=allow_div1, idle_words=idle_words)
        return (item[0], item, None) if item else None
    name = ins.mnemonic.split()[0]
    if name not in ('bt','bf','bt/s','bf/s','bra','bsr','jmp','jsr','rts','braf','bsrf'):
        return None
    if name == 'bra' and ins.branch_target == pc and lifter.get_opcode(pc+2) == 9:
        # The production executor burns the rest of the slice for BRA self/NOP.
        return None
    delay = ordinary(lifter, pc+2, True, allow_div1, idle_words) if ins.is_delay_slot else None
    if ins.is_delay_slot and not delay: return None
    return ins, None, delay


def weighted_groups(nodes, group_size, counts, exit_profile):
    """Keep measured call/return pairs together without cutting hot fallthroughs.

    Profiles choose layout only. Every target still goes through the generated
    membership switch and the same instruction/budget/memory guards.
    """
    observed=Counter()
    for line in exit_profile.splitlines():
        fields=line.split()
        if len(fields)==4 and fields[0] in ('0','2'):
            pc,target,n=int(fields[1],16),int(fields[2],16),int(fields[3])
            if pc in nodes and target in nodes:
                observed[(pc,target)]=max(observed[(pc,target)],n)
    outgoing=Counter()
    for (pc,target),n in observed.items(): outgoing[pc]+=n
    counts={p:max(counts.get(p,1),outgoing[p]) for p in nodes}
    # A sampled miss profile may see only the entry of a canonical memcpy.
    # Propagate measured lower bounds through straight-line instructions so
    # adding another eligible opcode cannot split the middle of that loop.
    # This changes layout only, never the emulated execution counts.
    pending=list(nodes)
    while pending:
        pc=pending.pop()
        ins,item,delay=nodes[pc]
        target=None
        if item:
            target=pc+2
        elif not ins.is_indirect and not ins.mnemonic.startswith(('bt','bf')):
            target=ins.branch_target & 0x1fffffff
        if target in nodes and counts[target]<counts[pc]:
            counts[target]=counts[pc]
            pending.append(target)
    edges = Counter()
    for pc, (ins, item, delay) in nodes.items():
        targets = []
        if item: targets = [pc+2]
        elif not ins.is_indirect:
            targets = [ins.branch_target & 0x1fffffff]
            if ins.mnemonic.startswith(('bt','bf')):
                targets.append(pc+(4 if delay else 2))
        for target in targets:
            if target in nodes:
                edges[tuple(sorted((pc,target)))] += counts.get(pc,1)//len(targets)
    # Exit counts are exact. Miss profiles can undercount a loop which was
    # previously handled by a specialized canonical block (notably memcpy).
    undirected=Counter()
    for (pc,target),n in observed.items(): undirected[tuple(sorted((pc,target)))]+=n
    for edge,n in undirected.items(): edges[edge]=max(edges[edge],n)
    parent={p:p for p in nodes}; sizes={p:1 for p in nodes}
    def root(p):
        while parent[p]!=p:
            parent[p]=parent[parent[p]]; p=parent[p]
        return p
    for (p,q),weight in sorted(edges.items(),key=lambda x:(-x[1],x[0])):
        a,b=root(p),root(q)
        if a!=b and sizes[a]+sizes[b]<=group_size:
            parent[b]=a; sizes[a]+=sizes[b]
    components=defaultdict(list)
    for p in sorted(nodes): components[root(p)].append(p)
    # Pack small disconnected leftovers; no connected component is split.
    groups=[]
    for component in sorted(components.values(),key=lambda c:(-len(c),c[0])):
        for group in groups:
            if len(group)+len(component)<=group_size:
                group.extend(component); break
        else: groups.append(component[:])
    return sorted((sorted(g) for g in groups),key=lambda g:g[0])


def emit_code_word_map(opcode_pcs):
    pages={}
    for pc in sorted(opcode_pcs):
        word=(pc-0x0c000000)>>1
        bits=pages.setdefault(word>>11,[0]*256)
        bits[(word&2047)>>3] |= 1<<(word&7)
    text='#if SH3_BATTLE_WORD_TRACK\nextern "C" {\n'
    for page,bits in sorted(pages.items()):
        text+='static const uint8_t code_words_%x[256]={%s};\n'%(page,','.join(map(str,bits)))
    text+='extern const uint8_t *const sh3_battle_code_words[4096]={%s};\n'%','.join('code_words_%x'%p if p in pages else '0' for p in range(4096))
    return text+'}\n#endif\n'


def emit(lifter, pcs, group_size, counts=None, exit_profile=None, indirect_chain=False, ram_alias=False, allow_div1=False, direct_ram=False, func_prefix="battle_", ram_size=0x1000000, idle_words=(0x0c002310,), branch_hints=None):
    branch_hints = branch_hints or {}
    if ram_size not in (0x800000, 0x1000000):
        raise ValueError("unsupported Work RAM size")
    ram_end = 0x0c000000 + ram_size
    nodes = {pc: node(lifter, pc, allow_div1, idle_words)
             for pc in sorted(set(pcs)) if 0x0c000000 <= pc < ram_end and not pc & 1}
    if ram_size == 0x800000:
        # A generated delay slot must also be in the first physical mapping.
        nodes.pop(ram_end - 2, None)
    nodes = {pc:n for pc,n in nodes.items() if n}
    code = '#include "sh3_context.h"\n'
    if direct_ram:
        code += '#include "sh3_battle_ram.h"\n'
    code += '''
#if defined(SH3_BATTLE_PROFILE) && SH3_BATTLE_PROFILE
#include "sh3_battle_profile.h"
#define BATTLE_COUNT(n) do { if(sh3_battle_active) sh3_battle_insns+=(n); } while(0)
#else
#define BATTLE_COUNT(n) ((void)0)
#endif
#if defined(SH3_BATTLE_EXIT_PROFILE) && SH3_BATTLE_EXIT_PROFILE
#include "sh3_battle_exit_profile.h"
#define BATTLE_EXIT(r,p,t) sh3_battle_exit_record(r,p,t)
#else
#define BATTLE_EXIT(r,p,t) ((void)0)
#endif
'''
    code += '''
static inline bool battle_ram(uint32_t a, unsigned size) {
#if SH3_BATTLE_FOLDED_RAM_GUARD
    /* Only widths 1, 2 and 4 are emitted. Alignment guarantees the access
     * cannot cross the end of this 16 MiB window. */
    return (a & (0xff000000u | (size-1))) == 0x0c000000u;
#else
    /* Exclude aliases: native P4/cache regions have different semantics. */
    return a >= 0x0c000000u && a <= 0x0d000000u-size && !(a & (size-1));
#endif
}
static inline uint16_t battle_opcode(uint32_t pc) {
    return *(volatile uint16_t*)(g_main_ram+(pc-0x0c000000u));
}
static inline bool battle_writable(uint32_t addr,unsigned size) {
#if SH3_BATTLE_COMPACT_CODE_GUARD
    return battle_ram_code_writable(addr,size);
#elif SH3_BATTLE_PAGE_CACHE
    return !sh3_battle_code_address(addr,size);
#else
    return true;
#endif
}
extern "C" {
'''
    if ram_size == 0x800000:
        # The upper 8 MiB mirror must remain on the native path. Also reject
        # cached opcode validation until mirrored writes track physical pages.
        code = ('#if SH3_BATTLE_PAGE_CACHE || SH3_BATTLE_CODE_TRACK\n'
                '#error 8 MiB regions require per-instruction opcode guards\n'
                '#endif\n') + code
        code = code.replace('16 MiB window', '8 MiB window')
        code = code.replace('0xff000000u | (size-1)', '0xff800000u | (size-1)')
        code = code.replace('0x0d000000u-size', '0x0c800000u-size')
    if ram_alias:
        canonical_mask = 0xff800000 if ram_size == 0x800000 else 0xff000000
        alias_mask = canonical_mask & ~0x20000000
        canonical = 'return (a & (0x%08xu | (size-1))) == 0x0c000000u' % canonical_mask
        code=code.replace(canonical+';',
            canonical+' ||\n           (a & (0x%08xu | (size-1))) == 0x8c000000u;' % alias_mask)
        code=code.replace('/* Exclude aliases: native P4/cache regions have different semantics. */',
            '/* P1/P2 use the same physical RAM mapping in the native executor.\n'
            '     * P3/P4 and unaligned accesses still fall back. */\n'
            '    if(a>=0x80000000u && a<0xc0000000u) a &= 0x1fffffffu;')
    table = '#include "sh3_context.h"\nextern "C" {\n'
    ordered = sorted(nodes)
    opcode_pcs=set(nodes) | {p+2 for p,(_,_,d) in nodes.items() if d}
    code_pages={((p-0x0c000000)>>12) for p in opcode_pcs}
    code += '#if SH3_BATTLE_CODE_TRACK || SH3_BATTLE_PAGE_CACHE\n'
    code += 'extern const uint8_t sh3_battle_code_pages[4096]={%s};\n'%','.join('1' if i in code_pages else '0' for i in range(4096))
    code += 'uint64_t sh3_battle_code_epoch=1;\n'
    code += '#if SH3_BATTLE_EXIT_PROFILE\nuint64_t sh3_battle_code_writes,sh3_battle_code_checks,sh3_battle_code_failures;\n#endif\n#endif\n'
    code += emit_code_word_map(opcode_pcs)
    node_groups = (weighted_groups(nodes,group_size,counts,exit_profile)
                   if exit_profile is not None else
                   [ordered[i:i+group_size] for i in range(0,len(ordered),group_size)])
    group_ids={p:i+1 for i,g in enumerate(node_groups) for p in g}
    for group in node_groups:
        inside = set(group)
        name = '%s%08x' % (func_prefix, group[0])
        table += 'void %s(sh3_context_t*);\n' % name
        words=sorted(set(group)|{p+2 for p in group if nodes[p][2]})
        code += '#if SH3_BATTLE_PAGE_CACHE\n'
        code += 'static bool %s_valid() {\n static uint64_t checked_epoch=0; static bool valid=false;\n'%name
        code += ' if(checked_epoch==sh3_battle_code_epoch)return valid;\n'
        code += ' static const uint32_t pcs[]={%s};\n'%','.join('0x%xu'%p for p in words)
        code += ' static const uint16_t ops[]={%s};\n'%','.join('0x%xu'%lifter.get_opcode(p) for p in words)
        code += ' checked_epoch=sh3_battle_code_epoch; valid=true;\n'
        code += '#if SH3_BATTLE_EXIT_PROFILE\n if(sh3_battle_exit_active)++sh3_battle_code_checks;\n#endif\n'
        code += ' for(unsigned i=0;i<sizeof(pcs)/sizeof(*pcs);++i)if(battle_opcode(pcs[i])!=ops[i]) {valid=false;break;}\n'
        code += '#if SH3_BATTLE_EXIT_PROFILE\n if(!valid && sh3_battle_exit_active)++sh3_battle_code_failures;\n#endif\n return valid;\n}\n#endif\n'
        code += 'void %s(sh3_context_t *ctx) {\n' % name
        if direct_ram:
            code += ' uint8_t *const battle_memory=g_main_ram;\n'
        code += '#if SH3_BATTLE_PAGE_CACHE\n if(!%s_valid()){BATTLE_EXIT(4,ctx->pc,ctx->pc);ctx->exit_code=1;return;}\n#endif\n'%name
        code += ' uint32_t '+', '.join('r%d=ctx->r[%d]'%(r,r) for r in range(16))+';\n'
        regs = ['sr','gbr','pr','mach','macl','vbr','t','spc','ssr']
        code += ' uint32_t '+', '.join('%s=ctx->%s'%(r,r) for r in regs)+';\n'
        code += ' int cycles=ctx->cycles; uint32_t pc=ctx->pc, yielded=0;\n'
        code += ' uint32_t dispatch_from=pc; unsigned dispatch_reason=10;\ndispatch:\n switch(pc) {\n'
        code += ''.join(' case 0x%08xu: goto block_%08x;\n'%(p,p) for p in group)
        code += ' default: BATTLE_EXIT(dispatch_reason,dispatch_from,pc); goto done;\n }\n'
        def jump(p):
            if p in inside: return 'goto block_%08x;\n' % p
            return 'BATTLE_EXIT(%d,pc,0x%08xu); pc=0x%08xu; goto done;\n' % (0 if p in nodes else 1,p,p)
        for pc in group:
            ins, item, delay = nodes[pc]
            name_ins = ins.mnemonic.split()[0]
            # Each label is scoped so C++98 permits cross-label transfers.
            code += 'block_%08x: {\n pc=0x%08xu;\n'%(pc,pc)
            cost = ins.cycles + (delay[0].cycles if delay else 0)
            if name_ins == 'jmp': cost=1+delay[0].cycles
            if name_ins in ('bt','bf'): cost=3
            if name_ins in ('bt/s','bf/s'): cost=2+delay[0].cycles
            code += ' if(cycles<%d) { BATTLE_EXIT(3,pc,pc); goto yield; }\n' % cost
            code += '#if !SH3_BATTLE_PAGE_CACHE\n'
            code += ' if(battle_opcode(0x%08xu)!=0x%04xu) { BATTLE_EXIT(4,pc,pc); goto yield; }\n'%(pc,ins.op)
            if delay:
                code += ' if(battle_opcode(0x%08xu)!=0x%04xu) { BATTLE_EXIT(4,pc,pc); goto yield; }\n'%(pc+2,delay[0].op)
            code += '#endif\n'
            guards = (item[2] if item else []) + (delay[2] if delay else [])
            for guard in guards:
                idle_guard = any(guard.endswith('!=0x%08xu' % address) for address in idle_words)
                if ram_alias and idle_guard:
                    value, watched=guard.split('!=',1)
                    guard='('+value+'&0x1fffffffu)!='+watched
                reason='11'
                if guard.startswith('battle_ram'):
                    address=re.match(r'battle_ram\((.*), [124]\)',guard).group(1)
                    reason='(((%s)&0x1fffffffu)>=0x0c000000u && ((%s)&0x1fffffffu)<0x0d000000u ? ((%s)>=0x0d000000u?6:7):5)'%(address,address,address)
                elif idle_guard: reason='8'
                elif 'battle_opcode' in guard: reason='9'
                elif guard.startswith('battle_writable'): reason='12'
                code += ' if(!(%s)) { BATTLE_EXIT(%s,pc,pc); goto yield; }\n'%(guard,reason)
            code += ' BATTLE_COUNT(%d);\n' % (2 if delay else 1)
            if item:
                code += item[1]+'\n cycles-=%d;\n'%cost+jump(pc+2)
            else:
                cond = 't' if name_ins.startswith('bt') else '!t'
                if name_ins in ('bt','bf','bt/s','bf/s'):
                    code += ' const bool taken=(%s)!=0;\n' % cond
                if ins.is_indirect:
                    if name_ins == 'rts': target='pr'
                    elif name_ins in ('jmp','jsr'): target='r%d'%((ins.op>>8)&15)
                    else: target='r%d+0x%08xu'%((ins.op>>8)&15,pc+4)
                    code += ' const uint32_t target=%s;\n'%target
                if ins.is_call: code += ' pr=0x%08xu;\n'%(pc+4)
                if delay: code += delay[1]+'\n'
                if name_ins in ('bt','bf','bt/s','bf/s'):
                    base=1+(delay[0].cycles if delay else 0)
                    code += ' cycles-=%d+(taken?%d:0);\n'%(base,1 if delay else 2)
                    predicted = branch_hints.get(pc)
                    predicate = 'taken' if predicted is None else '__builtin_expect(taken,%d)' % int(predicted)
                    code += ' if(%s) { ' % predicate + jump(ins.branch_target & 0x1fffffff)+' }\n'
                    code += jump(pc+(4 if delay else 2))
                else:
                    code += ' cycles-=%d;\n'%cost
                    if ins.is_indirect:
                        code += ('dispatch_from=pc; dispatch_reason=2; pc=target; goto dispatch;\n'
                                 if indirect_chain else 'BATTLE_EXIT(2,pc,target); pc=target; goto done;\n')
                    else: code += jump(ins.branch_target & 0x1fffffff)
            code += '}\n'
        code += 'yield: yielded=1;\ndone:\n'
        code += ''.join(' ctx->r[%d]=r%d;\n'%(r,r) for r in range(16))
        code += ''.join(' ctx->%s=%s;\n'%(r,r) for r in regs)
        code += ' ctx->pc=pc; ctx->cycles=cycles; ctx->exit_code=yielded;\n}\n'
    code += '}\n#undef BATTLE_COUNT\n#undef BATTLE_EXIT\n'
    # A switch with tens of thousands of sparse case labels becomes a large
    # comparison tree with the Cell compiler. Resolve membership with two
    # read-only lookups instead; zero is an absent instruction, never a target.
    groups = [g[0] for g in node_groups]
    entry_type = 'uint8_t' if len(groups) < 256 else 'uint16_t'
    if len(groups) >= 65536:
        raise ValueError('too many battle regions')
    pages = {}
    for i, pc in enumerate(ordered):
        pages.setdefault(pc >> 12, [0]*2048)[(pc & 4095)//2] = group_ids[pc]
    for page, entries in sorted(pages.items()):
        table += 'static const %s battle_page_%x[2048]={%s};\n' % (entry_type,page,','.join(map(str,entries)))
    first,last = (min(pages),max(pages)) if pages else (0,0)
    table += 'static const %s *const battle_pages[]={%s};\n' % (entry_type,','.join('battle_page_%x'%p if p in pages else '0' for p in range(first,last+1)))
    table += 'static const sh3_block_fn battle_functions[]={0%s};\n' % ''.join(',%s%08x' % (func_prefix, p) for p in groups)
    table += '''sh3_block_fn sh3_find_battle(uint32_t pc) {
 unsigned page=pc>>12;
 if((pc&1) || page<0x%xu || page>0x%xu) return 0;
 const %s *entries=battle_pages[page-0x%xu];
 return entries ? battle_functions[entries[(pc&4095)/2]] : 0;
}\n}\n''' % (first,last,entry_type,first)
    if direct_ram:
        # Guards are built from the original operations above. Only guarded
        # region memory operations change; no canonical access is rewritten.
        code = re.sub(r'\b(READ|WRITE)_([BWL](?:_PC)?)\(', r'BATTLE_\1_\2(', code)
    return code, table, nodes
