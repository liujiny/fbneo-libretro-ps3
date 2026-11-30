#!/usr/bin/env python3
"""test_coin_banking.py - Test title screen coin banking with post-960 timeline.
- coin_frame = 980 (after music starts at frame 960)
- coin_duration = 10
- coin_retry_interval = 80
- start_frame = 1250
- dump_frames = "1000 1080 1160 1240 1350"
- max_frames = 1400
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = "192.168.2.230"
FRAMES = 1400
OUT_DIR = pathlib.Path("reports/bench/mmpork-coin-banking")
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
        for _ in range(20):
            time.sleep(2)
            online, is_xmb, _ = check_webman(ip)
            if online and is_xmb:
                return True
    except Exception as e:
        pass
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
    log("  Testing MMPork Coin Banking (Frame 980..1250) on PS3 Hardware          ")
    log("=========================================================================")

    online, is_xmb, _ = check_webman(IP)
    if not is_xmb:
        log("Quitting to XMB...")
        quit_to_xmb(IP)
        time.sleep(2)

    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    # Clean old dump files
    for fn in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_benchmark_report.txt"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{fn}")
        except:
            pass
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                ftp.delete(f"/dev_hdd0/tmp/{f}")
    except:
        pass

    cfg_content = f"""enabled=1
max_frames={FRAMES}
warmup_frames=60
auto_coin=1
coin_frame=980
coin_duration=10
coin_retry_interval=80
auto_start=1
start_frame=1250
start_duration=20
start_retry_interval=60
start_retry_count=0
auto_action=1
action_start_frame=1350
action_interval=4
auto_bomb=0
exit_after_frames=1
log_window_frames=60
"""
    tmp_cfg = "/tmp/fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_content)
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.txt")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt")

    dump_frames = "1000 1080 1160 1240 1350\n"
    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    salamander_cfg = 'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write(salamander_cfg)
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")

    ftp.quit()
    log("Config uploaded.")

    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    log(f"Launching core via {launch_url}...")
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
    except Exception as e:
        log(f"Launch notice: {e}")

    # Monitor
    log("Monitoring execution (~30 seconds)...")
    game_running_seen = False
    start_wait = time.time()
    while time.time() - start_wait < 90:
        time.sleep(2)
        elapsed = time.time() - start_wait
        online, is_xmb, _ = check_webman(IP)
        if not online:
            continue
        if not is_xmb:
            if not game_running_seen:
                log(f"[{elapsed:.1f}s] Game running on PS3.")
                game_running_seen = True
        else:
            if game_running_seen:
                log(f"[{elapsed:.1f}s] Completed! Returned to XMB.")
                break

    time.sleep(2)
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    remote_files = ftp.nlst("/dev_hdd0/tmp/")
    for rf in remote_files:
        fn = os.path.basename(rf)
        if fn.startswith("fbneo_frame_") and fn.endswith(".bmp"):
            local_p = OUT_DIR / fn
            with open(local_p, "wb") as f:
                ftp.retrbinary(f"RETR {rf}", f.write)
            png_p = OUT_DIR / (fn[:-4] + ".png")
            im = Image.open(local_p)
            im.save(png_p)
            log(f"Downloaded: {png_p.name}")
    ftp.quit()

if __name__ == "__main__":
    main()
