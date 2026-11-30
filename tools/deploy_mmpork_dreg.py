#!/usr/bin/env python3
"""
deploy_mmpork_dreg.py - Deploy and benchmark Muchi Muchi Pork! Dead-Reg Optimized Recompiler Core.
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
import hashlib
import io
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-dreg-20261119"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-dreg-hardware"

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()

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
    if not local_path.exists():
        raise FileNotFoundError(f"Local file {local_path} does not exist!")
    total_size = local_path.stat().st_size
    log(f"Uploading {local_path.name} ({total_size / (1024*1024):.2f} MB) -> {remote_path} ...")

    remote_tmp = remote_path + ".upload"
    try:
        ftp.delete(remote_tmp)
    except:
        pass

    t0 = time.time()
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256*1024)
    dt = max(0.001, time.time() - t0)
    log(f"  Transfer completed: {total_size / (1024*1024):.2f} MB in {dt:.1f}s ({total_size / (1024*1024) / dt:.2f} MB/s)")

    try:
        ftp.delete(remote_path)
    except:
        pass
    ftp.rename(remote_tmp, remote_path)
    rem_size = ftp.size(remote_path)
    if rem_size != total_size:
        raise RuntimeError(f"Size mismatch on {remote_path}: local={total_size}, remote={rem_size}")
    log(f"  Verified remote size: {rem_size} bytes.")
    return True

def ensure_dir(ftp, remote_dir):
    parts = remote_dir.strip("/").split("/")
    curr = ""
    for p in parts:
        curr += "/" + p
        try:
            ftp.mkd(curr)
        except:
            pass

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
    log("  Deploy & Hardware Benchmark: Muchi Muchi Pork! Dead-Reg Optimized Core ")
    log("=========================================================================")

    if not CANDIDATE_SELF.exists():
        log(f"ERROR: Candidate SELF not found at {CANDIDATE_SELF}")
        sys.exit(1)

    cand_sha = sha256_file(CANDIDATE_SELF)
    log(f"Candidate: {CANDIDATE_SELF.name}")
    log(f"Candidate SHA-256: {cand_sha}")
    log(f"Candidate Size: {CANDIDATE_SELF.stat().st_size:,} bytes")

    # 1. Check Console State
    log(f"\n1. Connecting to PS3 at {IP}...")
    online, is_xmb, info = check_webman(IP)
    if not online:
        log(f"ERROR: Cannot connect to webMAN at {IP}!")
        sys.exit(1)
    log(f"PS3 is ONLINE. is_xmb={is_xmb}")

    if not is_xmb:
        log("PS3 is not at XMB. Requesting exit...")
        quit_to_xmb(IP)

    # 2. Deploy Candidate to CAVE00002
    log("\n2. Deploying candidate core via FTP...")
    ftp = get_ftp(IP)

    remote_cave_core = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"
    remote_cave_backup = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self.before-dreg"

    # Backup previous core if backup doesn't exist
    try:
        if remote_cave_backup not in ftp.nlst("/dev_hdd0/game/CAVE00002/USRDIR/cores/"):
            log("Backing up previous core...")
            ftp.rename(remote_cave_core, remote_cave_backup)
    except:
        pass

    upload_file_atomic(ftp, CANDIDATE_SELF, remote_cave_core)

    # 3. Configure 1801-frame Benchmark
    log("\n3. Configuring 1801-frame benchmark with full coin, start, and bullet action...")
    cfg_content = """enabled=1
max_frames=1800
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

    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write("1800\n")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")

    # Configure audio_latency = "256", audio_rate_control = "true", audio_max_timing_skew = "0.150000", audio_sync = "true", video_vsync = "false"
    try:
        ra_local = "/tmp/cave_retroarch_deploy.cfg"
        with open(ra_local, "wb") as f:
            ftp.retrbinary("RETR /dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg", f.write)
        ra_text = open(ra_local, "r").read()
        import re
        ra_text = re.sub(r'audio_latency\s*=\s*"[^"]*"', 'audio_latency = "256"', ra_text)
        ra_text = re.sub(r'audio_sync\s*=\s*"[^"]*"', 'audio_sync = "true"', ra_text)
        ra_text = re.sub(r'video_vsync\s*=\s*"[^"]*"', 'video_vsync = "false"', ra_text)
        ra_text = re.sub(r'audio_rate_control\s*=\s*"[^"]*"', 'audio_rate_control = "true"', ra_text)
        ra_text = re.sub(r'audio_max_timing_skew\s*=\s*"[^"]*"', 'audio_max_timing_skew = "0.150000"', ra_text)
        with open(ra_local, "w") as f:
            f.write(ra_text)
        upload_file_atomic(ftp, ra_local, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
        log("Configured retroarch.cfg (audio_latency=256, audio_rate_control=true, audio_max_timing_skew=0.15, audio_sync=true, video_vsync=false).")
    except Exception as e:
        log(f"Warning updating retroarch.cfg: {e}")

    # Clean old logs from /dev_hdd0/tmp
    for old_log in ["fbneo_benchmark_report.txt", "fbneo-drc.log", "sh3_miss_pcs.txt", "fbneo_frame_census.csv", "fbneo-ps3-memory.log"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{old_log}")
        except:
            pass

    # Clean old bmp frames from /dev_hdd0/tmp
    try:
        for f in ftp.nlst("/dev_hdd0/tmp/"):
            if f.endswith(".bmp"):
                ftp.delete(f)
    except:
        pass

    ftp.quit()

    # 4. Launch Game via webMAN
    log("\n4. Launching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            log("Launch command delivered.")
    except Exception as e:
        log(f"Launch request notice: {e}")

    # 5. Monitor Execution
    log("\n5. Monitoring hardware execution (1801 frames, auto-exit to XMB)...")
    t0 = time.time()
    game_running_seen = False

    for attempt in range(120): # up to 240s
        time.sleep(2)
        elapsed = time.time() - t0
        online, is_xmb, info = check_webman(IP)
        if not online:
            log(f"  [{elapsed:.1f}s] Waiting for console response...")
            continue

        if not is_xmb:
            if not game_running_seen:
                log(f"  [{elapsed:.1f}s] Game process detected running on PS3.")
                game_running_seen = True
            else:
                log(f"  [{elapsed:.1f}s] Game running... (elapsed {elapsed:.1f}s)")
        else:
            if game_running_seen:
                log(f"  [{elapsed:.1f}s] Game exited cleanly and console returned to XMB!")
                break
            else:
                log(f"  [{elapsed:.1f}s] Console still at XMB, waiting for game process start...")

    time.sleep(3) # Let filesystem flush

    # 6. Retrieve Benchmark Results
    log("\n6. Retrieving benchmark results via FTP...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    ftp = get_ftp(IP)

    files_to_get = [
        "fbneo_benchmark_report.txt",
        "fbneo-drc.log",
        "sh3_miss_pcs.txt",
        "fbneo_frame_census.csv",
        "fbneo_flash_io.csv",
        "fbneo-ps3-memory.log",
    ]

    for fn in files_to_get:
        try:
            local_target = BENCH_DIR / fn
            with open(local_target, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{fn}", f.write)
            log(f"  Retrieved {fn} ({local_target.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Notice: could not retrieve {fn}: {e}")

    # Download frames
    bmps = []
    try:
        for fn in ftp.nlst("/dev_hdd0/tmp/"):
            if fn.endswith(".bmp"):
                base_name = os.path.basename(fn)
                local_target = BENCH_DIR / base_name
                with open(local_target, "wb") as f:
                    ftp.retrbinary(f"RETR {fn}", f.write)
                bmps.append(local_target)
                log(f"  Retrieved screenshot {base_name} ({local_target.stat().st_size:,} bytes)")
    except Exception as e:
        log(f"  Screenshot retrieval notice: {e}")

    ftp.quit()

    # 7. Analyze Benchmark Report
    report_file = BENCH_DIR / "fbneo_benchmark_report.txt"
    if report_file.exists():
        log("\n=========================================================================")
        log("  Hardware Benchmark Results: Muchi Muchi Pork! Dead-Reg Optimized Core  ")
        log("=========================================================================")
        print(report_file.read_text())
    else:
        log("WARNING: Benchmark report was not generated!")

    # 8. Visual Proof Analysis
    if bmps:
        log("\nScreenshot Visual Proof Analysis:")
        for b in sorted(bmps):
            tot, non_black, ratio, colors = analyze_bmp(b)
            log(f"  {b.name}: non-black {ratio:.2f}%, {colors:,} unique colors, {non_black:,}/{tot:,} pixels")
            if "1500" in b.name or "1800" in b.name:
                # Convert to PNG for user presentation
                png_path = BENCH_DIR / f"mmpork-stage1-{b.stem.split('_')[-1]}.png"
                with Image.open(b) as img:
                    img.save(png_path)
                log(f"  Saved presentation screenshot: {png_path.name}")

if __name__ == "__main__":
    main()
