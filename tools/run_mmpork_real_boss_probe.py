#!/usr/bin/env python3
"""run_mmpork_real_boss_probe.py - Target Stage 1 Boss Fight with verified survival parameters.
- Frames: 9000 frames (~155s).
- auto_bomb = 0 (prevents lard attack slow down, enabling full survival to frame 8200+).
- coin_retry_interval = 300 (pulse coin every 5s; guarantees coin pulse at frame 8400 continue window).
- start_retry_interval = 60 (pulse start every 1s; guarantees instant continue on countdown).
- Census recording frames 6200..9000 (covering mid-boss through boss defeat).
- Dumps boss frames at 6200, 6600, 7400, 7800, 8200, 8400, 8700, 9000.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 9000

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-aot-expansion-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-boss-verified-hardware"

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def check_webman(ip):
    try:
        url = f"http://{ip}:80/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=3) as r:
            html = r.read().decode(errors="ignore")
            is_xmb = "XMB" in html or "PLAYSTATION" in html or "navigator" in html
            return True, is_xmb, html
    except Exception as e:
        return False, False, str(e)

def quit_to_xmb(ip):
    try:
        url = f"http://{ip}/xmb.ps3$exit"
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
    log("=========================================================================")
    log(f"  MMPork Real Stage 1 Boss Fight Benchmark ({FRAMES} frames) on PS3 ")
    log("=========================================================================")

    # 1. Connect and ensure XMB
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"ERROR: Cannot connect to webMAN at {IP}!")
        sys.exit(1)
    if not is_xmb:
        log("Returning to XMB...")
        quit_to_xmb(IP)
        time.sleep(2)

    # 2. Deploy candidate core
    if not CANDIDATE_SELF.exists():
        log(f"ERROR: Candidate SELF not found at {CANDIDATE_SELF}")
        sys.exit(1)

    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    remote_cave_core = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"
    log(f"Deploying candidate core ({CANDIDATE_SELF.stat().st_size:,} bytes)...")
    upload_file_atomic(ftp, CANDIDATE_SELF, remote_cave_core)

    # Pin retroarch-salamander.cfg
    salamander_cfg = 'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write(salamander_cfg)
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")

    # Clean old temp files on PS3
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

    # 3. Configure benchmark:
    # 9000 frames, auto_bomb=0, coin_retry_interval=300 (hits frame 8400 perfectly), start_retry_interval=60
    census_start = 6200
    census_len = 2800
    cfg_content = f"""enabled=1
max_frames={FRAMES}
warmup_frames=60
auto_coin=1
coin_frame=900
coin_duration=30
coin_retry_interval=300
auto_start=1
start_frame=1020
start_duration=20
start_retry_interval=60
start_retry_count=0
auto_action=1
action_start_frame=1140
action_interval=4
auto_bomb=0
exit_after_frames=1
log_window_frames=60
census_start_frame={census_start}
census_frames={census_len}
"""
    tmp_cfg = "/tmp/fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_content)
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.txt")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt")

    # Dump boss frames:
    # 6200 (mid-boss), 6600 (mid-boss clear), 7400 (bridge/column), 7800 (boss entry), 8200 (boss combat), 8400 (continue/boss rage), 8700 (boss destruction), 9000 (stage clear)
    dump_frames = "6200 6600 7400 7800 8200 8400 8700 9000\n"
    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    # Configure retroarch.cfg audio latency
    try:
        ra_local = "/tmp/cave_retroarch_boss.cfg"
        with open(ra_local, "wb") as f:
            ftp.retrbinary("RETR /dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg", f.write)
        import re
        ra_text = open(ra_local, "r").read()
        ra_text = re.sub(r'audio_latency\s*=\s*"[^"]*"', 'audio_latency = "256"', ra_text)
        ra_text = re.sub(r'audio_sync\s*=\s*"[^"]*"', 'audio_sync = "true"', ra_text)
        ra_text = re.sub(r'video_vsync\s*=\s*"[^"]*"', 'video_vsync = "false"', ra_text)
        ra_text = re.sub(r'audio_rate_control\s*=\s*"[^"]*"', 'audio_rate_control = "true"', ra_text)
        ra_text = re.sub(r'audio_max_timing_skew\s*=\s*"[^"]*"', 'audio_max_timing_skew = "0.150000"', ra_text)
        with open(ra_local, "w") as f:
            f.write(ra_text)
        upload_file_atomic(ftp, ra_local, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
        log("Configured retroarch.cfg audio settings.")
    except Exception as e:
        log(f"Notice retroarch.cfg: {e}")

    ftp.quit()

    # 4. Launch game via webMAN
    log("Launching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
    except Exception as e:
        log(f"Notice launch request: {e}")

    # 5. Monitor execution
    log(f"Monitoring execution for {FRAMES} frames (~150-180s)...")
    t0 = time.time()
    game_running_seen = False

    for attempt in range(200): # up to 400s
        time.sleep(2)
        elapsed = time.time() - t0
        online, is_xmb, _ = check_webman(IP)
        if not online:
            continue
        if not is_xmb:
            if not game_running_seen:
                log(f"  [{elapsed:.1f}s] Game process active on PS3.")
                game_running_seen = True
            else:
                if int(elapsed) % 20 < 2:
                    log(f"  [{elapsed:.1f}s] Game running...")
        else:
            if game_running_seen:
                log(f"  [{elapsed:.1f}s] Benchmark complete! Returned to XMB cleanly.")
                break
            else:
                if int(elapsed) % 10 < 2:
                    log(f"  [{elapsed:.1f}s] Waiting for game launch...")

    time.sleep(3)

    # 6. Retrieve Results
    log("\nRetrieving benchmark artifacts...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    for fn in ["fbneo_benchmark_report.txt", "fbneo-drc.log", "sh3_miss_pcs.txt", "fbneo_frame_census.csv", "fbneo_flash_io.csv", "fbneo_slow_frames.csv"]:
        try:
            local_target = BENCH_DIR / fn
            with open(local_target, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{fn}", f.write)
            log(f"  Retrieved {fn} ({local_target.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Notice {fn}: {e}")

    bmps = []
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                bmps.append(f)
    except:
        pass

    for bmp_remote in sorted(bmps):
        fname = os.path.basename(bmp_remote)
        local_bmp = BENCH_DIR / fname
        try:
            with open(local_bmp, "wb") as f:
                ftp.retrbinary(f"RETR {bmp_remote}", f.write)
            # Convert to PNG
            png_name = fname.replace(".bmp", ".png")
            local_png = BENCH_DIR / png_name
            with Image.open(local_bmp) as im:
                im.save(local_png)
            log(f"  Captured and converted {png_name} ({local_png.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Notice bmp {fname}: {e}")

    ftp.quit()
    log("Benchmark retrieval complete!")

if __name__ == "__main__":
    main()
