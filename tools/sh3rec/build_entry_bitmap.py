#!/usr/bin/env python3
"""Generate exact, immutable RAM-entry membership from the linked AOT table.

Two levels use one byte per 4 KiB page, then one bit per halfword for populated
pages. This caches table membership only; it never validates guest code bytes.
The copied dispatcher must be compiled alongside the generated header.

Rejected PS3 experiment (2026-11-14): identical 512 KiB arena/checkpoint,
135.973 -> 141.328 ms/frame. The production resume predicate was restored.
Raw measurements: reports/bench/ddpdfk_20261114_{211400,211812}.txt.
"""
import argparse
import pathlib
import re


def emit(table):
    entries = sorted(set(int(pc, 16) for pc in
                         re.findall(r'case 0x([0-9a-fA-F]+)u?: return block_', table)))
    assert entries, 'No exact block entries found'
    ram = [pc-0x0c000000 for pc in entries if 0x0c000000 <= pc < 0x0d000000]
    assert all(not pc & 1 for pc in ram), 'Odd block entries are not supported'
    pages = sorted(set(pc >> 12 for pc in ram))
    assert len(pages) < 256
    page_ids = {page: i+1 for i, page in enumerate(pages)}
    index = [page_ids.get(page, 0) for page in range(4096)]
    bits = [0] * ((len(pages)+1)*256)
    for pc in ram:
        slot = page_ids[pc >> 12]*256 + ((pc & 4095) >> 4)
        bits[slot] |= 1 << ((pc >> 1) & 7)

    def array(name, data):
        return ('static const unsigned char %s[%d] = {\n' % (name, len(data)) +
                '\n'.join('    '+','.join(str(n) for n in data[i:i+32])+','
                          for i in range(0, len(data), 32))+'\n};\n')

    text = '''/* Generated from exact dispatcher entries; rebuild with that dispatcher. */
#ifndef SH3_STATIC_ENTRY_BITMAP_H
#define SH3_STATIC_ENTRY_BITMAP_H
'''
    text += array('sh3_static_entry_pages', index)
    text += array('sh3_static_entry_bits', bits)
    text += '''static inline bool sh3_static_ram_entry(uint32_t offset)
{
    if (offset & 1u) return false;
    const unsigned page = sh3_static_entry_pages[offset >> 12];
    return (sh3_static_entry_bits[(page << 8) + ((offset & 4095u) >> 4)]
            & (1u << ((offset >> 1) & 7))) != 0;
}
#endif
'''
    return text, entries, len(index)+len(bits)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dispatcher', type=pathlib.Path)
    ap.add_argument('out', type=pathlib.Path)
    args = ap.parse_args()
    table = args.dispatcher.read_text()
    header, entries, size = emit(table)
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out/'sh3_static_entry_bitmap.h').write_text(header)
    (args.out/'sh3_dispatch_table.c').write_text(table)
    print('Exact entries=%d metadata_bytes=%d' % (len(entries), size))


if __name__ == '__main__':
    main()
