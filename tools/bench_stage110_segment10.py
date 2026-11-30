#!/usr/bin/env python3
"""Stage 110 Hardware Benchmark on Segment 10 (Stage 5 Boss Taisan).
Tests the exact same 3,600 frames from segment_9_end.state.
Validates if single-frame peak is optimized within 20ms and disk latency is eliminated.
"""
import sys, os, time, json, hashlib, io
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
out_dir = ROOT / 'reports/bench/stage110_segment10_ab'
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

# 4. Write config (3600 frames = 1 full minute of Boss Taisan battle)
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
print("[5] Launching Stage 110 on PS3...")
t.http_get(IP, '/mount.ps3/dev_hdd0/game/SSNE10001/')
while not t.app_running(IP):
    time.sleep(1)

print("Stage 110 Segment 10 Benchmark running! Monitoring 3600 frames...")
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

census_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_frame_census.csv')
if census_bytes:
    (out_dir / 'fbneo_frame_census.csv').write_bytes(census_bytes)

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

print("\n=== Stage 109 vs Stage 110 A/B Comparison on Boss Taisan ===")
print(f"Stage 109: 52.96 FPS (18.88 ms avg) | Max Frame: 41.104 ms | User Free: 430 KB")
print(f"Stage 110: {metrics.get('emulation_fps')} FPS ({metrics.get('frame_time_avg_ms')} ms avg) | Max Frame: {metrics.get('frame_time_max_ms')} ms (at frame {metrics.get('frame_time_max_frame')}, cpu={metrics.get('frame_time_max_cpu_ms')} ms, audio={metrics.get('frame_time_max_audio_ms')} ms) | User Free: {metrics.get('user_memory_final')} B")
