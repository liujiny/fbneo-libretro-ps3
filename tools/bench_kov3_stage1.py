#!/usr/bin/env python3
"""Run KOV3 Stage 1 benchmark (f=2400..4800) on PS3.
Uploads benchmark config, launches game, waits for exit, downloads results.
Saves results to reports/bench/kov3-phase2-warmup/.
"""
import ftplib
import io
import pathlib
import sys
import time
import urllib.request

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from deploy_and_verify_ibara import (
    ROOT,
    check_webman,
    ensure_dir,
    get_ftp,
    log,
    quit_to_xmb,
    upload_file_atomic,
)

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
OUT_DIR = ROOT / "reports/bench/kov3-phase2-warmup"


def main() -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"PS3 webMAN at {IP} is offline")
        return 1
    if not is_xmb:
        log("Waiting for XMB...")
        quit_to_xmb(IP)
        time.sleep(5)

    ftp = get_ftp(IP)

    # Clear old results
    for s in [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo-ps3-memory.log", "fbneo_frame_2400.bmp", "fbneo_frame_3600.bmp", "fbneo_frame_4800.bmp",
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{s}")
        except Exception:
            pass

    # Stage 1 benchmark: warmup 2400 frames, measure 2400 more (total 4800)
    bench_cfg = (
        "enabled=1\n"
        "max_frames=4800\n"
        "warmup_frames=2400\n"
        "auto_coin=1\n"
        "auto_start=1\n"
        "auto_action=1\n"
        "exit_after_frames=1\n"
        "log_window_frames=300\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(b"2400 3600 4800\n"))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/kov3.zip\n"))
    ftp.quit()

    log("Launching KOV300001 ...")
    launched = False
    for attempt in range(4):
        try:
            urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/mount.ps3/dev_hdd0/game/KOV300001/",
                    headers={"User-Agent": "ps3-bench/1.0"}),
                timeout=8,
            ).read()
        except Exception as e:
            log(f"Launch attempt {attempt+1} notice: {e}")
        for _ in range(10):
            time.sleep(1.5)
            online, is_xmb2, _ = check_webman(IP)
            if online and not is_xmb2:
                log(f"KOV300001 running (attempt {attempt+1})")
                launched = True
                break
        if launched:
            break

    if not launched:
        log("ERROR: KOV300001 did not start")
        return 2

    log("Waiting for 4800-frame benchmark to complete (~2.5 min)...")
    t0 = time.time()
    exited = False
    while time.time() - t0 < 360:  # 6 min max
        time.sleep(5)
        online, is_xmb2, _ = check_webman(IP)
        if online and is_xmb2 and (time.time() - t0) > 30:
            log(f"PS3 returned to XMB after {time.time()-t0:.1f}s")
            exited = True
            break

    if not exited:
        log("TIMEOUT: sending exit...")
        quit_to_xmb(IP)

    time.sleep(3)
    ftp = get_ftp(IP)
    for name in [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo-ps3-memory.log", "fbneo_frame_2400.bmp", "fbneo_frame_3600.bmp", "fbneo_frame_4800.bmp",
    ]:
        try:
            with open(OUT_DIR / name, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{name}", f.write)
            log(f"Fetched {name} ({(OUT_DIR / name).stat().st_size} B)")
        except Exception as e:
            log(f"Missing {name}: {e}")
    for c in ["/dev_hdd0/tmp/fbneo_benchmark.cfg", "/dev_hdd0/tmp/fbneo_dump_frames.txt",
              "/dev_hdd0/tmp/fbneo_launch_game.txt"]:
        try:
            ftp.delete(c)
        except Exception:
            pass
    ftp.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
