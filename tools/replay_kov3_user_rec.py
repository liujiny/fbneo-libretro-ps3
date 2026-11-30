#!/usr/bin/env python3
"""Replay the user's recorded input (reports/bench/kov3-user-rec/fbneo_input_rec.bin)
on PS3 and fetch the resulting benchmark & profiling logs.
"""
import io
import pathlib
import sys
import time
import urllib.request

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from deploy_and_verify_ibara import (
    ROOT,
    check_webman,
    get_ftp,
    log,
    quit_to_xmb,
    upload_file_atomic,
)

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
REC_DIR_NAME = sys.argv[2] if len(sys.argv) > 2 else "kov3-user-rec"
MAX_FRAMES = int(sys.argv[3]) if len(sys.argv) > 3 else 9167
OUT_DIR = ROOT / "reports/bench" / REC_DIR_NAME
REC_FILE = OUT_DIR / "fbneo_input_rec.bin"


def main() -> int:
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"PS3 webMAN at {IP} is offline")
        return 1
    if not is_xmb:
        quit_to_xmb(IP)
        time.sleep(3)

    ftp = get_ftp(IP)
    for s in [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo-ps3-memory.log", "kov3_user_miss_pcs.txt", "kov3_user_pages.txt", "fbneo_dump_frames.txt",
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{s}")
        except Exception:
            pass

    upload_file_atomic(ftp, REC_FILE, "/dev_hdd0/tmp/fbneo_input_rec.bin")
    bench_cfg = (
        f"enabled=1\n"
        f"max_frames={MAX_FRAMES}\n"
        "warmup_frames=1\n"
        "auto_coin=0\n"
        "auto_start=0\n"
        "auto_action=0\n"
        "exit_after_frames=1\n"
        "log_window_frames=300\n"
        "record_input=0\n"
        "replay_input=1\n"
        "record_path=/dev_hdd0/tmp/fbneo_input_rec.bin\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/kov3.zip\n"))
    ftp.quit()

    log("Launching KOV300001 for 9167-frame input replay...")
    launched = False
    for attempt in range(4):
        try:
            urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/mount.ps3/dev_hdd0/game/KOV300001/",
                    headers={"User-Agent": "ps3-replay/1.0"}),
                timeout=8,
            ).read()
        except Exception:
            pass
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

    t0 = time.time()
    exited = False
    while time.time() - t0 < 420:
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
        "fbneo-ps3-memory.log", "kov3_user_miss_pcs.txt", "kov3_user_pages.txt",
    ]:
        try:
            with open(OUT_DIR / ("replay_" + name), "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{name}", f.write)
            log(f"Fetched replay_{name} ({(OUT_DIR / ('replay_' + name)).stat().st_size} B)")
        except Exception as e:
            log(f"Missing {name}: {e}")
    for c in ["/dev_hdd0/tmp/fbneo_benchmark.cfg", "/dev_hdd0/tmp/fbneo_launch_game.txt", "/dev_hdd0/tmp/fbneo_input_rec.bin"]:
        try:
            ftp.delete(c)
        except Exception:
            pass
    ftp.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
