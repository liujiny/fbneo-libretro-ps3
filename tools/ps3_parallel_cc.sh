#!/usr/bin/env bash
# Parallel Cell-SDK compile helper: every translation unit gets its own
# container, all of them run at once (the host has 12 cores), then one link.
set -uo pipefail

ROOT="${ROOT:-/home/humor/src/fbneo-libretro-ps3}"
OUT="${OUT:-$ROOT/build-cellsdk-par}"
SDK="$ROOT/.cellsdk-4.75-full/4.75/cell"
IMAGE=cellsdk-4.75-wine:bookworm
WINE=/usr/lib/wine/wine
PPU="$WINE /usr/local/cell/host-win32/ppu/bin"
JOBS="${JOBS:-$(nproc)}"

CF="${CF:--O3 -mcpu=cell -mtune=cell -maltivec -mabi=altivec -fstrict-aliasing -fomit-frame-pointer -ffast-math -mminimal-toc -std=gnu++98 -fvisibility=hidden}"
CCF="${CCF:-${CF//-std=gnu++98/-std=gnu99}}"
CC_MODE="${CC_MODE:-auto}"
BASEINC="-I/usr/local/cell/target/ppu/include -I/usr/local/cell/target/ppu/include/PSGL -Itools/sh3rec -Istandalone/gen_hot -Istandalone/gen -Istandalone/runtime -Isrc/burner/win32 -Isrc/burner/libretro/libretro-common/include -Isrc/burner/libretro -Isrc/burn -Isrc/cpu -Isrc/cpu/sh4 -Isrc/cpu/tlcs900 -Isrc/burn/snd -Isrc/burn/devices -Isrc/intf -Isrc/intf/input -Isrc/intf/cd -Isrc/intf/audio -Isrc/burner -Isrc/dep/libs/zlib -Isrc/dep/generated"
INC="${INC:-$BASEINC}"
BASEDEF="-D__PS3__ -D__LIBRETRO__ -DWORDS_BIGENDIAN -DFRONTEND_SUPPORTS_RGB565=1 -DFBNEO_DEFAULT_AUDIO_RATE=44100 -DPS3_MEMORY_DIAGNOSTIC=1 -DPS3_MEMORY_POOL_SIZE_MB=8 -DPS3_NATIVE_MEMORY=1 -DPS3_PGM_MASK_FILE_CACHE=1 -DPS3_PGM_COLOR_FILE_CACHE=1"
DEF="${DEF:-$BASEDEF}"

mkdir -p "$OUT"

compile_one() {
  local src="$1" obj="$2"
  local compiler="$PPU/ppu-lv2-g++.exe"
  local flags="$CF"
  if [ "$CC_MODE" = "auto" ]; then
    case "$src" in
      *.c)
        compiler="$PPU/ppu-lv2-gcc.exe"
        flags="$CCF"
        ;;
    esac
  fi
  if [ "${SKIP_EXISTING:-0}" = "1" ] && [ -s "$OUT/$obj" ] && [ "$OUT/$obj" -nt "$src" ]; then
    echo "$obj already compiled and up to date (reusing)"
    return 0
  fi
  local attempt=0
  local rc=1
  while [ $attempt -lt 3 ] && [ $rc -ne 0 ]; do
    attempt=$((attempt + 1))
    docker run --rm -v "$SDK:/usr/local/cell:ro" -v "$ROOT:/work" -w /work "$IMAGE" \
      $compiler -c -o "$OUT/$obj" "$src" $flags $DEF $INC \
      > "$OUT/$obj.log" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
      sleep 0.5
    fi
  done
  echo "$obj rc=$rc $(grep -c 'error:' "$OUT/$obj.log" 2>/dev/null || echo 0) errors"
  return $rc
}
export -f compile_one 2>/dev/null || true

echo "=== compiling with $JOBS parallel jobs ==="
start=$(date +%s)
# one container per TU, all at once
declare -a pids=()
for spec in "$@"; do
  src="${spec%%:*}"; obj="${spec##*:}"
  ( compile_one "$src" "$obj" ) &
  pids+=($!)
  # throttle to JOBS
  while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do sleep 0.2; done
done
fail=0
for p in "${pids[@]}"; do wait "$p" || fail=1; done
end=$(date +%s)
echo "=== compile wall time: $((end-start))s, failures: $fail ==="
exit $fail
