#!/usr/bin/env python3
"""Package and Deploy Stage 112 Standalone PKG to PS3.
"""
import os, sys, shutil, subprocess, hashlib, ftplib
from pathlib import Path

ROOT = Path('/home/humor/src/fbneo-libretro-ps3')
os.chdir(ROOT)

STAGE112_CORE = ROOT / "build-cellsdk-stage112-final-margin-v1-20261117/rel.self"
assert STAGE112_CORE.exists(), "Stage 112 core does not exist!"

def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while chunk := f.read(1024*1024):
            h.update(chunk)
    return h.hexdigest()

core_size = STAGE112_CORE.stat().st_size
core_sha = sha(STAGE112_CORE)
print(f"Stage 112 Core: {STAGE112_CORE} ({core_size} bytes, SHA256: {core_sha})")

# 1. Package PKG
print("[1] Packaging Stage 112 PKG...")
pkg_cores = ROOT / "packages/ddpdfk/USRDIR/cores"
pkg_cores.mkdir(parents=True, exist_ok=True)
shutil.copy2(STAGE112_CORE, pkg_cores / "fbneo_libretro_psl1ght.self")

cmd_sfo = [
    str(ROOT / "psl1ght-current-src/tools/sfo_pkg/sfo"),
    "--fromxml",
    str(ROOT / "packages/ddpdfk/sfo.xml"),
    str(ROOT / "packages/ddpdfk/PARAM.SFO")
]
subprocess.run(cmd_sfo, check=True)

pkg_output = ROOT / "packages/DoDonPachi_DaiFukkatsu_PS3.pkg"
cmd_pkg = [
    str(ROOT / "psl1ght-current-src/tools/sfo_pkg/pkg"),
    "--contentid=UP0001-CAVE00001_00-0000000000000001",
    str(ROOT / "packages/ddpdfk"),
    str(pkg_output)
]
subprocess.run(cmd_pkg, check=True)

pkg_size = pkg_output.stat().st_size
pkg_sha = sha(pkg_output)
print(f"Standalone PKG generated: {pkg_output} ({pkg_size} bytes, SHA256: {pkg_sha})")

# 2. Deploy to PS3
IP = "192.168.2.231"
print(f"[2] Deploying Stage 112 Core & PKG to PS3 ({IP})...")

def upload_atomic(ftp, local_path, remote_path):
    local_path = Path(local_path)
    total_size = local_path.stat().st_size
    remote_tmp = remote_path + ".upload"
    for attempt in range(1, 4):
        try: ftp.delete(remote_tmp)
        except: pass
        try:
            with open(local_path, "rb") as f:
                ftp.storbinary(f"STOR {remote_tmp}", f, blocksize=256*1024)
            rem_size = ftp.size(remote_tmp)
            if rem_size == total_size:
                try: ftp.delete(remote_path)
                except: pass
                ftp.rename(remote_tmp, remote_path)
                print(f"Successfully uploaded {remote_path} ({rem_size} bytes)")
                return
        except Exception as e:
            print(f"Upload error: {e}")
            ftp = ftplib.FTP(IP, timeout=30)
            ftp.login()
    raise RuntimeError(f"Failed to upload {remote_path}")

ftp = ftplib.FTP(IP, timeout=30)
ftp.login()

# Upload PKG
upload_atomic(ftp, pkg_output, "/dev_hdd0/packages/DoDonPachi_DaiFukkatsu_PS3.pkg")

# Deploy live core
upload_atomic(ftp, STAGE112_CORE, "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self")
upload_atomic(ftp, STAGE112_CORE, "/dev_hdd0/game/CAVE00001/USRDIR/cores/fbneo_libretro_psl1ght.self")

# Update salamander
salamander_cfg_ssne = b'libretro_path = "/dev_hdd0/game/SSNE10001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
salamander_cfg_cave = b'libretro_path = "/dev_hdd0/game/CAVE00001/USRDIR/cores/fbneo_libretro_psl1ght.self"\n'
with open('/tmp/sal_ssne.cfg', 'wb') as f: f.write(salamander_cfg_ssne)
with open('/tmp/sal_cave.cfg', 'wb') as f: f.write(salamander_cfg_cave)
upload_atomic(ftp, '/tmp/sal_ssne.cfg', '/dev_hdd0/game/SSNE10001/USRDIR/retroarch-salamander.cfg')
upload_atomic(ftp, '/tmp/sal_cave.cfg', '/dev_hdd0/game/CAVE00001/USRDIR/retroarch-salamander.cfg')

# Clean benchmark files so game boots directly to full interactive mode
print("[3] Cleaning test benchmark control files on PS3...")
for fn in ['fbneo_benchmark.cfg', 'fbneo_launch_game.txt', 'fbneo_longtest.cfg']:
    try: ftp.delete(f'/dev_hdd0/tmp/{fn}')
    except: pass

ftp.quit()
print("Stage 112 deployment and cleanup complete!")
