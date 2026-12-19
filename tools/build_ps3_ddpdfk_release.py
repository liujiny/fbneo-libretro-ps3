#!/usr/bin/env python3
"""Build ddpdfk RELEASE (CAVE00001 / SSNE10001):
- Keeps all 31 hot extra SH-3 PCs (hot_extra_region.o + sh3_find_hot_extra_battle)
- Memory-optimized RSX flash window (CV1K_FLASH_RSX_CACHE=1, CV1K_CACHE_SETS=64)
- Diagnostics disabled: PS3_MEMORY_DIAGNOSTIC=0, PS3_BENCH_FRAME_CENSUS=0, PS3_FLASH_IO_PROFILE=0
- Packed as compressed CEX 0x0001 SELF for PS3HEN + CFW
"""
import hashlib, os, shutil, subprocess
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
BASE_DIR = ROOT / "build-ddpdfk-dual/packed-epic12-crt-mem"
HOT_DIR = ROOT / "build-ddpdfk-dual/packed-epic12-crt-mem-hot"
MISS_DIR = ROOT / "build-ddpdfk-dual/packed-epic12-miss-index"
OUT_DIR = ROOT / "build-ddpdfk-dual/packed-epic12-crt-mem-hot-release"
SDK = ROOT / ".cellsdk-4.75-full/4.75/cell"
IMAGE = "cellsdk-4.75-wine:bookworm"
PSL1GHT_IMAGE = "ps3dev-gcc13:rsxfix"
WINE = "/usr/lib/wine/wine"
PPU_BIN = "/usr/local/cell/host-win32/ppu/bin"

def md5_file(p: Path) -> str:
    h = hashlib.md5()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()

def prepare_release_sh4() -> None:
    src = (HOT_DIR / "sh4.cpp").read_text()
    # Guard the diagnostic hooks behind PS3_BENCH_FRAME_CENSUS so Release has zero diag overhead
    repls = [
        (
            "extern \"C\" {\n"
            "    extern unsigned g_sh3_frame_static_cycles;\n"
            "    extern unsigned g_sh3_frame_native_cycles;\n"
            "    extern unsigned g_sh3_frame_miss_count;\n"
            "    extern uint32_t g_sh3_frame_last_miss_pc;\n"
            "    extern uint32_t g_sh3_frame_top_interp_pc;\n"
            "    void sh3_diag_record_interp_pc(uint32_t pc, int cycles);\n"
            "    void ps3_diag_manual_dump(void);\n"
            "}",
            "#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS\n"
            "extern \"C\" {\n"
            "    extern unsigned g_sh3_frame_static_cycles;\n"
            "    extern unsigned g_sh3_frame_native_cycles;\n"
            "    extern unsigned g_sh3_frame_miss_count;\n"
            "    extern uint32_t g_sh3_frame_last_miss_pc;\n"
            "    extern uint32_t g_sh3_frame_top_interp_pc;\n"
            "    void sh3_diag_record_interp_pc(uint32_t pc, int cycles);\n"
            "    void ps3_diag_manual_dump(void);\n"
            "}\n"
            "#endif"
        ),
        (
            "\tps3_diag_manual_dump();",
            "#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS\n\tps3_diag_manual_dump();\n#endif"
        ),
        (
            "    g_sh3_frame_miss_count++;\n    g_sh3_frame_last_miss_pc = pc;",
            "#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS\n"
            "    g_sh3_frame_miss_count++;\n    g_sh3_frame_last_miss_pc = pc;\n"
            "#endif"
        ),
        (
            "                g_sh3_frame_static_cycles += block_cycles;",
            "#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS\n"
            "                g_sh3_frame_static_cycles += block_cycles;\n"
            "#endif"
        ),
        (
            "                g_sh3_frame_native_cycles += step;",
            "#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS\n"
            "                g_sh3_frame_native_cycles += step;\n"
            "#endif"
        ),
    ]
    for old, new in repls:
        assert old in src, f"Missing expected pattern in ddpdfk sh4.cpp: {old[:60]}"
        src = src.replace(old, new, 1)
    (OUT_DIR / "sh4.cpp").write_text(src)
    print("Prepared Release sh4.cpp for ddpdfk OK")

def main() -> None:
    os.chdir(ROOT)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    rel_out = OUT_DIR.relative_to(ROOT)

    for name in ("ps3_video_decouple.o", "pad.o", "driverlist.h", "compat_stubs.o"):
        shutil.copy2(BASE_DIR / name, OUT_DIR / name)
    for name in ("hot_extra_region.o", "hot_extra_ps3.inc", "hot_extra_chains.inc"):
        shutil.copy2(HOT_DIR / name, OUT_DIR / name)

    prepare_release_sh4()

    fresh_tus = [
        f"{rel_out}/sh4.cpp:sh4.o",
        "src/burn/devices/serflash.cpp:serflash.o",
        "src/burner/libretro/ps3_benchmark.cpp:ps3_benchmark.o",
        "src/burner/libretro/libretro.cpp:libretro.o",
        "src/burn/burn_memory.cpp:burn_memory.o",
        "src/burn/ps3_memory_pool.c:ps3_memory_pool.o",
    ]

    inc = " ".join([
        f"-I{rel_out}",
        f"-I{HOT_DIR.relative_to(ROOT)}",
        f"-I{BASE_DIR.relative_to(ROOT)}",
        "-Ibuild-ddpdfk-dual/spread-square-nand-stage1-ext",
        "-Ibuild-ddpdfk-dual/spread-fixture",
        "-I/usr/local/cell/target/ppu/include",
        "-I/usr/local/cell/target/ppu/include/PSGL",
        "-Itools/sh3rec",
        "-Ibuild-cellsdk-stage117-universal-v1-20261117",
        "-Ireports/bench/stage117_universal_sources_20261117",
        "-Istandalone/gen",
        "-Istandalone/runtime",
        "-Isrc/burner/win32",
        "-Isrc/burner/libretro/libretro-common/include",
        "-Isrc/burner/libretro",
        "-Isrc/burn",
        "-Isrc/cpu",
        "-Isrc/cpu/sh4",
        "-Isrc/burn/snd",
        "-Isrc/burn/devices",
        "-Isrc/intf",
        "-Isrc/intf/input",
        "-Isrc/intf/cd",
        "-Isrc/intf/audio",
        "-Isrc/burner",
        "-Isrc/dep/libs/zlib",
        "-Isrc/dep/generated",
    ])

    defines = " ".join([
        "-Ibuild-cellsdk-stage117-universal-v1-20261117",
        "-Ireports/bench/stage117_universal_sources_20261117",
        "-D__PS3__", "-D__LIBRETRO__", "-DWORDS_BIGENDIAN",
        "-DSH3_STATIC_REC=1", "-DSH3_STATIC_PRECISE_COPY=1", "-DSH3_STATIC_BUDGET_YIELD=1",
        "-DSH3_STATIC_TIMER_SYNC=1", "-DSH3_STATIC_FALLBACK_BATCH=1", "-DSH3_STATIC_NATIVE_SPAN=1",
        "-DSH3_STATIC_MISS_CACHE=1", "-DSH3_PPC_DRC_TEST=1",
        "-DSH3_PPC_CACHE_BYTES=524288", "-DSH3_PPC_TABLE_SIZE=256",
        "-DSALVIA_CV1K_STAMP_PROBE=1", "-DFRONTEND_SUPPORTS_RGB565=1",
        "-DFBNEO_DEFAULT_AUDIO_RATE=44100",
        "-DPS3_MEMORY_DIAGNOSTIC=0", "-DPS3_MEMORY_POOL_SIZE_MB=0", "-DPS3_NATIVE_MEMORY=1",
        "-DPS3_PGM_MASK_FILE_CACHE=1", "-DPS3_PGM_COLOR_FILE_CACHE=1",
        "-DSH3_BATTLE_CHAINS=1", "-DEPIC12_FIXED_FAST=1", "-DEPIC12_FIXED_VMX=1",
        "-DSH3_BATTLE_QUIET_HANDOFF=1", "-DSH3_BATTLE_CYCLE_CAP=8192",
        "-DEPIC12_FIXED_VMX_LUT=1", "-DEPIC12_FIXED_VMX_HOIST=1",
        "-DSH3_BATTLE_CODE_TRACK=1", "-DSH3_BATTLE_PAGE_CACHE=1", "-DSH3_BATTLE_WORD_TRACK=1",
        "-DSH3_BATTLE_COMPACT_CODE_GUARD=1", "-DPS3_QUIET_FRAME_LOGS=1",
        "-DCV1K_CACHE_SETS=64", "-DSH3_BATTLE_FOLDED_RAM_GUARD=1",
        "-DEPIC12_FIXED_ROW_PREFETCH=1", "-DEPIC12_FIXED_VMX_DIRECT_LOOKUP=1",
        "-DEPIC12_PPU_WORKER=1", "-DEPIC12_PRESENT_VMX=1",
        "-DCV1K_FLASH_NATIVE_READ=1",
        "-DCV1K_FLASH_RSX_CACHE=1", "-DCV1K_FLASH_RSX_WINDOW=1", "-DCV1K_FLASH_RSX_WINDOW_BYTES=983040",
        "-DPS3_BENCH_FRAME_CENSUS=0", "-DPS3_FLASH_IO_PROFILE=0",
        "-DEPIC12_FIXED_VMX_ROLLING_LOAD=1", "-DEPIC12_SPU_SLAB_ADMISSION=1",
        "-DEPIC12_SPU_BATCH_RENDER=1", "-DEPIC12_SPU_BATCH_REPLACE=1",
        "-DSH3_STATIC_NATIVE_HOT=1", "-DSH3_HOT_FALLBACK_TEST=1",
        "-DSH3_STATIC_NATIVE_TRACES=1", "-DMMPORK_NATIVE_TRACE_GATE=1",
        "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    ])

    print("=== [ddpdfk 1/5] Compiling Release TUs ===")
    env = dict(os.environ, OUT=str(rel_out), INC=inc, DEF=defines, JOBS=str(os.cpu_count()))
    subprocess.run(["bash", str(MISS_DIR / "compile_region.sh")] + fresh_tus, cwd=ROOT, env=env, check=True)

    print("=== [ddpdfk 2/5] Updating archive a.a ===")
    target_a = OUT_DIR / "a.a"
    if target_a.exists():
        target_a.unlink()
    shutil.copy2(BASE_DIR / "a.a", target_a)
    objs = (
        "sh4.o hot_extra_region.o serflash.o ps3_benchmark.o "
        "libretro.o burn_memory.o ps3_memory_pool.o compat_stubs.o"
    )
    ppu_ar = f"{WINE} {PPU_BIN}/ppu-lv2-ar.exe"
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c",
         f"{ppu_ar} r a.a {objs} && chmod 666 a.a"],
        check=True,
    )

    print("=== [ddpdfk 3/5] Linking ddpdfk_spread.elf ===")
    wrap_flags = (
        "-Wl,--wrap=cellGameBootCheck "
        "-Wl,--wrap=cellGameContentPermit "
        "-Wl,--wrap=main -Wl,--wrap=sh3_find_battle "
        "-Wl,--wrap=content_save_state "
        "-Wl,--wrap=content_load_state "
        "-Wl,--wrap=psglCreateDeviceExtended "
        "-Wl,--wrap=glMapBuffer "
        "-Wl,--wrap=glUnmapBuffer "
        "-Wl,--wrap=glBufferData "
    )
    frontend_objs = (
        "/work/build-ddpdfk-dual/select-overlap/fe/griffin/griffin.ppu.o "
        "/frontend_objs/gfx/drivers_shader/ps3_stock_shader.ppu.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.fpo.o "
        "/frontend_objs/gfx/drivers/gl_shaders/stock_ps3.vpo.o"
    )
    libs = (
        "-L/usr/local/cell/target/ppu/lib/PSGL/RSX/ultra-opt -lPSGL -lPSGLcgc "
        f"{rel_out}/a.a -lcgc -lgcm_cmdasm -lgcm_sys_stub -lresc_stub -lm "
        "-lio_stub -lfs_stub -lsysutil_stub -lsysutil_game_stub -lsysutil_screenshot_stub "
        "-lsysutil_np_stub -lpngdec_stub -lsysmodule_stub -laudio_stub -lnet_stub "
        "-lnetctl_stub -lpthread"
    )
    link_cmd = (
        f"{WINE} {PPU_BIN}/ppu-lv2-g++.exe -oformat=elf "
        f"{frontend_objs} {rel_out}/ps3_video_decouple.o {wrap_flags} {libs} "
        f"-o {rel_out}/ddpdfk_spread.elf && chmod 666 {rel_out}/ddpdfk_spread.elf"
    )
    with (OUT_DIR / "link.log").open("w") as log:
        subprocess.run(
            ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
             "-v", f"{ROOT}:/work",
             "-v", "/home/humor/src/retroarch-psx-ce-upgrade/RetroArch_Orig/objs/snc:/frontend_objs:ro",
             "-w", "/work", IMAGE, "sh", "-c", link_cmd],
            stdout=log, stderr=subprocess.STDOUT, check=True,
        )
    subprocess.run(["python3", "tools/patch_savestate_wrap.py", str(OUT_DIR / "ddpdfk_spread.elf")], check=True)

    print("=== [ddpdfk 4/5] Signing ddpdfk_spread.self (FSELF) ===")
    sign_cmd = (
        f"{WINE} /usr/local/cell/host-win32/bin/make_fself_npdrm.exe "
        "ddpdfk_spread.elf ddpdfk_spread.self && chmod 666 ddpdfk_spread.self"
    )
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{SDK}:/usr/local/cell:ro",
         "-v", f"{OUT_DIR}:/b", "-w", "/b", IMAGE, "sh", "-c", sign_cmd],
        check=True,
    )

    print("=== [ddpdfk 5/5] Packing compressed CEX 0x0001 SELF ===")
    subprocess.run(
        ["docker", "run", "--rm", "-v", f"{OUT_DIR}:/b", "-w", "/b", PSL1GHT_IMAGE, "sh", "-c",
         "/opt/ps3dev-gcc13/bin/make_self ddpdfk_spread.elf ddpdfk_libretro_psl1ght.self && chmod 666 ddpdfk_libretro_psl1ght.self"],
        check=True,
    )

    self_path = OUT_DIR / "ddpdfk_libretro_psl1ght.self"
    hdr = self_path.read_bytes()[:16].hex()
    print(f"ddpdfk_libretro_psl1ght.self: {self_path.stat().st_size} bytes, md5={md5_file(self_path)}, hdr={hdr}")
    assert hdr == "534345000000000200010001000003f0", f"Unexpected CEX SELF header: {hdr}"
    print("ddpdfk RELEASE build OK!")

if __name__ == "__main__":
    main()
