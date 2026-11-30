#!/usr/bin/env python3
"""Merge disjoint PC shards from identical snapshot replays, never timing FPS.

Global instruction counts must match across runs. Per-PC exclusive clock spans
include probe perturbation: they are useful for ranking, not release timing.
"""
import argparse
import csv
import json
import pathlib
import re
import statistics


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('prefix', type=pathlib.Path)
    ap.add_argument('profiles', nargs='+', type=pathlib.Path)
    args = ap.parse_args()
    records, headers, shards = {}, [], set()
    for path in args.profiles:
        text = path.read_text()
        h = {k: int(v) for k, v in re.findall(r'^(\w+)=(\d+)$', text, re.M)}
        if h['dropped'] or h['shard'] in shards:
            raise ValueError('dropped entries or duplicate shard: ' + str(path))
        shards.add(h['shard'])
        if headers:
            for key in ('frames', 'static_insns', 'native_insns', 'static_entries', 'shards'):
                if h[key] != headers[0][key]:
                    raise ValueError('workload mismatch: ' + key)
        headers.append(h)
        for pc, count, ticks in re.findall(r'^([0-9a-f]{8}) (\d+) (\d+)$', text, re.M):
            if pc in records:
                raise ValueError('overlapping PC: ' + pc)
            records[pc] = (int(count), int(ticks))
    h = headers[0]
    if shards != set(range(h['shards'])):
        raise ValueError('incomplete shards')
    if sum(c for c, t in records.values()) != h['native_insns']:
        raise ValueError('per-PC counts do not sum to native instructions')
    args.prefix.parent.mkdir(parents=True, exist_ok=True)
    pathlib.Path(str(args.prefix) + '_merged.txt').write_text(''.join(
        '%s %d %d\n' % (pc, c, t) for pc, (c, t) in sorted(records.items())))
    with pathlib.Path(str(args.prefix) + '_top100.csv').open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['rank', 'pc', 'executions', 'instrumented_cpu_ms',
                         'instrumented_us_per_execution'])
        for i, (pc, (c, t)) in enumerate(sorted(records.items(), key=lambda r: r[1][1], reverse=True)[:100], 1):
            writer.writerow([i, pc, c, t/79800, t/79.8/c])
    summary = {k: h[k] for k in ('frames', 'static_insns', 'native_insns', 'static_entries')}
    summary['unique_miss_pcs'] = len(records)
    summary['instruction_hit_percent'] = 100*h['static_insns']/(h['static_insns']+h['native_insns'])
    summary['inclusive_instrumented_spans_ms_per_frame'] = [
        statistics.mean(x['ticks_'+str(i)]/79800/x['frames'] for x in headers)
        for i in range(5)]
    summary['inputs'] = [str(p) for p in args.profiles]
    result = json.dumps(summary, indent=2)+'\n'
    pathlib.Path(str(args.prefix) + '_summary.json').write_text(result)
    print(result)


if __name__ == '__main__':
    main()
