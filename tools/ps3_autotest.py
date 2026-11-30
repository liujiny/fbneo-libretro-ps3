#!/usr/bin/env python3
"""Unattended PS3 test runner for this FBNeo build.

Pipeline, with no interaction on the console:

  1. (optional) upload a freshly built core SELF,
  2. quit any running app back to the XMB via webMAN MOD,
  3. write /dev_hdd0/tmp/fbneo_launch_game.txt and fbneo_benchmark.cfg,
  4. launch the app with webMAN MOD (/mount.ps3/dev_hdd0/game/SSNE10001),
  5. the frontend auto-loads that content (platform_ps3.c hook), the in-core
     benchmark auto-coins, auto-starts, plays to max_frames and shuts the app
     down again,
  6. poll /dev_hdd0/tmp/fbneo_benchmark_report.txt over FTP and store it.

Usage:
  tools/ps3_autotest.py --game ddpdfk --frames 900
  tools/ps3_autotest.py --game mushisam --frames 2400 --wait 360 \
      --deploy build-cellsdk-auto/RetroArch_FBNeo_auto.self
"""

import argparse
import datetime
import ftplib
import io
import pathlib
import sys
import time
import urllib.error
import urllib.request

IP_DEFAULT = "192.168.2.230"
USRDIR = "/dev_hdd0/game/SSNE10001/USRDIR"
CORE = USRDIR + "/cores/fbneo_libretro_psl1ght.self"
APP_DIR = "/dev_hdd0/game/SSNE10001"
ROM_DIR = "/dev_hdd0/ROMS"
TMP = "/dev_hdd0/tmp"
CFG_PATH = TMP + "/fbneo_benchmark.cfg"
# The launcher reads this to decide which core to load; it gets rewritten by the
# frontend, so pin it before every run.
SALAMANDER_CFG = USRDIR + "/retroarch-salamander.cfg"

LAUNCH_PATH = TMP + "/fbneo_launch_game.txt"
REPORT_PATH = TMP + "/fbneo_benchmark_report.txt"
REPO = pathlib.Path(__file__).resolve().parents[1]
REPORT_DIR = REPO / "reports" / "bench"


def log(msg):
    print("[%s] %s" % (datetime.datetime.now().strftime("%H:%M:%S"), msg), flush=True)


def http_get(ip, path, timeout=20.0):
    # /quit.ps3 unloads webMAN, including the HTTP/FTP control services.
    # An app exit is /xmb.ps3$exit; reject the destructive typo before networking.
    command = path.split("?", 1)[0]
    if command == "/quit.ps3" or command.startswith("/quit.ps3/"):
        raise ValueError("/quit.ps3 stops webMAN; use /xmb.ps3$exit to exit a game")
    url = "http://%s%s" % (ip, path)
    req = urllib.request.Request(url, headers={"User-Agent": "fbneo-autotest/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, r.read(65536)
    except urllib.error.HTTPError as e:
        return e.code, b""
    except Exception as e:
        return None, str(e).encode()


def ftp(ip, timeout=30):
    f = ftplib.FTP()
    f.connect(ip, 21, timeout=timeout)
    f.login("anonymous", "anonymous")
    return f


def ftp_write(ip, remote, data):
    f = ftp(ip)
    try:
        f.storbinary("STOR " + remote, io.BytesIO(data))
    finally:
        f.quit()


def ftp_read(ip, remote):
    f = ftp(ip)
    try:
        buf = io.BytesIO()
        f.retrbinary("RETR " + remote, buf.write)
        return buf.getvalue()
    finally:
        f.quit()


def ftp_size(ip, remote):
    f = ftp(ip)
    try:
        try:
            return f.size(remote)
        except ftplib.error_perm:
            return None
    finally:
        f.quit()


def ftp_delete(ip, remote):
    f = ftp(ip)
    try:
        try:
            f.delete(remote)
        except ftplib.error_perm:
            pass
    finally:
        f.quit()


def app_running(ip):
    status, body = http_get(ip, "/cpursx.ps3", timeout=8.0)
    if status != 200:
        return None
    text = body.decode("utf-8", "ignore")
    # "(XMB)" is printed in the memory line when no app is loaded
    return "(XMB)" not in text


def wait_for_xmb(ip, timeout=90.0):
    # Recovery may briefly restart HTTP/FTP before XMB becomes observable.
    # A timeout is an unknown state, never permission to replace a live core.
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if app_running(ip) is False:
            return True
        time.sleep(2.0)
    return False



def ensure_xmb_before_control_writes(ip):
    """Never modify launch controls or mount while app state is unknown/live."""
    state = app_running(ip)
    if state is None:
        raise RuntimeError("console state unavailable; refusing test-control writes or launch")
    if state:
        log("app is running, quitting to XMB before changing test controls")
        http_get(ip, "/xmb.ps3$exit")
        if not wait_for_xmb(ip):
            raise RuntimeError("could not get back to the XMB; no further control writes or launch")
    # Ensure any leftover virtual disc is ejected before mount
    http_get(ip, "/mount.ps3/unmount", timeout=10.0)


def deploy_core(ip, local_path):
    data = pathlib.Path(local_path).read_bytes()
    size = len(data)
    log("uploading core: %s (%d bytes)" % (local_path, size))
    remote_new = CORE + ".new"
    ftp_write(ip, remote_new, data)
    got = ftp_size(ip, remote_new)
    if got != size:
        raise RuntimeError("upload size mismatch: remote=%s local=%d" % (got, size))
    f = ftp(ip)
    try:
        try:
            f.delete(CORE)
        except ftplib.error_perm:
            pass
        f.rename(remote_new, CORE)
    finally:
        f.quit()
    log("core deployed")


def write_config(ip, frames, coin_frame, start_frame, action_frame,
                 coin_retry=120, start_retry=240, start_retry_count=8, warmup=None,
                 save_state_frame=0, load_state=0, log_window_frames=120, auto_bomb=1):
    """Retry mode: coin/start pulses are repeated on an interval, so the game
    picks them up as soon as its title screen accepts input. No per-game
    timing tuning is required."""
    cfg = "\n".join([
        "enabled=1",
        "max_frames=%d" % frames,
        "warmup_frames=%d" % (warmup if warmup is not None else max(60, frames // 8)),
        "auto_coin=1",
        "coin_frame=%d" % coin_frame,
        "coin_duration=30",
        "coin_retry_interval=%d" % coin_retry,
        "auto_start=1",
        "start_frame=%d" % start_frame,
        "start_duration=20",
        "start_retry_interval=%d" % start_retry,
        "start_retry_count=%d" % start_retry_count,
        "auto_action=1",
        "auto_bomb=%d" % auto_bomb,
        "action_start_frame=%d" % action_frame,
        "action_interval=4",
        "exit_after_frames=1",
        "log_window_frames=%d" % log_window_frames,
        "save_state_frame=%d" % save_state_frame,
        "load_state=%d" % load_state,
        "",
    ])
    ftp_write(ip, CFG_PATH, cfg.encode())
    log("benchmark config written (max_frames=%d)" % frames)


def pin_launcher_core(ip):
    """Point the launcher at the FBNeo core; the frontend rewrites this file."""
    text = 'libretro_path = "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    try:
        raw = ftp_read(ip, SALAMANDER_CFG)
        if isinstance(raw, bytes):
            raw = raw.decode("utf-8", "replace")
        if raw.strip() == text.strip():
            return False
    except Exception:
        pass
    ftp_write(ip, SALAMANDER_CFG, text.encode())
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ip", default=IP_DEFAULT)
    ap.add_argument("--game", required=True, help="rom name without .zip, e.g. ddpdfk")
    ap.add_argument("--frames", type=int, default=900)
    ap.add_argument("--wait", type=int, default=45, help="seconds to wait for the report")
    ap.add_argument("--deploy", help="local SELF to upload before the run")
    ap.add_argument("--keep-report", action="store_true", help="do not delete an old report")
    ap.add_argument("--coin-frame", type=int, default=None)
    ap.add_argument("--coin-retry", type=int, default=120, help="coin retry interval (0 for single pulse)")
    ap.add_argument("--start-frame", type=int, default=None)
    ap.add_argument("--start-retry", type=int, default=240, help="start retry interval (0 for single pulse)")
    ap.add_argument("--start-retry-count", type=int, default=8, help="START retry count; 0 keeps attempting continues throughout the test")
    ap.add_argument("--auto-bomb", type=int, choices=(0, 1), default=1, help="requires benchmark core with auto_bomb support; 0 disables scripted Button 2")
    ap.add_argument("--action-frame", type=int, default=None)
    ap.add_argument("--warmup", type=int, default=None, help="frames to skip before measuring")
    ap.add_argument("--save-state-frame", type=int, default=0, help="save a core state at this frame")
    ap.add_argument("--load-state", type=int, default=0, help="restore the saved state at startup")
    ap.add_argument("--log-window-frames", type=int, default=120,
                    help="periodic benchmark disk-log interval; 0 disables writes inside the measured window")
    args = ap.parse_args()
    if args.log_window_frames < 0:
        ap.error("--log-window-frames must be non-negative")
    if args.start_retry_count < 0:
        ap.error("--start-retry-count must be non-negative")

    ip = args.ip
    rom = args.game if args.game.endswith(".zip") else args.game + ".zip"
    rom_path = "%s/%s" % (ROM_DIR, rom)

    coin = args.coin_frame if args.coin_frame is not None else 120
    start = args.start_frame if args.start_frame is not None else 240
    action = args.action_frame if args.action_frame is not None else 400
    warmup = args.warmup

    log("target: %s" % rom_path)

    ensure_xmb_before_control_writes(ip)
    if args.deploy:
        deploy_core(ip, args.deploy)

    # The memory log is append-only across launches. Only a restore record
    # written by this launch can certify the requested checkpoint test.
    memory_log_offset = ftp_size(ip, TMP + "/fbneo-ps3-memory.log") or 0

    if not args.keep_report:
        ftp_delete(ip, REPORT_PATH)

    write_config(ip, args.frames, coin, start, action,
                 coin_retry=args.coin_retry, start_retry=args.start_retry,
                 start_retry_count=args.start_retry_count, auto_bomb=args.auto_bomb,
                 warmup=warmup,
                 save_state_frame=args.save_state_frame, load_state=args.load_state,
                 log_window_frames=args.log_window_frames)
    ftp_write(ip, LAUNCH_PATH, (rom_path + "\n").encode())
    log("launch target written")

    # Recheck after FTP transfers: an unknown state is never a launch grant.
    # The first guard already ensured old-instance shutdown before config writes.
    ensure_xmb_before_control_writes(ip)

    # The frontend rewrites retroarch-salamander.cfg when it exits, and that happens
    # after the quit above, so pin the core again here or the launcher loads the
    # previous core (mame2003) instead of FBNeo.
    if pin_launcher_core(ip):
        log("launcher core re-pinned to fbneo")

    # webMAN's launch is flaky: it answers 200 even when the app does not start,
    # and the boot log not appearing means the core never ran. Retry until the
    # process is up.
    launched = False
    for attempt in range(1, 7):
        status, _ = http_get(ip, "/mount.ps3" + APP_DIR + "/", timeout=45.0)
        log("webMAN mount -> %s (attempt %d)" % (status, attempt))
        # Wait up to 35s for the process to start or a short snapshot to complete
        check_deadline = time.monotonic() + 35.0
        while time.monotonic() < check_deadline:
            time.sleep(3.0)
            if not args.keep_report and ftp_size(ip, REPORT_PATH):
                log("fresh report already present after launch observation")
                launched = True
                break
            observed_state = app_running(ip)
            if observed_state is True:
                log("app confirmed running (attempt %d)" % attempt)
                launched = True
                break
        if launched:
            break
        observed_state = app_running(ip)
        if observed_state is None:
            raise RuntimeError("launch state unknown; no further mount issued, inspect this launch")
    if not launched:
        log("could not start the app after 6 attempts")

    deadline = time.monotonic() + args.wait
    size = None
    while time.monotonic() < deadline:
        time.sleep(5.0)
        try:
            size = ftp_size(ip, REPORT_PATH)
        except ftplib.all_errors as error:
            # A dropped observation connection is not a stopped guest. Keep
            # observing this launch; never deploy or mount from this branch.
            log("report observation interrupted (%s); retrying same launch" % error)
            continue
        if size:
            log("report appeared (%d bytes)" % size)
            break
    if not size:
        state = app_running(ip)
        log("NO REPORT after %ds; app_running=%s; observation timed out, process left for inspection" % (args.wait, state))
        return 2

    raw = ftp_read(ip, REPORT_PATH).decode("utf-8", "ignore")
    raw += "\nbenchmark_log_window_frames=%d\n" % args.log_window_frames
    # Requested protocol, not proof that an older core implements auto_bomb.
    for name, value in (("auto_bomb", args.auto_bomb),
                        ("start_retry_count", args.start_retry_count),
                        ("start_retry_interval", args.start_retry),
                        ("coin_frame", coin), ("start_frame", start),
                        ("action_frame", action), ("load_state", args.load_state)):
        raw += "requested_%s=%d\n" % (name, value)
    if args.load_state:
        memory_bytes = ftp_read(ip, TMP + "/fbneo-ps3-memory.log")
        if len(memory_bytes) >= memory_log_offset:
            memory_bytes = memory_bytes[memory_log_offset:]
        memory_log = memory_bytes.decode("utf-8", "ignore")
        restores = [line for line in memory_log.splitlines() if "[BENCH STATE] restore ok=" in line]
        if not restores or "restore ok=1 " not in restores[-1]:
            raise RuntimeError("this launch has no verified checkpoint restore; refusing to report it as a quick-state benchmark")
        raw += "\ncheckpoint_restore_verified=1\n"
        log("checkpoint restore verified")
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    out = REPORT_DIR / ("%s_%s.txt" % (args.game, stamp))
    out.write_text(raw, encoding="utf-8")

    # Also retrieve SH3 static recompiler miss addresses if present
    miss_size = ftp_size(ip, TMP + "/sh3_miss_pcs.txt")
    if miss_size:
        miss_data = ftp_read(ip, TMP + "/sh3_miss_pcs.txt").decode("utf-8", "ignore")
        miss_file = REPORT_DIR / ("%s_%s_misses.txt" % (args.game, stamp))
        miss_file.write_text(miss_data, encoding="utf-8")
        miss_count = len([l for l in miss_data.splitlines() if l.strip()])
        log("saved miss list: %s (%d missed PCs)" % (miss_file, miss_count))

    # Also retrieve frame_600.ppm if dumped
    ppm_size = ftp_size(ip, TMP + "/frame_600.ppm")
    if ppm_size:
        ppm_data = ftp_read(ip, TMP + "/frame_600.ppm")
        ppm_file = REPORT_DIR / "frame_600.ppm"
        ppm_file.write_bytes(ppm_data)
        ppm_stamp_file = REPORT_DIR / ("%s_%s_frame_600.ppm" % (args.game, stamp))
        ppm_stamp_file.write_bytes(ppm_data)
        log("saved frame dump: %s (%d bytes)" % (ppm_file, ppm_size))

    # Also capture live screenshot from webMAN if still running
    try:
        http_get(ip, "/screenshot.ps3")
        time.sleep(2)
        shot_size = ftp_size(ip, TMP + "/game.bmp")
        if shot_size:
            shot_data = ftp_read(ip, TMP + "/game.bmp")
            shot_file = REPORT_DIR / ("%s_%s.bmp" % (args.game, stamp))
            shot_file.write_bytes(shot_data)
            log("captured screenshot: %s (%d bytes)" % (shot_file, shot_size))
    except Exception as e:
        log("screenshot notice: %s" % e)

    metrics = {}
    for line in raw.splitlines():
        if "=" in line and not line.startswith("["):
            k, v = line.split("=", 1)
            metrics[k.strip()] = v.strip()

    log("saved: %s" % out)
    for key in ("game", "hardware", "benchmarked_frames", "wall_fps", "emulation_fps",
                "frame_time_avg_ms", "frame_time_max_ms", "allocation_failures",
                "epic12_blitter_commands", "non_black_pixels", "non_black_pixel_ratio",
                "system_live", "user_memory_final"):
        if key in metrics:
            print("  %-24s %s" % (key, metrics[key]))

    log("console state: %s" % ("XMB (app exited)" if app_running(ip) is False else "still running"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
