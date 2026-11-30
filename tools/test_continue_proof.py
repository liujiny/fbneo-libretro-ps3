#!/usr/bin/env python3
"""test_continue_proof.py - Test arcade coin banking and continue on PS3 hardware.
- Pre-banks 7 coins between frame 900 and 1040 before START.
- Enables auto_bomb=1 so ship intentionally dies around frame 1800-2000.
- Checks if frame 2200/2500/3000 shows continued active gameplay rather than reboot.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = "192.168.2.230"
FRAMES = 3200
OUT_DIR = pathlib.Path("reports/bench/mmpork-continue-proof")
OUT_DIR.mkdir(parents=True, exist_ok=True)

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def check_webman(ip):
    try:
        url = f"http://{ip}/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            is_xmb = "(XMB)" in text
            return True, is_xmb, text
    except Exception as e:
        return False, False, str(e)

def quit_to_xmb(ip):
    try:
        url = f"http://{ip}/xmb.ps3$exit"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent quit command to webMAN, waiting for XMB...")
        for _ in range(20):
            time.sleep(2)
            online, is_xmb, _ = check_webman(ip)
            if online and is_xmb:
                log("Confirmed returned to XMB.")
                return True
    except Exception as e:
        log(f"Quit command warning: {e}")
    return False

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
    log("=========================================================================")
    log("  MMPork Continue Verification Test on PS3 Hardware                      ")
    log("=========================================================================")

    # 1. Check webMAN
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"ERROR: Cannot connect to webMAN at {IP}!")
        sys.exit(1)
    if not is_xmb:
        log("Console not in XMB, quitting...")
        quit_to_xmb(IP)

    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    # Clean old dump files
    for fn in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv", "fbneo_flash_io.csv", "fbneo-drc.log"]:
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

    # Configure benchmark:
    # 7 coin pulses from frame 900 to 1040 (duration 4, interval 20)
    # Start at 1040 (duration 10, interval 60, count 0)
    # auto_bomb = 1 to test death & continue
    cfg_content = f"""enabled=1
max_frames={FRAMES}
warmup_frames=60
auto_coin=1
coin_frame=900
coin_duration=4
coin_retry_interval=20
auto_start=1
start_frame=1040
start_duration=10
start_retry_interval=60
start_retry_count=0
auto_action=1
action_start_frame=1140
action_interval=4
auto_bomb=1
exit_after_frames=1
log_window_frames=60
census_start_frame=1140
census_frames={FRAMES - 1140}
"""
    tmp_cfg = "/tmp/fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_content)
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.txt")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt")

    # Dump frames across pre-start, gameplay, death, and continue
    dump_frames = "950 1030 1100 1300 1800 2200 2500 3000\n"
    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    # Pin retroarch-salamander.cfg
    salamander_cfg = 'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write(salamander_cfg)
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")
    log("Pinned retroarch-salamander.cfg.")

    ftp.quit()
    log("Benchmark configured and dumped frame list uploaded.")

    # Launch core via webMAN
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    log(f"Launching core via {launch_url}...")
    try:
        req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
    except Exception as e:
        log(f"Launch notice: {e}")

    # Wait for completion
    log("Waiting for game to boot and benchmark to complete...")
    completed = False
    game_running_seen = False
    start_wait = time.time()
    while time.time() - start_wait < 180:
        time.sleep(2)
        elapsed = time.time() - start_wait
        online, is_xmb, _ = check_webman(IP)
        if not online:
            continue
        if not is_xmb:
            if not game_running_seen:
                log(f"[{elapsed:.1f}s] Game running on PS3.")
                game_running_seen = True
            elif int(elapsed) % 15 < 2:
                log(f"[{elapsed:.1f}s] Game benchmarking in progress...")
        else:
            if game_running_seen:
                log(f"[{elapsed:.1f}s] Benchmark completed! Console returned to XMB.")
                completed = True
                break
            elif int(elapsed) % 10 < 2:
                log(f"[{elapsed:.1f}s] Waiting for game boot...")

    if not completed:
        log("Benchmark did not exit within timeout, forcing exit...")
        quit_to_xmb(IP)

    # Download dumped BMPs and report
    time.sleep(3)
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    remote_files = ftp.nlst("/dev_hdd0/tmp/")
    log(f"Found {len(remote_files)} files in /dev_hdd0/tmp/")

    for rf in remote_files:
        fn = os.path.basename(rf)
        if fn.startswith("fbneo_frame_") and (fn.endswith(".bmp") or fn.endswith(".png")):
            local_p = OUT_DIR / fn
            with open(local_p, "wb") as f:
                ftp.retrbinary(f"RETR {rf}", f.write)
            log(f"Downloaded: {fn} ({local_p.stat().st_size:,} bytes)")
            # Convert bmp to png
            if fn.endswith(".bmp"):
                png_name = fn[:-4] + ".png"
                im = Image.open(local_p)
                im.save(OUT_DIR / png_name)
        elif fn in ["fbneo_benchmark_report.txt", "fbneo_frame_census.csv"]:
            local_p = OUT_DIR / fn
            with open(local_p, "wb") as f:
                ftp.retrbinary(f"RETR {rf}", f.write)
            log(f"Downloaded: {fn}")

    ftp.quit()
    log("All benchmark outputs downloaded. Analyzing frames...")

    # Analyze frames
    for f in [950, 1030, 1100, 1300, 1800, 2200, 2500, 3000]:
        bmp_p = OUT_DIR / f"fbneo_frame_{f}.bmp"
        if not bmp_p.exists():
            log(f"Frame {f}: NOT DUMPED")
            continue
        im = Image.open(bmp_p).convert("RGB")
        colors = sorted(im.getcolors(100000), key=lambda x: x[0], reverse=True)
        top = colors[0]
        desc = "unknown"
        if top[1] == (0, 0, 128) and top[0] > 70000:
            desc = "Hardware Reset (Solid Blue)"
        elif top[1] == (248, 252, 248) and top[0] > 70000:
            desc = "Japan Only Warning (Reboot)"
        elif top[1] == (0, 0, 0) and top[0] > 65000:
            desc = "Black Screen / Fadeout"
        else:
            desc = f"Active Screen ({len(colors)} colors, top={top[0]} {top[1]})"
        log(f"Frame {f:4d}: {desc}")

if __name__ == "__main__":
    main()
