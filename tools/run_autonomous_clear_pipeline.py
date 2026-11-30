#!/usr/bin/env python3
"""Autonomous Segment-by-Segment Run & Clear Pipeline for DoDonPachi Dai-Fukkatsu.
- Runs 1-minute (3,600 frames) segments with auto-coin, rapid 6Hz auto-continue, auto-fire, and wiggle.
- Saves a new state at frame 3550 of each segment to /dev_hdd0/tmp/fbneo_bench_state.bin.
- Collects and analyzes slow frames (> 16.94 ms) and missed PCs for each segment.
- Chaining: next segment seamlessly loads the state saved by the previous segment.
- Iterates segment by segment until the game is cleared.
"""
import sys, os, time, json, hashlib, urllib.request, io, csv
from pathlib import Path
from collections import Counter

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
import ps3_autotest as t

IP = '192.168.2.231'
SEGMENTS_DIR = ROOT / 'reports/segments'
SEGMENTS_DIR.mkdir(parents=True, exist_ok=True)

def get_next_segment_index():
    existing = [int(p.name.split('_')[1]) for p in SEGMENTS_DIR.glob('segment_*') if p.name.split('_')[1].isdigit()]
    return max(existing, default=0) + 1

def run_segment(seg_idx, max_frames=3600, save_frame=3550):
    print(f"\n{'='*20} RUNNING SEGMENT {seg_idx} ({max_frames} frames) {'='*20}")
    seg_dir = SEGMENTS_DIR / f"segment_{seg_idx}"
    seg_dir.mkdir(parents=True, exist_ok=True)

    # 1. Ensure console is at XMB
    print("[1] Ensuring console is at XMB...")
    t.ensure_xmb_before_control_writes(IP)

    # 2. Verify state exists on PS3
    remote_state = '/dev_hdd0/tmp/fbneo_bench_state.bin'
    state_sz = t.ftp_size(IP, remote_state)
    print(f"[2] Current state on PS3 ({remote_state}): {state_sz} bytes")
    assert state_sz > 0, f"Savestate missing on PS3: {remote_state}"

    # 3. Clean previous run outputs
    print("[3] Cleaning previous benchmark artifacts...")
    for fn in [
        'fbneo_benchmark_report.txt',
        'sh3_miss_pcs.txt',
        'fbneo_frame_census.csv',
        'frame_600.ppm'
    ]:
        t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

    # 4. Write benchmark config for this segment
    print(f"[4] Writing benchmark config (frames={max_frames}, save_at={save_frame}, rapid 6Hz continue)...")
    bench_cfg = "\n".join([
        "enabled=1",
        f"max_frames={max_frames}",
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
        f"save_state_frame={save_frame}",
        "exit_after_frames=1",
        "log_window_frames=0",
        ""
    ])
    t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_benchmark.cfg', bench_cfg.encode())
    t.ftp_write(IP, '/dev_hdd0/tmp/fbneo_launch_game.txt', b'/dev_hdd0/ROMS/ddpdfk.zip\n')

    # 5. Launch game via webMAN
    print("[5] Launching game via webMAN...")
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

    print(f"Segment {seg_idx} running! Monitoring {max_frames} frames (~60-80s)...")
    start_time = time.time()
    while time.time() - start_time < 200:
        time.sleep(3)
        running = t.app_running(IP)
        elapsed = int(time.time() - start_time)
        print(f"Elapsed: {elapsed}s | Running: {running}", flush=True)
        if not running and elapsed > 10:
            print("Segment execution finished and returned to XMB!")
            break
    else:
        print("Warning: Benchmark timed out, attempting to exit app...")
        t.ensure_xmb_before_control_writes(IP)

    time.sleep(2)

    # 6. Collect benchmark artifacts
    print("[6] Collecting benchmark artifacts...")
    report_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_benchmark_report.txt')
    report_dict = {}
    if report_bytes:
        (seg_dir / 'fbneo_benchmark_report.txt').write_bytes(report_bytes)
        print("\n=== Segment Benchmark Report ===")
        report_text = report_bytes.decode('utf-8', errors='ignore')
        print(report_text)
        for line in report_text.splitlines():
            if '=' in line and not line.startswith('['):
                k, v = line.split('=', 1)
                report_dict[k.strip()] = v.strip()
    else:
        print("ERROR: fbneo_benchmark_report.txt not found!")

    miss_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/sh3_miss_pcs.txt')
    miss_pcs = []
    if miss_bytes:
        (seg_dir / 'sh3_miss_pcs.txt').write_bytes(miss_bytes)
        miss_pcs = [l.strip() for l in miss_bytes.decode('utf-8', errors='ignore').splitlines() if l.strip()]
        print(f"Recorded {len(miss_pcs)} missed PCs in Segment {seg_idx}")

    census_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/fbneo_frame_census.csv')
    census_rows = []
    if census_bytes:
        (seg_dir / 'fbneo_frame_census.csv').write_bytes(census_bytes)
        reader = csv.DictReader(census_bytes.decode('utf-8', errors='ignore').splitlines())
        census_rows = list(reader)
        print(f"Recorded {len(census_rows)} census frames in Segment {seg_idx}")

    # 7. Backup the newly saved state from this segment
    print("[7] Backing up newly saved state and screen from PS3...")
    new_state_bytes = t.ftp_read(IP, remote_state)
    if new_state_bytes:
        state_file = seg_dir / f"segment_{seg_idx}_end.state"
        state_file.write_bytes(new_state_bytes)
        state_sha = hashlib.sha256(new_state_bytes).hexdigest()
        print(f"Saved new segment state: {state_file} ({len(new_state_bytes)} bytes, SHA256: {state_sha})")
    else:
        print("Warning: Could not read remote savestate!")

    ppm_bytes = t.ftp_read(IP, '/dev_hdd0/tmp/frame_600.ppm')
    if ppm_bytes:
        ppm_file = seg_dir / 'frame_end.ppm'
        ppm_file.write_bytes(ppm_bytes)
        try:
            from PIL import Image
            im = Image.open(io.BytesIO(ppm_bytes))
            im.save(str(seg_dir / 'frame_end.png'))
            print(f"Saved segment end screenshot: {seg_dir / 'frame_end.png'}")
        except Exception as e:
            print(f"Could not convert ppm to png: {e}")

    # Clean test configs on PS3
    for fn in ['fbneo_benchmark.cfg', 'fbneo_launch_game.txt']:
        t.ftp_delete(IP, f'/dev_hdd0/tmp/{fn}')

    # 8. Detailed Slow Frame & Bottleneck Analysis
    analysis = {
        'segment': seg_idx,
        'wall_fps': float(report_dict.get('wall_fps', 0)),
        'emulation_fps': float(report_dict.get('emulation_fps', 0)),
        'frame_time_avg_ms': float(report_dict.get('frame_time_avg_ms', 0)),
        'frame_time_max_ms': float(report_dict.get('frame_time_max_ms', 0)),
        'allocation_failures': int(report_dict.get('allocation_failures', 0)),
        'non_black_pixel_ratio': report_dict.get('non_black_pixel_ratio', '0%'),
        'miss_count': len(miss_pcs),
        'slow_frames_over_16_94ms': 0,
        'slow_frames_over_20ms': 0,
        'slow_frames_over_25ms': 0,
        'top_miss_pages': []
    }

    if census_rows:
        times = [float(r['total_us'])/1000.0 for r in census_rows]
        analysis['slow_frames_over_16_94ms'] = sum(1 for t in times if t > 16.94)
        analysis['slow_frames_over_20ms'] = sum(1 for t in times if t > 20.0)
        analysis['slow_frames_over_25ms'] = sum(1 for t in times if t > 25.0)

    if miss_pcs:
        page_counts = Counter(int(p, 16) >> 12 for p in miss_pcs)
        analysis['top_miss_pages'] = [(f"0x{p:05x}", cnt) for p, cnt in page_counts.most_common(10)]

    (seg_dir / 'analysis.json').write_text(json.dumps(analysis, indent=2))
    print(f"\n=== Segment {seg_idx} Summary ===")
    print(f"  Emulation FPS: {analysis['emulation_fps']:.2f} FPS (avg {analysis['frame_time_avg_ms']:.2f} ms)")
    print(f"  Wall FPS:      {analysis['wall_fps']:.2f} FPS")
    print(f"  Peak Max:      {analysis['frame_time_max_ms']:.2f} ms")
    print(f"  Missed PCs:    {analysis['miss_count']}")
    if analysis['top_miss_pages']:
        print(f"  Top Miss Pages: {analysis['top_miss_pages'][:5]}")
    print(f"  Slow frames > 16.94ms: {analysis['slow_frames_over_16_94ms']} / {len(census_rows)}")

    return analysis

if __name__ == '__main__':
    target_seg = int(sys.argv[1]) if len(sys.argv) > 1 else get_next_segment_index()
    res = run_segment(target_seg)
