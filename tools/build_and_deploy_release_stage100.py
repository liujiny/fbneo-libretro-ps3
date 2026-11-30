#!/usr/bin/env python3
"""Deploy full-VRAM Stage100 after snapshot gates, without changing audio settings."""
from pathlib import Path
import sys,os,json,hashlib,shutil,time
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT)
sys.path.insert(0,str(ROOT/'tools'));import ps3_autotest as t
ip='192.168.2.231';base=Path('build-cellsdk-stage100-savestate-clean-v1-20261116')
m=json.loads((base/'validation_manifest.json').read_text())
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(base/'rel.self')==m['self_sha256']
for frames in (90,360):
 v=json.loads(Path(f'reports/bench/stage100_snapshots_verified_20261116/verified_{frames}.json').read_text())
 assert v['core_sha256']==m['self_sha256'] and v['allocation_failures']==0
out=Path('release/ddpdfk_ps3_stage100_sta3_20261116');out.mkdir(exist_ok=False)
for name in ('rel.self','epic12_spu.elf','validation_manifest.json'):shutil.copy2(base/name,out/name)
(out/'RELEASE_NOTES.md').write_text('Stage100 STA3: saves persistent EPIC12 VRAM in a streamed full state. Old STA2 files lack VRAM and cannot restore complete graphics. BST1 remains supported. No audio setting changes.\n')
t.ensure_xmb_before_control_writes(ip)
receipts=[]
for title in ('SSNE10001','CAVE00001'):
 remote=f'/dev_hdd0/game/{title}/USRDIR/cores/fbneo_libretro_psl1ght.self'
 # Back up the deployed executable before replacing it.
 (out/(title+'-previous.self')).write_bytes(t.ftp_read(ip,remote))
 new=remote+'.sta3-new';t.ftp_write(ip,new,(base/'rel.self').read_bytes())
 assert t.ftp_size(ip,new)==m['self_bytes']
 f=t.ftp(ip);h=hashlib.sha256()
 try:
  f.retrbinary('RETR '+new,h.update);assert h.hexdigest()==m['self_sha256']
  backup=remote+'.before-sta3-20261116'
  try:f.size(backup)
  except Exception:pass
  else:raise RuntimeError('Remote backup already exists: '+backup)
  f.rename(remote,backup);f.rename(new,remote)
  h=hashlib.sha256();f.retrbinary('RETR '+remote,h.update)
  assert h.hexdigest()==m['self_sha256']
 finally:f.quit()
 receipts.append(dict(path=remote,sha256=h.hexdigest()))
for name in ('fbneo_benchmark.cfg','fbneo_trigger_save.txt','fbneo_trigger_load.txt','fbneo_trigger_result.txt','fbneo_launch_game.txt','fbneo_dump_frames.txt','fbneo-stage11-options.cfg'):
 t.ftp_delete(ip,t.TMP+'/'+name)
t.pin_launcher_core(ip)
t.ftp_write(ip,t.TMP+'/fbneo_launch_game.txt',b'/dev_hdd0/ROMS/ddpdfk.zip\n')
assert t.app_running(ip) is False
for attempt in range(5):
 status,_=t.http_get(ip,'/mount.ps3/dev_hdd0/game/SSNE10001/')
 print('mount',attempt+1,'HTTP',status,flush=True)
 for _ in range(10):
  time.sleep(2)
  if t.app_running(ip) is True:break
 else:continue
 break
assert t.app_running(ip) is True
(out/'deployment.json').write_text(json.dumps(dict(cores=receipts,console='game running',benchmark=False),indent=2)+'\n')
print('Stage100 STA3 deployed and running; both remote hashes verified.')
