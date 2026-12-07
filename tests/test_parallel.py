"""Kiem thu tich hop: dau ra song song phai giong het ban tuan tu tren mot file bat ky.

Cach dung: python tests/test_parallel.py <logstat.exe> <file log> scripts/compare.py
"""
import subprocess
import sys
import tempfile
from pathlib import Path


def run(exe, input_file, out_dir, extra):
    return subprocess.run([str(exe), "--input", str(input_file), "--out-dir", str(out_dir),
                           "--format", "csv", "--quiet", "--max-warnings", "0"] + extra).returncode


def main():
    if len(sys.argv) != 4:
        print("cach dung: test_parallel.py LOGSTAT INPUT COMPARE_SCRIPT")
        return 2
    exe, input_file, compare = [Path(v).resolve() for v in sys.argv[1:]]

    with tempfile.TemporaryDirectory(prefix="logstat-test-") as temp:
        root = Path(temp)
        seq_dir = root / "seq"
        code = run(exe, input_file, seq_dir, ["--mode", "seq"])
        if code:
            return code
        for threads in (1, 2, 4, 8):
            for cpt in (1, 4):
                par_dir = root / f"par-{threads}-{cpt}"
                code = run(exe, input_file, par_dir,
                           ["--mode", "par", "--threads", str(threads), "--chunks-per-thread", str(cpt)])
                if code:
                    return code
                code = subprocess.run([sys.executable, str(compare), str(seq_dir), str(par_dir)]).returncode
                if code:
                    return code

    print("Kiem thu song song dat")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
