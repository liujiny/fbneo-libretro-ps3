#!/usr/bin/env python3
"""Restore PS3 to Manual Play Mode for Muchi Muchi Pork! (mmpork):
1. Delete and disable all benchmark configurations (enabled=0, remove dump lists).
2. Deploy the latest verified AOT expansion core (b520edd7...).
3. Pin retroarch-salamander.cfg to point to the core.
4. Launch the game via webMAN mount so user can play with their controller.
"""

import ftplib
import pathlib
import sys
import time
import urllib.request

IP = "192.168.2.230"
CORE_LOCAL = pathlib.Path("build-cellsdk-mmpork-aot-expansion-20261118/mmpork_fbneo.self")
CORE_REMOTE = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"

def upload_atomic(ftp, local_data, remote_path):
    tmp = remote_path + ".tmp"
    with open(local_data, "rb") if isinstance(local_data, (str, pathlib.Path)) else local_data as f:
        ftp.storbinary(f"STOR {tmp}", f)
    try:
        ftp.delete(remote_path)
    except:
        pass
    ftp.rename(tmp, remote_path)

def main():
    print("=========================================================================")
    print("  Restoring PS3 Muchi Muchi Pork! to Interactive Manual Play Mode        ")
    print("=========================================================================")

    # 1. Check webMAN connectivity
    try:
        with urllib.request.urlopen(f"http://{IP}/cpursx.ps3", timeout=3) as resp:
            html = resp.read().decode("utf-8", errors="ignore")
            if "XMB" not in html:
                print("Console is currently running an application. Sending quit to XMB...")
                with urllib.request.urlopen(f"http://{IP}/pad.ps3?ps", timeout=5):
                    pass
                time.sleep(2)
    except Exception as e:
        print("Notice checking XMB:", e)

    # 2. Connect FTP
    ftp = ftplib.FTP(IP, timeout=10)
    ftp.login("anonymous", "anonymous")
    print("Connected via FTP.")

    # 3. Disable benchmark config
    cfg_disabled = "enabled=0\nauto_coin=0\nauto_start=0\nauto_action=0\nexit_after_frames=0\n"
    tmp_cfg = "/tmp/fbneo_benchmark_disabled.cfg"
    with open(tmp_cfg, "w") as f:
        f.write(cfg_disabled)

    for path in [
        "/dev_hdd0/tmp/fbneo_benchmark.cfg",
        "/dev_hdd0/tmp/fbneo_benchmark.txt",
        "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.cfg",
        "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_benchmark.txt",
    ]:
        upload_atomic(ftp, tmp_cfg, path)
        print(f"  Disabled benchmark at {path}")

    # Remove dump frames files
    for path in [
        "/dev_hdd0/tmp/fbneo_dump_frames.txt",
        "/dev_hdd0/game/CAVE00002/USRDIR/fbneo_dump_frames.txt",
    ]:
        try:
            ftp.delete(path)
            print(f"  Removed {path}")
        except:
            pass

    # 4. Deploy latest core
    if CORE_LOCAL.exists():
        print(f"Deploying latest core ({CORE_LOCAL.stat().st_size:,} bytes)...")
        upload_atomic(ftp, CORE_LOCAL, CORE_REMOTE)
        print("  Core deployed successfully.")
    else:
        print("  Notice: local core not found, keeping existing deployed core.")

    # 5. Pin retroarch-salamander.cfg
    sal_content = f'libretro_path = "{CORE_REMOTE}"\n'
    tmp_sal = "/tmp/salamander_manual.cfg"
    with open(tmp_sal, "w") as f:
        f.write(sal_content)
    upload_atomic(ftp, tmp_sal, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")
    print("  Pinned retroarch-salamander.cfg.")

    ftp.quit()

    # 6. Launch game via webMAN
    launch_url = f"http://{IP}/mount.ps3/dev_hdd0/game/CAVE00002/"
    print(f"\nLaunching game on PS3 via {launch_url}...")
    req = urllib.request.Request(launch_url, headers={"User-Agent": "ps3-verify/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            pass
        print("  Mount command sent.")
    except Exception as e:
        print("  Launch notice:", e)

    # 7. Verify launch
    print("Waiting for game to boot on PS3...")
    for _ in range(10):
        time.sleep(2)
        try:
            with urllib.request.urlopen(f"http://{IP}/cpursx.ps3", timeout=3) as resp:
                html = resp.read().decode("utf-8", errors="ignore")
                if "XMB" not in html:
                    print("\n>> SUCCESS: Game is now actively running on PS3 in manual interactive mode!")
                    print(">> You can now control the game with your controller, play through Stage 1, and save state!")
                    return
        except:
            pass

    print("\n>> Game mount issued. Please check your PS3 screen!")

if __name__ == "__main__":
    main()
