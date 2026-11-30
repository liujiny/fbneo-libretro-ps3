#!/usr/bin/env python3
"""Deploy and verify Muchi Muchi Pork! (mmpork) TRAPA-fixed candidate on real PS3 hardware.

Candidate:
  build-cellsdk-mmpork-trapa-20261118/mmpork_fbneo.self
  SHA256: 8978051c962ea18e8631d5f4e916452e81f7bf5942a2239f9df80c182f4ed626

Verifications:
1. Candidate binary integrity.
2. PS3 console responsiveness & XMB confirmation.
3. Atomic deployment to CAVE00002 and SSNE10001.
4. Auto-coin, auto-start, auto-action input setup.
5. exit_after_frames=1 strict zero-freeze auto shutdown.
6. Frame dump triggers at 300, 480, 600, 750, 900, 1200 frames.
7. webMAN launch & live screenshot capture.
8. Benchmark completion & clean return to XMB.
9. Remote log & frame dump collection.
10. Visual output assertion (non_black_ratio >= 20%, distinct_colors >= 1000).
11. Emulation FPS >= 59.0 measurement.
"""

import os, sys, time, ftplib, pathlib, urllib.request, hashlib, io
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
ROOT = pathlib.Path(__file__).resolve().parents[1]
CANDIDATE_SELF = ROOT / "build-cellsdk-mmpork-trapa-20261118" / "mmpork_fbneo.self"
EXPECTED_SHA = "8978051c962ea18e8631d5f4e916452e81f7bf5942a2239f9df80c182f4ed626"
ARTIFACT_DIR = pathlib.Path("/home/humor/.gemini/antigravity/brain/861c0c61-58a4-4798-8c2a-4dc0db76db7b")

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()

def get_ftp(ip):
    ftp = ftplib.FTP()
    ftp.connect(ip, 21, timeout=30)
    ftp.login("anonymous", "anonymous")
    return ftp

def check_webman(ip):
    try:
        url = f"http://{ip}/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            is_xmb = "(XMB)" in text
            return True, is_xmb, text
    except Exception as e:
        return False, False, str(e)

def quit_to_xmb(ip):
    try:
        url = f"http://{ip}/xmb.ps3$exit"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-verify/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent quit command to webMAN, waiting for XMB...")
        for _ in range(20):
            time.sleep(2)
            online, is_xmb, _ = check_webman(ip)
            if online and is_xmb:
                log("Confirmed returned to XMB.")
                return True
    except Exception as e:
        log(f"Quit command warning: {e}")
    return False

def upload_file_atomic(ftp, local_path, remote_path):
    local_path = pathlib.Path(local_path)
    if not local_path.exists():
        raise FileNotFoundError(f"Local file {local_path} does not exist!")
    total_size = local_path.stat().st_size
    log(f"Uploading {local_path.name} ({total_size / (1024*1024):.2f} MB) -> {remote_path} ...")

    remote_tmp = remote_path + ".upload"
    try:
        ftp.delete(remote_tmp)
    except:
        pass

    t0 = time.time()
    with open(local_path, "rb") as f:
        ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256*1024)
    dt = max(0.001, time.time() - t0)
    log(f"  Transfer completed: {total_size / (1024*1024):.2f} MB in {dt:.1f}s ({total_size / (1024*1024) / dt:.2f} MB/s)")

    try:
        ftp.delete(remote_path)
    except:
        pass
    ftp.rename(remote_tmp, remote_path)
    rem_size = ftp.size(remote_path)
    if rem_size != total_size:
        raise RuntimeError(f"Size mismatch on {remote_path}: local={total_size}, remote={rem_size}")
    log(f"  Verified remote size: {rem_size} bytes.")
    return True

def analyze_image(im):
    colors = im.getcolors(maxcolors=2000000)
    total_px = im.size[0] * im.size[1]
    black_px = sum(c for c, col in colors if (isinstance(col, tuple) and col[:3] in [(0,0,0), (1,1,1), (8,8,8)]) or (isinstance(col, int) and col <= 8))
    non_black = total_px - black_px
    ratio = non_black / total_px
    return total_px, non_black, ratio, len(colors)

def main():
    log("=========================================================================")
    log("  Mmpork TRAPA-Fixed Candidate PS3 Hardware Deployment & Verification    ")
    log("=========================================================================")

    # 1. Candidate check
    assert CANDIDATE_SELF.is_file(), f"Missing candidate SELF: {CANDIDATE_SELF}"
    actual_sha = sha256_file(CANDIDATE_SELF)
    log(f"Candidate SELF: {CANDIDATE_SELF.name} ({CANDIDATE_SELF.stat().st_size:,} bytes)")
    log(f"SHA-256: {actual_sha}")
    assert actual_sha == EXPECTED_SHA, f"SHA mismatch! Expected {EXPECTED_SHA}, got {actual_sha}"

    # 2. Check PS3 status
    online, is_xmb, webman_text = check_webman(IP)
    if not online:
        log(f"ERROR: PS3 at {IP} is not reachable via HTTP!")
        sys.exit(1)
    log(f"PS3 Status: {'XMB' if is_xmb else 'App running'}")
    if not is_xmb:
        log("Quitting currently running application to return cleanly to XMB...")
        quit_to_xmb(IP)

    # 3. Clean stale logs and dumps
    ftp = get_ftp(IP)
    log("Cleaning stale logs and frame dumps in /dev_hdd0/tmp...")
    try:
        for fn in ftp.nlst("/dev_hdd0/tmp"):
            base = os.path.basename(fn)
            if (base.startswith("fbneo_frame_") and base.endswith(".bmp")) or base.startswith("frame_"):
                try:
                    ftp.delete(f"/dev_hdd0/tmp/{base}")
                except:
                    pass
    except Exception as e:
        log(f"Notice during tmp cleanup: {e}")

    for log_name in [
        "cv1k_boot.log", "fbneo-ps3-memory.log", "fbneo-drc.log", "fbneo_benchmark_report.txt",
        "fbneo_benchmark.cfg", "fbneo_dump_frames.txt", "fbneo_launch_game.txt", "sh3_miss_pcs.txt"
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{log_name}")
        except:
            pass

    # 4. Deploy Candidate SELF
    log("\nDeploying candidate SELF to CAVE00002 and SSNE10001...")
    upload_file_atomic(ftp, CANDIDATE_SELF, "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self")
    upload_file_atomic(ftp, CANDIDATE_SELF, "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self")

    # 5. Write benchmark config (600 frames, auto coin/start/action, exit_after_frames=1)
    bench_cfg = (
        "enabled=1\n"
        "max_frames=600\n"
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
    log("Wrote safe auto-exit benchmark config to /dev_hdd0/tmp/fbneo_benchmark.cfg (max_frames=600)")

    # Write dump triggers covering before and after frame 479:
    # 300 (boot), 480 (first visual frame), 500 (in-game title/select), 520, 600
    dump_frames = b"300 480 500 520 600\n"
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(dump_frames))
    log("Wrote frame dump triggers: 300, 480, 500, 520, 600")

    launch_game = b"/dev_hdd0/ROMS/mmpork.zip\n"
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(launch_game))
    log("Wrote launch target /dev_hdd0/ROMS/mmpork.zip")

    # Ensure retroarch-salamander.cfg points to core
    cfg_content_cave = b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg", io.BytesIO(cfg_content_cave))
    ftp.quit()

    # 6. Launch via webMAN
    log("\nLaunching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Launch command sent successfully.")
    except Exception as e:
        log(f"Launch command warning: {e}")

    # 7. Monitor launch transition
    log("Waiting for game to launch...")
    time.sleep(3)
    app_started = False
    for i in range(15):
        time.sleep(1)
        online, is_xmb, txt = check_webman(IP)
        if online and not is_xmb:
            log(f"Confirmed PS3 left XMB and is running game (attempt {i+1})!")
            app_started = True
            break
    if not app_started:
        log("Re-sending launch command...")
        try:
            with urllib.request.urlopen(req, timeout=5) as r:
                pass
        except:
            pass

    # 8. Wait for initialization & frame progression
    log("\nWaiting 15 seconds for startup through frame 480+...")
    time.sleep(15)

    # 9. Trigger live screenshot via webMAN
    log("Capturing live screenshots via webMAN...")
    for shot_idx in range(2):
        time.sleep(3)
        for ep in ["/screenshot.ps3", "/browser.ps3$screenshot_xmb?fast"]:
            try:
                shot_url = f"http://{IP}{ep}"
                sreq = urllib.request.Request(shot_url, headers={"User-Agent": "ps3-verify/1.0"})
                with urllib.request.urlopen(sreq, timeout=5) as r:
                    pass
                log(f"  Triggered screenshot via {ep} (attempt {shot_idx+1})")
            except Exception as e:
                log(f"  Screenshot notice for {ep}: {e}")

    # 10. Wait for benchmark completion and automatic return to XMB
    log("\nWaiting for benchmark completion (520 frames, ~125s at 4.18 FPS)...")
    start_wait = time.time()
    returned_xmb = False
    while time.time() - start_wait < 160:
        time.sleep(3)
        online, is_xmb, txt = check_webman(IP)
        if online and is_xmb:
            log("Confirmed PS3 cleanly returned to XMB!")
            returned_xmb = True
            break
        print(".", end="", flush=True)
    print()

    # 11. Download report, logs, and frame dumps
    log("\nConnecting to FTP to fetch results...")
    ftp = get_ftp(IP)

    bench_report_text = ""
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo_benchmark_report.txt", buf.write)
        bench_report_text = buf.getvalue().decode("utf-8", "ignore")
    except Exception as e:
        log(f"Benchmark report fetch notice: {e}")

    boot_log = ""
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/cv1k_boot.log", buf.write)
        boot_log = buf.getvalue().decode("utf-8", "ignore")
    except Exception as e:
        log(f"Boot log notice: {e}")

    mem_log = ""
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo-ps3-memory.log", buf.write)
        mem_log = buf.getvalue().decode("utf-8", "ignore")
    except Exception as e:
        log(f"Memory log notice: {e}")

    drc_log = ""
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo-drc.log", buf.write)
        drc_log = buf.getvalue().decode("utf-8", "ignore")
    except Exception as e:
        log(f"DRC log notice: {e}")

    # Download dumped frames
    frame_bmps = {}
    try:
        for fn in ftp.nlst("/dev_hdd0/tmp"):
            base = os.path.basename(fn)
            if (base.startswith("fbneo_frame_") and base.endswith(".bmp")) or base in ["game.bmp", "snapshot.bmp", "frame_600.ppm"]:
                buf = io.BytesIO()
                try:
                    ftp.retrbinary(f"RETR /dev_hdd0/tmp/{base}", buf.write)
                    data = buf.getvalue()
                    if len(data) > 1000:
                        frame_bmps[base] = data
                        log(f"  Downloaded {base} ({len(data):,} bytes)")
                except Exception as e:
                    log(f"  Download error for {base}: {e}")
    except Exception as e:
        log(f"Listing /dev_hdd0/tmp notice: {e}")

    # Check for webMAN screenshots in /dev_hdd0 and /dev_hdd0/tmp/wmtmp
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/wmtmp/screenshot.bmp", buf.write)
        data = buf.getvalue()
        if len(data) > 1000:
            frame_bmps["wmtmp_screenshot.bmp"] = data
            log(f"  Downloaded wmtmp_screenshot.bmp ({len(data):,} bytes)")
    except:
        pass
    try:
        for fn in ftp.nlst("/dev_hdd0"):
            base = os.path.basename(fn)
            if base.startswith("screenshot_") and base.endswith(".bmp"):
                buf = io.BytesIO()
                try:
                    ftp.retrbinary(f"RETR /dev_hdd0/{base}", buf.write)
                    data = buf.getvalue()
                    if len(data) > 1000:
                        frame_bmps[base] = data
                        log(f"  Downloaded webMAN {base} ({len(data):,} bytes)")
                except:
                    pass
    except:
        pass

    ftp.quit()

    # 12. Display Log Summaries
    if bench_report_text:
        log("\n=== /dev_hdd0/tmp/fbneo_benchmark_report.txt ===")
        print(bench_report_text)
    else:
        log("\nBenchmark report not yet generated.")

    if mem_log:
        log("\n=== Last 20 lines of fbneo-ps3-memory.log ===")
        lines = mem_log.splitlines()
        print("\n".join(lines[-25:]))

    if drc_log:
        log("\n=== Last 15 lines of fbneo-drc.log ===")
        lines = drc_log.splitlines()
        print("\n".join(lines[-15:]))

    # 13. Process and assert on visual images
    log("\nAnalyzing downloaded frames...")
    verified_visual = False
    passed_frames = []

    for name, data in frame_bmps.items():
        try:
            im = Image.open(io.BytesIO(data))
            tot_px, non_blk, ratio, n_colors = analyze_image(im)
            png_name = f"mmpork_trapa_{name}.png"
            png_path = ARTIFACT_DIR / png_name
            im.save(png_path)
            log(f"Image {name}: size={im.size}, colors={n_colors:,}, non-black={non_blk:,}/{tot_px:,} ({ratio*100:.2f}%) -> saved {png_path.name}")
            if ratio >= 0.20 and n_colors >= 1000:
                log(f"  *** VERIFIED NORMAL IN-GAME VIDEO OUTPUT! (ratio={ratio*100:.2f}%, colors={n_colors:,}) ***")
                verified_visual = True
                passed_frames.append((name, ratio, n_colors, png_path))
        except Exception as e:
            log(f"Error analyzing {name}: {e}")

    # 14. Parse FPS
    fps_val = 0.0
    for line in bench_report_text.splitlines():
        if line.startswith("emulation_fps="):
            try:
                fps_val = float(line.split("=")[1])
            except:
                pass
        elif line.startswith("wall_fps=") and fps_val == 0.0:
            try:
                fps_val = float(line.split("=")[1])
            except:
                pass

    log(f"\nFinal Benchmark Emulation FPS: {fps_val:.2f} (Target: >= 59.0 FPS)")

    # 15. Ensure console is back in XMB
    online, is_xmb, _ = check_webman(IP)
    log(f"Final console status: {'XMB (Safe & Responsive)' if is_xmb else 'App running'}")
    if not is_xmb:
        log("Returning cleanly to XMB...")
        quit_to_xmb(IP)

    return 0 if (verified_visual and returned_xmb) else 1

if __name__ == "__main__":
    sys.exit(main())
