import argparse
import csv
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--threads", type=int, nargs="+", default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--raw-csv", type=Path, default=Path("results/raw.csv"))
    parser.add_argument("--runs", type=Path, default=Path("results/bench-runs"))
    args = parser.parse_args()

    if args.repeats < 1 or any(n < 1 for n in args.threads):
        parser.error("repeats and thread counts must be positive")

    rows = []
    baseline = None
    configs = [("seq", 1)] + [("par", n) for n in args.threads]

    for repeat in range(1, args.repeats + 1):
        for mode, threads in configs:
            out_dir = args.runs / f"{mode}-{threads}-repeat-{repeat}"
            out_dir.mkdir(parents=True, exist_ok=True)

            command = [
                str(args.exe), "--input", str(args.input),
                "--mode", mode, "--threads", str(threads),
                "--output-dir", str(out_dir), "--quiet",
            ]
            result = subprocess.run(command, capture_output=True, text=True)
            status, summary = "ok", {}
            summary_file = out_dir / "summary.json"

            if result.returncode or not summary_file.exists():
                status = f"failed:{result.returncode}"
            else:
                try:
                    summary = json.loads(
                        summary_file.read_text(encoding="utf-8"))
                except (OSError, json.JSONDecodeError):
                    status = "invalid_summary"

            if mode == "seq" and status == "ok" and baseline is None:
                baseline = out_dir
            elif mode == "par" and status == "ok" and baseline is not None:
                check = subprocess.run(
                    ["python", "scripts/compare.py",
                     str(baseline), str(out_dir)],
                    capture_output=True,
                )
                if check.returncode:
                    status = "output_mismatch"

            phases = summary.get("phase_times", {})
            rows.append({
                "time_utc": datetime.now(timezone.utc).isoformat(),
                "input": str(args.input),
                "mode": mode,
                "threads": threads,
                "repeat": repeat,
                "status": status,
                "total_seconds": phases.get("total_seconds", ""),
                "parse_count_seconds": phases.get("parse_count_seconds", ""),
                "merge_seconds": phases.get("merge_seconds", ""),
            })

    args.raw_csv.parent.mkdir(parents=True, exist_ok=True)
    fields = list(rows[0]) if rows else []
    with args.raw_csv.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    print(f"Wrote {args.raw_csv}")
    return 0 if all(row["status"] == "ok" for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
"""Chạy benchmark; thời gian lấy từ summary.json do C++ ghi."""
import argparse
import csv
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--threads", type=int, nargs="+", default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--raw-csv", type=Path, default=Path("results/raw.csv"))
    parser.add_argument("--runs", type=Path, default=Path("results/bench-runs"))
    args = parser.parse_args()

    if args.repeats < 1 or any(n < 1 for n in args.threads):
        parser.error("repeats and thread counts must be positive")

    rows = []
    baseline = None
    configs = [("seq", 1)] + [("par", n) for n in args.threads]

    for repeat in range(1, args.repeats + 1):
        for mode, threads in configs:
            out_dir = args.runs / f"{mode}-{threads}-repeat-{repeat}"
            out_dir.mkdir(parents=True, exist_ok=True)

            command = [
                str(args.exe), "--input", str(args.input),
                "--mode", mode, "--threads", str(threads),
                "--output-dir", str(out_dir), "--quiet",
            ]
            result = subprocess.run(command, capture_output=True, text=True)
            status, summary = "ok", {}
            summary_file = out_dir / "summary.json"

            if result.returncode or not summary_file.exists():
                status = f"failed:{result.returncode}"
            else:
                try:
                    summary = json.loads(
                        summary_file.read_text(encoding="utf-8"))
                except (OSError, json.JSONDecodeError):
                    status = "invalid_summary"

            if mode == "seq" and status == "ok" and baseline is None:
                baseline = out_dir
            elif mode == "par" and status == "ok" and baseline is not None:
                check = subprocess.run(
                    ["python", "scripts/compare.py",
                     str(baseline), str(out_dir)],
                    capture_output=True,
                )
                if check.returncode:
                    status = "output_mismatch"

            phases = summary.get("phase_times", {})
            rows.append({
                "time_utc": datetime.now(timezone.utc).isoformat(),
                "input": str(args.input),
                "mode": mode,
                "threads": threads,
                "repeat": repeat,
                "status": status,
                "total_seconds": phases.get("total_seconds", ""),
                "parse_count_seconds": phases.get("parse_count_seconds", ""),
                "merge_seconds": phases.get("merge_seconds", ""),
            })

    args.raw_csv.parent.mkdir(parents=True, exist_ok=True)
    fields = list(rows[0]) if rows else []
    with args.raw_csv.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    print(f"Wrote {args.raw_csv}")
    return 0 if all(row["status"] == "ok" for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())