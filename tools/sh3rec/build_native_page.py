#!/usr/bin/env python3
"""Specialize sampled PCs using the production decoder as the mapping oracle.

This AOT selector uses the original instruction helpers and checks the fetched
opcode before taking a specialization. Modified code and unlisted PCs retain
the original decoder. It does not change memory, IRQ, timer or delay handling.

Rejected PS3 experiment (2026-11-14): identical 512 KiB arena/checkpoint,
135.973 -> 149.619 ms/frame. The production call sites were removed.
Raw measurements: reports/bench/ddpdfk_20261114_{211400,211500}.txt.
"""
import argparse
import pathlib
import re
import subprocess
import tempfile
from test_static_timer_handoff import ROOT, source, function
from sh3_lifter import Sh3Lifter


def decoder_oracle():
    subnames = {'execute_one_0000', 'execute_one_4000'}
    decoder = '\n'.join(function(source, 'static inline void '+n+'(')
                        for n in sorted(subnames))
    decoder += function(source, 'static inline void execute_one(')
    names = sorted(set(re.findall(r'\b([A-Za-z_][A-Za-z_0-9]*)\(opcode\)', decoder)) - subnames)
    oracle = '#include <stdio.h>\ntypedef unsigned short UINT16;\nstatic int selected;\n'
    oracle += '\n'.join('static void %s(UINT16) { selected=%d; }' % (n,i)
                        for i,n in enumerate(names))
    oracle += '\n'+decoder+'\nint main(){for(unsigned op=0;op<65536;op++){selected=-1;execute_one(op);printf("%d\\n",selected);}}'
    with tempfile.TemporaryDirectory(prefix='sh3-decoder-oracle-') as temp:
        exe = str(pathlib.Path(temp)/'oracle')
        subprocess.run(['c++','-O2','-x','c++','-','-o',exe],input=oracle,text=True,check=True)
        values = list(map(int,subprocess.check_output([exe],text=True).splitlines()))
    assert len(values) == 65536
    return [names[i] if i >= 0 else None for i in values], names, decoder


def emit(profile, limit):
    mapping, names, decoder = decoder_oracle()
    rows = sorted(((int(count),int(pc,16)) for pc,count in
                   re.findall(r'^pc ([0-9a-f]+) (\d+)$',profile,re.M)), reverse=True)[:limit]
    with tempfile.TemporaryDirectory(prefix='sh3-page-image-') as temp:
        lifter = Sh3Lifter(str(ROOT/'roms/ddpdfk/ddpdfk_program.bin'),
                          str(ROOT/'roms/ddpdfk/ddpdfk_ram_init.bin'),temp)
        entries = [(pc,lifter.get_opcode(pc),mapping[lifter.get_opcode(pc)],count)
                   for count,pc in rows if mapping[lifter.get_opcode(pc)]]
    result = '''/* Experimental AOT PC specializations; generated from observed addresses. */
#ifndef SH3_NATIVE_PAGE_GENERATED_H
#define SH3_NATIVE_PAGE_GENERATED_H
static inline void sh3_execute_native_page(UINT32 pc, UINT16 opcode)
{
    switch (pc & 0x1fffffffu) {
'''
    for pc, op, helper, count in sorted(entries):
        result += '    case 0x%08xu: if (opcode == 0x%04xu) { %s(0x%04xu); return; } break;\n' % (pc,op,helper,op)
    result += '    }\n    execute_one(opcode);\n}\n#endif\n'
    return result, entries, names, decoder


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('profile',type=pathlib.Path)
    ap.add_argument('out',type=pathlib.Path)
    ap.add_argument('--limit',type=int,default=256)
    args=ap.parse_args()
    text, entries, _, _ = emit(args.profile.read_text(),args.limit)
    args.out.mkdir(parents=True,exist_ok=True)
    (args.out/'sh3_native_page_generated.h').write_text(text)
    print('Specialized PCs:',len(entries),'represented samples:',sum(e[3] for e in entries))


if __name__ == '__main__':
    main()
