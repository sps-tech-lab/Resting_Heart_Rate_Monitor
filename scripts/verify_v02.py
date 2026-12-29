"""Check mixed v0.2 logs without assuming a fixed IMU clock."""
import csv
import json
import sys
from pathlib import Path


def check(condition, message):
    if not condition:
        raise ValueError(message)


def verify(folder):
    meta = json.loads((folder / "metadata.json").read_text())
    summary = json.loads((folder / "summary.json").read_text())
    check(meta["schema"] == 2 and summary["complete"], "Incomplete or incompatible recording")
    check(meta["ppg"]["source"] == "synthetic", "Unexpected PPG source")
    check(meta["imu"]["source"] in ("fixture", "QMI8658"), "Unknown IMU source")
    fixture = meta["imu"]["source"] == "fixture"
    duration = summary.get("duration_us", meta["duration_us"])
    check(duration > 0, "Invalid duration")
    events = (folder / "events.csv").read_text().splitlines()
    timeline = events[2:-3]
    marks = []
    previous = "--"
    last = -1
    for row in timeline:
        t, event, value = row.split(",")
        check(last <= int(t) < duration and int(t) >= 0, "Invalid event timestamp")
        last = int(t)
        if event == "wrist_check":
            marks.append(row)
        else:
            check(event == "state" and value in ("ACTIVE", "REST", "WRIST UP", "--")
                  and previous != value, "Invalid state transition")
            previous = value
    for i, row in enumerate(marks, 1):
        t, _, n = row.split(",")
        check(0 <= int(t) < duration and int(n) == i, "Invalid wrist marker")
    print(f"Duration: {duration/1e6:.2f} s, wrist markers: {len(marks)}")
    check(events == ["t_us,event,value", "0,start,2", *timeline,
                     f"{duration},dropped_ppg,{summary['dropped_ppg']}",
                     f"{duration},dropped_imu,{summary['dropped_imu']}",
                     f"{duration},stop,0"], "Invalid session events")
    for name, columns in (("ppg", "red_counts,ir_counts"), ("imu", "ax_raw,ay_raw,az_raw")):
        last_seq = last_us = -1
        count = gaps = 0
        with (folder / (name + ".csv")).open() as stream:
            rows = csv.reader(stream)
            check(next(rows, []) == f"seq,t_us,{columns},flags".split(","), f"{name} header")
            for row in rows:
                seq, us, *values, flags = map(int, row)
                where = f"{name} row {count+2}"
                check(seq > last_seq and last_us < us < duration, where + " sequence/time")
                if name == "ppg":
                    check(us == seq*10000 and values == [50000+seq, 90000+seq] and flags == 0, where)
                else:
                    check(len(values) == 3 and all(-32768 <= v <= 32767 for v in values), where)
                    if fixture:
                        check(us == seq*16000 and values == [seq, -seq, 8192], where)
                    gap = last_us >= 0 and us-last_us > 24000
                    check(flags == int(gap), where + " gap flag")
                    gaps += gap
                count += 1
                last_seq, last_us = seq, us
        drops = summary["dropped_" + name]
        check(count == summary[name] and count > 0, name + " count")
        check(last_seq+1 <= count+drops, name + " unreported sequence gaps")
        if name == "ppg" or fixture:
            period = 10000 if name == "ppg" else 16000
            check(count+drops == (duration+period-1)//period, name + " missing samples")
        if name == "imu":
            check(gaps == summary["imu_gaps"], "IMU gap count")
        print(f"{name}: {count} rows, {count*1e6/duration:.2f} Hz written, {drops} dropped")
    print(f"IMU source: {meta['imu']['source']}, gaps: {gaps}, max write: {summary['max_write_us']} us")
    check(not (gaps or summary["dropped_ppg"] or summary["dropped_imu"]), "Recording has gaps or drops")


if __name__ == "__main__":
    try:
        verify(Path(sys.argv[1]))
    except (ValueError, OSError, KeyError, IndexError) as exc:
        sys.exit(f"Verification failed: {exc}")
