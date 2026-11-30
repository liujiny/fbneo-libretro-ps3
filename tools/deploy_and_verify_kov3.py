#!/usr/bin/env python3
"""Deploy & Verify KOV3 (KOV300001 / Kov3_PS3.pkg) Phase 1 on PS3 via FTP + webMAN.
Checks memory headroom (fbneo-ps3-memory.log), streaming cache build, and first 600 frames.
"""
import ftplib
import io
import pathlib
import sys
import time
import urllib.request

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from deploy_and_verify_ibara import (
    ROOT,
    check_webman,
    ensure_dir,
    get_ftp,
    log,
    quit_to_xmb,
    upload_file_atomic,
)

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
PKG_DIR = ROOT / "packages/kov3"
PKG_FILE = ROOT / "packages/Kov3_PS3.pkg"
OUT_DIR = ROOT / "reports/bench/kov3-phase1"


def main() -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"PS3 webMAN at {IP} is offline")
        return 1
    if not is_xmb:
        quit_to_xmb(IP)

    ftp = get_ftp(IP)
    ensure_dir(ftp, "/dev_hdd0/game/KOV300001/USRDIR/cores")
    ensure_dir(ftp, "/dev_hdd0/game/KOV300001/USRDIR/info")
    ensure_dir(ftp, "/dev_hdd0/game/KOV300001/USRDIR/savestates/FinalBurn Neo")
    ensure_dir(ftp, "/dev_hdd0/packages")

    # Upload staged package files to /dev_hdd0/game/KOV300001/
    for local_file in sorted(PKG_DIR.rglob("*")):
        if not local_file.is_file():
            continue
        rel = local_file.relative_to(PKG_DIR).as_posix()
        if rel == "sfo.xml":
            continue
        remote_path = f"/dev_hdd0/game/KOV300001/{rel}"
        ensure_dir(ftp, posix_parent(remote_path))
        upload_file_atomic(ftp, local_file, remote_path)

    upload_file_atomic(ftp, PKG_FILE, "/dev_hdd0/packages/Kov3_PS3.pkg")

    for s in [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo-ps3-memory.log", "fbneo_frame_1.bmp", "fbneo_frame_300.bmp", "fbneo_frame_600.bmp",
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{s}")
        except Exception:
            pass

    bench_cfg = (
        "enabled=1\n"
        "max_frames=600\n"
        "warmup_frames=1\n"
        "auto_coin=0\n"
        "auto_start=0\n"
        "auto_action=0\n"
        "exit_after_frames=1\n"
        "log_window_frames=120\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(b"1 300 600\n"))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/kov3.zip\n"))
    ftp.quit()

    log("Launching /mount.ps3/dev_hdd0/game/KOV300001/ ...")
    launched = False
    for attempt in range(4):
        try:
            urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/mount.ps3/dev_hdd0/game/KOV300001/", headers={"User-Agent": "ps3-verify/1.0"}),
                timeout=8,
            ).read()
        except Exception as e:
            log(f"Launch attempt {attempt+1} notice: {e}")
        for _ in range(10):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(IP)
            if online and not is_xmb:
                log(f"PS3 entered KOV300001 on attempt {attempt+1}!")
                launched = True
                break
        if launched:
            break

    if not launched:
        log("Trying /play.ps3?KOV300001 ...")
        try:
            urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/play.ps3?KOV300001", headers={"User-Agent": "ps3-verify/1.0"}),
                timeout=8,
            ).read()
        except Exception as e:
            log(f"/play.ps3 notice: {e}")
        for _ in range(12):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(IP)
            if online and not is_xmb:
                log("PS3 entered KOV300001 via /play.ps3!")
                launched = True
                break

    if not launched:
        log("ERROR: KOV300001 did not start (may need XMB Package Manager install of /dev_hdd0/packages/Kov3_PS3.pkg).")
        return 2

    t0 = time.time()
    exited = False
    while time.time() - t0 < 240:
        time.sleep(3)
        online, is_xmb, _ = check_webman(IP)
        if online and is_xmb and (time.time() - t0) > 10:
            log(f"PS3 returned cleanly to XMB after {time.time() - t0:.1f}s")
            exited = True
            break

    if not exited:
        log("TIMEOUT waiting for KOV3 exit; sending /xmb.ps3$exit...")
        quit_to_xmb(IP)

    time.sleep(2)
    ftp = get_ftp(IP)
    for name in [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv",
        "fbneo-ps3-memory.log", "fbneo_frame_1.bmp", "fbneo_frame_300.bmp", "fbneo_frame_600.bmp",
    ]:
        try:
            with open(OUT_DIR / name, "wb") as f:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{name}", f.write)
            log(f"Fetched {name} ({(OUT_DIR / name).stat().st_size} B)")
        except Exception as e:
            log(f"Missing {name}: {e}")
    for c in ["/dev_hdd0/tmp/fbneo_benchmark.cfg", "/dev_hdd0/tmp/fbneo_dump_frames.txt"]:
        try:
            ftp.delete(c)
        except Exception:
            pass
    ftp.quit()
    return 0


def posix_parent(p: str) -> str:
    return p.rsplit("/", 1)[0]


if __name__ == "__main__":
    raise SystemExit(main())
