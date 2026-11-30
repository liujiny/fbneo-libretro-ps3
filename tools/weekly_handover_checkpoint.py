#!/usr/bin/env python3
"""Freeze an existing handover from local weekly quota events; no model/API calls."""
import argparse
import datetime as dt
import fcntl
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time


def atomic_write(path, content):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, temporary = tempfile.mkstemp(prefix=path.name + '.', dir=path.parent)
    try:
        with os.fdopen(fd, 'w', encoding='utf-8') as f:
            f.write(content)
            f.flush()
            os.fsync(f.fileno())
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def latest_weekly(session):
    """Identify the weekly window by duration, never by primary/secondary slot."""
    with Path(session).open('rb') as f:
        size = f.seek(0, 2)
        for limit in [2_000_000, 8_000_000, 32_000_000]:
            f.seek(max(0, size - limit))
            lines = f.read().splitlines()
            for line in reversed(lines):
                try:
                    event = json.loads(line)
                except (ValueError, UnicodeDecodeError):
                    continue
                payload = event.get('payload', {})
                if not isinstance(payload, dict):
                    continue
                limits = payload.get('rate_limits')
                if not limits:
                    continue
                for quota in limits if isinstance(limits, list) else [limits]:
                    if not isinstance(quota, dict):
                        continue
                    for slot in ['primary', 'secondary']:
                        window = quota.get(slot)
                        if not isinstance(window, dict) or window.get('window_minutes') != 10080:
                            continue
                        used = float(window['used_percent'])
                        if not 0 <= used <= 100:
                            continue
                        return dict(used_percent=used, remaining_percent=100-used,
                                    window_minutes=10080, resets_at=window.get('resets_at'),
                                    event_timestamp=event.get('timestamp'), slot=slot,
                                    limit_id=quota.get('limit_id'))
            if limit >= size:
                break
    return None


def git_read(repo, *args):
    result = subprocess.run(['git', '-C', str(repo), *args], text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=20)
    return result.stdout[:24000] if result.returncode == 0 else 'unavailable'


def checkpoint(config, now=None):
    now = time.time() if now is None else now
    root = Path(config['output_dir'])
    root.mkdir(parents=True, exist_ok=True)
    status_path, state_path = root/'weekly_limit_status.json', root/'.weekly_limit_state.json'
    status = dict(checked_at=dt.datetime.fromtimestamp(now, dt.timezone.utc).isoformat(),
                  session_file=config['session_file'], handover_file=config['handover_file'],
                  thresholds=config.get('thresholds', [85, 90, 95]), snapshots_created=[],
                  model_calls=0, network_requests=0)
    with (root/'.weekly_limit.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            quota = latest_weekly(config['session_file'])
            status['weekly_quota'] = quota
            source = Path(config['handover_file'])
            status['handover_exists'] = source.is_file()
            if quota is None:
                status['state'] = 'no_weekly_quota_event'
            elif not quota.get('resets_at') or quota['resets_at'] <= now:
                status['state'] = 'quota_window_expired'
            elif not source.is_file():
                status['state'] = 'handover_missing'
            else:
                body = source.read_text()
                status['handover_sha256'] = hashlib.sha256(body.encode()).hexdigest()
                status['handover_mtime'] = dt.datetime.fromtimestamp(source.stat().st_mtime, dt.timezone.utc).isoformat()
                if quota.get('event_timestamp'):
                    event_time = dt.datetime.fromisoformat(quota['event_timestamp'].replace('Z', '+00:00')).timestamp()
                    status['quota_event_age_seconds'] = max(0, round(now-event_time))
                state = json.loads(state_path.read_text()) if state_path.exists() else {}
                window_key = str(quota['resets_at'])
                fired = state.setdefault(window_key, {})
                for threshold in sorted(set(status['thresholds'])):
                    if quota['used_percent'] < threshold or str(threshold) in fired:
                        continue
                    stamp = dt.datetime.fromtimestamp(now, dt.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
                    name = f'weekly_{threshold}pct_{stamp}.md'
                    path = root/name
                    envelope = ('# Weekly limit 交接快照\n\n'
                        f'冻结时间（UTC）：{status["checked_at"]}\n\n'
                        f'触发档位：已用 {threshold}%；本地最新事件已用 {quota["used_percent"]:g}%，'
                        f'剩余 {quota["remaining_percent"]:g}%。额度事件时间：{quota["event_timestamp"]}。\n\n'
                        '以下是最近维护的交接正文；实机、进程和构建状态必须按正文要求重新核实。'
                        '监控不调用模型，不访问网络，不操作主机。\n\n---\n\n').replace('\\n', '\n')
                    workspace = ('\n\n---\n\n## 自动补充的本地工作区状态\n\n'
                        '```text\n'+git_read(config['repo'], 'status', '--short')+'```\n\n'
                        '```text\n'+git_read(config['repo'], 'diff', '--stat')+'```\n').replace('\\n', '\n')
                    text = envelope+body+workspace
                    atomic_write(path, text)
                    atomic_write(root/'LATEST_WEEKLY_LIMIT_HANDOVER.md', text)
                    manifest = dict(threshold=threshold, quota=quota, saved_at=status['checked_at'],
                                    source_sha256=status['handover_sha256'], snapshot_sha256=hashlib.sha256(text.encode()).hexdigest(),
                                    snapshot=str(path), source_mtime=status['handover_mtime'])
                    atomic_write(path.with_suffix('.json'), json.dumps(manifest, ensure_ascii=False, indent=2)+'\n')
                    fired[str(threshold)] = str(path)
                    status['snapshots_created'].append(str(path))
                    atomic_write(state_path, json.dumps(state, indent=2)+'\n')
                status['window_snapshots'] = fired
                status['state'] = 'watching'
        except Exception as e:
            status['state'] = 'error'
            status['error'] = str(e)
        atomic_write(status_path, json.dumps(status, ensure_ascii=False, indent=2)+'\n')
    return status


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--config', required=True, type=Path)
    args = ap.parse_args()
    status = checkpoint(json.loads(args.config.read_text()))
    print(json.dumps({k:status.get(k) for k in ['state', 'weekly_quota', 'snapshots_created', 'error']}, ensure_ascii=False))
    if status['state'] in ['error', 'handover_missing']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
