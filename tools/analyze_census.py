import csv
import sys

path = sys.argv[1]
with open(path, "r") as f:
    headers = f.readline().strip().split(",")
print("Headers:", headers)

frames = []
with open(path, "r") as f:
    reader = csv.DictReader(f)
    for r in reader:
        wall = float(r.get("total_us", r.get("wall_us", 0)))
        frames.append({
            "frame": int(r["frame"]),
            "wall_us": wall,
            "cpu_us": float(r["phase0_us"]) if "phase0_us" in r else 0,
            "flash_us": float(r["phase5_us"]) if "phase5_us" in r else 0,
            "draws": int(r["draws"]) if "draws" in r else 0
        })

print("Total frames recorded:", len(frames))
min_fps = 999.0
min_win = None
for i in range(len(frames) - 120 + 1):
    win = frames[i:i+120]
    total_us = sum(f["wall_us"] for f in win)
    fps = 120.0 * 1000000.0 / total_us
    if fps < min_fps:
        min_fps = fps
        min_win = (win[0]["frame"], win[-1]["frame"])

avg_fps = len(frames) * 1000000.0 / sum(f["wall_us"] for f in frames)
print("Overall average FPS: %.3f" % avg_fps)
if min_win:
    print("Lowest 120-frame window: frames %d..%d with %.3f FPS" % (min_win[0], min_win[1], min_fps))

slow_frames = [f for f in frames if f["wall_us"] > 16949]
print("Number of frames slower than 16.95ms (59 FPS): %d / %d" % (len(slow_frames), len(frames)))
slow_frames.sort(key=lambda x: x["wall_us"], reverse=True)
print("Top 10 slowest frames:")
for sf in slow_frames[:10]:
    w = sf["wall_us"] / 1000.0
    c = sf["cpu_us"] / 1000.0
    fl = sf["flash_us"] / 1000.0
    d = sf["draws"]
    fn = sf["frame"]
    print("  Frame %d: wall=%.2fms cpu=%.2fms flash=%.2fms draws=%d" % (fn, w, c, fl, d))
