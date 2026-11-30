#!/usr/bin/env python3
"""Deploy & Verify Ibara (CAVE00003 / Ibara_PS3.pkg) on PS3 via FTP + webMAN.

Does NOT touch CAVE00001 (ddpdfk), CAVE00002 (mmpork), or SSNE10001.
"""

import ftplib
import hashlib
import io
import os
import pathlib
import sys
import time
import urllib.request
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
ROOT = pathlib.Path("/home/humor/src/fbneo-libretro-ps3")
OUT_DIR = ROOT / "build-cellsdk-ibara"
PKG_DIR = ROOT / "packages/ibara"
PKG_FILE = ROOT / "packages/Ibara_PS3.pkg"
ARTIFACT_DIR = pathlib.Path("/home/humor/.gemini/antigravity/brain/8bf173aa-24b3-49d3-a566-5aa491786f56/scratch/ps3_ibara_verify")


def log(msg: str) -> None:
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def sha256_file(path: pathlib.Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def get_ftp(ip: str) -> ftplib.FTP:
    ftp = ftplib.FTP()
    ftp.connect(ip, 21, timeout=30)
    ftp.login("anonymous", "anonymous")
    return ftp


def check_webman(ip: str):
    try:
        req = urllib.request.Request(f"http://{ip}/cpursx.ps3", headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            return True, ("(XMB)" in text), text
    except Exception as e:
        return False, False, str(e)


def quit_to_xmb(ip: str) -> bool:
    try:
        req = urllib.request.Request(f"http://{ip}/xmb.ps3$exit", headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent /xmb.ps3$exit, waiting for XMB...")
        for _ in range(20):
            time.sleep(2)
            online, is_xmb, _ = check_webman(ip)
            if online and is_xmb:
                log("Confirmed PS3 is back at XMB.")
                return True
    except Exception as e:
        log(f"Quit warning: {e}")
    return False


def ensure_dir(ftp: ftplib.FTP, remote_dir: str) -> None:
    curr = ""
    for p in remote_dir.strip("/").split("/"):
        curr += "/" + p
        try:
            ftp.mkd(curr)
        except Exception:
            pass


def upload_file_atomic(ftp: ftplib.FTP, local_path: pathlib.Path, remote_path: str) -> None:
    total_size = local_path.stat().st_size
    log(f"Uploading {local_path.name} ({total_size / (1024*1024):.2f} MiB) -> {remote_path}")
    remote_tmp = remote_path + ".upload"
    try:
        ftp.delete(remote_tmp)
    except Exception:
        pass
    t0 = time.time()
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256 * 1024)
    dt = max(0.001, time.time() - t0)
    try:
        ftp.delete(remote_path)
    except Exception:
        pass
    ftp.rename(remote_tmp, remote_path)
    rem_size = ftp.size(remote_path)
    if rem_size != total_size:
        raise RuntimeError(f"Size mismatch on {remote_path}: local={total_size} remote={rem_size}")
    log(f"  OK ({total_size:,} B in {dt:.1f}s)")


def analyze_image(im: Image.Image):
    rgb = im.convert("RGB")
    colors = rgb.getcolors(maxcolors=2000000)
    tot = rgb.size[0] * rgb.size[1]
    blk = sum(c for c, (r, g, b) in (colors or []) if r <= 8 and g <= 8 and b <= 8)
    non_blk = tot - blk
    n_colors = len(colors) if colors is not None else -1
    return tot, non_blk, (non_blk / tot if tot else 0.0), n_colors


def main() -> int:
    ARTIFACT_DIR.mkdir(parents=True, exist_ok=True)
    self_path = PKG_DIR / "USRDIR/cores/fbneo_libretro_psl1ght.self"
    eboot_path = PKG_DIR / "USRDIR/EBOOT.BIN"
    assert eboot_path.stat().st_size == 452472, f"Unexpected EBOOT size {eboot_path.stat().st_size}"
    log(f"Target PS3: {IP}")
    log(f"PKG sha256 : {sha256_file(PKG_FILE)} ({PKG_FILE.stat().st_size:,} B)")
    log(f"SELF sha256: {sha256_file(self_path)} ({self_path.stat().st_size:,} B)")

    online, is_xmb, _ = check_webman(IP)
    if not online:
        log(f"ERROR: PS3 webMAN unreachable at {IP}")
        return 1
    log(f"PS3 initial state: {'XMB' if is_xmb else 'App running'}")
    if not is_xmb and not quit_to_xmb(IP):
        log("ERROR: Could not return PS3 to XMB")
        return 1

    ftp = get_ftp(IP)
    for p in ftp.nlst("/dev_hdd0/tmp"):
        base = os.path.basename(p)
        if base.startswith("fbneo_frame_") and base.endswith(".bmp"):
            try:
                ftp.delete(f"/dev_hdd0/tmp/{base}")
            except Exception:
                pass
    for stale in [
        "cv1k_boot.log", "fbneo-ps3-memory.log", "fbneo_benchmark.cfg",
        "fbneo_benchmark_report.txt", "fbneo_dump_frames.txt", "fbneo_launch_game.txt",
        "epic12_spu_probe.log", "epic12_spu_batch.log", "epic12_spu_profile.csv",
        "frame_600.ppm", "fbneo-drc.log",
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{stale}")
        except Exception:
            pass

    for d in [
        "/dev_hdd0/packages",
        "/dev_hdd0/tmp",
        "/dev_hdd0/game/CAVE00003",
        "/dev_hdd0/game/CAVE00003/USRDIR",
        "/dev_hdd0/game/CAVE00003/USRDIR/cores",
        "/dev_hdd0/game/CAVE00003/USRDIR/info",
    ]:
        ensure_dir(ftp, d)

    # Deploy standalone CAVE00003 tree + PKG
    uploads = [
        (PKG_FILE, "/dev_hdd0/packages/Ibara_PS3.pkg"),
        (PKG_DIR / "PARAM.SFO", "/dev_hdd0/game/CAVE00003/PARAM.SFO"),
        (PKG_DIR / "ICON0.PNG", "/dev_hdd0/game/CAVE00003/ICON0.PNG"),
        (PKG_DIR / "sfo.xml", "/dev_hdd0/game/CAVE00003/sfo.xml"),
        (eboot_path, "/dev_hdd0/game/CAVE00003/USRDIR/EBOOT.BIN"),
        (self_path, "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self"),
        (PKG_DIR / "USRDIR/epic12_spu.elf", "/dev_hdd0/game/CAVE00003/USRDIR/epic12_spu.elf"),
        (PKG_DIR / "USRDIR/epic12_spu.elf", "/dev_hdd0/tmp/epic12_spu.elf"),
        (PKG_DIR / "USRDIR/ibara_ram_init.bin", "/dev_hdd0/game/CAVE00003/USRDIR/ibara_ram_init.bin"),
        (PKG_DIR / "USRDIR/ibara_ram_init.bin", "/dev_hdd0/tmp/ibara_ram_init.bin"),
        (PKG_DIR / "USRDIR/retroarch.cfg", "/dev_hdd0/game/CAVE00003/USRDIR/retroarch.cfg"),
        (PKG_DIR / "USRDIR/info/fbneo_libretro.info", "/dev_hdd0/game/CAVE00003/USRDIR/info/fbneo_libretro.info"),
    ]
    for src, dst in uploads:
        upload_file_atomic(ftp, src, dst)

    sal_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00003/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00003/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))

    bench_cfg = (
        "enabled=1\n"
        "max_frames=1800\n"
        "warmup_frames=60\n"
        "auto_coin=1\n"
        "coin_frame=120\n"
        "coin_duration=20\n"
        "coin_retry_interval=40\n"
        "auto_start=1\n"
        "start_frame=180\n"
        "start_duration=10\n"
        "start_retry_interval=20\n"
        "start_retry_count=0\n"
        "auto_action=1\n"
        "action_start_frame=240\n"
        "action_interval=4\n"
        "exit_after_frames=1\n"
        "log_window_frames=60\n"
    ).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(b"300 600 900 1200 1500 1800\n"))
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(b"/dev_hdd0/ROMS/ibara.zip\n"))
    ftp.quit()

    log("Launching /mount.ps3/dev_hdd0/game/CAVE00003/ ...")
    launched = False
    for attempt in range(4):
        try:
            with urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00003/", headers={"User-Agent": "ps3-verify/1.0"}),
                timeout=8,
            ) as r:
                _ = r.read()
        except Exception as e:
            log(f"Launch attempt {attempt+1} notice: {e}")
        for _ in range(10):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(IP)
            if online and not is_xmb:
                log(f"PS3 entered CAVE00003 app on attempt {attempt+1}!")
                launched = True
                break
        if launched:
            break

    if not launched:
        log("WARNING: /mount.ps3/dev_hdd0/game/CAVE00003/ stayed in XMB; trying /play.ps3?CAVE00003...")
        try:
            with urllib.request.urlopen(
                urllib.request.Request(f"http://{IP}/play.ps3?CAVE00003", headers={"User-Agent": "ps3-verify/1.0"}),
                timeout=8,
            ) as r:
                _ = r.read()
        except Exception as e:
            log(f"/play.ps3 notice: {e}")
        for _ in range(12):
            time.sleep(1.5)
            online, is_xmb, _ = check_webman(IP)
            if online and not is_xmb:
                log("PS3 entered CAVE00003 app via /play.ps3!")
                launched = True
                break

    if not launched:
        log("ERROR: CAVE00003 did not start (may require PKG install from XMB Package Manager if unindexed).")
        return 2

    # Wait for 1800-frame benchmark auto-exit back to XMB
    log("Waiting for 1800-frame benchmark run & clean exit to XMB...")
    t_start = time.time()
    shot_taken = False
    exited = False
    while time.time() - t_start < 180:
        time.sleep(3)
        online, is_xmb, _ = check_webman(IP)
        if online and is_xmb:
            log(f"PS3 returned cleanly to XMB after {time.time() - t_start:.1f}s")
            exited = True
            break
        if not shot_taken and time.time() - t_start > 15:
            for ep in ["/browser.ps3$screenshot_xmb?fast", "/screenshot.ps3"]:
                try:
                    urllib.request.urlopen(
                        urllib.request.Request(f"http://{IP}{ep}", headers={"User-Agent": "ps3-verify/1.0"}),
                        timeout=4,
                    ).read()
                except Exception:
                    pass
            shot_taken = True

    if not exited:
        log("Run did not exit within 180s; sending /xmb.ps3$exit...")
        quit_to_xmb(IP)

    ftp = get_ftp(IP)
    # Collect logs and report
    for name in [
        "fbneo_benchmark_report.txt",
        "cv1k_boot.log",
        "fbneo-ps3-memory.log",
        "epic12_spu_probe.log",
        "epic12_spu_batch.log",
    ]:
        buf = io.BytesIO()
        try:
            ftp.retrbinary(f"RETR /dev_hdd0/tmp/{name}", buf.write)
            txt = buf.getvalue().decode("utf-8", "ignore")
            (ARTIFACT_DIR / name).write_text(txt, encoding="utf-8")
            log(f"=== {name} ({len(txt)} B) ===")
            lines = txt.splitlines()
            for ln in (lines[-30:] if name != "fbneo_benchmark_report.txt" else lines):
                print("  " + ln)
        except Exception as e:
            log(f"Missing /dev_hdd0/tmp/{name}: {e}")

    # Download dumped BMP frames / screenshots
    for fn in ftp.nlst("/dev_hdd0/tmp"):
        base = os.path.basename(fn)
        if (base.startswith("fbneo_frame_") and base.endswith(".bmp")) or base in ("frame_600.ppm",):
            buf = io.BytesIO()
            try:
                ftp.retrbinary(f"RETR /dev_hdd0/tmp/{base}", buf.write)
                raw = buf.getvalue()
                if len(raw) > 1000:
                    (ARTIFACT_DIR / base).write_bytes(raw)
                    im = Image.open(io.BytesIO(raw))
                    png_p = ARTIFACT_DIR / (pathlib.Path(base).stem + ".png")
                    im.save(png_p)
                    tot, non_blk, ratio, ncols = analyze_image(im)
                    log(f"Frame {base}: {im.size}, non_black={non_blk}/{tot} ({ratio*100:.2f}%), colors={ncols}")
            except Exception as e:
                log(f"Error downloading {base}: {e}")

    # Restore clean manual play config on PS3 (remove temporary auto-exit cfg & pin salamander)
    for tmpf in ["fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_launch_game.txt"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{tmpf}")
        except Exception:
            pass
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00003/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))
    ftp.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
