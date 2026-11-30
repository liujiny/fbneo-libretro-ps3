#!/usr/bin/env python3
import sys, io, ftplib, time, hashlib, os
from pathlib import Path

sys.path.insert(0, "tools")
import ps3_autotest as t

ip = "192.168.2.230"
base = "/dev_hdd0/tmp/"

tag = sys.argv[1] if len(sys.argv) > 1 else "visual"
dump_shots = [1, 10, 50, 500, 1000] if tag == "visual" else []

out_dir = Path("reports/bench/ddpdfk-state9-1000") / tag
out_dir.mkdir(parents=True, exist_ok=True)

def get(f, n):
    b = io.BytesIO()
    try:
        f.retrbinary("RETR " + base + n, b.write)
    except ftplib.error_perm as e:
        if str(e).startswith("550"):
            return None
        raise
    return b.getvalue()

def put(f, n, b):
    f.storbinary("STOR " + base + n, io.BytesIO(b), 262144)

cfg_name = "ddpfk_benchmark.cfg"
dump_name = "ddpfk_dump_frames.txt"
state_name = "fbneo_bench_state.bin"

print(f"=== Starting PS3 ddpdfk.state9 1000-frame run ({tag}) ===")
assert t.app_running(ip) is False, "PS3 app is already running!"

# Check current installed core
with t.ftp(ip) as f:
    target_core = "/dev_hdd0/game/CAVE00001/USRDIR/cores/ddpdfk_audio.self"
    h = hashlib.sha256()
    f.retrbinary("RETR " + target_core, h.update, 262144)
    core_sha = h.hexdigest()
    print("Installed CAVE00001 core SHA256:", core_sha)
    assert core_sha == "870778c7873e9660efaf42d427e3eeb0541b743ca407314475f84985cd338804", f"Unexpected core SHA: {core_sha}"

    old_cfg = get(f, cfg_name)
    old_dump = get(f, dump_name)
    assert get(f, state_name) is None, "fbneo_bench_state.bin already exists in tmp!"
    old_report = get(f, "fbneo_benchmark_report.txt")

state_local_path = "reports/bench/ddpdfk.state9"
assert os.path.exists(state_local_path), f"Missing {state_local_path}"

try:
    with t.ftp(ip) as f:
        print("Uploading state9 to /dev_hdd0/tmp/fbneo_bench_state.bin...")
        with open(state_local_path, "rb") as h_file:
            f.storbinary("STOR " + base + state_name, h_file, 262144)
        
        # Verify uploaded state SHA
        h_check = hashlib.sha256()
        f.retrbinary("RETR " + base + state_name, h_check.update, 262144)
        with open(state_local_path, "rb") as h_file:
            expected_sha = hashlib.sha256(h_file.read()).hexdigest()
        assert h_check.hexdigest() == expected_sha, "Uploaded state checksum mismatch!"
        print("Uploaded state verified (SHA:", expected_sha[:16], "...)")

        if dump_shots:
            put(f, dump_name, (" ".join(map(str, dump_shots)) + "\n").encode())
        else:
            put(f, dump_name, b"")

        cfg_content = (
            b"enabled=1\n"
            b"max_frames=1000\n"
            b"warmup_frames=1\n"
            b"log_window_frames=120\n"
            b"census_start_frame=1\n"
            b"census_frames=1000\n"
            b"load_state=1\n"
            b"auto_coin=1\n"
            b"coin_frame=2\n"
            b"coin_duration=4\n"
            b"coin_retry_interval=120\n"
            b"auto_start=1\n"
            b"start_frame=2\n"
            b"start_duration=4\n"
            b"start_retry_interval=60\n"
            b"start_retry_count=0\n"
            b"auto_action=1\n"
            b"action_start_frame=1\n"
            b"action_interval=2\n"
            b"auto_bomb=0\n"
            b"exit_after_frames=1\n"
        )
        put(f, cfg_name, cfg_content)

    print("Triggering launch via webMAN /play.ps3?CAVE00001 ...")
    code, resp = t.http_get(ip, "/play.ps3?CAVE00001")
    print(f"Launch response: HTTP {code}")

    for i in range(25):
        if t.app_running(ip) is True:
            print(f"App running confirmed at retry {i+1}")
            break
        time.sleep(2)
    else:
        raise RuntimeError("Launch unconfirmed!")

    print("Waiting for benchmark completion and return to XMB (timeout 300s)...")
    assert t.wait_for_xmb(ip, 300), "PS3 did not return to XMB within timeout!"
    print("PS3 returned to XMB!")

    # Fetch outputs
    with t.ftp(ip) as f:
        report = get(f, "fbneo_benchmark_report.txt")
        assert report and b"game=ddpdfk\n" in report, "fbneo_benchmark_report.txt missing or invalid!"
        assert report != old_report, "New report identical to old report!"
        (out_dir / "fbneo_benchmark_report.txt").write_bytes(report)
        print("Report retrieved successfully!")
        print(report.decode()[:500])

        files_to_get = [
            "fbneo_frame_census.csv",
            "fbneo_flash_io.csv",
            "fbneo-ps3-memory.log",
            "fbneo-drc.log",
            "epic12_spu_batch.log",
        ] + [f"fbneo_frame_{s}.bmp" for s in dump_shots]

        for fname in files_to_get:
            b_data = get(f, fname)
            if b_data:
                (out_dir / fname).write_bytes(b_data)
                print(f"Retrieved {fname} ({len(b_data)} bytes)")

finally:
    # Always clean up and restore manual config
    print("Cleaning up temporary benchmark files on PS3...")
    if t.app_running(ip) is False:
        with t.ftp(ip) as f:
            try: f.delete(base + state_name)
            except Exception: pass
            
            try: f.delete(base + dump_name)
            except Exception: pass

            # Restore clean manual cfg
            clean_cfg = b"enabled=0\nauto_coin=0\nauto_start=0\nauto_action=0\nexit_after_frames=0\n"
            put(f, cfg_name, clean_cfg)
            print("ddpfk_benchmark.cfg restored to enabled=0")
    print(f"=== PS3 ddpdfk.state9 run ({tag}) complete! ===")
