#!/usr/bin/env python3
"""run_mmpork_boss_battle.py - Run and measure MMPork Stage 1 Boss Battle on PS3.
- Frames: 13,501 frames (~230s).
- Full credit banking (coin_retry=40) + immediate continue (start_retry=20).
- Auto-action with rapid fire and auto-bomb.
- Census recording frames 9500..13500 (Stage 1 Boss encounter).
- Dumps boss frames at 9500, 10500, 11500, 12500, 13200.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 13501

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-aot-expansion-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-boss-battle-hardware"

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
    log(f"  Muchi Muchi Pork! Stage 1 Boss Fight Benchmark ({FRAMES} frames) on PS3 ")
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
    for fn in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv"]:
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

    # 3. Configure 13501-frame benchmark with Fastboot timing (verified combat through Boss)
    census_start = 9500
    census_len = 4000
    cfg_content = f"""enabled=1
max_frames={FRAMES}
warmup_frames=60
auto_coin=1
coin_frame=120
coin_duration=20
coin_retry_interval=40
auto_start=1
start_frame=180
start_duration=10
start_retry_interval=20
start_retry_count=0
auto_action=1
action_start_frame=240
action_interval=4
auto_bomb=1
exit_after_frames=1
log_window_frames=60
census_start_frame={census_start}
census_frames={census_len}
"""
    tmp_cfg = "/tmp/fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_content)
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")

    # Dump boss frames: 9500 (pre-boss), 10500 (boss entry), 11500 (barrage), 12500 (rage phase), 13200 (end of stage 1)
    dump_frames = "9500 10500 11500 12500 13200\n"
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
    except Exception as e:
        log(f"Notice retroarch.cfg update: {e}")

    ftp.quit()

    # 4. Launch game via webMAN
    log("\nLaunching CAVE00002 via webMAN /mount.ps3/dev_hdd0/game/CAVE00002/ ...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        urllib.request.urlopen(req, timeout=10)
    except Exception as e:
        log(f"Launch notice: {e}")

    # 5. Monitor execution (~230-260s)
    est_sec = int(FRAMES / 50.0 + 30)
    log(f"\nMonitoring boss battle execution (~{est_sec}s expected)...")
    t_start = time.time()
    game_seen = False

    while True:
        time.sleep(5)
        elapsed = time.time() - t_start
        if elapsed > (est_sec + 180):
            log(f"Timeout after {elapsed:.1f}s!")
            quit_to_xmb(IP)
            break

        online, is_xmb, _ = check_webman(IP)
        if online and not is_xmb:
            if not game_seen:
                log(f"  [{elapsed:.1f}s] Game actively running on console.")
                game_seen = True
            elif int(elapsed) % 30 < 6:
                log(f"  [{elapsed:.1f}s] Game proceeding normally...")
        elif online and is_xmb and game_seen:
            log(f"  [{elapsed:.1f}s] Benchmark completed and console cleanly returned to XMB!")
            break

    time.sleep(3) # Let filesystem flush

    # 6. Retrieve results
    log("\nRetrieving benchmark results via FTP...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    # Clean local bench dir
    for old in BENCH_DIR.glob("*"):
        try:
            old.unlink()
        except:
            pass

    ftp = ftplib.FTP(IP, timeout=15)
    ftp.login("anonymous", "anonymous")

    # Download report and csv
    for fn in ["fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv", "fbneo_flash_io.csv", "fbneo-drc.log"]:
        try:
            loc = BENCH_DIR / fn
            with open(loc, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{fn}", f.write)
            log(f"  Downloaded: {fn} ({loc.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Could not download {fn}: {e}")

    # Download bmps
    bmps = []
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                loc = BENCH_DIR / f
                with open(loc, "wb") as bf:
                    ftp.retrbinary(f"RETR /dev_hdd0/tmp/{f}", bf.write)
                bmps.append(loc)
                log(f"  Downloaded screenshot: {f} ({loc.stat().st_size:,} bytes)")
    except Exception as e:
        log(f"  Notice downloading screenshots: {e}")

    ftp.quit()

    # 7. Print Report
    rep_path = BENCH_DIR / "fbneo_benchmark_report.txt"
    if rep_path.exists():
        log("\n=========================================================================")
        log("  Hardware Benchmark Results: Stage 1 Boss Battle                       ")
        log("=========================================================================")
        print(rep_path.read_text())

    # 8. Convert BMPs to PNG and copy to artifact dir
    art_dir = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")
    for b in sorted(bmps):
        try:
            png_path = b.with_suffix(".png")
            im = Image.open(b)
            im.save(png_path)
            staged = art_dir / f"mmpork_boss_battle_{b.stem}.png"
            im.save(staged)
            colors = len(im.getcolors(maxcolors=50000))
            log(f"  Saved screenshot: {staged.name} (colors={colors:,})")
        except Exception as e:
            log(f"  Error converting {b.name}: {e}")

if __name__ == "__main__":
    main()
