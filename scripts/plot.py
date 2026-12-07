#Vẽ runtime và speedup từ data
import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("raw_csv", type=Path)
    parser.add_argument(
        "--output-dir", type=Path, default=Path("results/figures"))
    args = parser.parse_args()

    values = defaultdict(list)
    with args.raw_csv.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            if row["status"] == "ok" and row["total_seconds"]:
                key = (row["mode"], int(row["threads"]))
                values[key].append(float(row["total_seconds"]))

    baseline_values = values.get(("seq", 1), [])
    if not baseline_values:
        raise SystemExit("Missing successful sequential baseline")

    baseline = statistics.median(baseline_values)
    threads = sorted(t for mode, t in values if mode == "par")
    runtime = [statistics.median(values[("par", t)]) for t in threads]
    speedup = [baseline / seconds for seconds in runtime]
    args.output_dir.mkdir(parents=True, exist_ok=True)

    plt.figure()
    plt.plot(threads, runtime, marker="o")
    plt.xlabel("Threads")
    plt.ylabel("Median time (s)")
    plt.grid(True)
    plt.savefig(args.output_dir / "runtime.png", dpi=150)
    plt.close()

    plt.figure()
    plt.plot(threads, speedup, marker="o", label="Measured")
    plt.plot(threads, threads, "--", label="Ideal")
    plt.xlabel("Threads")
    plt.ylabel("Speedup")
    plt.grid(True)
    plt.legend()
    plt.savefig(args.output_dir / "speedup.png", dpi=150)
    plt.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())