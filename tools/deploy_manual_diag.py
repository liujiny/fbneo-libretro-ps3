import sys, os, io, hashlib, time
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
sys.path.insert(0, str(ROOT / "tools"))
import ps3_autotest as t

IP = "192.168.2.230"
CORE_LOCAL = ROOT / "build-ddpdfk-dual/spread-square-nand-stage1-ext/ddpdfk_spread.self"

assert CORE_LOCAL.exists(), f"Core {CORE_LOCAL} not found"
LOCAL_SHA = hashlib.sha256(CORE_LOCAL.read_bytes()).hexdigest()
LOCAL_SIZE = CORE_LOCAL.stat().st_size
print(f"Deploying candidate core: {CORE_LOCAL} (size={LOCAL_SIZE}, sha256={LOCAL_SHA})")

assert not t.app_running(IP), "PS3 must not be running an app before deployment!"

def digest(f, path):
    h = hashlib.sha256()
    f.retrbinary("RETR " + path, h.update, 262144)
    return h.hexdigest()

def upload_atomic(f, local_path, remote_path):
    stage_path = remote_path + ".upload_staging"
    backup_path = remote_path + ".baseline_backup"
    
    # 1. Upload to staging
    with open(local_path, "rb") as h:
        f.storbinary("STOR " + stage_path, h, 262144)
    
    staged_sha = digest(f, stage_path)
    assert staged_sha == LOCAL_SHA, f"Staged hash mismatch: {staged_sha} != {LOCAL_SHA}"
    
    # 2. Backup existing target if exists and backup doesn't
    try:
        existing_names = f.nlst(str(Path(remote_path).parent))
        if remote_path in existing_names or Path(remote_path).name in [Path(x).name for x in existing_names]:
            if backup_path not in existing_names and Path(backup_path).name not in [Path(x).name for x in existing_names]:
                f.rename(remote_path, backup_path)
                print(f"  Backed up {remote_path} -> {backup_path}")
            else:
                f.delete(remote_path)
    except Exception as e:
        print(f"  Note during backup of {remote_path}: {e}")
        
    # 3. Rename staged to target
    f.rename(stage_path, remote_path)
    final_sha = digest(f, remote_path)
    assert final_sha == LOCAL_SHA, f"Final hash mismatch: {final_sha} != {LOCAL_SHA}"
    print(f"  Successfully deployed to {remote_path} (verified sha256={final_sha})")

with t.ftp(IP) as f:
    # A. Clean up old tmp configs and logs
    cleanup_files = [
        "/dev_hdd0/tmp/fbneo_benchmark.cfg",
        "/dev_hdd0/tmp/ddpfk_benchmark.cfg",
        "/dev_hdd0/tmp/fbneo_benchmark.txt",
        "/dev_hdd0/tmp/fbneo_benchmark_report.txt",
        "/dev_hdd0/tmp/fbneo_diagnostic_summary.txt",
        "/dev_hdd0/tmp/fbneo_slow_frames.csv",
        "/dev_hdd0/tmp/sh3_miss_pcs.txt",
        "/dev_hdd0/tmp/sh3_interp_hotspots.csv",
        "/dev_hdd0/tmp/fbneo_flash_io.csv",
    ]
    for cfile in cleanup_files:
        try:
            f.delete(cfile)
            print(f"Deleted old tmp file: {cfile}")
        except Exception:
            pass

    # B. Deploy to targets
    targets = [
        "/dev_hdd0/game/CAVE00001/USRDIR/cores/ddpdfk_audio.self",
        "/dev_hdd0/game/CAVE00001/USRDIR/cores/fbneo_libretro_psl1ght.self",
        "/dev_hdd0/game/SSNE10001/USRDIR/cores/ddpdfk_audio.self",
        "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self",
    ]
    for target in targets:
        print(f"Deploying to {target}...")
        upload_atomic(f, CORE_LOCAL, target)

    # C. Copy state2 to tmp/fbneo_bench_state.bin as safety fallback (or state1 if state2 missing)
    state2_path = "/dev_hdd0/game/CAVE00001/USRDIR/savestates/ddpdfk.state2"
    bench_state_tmp = "/dev_hdd0/tmp/fbneo_bench_state.bin"
    print(f"Copying {state2_path} to {bench_state_tmp}...")
    state_buf = io.BytesIO()
    f.retrbinary("RETR " + state2_path, state_buf.write, 262144)
    state_bytes = state_buf.getvalue()
    print(f"Read {len(state_bytes)} bytes from state2")
    f.storbinary("STOR " + bench_state_tmp, io.BytesIO(state_bytes), 262144)
    bench_size = f.size(bench_state_tmp)
    print(f"Saved {bench_state_tmp} ({bench_size} bytes)")

print("\nDeployment complete and verified!")
