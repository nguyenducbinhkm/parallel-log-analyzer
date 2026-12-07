"""So sanh dau ra CSV cua hai lan chay (thuong la seq va par): phai giong het tung byte.

Cach dung: python scripts/compare.py <thu muc seq> <thu muc par>
Ma thoat: 0 giong het, 1 khac hoac khong co file CSV nao.
"""
import argparse
import sys
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("sequential", type=Path)
    parser.add_argument("parallel", type=Path)
    args = parser.parse_args()

    seq = {p.name: p for p in args.sequential.glob("*.csv")}
    par = {p.name: p for p in args.parallel.glob("*.csv")}

    if not seq:
        print(f"Khong co file CSV trong {args.sequential}", file=sys.stderr)
        return 1
    if seq.keys() != par.keys():
        print(f"Tap file khac nhau: {sorted(seq.keys() ^ par.keys())}", file=sys.stderr)
        return 1
    for name in sorted(seq):
        if seq[name].read_bytes() != par[name].read_bytes():
            print(f"Khac: {name}", file=sys.stderr)
            return 1

    print(f"Giong het {len(seq)} file CSV")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
