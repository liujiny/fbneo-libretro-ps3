#!/usr/bin/env python3
"""Run and benchmark Muchi Muchi Pork! (mmpork) Linked Core on PS3 Hardware.
- Core: build-cellsdk-mmpork-linked-20261118/mmpork_fbneo.self
- Features: Intra-file block linking (11,650 linked blocks), direct branches,
  RSX VRAM DMA flash caching, 1024-set cache, audio priority 512, 256ms audio buffer.
- Verified launch: /mount.ps3/dev_hdd0/game/CAVE00002/
- Target: Standalone CAVE00002
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
import subprocess

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.230"
FRAMES = int(sys.argv[2]) if len(sys.argv) > 2 else 1800

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-linked-20261118"
CANDIDATE_SELF = BUILD_DIR / "mmpork_fbneo.self"
BENCH_DIR = ROOT / "reports/bench/mmpork-linked-hardware"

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
    log(f"  Running Muchi Muchi Pork! Linked Core Benchmark ({FRAMES} frames) on PS3  ")
    log("=========================================================================")

    # 1. Check Console State
    log(f"\n1. Connecting to PS3 at {IP}...")
    online, is_xmb, info = check_webman(IP)
    if not online:
        log(f"ERROR: Cannot connect to webMAN at {IP}!")
        sys.exit(1)
    log(f"PS3 is ONLINE. is_xmb={is_xmb}")

    if not is_xmb:
        log("PS3 is currently in an application. Returning to XMB...")
        quit_to_xmb(IP)
        time.sleep(2)
        online, is_xmb, _ = check_webman(IP)
        if not is_xmb:
            log("Warning: Still not at XMB, proceeding anyway.")

    # 2. Deploy Candidate Core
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
    census_start = 9500 if FRAMES > 9000 else 1140
    census_len = min(4000, FRAMES - census_start) if FRAMES > 9000 else max(0, FRAMES - 1140)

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
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/tmp/fbneo_benchmark.txt")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg")
    upload_file_atomic(ftp, tmp_cfg, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt")

    # Target dump frames based on total frames (max 8 per batch)
    if FRAMES <= 2000:
        dump_frames = "950 1100 1200 1300 1400 1500 1600 1800\n"
    elif FRAMES <= 4000:
        dump_frames = "950 1100 1300 1500 2000 2500 3000 3600\n"
    elif FRAMES <= 9000:
        dump_frames = "950 1300 2000 3600 5200 6200 6600 7800\n"
    else:
        # Formal timing run: dump only at final stage clear frame to prevent screenshot disk-write stalls during boss fight
        dump_frames = "13200\n"

    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    # Configure retroarch.cfg (audio_latency=256, audio_rate_control=true, audio_max_timing_skew=0.15, audio_sync=true, video_vsync=false)
    try:
        ra_local = "/tmp/cave_retroarch_probe.cfg"
        with open(ra_local, "wb") as f:
            ftp.retrbinary("RETR /dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg", f.write)
        ra_text = open(ra_local, "r").read()
        import re
        ra_text = re.sub(r'audio_latency\s*=\s*"[^"]*"', 'audio_latency = "256"', ra_text)
        ra_text = re.sub(r'video_vsync\s*=\s*"[^"]*"', 'video_vsync = "false"', ra_text)
        ra_text = re.sub(r'audio_sync\s*=\s*"[^"]*"', 'audio_sync = "true"', ra_text)
        ra_text = re.sub(r'audio_rate_control\s*=\s*"[^"]*"', 'audio_rate_control = "true"', ra_text)
        ra_text = re.sub(r'audio_max_timing_skew\s*=\s*"[^"]*"', 'audio_max_timing_skew = "0.150000"', ra_text)
        with open(ra_local, "w") as f:
            f.write(ra_text)
        upload_file_atomic(ftp, ra_local, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
        log("Updated CAVE00002 retroarch.cfg (audio_latency=256, audio_rate_control=true, audio_sync=true, video_vsync=false).")
    except Exception as e:
        log(f"Notice updating retroarch.cfg: {e}")

    # Clean old logs and bmp/ppm dumps
    for art in ["fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_flash_io.csv", "sh3_miss_pcs.txt", "fbneo-drc.log", "fbneo-ps3-memory.log", "fbneo_slow_frames.csv"]:
        for d in ["/dev_hdd0/tmp", "/dev_hdd0/game/CAVE00002/USRDIR"]:
            try:
                ftp.delete(f"{d}/{art}")
            except:
                pass

    try:
        for fn in ftp.nlst("/dev_hdd0/tmp/"):
            if fn.endswith(".bmp") or fn.endswith(".ppm"):
                try:
                    ftp.delete(fn if fn.startswith("/dev_hdd0/tmp/") else f"/dev_hdd0/tmp/{fn}")
                except:
                    pass
    except:
        pass

    ftp.quit()

    # 4. Launch CAVE00002 via webMAN /mount.ps3/dev_hdd0/game/CAVE00002/
    log("\n4. Launching CAVE00002 via webMAN /mount.ps3/dev_hdd0/game/CAVE00002/ ...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
    except Exception as e:
        log(f"Launch notice: {e}")

    # 5. Monitor Execution
    est_sec = int(FRAMES / 50.0 + 30)
    log(f"\n5. Monitoring benchmark execution (expected ~{est_sec}s for {FRAMES} frames)...")
    t_start = time.time()
    game_running_seen = False

    while True:
        time.sleep(3)
        elapsed = time.time() - t_start
        if elapsed > (est_sec + 180):
            log(f"ERROR: Execution timed out after {elapsed:.1f}s!")
            quit_to_xmb(IP)
            break

        online, is_xmb, info = check_webman(IP)
        if not online:
            log(f"  [{elapsed:.1f}s] Console connecting...")
            continue

        if not is_xmb:
            if not game_running_seen:
                log(f"  [{elapsed:.1f}s] Game process running on PS3.")
                game_running_seen = True
            else:
                if int(elapsed) % 20 < 4:
                    log(f"  [{elapsed:.1f}s] Game running normally...")
        else:
            if game_running_seen:
                log(f"  [{elapsed:.1f}s] Game completed and console cleanly returned to XMB!")
                break
            else:
                if int(elapsed) % 10 < 4:
                    log(f"  [{elapsed:.1f}s] Waiting for game to boot...")

    time.sleep(3) # Allow filesystem flush

    # 6. Retrieve Results
    log("\n6. Retrieving benchmark results via FTP...")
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

    # 7. Display Report
    report_file = BENCH_DIR / "fbneo_benchmark_report.txt"
    if report_file.exists():
        log("\n=========================================================================")
        log(f"  Hardware Benchmark Results: Muchi Muchi Pork! ({FRAMES} frames)         ")
        log("=========================================================================")
        print(report_file.read_text())

    # 8. Convert and Analyze Screenshots
    from PIL import Image
    art_dir = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")
    for b in sorted(bmps):
        try:
            png_path = b.with_suffix(".png")
            im = Image.open(b)
            im.save(png_path)
            # Also stage into brain artifact dir
            staged = art_dir / f"mmpork_linked_{b.stem}.png"
            im.save(staged)
            data = list(im.getdata())
            non_black = sum(1 for p in data if any(c > 16 for c in p[:3]))
            pct = (non_black / len(data)) * 100
            colors = len(im.getcolors(maxcolors=20000))
            log(f"  {b.name} -> {staged.name}: non-black={pct:.1f}%, unique_colors={colors}")
        except Exception as e:
            log(f"  Error converting {b.name}: {e}")

if __name__ == "__main__":
    main()
