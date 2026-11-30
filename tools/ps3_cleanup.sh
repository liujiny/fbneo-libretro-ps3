#!/bin/bash
# Reclaim disk. Keeps sources, scripts, receipts, logs and a small whitelist of
# binaries that later builds and replays actually need; everything else that the
# build scripts regenerate is removed. Idempotent, safe to run after every round.
set -uo pipefail
cd /home/humor/src/fbneo-libretro-ps3 || exit 1

KEEP_DIRS="spread-square-nand-stage1-ext-ranking-aot-flash-ranked quiet-missing-packed-index packed-cap8192 packed-cap8192-repeat packed-vram-fix select-overlap spread-square-nand-stage1-ext"

is_kept() {
    case " $KEEP_DIRS " in
        *" $1 "*) return 0 ;;
        *) return 1 ;;
    esac
}

echo "=== before ==="
df -h / | tail -1
du -csh build-ddpdfk-dual reports 2>/dev/null | tail -1

# 1. preserve generated headers before dropping the SDK staging trees
mkdir -p build-cellsdk-headers
find build-cellsdk-* -maxdepth 1 -name '*.h' -exec cp -n {} build-cellsdk-headers/ \; 2>/dev/null
echo "preserved headers: $(ls build-cellsdk-headers 2>/dev/null | wc -l)"

# 2. drop every SDK staging tree except the one the build scripts still -I
for d in build-cellsdk-*; do
    [ -d "$d" ] || continue
    [ "$d" = "build-cellsdk-stage117-universal-v1-20261117" ] && continue
    [ "$d" = "build-cellsdk-headers" ] && continue
    rm -rf "$d"
done

# 3. strip heavy binaries from every build directory that is not whitelisted
for d in build-ddpdfk-dual/*/; do
    name=$(basename "$d")
    is_kept "$name" && continue
    find "$d" -maxdepth 1 \( -name '*.o' -o -name '*.a' -o -name '*.elf' -o -name '*.self' \) -delete 2>/dev/null
done

# 4. console run outputs: drop the SELF graveyard and per-candidate save states
rm -rf reports/bench/ddpdfk-scoreboard-manual/ps3-temp-cleanup-*
find reports/bench -name 'state.bin' -not -path '*/snapshot-*' -delete 2>/dev/null

echo "=== after ==="
du -csh build-ddpdfk-dual reports build-cellsdk-headers 2>/dev/null | tail -3
df -h / | tail -1
