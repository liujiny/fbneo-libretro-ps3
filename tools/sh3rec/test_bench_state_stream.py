#!/usr/bin/env python3
"""Real checkpoint IO: roundtrip, partial IO, corruption, layout and atomic save."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <vector>
typedef uint32_t UINT32;
typedef int32_t INT32;
#define __cdecl
#define ACB_FULLSCAN 15
#define ACB_READ 16
#define ACB_WRITE 32
#define DRV_NAME 0
struct BurnArea { void *Data; UINT32 nLen; INT32 nAddress; char *szName; };
static INT32 prior(BurnArea*) { return 0; }
static INT32 (*BurnAcb)(BurnArea*)=prior;
static UINT32 nBurnVer=0x10003,nCurrentFrame=2600;
static char game[32]="ddpdfk";
static const char *BurnDrvGetTextA(int) { return game; }
static unsigned pal,write_scans;
static void BurnRecalcPal() { ++pal; }
static unsigned char ram[259];
static uint16_t vram[2048];
static unsigned ram_len=sizeof(ram);
static int BurnAreaScan(int action, int*) {
    if(action&ACB_WRITE) ++write_scans;
    BurnArea a={ram,ram_len,0,(char*)"All RAM"}; BurnAcb(&a);
    for(unsigned i=0;i<128;i++) { BurnArea b={vram+i*16,32,0,(char*)"epic12 slab"}; BurnAcb(&b); }
    return 0;
}
static bool fail_write;
static ssize_t short_write(int fd,const void *data,size_t size) {
    if(fail_write) { errno=EIO; return -1; }
    return ::write(fd,data,size>17?17:size);
}
static ssize_t short_read(int fd,void *data,size_t size) {
    return ::read(fd,data,size>23?23:size);
}
static int ps3_rename(const char *from,const char *to) {
    if(access(to,F_OK)==0) { errno=EEXIST; return -1; }
    return ::rename(from,to);
}
static size_t test_fwrite(const void *p,size_t n,size_t count,FILE *f) {
 if(fail_write) { errno=ENOSPC; return 0; }
 return ::fwrite(p,n,count,f);
}
#define fwrite test_fwrite
#define write short_write
#define read short_read
#define rename ps3_rename
#include "ps3_bench_state_stream.h"
#undef fwrite
#undef write
#undef read
#undef rename
static std::vector<unsigned char> file(const char *p) {
    FILE *f=fopen(p,"rb"); fseek(f,0,SEEK_END); long n=ftell(f); rewind(f);
    std::vector<unsigned char> b(n);
    if(fread(&b[0],1,n,f)!=(size_t)n) abort();
    fclose(f); return b;
}
static void put(const char *p,const std::vector<unsigned char>& b) {
    FILE *f=fopen(p,"wb"); fwrite(&b[0],1,b.size(),f); fclose(f);
}
static bool unchanged() {
    for(unsigned i=0;i<sizeof(ram);i++) if(ram[i]!=0x55) return false;
    for(unsigned i=0;i<2048;i++) if(vram[i]!=0x5555) return false;
    return nCurrentFrame==0 && write_scans==0 && BurnAcb==prior;
}
int main(int argc,char**argv) {
    const char *path=argv[1];
    for(unsigned i=0;i<sizeof(ram);i++) ram[i]=i*7;
    for(unsigned i=0;i<2048;i++) vram[i]=i*13;
    if(!ps3_bench_stream_save(path) || BurnAcb!=prior) return 1;
    if(!ps3_bench_stream_save(path) || BurnAcb!=prior) return 11;
    std::vector<unsigned char> good=file(path);
    if(memcmp(&good[0],"CV1KSTA3",8)) return 12;
    memset(ram,0x55,sizeof(ram)); memset(vram,0x55,sizeof(vram)); nCurrentFrame=0;
    if(!ps3_bench_stream_load(path) || nCurrentFrame!=2600 || pal!=1 || BurnAcb!=prior) return 2;
    for(unsigned i=0;i<sizeof(ram);i++) if(ram[i]!=(unsigned char)(i*7)) return 3;
    for(unsigned i=0;i<2048;i++) if(vram[i]!=(uint16_t)(i*13)) return 4;
    memset(ram,0x55,sizeof(ram)); memset(vram,0x55,sizeof(vram)); nCurrentFrame=0; write_scans=0;
    std::vector<unsigned char> bad=good; bad.back()^=1; put(path,bad);
    if(ps3_bench_stream_load(path)) return 5;
    memset(ram,0x55,sizeof(ram)); memset(vram,0x55,sizeof(vram)); nCurrentFrame=0; write_scans=0;
    bad=good; bad.resize(good.size()-1); put(path,bad);
    if(ps3_bench_stream_load(path) || !unchanged()) return 6;
    put(path,good); ram_len--;
    if(ps3_bench_stream_load(path)) return 7;
    memset(ram,0x55,sizeof(ram)); memset(vram,0x55,sizeof(vram)); nCurrentFrame=0; write_scans=0;
    ram_len++; strcpy(game,"other");
    if(ps3_bench_stream_load(path) || !unchanged()) return 8;
    strcpy(game,"ddpdfk"); ++nBurnVer;
    if(ps3_bench_stream_load(path) || !unchanged()) return 9;
    --nBurnVer;
    put(path,good);
    std::vector<unsigned char> legacy=good;
    memcpy(&legacy[0],"CV1KBST1",8); put(path,legacy);
    if(!ps3_bench_stream_load(path)) return 13;
    for(unsigned i=0;i<2048;i++) if(vram[i]!=(uint16_t)(i*13)) return 14;
    FILE *old=fopen(path,"wb"); Ps3BenchStateHeader h;
    memset(&h,0,sizeof(h)); memcpy(h.magic,"CV1KSTA2",8); h.version=nBurnVer;
    strcpy(h.game,game); h.frame=1401; fwrite(&h,1,sizeof(h),old);
    if(!ps3_state_scan(old,0,NULL,1)) return 15;
    h.areas=ps3_state_io.areas; h.bytes=ps3_state_io.bytes; h.checksum=ps3_state_io.checksum;
    rewind(old); fwrite(&h,1,sizeof(h),old); fclose(old);
    if(!ps3_bench_stream_load(path) || nCurrentFrame!=1401) return 16;
    for(unsigned i=0;i<2048;i++) if(vram[i]) return 17;
    put(path,good); fail_write=true;
    if(ps3_bench_stream_save(path) || file(path)!=good || BurnAcb!=prior) return 10;
    puts("PASS STA3 128-slab roundtrip, BST1/STA2 compatibility, corruption/truncation/layout/game/version rejection, failed save preserves previous file");
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='ps3-stream-state-') as tmp:
    for mode, flags in (('optimized',['-O2']),('sanitized',['-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all'])):
        exe=str(Path(tmp)/mode)
        subprocess.run(['c++','-std=gnu++98',*flags,'-I'+str(root/'src/burner/libretro'),'-I'+str(root/'src/burner/libretro/libretro-common/include'),
                        '-x','c++','-','-o',exe],input=source,text=True,check=True)
        subprocess.run([exe,str(Path(tmp)/'checkpoint.bin')],check=True,timeout=30)
