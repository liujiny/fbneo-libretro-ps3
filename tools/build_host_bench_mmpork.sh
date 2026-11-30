#!/usr/bin/env bash
set -e

mkdir -p build-host-mmpork
INC="-Itools/sh3rec -Istandalone/gen_mmpork -Istandalone/runtime"
CFLAGS="-O2 -fomit-frame-pointer -DCV1K_GAME_MMPORK"

echo "Compiling host mmpork benchmark in parallel..."

compile_tu() {
    local src="$1"
    local obj="$2"
    gcc $CFLAGS $INC -c "$src" -o "$obj"
}
export -f compile_tu

PIDS=()
for i in {0..15}; do
    compile_tu "standalone/gen_mmpork/sh3_code_${i}.c" "build-host-mmpork/sh3_code_${i}.o" &
    PIDS+=($!)
done

compile_tu "standalone/gen_mmpork/sh3_dispatch_table.c" "build-host-mmpork/sh3_dispatch_table.o" &
PIDS+=($!)

compile_tu "standalone/runtime/cv1k_runtime.c" "build-host-mmpork/cv1k_runtime.o" &
PIDS+=($!)

compile_tu "standalone/runtime/sh3_interpret.c" "build-host-mmpork/sh3_interpret.o" &
PIDS+=($!)

compile_tu "standalone/benchmark_mmpork.c" "build-host-mmpork/benchmark_mmpork.o" &
PIDS+=($!)

for pid in "${PIDS[@]}"; do
    wait "$pid"
done

echo "Linking bin_bench_mmpork..."
gcc build-host-mmpork/*.o -o bin_bench_mmpork
echo "Done! bin_bench_mmpork is ready."
