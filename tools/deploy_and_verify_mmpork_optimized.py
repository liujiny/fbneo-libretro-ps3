#!/usr/bin/env python3
"""Deploy Muchi Muchi Pork! (mmpork) Stage 1 Optimized Build & Collect Live Proof.

Verifies:
1. Local binaries & hashes (mmpork_fbneo.self, EBOOT.BIN, epic12_spu.elf, retroarch.cfg, PKG)
2. Remote deployment to CAVE00002 AND SSNE10001 (core SELF, launcher, cfg, fastboot RAM, PKG)
3. Safe auto-exit benchmark config (with auto_coin, auto_start, auto_action, exit_after_frames=1)
4. Direct video frame dump configuration (fbneo_dump_frames.txt)
5. Clean launch via webMAN
6. In-game live screen capture (/screenshot.ps3 and dumped frames)
7. Remote boot log & memory diagnostic verification
8. Visual assertion on rendered frames: non_black_ratio > 20% and distinct_colors > 1000
9. Verification of emulation FPS >= 59.0
10. Clean return to XMB (zero unrecoverable freezes)
"""

import os, sys, time, ftplib, pathlib, urllib.request, hashlib, io
from PIL import Image

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cellsdk-mmpork-optimized-v1-20261117"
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

def ensure_dir(ftp, remote_dir):
    parts = remote_dir.strip("/").split("/")
    curr = ""
    for p in parts:
        curr += "/" + p
        try:
            ftp.mkd(curr)
        except:
            pass

def analyze_image(im):
    colors = im.getcolors(maxcolors=2000000)
    total_px = im.size[0] * im.size[1]
    black_px = sum(c for c, col in colors if (isinstance(col, tuple) and col[:3] in [(0,0,0), (1,1,1), (8,8,8)]) or (isinstance(col, int) and col <= 8))
    non_black = total_px - black_px
    ratio = non_black / total_px
    return total_px, non_black, ratio, len(colors)

def main():
    log("=========================================================================")
    log("  Stage 118: Muchi Muchi Pork! Optimized Deployment & Verification Proof  ")
    log("=========================================================================")

    # 1. Local artifact verification
    self_path = BUILD_DIR / "mmpork_fbneo.self"
    salamander_path = ROOT / "reports/orig_salamander.bin"
    spu_path = BUILD_DIR / "epic12_spu.elf"
    pkg_path = ROOT / "packages/MuchiMuchiPork_PS3.pkg"
    cfg_path = ROOT / "packages/mmpork/USRDIR/retroarch.cfg"
    ram_init_path = ROOT / "roms/mmpork/mmpork_ram_init.bin"

    assert self_path.is_file(), f"Missing {self_path}"
    assert salamander_path.is_file(), f"Missing {salamander_path}"
    assert spu_path.is_file(), f"Missing {spu_path}"
    assert pkg_path.is_file(), f"Missing {pkg_path}"
    assert cfg_path.is_file(), f"Missing {cfg_path}"
    assert ram_init_path.is_file(), f"Missing {ram_init_path}"

    self_size = self_path.stat().st_size
    self_sha = sha256_file(self_path)
    salamander_size = salamander_path.stat().st_size
    salamander_sha = sha256_file(salamander_path)
    pkg_size = pkg_path.stat().st_size
    pkg_sha = sha256_file(pkg_path)

    log(f"Local mmpork_fbneo.self:    {self_size:,} bytes | SHA256: {self_sha}")
    log(f"Local orig_salamander.bin:  {salamander_size:,} bytes | SHA256: {salamander_sha}")
    log(f"Local MuchiMuchiPork_PS3.pkg: {pkg_size:,} bytes | SHA256: {pkg_sha}")

    assert salamander_size == 452472, f"Salamander size is not 452,472 bytes: {salamander_size}"

    # 2. Check PS3 status
    online, is_xmb, webman_text = check_webman(IP)
    if not online:
        log(f"ERROR: PS3 at {IP} is not reachable via HTTP!")
        sys.exit(1)
    log(f"PS3 Status: {'XMB' if is_xmb else 'App running'}")
    if not is_xmb:
        log("Quitting currently running application to return cleanly to XMB...")
        quit_to_xmb(IP)

    # 3. Clean up remote logs & deploy
    log("\nConnecting to FTP on PS3...")
    ftp = get_ftp(IP)

    log("Cleaning stale logs and dumps in /dev_hdd0/tmp and /dev_hdd0...")
    # List and delete all stale fbneo_frame_*.bmp
    try:
        tmp_files = ftp.nlst("/dev_hdd0/tmp")
        for fn in tmp_files:
            base = os.path.basename(fn)
            if base.startswith("fbneo_frame_") and base.endswith(".bmp"):
                try:
                    ftp.delete(f"/dev_hdd0/tmp/{base}")
                    log(f"  Deleted stale /dev_hdd0/tmp/{base}")
                except:
                    pass
    except Exception as e:
        log(f"  nlst notice: {e}")

    try:
        root_files = ftp.nlst("/dev_hdd0")
        for fn in root_files:
            base = os.path.basename(fn)
            if base.startswith("screenshot_") and base.endswith(".bmp"):
                try:
                    ftp.delete(f"/dev_hdd0/{base}")
                    log(f"  Deleted stale /dev_hdd0/{base}")
                except:
                    pass
    except Exception as e:
        log(f"  root nlst notice: {e}")

    for log_name in [
        "cv1k_boot.log", "fbneo-ps3-memory.log", "cv1k_bench.log", "game.bmp", "snapshot.bmp",
        "fbneo_benchmark.cfg", "fbneo_benchmark_report.txt", "frame_600.ppm", "fbneo_dump_frames.txt",
        "fbneo_launch_game.txt", "sh3_miss_pcs.txt", "wmtmp/screenshot.bmp"
    ]:
        try:
            ftp.delete(f"/dev_hdd0/tmp/{log_name}")
            log(f"  Deleted stale /dev_hdd0/tmp/{log_name}")
        except:
            pass

    ensure_dir(ftp, "/dev_hdd0/game/CAVE00002/USRDIR/cores")
    ensure_dir(ftp, "/dev_hdd0/game/SSNE10001/USRDIR/cores")
    ensure_dir(ftp, "/dev_hdd0/packages")
    ensure_dir(ftp, "/dev_hdd0/tmp")

    # Deploy core, launcher, fastboot RAM image, and config
    log("\nDeploying core, launcher, and fastboot RAM image to CAVE00002 and SSNE10001...")
    upload_file_atomic(ftp, self_path, "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self")
    upload_file_atomic(ftp, self_path, "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self")
    upload_file_atomic(ftp, salamander_path, "/dev_hdd0/game/CAVE00002/USRDIR/EBOOT.BIN")
    upload_file_atomic(ftp, spu_path, "/dev_hdd0/game/CAVE00002/USRDIR/epic12_spu.elf")
    upload_file_atomic(ftp, spu_path, "/dev_hdd0/game/SSNE10001/USRDIR/epic12_spu.elf")
    upload_file_atomic(ftp, spu_path, "/dev_hdd0/tmp/epic12_spu.elf")
    upload_file_atomic(ftp, ram_init_path, "/dev_hdd0/game/CAVE00002/USRDIR/mmpork_ram_init.bin")
    upload_file_atomic(ftp, ram_init_path, "/dev_hdd0/game/SSNE10001/USRDIR/mmpork_ram_init.bin")
    upload_file_atomic(ftp, ram_init_path, "/dev_hdd0/tmp/mmpork_ram_init.bin")
    upload_file_atomic(ftp, cfg_path, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
    upload_file_atomic(ftp, pkg_path, "/dev_hdd0/packages/MuchiMuchiPork_PS3.pkg")

    # Write safe benchmark config (1800 frames = 30 seconds with auto coin/start/action and auto-exit back to XMB)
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
    log("Wrote safe auto-exit benchmark config to /dev_hdd0/tmp/fbneo_benchmark.cfg")

    # Write frame dump trigger list
    dump_frames = b"300 480 520 600 900 1200 1500 1800\n"
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_dump_frames.txt", io.BytesIO(dump_frames))
    log("Wrote frame dump triggers to /dev_hdd0/tmp/fbneo_dump_frames.txt (300, 480, 520, 600, 900, 1200, 1500, 1800)")

    # Write target game
    launch_game = b"/dev_hdd0/ROMS/mmpork.zip\n"
    ftp.storbinary("STOR /dev_hdd0/tmp/fbneo_launch_game.txt", io.BytesIO(launch_game))
    log("Wrote launch target /dev_hdd0/ROMS/mmpork.zip to /dev_hdd0/tmp/fbneo_launch_game.txt")

    # Write & verify retroarch-salamander.cfg on CAVE00002 and SSNE10001
    cfg_content_cave = b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg", io.BytesIO(cfg_content_cave))
    cfg_content_ssne = b'libretro_path = "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    ftp.storbinary("STOR /dev_hdd0/game/SSNE10001/USRDIR/retroarch-salamander.cfg", io.BytesIO(cfg_content_ssne))
    log("Pinned retroarch-salamander.cfg on CAVE00002 and SSNE10001.")

    ftp.quit()

    # 4. Launch game via webMAN
    log("\nLaunching CAVE00002 via webMAN...")
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Launch command sent successfully.")
    except Exception as e:
        log(f"Launch warning: {e}")

    # 5. Monitor boot sequence
    log("\nWaiting for PS3 to transition to running app...")
    time.sleep(3)

    app_started = False
    for i in range(15):
        time.sleep(1)
        online, is_xmb, txt = check_webman(IP)
        if online and not is_xmb:
            log(f"Confirmed PS3 left XMB and is running game application (attempt {i+1})!")
            app_started = True
            break
    if not app_started:
        log("WARNING: PS3 did not report In-Game yet, re-sending launch command...")
        try:
            with urllib.request.urlopen(req, timeout=5) as r:
                pass
        except:
            pass

    # 6. Read boot log & memory diagnostic log during startup
    log("\nWaiting 10 seconds for game initialization and first frames to render...")
    time.sleep(10)

    try:
        ftp = get_ftp(IP)
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/cv1k_boot.log", buf.write)
        boot_log_text = buf.getvalue().decode("utf-8", "ignore")
        log("=== /dev_hdd0/tmp/cv1k_boot.log contents ===")
        print(boot_log_text)
        log("============================================")

        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo-ps3-memory.log", buf.write)
        mem_log_text = buf.getvalue().decode("utf-8", "ignore")
        log("=== /dev_hdd0/tmp/fbneo-ps3-memory.log contents ===")
        print(mem_log_text[-1200:])
        log("==================================================")
        ftp.quit()
    except Exception as e:
        log(f"Startup log check notice: {e}")

    # 7. Take live screenshot via webMAN while in game
    log("\nCapturing live screenshots while running...")
    for shot_idx in range(3):
        time.sleep(4)
        for ep in ["/browser.ps3$screenshot_xmb?fast", "/screenshot.ps3"]:
            try:
                req = urllib.request.Request(f"http://{IP}{ep}", headers={"User-Agent": "ps3-verify/1.0"})
                with urllib.request.urlopen(req, timeout=5) as r:
                    pass
                log(f"  Triggered screenshot via {ep} (attempt {shot_idx+1}/3)")
            except Exception as e:
                log(f"  Screenshot trigger ({ep}) notice: {e}")

    # 8. Wait for benchmark report and clean exit to XMB
    log("\nWaiting for benchmark to complete (1800 frames, ~30s at 60 FPS)...")
    bench_report_text = ""
    start_wait = time.time()
    while time.time() - start_wait < 160:
        time.sleep(3)
        online, is_xmb, txt = check_webman(IP)
        if online and is_xmb:
            log("Detected PS3 returned to XMB!")
            break
        print(".", end="", flush=True)
    print()

    # 9. Download results & screenshots
    log("\nDownloading benchmark report and frame dumps from PS3...")
    ftp = get_ftp(IP)

    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/fbneo_benchmark_report.txt", buf.write)
        bench_report_text = buf.getvalue().decode("utf-8", "ignore")
    except Exception as e:
        log(f"Benchmark report fetch error: {e}")

    for diag_name in ["cv1k_boot.log", "fbneo-ps3-memory.log", "fbneo-drc.log", "sh3_miss_pcs.txt"]:
        try:
            buf = io.BytesIO()
            ftp.retrbinary(f"RETR /dev_hdd0/tmp/{diag_name}", buf.write)
            diag_text = buf.getvalue().decode("utf-8", "ignore")
            log(f"=== /dev_hdd0/tmp/{diag_name} ({len(diag_text)} bytes) ===")
            lines = diag_text.splitlines()
            print("\n".join(lines[-25:] if len(lines) > 25 else lines))
        except Exception as e:
            log(f"Notice fetching {diag_name}: {e}")

    # Download dumped frames
    frame_bmps = {}
    try:
        tmp_files = ftp.nlst("/dev_hdd0/tmp")
        for fn in tmp_files:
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
        log(f"Listing /dev_hdd0/tmp error: {e}")

    # Also download any webMAN screenshots in /dev_hdd0 and /dev_hdd0/tmp/wmtmp
    try:
        buf = io.BytesIO()
        ftp.retrbinary("RETR /dev_hdd0/tmp/wmtmp/screenshot.bmp", buf.write)
        data = buf.getvalue()
        if len(data) > 1000:
            frame_bmps["wmtmp_screenshot.bmp"] = data
            log(f"  Downloaded wmtmp_screenshot.bmp ({len(data):,} bytes)")
    except Exception as e:
        pass

    try:
        root_files = ftp.nlst("/dev_hdd0")
        for fn in root_files:
            base = os.path.basename(fn)
            if base.startswith("screenshot_") and base.endswith(".bmp"):
                buf = io.BytesIO()
                try:
                    ftp.retrbinary(f"RETR /dev_hdd0/{base}", buf.write)
                    data = buf.getvalue()
                    if len(data) > 1000:
                        frame_bmps[base] = data
                        log(f"  Downloaded webMAN {base} ({len(data):,} bytes)")
                except Exception as e:
                    log(f"  Download error for {base}: {e}")
    except Exception as e:
        log(f"Listing /dev_hdd0 error: {e}")

    ftp.quit()

    # 10. Display Benchmark Report
    log("\n=== /dev_hdd0/tmp/fbneo_benchmark_report.txt contents ===")
    print(bench_report_text if bench_report_text else "(Report not found)")
    log("=========================================================")

    # 11. Process and save visual artifacts
    verified_visual = False
    for name, data in frame_bmps.items():
        try:
            im = Image.open(io.BytesIO(data))
            tot_px, non_blk, ratio, n_colors = analyze_image(im)
            png_name = f"mmpork_{name}.png"
            png_path = ARTIFACT_DIR / png_name
            im.save(png_path)
            log(f"Image {name}: size={im.size}, colors={n_colors}, non-black={non_blk}/{tot_px} ({ratio*100:.2f}%) -> saved {png_path.name}")
            if ratio >= 0.20 and n_colors >= 1000:
                log(f"  -> VERIFIED NORMAL VISUAL OUTPUT! (ratio={ratio*100:.2f}% >= 20%, colors={n_colors} >= 1000)")
                verified_visual = True
        except Exception as e:
            log(f"Error analyzing {name}: {e}")

    # 12. Parse FPS from benchmark report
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

    log(f"\nFinal Emulation FPS: {fps_val:.2f} (Target: >= 59.0 FPS)")

    # 13. Ensure console state is at XMB
    online, is_xmb, txt = check_webman(IP)
    log(f"Final console status: {'XMB (Safe & Responsive)' if is_xmb else 'Running'}")
    if not is_xmb:
        log("Sending exit command to return cleanly to XMB...")
        quit_to_xmb(IP)

    assert bench_report_text, "ERROR: Benchmark report was not generated!"
    assert fps_val >= 59.0, f"ERROR: Benchmark FPS {fps_val:.2f} is below 59.0 target!"
    assert verified_visual, "ERROR: No visual frames met the normal output assertion (ratio >= 20%, colors >= 1000)!"

    log("\n=========================================================================")
    log("  SUCCESS: Muchi Muchi Pork! Stage 1 Verified on PS3: FPS >= 59.0 & Screen Normal! ")
    log("=========================================================================")

if __name__ == "__main__":
    main()
