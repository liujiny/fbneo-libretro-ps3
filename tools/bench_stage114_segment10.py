#!/usr/bin/env python3
"""Stage 114 Hardware Benchmark on Segment 10 (Stage 5 Boss Taisan).
Tests the exact same 3,600 frames from segment_9_end.state.
Validates:
1. Available user memory (target > 15 MB, keeping 112 slab ceiling + BSS reclaim).
2. Elimination of uncompiled logic fallbacks via 374 superblocks (47,308 instructions) covering 100% of Boss miss pages.
3. Reduction of peak frame time toward < 20 ms.
"""
import sys, os, time, json, hashlib, io
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
out_dir = ROOT / 'reports/bench/stage114_segment10_ab'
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

# 2. Deploy Stage 114 Core to BOTH SSNE10001 and CAVE00001
core_path = ROOT / 'build-cellsdk-stage114-all-boss-v1-20261117/rel.self'
assert core_path.exists(), f"Core {core_path} missing!"
core_sha = hashlib.sha256(core_path.read_bytes()).hexdigest()
print(f"[2] Deploying Stage 114 core ({core_path.stat().st_size} bytes, sha256={core_sha[:16]}...)")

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
print("[6] Launching Stage 114 on PS3...")
t.http_get(IP, '/mount.ps3/dev_hdd0/game/SSNE10001/')
while not t.app_running(IP):
    time.sleep(1)

print("Stage 114 Segment 10 Benchmark running! Monitoring 3600 frames...")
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

miss_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/sh3_miss_pcs.txt')
if miss_bytes:
    (out_dir / 'sh3_miss_pcs.txt').write_bytes(miss_bytes)

mem_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo-ps3-memory.log')
if mem_bytes:
    (out_dir / 'fbneo-ps3-memory.log').write_bytes(mem_bytes)

try:
    ppm_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/frame_600.ppm')
    if ppm_bytes:
        (out_dir / 'frame_end.ppm').write_bytes(ppm_bytes)
        from PIL import Image
        im = Image.open(io.BytesIO(ppm_bytes))
        im.save(str(out_dir / 'frame_end.png'))
except Exception as e:
    print(f"PPM read error (non-fatal): {e}")

# Parse metrics
metrics = {}
for line in report_text.splitlines():
    if '=' in line and not line.startswith('['):
        k, v = line.split('=', 1)
        metrics[k.strip()] = v.strip()

print("\n=== Stage 110 vs Stage 112 vs Stage 113 vs Stage 114 Comparison on Boss Taisan ===")
print(f"Stage 110: 53.48 FPS (18.70 ms avg) | Max Frame: 42.809 ms (CPU 41.56 ms) | User Free: 430 KB    | Fallbacks: 139 | Miss PCs: 3,037")
print(f"Stage 112: 57.54 FPS (17.38 ms avg) | Max Frame: 32.833 ms (CPU 31.83 ms) | User Free: 19,304 KB | Fallbacks: 141 | Miss PCs: 1,613")
print(f"Stage 113: 58.49 FPS (17.10 ms avg) | Max Frame: 27.254 ms (CPU 26.11 ms) | User Free: 18,148 KB | Fallbacks: 123 | Miss PCs: 845")
print(f"Stage 114: {metrics.get('emulation_fps')} FPS ({metrics.get('frame_time_avg_ms')} ms avg) | Max Frame: {metrics.get('frame_time_max_ms')} ms (CPU {metrics.get('frame_time_max_cpu_ms')} ms, Audio {metrics.get('frame_time_max_audio_ms')} ms) | User Free: {int(metrics.get('user_memory_final', 0)) // 1024} KB | Fallbacks: {metrics.get('fallback_count')} | Miss PCs: {len(miss_bytes.splitlines()) if miss_bytes else '0'}")
