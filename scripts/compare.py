# đối chiếu giữa 2 chương trình song song và tuần tư 
import argparse
import csv
import sys
from pathlib import Path


def read_csv(path: Path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.reader(stream))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("sequential", type=Path)
    parser.add_argument("parallel", type=Path)
    args = parser.parse_args()

    seq = {path.name: path for path in args.sequential.glob("*.csv")}
    par = {path.name: path for path in args.parallel.glob("*.csv")}

    if seq.keys() != par.keys():
        print("CSV output sets differ", file=sys.stderr)
        return 1

    for name in sorted(seq):
        if read_csv(seq[name]) != read_csv(par[name]):
            print(f"Mismatch: {name}", file=sys.stderr)
            return 1

    print("Sequential and parallel CSV outputs match")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())