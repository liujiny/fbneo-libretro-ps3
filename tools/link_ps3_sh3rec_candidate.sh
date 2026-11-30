#!/usr/bin/env bash
set -euo pipefail
cd /home/humor/src/fbneo-libretro-ps3
candidate_dir="$1"
test -f "$candidate_dir/sh4.o"
test -f "$candidate_dir/sh3_dispatch_table.o"
rm -f "$candidate_dir/a.a"
cp build-cellsdk-sh3rec/a.a "$candidate_dir/a.a"
docker run --rm -i \
 -v "$PWD/.cellsdk-4.75-full/4.75/cell:/usr/local/cell:ro" \
 -v "$PWD:/work" \
 -v /home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc:/frontend_objs:ro \
 -w /work cellsdk-4.75-wine:bookworm bash -s -- "$candidate_dir" <<'BUILD'
set -euo pipefail
out="$1"
wine=/usr/lib/wine/wine
ppu=/usr/local/cell/host-win32/ppu/bin
$wine "$ppu/ppu-lv2-ar.exe" r "$out/a.a" "$out/sh4.o" "$out/sh3_dispatch_table.o"
if test -f "$out/cv1k_runtime.o"; then
 $wine "$ppu/ppu-lv2-ar.exe" r "$out/a.a" "$out/cv1k_runtime.o"
fi
if test -f "$out/sh3_code_0.o"; then
 $wine "$ppu/ppu-lv2-ar.exe" r "$out/a.a" "$out/sh3_code_0.o"
fi
for obj in libretro.o ps3_benchmark.o epic12.o d_cv1k.o serflash.o retro_memory.o; do
 if test -f "$out/$obj"; then
  $wine "$ppu/ppu-lv2-ar.exe" r "$out/a.a" "$out/$obj"
 fi
done
wrap_flags="-Wl,--wrap=cellGameBootCheck -Wl,--wrap=cellGameContentPermit -Wl,--wrap=main -Wl,--wrap=content_save_state -Wl,--wrap=content_load_state"
extra_objs=""
if test -f "$out/ps3_video_decouple.o"; then
 $wine "$ppu/ppu-lv2-ar.exe" r "$out/a.a" "$out/ps3_video_decouple.o"
 wrap_flags="$wrap_flags -Wl,--wrap=glMapBuffer -Wl,--wrap=glUnmapBuffer -Wl,--wrap=glBufferData"
 if grep -q "__wrap_psglCreateDeviceExtended" "$out/ps3_video_decouple.o" 2>/dev/null; then
  wrap_flags="$wrap_flags -Wl,--wrap=psglCreateDeviceExtended"
 fi
 extra_objs="$out/ps3_video_decouple.o"
fi
$wine "$ppu/ppu-lv2-g++.exe" -oformat=elf \
 /frontend_objs/griffin/griffin.ppu.o \
 /frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o \
 /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o \
 /frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o \
 $extra_objs \
 $wrap_flags \
 -L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc \
 "$out/a.a" -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm -lio_stub -lfs_stub \
 -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub -lsysutil_np_stub \
 -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub -lnetctl_stub -lpthread \
 -o "$out/rel.elf"
python3 tools/patch_savestate_wrap.py "$out/rel.elf"
$wine /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "$out/rel.elf" "$out/rel.self"
chmod 666 "$out/rel.elf" "$out/rel.self" 2>/dev/null || true
BUILD
