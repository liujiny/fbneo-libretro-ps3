#!/usr/bin/env bash
# Build one isolated CV1000 static-recompiler probe image.
#
#   tools/build_ps3_sh3rec_probe.sh <tag> [extra -D flags...]
#
# Produces build-cellsdk-sh3rec-<tag>/rel.self. The base archive is never
# modified in place: each tag gets its own copy, because objects written inside
# the SDK container are root-owned and cannot be replaced from the host.
set -eo pipefail

if [ $# -lt 1 ]; then
    echo "usage: $0 <tag> [extra -D flags...]" >&2
    exit 2
fi

TAG="$1"; shift
ROOT="/home/humor/src/fbneo-libretro-ps3"
cd "$ROOT"

OUT="build-cellsdk-sh3rec-$TAG"
SDK="$ROOT/.cellsdk-4.75-full/4.75/cell"
IMAGE="cellsdk-4.75-wine:bookworm"
WINE="/usr/lib/wine/wine"
PPU="$WINE /usr/local/cell/host-win32/ppu/bin"

echo "=== $OUT ==="
rm -rf "$OUT"
mkdir -p "$OUT"
export OUT

EXTRA="$*"
export DEF="-D__PS3__ -D__LIBRETRO__ -DWORDS_BIGENDIAN -DSH3_STATIC_REC=1 -DSH3_PPC_DRC_TEST=1 \
-DSH3_PPC_CACHE_BYTES=(1*1024*1024) -DSALVIA_CV1K_STAMP_PROBE=1 \
-DFRONTEND_SUPPORTS_RGB565=1 -DFBNEO_DEFAULT_AUDIO_RATE=44100 \
-DPS3_MEMORY_DIAGNOSTIC=1 -DPS3_MEMORY_POOL_SIZE_MB=8 -DPS3_NATIVE_MEMORY=1 \
-DPS3_PGM_MASK_FILE_CACHE=1 -DPS3_PGM_COLOR_FILE_CACHE=1 $EXTRA"

./tools/ps3_parallel_cc.sh \
  src/cpu/sh4/sh4.cpp:sh4.o \
  src/burn/devices/epic12.cpp:epic12.o \
  src/burn/drv/cave/d_cv1k.cpp:d_cv1k.o \
  src/burn/snd/ymz770.cpp:ymz770.o \
  src/burn/ps3_memory_pool.c:ps3_memory_pool.o \
  src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o \
  src/burner/libretro/libretro.cpp:libretro.o \
  src/burner/libretro/ps3_wrap_main.c:ps3_wrap_main.o \
  standalone/runtime/cv1k_runtime.c:cv1k_runtime.o \
  standalone/runtime/sh3_interpret.c:sh3_interpret.o \
  standalone/gen_hot/sh3_dispatch_table.c:sh3_dispatch_table.o \
  standalone/gen_hot/sh3_code_0.c:sh3_code_0.o

cp build-cellsdk-release/a.a "$OUT/a.a"

docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$ROOT/$OUT:/b" -w /b "$IMAGE" \
  sh -c "$PPU/ppu-lv2-ar.exe r a.a epic12.o sh4.o d_cv1k.o ymz770.o ps3_benchmark.o libretro.o ps3_memory_pool.o \
  ps3_wrap_main.o cv1k_runtime.o sh3_interpret.o sh3_dispatch_table.o sh3_code_0.o"

docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$ROOT:/work" \
  -v "$HOME/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc:/frontend_objs:ro" \
  -w /work "$IMAGE" \
  $PPU/ppu-lv2-g++.exe -oformat=elf /frontend_objs/griffin/griffin.ppu.o \
  /frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o \
  /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o \
  /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o \
  -Wl,--wrap=cellGameBootCheck -Wl,--wrap=cellGameContentPermit -Wl,--wrap=main \
  -L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc \
  "$OUT/a.a" -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm -lio_stub -lfs_stub \
  -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub -lsysutil_np_stub \
  -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub -lnetctl_stub -lpthread \
  -o "$OUT/rel.elf"

docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$ROOT/$OUT:/b" -w /b "$IMAGE" \
  $WINE /usr/local/cell/host-win32/bin/make_fself_npdrm.exe rel.elf rel.self

ls -lh "$OUT/rel.self"
sha256sum "$OUT/rel.self"
