#!/usr/bin/env python3
"""Deploy Muchi Muchi Pork! (mmpork) standalone & core to PS3.

Completely isolated from ddpdfk:
- Uses standalone CAVE00002 title ID and mmpork_fbneo.self
- Preserves all ddpdfk cores and config files
- Pre-stages fastboot RAM snapshot (mmpork_ram_init.bin) and SPU firmware (epic12_spu.elf)
"""

import os, sys, time, ftplib, pathlib, urllib.request

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.231"
ROOT = pathlib.Path(__file__).resolve().parents[1]
DEPLOY_DIR = ROOT / "build-cellsdk-mmpork-optimized-v1-20261117/deploy"

def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

def check_webman(ip):
    try:
        url = f"http://{ip}/cpursx.ps3"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-deploy/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            text = r.read().decode("utf-8", "ignore")
            is_xmb = "(XMB)" in text
            log(f"webMAN MOD online. Mode: {'XMB' if is_xmb else 'In-Game/App'}")
            return True, is_xmb
    except Exception as e:
        log(f"webMAN check failed: {e}")
        return False, False

def quit_to_xmb(ip):
    try:
        url = f"http://{ip}/xmb.ps3$exit"
        req = urllib.request.Request(url, headers={"User-Agent": "ps3-deploy/1.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log("Sent quit command to webMAN, waiting for XMB...")
        for _ in range(20):
            time.sleep(2)
            online, is_xmb = check_webman(ip)
            if online and is_xmb:
                log("Confirmed returned to XMB.")
                return
    except Exception as e:
        log(f"Quit command warning: {e}")

def get_ftp(ip):
    ftp = ftplib.FTP()
    ftp.connect(ip, 21, timeout=30)
    ftp.login("anonymous", "anonymous")
    return ftp

def upload_file_atomic(ftp, local_path, remote_path):
    local_path = pathlib.Path(local_path)
    if not local_path.exists():
        log(f"Error: Local file {local_path} does not exist!")
        return False
    total_size = local_path.stat().st_size
    log(f"Uploading {local_path.name} ({total_size / (1024*1024):.1f} MB) -> {remote_path} ...")

    remote_tmp = remote_path + ".upload"
    for attempt in range(1, 4):
        try:
            ftp.delete(remote_tmp)
        except:
            pass

        uploaded = 0
        t0 = time.time()
        last_t = t0

        def callback(chunk):
            nonlocal uploaded, last_t
            uploaded += len(chunk)
            now = time.time()
            if now - last_t >= 2.0 or uploaded == total_size:
                speed = (uploaded / (1024*1024)) / max(0.001, now - t0)
                pct = (uploaded / total_size) * 100
                print(f"  {uploaded / (1024*1024):.1f} / {total_size / (1024*1024):.1f} MB ({pct:.1f}%) @ {speed:.2f} MB/s", end="\r", flush=True)
                last_t = now

        try:
            with open(local_path, "rb") as f:
                ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256*1024, callback=callback)
            print()
        except Exception as e:
            print(f"\nUpload error: {e}, reconnecting...")
            ftp = get_ftp(IP)

        try:
            rem_size = ftp.size(remote_tmp)
        except Exception:
            ftp = get_ftp(IP)
            rem_size = ftp.size(remote_tmp)

        if rem_size == total_size:
            try:
                ftp.delete(remote_path)
            except:
                pass
            ftp.rename(remote_tmp, remote_path)
            log(f"Successfully deployed {remote_path} ({rem_size} bytes)")
            return True
        log(f"Attempt {attempt} size mismatch: local={total_size}, remote={rem_size}. Retrying...")
        time.sleep(2)

    raise RuntimeError(f"Failed to upload {remote_path} after 3 attempts")

def ensure_dir(ftp, remote_dir):
    parts = remote_dir.strip("/").split("/")
    curr = ""
    for p in parts:
        curr += "/" + p
        try:
            ftp.mkd(curr)
        except:
            pass

def launch_game(ip, title_id="CAVE00002"):
    log(f"Launching {title_id} via webMAN...")
    url = f"http://{ip}/mount.ps3/dev_hdd0/game/{title_id}/"
    req = urllib.request.Request(url, headers={"User-Agent": "ps3-deploy/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=5) as r:
            pass
        log(f"Launch command sent to webMAN for /dev_hdd0/game/{title_id}/")
    except Exception as e:
        log(f"Launch warning: {e}")

def main():
    log(f"=== Starting Muchi Muchi Pork! (mmpork) Deploy to {IP} ===")
    online, is_xmb = check_webman(IP)
    if not online:
        log(f"PS3 at {IP} is offline. Staging bundle is prepared locally in {DEPLOY_DIR}.")
        log("Run this script again once PS3 is booted and connected.")
        return

    if not is_xmb:
        quit_to_xmb(IP)

    ftp = get_ftp(IP)

    # 1. Deploy Standalone CAVE00002
    ensure_dir(ftp, "/dev_hdd0/game/CAVE00002/USRDIR/cores")
    ensure_dir(ftp, "/dev_hdd0/packages")
    ensure_dir(ftp, "/dev_hdd0/tmp")

    # Core & Assets
    upload_file_atomic(ftp, DEPLOY_DIR / "mmpork_fbneo.self", "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self")
    if (DEPLOY_DIR / "mmpork_ram_init.bin").exists():
        upload_file_atomic(ftp, DEPLOY_DIR / "mmpork_ram_init.bin", "/dev_hdd0/game/CAVE00002/USRDIR/mmpork_ram_init.bin")
    upload_file_atomic(ftp, DEPLOY_DIR / "epic12_spu.elf", "/dev_hdd0/game/CAVE00002/USRDIR/epic12_spu.elf")
    upload_file_atomic(ftp, ROOT / "packages/mmpork/USRDIR/EBOOT.BIN", "/dev_hdd0/game/CAVE00002/USRDIR/EBOOT.BIN")
    upload_file_atomic(ftp, ROOT / "packages/mmpork/PARAM.SFO", "/dev_hdd0/game/CAVE00002/PARAM.SFO")
    upload_file_atomic(ftp, ROOT / "packages/mmpork/ICON0.PNG", "/dev_hdd0/game/CAVE00002/ICON0.PNG")

    cfg_file = ROOT / "packages/mmpork/USRDIR/retroarch.cfg"
    if cfg_file.exists():
        upload_file_atomic(ftp, cfg_file, "/dev_hdd0/game/CAVE00002/USRDIR/retroarch.cfg")
    info_file = ROOT / "packages/mmpork/USRDIR/info/fbneo_libretro.info"
    if info_file.exists():
        ensure_dir(ftp, "/dev_hdd0/game/CAVE00002/USRDIR/info")
        upload_file_atomic(ftp, info_file, "/dev_hdd0/game/CAVE00002/USRDIR/info/fbneo_libretro.info")

    if (DEPLOY_DIR / "mmpork_ram_init.bin").exists():
        upload_file_atomic(ftp, DEPLOY_DIR / "mmpork_ram_init.bin", "/dev_hdd0/tmp/mmpork_ram_init.bin")
        upload_file_atomic(ftp, DEPLOY_DIR / "mmpork_ram_init.bin", "/dev_hdd0/ROMS/mmpork_ram_init.bin")
    upload_file_atomic(ftp, DEPLOY_DIR / "epic12_spu.elf", "/dev_hdd0/tmp/epic12_spu.elf")

    # Standalone PKG
    upload_file_atomic(ftp, DEPLOY_DIR / "MuchiMuchiPork_PS3.pkg", "/dev_hdd0/packages/MuchiMuchiPork_PS3.pkg")

    # Upload distinct core to SSNE10001 cores folder (DO NOT overwrite fbneo_libretro_psl1ght.self!)
    upload_file_atomic(ftp, DEPLOY_DIR / "mmpork_fbneo.self", "/dev_hdd0/game/SSNE10001/USRDIR/cores/mmpork_fbneo.self")

    # Provide salamander cfg for CAVE00002
    salamander_cfg = b'libretro_path = "/dev_hdd0/game/CAVE00002/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
    import io
    ftp.storbinary("STOR /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg", io.BytesIO(salamander_cfg))
    log("Wrote /dev_hdd0/game/CAVE00002/USRDIR/retroarch-salamander.cfg")

    # Post-check: Verify ddpdfk in SSNE10001 is completely intact
    log("Verifying ddpdfk core in SSNE10001 is untouched...")
    import hashlib
    h = hashlib.sha256()
    ftp.retrbinary("RETR /dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self", h.update)
    ddpdfk_hash = h.hexdigest()
    expected_ddpdfk = "16fb25647e4315543b9a9540574a783ddced03a9b11773b780c3dbecf5a1bbbc"
    if ddpdfk_hash == expected_ddpdfk:
        log(f"VERIFIED: ddpdfk baseline core in SSNE10001 is 100% UNTOUCHED ({ddpdfk_hash})")
    else:
        log(f"WARNING: ddpdfk hash in SSNE10001 is {ddpdfk_hash}")

    log("Deployment completed successfully!")
    if "--launch" in sys.argv:
        time.sleep(2)
        launch_game(IP, "CAVE00002")

if __name__ == "__main__":
    main()
