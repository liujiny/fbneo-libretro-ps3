#!/usr/bin/env python3
"""test_mmpork_core_start.py - Verify whether a given MMPork core starts gameplay.
Tests 1800 frames with robust coin & start input injection.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
CORE_PATH = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else pathlib.Path("build-cellsdk-mmpork-aot-expansion-20261118/mmpork_fbneo.self")

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def check_webman(ip):
    try:
        url = f"http://ip:80/cpursx.ps3".replace("ip", ip)
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=3) as r:
            html = r.read().decode(errors="ignore")
            is_xmb = "XMB" in html or "PLAYSTATION" in html or "navigator" in html
            return True, is_xmb, html
    except Exception as e:
        return False, False, str(e)

def quit_to_xmb(ip):
    try:
        url = f"http://ip/xmb.ps3$exit".replace("ip", ip)
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
    except Exception as e:
        log(f"Notice exiting to XMB: {e}")
    time.sleep(3)

def upload_file_atomic(ftp, local_path, remote_path):
    local_path = pathlib.Path(local_path)
    tmp_remote = remote_path + ".tmp"
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {tmp_remote}", f)
    try:
        ftp.delete(remote_path)
    except:
        pass
    ftp.rename(tmp_remote, remote_path)

def main():
    log(f"Testing core: {CORE_PATH.name} ({CORE_PATH.stat().st_size:,} bytes)")
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log("Console offline!")
        sys.exit(1)
    if not is_xmb:
        log("Exiting to XMB...")
        quit_to_xmb(IP)
        time.sleep(2)

    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    # Deploy core
    remote_core = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"
    log(f"Deploying core to {remote_core}...")
    upload_file_atomic(ftp, CORE_PATH, remote_core)

    # Pin salamander
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write('libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n')
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")

    # Clean old files
    for fn in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_benchmark_report.txt", "fbneo_frame_census.csv"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{fn}")
        except:
            pass
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp") or f.endswith(".ppm"):
                ftp.delete(f"/dev_hdd0/tmp/{f}")
    except:
        pass

    # Configure robust 1800-frame test:
    # Warmup 60, coin starting at frame 900 with interval 40 (pulsing coin 1 every 40 frames!)
    # Start starting at frame 1020 with interval 20 (pulsing start every 20 frames)
    # Action starting at frame 1140
    cfg = """enabled=1
max_frames=1800
warmup_frames=60
auto_coin=1
coin_frame=900
coin_duration=20
coin_retry_interval=40
auto_start=1
start_frame=1020
start_duration=10
start_retry_interval=20
start_retry_count=0
auto_action=1
action_start_frame=1140
action_interval=4
auto_bomb=0
exit_after_frames=1
log_window_frames=60
census_start_frame=1140
census_frames=660
"""
    tmp_cfg = "/tmp/test_fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg)
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")

    tmp_dump = "/tmp/test_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write("950 1100 1300 1500 1700\n")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    ftp.quit()

    # Launch game
    log("Launching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        urllib.request.urlopen(req, timeout=10)
    except Exception as e:
        log(f"Launch notice: {e}")

    # Monitor
    t_start = time.time()
    game_seen = False
    log("Monitoring execution (~35-40s)...")
    while True:
        time.sleep(3)
        elapsed = time.time() - t_start
        if elapsed > 90:
            log("Timeout waiting for benchmark!")
            quit_to_xmb(IP)
            break
        online, is_xmb, _ = check_webman(IP)
        if online and not is_xmb:
            game_seen = True
        elif online and is_xmb and game_seen:
            log(f"Execution finished in {elapsed:.1f}s, console back at XMB.")
            break

    time.sleep(2)
    # Fetch results
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")
    report = "/tmp/test_core_report.txt"
    try:
        with open(report, "wb") as f:
            ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo_benchmark_report.txt", f.write)
        log("Report retrieved:")
        print(open(report).read())
    except Exception as e:
        log(f"Error fetching report: {e}")

    # Fetch bmps
    bmps = []
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                loc = f"/tmp/{f}"
                with open(loc, "wb") as bf:
                    ftp.retrbinary(f"RETR /dev_hdd0/tmp/{f}", bf.write)
                bmps.append(loc)
    except Exception as e:
        log(f"Error fetching bmps: {e}")
    ftp.quit()

    for b in sorted(bmps):
        im = Image.open(b)
        png = b.replace(".bmp", ".png")
        im.save(png)
        log(f"Dumped: {png} size={im.size}")

if __name__ == "__main__":
    main()
