#!/usr/bin/env python3
"""Emit exact-budget straight-line chains from the validated generated C.

Preserve every intermediate context commit, MMIO observation, and exact entry.
Compiler optimisation can remove redundant copies where alias rules permit it.
An active runtime disable range disables chaining altogether.
Experimental: compile sh4.cpp with SH3_STATIC_CHAINS=1 when linking this output.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
CHAINS = [list(range(0x0c3c0d00, 0x0c3c0d1a, 2)),
          [0x0c3c0d28, 0x0c3c0d2a, 0x0c3c0d2c, 0x0c3c0d2e],
          [0x0c3c0ea8, 0x0c3c0eaa, 0x0c3c0eac],
          [0x0c3c0eb0, 0x0c3c0eb2]]


def body(source, pc):
    signature = 'void block_%08x(sh3_context_t *ctx) {' % pc
    start = source.index(signature) + len(signature)
    depth, end = 1, start
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end-1]


def emit(source):
    result = '\n#ifdef __cplusplus\nextern "C" {\n#endif\n'
    result += 'extern int sh3_static_chain_enabled;\n'
    for chain in CHAINS:
        result += 'void chain_%08x(sh3_context_t *ctx) {\n' % chain[0]
        result += ' if (!sh3_static_chain_enabled) { block_%08x(ctx); return; }\n' % chain[0]
        for i, pc in enumerate(chain):
            code = body(source, pc)
            assert 'goto ' not in code and 'exit_code' not in code
            if i + 1 < len(chain):
                targets = re.findall(r'ctx->pc = 0x([0-9a-f]+)u;', code)
                assert targets == ['%08x' % chain[i+1]], (hex(pc), targets)
                assert '/* Branch:' not in code
            result += ' {\n  ctx->exit_code = 0;\n' + code + '\n }\n'
            if i + 1 < len(chain):
                result += ' if (ctx->cycles <= 0) return;\n'
        result += '}\n'
    result += '#ifdef __cplusplus\n}\n#endif\n'
    return result


if __name__ == '__main__':
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    source = (ROOT/'standalone/gen_hot/sh3_code_0.c').read_text()
    table = (ROOT/'standalone/gen_hot/sh3_dispatch_table.c').read_text()
    for chain in CHAINS:
        pc = chain[0]
        table = table.replace('void block_%08x(sh3_context_t *ctx);' % pc,
            'void chain_%08x(sh3_context_t *ctx);' % pc)
        table = table.replace('return block_%08x;' % pc, 'return chain_%08x;' % pc)
    (out/'sh3_code_0.c').write_text(source + emit(source))
    (out/'sh3_dispatch_table.c').write_text(table)
    print('Generated 4 chains, 22 original blocks; all exact entry PCs retained')
