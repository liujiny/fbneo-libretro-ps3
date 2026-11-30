#!/usr/bin/env python3
"""Instrument emitted instructions, not guest cycle charges, for diagnostic builds.

Preserve canonical validated C. Closed-loop back-edge BRA has no emitted comment
in the legacy lifter: count it immediately before its delay slot. No ROM data
is embedded. FPS from this build is NOT a release performance measurement.
"""
import pathlib
import re
import sys

out = pathlib.Path(sys.argv[1])
path = out / 'sh3_code_0.c'
text = path.read_text()
assert '/* emitted instruction counters */' not in text
text = '/* emitted instruction counters */\n#include "sh3_battle_profile.h"\n' + text
pieces = re.split(r'(?=/\* Block 0x)', text)
for i, piece in enumerate(pieces):
    if '/* Loop exit:' in piece:
        marker = '    /* Delay slot:'
        assert piece.count(marker) == 1, 'audit missing closed-loop back edge'
        piece = piece.replace(marker, '    if (sh3_battle_active) ++sh3_battle_insns; /* back-edge BRA */\n'+marker)
    piece = re.sub(r'(^\s*/\* (?:(?:Loop exit|Delay slot|Branch): )?[0-9a-f]{8}: [^\n]*\*/\n)',
                   r'\1    if (sh3_battle_active) ++sh3_battle_insns;\n', piece, flags=re.M)
    pieces[i] = piece
path.write_text(''.join(pieces))
