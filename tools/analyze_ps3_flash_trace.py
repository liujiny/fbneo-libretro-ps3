#!/usr/bin/env python3
"""Count observed flash misses and simulate a separate bounded read-ahead window.

Does not infer hardware timing from the simulation. Existing two-way cache/LRU
decisions are taken from the trace; the window only serves backing-file misses.
"""
import argparse
import collections
import csv
import json
from pathlib import Path

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('trace', type=Path)
ap.add_argument('--first-frame', type=int, default=31)
ap.add_argument('--last-frame', type=int, default=90)
ap.add_argument('--out', type=Path, required=True)
args = ap.parse_args()
rows = list(csv.DictReader(args.trace.open()))
assert rows[-1]['frame'] == 'dropped'
assert int(rows.pop()['row']) == 0, 'trace overflow: cannot use incomplete access stream'
rows = [{k: int(v) for k, v in r.items()} for r in rows]
assert all(r['event'] in (0, 1, 2) for r in rows)
def measured(r):
    return args.first_frame <= r['frame'] <= args.last_frame
formal = [r for r in rows if measured(r)]
misses = [r for r in formal if r['event'] == 0]
reads = [r for r in formal if r['event'] != 2]
unique = len({r['row'] for r in misses})
result = dict(trace=str(args.trace), records=len(rows), dropped=0,
    formal_frames=[args.first_frame,args.last_frame], reads=len(reads),
    hits=len(reads)-len(misses), misses=len(misses), unique_missed_pages=unique,
    repeat_misses=len(misses)-unique,
    writes=sum(r['event']==2 for r in formal),
    misses_by_frame=dict(sorted(collections.Counter(r['frame'] for r in misses).items())),
    consecutive_miss_pairs=sum(b['row']==a['row']+1 for a,b in zip(misses,misses[1:])),
    read_ahead={})
for pages in (2,4,8,16,32,64):
    start = -pages
    io = served = 0
    loaded = used = 0
    window_used = set()
    window_measured = False
    for r in rows:
        if r['event'] == 2:
            if window_measured: used += len(window_used)
            start=-pages; window_used=set(); window_measured=False
        elif r['event'] == 0:
            if not start <= r['row'] < start+pages:
                if window_measured: used += len(window_used)
                start=r['row']; window_used=set(); window_measured=measured(r)
                if measured(r): io+=1; loaded+=pages
            elif measured(r): served+=1
            window_used.add(r['row'])
    if window_measured: used+=len(window_used)
    result['read_ahead'][str(pages)]=dict(backing_reads=io,served_misses=served,
        estimated_bytes_read=loaded*2112,unique_pages_used=used,
        loaded_pages=loaded,request_reduction_percent=100*served/max(1,len(misses)))
result['limitations']='Request counts only; bytes assume windows do not cross EOF. No prediction of PS3 latency or FPS.'
args.out.write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
