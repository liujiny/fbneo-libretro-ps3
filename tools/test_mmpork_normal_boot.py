#!/usr/bin/env python3
"""Deploy and verify normal boot (from 0x00000000 RAM self-test) for MMPork on PS3.
"""
import os, sys, time, ftplib, pathlib, urllib.request, io
from PIL import Image

IP = "192.168.2.231"
ROOT = pathlib.Path("/home/humor/src/fbneo-libretro-ps3")
ARTIFACT_DIR = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")
CORE_PATH = ROOT / "build-cellsdk-mmpork-optimized-v1-20261117/mmpork_fbneo.self"

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def get_ftp():
    ftp = ftplib.FTP()
    ftp.connect(IP, 21, timeout=30)
    ftp.login("anonymous", "anonymous")
    return ftp

def check_webman():
    try:
        url = f"http://{IP}/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            is_xmb = "(XMB)" in text
            return True, is_xmb, text
    except Exception as e:
        return False, False, str(e)

def quit_to_xmb():
    try:
        url = f"http://{IP}/xmb.ps3$exit"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent quit command to webMAN, waiting for XMB...")
        for _ in range(25):
            time.sleep(2)
            online, is_xmb, _ = check_webman()
            if online and is_xmb:
                log("Confirmed returned to XMB.")
                return True
    except Exception as e:
        log(f"Quit warning: {e}")
    return False

def upload_atomic(ftp, local_path, remote_path):
    local_path = pathlib.Path(local_path)
    sz = local_path.stat().st_size
    tmp_path = remote_path + ".upload"
    try: ftp.delete(tmp_path)
    except: pass
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {tmp_path}", f, blocksize=256*1024)
    if ftp.size(tmp_path) == sz:
        try: ftp.delete(remote_path)
        except: pass
        ftp.rename(tmp_path, remote_path)
        log(f"Uploaded {remote_path} ({sz:,} bytes)")
        return True
    raise RuntimeError(f"Upload verification failed for {remote_path}")

def main():
    log("=========================================================================")
    log("  Deploying & Testing MMPork Normal Boot (RAM Self-Check) on PS3         ")
    log("=========================================================================")

    # 1. Ensure XMB
    online, is_xmb, _ = check_webman()
    if not is_xmb:
        quit_to_xmb()

    # 2. Delete ram_init snapshots & stale logs, upload new core
    ftp = get_ftp()
    stale_files = [
        "/dev_hdd0/tmp/frame_600.ppm",
        "/dev_hdd0/tmp/fbneo_benchmark_report.txt",
        "/dev_hdd0/tmp/cv1k_boot.log",
        "/dev_hdd0/tmp/fbneo-ps3-memory.log",
        "/dev_hdd0/tmp/fbneo-drc.log",
        "/dev_hdd0/tmp/sh3_miss_pcs.txt",
        "/dev_hdd0/tmp/mmpork_ram_init.bin",
        "/dev_hdd0/game/CAVE00002/USRDIR/mmpork_ram_init.bin",
        "/dev_hdd0/game/CAVE00001/USRDIR/mmpork_ram_init.bin",
        "/dev_hdd0/game/SSNE10001/USRDIR/mmpork_ram_init.bin",
        "/dev_hdd0/ROMS/mmpork_ram_init.bin",
    ]
    for s in stale_files:
        try:
            ftp.delete(s)
            log(f"Deleted {s}")
        except:
            pass

    log("Deploying newly compiled mmpork_fbneo.self (fastboot disabled)...")
    upload_atomic(ftp, CORE_PATH, "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self")

    # Ensure retroarch-salamander.cfg
    sal_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg", io.BytesIO(sal_cfg))

    # Benchmark config: 900 frames (covers RAM check + title screen)
    bench_cfg = "\n".join([
        "enabled=1",
        "max_frames=900",
        "warmup_frames=60",
        "auto_coin=0",
        "auto_start=0",
        "auto_action=0",
        "exit_after_frames=1",
        "log_window_frames=60",
        ""
    ]).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    log("Wrote /dev_hdd0/tmp/fbneo_benchmark.cfg (max_frames=900, exit_after_frames=1)")
    ftp.quit()

    # 3. Launch CAVE00002
    log("Launching /dev_hdd0/game/CAVE00002/ via webMAN...")
    url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
    with urllib.request.urlopen(req, timeout=5) as r:
        pass

    # 4. Monitor execution
    log("Monitoring game execution (waiting up to 200 seconds for 900 frames)...")
    report_data = b""
    ppm_data = b""
    boot_data = b""
    mem_data = b""
    grab_saved = False

    for attempt in range(100):
        time.sleep(2)
        if (attempt == 15 or attempt == 30) and not grab_saved:
            try:
                with urllib.request.urlopen(f"http://{IP}/grab.ps3", timeout=5) as r:
                    gdata = r.read()
                    if gdata:
                        im_grab = Image.open(io.BytesIO(gdata))
                        gpath = ARTIFACT_DIR / "mmpork_live_grab_frame.png"
                        im_grab.save(gpath)
                        log(f"Captured live /grab.ps3 at attempt {attempt}: {gpath} ({im_grab.size})")
                        grab_saved = True
            except Exception as e:
                log(f"Live grab notice: {e}")
        try:
            ftp = get_ftp()
            try:
                sz = ftp.size("/dev_hdd0/tmp/fbneo_benchmark_report.txt")
                if sz and sz > 0:
                    buf = io.BytesIO()
                    ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo_benchmark_report.txt", buf.write)
                    report_data = buf.getvalue()
                    log(f"Benchmark report captured ({len(report_data)} bytes) on attempt {attempt+1}!")
                    break
            except:
                pass
            ftp.quit()
        except:
            pass
        print(".", end="", flush=True)
    print()

    # 5. Retrieve all artifacts
    ftp = get_ftp()
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/frame_600.ppm", buf.write)
        ppm_data = buf.getvalue()
        log(f"Retrieved frame dump ({len(ppm_data):,} bytes)")
    except Exception as e:
        log(f"frame_600.ppm retrieval notice: {e}")

    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/cv1k_boot.log", buf.write)
        boot_data = buf.getvalue()
    except Exception as e:
        log(f"cv1k_boot.log retrieval notice: {e}")

    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo-ps3-memory.log", buf.write)
        mem_data = buf.getvalue()
    except Exception as e:
        log(f"fbneo-ps3-memory.log retrieval notice: {e}")

    miss_data = b""
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/sh3_miss_pcs.txt", buf.write)
        miss_data = buf.getvalue()
    except Exception as e:
        log(f"sh3_miss_pcs.txt retrieval notice: {e}")

    # Clean up benchmark config
    try:
        ftp.delete("/dev_hdd0/tmp/fbneo_benchmark.cfg")
    except:
        pass
    ftp.quit()

    # 6. Process Frame Dump & Artifacts
    if ppm_data:
        ppm_file = ROOT / "reports/mmpork_normal_boot_frame.ppm"
        ppm_file.write_bytes(ppm_data)
        im = Image.open(io.BytesIO(ppm_data))
        png_path = ARTIFACT_DIR / "mmpork_normal_boot_rendered_frame.png"
        im.save(png_path)
        log(f"Saved visual artifact: {png_path} ({png_path.stat().st_size:,} bytes, {im.size})")

        # Non-black analysis
        colors = im.getcolors(maxcolors=2000000)
        total_px = im.size[0] * im.size[1]
        black_px = 0
        for count, col in colors:
            if isinstance(col, tuple) and col[:3] in [(0, 0, 0), (1, 1, 1)]:
                black_px += count
        non_black = total_px - black_px
        ratio = non_black / total_px
        log(f"Framebuffer Analysis: Total={total_px:,} px, Non-Black={non_black:,} px ({ratio*100:.2f}%)")

    print("\n" + "="*60)
    print("BOOT LOG:")
    print("="*60)
    print(boot_data.decode("utf-8", "ignore"))

    print("\n" + "="*60)
    print("MEMORY / DIAG LOG (LAST 40 LINES):")
    print("="*60)
    mem_lines = mem_data.decode("utf-8", "ignore").splitlines()
    print("\n".join(mem_lines[-40:]))

    if report_data:
        print("\n" + "="*60)
        print("BENCHMARK REPORT:")
        print("="*60)
        print(report_data.decode("utf-8", "ignore"))

    if miss_data:
        print("\n" + "="*60)
        print("SH3 MISS PCS / EXIT DIAG:")
        print("="*60)
        print(miss_data.decode("utf-8", "ignore"))

if __name__ == "__main__":
    main()
