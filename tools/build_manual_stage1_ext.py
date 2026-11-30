#!/usr/bin/env python3
"""Build Stage 1/3/4 Extended Static Recompiler Superblocks for ddpdfk.
Incorporate:
1. All baseline recompiler blocks from previous iterations
2. All 2,719 miss PCs from manual play telemetry (reports/bench/manual_play_diag_20261121/sh3_miss_pcs.txt)
3. Top execution hotspots from fbneo_diagnostic_summary.txt
4. Full intra-page CFG expansion and literal-pool indirect call target discovery
"""

import sys
import os
import re
import struct
from pathlib import Path
from collections import defaultdict

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
sys.path.insert(0, str(ROOT / 'tools/sh3rec'))
import sh3_lifter
import battle_superblocks

def main():
    print("=" * 70)
    print("  Generating Extended AOT Recompiler Regions for ddpdfk (Manual Play)")
    print("=" * 70)

    lifter = sh3_lifter.Sh3Lifter(
        str(ROOT / 'roms/ddpdfk/ddpdfk_program.bin'),
        str(ROOT / 'roms/ddpdfk/ddpdfk_ram_init.bin'),
        '/tmp/sh3rec_manual_opt'
    )

    # 1. Existing blocks from backup
    bak_inc = ROOT / 'build-ddpdfk-dual/spread-square-nand-stage1-ext/bak_before_manual_opt/generated_regions.inc'
    if not bak_inc.exists():
        bak_inc = ROOT / 'build-ddpdfk-dual/spread-square-nand-stage1-ext/generated_regions.inc'
    bak_content = bak_inc.read_text()
    existing_blocks = set(int(x, 16) for x in re.findall(r'block_([0-9a-f]+):', bak_content))
    print(f"Loaded {len(existing_blocks)} existing recompiler blocks from {bak_inc.name}")

    # 2. Miss PCs from manual play diagnostics (Round 1 + Round 2)
    miss_pcs = set()
    for diag_file in [
        ROOT / 'reports/bench/manual_play_diag_20261121/sh3_miss_pcs.txt',
        ROOT / 'reports/bench/manual_play_diag_20261121_round2/sh3_miss_pcs.txt'
    ]:
        if diag_file.exists():
            cnt = 0
            for line in diag_file.read_text().splitlines():
                line = line.strip()
                if line.startswith('0x'):
                    miss_pcs.add(int(line, 16))
                    cnt += 1
            print(f"Loaded {cnt} miss PCs from {diag_file.name}")
    print(f"Total unique miss PCs across rounds: {len(miss_pcs)}")

    # 3. Known hotspots from interpreter trace
    hotspots = [
        0x0c21e51c, 0x0c21e51e, 0x0c1d1340, 0x0c1d1346, 0x0c1d134a, 0x0c1d134c,
        0x0c21e5a4, 0x0c21e5a6, 0x0c21e5ac, 0x0c21e5ae, 0x0c21e5a8, 0x0c21e5aa, 0x0c21e5b0,
        0x0c21e720, 0x0c21e70a, 0x0c21e712, 0x0c21e710, 0x0c21e714,
        0x0c1d794c, 0x0c1d794e, 0x0c1d7950, 0x0c1d7952,
        0x0c1d7958, 0x0c1d795a, 0x0c1d795c, 0x0c1d795e, 0x0c1d7960,
        0x0c1dc8ca, 0x0c1dfed6, 0x0c244386, 0x0c244384, 0x0c244382, 0x0c21eb7a
    ]

    # Combine seeds
    seeds = existing_blocks | miss_pcs | set(hotspots)
    print(f"Total initial seeds: {len(seeds)}")

    ram_bytes = (ROOT / 'roms/ddpdfk/ddpdfk_ram_init.bin').read_bytes()

    # 4. Multi-round intra-page CFG + literal pool expansion
    for iteration in range(2):
        by_page = defaultdict(set)
        for pc in seeds:
            by_page[pc >> 12].add(pc)

        expanded_nodes = {}
        for p in sorted(by_page):
            visited = set(by_page[p])
            queue = list(by_page[p])
            while queue:
                pc = queue.pop(0)
                res = battle_superblocks.node(lifter, pc, allow_div1=True)
                if res is None:
                    continue
                expanded_nodes[pc] = res
                ins, item, delay = res
                succs = []
                if item:
                    succs = [pc + 2]
                elif not ins.is_indirect:
                    succs = [ins.branch_target & 0x1fffffff]
                    if ins.mnemonic.startswith(('bt', 'bf')):
                        succs.append(pc + (4 if delay else 2))
                for succ in succs:
                    if (succ >> 12) == p and succ not in visited:
                        n = battle_superblocks.node(lifter, succ, allow_div1=True)
                        if n is not None:
                            visited.add(succ)
                            queue.append(succ)
                            expanded_nodes[succ] = n

        # Scan literal pools of expanded nodes for function pointers
        pool_targets = set()
        for pc in expanded_nodes:
            op = lifter.get_opcode(pc)
            if (op & 0xf000) == 0xd000:
                disp = (op & 0xff) * 4
                pool_addr = ((pc + 4) & ~3) + disp
                if 0x0c000000 <= pool_addr < 0x0c000000 + len(ram_bytes) - 4:
                    offset = pool_addr - 0x0c000000
                    val = struct.unpack('>I', ram_bytes[offset:offset+4])[0]
                    if 0x0c000000 <= val < 0x0d000000 and not (val & 1):
                        res = battle_superblocks.node(lifter, val, allow_div1=True)
                        if res is not None:
                            pool_targets.add(val)

        new_targets = pool_targets - seeds
        print(f"Iteration {iteration + 1}: expanded nodes={len(expanded_nodes)}, new pool targets={len(new_targets)}")
        seeds |= pool_targets

    all_pcs = sorted(expanded_nodes.keys())
    print(f"Total eligible superblocks to lift: {len(all_pcs)}")

    # 5. Build weights
    counts = {pc: 1000 for pc in all_pcs}
    hotspot_weights = {
        0x0c21e51c: 1000000, 0x0c21e51e: 1000000,
        0x0c1d794e: 1000000, 0x0c1d794c: 1000000, 0x0c1d7950: 1000000, 0x0c1d7952: 1000000,
        0x0c1d1340: 200000,  0x0c1d1346: 200000, 0x0c1d134a: 200000, 0x0c1d134c: 200000,
        0x0c1d7958: 200000,  0x0c1d795a: 200000, 0x0c1d795c: 200000, 0x0c1d795e: 200000, 0x0c1d7960: 200000,
        0x0c21e5a4: 50000,   0x0c21e5a6: 50000,  0x0c21e5ac: 50000,  0x0c21e5ae: 50000,
        0x0c21e5a8: 50000,   0x0c21e5aa: 50000,  0x0c21e5b0: 50000,  0x0c21e720: 50000,
        0x0c21e70a: 50000,   0x0c21e712: 50000,  0x0c21e710: 50000,  0x0c21e714: 50000,
        0x0c1dc8ca: 50000,   0x0c1dfed6: 50000,  0x0c244386: 50000,  0x0c244384: 50000,
        0x0c244382: 50000,   0x0c21eb7a: 50000
    }
    counts.update(hotspot_weights)

    # 6. Lift and emit C code
    print("Emitting battle superblocks (group_size=512)...")
    code, table, nodes = lifter.emit_battle_superblocks(
        all_pcs, 512, counts=counts, exit_profile='', indirect_chain=True, ram_alias=True, allow_div1=True, direct_ram=True, func_prefix="spread_battle_"
    )

    print(f"Emitted code: {len(code):,} bytes, table: {len(table):,} bytes, nodes: {len(nodes):,}")

    # 7. Post-process code for extern globals
    code = re.sub(
        r'extern const uint8_t sh3_battle_code_pages\[4096\]=\{[^}]+\};',
        'extern const uint8_t sh3_battle_code_pages[4096];',
        code
    )
    code = re.sub(
        r'uint64_t sh3_battle_code_epoch=1;',
        'extern uint64_t sh3_battle_code_epoch;',
        code
    )
    code = re.sub(
        r'extern const uint8_t \*const sh3_battle_code_words\[4096\]=\{[^}]+\};',
        'extern const uint8_t *const sh3_battle_code_words[4096];',
        code
    )

    table_modified = table.replace('sh3_find_battle', 'sh3_find_spread_battle')
    full_region = '#include "generated_regions.inc"\n' + table_modified

    # 8. Write output files
    out_dir = ROOT / 'build-ddpdfk-dual/spread-square-nand-stage1-ext'
    out_inc = out_dir / 'generated_regions.inc'
    out_reg = out_dir / 'region.cpp'

    out_inc.write_text(code)
    out_reg.write_text(full_region)
    print(f"Successfully wrote {out_inc.name} ({out_inc.stat().st_size:,} bytes)")
    print(f"Successfully wrote {out_reg.name} ({out_reg.stat().st_size:,} bytes)")
    print("=" * 70)

if __name__ == '__main__':
    main()
