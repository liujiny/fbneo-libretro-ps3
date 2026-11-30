#!/usr/bin/env python3
"""
deploy_mmpork_aot_expansion.py - Deploy and benchmark Muchi Muchi Pork! AOT Expansion Core.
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

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-aot-expansion-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-aot-expansion-hardware"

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

def main():
    print("=========================================================================")
    print("  Deploying & Benchmarking MMPork AOT Expansion Core on PS3 Hardware    ")
    print("=========================================================================")

    if not CANDIDATE_SELF.exists():
        raise FileNotFoundError(f"Candidate SELF {CANDIDATE_SELF} not found!")

    cand_sha = sha256_file(CANDIDATE_SELF)
    cand_size = CANDIDATE_SELF.stat().st_size
    log(f"Candidate SELF: {CANDIDATE_SELF.name}")
    log(f"  Size: {cand_size:,} bytes")
    log(f"  SHA-256: {cand_sha}")

    # 1. Check PS3 state
    online, is_xmb, _ = check_webman(IP)
    if not online:
        raise RuntimeError(f"PS3 at {IP} is offline or unreachable!")
    if not is_xmb:
        log("PS3 is not at XMB, requesting clean exit...")
        if not quit_to_xmb(IP):
            raise RuntimeError("Failed to return PS3 to XMB!")
    log("PS3 confirmed at XMB.")

    # 2. Deploy core via FTP
    ftp = get_ftp(IP)

    # Backup existing core
    remote_core = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"
    remote_backup = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self.before-aot-expansion"
    try:
        ftp.delete(remote_backup)
    except:
        pass
    try:
        ftp.rename(remote_core, remote_backup)
        log("Backed up existing core to .before-aot-expansion")
    except Exception as e:
        log(f"Backup notice: {e}")

    # Upload new candidate
    upload_file_atomic(ftp, CANDIDATE_SELF, remote_core)

    # Read back SHA-256 to verify 100% integrity
    log("Verifying remote SHA-256...")
    bio = io.BytesIO()
    ftp.retrbinary(f"RETR {remote_core}", bio.write)
    remote_sha = hashlib.sha256(bio.getvalue()).hexdigest()
    if remote_sha != cand_sha:
        raise RuntimeError(f"SHA-256 mismatch! Local: {cand_sha}, Remote: {remote_sha}")
    log(f"Remote SHA-256 verified 100%: {remote_sha}")

    # Pin retroarch-salamander.cfg
    sal_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))
    log("Pinned retroarch-salamander.cfg to CAVE00002.")

    # Clean old benchmark artifacts
    for f in ["fbneo_benchmark_report.txt", "sh3_miss_pcs.txt", "fbneo-drc.log", "fbneo-ps3-memory.log"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{f}")
        except:
            pass

    # Write benchmark config
    bench_cfg = (
        "enabled=1\n"
        "max_frames=1800\n"
        "warmup_frames=60\n"
        "auto_coin=1\n"
        "coin_frame=120\n"
        "coin_duration=10\n"
        "coin_retry_count=0\n"
        "coin_retry_interval=40\n"
        "auto_start=1\n"
        "start_frame=180\n"
        "start_duration=10\n"
        "start_retry_interval=20\n"
        "start_retry_count=0\n"
        "auto_action=1\n"
        "action_start_frame=240\n"
        "action_interval=4\n"
        "exit_after_frames=1\n"
        "log_window_frames=60\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    log("Wrote safe auto-exit benchmark config (1800 frames).")

    dump_frames = b"300 480 520 600 900 1200 1500 1800\n"
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(dump_frames))
    log("Wrote frame dump trigger list.")

    ftp.quit()

    # 3. Launch via webMAN /play.ps3?CAVE00002
    log("\nLaunching CAVE00002 via webMAN /play.ps3?CAVE00002...")
    launch_url = f"http://{IP}/play.ps3?CAVE00002"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
        log("Launch command sent successfully.")
    except Exception as e:
        log(f"Launch warning: {e}")

    # 4. Monitor startup
    log("Waiting for game to launch...")
    app_started = False
    for i in range(20):
        time.sleep(2)
        online, is_xmb, _ = check_webman(IP)
        if online and not is_xmb:
            log(f"Confirmed PS3 left XMB and is running game (attempt {i+1})!")
            app_started = True
            break
    if not app_started:
        raise RuntimeError("PS3 failed to launch game!")

    # 5. Monitor benchmark run until auto-exit back to XMB
    log("\nRunning benchmark (1800 frames)...")
    t_start = time.time()
    exited = False
    for i in range(180): # Up to ~180 seconds (at 59 FPS it takes ~30s, at 20 FPS it takes ~90s)
        time.sleep(2)
        online, is_xmb, _ = check_webman(IP)
        elapsed = time.time() - t_start
        if online and is_xmb:
            log(f"Confirmed PS3 automatically returned to XMB after {elapsed:.1f}s!")
            exited = True
            break
        if i % 10 == 0:
            log(f"  Benchmark in progress: {elapsed:.0f}s elapsed...")

    if not exited:
        log("WARNING: PS3 did not return to XMB within timeout, checking status...")
        quit_to_xmb(IP)

    # 6. Retrieve benchmark results
    log("\nRetrieving benchmark artifacts...")
    BENCH_DIR.mkdir(parents=True, exist_ok=True)
    ftp = get_ftp(IP)

    artifacts = [
        "fbneo_benchmark_report.txt",
        "sh3_miss_pcs.txt",
        "fbneo-drc.log",
        "fbneo-ps3-memory.log"
    ]
    for art in artifacts:
        dst = BENCH_DIR / art
        try:
            with open(dst, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{art}", f.write)
            log(f"Retrieved {art} ({dst.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"Notice retrieving {art}: {e}")

    # Retrieve frame dumps
    ftp_files = ftp.nlst("/dev_hdd0/tmp")
    dumps = [f for f in ftp_files if "fbneo_frame_" in f and f.endswith(".bmp")]
    for d in dumps:
        filename = os.path.basename(d)
        dst = BENCH_DIR / filename
        try:
            with open(dst, "wb") as f:
                ftp.retrbinary(f"RETR {d}", f.write)
            log(f"Retrieved frame dump {filename}")
        except Exception as e:
            log(f"Notice retrieving {filename}: {e}")

    ftp.quit()

    # 7. Analyze and print report
    report_file = BENCH_DIR / "fbneo_benchmark_report.txt"
    if report_file.exists():
        content = report_file.read_text()
        print("\n=================== BENCHMARK REPORT ===================")
        print(content.strip())
        print("========================================================\n")

    miss_file = BENCH_DIR / "sh3_miss_pcs.txt"
    if miss_file.exists():
        lines = [l.strip() for l in miss_file.read_text().splitlines() if l.strip()]
        header = [l for l in lines if l.startswith("#")]
        pcs = [l for l in lines if l.startswith("0x")]
        print(f"SH-3 Miss PCs count: {len(pcs)}")
        if header:
            print(f"Miss header: {header[0]}")
        if pcs:
            print(f"Remaining miss PCs: {pcs[:10]}")

    # Visual check on stage 1 frame (e.g. frame 1500)
    stage1_frame = BENCH_DIR / "fbneo_frame_1500.bmp"
    if stage1_frame.exists():
        im = Image.open(stage1_frame).convert("RGB")
        w, h = im.size
        pixels = list(im.getdata())
        non_black = sum(1 for r, g, b in pixels if (r | g | b) != 0)
        colors = len(set(pixels))
        ratio = (non_black / len(pixels)) * 100
        print(f"\nStage 1 Frame 1500 Visual Analysis:")
        print(f"  Non-black pixels: {non_black}/{len(pixels)} ({ratio:.2f}%)")
        print(f"  Unique colors: {colors}")
        stage1_png = BENCH_DIR / "mmpork-stage1-1500.png"
        im.save(stage1_png)
        print(f"  Saved screenshot: {stage1_png}")

    print("\nBenchmark and verification completed successfully!")

if __name__ == "__main__":
    main()
