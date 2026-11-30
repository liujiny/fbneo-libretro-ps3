#!/usr/bin/env python3
"""Stage 109 Hardware A/B Benchmark on Segment 10 (Stage 5 Boss Taisan).
Tests the exact same 3,600 frames from segment_9_end.state.
Compares against Stage 108 baseline (38.28 FPS / 26.12 ms / 3,946 misses).
"""
import sys, os, time, json, hashlib, io
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
out_dir = ROOT / 'reports/bench/stage109_segment10_ab'
out_dir.mkdir(parents=True, exist_ok=True)

# 1. Ensure XMB
print("[1] Ensuring console is at XMB...")
t.ensure_xmb_before_control_writes(IP)

# 2. Upload segment_9_end.state to fbneo_bench_state.bin
state_path = ROOT / 'reports/segments/segment_9/segment_9_end.state'
state_bytes = state_path.read_bytes()
print(f"[2] Uploading Segment 9 state ({len(state_bytes)} bytes) to PS3...")
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_bench_state.bin', state_bytes)

# 3. Clean tmp files
print("[3] Cleaning previous benchmark artifacts...")
for fn in ['fbneo_benchmark_report.txt', 'sh3_miss_pcs.txt', 'fbneo_frame_census.csv', 'frame_600.ppm']:
    t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

# 4. Write config
print("[4] Writing benchmark config (3600 frames)...")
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

# 5. Launch
print("[5] Launching Stage 109 on PS3...")
t.http_get(IP, '/mount.ps3/dev_hdd0/game/SSNE10001/')
while not t.app_running(IP):
    time.sleep(1)

print("Stage 109 Segment 10 Benchmark running! Monitoring 3600 frames...")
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

# 6. Collect artifacts
print("[6] Collecting benchmark artifacts...")
report_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_benchmark_report.txt')
assert report_bytes, "Report missing!"
(out_dir / 'fbneo_benchmark_report.txt').write_bytes(report_bytes)
report_text = report_bytes.decode('utf-8', errors='ignore')
print("\n" + report_text)

miss_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/sh3_miss_pcs.txt')
if miss_bytes:
    (out_dir / 'sh3_miss_pcs.txt').write_bytes(miss_bytes)

ppm_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/frame_600.ppm')
if ppm_bytes:
    (out_dir / 'frame_end.ppm').write_bytes(ppm_bytes)
    try:
        from PIL import Image
        im = Image.open(io.BytesIO(ppm_bytes))
        im.save(str(out_dir / 'frame_end.png'))
    except Exception as e:
        print(f"PPM convert error: {e}")

# Parse metrics
metrics = {}
for line in report_text.splitlines():
    if '=' in line and not line.startswith('['):
        k, v = line.split('=', 1)
        metrics[k.strip()] = v.strip()

print("\n=== Stage 108 vs Stage 109 A/B Comparison on Boss Taisan ===")
print(f"Stage 108: 38.28 FPS (26.12 ms avg) | Phase 0: 83,510 ms | Misses: 3,946 | User Free: 823 KB")
print(f"Stage 109: {metrics.get('emulation_fps')} FPS ({metrics.get('frame_time_avg_ms')} ms avg) | Phase 0: {metrics.get('phase_cpu_ms')} ms | User Free: {metrics.get('user_memory_final')} B")
