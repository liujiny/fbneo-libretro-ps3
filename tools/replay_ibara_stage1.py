#!/usr/bin/env python3
"""Deploy Ibara SELF (or full PKG assets) to PS3 192.168.2.231, run the exact
11,472-frame Stage 1 playthrough replay (baseline_fbneo_input_rec.bin),
download telemetry + screenshots, and summarize every <58 FPS frame and bottleneck.
"""
import argparse
import csv
import ftplib
import io
import json
import sys
import time
import urllib.request
from collections import Counter
from pathlib import Path

ROOT = Path("/home/humor/src/fbneo-libretro-ps3")
IP = "192.168.2.231"
SELF_PATH = ROOT / "build-cellsdk-ibara/ibara_fbneo.self"
REC_FILE = ROOT / "reports/bench/ibara-stage1-manual/baseline_fbneo_input_rec.bin"
PKG_DIR = ROOT / "packages/ibara"


def log(msg: str) -> None:
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def check_webman(ip: str):
    try:
        with urllib.request.urlopen(f"http://{ip}/cpursx.ps3", timeout=4) as r:
            body = r.read().decode("utf-8", errors="ignore")
        return True, "(XMB)" in body, body
    except Exception:
        return False, False, ""


def ftp_upload_atomic(ftp: ftplib.FTP, src: Path, dst: str) -> None:
    tmp = dst + ".tmp"
    with src.open("rb") as f:
        ftp.storbinary(f"STOR {tmp}", f, blocksize=262144)
    try:
        ftp.delete(dst)
    except Exception:
        pass
    ftp.rename(tmp, dst)
    sz = ftp.size(dst)
    if sz != src.stat().st_size:
        raise RuntimeError(f"FTP size mismatch {dst}: {sz} != {src.stat().st_size}")


def ftp_download(ftp: ftplib.FTP, remote: str, local: Path) -> bool:
    buf = io.BytesIO()
    try:
        ftp.retrbinary(f"RETR {remote}", buf.write)
    except Exception:
        return False
    local.write_bytes(buf.getvalue())
    return True


def launch_cave00003(ip: str) -> bool:
    for attempt in range(5):
        try:
            with urllib.request.urlopen(
                urllib.request.Request(
                    f"http://{ip}/mount.ps3/dev_hdd0/game/CAVE00003/",
                    headers={"User-Agent": "ibara-replay/1.0"},
                ),
                timeout=8,
            ) as r:
                _ = r.read()
        except Exception as e:
            log(f"Launch attempt {attempt+1} notice: {e}")
        for _ in range(10):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(ip)
            if online and not is_xmb:
                log(f"PS3 entered CAVE00003 on attempt {attempt+1}")
                return True
    try:
        with urllib.request.urlopen(f"http://{ip}/play.ps3?CAVE00003", timeout=8) as r:
            _ = r.read()
        for _ in range(12):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(ip)
            if online and not is_xmb:
                return True
    except Exception:
        pass
    return False


def analyze_run(out_dir: Path) -> dict:
    summary = {}
    rpt = out_dir / "fbneo_benchmark_report.txt"
    if rpt.exists():
        for line in rpt.read_text(errors="ignore").splitlines():
            if "=" in line:
                k, v = line.split("=", 1)
                summary[k.strip()] = v.strip()

    census_path = out_dir / "fbneo_frame_census.csv"
    if census_path.exists():
        rows = []
        with census_path.open() as f:
            reader = csv.DictReader(f)
            for r in reader:
                rows.append({k: int(v) for k, v in r.items()})
        if rows:
            n = len(rows)
            totals = [r["total_us"] for r in rows]
            slow_58 = [r for r in rows if r["total_us"] > 17241]
            slow_work = [
                r for r in rows
                if (r["phase0_us"] + r["phase1_us"] + r["phase2_us"] + r["phase3_us"] + r["phase6_us"] - r["phase7_us"]) > 17241
            ]
            # 120f rolling windows
            worst_win_us = 0
            worst_win_end = 0
            slow_windows = 0
            if n >= 120:
                acc = sum(totals[:120])
                if acc > 120 * 17241:
                    slow_windows += 1
                worst_win_us = acc
                worst_win_end = rows[119]["frame"]
                for i in range(120, n):
                    acc += totals[i] - totals[i - 120]
                    if acc > 120 * 17241:
                        slow_windows += 1
                    if acc > worst_win_us:
                        worst_win_us = acc
                        worst_win_end = rows[i]["frame"]

            sorted_tot = sorted(totals)
            top_slow = sorted(rows, key=lambda r: r["total_us"], reverse=True)[:15]
            print("\n=== CENSUS ANALYSIS ===")
            print(f"measured_rows={n} mean_ms={sum(totals)/n/1000:.3f} ({1e6*n/sum(totals):.2f} FPS)")
            print(f"p50={sorted_tot[n//2]/1000:.3f}ms p95={sorted_tot[int(n*0.95)]/1000:.3f}ms p99={sorted_tot[int(n*0.99)]/1000:.3f}ms max={sorted_tot[-1]/1000:.3f}ms")
            print(f"frames >17.241ms (<58 FPS): {len(slow_58)} / {n}")
            print(f"frames pure_work >17.241ms: {len(slow_work)} / {n}")
            if worst_win_us:
                print(f"rolling 120f windows <58 FPS: {slow_windows}, worst={120*1e6/worst_win_us:.3f} FPS @ frame {worst_win_end}")
            for i in range(8):
                k = f"phase{i}_us"
                avg_v = sum(r[k] for r in rows) / n / 1000.0
                max_v = max(r[k] for r in rows) / 1000.0
                print(f"  {k}: avg={avg_v:.3f}ms max={max_v:.3f}ms")
            print("Top 15 slowest frames:")
            for r in top_slow:
                work = r["phase0_us"] + r["phase1_us"] + r["phase2_us"] + r["phase3_us"] + r["phase6_us"] - r["phase7_us"]
                print(
                    f"  f={r['frame']:5d} tot={r['total_us']/1000:7.3f}ms work={work/1000:7.3f}ms "
                    f"p0(cpu)={r['phase0_us']/1000:6.3f} p2(blit)={r['phase2_us']/1000:5.3f} "
                    f"p3(vid)={r['phase3_us']/1000:5.3f} p4(aud)={r['phase4_us']/1000:5.3f} "
                    f"p5(flash)={r['phase5_us']/1000:6.3f} p6(wkr)={r['phase6_us']/1000:5.3f}"
                )
            summary["census_rows"] = n
            summary["frames_lt_58fps"] = len(slow_58)
            summary["slow_120f_windows"] = slow_windows
            summary["worst_120f_fps"] = round(120 * 1e6 / worst_win_us, 3) if worst_win_us else 0.0
            summary["worst_120f_frame"] = worst_win_end

    flash_path = out_dir / "fbneo_flash_io.csv"
    if flash_path.exists():
        pages = set()
        dropped = 0
        total_read_us = 0
        rows_cnt = 0
        with flash_path.open() as f:
            reader = csv.DictReader(f)
            for r in reader:
                if r["frame"] == "dropped":
                    dropped = int(r["page"])
                else:
                    rows_cnt += 1
                    pages.add(int(r["page"]))
                    total_read_us += int(r["seek_us"]) + int(r["read_us"])
        print(f"\n=== FLASH IO (frame >= 2) ===")
        print(f"logged_misses={rows_cnt} dropped={dropped} unique_pages={len(pages)} (~{len(pages)*2112/1048576:.2f} MiB) total_io_ms={total_read_us/1000:.1f}ms")

    spu_path = out_dir / "epic12_spu_batch.log"
    if spu_path.exists():
        print("\n=== SPU BATCH ===")
        print("\n".join(spu_path.read_text(errors="ignore").splitlines()[:15]))

    gate_path = out_dir / "epic12_spu_gate.csv"
    if gate_path.exists():
        print("\n=== SPU GATE ===")
        print(gate_path.read_text(errors="ignore").strip())

    (out_dir / "summary.json").write_text(json.dumps(summary, indent=2))
    return summary


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("tag", help="Output subdirectory under reports/bench/ibara-stage1-opt/")
    ap.add_argument("--max-frames", type=int, default=11472)
    ap.add_argument("--timeout", type=int, default=360)
    ap.add_argument("--upload-cfg", action="store_true", help="Also push packages/ibara/USRDIR/retroarch.cfg")
    ap.add_argument("--no-dump", action="store_true", help="Skip synchronous BMP frame dumps during timing proof")
    args = ap.parse_args()

    out_dir = ROOT / "reports/bench/ibara-stage1-opt" / args.tag
    out_dir.mkdir(parents=True, exist_ok=True)

    assert SELF_PATH.exists(), f"Missing {SELF_PATH}"
    assert REC_FILE.exists(), f"Missing {REC_FILE}"

    online, is_xmb, _ = check_webman(IP)
    if not online:
        log("PS3 unreachable!")
        return 2
    if not is_xmb:
        log("PS3 not on XMB; exiting game first...")
        try:
            urllib.request.urlopen(f"http://{IP}/quit.ps3", timeout=6).read()
        except Exception:
            pass
        for _ in range(25):
            time.sleep(1.0)
            online, is_xmb, _ = check_webman(IP)
            if online and is_xmb:
                break

    ftp = ftplib.FTP(IP, timeout=25)
    ftp.login()

    stale = [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo_flash_io.csv", "mmpork_flash_ranges.txt", "epic12_spu_gate.csv",
        "epic12_spu_batch.log", "epic12_spu_modes.csv", "epic12_spu_tile_profile.csv",
        "fbneo-ps3-memory.log", "cv1k_flash_ahead.log",
        "fbneo_frame_1800.bmp", "fbneo_frame_5100.bmp", "fbneo_frame_7200.bmp", "fbneo_frame_11200.bmp",
        "fbneo_frame_1800.ppm", "fbneo_frame_5100.ppm", "fbneo_frame_7200.ppm", "fbneo_frame_11200.ppm",
    ]
    for s in stale:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{s}")
        except Exception:
            pass

    log(f"Uploading {SELF_PATH.name} ({SELF_PATH.stat().st_size} B) and replay config...")
    ftp_upload_atomic(ftp, SELF_PATH, "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self")
    ftp_upload_atomic(ftp, REC_FILE, "/dev_hdd0/tmp/fbneo_input_rec.bin")
    if args.upload_cfg:
        ftp_upload_atomic(ftp, PKG_DIR / "USRDIR/retroarch.cfg", "/dev_hdd0/game/CAVE00003/USRDIR/retroarch.cfg")

    sal_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00003/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))

    bench_cfg = (
        f"enabled=1\n"
        f"max_frames={args.max_frames}\n"
        f"warmup_frames=60\n"
        f"replay_input=1\n"
        f"record_path=/dev_hdd0/tmp/fbneo_input_rec.bin\n"
        f"census_start_frame=1\n"
        f"census_frames=16384\n"
        f"exit_after_frames=1\n"
        f"log_window_frames=240\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    if not args.no_dump:
        ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(b"1800 5100 7200 11200\n"))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/ibara.zip\n"))
    ftp.quit()

    if not launch_cave00003(IP):
        log("FAILED to launch CAVE00003")
        return 3

    t0 = time.time()
    finished = False
    while time.time() - t0 < args.timeout:
        time.sleep(3.0)
        online, is_xmb, _ = check_webman(IP)
        if online and is_xmb and (time.time() - t0) > 12:
            log(f"PS3 returned to XMB after {time.time() - t0:.1f}s")
            finished = True
            break

    if not finished:
        log("TIMEOUT waiting for replay exit; stopping app via webMAN...")
        try:
            urllib.request.urlopen(f"http://{IP}/quit.ps3", timeout=6).read()
        except Exception:
            pass
        time.sleep(6)

    time.sleep(2.0)
    ftp = ftplib.FTP(IP, timeout=25)
    ftp.login()
    downloads = [
        "fbneo_benchmark_report.txt", "fbneo_frame_census.csv", "fbneo_slow_frames.csv",
        "fbneo_flash_io.csv", "mmpork_flash_ranges.txt", "epic12_spu_gate.csv",
        "epic12_spu_batch.log", "fbneo-ps3-memory.log", "sh3_miss_pcs.txt",
        "fbneo_frame_1800.bmp", "fbneo_frame_5100.bmp", "fbneo_frame_7200.bmp", "fbneo_frame_11200.bmp",
        "fbneo_frame_1800.ppm", "fbneo_frame_5100.ppm", "fbneo_frame_7200.ppm", "fbneo_frame_11200.ppm",
    ]
    for name in downloads:
        if ftp_download(ftp, f"/dev_hdd0/tmp/{name}", out_dir / name):
            log(f"Fetched {name} ({(out_dir / name).stat().st_size} B)")
    try:
        ftp.delete("/dev_hdd0/tmp/fbneo_benchmark.cfg")
        ftp.delete("/dev_hdd0/tmp/fbneo_dump_frames.txt")
    except Exception:
        pass
    ftp.quit()

    analyze_run(out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
