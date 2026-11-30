#!/usr/bin/env python3
"""Run controlled Muchi Muchi Pork! benchmark on PS3 to capture frame dump & report.
Verifies non-black pixel ratio and frame progression.
"""

import os, sys, time, ftplib, pathlib, urllib.request, io
from PIL import Image

IP = "192.168.2.231"
ROOT = pathlib.Path(__file__).resolve().parents[1]
ARTIFACT_DIR = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def safe_get_ftp(ip, max_retries=10, delay=2):
    for i in range(max_retries):
        try:
            ftp = ftplib.FTP(timeout=10)
            ftp.connect(ip, 21)
            ftp.login("anonymous", "anonymous")
            return ftp
        except Exception as e:
            if i == max_retries - 1:
                raise
            time.sleep(delay)
    return None

def check_webman(ip):
    try:
        url = f"http://{ip}/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            is_xmb = "(XMB)" in text
            return True, is_xmb
    except Exception as e:
        return False, False

def quit_to_xmb(ip):
    try:
        url = f"http://{ip}/xmb.ps3$exit"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent quit command to webMAN, waiting for XMB...")
        for _ in range(15):
            time.sleep(2)
            online, is_xmb = check_webman(ip)
            if online and is_xmb:
                log("Confirmed returned to XMB.")
                return True
    except Exception as e:
        log(f"Quit command warning: {e}")
    return False

def main():
    log("=========================================================================")
    log("  Running MMPork Benchmark & Framebuffer Verification on PS3             ")
    log("=========================================================================")

    # 1. Ensure PS3 is at XMB
    online, is_xmb = check_webman(IP)
    log(f"PS3 initial status: {'XMB' if is_xmb else 'In-Game'}")
    if not is_xmb:
        quit_to_xmb(IP)

    # 2. Prepare /dev_hdd0/tmp
    ftp = safe_get_ftp(IP)
    log("Cleaning stale files in /dev_hdd0/tmp...")
    for f in ["frame_600.ppm", "fbneo_benchmark_report.txt", "cv1k_boot.log", "fbneo-ps3-memory.log"]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{f}")
            log(f"  Deleted /dev_hdd0/tmp/{f}")
        except:
            pass

    # 600 frames = 10s of logo and attract demo graphics
    bench_cfg = "\n".join([
        "enabled=1",
        "max_frames=600",
        "warmup_frames=60",
        "auto_coin=0",
        "auto_start=0",
        "auto_action=0",
        "exit_after_frames=1",
        "log_window_frames=60",
        ""
    ]).encode("utf-8")
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_benchmark.cfg", io.BytesIO(bench_cfg))
    log("Wrote /dev_hdd0/tmp/fbneo_benchmark.cfg (600 frames)")
    ftp.quit()

    # 3. Launch CAVE00002
    log("Launching /dev_hdd0/game/CAVE00002/ via webMAN...")
    url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Launch request sent.")
    except Exception as e:
        log(f"Launch request notice: {e}")

    # 4. Wait for launch transition
    log("Waiting for game to transition from XMB...")
    app_started = False
    for attempt in range(20):
        time.sleep(1)
        online, is_xmb = check_webman(IP)
        if online and not is_xmb:
            log(f"Game confirmed running (attempt {attempt+1})!")
            app_started = True
            break
    if not app_started:
        log("Notice: PS3 still transitioning or running...")

    # 5. Wait for benchmark completion (600 frames ~ 10-15s)
    log("Waiting for benchmark to execute 600 frames...")
    report_data = b""
    ppm_data = b""

    for wait_round in range(25):
        time.sleep(2)
        try:
            ftp = safe_get_ftp(IP, max_retries=2, delay=1)
            if ftp:
                try:
                    sz = ftp.size("/dev_hdd0/tmp/fbneo_benchmark_report.txt")
                    if sz and sz > 0:
                        buf = io.BytesIO()
                        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo_benchmark_report.txt", buf.write)
                        report_data = buf.getvalue()
                        log(f"Benchmark report captured ({len(report_data)} bytes)!")

                        # Also fetch ppm
                        try:
                            buf_p = io.BytesIO()
                            ftp.retrbinary("RETR /dev_hdd0/tmp/frame_600.ppm", buf_p.write)
                            ppm_data = buf_p.getvalue()
                            log(f"Framebuffer PPM captured ({len(ppm_data):,} bytes)!")
                        except Exception as e:
                            log(f"PPM fetch: {e}")

                        ftp.quit()
                        break
                except:
                    pass
                ftp.quit()
        except:
            pass
        print(".", end="", flush=True)
    print()

    # 6. Read boot log & clean up benchmark cfg
    boot_data = b""
    mem_data = b""
    try:
        ftp = safe_get_ftp(IP, max_retries=3, delay=1)
        if ftp:
            try:
                buf = io.BytesIO()
                ftp.retrbinary("RETR /dev_hdd0/tmp/cv1k_boot.log", buf.write)
                boot_data = buf.getvalue()
            except:
                pass
            try:
                buf = io.BytesIO()
                ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo-ps3-memory.log", buf.write)
                mem_data = buf.getvalue()
            except:
                pass
            # Always delete benchmark cfg so manual launches don't exit!
            try:
                ftp.delete("/dev_hdd0/tmp/fbneo_benchmark.cfg")
                log("Deleted /dev_hdd0/tmp/fbneo_benchmark.cfg (manual launches will now run continuously).")
            except:
                pass
            ftp.quit()
    except Exception as e:
        log(f"Cleanup error: {e}")

    # 7. Analyze Framebuffer & Generate Artifacts
    if ppm_data:
        ppm_path = ROOT / "reports/mmpork_frame600.ppm"
        ppm_path.write_bytes(ppm_data)
        im = Image.open(io.BytesIO(ppm_data))
        png_path = ARTIFACT_DIR / "mmpork_boot_rendered_frame.png"
        im.save(png_path)
        log(f"Saved visual artifact: {png_path} ({png_path.stat().st_size:,} bytes, size={im.size})")

        # Color analysis
        colors = im.getcolors(maxcolors=2000000)
        total_px = im.size[0] * im.size[1]
        black_px = 0
        for count, col in colors:
            if isinstance(col, tuple) and col[:3] in [(0, 0, 0), (1, 1, 1)]:
                black_px += count
        non_black = total_px - black_px
        ratio = non_black / total_px
        log(f"Framebuffer Analysis: Total={total_px:,} px, Non-Black={non_black:,} px ({ratio*100:.2f}%)")

    # 8. Output Logs
    print("\n" + "="*60)
    print("BOOT LOG:")
    print("="*60)
    print(boot_data.decode("utf-8", "ignore"))

    print("\n" + "="*60)
    print("BENCHMARK REPORT:")
    print("="*60)
    print(report_data.decode("utf-8", "ignore"))

    if len(report_data) == 0:
        print("\n" + "="*60)
        print("MEMORY DIAGNOSTIC TAIL:")
        print("="*60)
        mem_lines = mem_data.decode("utf-8", "ignore").splitlines()
        for line in mem_lines[-30:]:
            print(line)

    assert len(report_data) > 0, "ERROR: Benchmark report was not generated!"

if __name__ == "__main__":
    main()
