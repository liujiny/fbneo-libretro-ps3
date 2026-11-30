#!/usr/bin/env python3
"""
run_mmpork_boss_probe.py - Probe Stage 1 Boss in Muchi Muchi Pork on PS3 Hardware.
Runs 8,500 frames (~2.4 minutes) with auto-play, auto-continue, auto-bomb,
and dumps screenshots across the entire stage to identify the boss encounter.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 13500
ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-aot-expansion-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-boss-probe-hardware"

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def get_ftp(ip):
    ftp = ftplib.FTP()
    ftp.connect(ip, 21, timeout=30)
    ftp.login("anonymous", "anonymous")
    return ftp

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
    total_size = local_path.stat().st_size
    remote_tmp = remote_path + ".upload"
    try:
        ftp.delete(remote_tmp)
    except:
        pass
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=64*1024)
    try:
        ftp.delete(remote_path)
    except:
        pass
    ftp.rename(remote_tmp, remote_path)
    return True

def analyze_bmp(path):
    with Image.open(path) as img:
        rgb = img.convert("RGB")
        data = rgb.tobytes()
        total_pixels = len(data) // 3
        colors = len(set(rgb.getdata()))
        non_black = sum(1 for r, g, b in zip(data[0::3], data[1::3], data[2::3]) if (r | g | b) > 0)
        ratio = (non_black / total_pixels) * 100.0
        return total_pixels, non_black, ratio, colors

def main():
    log("=========================================================================")
    log("  Stage 1 Boss Probe (8,500 frames): Muchi Muchi Pork on PS3 Hardware    ")
    log("=========================================================================")

    # 1. Check Console State
    log(f"1. Checking PS3 at {IP}...")
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"ERROR: Cannot connect to webMAN at {IP}!")
        sys.exit(1)
    if not is_xmb:
        log("PS3 is not at XMB. Requesting exit...")
        quit_to_xmb(IP)

    # 2. Deploy Candidate Core and Configure Benchmark & Dump Frames
    if not CANDIDATE_SELF.exists():
        log(f"ERROR: Candidate SELF not found at {CANDIDATE_SELF}")
        sys.exit(1)

    ftp = get_ftp(IP)

    remote_cave_core = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"
    log(f"\n2. Deploying candidate core ({CANDIDATE_SELF.name}, {CANDIDATE_SELF.stat().st_size:,} bytes) to {remote_cave_core}...")
    upload_file_atomic(ftp, CANDIDATE_SELF, remote_cave_core)

    # Pin retroarch-salamander.cfg
    salamander_cfg = 'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write(salamander_cfg)
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")
    log("Pinned retroarch-salamander.cfg.")

    log(f"\n3. Configuring {FRAMES}-frame benchmark with auto-action and dumps...")

    cfg_content = f"""enabled=1
max_frames={FRAMES}
warmup_frames=60
auto_coin=1
coin_frame=900
coin_duration=30
coin_retry_interval=600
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
census_start_frame=1140
census_frames={max(0, FRAMES - 1140)}
"""
    tmp_cfg = "/tmp/fbneo_benchmark.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_content)

    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.txt")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt")

    # 8 dump frames focusing on Stage 1 Boss Fight & Stage Clear
    if FRAMES > 9000:
        dump_frames = "2000 6200 7800 9500 10500 11500 12500 13200\n"
    else:
        dump_frames = "5500 5800 6200 6600 7000 7400 7800 8200\n"
    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    # Configure retroarch.cfg (audio_latency=256, audio_rate_control=true, audio_max_timing_skew=0.15, audio_sync=true, video_vsync=false)
    try:
        ra_local = "/tmp/mmpork_retroarch_boss.cfg"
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
        log("Configured retroarch.cfg for unthrottled benchmark & audio buffering.")
    except Exception as e:
        log(f"Notice: retroarch.cfg update: {e}")

    # Clean old logs and bmp files
    log("Cleaning old logs and bmps from /dev_hdd0/tmp/...")
    for old in ["fbneo_benchmark_report.txt", "fbneo-drc.log", "sh3_miss_pcs.txt", "fbneo_frame_census.csv", "fbneo_flash_io.csv", "fbneo-ps3-memory.log", "fbneo_slow_frames.csv"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{old}")
        except:
            pass

    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                full_p = f if f.startswith("/dev_hdd0/tmp/") else f"/dev_hdd0/tmp/{f}"
                try:
                    ftp.delete(full_p)
                except:
                    pass
    except:
        pass

    ftp.quit()

    # 3. Launch Game via webMAN
    log("\n3. Launching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            log("Launch command delivered.")
    except Exception as e:
        log(f"Launch request notice: {e}")

    # 4. Monitor Execution (8500 frames = ~145s)
    log("\n4. Monitoring execution (~150 seconds, auto-exit to XMB)...")
    t0 = time.time()
    game_running_seen = False

    for attempt in range(250): # up to 500s
        time.sleep(2)
        elapsed = time.time() - t0
        online, is_xmb, info = check_webman(IP)
        if not online:
            log(f"  [{elapsed:.1f}s] Console connecting...")
            continue

        if not is_xmb:
            if not game_running_seen:
                log(f"  [{elapsed:.1f}s] Game process running on PS3.")
                game_running_seen = True
            else:
                if int(elapsed) % 20 < 2:
                    log(f"  [{elapsed:.1f}s] Game running normally...")
        else:
            if game_running_seen:
                log(f"  [{elapsed:.1f}s] Game completed and console cleanly returned to XMB!")
                break
            else:
                if int(elapsed) % 10 < 2:
                    log(f"  [{elapsed:.1f}s] Waiting for game to boot...")

    time.sleep(3) # Allow filesystem flush

    # 5. Retrieve Results
    log("\n5. Retrieving benchmark results via FTP...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    ftp = get_ftp(IP)

    for fn in ["fbneo_benchmark_report.txt", "fbneo-drc.log", "sh3_miss_pcs.txt", "fbneo_frame_census.csv", "fbneo_flash_io.csv", "fbneo_slow_frames.csv"]:
        try:
            local_target = BENCH_DIR / fn
            with open(local_target, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{fn}", f.write)
            log(f"  Retrieved {fn} ({local_target.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Notice: could not retrieve {fn}: {e}")

    bmps = []
    try:
        for fn in ftp.nlst("/dev_hdd0/tmp/"):
            if fn.endswith(".bmp"):
                base_name = os.path.basename(fn)
                local_target = BENCH_DIR / base_name
                full_p = fn if fn.startswith("/dev_hdd0/tmp/") else f"/dev_hdd0/tmp/{fn}"
                with open(local_target, "wb") as f:
                    ftp.retrbinary(f"RETR {full_p}", f.write)
                bmps.append(local_target)
                log(f"  Retrieved screenshot {base_name} ({local_target.stat().st_size:,} bytes)")
    except Exception as e:
        log(f"  Notice retrieving bmps: {e}")

    ftp.quit()

    # 6. Display Report
    report_file = BENCH_DIR / "fbneo_benchmark_report.txt"
    if report_file.exists():
        log("\n=========================================================================")
        log("  Hardware Benchmark Results: Stage 1 Boss Probe (8,500 frames)          ")
        log("=========================================================================")
        print(report_file.read_text())

    # 7. Analyze Screenshots
    if bmps:
        log("\nScreenshot Analysis:")
        for b in sorted(bmps):
            tot, non_black, ratio, colors = analyze_bmp(b)
            log(f"  {b.name}: non-black {ratio:.2f}%, {colors:,} unique colors")
            png_name = b.stem + ".png"
            png_path = BENCH_DIR / png_name
            with Image.open(b) as img:
                img.save(png_path)
            log(f"    Saved PNG: {png_name}")
            try:
                import shutil
                art_dir = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")
                art_png = art_dir / f"mmpork_boss_{png_name}"
                shutil.copy2(png_path, art_png)
                log(f"    Copied to artifact: {art_png.name}")
            except Exception as e:
                log(f"    Notice artifact copy: {e}")

if __name__ == "__main__":
    main()
