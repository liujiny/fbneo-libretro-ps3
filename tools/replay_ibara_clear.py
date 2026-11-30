#!/usr/bin/env python3
"""Deploy Ibara SELF to PS3 192.168.2.231, run auto-play from Slot 1
(reports/bench/ibara-clear/ibara_slot1.state) with auto_action=3 (hold X laser,
tap O bomb, wiggle, auto-coin/start), download telemetry, and summarize.
"""
import argparse
import ftplib
import io
import sys
import time
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from replay_ibara_stage1 import (
    IP,
    PKG_DIR,
    ROOT,
    SELF_PATH,
    analyze_run,
    check_webman,
    ftp_download,
    ftp_upload_atomic,
    launch_cave00003,
    log,
)

SLOT1_FILE = ROOT / "reports/bench/ibara-clear/ibara_slot1.state"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("name", help="Run name under reports/bench/ibara-clear/<name>")
    ap.add_argument("--max-frames", type=int, default=68000)
    ap.add_argument("--timeout", type=int, default=1500)
    ap.add_argument("--dump-frames", default="", help="Space-separated frame numbers to dump BMPs")
    ap.add_argument("--upload-cfg", action="store_true", help="Upload retroarch.cfg with savestate_auto_load=true")
    args = ap.parse_args()

    out_dir = ROOT / "reports/bench/ibara-clear" / args.name
    out_dir.mkdir(parents=True, exist_ok=True)

    online, is_xmb, _ = check_webman(IP)
    if not online:
        log("PS3 webMAN offline")
        return 2
    if not is_xmb:
        log("PS3 not on XMB; exiting game first...")
        try:
            urllib.request.urlopen(f"http://{IP}/xmb.ps3$exit", timeout=5).read()
        except Exception:
            pass
        for _ in range(25):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(IP)
            if online and is_xmb:
                break
    ftp = ftplib.FTP(IP, timeout=60)
    ftp.login()

    stale = [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo_flash_io.csv", "mmpork_flash_ranges.txt", "epic12_spu_gate.csv",
        "epic12_spu_batch.log", "epic12_spu_modes.csv", "epic12_spu_tile_profile.csv",
        "fbneo-ps3-memory.log", "cv1k_flash_ahead.log", "sh3_miss_pcs.txt",
    ]
    for f in args.dump_frames.split():
        if f.strip():
            stale.append(f"fbneo_frame_{f.strip()}.bmp")
    for s in stale:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{s}")
        except Exception:
            pass

    log(f"Uploading {SELF_PATH.name} ({SELF_PATH.stat().st_size} B) and Slot 1 auto-clear config (max_frames={args.max_frames})...")
    ftp_upload_atomic(ftp, SELF_PATH, "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self")
    ftp_upload_atomic(ftp, SLOT1_FILE, "/dev_hdd0/game/CAVE00003/USRDIR/savestates/FinalBurn Neo/ibara.state.auto")

    if args.upload_cfg:
        cfg_txt = (PKG_DIR / "USRDIR/retroarch.cfg").read_text()
        cfg_txt = cfg_txt.replace('savestate_auto_load = "false"', 'savestate_auto_load = "true"')
        ftp.storbinary("STOR /dev_hdd0/game/CAVE00003/USRDIR/retroarch.cfg", io.BytesIO(cfg_txt.encode("utf-8")))

    sal_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00003/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))

    bench_cfg = (
        f"enabled=1\n"
        f"max_frames={args.max_frames}\n"
        f"warmup_frames=60\n"
        f"auto_coin=120\n"
        f"auto_start=120\n"
        f"auto_action=3\n"
        f"action_start_frame=10\n"
        f"auto_bomb=1\n"
        f"census_start_frame=1\n"
        f"census_frames=19000\n"
        f"exit_after_frames=1\n"
        f"log_window_frames=240\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    if args.dump_frames.strip():
        ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO((args.dump_frames.strip() + "\n").encode("utf-8")))
    else:
        try:
            ftp.delete("/dev_hdd0/tmp/fbneo_dump_frames.txt")
        except Exception:
            pass
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/ibara.zip\n"))
    ftp.quit()

    if not launch_cave00003(IP):
        log("FAILED to launch CAVE00003")
        return 3

    t0 = time.time()
    finished = False
    while time.time() - t0 < args.timeout:
        time.sleep(3.0)
        online, is_xmb, _ = check_webman(IP)
        if online and is_xmb and (time.time() - t0) > 12:
            log(f"PS3 returned to XMB after {time.time() - t0:.1f}s")
            finished = True
            break

    if not finished:
        log("TIMEOUT waiting for clear run exit; stopping app via webMAN...")
        try:
            urllib.request.urlopen(f"http://{IP}/quit.ps3", timeout=6).read()
        except Exception:
            pass
        time.sleep(6)

    time.sleep(2.0)
    ftp = ftplib.FTP(IP, timeout=25)
    ftp.login()
    downloads = [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "epic12_spu_batch.log", "fbneo-ps3-memory.log", "sh3_miss_pcs.txt",
    ]
    for f in args.dump_frames.split():
        if f.strip():
            downloads.append(f"fbneo_frame_{f.strip()}.bmp")
    for name in downloads:
        if ftp_download(ftp, f"/dev_hdd0/tmp/{name}", out_dir / name):
            log(f"Fetched {name} ({(out_dir / name).stat().st_size} B)")
    try:
        ftp.delete("/dev_hdd0/tmp/fbneo_benchmark.cfg")
        ftp.delete("/dev_hdd0/tmp/fbneo_dump_frames.txt")
    except Exception:
        pass
    ftp.quit()

    analyze_run(out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
