#!@Python3_EXECUTABLE@
"""Replay raw IMU sessions through the host build of the firmware detector."""
import argparse
import csv
import json
import math
import statistics
import subprocess
import sys
from pathlib import Path

TOLERANCE_US = 2_000_000


def samples(folder, summary):
    metadata = json.loads((folder / "metadata.json").read_text())
    cal = metadata["imu"]["calibration"]
    if not cal or cal["applied"] or cal["axes"] != ["x", "y", "z"]:
        raise ValueError("Expected raw XYZ samples with calibration metadata")
    bias, scale = cal["bias_counts"], cal["counts_per_g"]
    if (len(bias) != 3 or len(scale) != 3 or not all(map(math.isfinite, bias + scale))
            or min(scale) <= 0):
        raise ValueError("Invalid calibration")
    last = -1
    count = 0
    with (folder / "imu.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            t = int(row["t_us"])
            if not last < t <= summary["duration_us"]:
                raise ValueError(f"Invalid IMU timestamp at row {count + 2}")
            last = t
            count += 1
            xyz = [(int(row[f"a{axis}_raw"]) - bias[i]) / scale[i]
                   for i, axis in enumerate("xyz")]
            yield f"{t} {xyz[0]} {xyz[1]} {xyz[2]}\n"
    if not count or count != summary["imu"]:
        raise ValueError(f"Found {count} samples, expected {summary['imu']}")


def match(marks, intervals):
    # Preserve the one-to-one matching order used in earlier offline experiments
    candidates = []
    first = 0
    for i, t in enumerate(marks):
        while first < len(intervals) and intervals[first][1] < t - TOLERANCE_US:
            first += 1
        for j in range(first, len(intervals)):
            start, end = intervals[j]
            if start > t + TOLERANCE_US:
                break
            candidates.append((max(start - t, t - end, 0), i, j))
    pairs, used = {}, set()
    for _, i, j in sorted(candidates):
        if i not in pairs and j not in used:
            pairs[i] = j
            used.add(j)
    return pairs


def replay(folder):
    summary = json.loads((folder / "summary.json").read_text())
    with (folder / "events.csv").open(newline="") as stream:
        events = list(csv.DictReader(stream))
    marks = sorted(int(r["t_us"]) for r in events if r["event"] == "wrist_check")
    recorded = [(int(r["t_us"]), r["value"]) for r in events if r["event"] == "state"]
    detector = Path(__file__).resolve().with_name("motion_test")
    result = subprocess.run([detector, "--replay"], input="".join(samples(folder, summary)),
                            stdout=subprocess.PIPE, text=True, check=True)
    states = [(int(t), value) for t, _, value in csv.reader(result.stdout.splitlines())]
    ends = states[1:] + [(summary["duration_us"], None)]
    intervals = [(t, end) for (t, state), (end, _) in zip(states, ends) if state == "WRIST UP"]
    pairs = match(marks, intervals)
    hits = len(pairs)
    print(f"{folder.name} | {summary['imu']} samples | {summary['duration_us']/1e6:.2f} s")
    if not summary["complete"]:
        print("  WARNING: incomplete recording, reporting available samples only")
    if recorded:
        print("  Device transitions:", "identical" if recorded == states else "different")
    print(f"  Raises {len(intervals)} | matched {hits}/{len(marks)} within 2 s | "
          f"unmarked {len(intervals)-hits}")
    if marks:
        precision = f"{hits/len(intervals):.1%}" if intervals else "n/a"
        print(f"  Recall {hits/len(marks):.1%} | precision {precision}")
        print("  Missed markers:", [i+1 for i in range(len(marks)) if i not in pairs])
    if hits:
        delta = [intervals[j][0] - marks[i] for i, j in pairs.items()]
        print(f"  Median onset minus BOOT {statistics.median(delta)/1000:+.1f} ms")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sessions", type=Path, nargs="+", help="Recording directory")
    failed = False
    for folder in parser.parse_args().sessions:
        try:
            replay(folder)
        except (OSError, ValueError, KeyError, TypeError, csv.Error, subprocess.CalledProcessError) as e:
            print(f"{folder}: {e}", file=sys.stderr)
            failed = True
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
