#!/usr/bin/env python3
"""Compare the production hot selector and general decoder over all opcodes.
Actual selected instruction helpers; modeled device/memory callbacks. Not FPS.
"""
import pathlib
import re
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[2]
cpu = root/'src/cpu/sh4'
text = (cpu/'sh4.cpp').read_text()
hot = (cpu/'sh3_interpreter_hot.h').read_text()


def extract(name):
    match = re.search(r'static inline void '+re.escape(name)+r'\(const UINT16 opcode\)\s*\{',text)
    assert match, name
    end, depth = match.end(), 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[match.start():end]


names = set(re.findall(r'\b([A-Z][A-Z0-9]*)\(opcode\)',hot))
subnames = {'execute_one_0000', 'execute_one_4000'}
subdecoders = '\n'.join(extract(n) for n in sorted(subnames))
generic = extract('execute_one')
calls = set(re.findall(r'\b([A-Za-z_][A-Za-z_0-9]*)\(opcode\)',generic+subdecoders))
stubs = '\n'.join('static void %s(UINT16 opcode){other_handler(%d,opcode);}'%(name,i+1)
                  for i,name in enumerate(sorted(calls-names-subnames)))
generic = generic.replace('{','{ ++generic_calls;',1)
body = r'''
int main() {
    unsigned cases=0, bypassed=0;
    for(unsigned op=0;op<65536;op++) for(unsigned variant=0;variant<8;variant++) {
        TestState initial=initial_state(variant,op);
        state=initial; generic_calls=0; execute_one((UINT16)op);
        TestState expected=state;
        if(generic_calls!=1) return 2;
        state=initial; generic_calls=0; sh3_execute_hot_fallback((UINT16)op);
        if(memcmp(&state,&expected,sizeof(state)) || generic_calls>1) {
            fprintf(stderr,"FAIL op=%04x variant=%u\n",op,variant); return 1;
        }
        bypassed+=generic_calls==0; ++cases;
    }
    printf("PASS %u opcode/state cases; %u bypass general decoding\n",cases,bypassed);
}
'''
source = '#define SH3_HOT_FALLBACK_TEST 1\n#include "hot_fallback_fixture.h"\n'
source += stubs+'\n'+'\n'.join(extract(n) for n in sorted(names))+'\n'+subdecoders+'\n'+generic
source += '\n#include "sh3_interpreter_hot.h"\n'+body
with tempfile.TemporaryDirectory(prefix='sh3-hot-fallback-') as temp:
    for mode,flags in (
        ('optimized',['-O3']),
        ('sanitized',['-O1','-g','-fsanitize=address,undefined',
                      '-fno-sanitize=shift-base','-fno-sanitize-recover=all']),
    ):
        exe = str(pathlib.Path(temp)/mode)
        subprocess.run(['c++','-std=c++11',*flags,'-I'+str(root/'tools/sh3rec'),
                        '-I'+str(cpu),'-x','c++','-','-o',exe],
                       input=source,text=True,check=True)
        subprocess.run([exe],check=True,timeout=60)
print('Scope: actual production helpers, modeled callbacks; legacy signed shift-base excluded from sanitizer')
