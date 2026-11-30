#!/usr/bin/env bash
set -eo pipefail

ROOT="/home/humor/src/fbneo-libretro-ps3"
cd "$ROOT"

echo "=== Packaging DoDonPachi Dai-Fukkatsu Stage 117 Universal PKG ==="
mkdir -p packages/ddpdfk/USRDIR/cores
cp build-cellsdk-stage117-universal-v1-20261117/rel.self packages/ddpdfk/USRDIR/cores/fbneo_libretro_psl1ght.self
cp build-cellsdk/EBOOT_NPDRM.BIN packages/ddpdfk/USRDIR/EBOOT.BIN
cp ps3_dualcore_pkg_20260928/SSNE10001/ICON0.PNG packages/ddpdfk/

./psl1ght-current-src/tools/sfo_pkg/sfo --fromxml packages/ddpdfk/sfo.xml packages/ddpdfk/PARAM.SFO
./psl1ght-current-src/tools/sfo_pkg/pkg --contentid=UP0001-CAVE00001_00-0000000000000001 packages/ddpdfk packages/DoDonPachi_DaiFukkatsu_PS3.pkg

echo "=== Package complete ==="
ls -lh packages/DoDonPachi_DaiFukkatsu_PS3.pkg
sha256sum packages/DoDonPachi_DaiFukkatsu_PS3.pkg
