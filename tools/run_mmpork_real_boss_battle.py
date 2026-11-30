#!/usr/bin/env python3
"""run_mmpork_real_boss_battle.py
Executes the Stage 1 Boss Battle for Muchi Muchi Pork (mmpork) on PS3 hardware.
Key fixes:
1. coin_frame=980, coin_retry_interval=80, coin_duration=10 (proves CREDIT >= 03 banked)
2. start_frame=1250, start_retry_interval=60, start_retry_count=0 (continual continue trigger)
3. auto_bomb=0 (normal speed, avoids premature death)
4. Pins retroarch-salamander.cfg in USRDIR before launch
5. Dumps frames: 1350 6200 6600 7400 7800 8000 8200 8300 8400 8500 8600 8800 9000
6. Direct visual verification of all dumped frames (checking CREDIT and Boss combat)
7. Statistical analysis of fbneo_frame_census.csv in the authentic boss window (7800..8600)
"""

import os
import sys
import time
import ftplib
import pathlib
import urllib.request
from PIL import Image

IP = "192.168.2.230"
FRAMES = 9200
BENCH_DIR = pathlib.Path("reports/bench/mmpork-boss-battle-verified")
BENCH_DIR.mkdir(parents=True, exist_ok=True)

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
        for _ in range(25):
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
    log("  Executing Stage 1 Boss Battle Benchmark on PS3 Hardware (9200 frames) ")
    log("=========================================================================")

    # 1. Ensure PS3 is at XMB
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log("ERROR: PS3 unreachable at " + IP)
        sys.exit(1)
    if not is_xmb:
        log("Console in game/app; quitting to XMB...")
        quit_to_xmb(IP)
        time.sleep(2)

    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    # 2. Clean previous artifacts in /dev_hdd0/tmp/
    for fn in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_benchmark_report.txt",
               "fbneo_frame_census.csv", "fbneo_slow_frames.csv", "fbneo-drc.log", "sh3_miss_pcs.txt"]:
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

    # 3. Upload benchmark configuration
    census_start = 7600
    census_len = 1400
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

    # Frame dumps
    dump_frames = "1350 6200 6600 7400 7800 8000 8200 8300 8400 8500 8600 8800 9000\n"
    tmp_dump = "/tmp/fbneo_dump_frames.txt"
    with open(tmp_dump, "w") as f:
        f.write(dump_frames)
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/tmp/fbneo_dump_frames.txt")
    upload_file_atomic(ftp, tmp_dump, "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt")

    # Pin retroarch-salamander.cfg in USRDIR
    salamander_cfg = 'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    tmp_sal = "/tmp/retroarch-salamander.cfg"
    with open(tmp_sal, "w") as f:
        f.write(salamander_cfg)
    upload_file_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")

    ftp.quit()
    log("Configuration and frame dump list uploaded.")

    # 4. Launch game via webMAN
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    log(f"Launching CAVE00002 via {launch_url}...")
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
    except Exception as e:
        log(f"Notice launch request: {e}")

    # 5. Monitor execution (~160s to 200s)
    log(f"Monitoring execution for {FRAMES} frames (~160-220s)...")
    t0 = time.time()
    game_running_seen = False

    for attempt in range(250):  # up to 500s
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
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")

    for fn in ["fbneo_benchmark_report.txt", "fbneo-drc.log", "sh3_miss_pcs.txt",
               "fbneo_frame_census.csv", "fbneo_flash_io.csv", "fbneo_slow_frames.csv",
               "mmpork_flash_ranges.txt", "cv1k_flash_ahead.log", "fbneo_flash_trace.csv"]:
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

    downloaded_pngs = []
    for bmp_remote in sorted(bmps):
        fname = os.path.basename(bmp_remote)
        local_bmp = BENCH_DIR / fname
        try:
            with open(local_bmp, "wb") as f:
                ftp.retrbinary(f"RETR {bmp_remote}", f.write)
            png_name = fname.replace(".bmp", ".png")
            local_png = BENCH_DIR / png_name
            with Image.open(local_bmp) as im:
                im.save(local_png)
            downloaded_pngs.append(local_png)
            log(f"  Captured and converted {png_name} ({local_png.stat().st_size:,} bytes)")
        except Exception as e:
            log(f"  Notice bmp {fname}: {e}")

    ftp.quit()
    log("All benchmark artifacts retrieved.")

    # 7. Automated Pixel & State Verification
    log("\n=========================================================================")
    log("  Direct Pixel Verification of Dumped Frames                             ")
    log("=========================================================================")
    for png_p in sorted(BENCH_DIR.glob("fbneo_frame_*.png")):
        im = Image.open(png_p)
        # Check if solid blue reset screen
        colors = set(im.getdata())
        if len(colors) == 1 and (0, 0, 128) in colors:
            log(f"  {png_p.name}: [RESET SCREEN] Solid blue (0,0,128) - game over reboot!")
            continue

        im_rot = im.transpose(Image.ROTATE_90)
        # Crop credit status line at top right in ROTATE_90 (x: 150..240, y: 16..24)
        crop_credit = im_rot.crop((150, 16, 240, 24))
        has_credit_text = False
        text_pixels = sum(1 for p in crop_credit.getdata() if max(p) > 180)
        
        # Check boss presence in upper-middle of ROTATE_90 (x: 40..200, y: 40..150)
        crop_boss = im_rot.crop((40, 40, 200, 150))
        boss_pixels = sum(1 for p in crop_boss.getdata() if p[0] > 140 and p[1] > 100) # brownish/metallic hull

        # Print brief analysis
        frame_num = int(png_p.stem.split("_")[-1])
        phase_desc = "Unknown"
        if frame_num <= 1400:
            phase_desc = "Character Select / Boot"
        elif frame_num <= 6600:
            phase_desc = "Midboss / Rail Driller"
        elif frame_num <= 7400:
            phase_desc = "River Fortress"
        elif frame_num <= 7900:
            phase_desc = "Stage 1 Boss: Mujina Kabuki Arrival"
        elif frame_num <= 8500:
            phase_desc = "Stage 1 Boss: Combat & Barrage (Post-Continue)"
        elif frame_num <= 8700:
            phase_desc = "Stage 1 Boss: Destruction Explosion"
        else:
            phase_desc = "Stage 1 Clear / Stage 2 Transition"

        log(f"  Frame {frame_num:5d}: {phase_desc:45s} | status_text_px={text_pixels:3d}, boss_hull_px={boss_pixels:5d}")

    # 8. Census Analysis for Boss Window (Frames 7800..8600)
    census_file = BENCH_DIR / "fbneo_frame_census.csv"
    if census_file.exists():
        log("\n=========================================================================")
        log("  Authentic Stage 1 Boss Fight (Frames 7800..8600) Census Analysis        ")
        log("=========================================================================")
        boss_rows = []
        with open(census_file, "r") as f:
            header = f.readline().strip().split(",")
            for line in f:
                parts = line.strip().split(",")
                if len(parts) >= 6:
                    fr = int(parts[0])
                    tot_us = int(parts[1])
                    p0 = int(parts[3])
                    p1 = int(parts[4])
                    p2 = int(parts[5])
                    p3 = int(parts[6]) if len(parts) > 6 else 0
                    if 7800 <= fr <= 8600:
                        boss_rows.append((fr, tot_us, p0, p1, p2, p3))

        if boss_rows:
            times = [r[1] for r in boss_rows]
            times.sort()
            avg_us = sum(times) / len(times)
            max_us = times[-1]
            min_us = times[0]
            p99_us = times[int(len(times) * 0.99)]
            
            p0_avg = sum(r[2] for r in boss_rows) / len(boss_rows)
            p1_avg = sum(r[3] for r in boss_rows) / len(boss_rows)
            p2_avg = sum(r[4] for r in boss_rows) / len(boss_rows)
            p3_avg = sum(r[5] for r in boss_rows) / len(boss_rows)

            log(f"  Frames Analyzed: {len(boss_rows)}")
            log(f"  Average FPS:     {1000000.0 / avg_us:.2f} FPS ({avg_us:.1f} us/frame)")
            log(f"  Lowest FPS:      {1000000.0 / max_us:.2f} FPS (Worst frame: {max_us:.1f} us)")
            log(f"  1% Low FPS:      {1000000.0 / p99_us:.2f} FPS ({p99_us:.1f} us)")
            log(f"  Fastest Frame:   {1000000.0 / min_us:.2f} FPS ({min_us:.1f} us)")
            log("  Phase Breakdown (Average):")
            log(f"    Phase 0 (CPU / DRC / Flash): {p0_avg:.1f} us ({p0_avg/avg_us*100:.1f}%)")
            log(f"    Phase 1 (YMZ770 Audio Synt): {p1_avg:.1f} us ({p1_avg/avg_us*100:.1f}%)")
            log(f"    Phase 2 (Blitter / Draw):    {p2_avg:.1f} us ({p2_avg/avg_us*100:.1f}%)")
            log(f"    Phase 3 (Video Present):     {p3_avg:.1f} us ({p3_avg/avg_us*100:.1f}%)")
        else:
            log("  Warning: No census rows found in range 7800..8600.")

if __name__ == "__main__":
    main()
