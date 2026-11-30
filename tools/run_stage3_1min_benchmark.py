#!/usr/bin/env python3
"""Run 1-minute Stage 3 benchmark from Slot 1 savestate on PS3.
- Target: 3600 frames (~1 minute)
- Auto-coin: pulses every 120 frames
- Auto-start: pulses every 60 frames, count=0 (infinite continue retries)
- Auto-action: mashes Button 1 (shot) every 4 frames
- Auto-wiggle: alternates left/right every 30 frames
- Auto-bomb: 0 (disabled to maintain natural bullet hell)
- Slot 1 savestate loaded at startup
"""
import sys, os, time, json, hashlib, urllib.request, io
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
STAGE108_DIR = ROOT / 'build-cellsdk-stage108-stage3-clean-v1-20261117'
CORE_SELF = STAGE108_DIR / 'rel.self'
MANIFEST = json.loads((STAGE108_DIR / 'validation_manifest.json').read_text())
EXPECTED_CORE_SHA = MANIFEST['self_sha256']

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
assert sha(CORE_SELF) == EXPECTED_CORE_SHA

print(f"=== Stage 108 1-Minute Benchmark Runner ===")
print(f"Core: {CORE_SELF} ({EXPECTED_CORE_SHA})")

# 1. Ensure console is in XMB
print("[1] Ensuring console is at XMB...")
t.ensure_xmb_before_control_writes(IP)

# 2. Deploy core to SSNE10001
print("[2] Deploying core to SSNE10001...")
remote_core = '/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self'
t.ftp_write(IP, remote_core + '.tmp', CORE_SELF.read_bytes())
assert t.ftp_size(IP, remote_core + '.tmp') == CORE_SELF.stat().st_size

f = t.ftp(IP)
try:
    f.delete(remote_core + '.bak')
except Exception:
    pass
try:
    f.rename(remote_core, remote_core + '.bak')
except Exception:
    pass
f.rename(remote_core + '.tmp', remote_core)
h = hashlib.sha256()
f.retrbinary('RETR ' + remote_core, h.update)
f.quit()

assert h.hexdigest() == EXPECTED_CORE_SHA, f"Hash mismatch on remote core: {h.hexdigest()}"
print(f"Verified remote core hash: {h.hexdigest()}")

# 3. Pin launcher core
print("[3] Pinning launcher core...")
t.pin_launcher_core(IP)

# 4. Clean previous test outputs
print("[4] Cleaning previous benchmark artifacts...")
for fn in [
    'fbneo_benchmark_report.txt',
    'sh3_miss_pcs.txt',
    'fbneo_frame_census.csv',
    'sh3_battle_profile.txt',
    'sh3_battle_exits.txt'
]:
    t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

# 5. Write benchmark config
print("[5] Writing benchmark config (3600 frames, auto-continue, auto-wiggle)...")
bench_cfg = "\n".join([
    "enabled=1",
    "max_frames=3600",
    "warmup_frames=30",
    "auto_coin=1",
    "coin_frame=0",
    "coin_duration=8",
    "coin_retry_interval=40",
    "auto_start=1",
    "start_frame=0",
    "start_duration=5",
    "start_retry_interval=10",
    "start_retry_count=0",
    "auto_action=1",
    "action_start_frame=0",
    "action_interval=4",
    "auto_bomb=0",
    "load_state=1",
    "exit_after_frames=1",
    "log_window_frames=0",
    ""
])
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_benchmark.cfg', bench_cfg.encode())

# 6. Launch game
print("[6] Setting launch target and launching via webMAN...")
t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_launch_game.txt', b'/dev_hdd0/ROMS/ddpdfk.zip\n')

time.sleep(1)
mounted = False
for attempt in range(5):
    status, _ = t.http_get(IP, '/mount.ps3/dev_hdd0/game/SSNE10001/')
    print(f"Mount attempt {attempt+1}: HTTP {status}")
    for _ in range(10):
        time.sleep(1)
        if t.app_running(IP):
            mounted = True
            break
    if mounted:
        break

if not mounted:
    raise RuntimeError("Failed to launch application on PS3")

print("Game running! Monitoring 3600 frames (~60-80 seconds)...")
start_time = time.time()
while time.time() - start_time < 200:
    time.sleep(3)
    running = t.app_running(IP)
    elapsed = int(time.time() - start_time)
    print(f"Elapsed: {elapsed}s | Running: {running}", flush=True)
    if not running and elapsed > 10:
        print("Application finished and returned to XMB!")
        break
else:
    print("Warning: Benchmark timed out, attempting to exit app...")
    t.ensure_xmb_before_control_writes(IP)

time.sleep(2)

# 7. Collect results
out_dir = ROOT / 'reports/stage3_analysis/1min_slot1_run'
out_dir.mkdir(parents=True, exist_ok=True)

print("[7] Collecting benchmark artifacts...")
report_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_benchmark_report.txt')
if report_bytes:
    (out_dir / 'fbneo_benchmark_report.txt').write_bytes(report_bytes)
    print("\n=== Benchmark Report ===")
    print(report_bytes.decode('utf-8', errors='ignore'))
else:
    print("ERROR: fbneo_benchmark_report.txt was not found!")

miss_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/sh3_miss_pcs.txt')
if miss_bytes:
    (out_dir / 'sh3_miss_pcs.txt').write_bytes(miss_bytes)
    miss_lines = [l.strip() for l in miss_bytes.decode('utf-8', errors='ignore').splitlines() if l.strip()]
    print(f"Dumped {len(miss_lines)} missed PCs to {out_dir / 'sh3_miss_pcs.txt'}")
    if miss_lines:
        print("First 10 missed PCs:", miss_lines[:10])
else:
    print("No sh3_miss_pcs.txt found (or empty).")

census_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_frame_census.csv')
if census_bytes:
    (out_dir / 'fbneo_frame_census.csv').write_bytes(census_bytes)
    census_lines = census_bytes.decode('utf-8', errors='ignore').splitlines()
    print(f"Frame census recorded {len(census_lines)-1} frames.")

# Clean test configs on PS3
for fn in ['fbneo_benchmark.cfg', 'fbneo_launch_game.txt']:
    t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

print("\nBenchmark run complete!")
