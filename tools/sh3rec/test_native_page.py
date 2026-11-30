#!/usr/bin/env python3
"""Verify AOT helper/argument selection, modified opcodes and PC aliases.

Instruction bodies are deliberately observed as calls here: the optimization
must call exactly the same production helper with exactly the fetched opcode.
"""
import pathlib
import subprocess
import tempfile
from build_native_page import ROOT, emit

profile=(ROOT/'reports/bench/ddpdfk_20261114_210044_profile.txt').read_text()
header, entries, names, decoder=emit(profile,256)
code='''#include <stdint.h>
#include <stdio.h>
typedef uint32_t UINT32; typedef uint16_t UINT16;
static unsigned selected,argument,calls;
'''
code+='\n'.join('static void %s(UINT16 op){selected=%d;argument=op;++calls;}'%(n,i+1)
                for i,n in enumerate(names))
code+='\n'+decoder+'\n'+header
code+='\nstatic const unsigned pcs[]={'+','.join(hex(pc) for pc,_,_,_ in entries)+',0xc123456};\n'
code+=r'''
int main() {
 unsigned cases=0;
 for(unsigned i=0;i<sizeof(pcs)/sizeof(pcs[0]);i++)for(unsigned op=0;op<65536;op++) {
  selected=argument=calls=0;execute_one(op);
  unsigned want=selected,arg=argument,count=calls;
  for(unsigned alias=0;alias<3;alias++) {
   selected=argument=calls=0;
   sh3_execute_native_page(pcs[i]|(alias==1?0x80000000u:alias==2?0xa0000000u:0),op);
   if(selected!=want || argument!=arg || calls!=count) {
    fprintf(stderr,"FAIL pc=%08x opcode=%04x alias=%u\n",pcs[i],op,alias);return 1;
   }
   ++cases;
  }
 }
 printf("PASS %u helper/argument comparisons, including every opcode mutation and three PC aliases\n",cases);
}
'''
with tempfile.TemporaryDirectory(prefix='sh3-native-page-') as temp:
    exe=str(pathlib.Path(temp)/'test')
    subprocess.run(['c++','-O2','-std=gnu++98','-x','c++','-','-o',exe],
                   input=code,text=True,check=True)
    subprocess.run([exe],check=True,timeout=30)
