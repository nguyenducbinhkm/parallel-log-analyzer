"""Chay benchmark logstat; moi lan chay logstat tu ghi mot dong so do (do C++ do) vao file tho.

Cach dung (tu thu muc goc cua kho):
    python scripts/bench.py --input data/synthetic_1e6_uniform_seed42.log
    python scripts/bench.py --input data/x.log --threads 1 2 4 8 --repeats 5 --tag size=1e6

- Moi cau hinh: 1 lan khoi dong (rep 0, bi loai khi tong hop) + --repeats lan do.
- Vong ngoai la lan lap, vong trong la cau hinh -> nhieu do may xen ke giua cac cau hinh.
- Dau ra cua moi lan par duoc so voi seq bang output_hash trong file tho.
"""
import argparse
import csv
import os
import socket
import subprocess
import sys
from pathlib import Path


def git_commit():
    try:
        return subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True,
                              text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return "unknown"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, default=Path("build/logstat.exe"))
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--threads", type=int, nargs="+", default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--cache", choices=["warm", "cold", "unknown"], default="warm")
    parser.add_argument("--tag", default="")
    parser.add_argument("--machine-id", default=socket.gethostname())
    parser.add_argument("--raw-csv", type=Path, default=None)
    parser.add_argument("--runs", type=Path, default=Path("results/bench-runs"))
    args = parser.parse_args()

    if args.repeats < 1 or any(n < 1 for n in args.threads):
        parser.error("repeats va so luong phai duong")
    if not args.exe.exists():
        parser.error(f"khong thay {args.exe}")
    raw = args.raw_csv or Path(f"results/raw_{args.machine_id}.csv")
    raw.parent.mkdir(parents=True, exist_ok=True)

    env = dict(os.environ, LOGSTAT_GIT_COMMIT=git_commit(), LOGSTAT_MACHINE_ID=args.machine_id)
    configs = [("seq", None)] + [("par", n) for n in args.threads]
    failed = 0
    for rep in range(0, args.repeats + 1):
        for mode, threads in configs:
            out_dir = args.runs / f"{mode}-{threads or 1}-rep{rep}"
            cmd = [str(args.exe), "--input", str(args.input), "--mode", mode, "--format", "csv",
                   "--out-dir", str(out_dir), "--quiet", "--max-warnings", "0",
                   "--bench-append", str(raw), "--bench-rep", str(rep),
                   "--bench-cache", args.cache, "--bench-tag", args.tag]
            if threads:
                cmd += ["--threads", str(threads)]
            proc = subprocess.run(cmd, capture_output=True, text=True, env=env)
            if proc.returncode:
                failed += 1
                print(f"LOI {mode} {threads} rep {rep}: ma {proc.returncode} {proc.stderr.strip()}",
                      file=sys.stderr)

    rows = [r for r in csv.DictReader(raw.open(newline="", encoding="utf-8"))
            if r["input_file"] == str(args.input) and r["tag"] == args.tag]
    seq_hashes = {r["output_hash"] for r in rows if r["mode"] == "seq" and r["exit_code"] == "0"}
    mismatch = [r for r in rows if r["mode"] == "par" and r["output_hash"] not in seq_hashes]
    if len(seq_hashes) != 1 or mismatch:
        print(f"CANH BAO: dau ra khong dong nhat (hash seq: {sorted(seq_hashes)}, "
              f"{len(mismatch)} lan par khac)", file=sys.stderr)
        failed += 1

    print(f"Da ghi {raw} ({len(rows)} dong cho input nay)")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
