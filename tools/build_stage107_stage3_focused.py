#!/usr/bin/env python3
"""Stage 107: Focused Stage 3 Full CFG Recompiler Coverage.
Targets the 17 critical Stage 3 enemy/bullet logic pages (0x0c247, 0x0c248, 0x0c266..0x0c274).
Full intra-page CFG recursive tracing (21,950 instructions, 53 superblocks).
Total functions: 196 + 53 = 249 <= 254 (preserves uint8_t slices).
Safe memory: adds ~250 KB, leaving >2.6 MB of free user memory.
"""
import sys, os, re, json, shutil, hashlib
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools/sh3rec'))
from sh3_lifter import Sh3Lifter
from sh3_opcodes import decode_insn
import battle_superblocks

src_dir = ROOT / 'reports/bench/stage103_full_sources_20261116'
dst_dir = ROOT / 'reports/bench/stage107_focused_sources_20261117'
dst_dir.mkdir(parents=True, exist_ok=True)

shutil.copy2(src_dir / 'ps3_video_decouple.c', dst_dir / 'ps3_video_decouple.c')

orig_table = (src_dir / 'sh3_dispatch_table.c').read_text()
orig_code = (src_dir / 'sh3_code_0.c').read_text()

lifter = Sh3Lifter(str(ROOT / 'roms/ddpdfk/ddpdfk_program.bin'),
                   str(ROOT / 'roms/ddpdfk/ddpdfk_ram_init.bin'),
                   str(dst_dir))

# 1. Parse existing dispatch table from Stage 103 baseline
bf_match = re.search(r"static const sh3_block_fn battle_functions\[\]\s*=\s*\{([^}]+)\};", orig_table)
base_bf_list = [x.strip() for x in bf_match.group(1).split(",") if x.strip()]
print(f"Base battle_functions count (Stage 103): {len(base_bf_list)}")

start_idx = orig_table.find('battle_pages[497] = {') + len('battle_pages[497] = {')
end_idx = orig_table.find('};', start_idx)
bp_content = orig_table[start_idx:end_idx]

slice_pattern = re.compile(r'\{\s*(\d+),\s*(\d+),\s*([a-zA-Z0-9_]+)\s*\}')
slices = []
for m in slice_pattern.finditer(bp_content):
    slices.append((int(m.group(1)), int(m.group(2)), m.group(3)))
assert len(slices) == 497

data_arrays = {}
for m in re.finditer(r'static const uint8_t ([a-zA-Z0-9_]+)\[(\d+)\]\s*=\s*\{([^}]+)\};', orig_table):
    data_arrays[m.group(1).strip()] = [int(x.strip()) for x in m.group(3).split(',') if x.strip()]

page_arrays = {}
for idx, (bias, count, name) in enumerate(slices):
    p = 0xc1d1 + idx
    arr = [0] * 2048
    name = name.strip()
    if name != '0' and count > 0:
        data = data_arrays[name]
        for i in range(count):
            arr[bias + i] = data[i]
    page_arrays[p] = arr

cases = set(int(m.group(1).rstrip('u'), 16) for m in re.finditer(r'case (0x[0-9a-fA-F]+u):', orig_table))

def is_compiled(pc):
    p = pc >> 12
    if p in page_arrays:
        if page_arrays[p][(pc & 4095) >> 1] != 0:
            return True
    return (pc & 0x1fffffff) in cases

# 2. Select target Stage 3 pages and trace CFG
target_pages = [0x0c247, 0x0c248] + list(range(0x0c266, 0x0c275))
miss_pcs = [int(line.strip(), 16) for line in Path('reports/stage3_analysis/1min_slot1_run/sh3_miss_pcs.txt').read_text().splitlines() if line.strip()]
stage3_seeds = [pc for pc in miss_pcs if (pc >> 12) in target_pages]
print(f"Stage 3 miss seeds in target pages: {len(stage3_seeds)} of {len(miss_pcs)}")

discovered = set()
for seed in stage3_seeds:
    queue = [seed]
    while queue:
        pc = queue.pop(0)
        p = pc >> 12
        if pc in discovered or p not in target_pages or (pc & 1): continue
        op = lifter.get_opcode(pc)
        if op == 0 or op == 0xffff: continue
        ins = decode_insn(pc, op)
        if 'unknown' in ins.mnemonic: continue
        name = ins.mnemonic.split()[0]
        discovered.add(pc)
        if not ins.is_branch:
            if ((pc + 2) >> 12) == p: queue.append(pc + 2)
        else:
            delay = ins.is_delay_slot
            if delay and ((pc + 2) >> 12) == p:
                discovered.add(pc + 2)
            next_after = pc + (4 if delay else 2)
            if (next_after >> 12) == p: queue.append(next_after)
            if name in ('bt', 'bf', 'bt/s', 'bf/s', 'bra', 'bsr'):
                if ins.branch_target is not None and (ins.branch_target >> 12) == p:
                    queue.append(ins.branch_target)

print(f"Total instructions discovered in target pages: {len(discovered)}")

by_page = {}
for p in sorted(discovered):
    by_page.setdefault(p >> 12, []).append(p)

# Filter out nodes already compiled in Stage 103
lifted_pages = []
cur_fn_idx = len(base_bf_list)

for page, pcs in sorted(by_page.items()):
    uncompiled = [pc for pc in pcs if not is_compiled(pc)]
    eligible_pcs = [pc for pc in uncompiled if battle_superblocks.node(lifter, pc, allow_div1=True) is not None]
    if not eligible_pcs:
        print(f"Skipping page 0x{page:05x} (0 uncompiled eligible nodes)")
        continue
    
    # Split into chunks of at most 512 nodes per superblock
    for chunk_start in range(0, len(eligible_pcs), 512):
        chunk = eligible_pcs[chunk_start : chunk_start + 512]
        counts = {pc: 1000 for pc in chunk}
        code_p, table_p, nodes_p = lifter.emit_battle_superblocks(
            sorted(chunk), 512, counts=counts, indirect_chain=True, ram_alias=True, allow_div1=True, direct_ram=True
        )
        names_p = re.findall(r"void (battle_[0-9a-f]+)\(sh3_context_t \*ctx\) \{", code_p)
        if not names_p:
            continue
        
        start_p = code_p.index('#if SH3_BATTLE_PAGE_CACHE\nstatic bool ' + names_p[0] + '_valid()')
        addition_p = code_p[start_p:code_p.rindex('}\n#undef BATTLE_COUNT')]
        
        m_arr = re.search(r'static const uint8_t battle_page_[0-9a-f]+\[2048\]=\{([^}]+)\};', table_p)
        assert m_arr, f"battle_page not found in table_p for page 0x{page:05x}"
        entries_p = [int(v.strip()) for v in m_arr.group(1).split(',') if v.strip()]
        assert len(entries_p) == 2048
        
        short_p = f"{page & 0xfff:x}"
        is_new_page = max(page_arrays.get(page, [0]*2048)) == 0
        
        lifted_pages.append({
            'page': page,
            'short_page': short_p,
            'is_new_page': is_new_page,
            'names': names_p,
            'pcs': chunk,
            'code_addition': addition_p,
            'nodes': nodes_p,
            'entries': entries_p,
            'fn_base': cur_fn_idx
        })
        cur_fn_idx += len(names_p)

total_new_functions = cur_fn_idx - len(base_bf_list)
print(f"Successfully lifted {len(lifted_pages)} superblocks across target pages.")
print(f"New functions: {total_new_functions}. Total functions: {cur_fn_idx}")
assert cur_fn_idx < 256, f"Function index overflow: {cur_fn_idx} >= 256"

# 3. Assemble new sh3_code_0.c
print("Updating sh3_code_0.c ...")
code = orig_code

all_new_nodes = set()
for lp in lifted_pages:
    all_new_nodes.update(lp['nodes'].keys())
existing_blocks = set(int(x, 16) for x in re.findall(r"block_([0-9a-fA-F]+):", code))
overlap = all_new_nodes & existing_blocks
assert len(overlap) == 0, f"Colliding block labels found: {len(overlap)}"

# Group lifted nodes by page
nodes_by_page = {}
for lp in lifted_pages:
    p = lp['page']
    nodes_by_page.setdefault(p, set()).update(lp['nodes'].keys())

new_cw_decls = []
new_pages_set = set()

for page, pcs in sorted(nodes_by_page.items()):
    short_p = f"{page & 0xfff:x}"
    sp = short_p.lstrip('c')
    is_new = max(page_arrays.get(page, [0]*2048)) == 0
    
    if is_new:
        new_pages_set.add(page)
        vals = [0] * 256
        for pc in pcs:
            slot = (pc & 4095) >> 1
            vals[slot >> 3] |= (1 << (slot & 7))
        decl = f"static const uint8_t code_words_{short_p}[256]={{{','.join(map(str, vals))}}};"
        new_cw_decls.append(decl)
    else:
        pat_cw = r'(static const uint8_t code_words_(' + short_p + '|' + sp + r')\[256\]=\{)([^}]+)(\};)'
        m_cw = re.search(pat_cw, code)
        if m_cw:
            vals = [int(x.strip()) for x in m_cw.group(3).split(',') if x.strip()]
            assert len(vals) == 256
            for pc in pcs:
                slot = (pc & 4095) >> 1
                vals[slot >> 3] |= (1 << (slot & 7))
            new_decl = m_cw.group(1) + ','.join(map(str, vals)) + m_cw.group(4)
            code = code[:m_cw.start()] + new_decl + code[m_cw.end():]

pos_words = code.index('extern const uint8_t *const sh3_battle_code_words[4096]')
code = code[:pos_words] + '\n'.join(new_cw_decls) + ('\n' if new_cw_decls else '') + code[pos_words:]

m_pages = re.search(r'(extern const uint8_t sh3_battle_code_pages\[4096\]=\{)([^}]+)(\};)', code)
assert m_pages
entries_code_pages = [x.strip() for x in m_pages.group(2).split(',')]
assert len(entries_code_pages) == 4096

m_words = re.search(r'(extern const uint8_t \*const sh3_battle_code_words\[4096\]=\{)([^}]+)(\};)', code)
assert m_words
entries_code_words = [x.strip() for x in m_words.group(2).split(',')]
assert len(entries_code_words) == 4096

for page in sorted(new_pages_set):
    page_idx = page & 0xfff
    short_p = f"{page & 0xfff:x}"
    entries_code_pages[page_idx] = '1'
    entries_code_words[page_idx] = f"code_words_{short_p}"

code = code[:m_pages.start(2)] + ','.join(entries_code_pages) + code[m_pages.end(2):]
m_words = re.search(r'(extern const uint8_t \*const sh3_battle_code_words\[4096\]=\{)([^}]+)(\};)', code)
code = code[:m_words.start(2)] + ','.join(entries_code_words) + code[m_words.end(2):]

pos_undef = code.rindex('}\n#undef BATTLE_COUNT')
combined_addition = "".join(lp['code_addition'] for lp in lifted_pages)
code = code[:pos_undef] + combined_addition + code[pos_undef:]

out_code_path = dst_dir / 'sh3_code_0.c'
out_code_path.write_text(code)
print(f"Wrote {out_code_path} ({out_code_path.stat().st_size} bytes)")

# 4. Update page arrays and generate dense slices for sh3_dispatch_table.c
print("Updating page arrays and generating dense slices ...")
all_new_names = []
for lp in lifted_pages:
    all_new_names.extend(lp['names'])

for lp in lifted_pages:
    page = lp['page']
    arr = page_arrays[page]
    fn_base = lp['fn_base']
    for i, v in enumerate(lp['entries']):
        if v:
            arr[i] = v + fn_base - 1

cases_match = re.search(r"sh3_block_fn sh3_find_block\(uint32_t pc\) \{\s*switch \(pc & 0x1FFFFFFFu\) \{([^}]+default: return NULL;\s*)\}\s*\}", orig_table)
cases_block_str = cases_match.group(1).strip()

m_proto = re.search(r'(void block_[0-9a-fA-F]+\(sh3_context_t \*ctx\);.*?)sh3_block_fn sh3_find_block', orig_table, re.DOTALL)
block_prototypes = m_proto.group(1).strip()

dense_data_decls = []
slice_entries = []
total_slice_bytes = 0

for p_idx in range(497):
    page = 0xc1d1 + p_idx
    entries = page_arrays[page]
    nonzeros = [i for i, v in enumerate(entries) if v != 0]
    if not nonzeros:
        slice_entries.append("    { 0, 0, 0 }")
    else:
        bias = nonzeros[0]
        count = nonzeros[-1] - bias + 1
        data = entries[bias : bias + count]
        total_slice_bytes += count
        short_p = f"{page & 0xfff:x}"
        arr_name = f"battle_page_{short_p}_data"
        data_str = ",".join(str(v) for v in data)
        dense_data_decls.append(f"static const uint8_t {arr_name}[{count}] = {{{data_str}}};")
        slice_entries.append(f"    {{ {bias}, {count}, {arr_name} }}")

print(f"Generated {len(dense_data_decls)} dense page slices. Total data bytes: {total_slice_bytes} ({total_slice_bytes/1024:.1f} KiB)")

all_bf_list = base_bf_list + all_new_names
battle_prototypes_str = "\n".join(f"void {fn}(sh3_context_t*);" for fn in all_bf_list if fn != '0')
dense_data_str = "\n".join(dense_data_decls)
slice_table_str = ",\n".join(slice_entries)

new_table_c = f"""/* Master Switch-Case Block Dispatcher for PS3 Static Recompiler - Stage 107 Focused Stage 3 */
#include "sh3_context.h"

#ifdef __cplusplus
extern "C" {{
#endif

{block_prototypes}

sh3_block_fn sh3_find_block(uint32_t pc) {{
    switch (pc & 0x1FFFFFFFu) {{
{cases_block_str}
    }}
}}

void sh3_init_dispatch_table(void) {{
    /* Zero BSS initialization needed for switch-case dispatcher */
}}

#ifdef __cplusplus
}}
#endif

#include "sh3_context.h"
extern "C" {{

{battle_prototypes_str}

struct battle_page_slice {{
    uint16_t bias;
    uint16_t count;
    const uint8_t *data;
}};

{dense_data_str}

static const struct battle_page_slice battle_pages[497] = {{
{slice_table_str}
}};

static const sh3_block_fn battle_functions[] = {{{','.join(all_bf_list)}}};

sh3_block_fn sh3_find_battle(uint32_t pc) {{
    unsigned page = pc >> 12;
    if ((pc & 1) || page < 0xc1d1u || page > 0xc3c1u) return 0;
    const struct battle_page_slice *p = &battle_pages[page - 0xc1d1u];
    unsigned off = (pc & 4095) >> 1;
    unsigned delta = off - p->bias;
    if (delta >= p->count) return 0;
    return battle_functions[p->data[delta]];
}}

}}
"""

out_table_path = dst_dir / 'sh3_dispatch_table.c'
out_table_path.write_text(new_table_c)
print(f"Wrote {out_table_path} ({out_table_path.stat().st_size} bytes)")

# 5. Differential Verification against Stage 103 baseline
print("Running differential verification against Stage 103 baseline ...")
base_find_battle = lambda pc: (
    0 if ((pc & 1) or (pc >> 12) < 0xc1d1 or (pc >> 12) > 0xc3c1 or (pc >> 12) - 0xc1d1 >= len(slices) or slices[(pc >> 12) - 0xc1d1][2] == '0' or ((pc & 4095) >> 1) - slices[(pc >> 12) - 0xc1d1][0] < 0 or ((pc & 4095) >> 1) - slices[(pc >> 12) - 0xc1d1][0] >= slices[(pc >> 12) - 0xc1d1][1])
    else data_arrays[slices[(pc >> 12) - 0xc1d1][2]][((pc & 4095) >> 1) - slices[(pc >> 12) - 0xc1d1][0]]
)

new_slice_map = {}
for p_idx in range(497):
    page = 0xc1d1 + p_idx
    line = slice_entries[p_idx].strip()
    m = re.match(r'\{\s*(\d+),\s*(\d+),\s*([a-zA-Z0-9_]+)\s*\}', line)
    new_slice_map[page] = (int(m.group(1)), int(m.group(2)), m.group(3))

new_data_arrays = {}
for decl in dense_data_decls:
    m = re.match(r'static const uint8_t ([a-zA-Z0-9_]+)\[(\d+)\]\s*=\s*\{([^}]+)\};', decl)
    new_data_arrays[m.group(1)] = [int(x.strip()) for x in m.group(3).split(',') if x.strip()]

def new_find_battle(pc):
    page = pc >> 12
    if (pc & 1) or page < 0xc1d1 or page > 0xc3c1: return 0
    bias, count, name = new_slice_map[page]
    if name == '0': return 0
    off = (pc & 4095) >> 1
    delta = off - bias
    if delta < 0 or delta >= count: return 0
    return new_data_arrays[name][delta]

regressions = 0
for pc in range(0x0c000000, 0x0c400000, 2):
    old_idx = base_find_battle(pc)
    if old_idx != 0:
        new_idx = new_find_battle(pc)
        if new_idx != old_idx:
            regressions += 1
            if regressions <= 5:
                print(f"Regression at 0x{pc:08x}: old={old_idx}, new={new_idx}")

assert regressions == 0, f"Found {regressions} regressions in previously mapped PCs!"
print("Zero regressions in all previously mapped PCs: 100% BIT-EXACT PASS!")

missing_in_new = 0
for node_pc in all_new_nodes:
    if new_find_battle(node_pc) == 0:
        missing_in_new += 1
        if missing_in_new <= 5:
            print(f"Newly lifted PC not mapped: 0x{node_pc:08x}")

assert missing_in_new == 0, f"Found {missing_in_new} unmapped nodes among newly lifted!"
print(f"All {len(all_new_nodes)} newly lifted nodes are 100% mapped and verified!")

manifest = {
    'stage': 107,
    'description': f'Stage 107: Focused Stage 3 ({len(lifted_pages)} superblocks, {len(all_new_nodes)} instructions, {cur_fn_idx} functions)',
    'base_functions': len(base_bf_list),
    'new_functions': total_new_functions,
    'total_functions': cur_fn_idx,
    'lifted_pages': len(lifted_pages),
    'lifted_nodes': len(all_new_nodes),
    'code_bytes': out_code_path.stat().st_size,
    'table_bytes': out_table_path.stat().st_size,
    'code_sha256': hashlib.sha256(out_code_path.read_bytes()).hexdigest(),
    'table_sha256': hashlib.sha256(out_table_path.read_bytes()).hexdigest()
}

(dst_dir / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
print("Stage 107 source generation complete!")
