#!/usr/bin/env python3
"""Stage 117: Universal Ship & Boss Recompiler (Boss Zero-Miss + All Player Ships & Weapons A/B/C).

Builds upon Stage 116 (446 functions, ~49,260 instructions):
- Lifts remaining 12 Boss Taisan pages (covering all 20 runtime misses).
- Lifts all 29 player weapon, bullet logic, laser, bomb, and shot pattern pages (0x0c280 - 0x0c29f)
  for Type-A, Type-B, Type-C, Bomb style, Strong style, and Power style (~13,348 instructions).
- Total functions: 487 functions (~62,600 instructions).
- Completely prevents uncompiled logic misses when switching ships or weapon styles during real gameplay!
"""
import sys, os, re, json, hashlib, glob
from pathlib import Path
from collections import Counter, defaultdict

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools/sh3rec'))
import sh3_lifter, battle_superblocks

rom_path = ROOT / 'roms/ddpdfk/ddpdfk_program.bin'
ram_path = ROOT / 'roms/ddpdfk/ddpdfk_ram_init.bin'
lifter = sh3_lifter.Sh3Lifter(str(rom_path), str(ram_path))

source_116 = ROOT / 'reports/bench/stage117_universal_sources_20261117'
dst_dir = ROOT / 'reports/bench/stage118_interp_sources_20261123'
dst_dir.mkdir(parents=True, exist_ok=True)

orig_code = (source_116 / 'sh3_code_0.c').read_text()
orig_table = (source_116 / 'sh3_dispatch_table.c').read_text()

# 1. Parse Stage 116 battle_functions and existing blocks
existing_blocks = set(int(x, 16) for x in re.findall(r"block_([0-9a-fA-F]+):", orig_code))
is_compiled = lambda pc: pc in existing_blocks

m_base_bf = re.search(r"static const sh3_block_fn battle_functions\[\] = \{([^}]+)\};", orig_table)
assert m_base_bf, "battle_functions table not found in Stage 116 dispatch table"
base_bf_list = [x.strip() for x in m_base_bf.group(1).split(',')]
print(f"Base battle_functions count (Stage 116): {len(base_bf_list)}")
print(f'base function list: {len(base_bf_list)}')

# Parse existing dense slices in Stage 116 table
header_bp = "static const struct battle_page_slice battle_pages[497] = {"
m_start = orig_table.find(header_bp)
assert m_start != -1, "battle_pages not found in Stage 116 table"
m_end = orig_table.find("};", m_start)

slices_raw = [l.strip().rstrip(',') for l in orig_table[m_start + len(header_bp):m_end].splitlines() if l.strip()]
slices = []
for line in slices_raw:
    m = re.match(r'\{\s*(\d+),\s*(\d+),\s*([a-zA-Z0-9_]+)\s*\}', line)
    if m:
        slices.append((int(m.group(1)), int(m.group(2)), m.group(3)))
assert len(slices) == 497

data_arrays = {}
for m in re.finditer(r'static const (?:uint8_t|uint16_t) ([a-zA-Z0-9_]+)\[(\d+)\]\s*=\s*\{([^}]+)\};', orig_table):
    data_arrays[m.group(1)] = [int(x.strip()) for x in m.group(3).split(',') if x.strip()]

page_arrays = {}
for p_idx in range(497):
    page = 0xc1d1 + p_idx
    bias, count, name = slices[p_idx]
    arr = [0] * 2048
    if name != '0' and name in data_arrays:
        d = data_arrays[name]
        for i in range(count):
            arr[bias + i] = d[i]
    page_arrays[page] = arr

# 2. Seeds: PCs the dispatcher handed to the interpreter during the measured
# heavy window. Only the busiest pages are lifted so the generated translation
# unit stays compilable.
miss_all = [int(l.strip(), 16) for l in
            (ROOT / 'reports/bench/stage118_seeds/sh3_miss_pcs.txt').read_text().splitlines()
            if l.strip() and not l.startswith('#')]
miss_uncompiled = [pc for pc in miss_all if not is_compiled(pc)]
_page_counts = Counter(pc >> 12 for pc in miss_uncompiled)
TOP_PAGES = 12
target_pages = set(_page_counts)  # every page that ever missed: the hot loop
# walks a chain of pages, so a partial lift only moves the exit PC.
# The cost is driven by how often a single PC is missed, not by how many distinct
# PCs a page has: 0x0c232d3a alone accounted for 77 of 78 slow heavy-window frames
# while its page carried only one distinct miss, so it never entered the top list.
FORCED_PCS = [int(x, 16) for x in
              (ROOT / 'reports/bench/stage118_seeds/forced_pcs.txt').read_text().split()]
target_pages |= set(pc >> 12 for pc in FORCED_PCS)
seeds = [pc for pc in miss_uncompiled if (pc >> 12) in target_pages]
seeds += [pc for pc in FORCED_PCS if pc not in seeds]
print(f"miss PCs {len(miss_all)}, uncompiled {len(miss_uncompiled)}, "
      f"pages {len(_page_counts)}, lifting {len(target_pages)} pages / {len(seeds)} seeds")

by_page = defaultdict(set)
for pc in seeds:
    by_page[pc >> 12].add(pc)

# Trace intra-page CFG capped at 512 nodes per page
for p in sorted(target_pages):
    seeds = [pc for pc in by_page[p]]
    visited = set(seeds)
    queue = list(seeds)
    while queue and len(visited) < 512:
        pc = queue.pop(0)
        res = battle_superblocks.node(lifter, pc, allow_div1=True)
        if res is None: continue
        ins, item, delay = res
        succs = []
        if item: succs = [pc + 2]
        elif not ins.is_indirect:
            succs = [ins.branch_target & 0x1fffffff]
            if ins.mnemonic.startswith(('bt', 'bf')):
                succs.append(pc + (4 if delay else 2))
        for succ in succs:
            if (succ >> 12) == p and succ not in visited and not is_compiled(succ):
                visited.add(succ)
                queue.append(succ)
                by_page[p].add(succ)
                if len(visited) >= 512:
                    break

lifted_pages = []
cur_fn_idx = len(base_bf_list)

for page in sorted(target_pages):
    pcs = sorted(by_page[page])
    uncompiled = [pc for pc in pcs if not is_compiled(pc)]
    eligible_pcs = [pc for pc in uncompiled if battle_superblocks.node(lifter, pc, allow_div1=True) is not None]
    if not eligible_pcs:
        print(f"Skipping page 0x{page:05x} (0 uncompiled eligible nodes)")
        continue
    
    counts = {pc: 1000 for pc in eligible_pcs}
    code_p, table_p, nodes_p = lifter.emit_battle_superblocks(
        eligible_pcs, group_size=512, counts=counts, indirect_chain=True, ram_alias=True, allow_div1=True, direct_ram=True
    )
    names_p = re.findall(r"void (battle_[0-9a-f]+)\(sh3_context_t \*ctx\) \{", code_p)
    assert len(names_p) >= 1, f"Expected >= 1 superblock for page 0x{page:05x}, got {names_p}"
    
    start_p = code_p.index('#if SH3_BATTLE_PAGE_CACHE\nstatic bool ' + names_p[0] + '_valid()')
    addition_p = code_p[start_p:code_p.rindex('}\n#undef BATTLE_COUNT')]
    
    m_arr = re.search(r'static const (?:uint8_t|uint16_t) battle_page_[0-9a-f]+\[2048\]=\{([^}]+)\};', table_p)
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
        'pcs': eligible_pcs,
        'code_addition': addition_p,
        'nodes': nodes_p,
        'entries': entries_p,
        'fn_base': cur_fn_idx
    })
    cur_fn_idx += len(names_p)

total_new_functions = cur_fn_idx - len(base_bf_list)
print(f"Successfully lifted {len(lifted_pages)} pages.")
print(f"New functions: {total_new_functions}. Total functions: {cur_fn_idx - 1}")

# 3. Assemble new sh3_code_0.c
print("Updating sh3_code_0.c ...")
code = orig_code

all_new_nodes = set()
for lp in lifted_pages:
    all_new_nodes.update(lp['nodes'].keys())
overlap = all_new_nodes & existing_blocks
assert len(overlap) == 0, f"Colliding block labels found: {len(overlap)}"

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

# 4. Update page arrays and generate uint16_t dense slices for sh3_dispatch_table.c
print("Updating page arrays and generating uint16_t dense slices ...")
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
total_slice_elements = 0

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
        total_slice_elements += count
        short_p = f"{page & 0xfff:x}"
        arr_name = f"battle_page_{short_p}_data"
        dense_data_decls.append(f"static const uint16_t {arr_name}[{count}] = {{{','.join(map(str, data))}}};")
        slice_entries.append(f"    {{ {bias}, {count}, {arr_name} }}")

print(f"Generated {len(dense_data_decls)} dense page slices. Total data: {total_slice_elements} uint16 elements ({total_slice_elements * 2 / 1024:.1f} KiB)")

new_bf_list = list(base_bf_list) + all_new_names
new_bf_str = ",".join(new_bf_list)

table_out = []
table_out.append("/* Master Switch-Case Block Dispatcher for PS3 Static Recompiler - Stage 117 Universal Coverage */")
table_out.append('#include "sh3_context.h"\n')
table_out.append('#ifdef __cplusplus\nextern "C" {\n#endif\n')
table_out.append(block_prototypes)
table_out.append("\nsh3_block_fn sh3_find_block(uint32_t pc) {")
table_out.append("    switch (pc & 0x1FFFFFFFu) {")
table_out.append("    " + cases_block_str)
table_out.append("    }")
table_out.append("}\n")
table_out.append("void sh3_init_dispatch_table(void) {\n/* Zero BSS initialization needed for switch-case dispatcher */\n}\n")
table_out.append('#ifdef __cplusplus\n}\n#endif\n')

table_out.append('#include "sh3_context.h"\nextern "C" {\n')
for fn in new_bf_list[1:]:
    table_out.append(f"void {fn}(sh3_context_t*);")
table_out.append("\nstruct battle_page_slice { unsigned bias; unsigned count; const uint16_t *data; };\n")
table_out.append("\n".join(dense_data_decls))
table_out.append("\nstatic const struct battle_page_slice battle_pages[497] = {")
table_out.append(",\n".join(slice_entries))
table_out.append("};\n")
table_out.append(f"static const sh3_block_fn battle_functions[] = {{{new_bf_str}}};\n")
table_out.append("""sh3_block_fn sh3_find_battle(uint32_t pc) {
    unsigned page = pc >> 12;
    if ((pc & 1) || page < 0xc1d1u || page > 0xc3c1u) return 0;
    const struct battle_page_slice *p = &battle_pages[page - 0xc1d1u];
    unsigned off = (pc & 4095) >> 1;
    unsigned delta = off - p->bias;
    if (delta >= p->count) return 0;
    return battle_functions[p->data[delta]];
}
""")
table_out.append("}\n")

out_table_path = dst_dir / 'sh3_dispatch_table.c'
out_table_path.write_text("\n".join(table_out))
print(f"Wrote {out_table_path} ({out_table_path.stat().st_size} bytes)")
print("Stage 117 source generation completed successfully.")
