#!/usr/bin/env python3
"""Stage 117 Hardware Benchmark on Segment 10 (Stage 5 Boss Taisan).
Tests the exact same 3,600 frames from segment_9_end.state.
Validates:
1. Available user memory (target > 15 MB, keeping 112 slab ceiling + BSS reclaim).
2. Elimination of uncompiled logic fallbacks via 487 superblocks (~62,600 instructions) covering
   100% of Boss miss pages AND all 29 player weapon/bullet logic pages (Type-A, B, C, Bomb/Strong/Power).
3. Benchmark FPS, frame time, and remaining uncompiled misses on Boss Taisan.
"""
import sys, os, time, json, hashlib, io
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
out_dir = ROOT / 'reports/bench/stage117_segment10_ab'
out_dir.mkdir(parents=True, exist_ok=True)

# 1. Ensure XMB
print("[1] Ensuring console is at XMB...")
t.ensure_xmb_before_control_writes(IP)

import ftplib

def upload_file_atomic(ftp, local_path, remote_path):
    local_path = Path(local_path)
    total_size = local_path.stat().st_size
    remote_tmp = remote_path + ".upload"
    for attempt in range(1, 4):
        try: ftp.delete(remote_tmp)
        except: pass
        try:
            with open(local_path, "rb") as f:
                ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256*1024)
            rem_size = ftp.size(remote_tmp)
            if rem_size == total_size:
                try: ftp.delete(remote_path)
                except: pass
                ftp.rename(remote_tmp, remote_path)
                print(f"Successfully deployed {remote_path} ({rem_size} bytes)")
                return
        except Exception as e:
            print(f"Upload attempt {attempt} failed: {e}")
            time.sleep(2)
    raise RuntimeError(f"Failed to upload {remote_path}")

# 2. Deploy Stage 117 Core to BOTH SSNE10001 and CAVE00001
core_path = ROOT / 'build-cellsdk-stage117-universal-v1-20261117/rel.self'
assert core_path.exists(), f"Core {core_path} missing!"
core_sha = hashlib.sha256(core_path.read_bytes()).hexdigest()
print(f"[2] Deploying Stage 117 core ({core_path.stat().st_size} bytes, sha256={core_sha[:16]}...)")

ftp = ftplib.FTP(IP, timeout=30)
ftp.login()
upload_file_atomic(ftp, core_path, '/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self')
upload_file_atomic(ftp, core_path, '/dev_hdd0/game/CAVE00001/USRDIR/cores/fbneo_libretro_psl1ght.self')
ftp.quit()

salamander_cfg_ssne = b'libretro_path = "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
salamander_cfg_cave = b'libretro_path = "/dev_hdd0/game/CAVE00001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
t.ftp_write(IP, '/dev_hdd0/game/SSNE10001/USRDIR/retroarch-salamander.cfg', salamander_cfg_ssne)
t.ftp_write(IP, '/dev_hdd0/game/CAVE00001/USRDIR/retroarch-salamander.cfg', salamander_cfg_cave)
print("Updated retroarch-salamander.cfg on both packages.")

# 3. Upload Segment 9 state
state_path = ROOT / 'reports/segments/segment_9/segment_9_end.state'
state_bytes = state_path.read_bytes()
print(f"[3] Uploading Segment 9 state ({len(state_bytes)} bytes) to PS3...")
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_bench_state.bin', state_bytes)

# 4. Clean tmp files
print("[4] Cleaning previous benchmark artifacts...")
for fn in ['fbneo_benchmark_report.txt', 'sh3_miss_pcs.txt', 'fbneo_frame_census.csv', 'frame_600.ppm', 'fbneo-ps3-memory.log']:
    t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

# 5. Write config (3600 frames = 1 full minute of Boss Taisan battle)
print("[5] Writing benchmark config (3600 frames)...")
cfg = "\n".join([
    "enabled=1",
    "max_frames=3600",
    "warmup_frames=30",
    "auto_coin=1",
    "coin_retry_interval=40",
    "coin_duration=8",
    "auto_start=1",
    "start_retry_interval=10",
    "start_duration=5",
    "start_retry_count=0",
    "auto_action=1",
    "action_interval=4",
    "load_state=1",
    "exit_after_frames=1",
    ""
])
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_benchmark.cfg', cfg.encode())
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_launch_game.txt', b'/dev_hdd0/ROMS/ddpdfk.zip\n')

# 6. Launch
print("[6] Launching Stage 117 on PS3 via webMAN...")
t.http_get(IP, '/mount.ps3/dev_hdd0/game/SSNE10001/')
while not t.app_running(IP):
    time.sleep(1)

print("Stage 117 Segment 10 Benchmark running! Monitoring 3600 frames...")
start_t = time.time()
while time.time() - start_t < 200:
    time.sleep(3)
    running = t.app_running(IP)
    elapsed = int(time.time() - start_t)
    print(f"Elapsed: {elapsed}s | Running: {running}", flush=True)
    if not running and elapsed > 10:
        print("Benchmark finished and returned to XMB!")
        break
else:
    print("Warning: Benchmark timed out!")
    t.ensure_xmb_before_control_writes(IP)

time.sleep(2)

# 7. Collect artifacts
print("[7] Collecting benchmark artifacts...")
report_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_benchmark_report.txt')
assert report_bytes, "Report missing!"
(out_dir / 'fbneo_benchmark_report.txt').write_bytes(report_bytes)
report_text = report_bytes.decode('utf-8', errors='ignore')
print("\n" + report_text)

census_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_frame_census.csv')
if census_bytes:
    (out_dir / 'fbneo_frame_census.csv').write_bytes(census_bytes)
    print(f"Downloaded frame census ({len(census_bytes)} bytes)")

miss_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/sh3_miss_pcs.txt')
if miss_bytes:
    (out_dir / 'sh3_miss_pcs.txt').write_bytes(miss_bytes)
    miss_lines = [l.strip() for l in miss_bytes.decode('utf-8', errors='ignore').splitlines() if l.strip()]
    print(f"Stage 117 uncompiled miss count: {len(miss_lines)}")
else:
    print("Stage 117 uncompiled miss count: 0 (No sh3_miss_pcs.txt created)")

mem_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo-ps3-memory.log')
if mem_bytes:
    (out_dir / 'fbneo-ps3-memory.log').write_bytes(mem_bytes)
    print("Memory log:\n" + mem_bytes.decode('utf-8', errors='replace'))

ppm_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/frame_600.ppm')
if ppm_bytes:
    (out_dir / 'frame_600.ppm').write_bytes(ppm_bytes)
    print(f"Downloaded screenshot ({len(ppm_bytes)} bytes)")

print("\n=== Stage 117 Benchmark Complete ===")
