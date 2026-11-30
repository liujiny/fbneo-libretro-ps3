#!/usr/bin/env python3
"""
deploy_mmpork_linked.py - Deploy and benchmark Muchi Muchi Pork! Linked Recompiler Core.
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
BUILD_DIR = ROOT / "build-cellsdk-mmpork-linked-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-linked-hardware"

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
    log("  Deploy & Hardware Benchmark: Muchi Muchi Pork! Linked Recompiler Core  ")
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
    remote_cave_backup = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self.before-linked"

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

    # Configure audio_latency = "192", audio_sync = "true", video_vsync = "false" in CAVE00002 retroarch.cfg
    try:
        ra_local = "/tmp/cave_retroarch_deploy.cfg"
        with open(ra_local, "wb") as f:
            ftp.retrbinary("RETR /dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg", f.write)
        ra_text = open(ra_local, "r").read()
        import re
        # Configure audio_latency = "256", audio_rate_control = "true", audio_max_timing_skew = "0.150000", audio_sync = "true", video_vsync = "false"
        ra_text = re.sub(r'audio_latency\s*=\s*"[^"]*"', 'audio_latency = "256"', ra_text)
        ra_text = re.sub(r'video_vsync\s*=\s*"[^"]*"', 'video_vsync = "false"', ra_text)
        ra_text = re.sub(r'audio_sync\s*=\s*"[^"]*"', 'audio_sync = "true"', ra_text)
        ra_text = re.sub(r'audio_rate_control\s*=\s*"[^"]*"', 'audio_rate_control = "true"', ra_text)
        ra_text = re.sub(r'audio_max_timing_skew\s*=\s*"[^"]*"', 'audio_max_timing_skew = "0.150000"', ra_text)
        with open(ra_local, "w") as f:
            f.write(ra_text)
        upload_file_atomic(ftp, ra_local, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
        log("Updated CAVE00002 retroarch.cfg: audio_latency = 256, audio_rate_control = true, audio_max_timing_skew = 0.15, video_vsync = false, audio_sync = true")
    except Exception as e:
        log(f"Warning updating retroarch.cfg: {e}")

    # Clean old artifacts
    for art in ["fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_flash_io.csv", "sh3_miss_pcs.txt", "fbneo-drc.log", "fbneo-ps3-memory.log"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{art}")
        except:
            pass
        try:
            ftp.delete(f"/dev_hdd0/game/CAVE00002/USRDIR/{art}")
        except:
            pass

    ftp.quit()

    # 4. Launch CAVE00002 via webMAN
    log("\n4. Launching CAVE00002 via webMAN /play.ps3?CAVE00002 ...")
    launch_url = f"http://{IP}/play.ps3?CAVE00002"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
    except Exception as e:
        log(f"Launch notice: {e}")

    # 5. Monitor Execution
    log("\n5. Monitoring benchmark execution (expected ~40-50s for 1801 frames)...")
    t_start = time.time()
    saw_game = False

    while True:
        elapsed = time.time() - t_start
        online, is_xmb, _ = check_webman(IP)
        if not online:
            log(f"  [{elapsed:5.1f}s] Console unreachable, waiting...")
        elif not is_xmb:
            if not saw_game:
                log(f"  [{elapsed:5.1f}s] Game actively running...")
                saw_game = True
            else:
                log(f"  [{elapsed:5.1f}s] Benchmark running...")
        else: # is_xmb
            if saw_game:
                log(f"  [{elapsed:5.1f}s] Game completed and automatically returned to XMB!")
                break
            elif elapsed > 15:
                log(f"  [{elapsed:5.1f}s] Game exited to XMB.")
                break

        if elapsed > 150:
            log("TIMEOUT: Exceeded 150 seconds waiting for benchmark!")
            quit_to_xmb(IP)
            break

        time.sleep(3)

    # 6. Retrieve Benchmark Results
    log("\n6. Retrieving benchmark artifacts...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    time.sleep(2)
    ftp = get_ftp(IP)

    artifacts = [
        "fbneo_benchmark_report.txt",
        "fbneo_frame_census.csv",
        "fbneo_flash_io.csv",
        "sh3_miss_pcs.txt",
        "fbneo-drc.log",
        "fbneo-ps3-memory.log"
    ]
    for n in [300, 480, 500, 520, 600, 900, 1100, 1200, 1300, 1500, 1700, 1800]:
        artifacts.append(f"fbneo_frame_{n}.bmp")

    retrieved = []
    for art in artifacts:
        local_art = BENCH_DIR / art
        found = False
        for remote_base in ["/dev_hdd0/tmp", "/dev_hdd0/game/CAVE00002/USRDIR"]:
            remote_path = f"{remote_base}/{art}"
            try:
                with open(local_art, "wb") as f:
                    ftp.retrbinary(f"RETR {remote_path}", f.write)
                if local_art.stat().st_size > 0:
                    found = True
                    break
            except:
                pass
        if found:
            retrieved.append(art)
            if art.endswith(".bmp"):
                pixels, nb, ratio, colors = analyze_bmp(local_art)
                log(f"  Retrieved {art:20s}: {local_art.stat().st_size:,} bytes | Non-black: {ratio:6.2f}% | Colors: {colors:,}")
            else:
                log(f"  Retrieved {art:20s}: {local_art.stat().st_size:,} bytes")

    ftp.quit()

    # 7. Analyze Benchmark Report
    report_file = BENCH_DIR / "fbneo_benchmark_report.txt"
    if report_file.exists():
        log("\n=================== BENCHMARK REPORT ===================")
        report_text = report_file.read_text()
        print(report_text)
        log("========================================================")

        # Convert frame 1500 to png
        f1500 = BENCH_DIR / "fbneo_frame_1500.bmp"
        if f1500.exists():
            with Image.open(f1500) as img:
                img.save(BENCH_DIR / "mmpork-stage1-1500.png")
            log(f"Saved visual proof to {BENCH_DIR / 'mmpork-stage1-1500.png'}")

    miss_file = BENCH_DIR / "sh3_miss_pcs.txt"
    if miss_file.exists():
        lines = miss_file.read_text().splitlines()
        log(f"Hardware miss PCs logged: {len(lines)}")
        if lines:
            log(f"  First line: {lines[0]}")
            log(f"  Miss PCs count: {len([l for l in lines if l.startswith('0x')])}")

    log("\nBenchmark run completed successfully.")

if __name__ == "__main__":
    main()
