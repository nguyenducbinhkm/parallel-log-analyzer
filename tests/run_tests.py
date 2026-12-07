"""Kiem thu dau-cuoi chuong trinh logstat that voi dap an trong tests/expected.

Cach dung (tu thu muc goc cua kho):
    python tests/run_tests.py [--exe build/logstat.exe]

Voi moi thu muc tests/expected/<ca>/ (co params.txt):
  - chay --mode seq va --mode par voi nhieu --threads, --chunks-per-thread, --chunk-bytes
  - so TUNG BYTE moi file dap an (CSV, stderr.txt) va ma thoat.
Them cac ca loi tham so / file (ma thoat 2, 3, 4).
"""
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "tests" / "data"
EXPECTED = ROOT / "tests" / "expected"


def read_params(path):
    params = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#") and "=" in line:
            key, value = line.split("=", 1)
            params[key] = value
    return params


def variants(input_file):
    yield "seq", ["--mode", "seq"]
    small = input_file.stat().st_size <= 4096
    for threads in (1, 2, 3, 4, 8):
        yield f"par-t{threads}", ["--mode", "par", "--threads", str(threads)]
        yield f"par-t{threads}-c4", ["--mode", "par", "--threads", str(threads), "--chunks-per-thread", "4"]
        if small:
            for size in (1, 7, 64):
                yield f"par-t{threads}-b{size}", ["--mode", "par", "--threads", str(threads),
                                                  "--chunk-bytes", str(size)]


def run_case(exe, case_dir, tmp):
    params = read_params(case_dir / "params.txt")
    input_file = DATA / Path(params["input"]).name
    base = [str(exe), "--input", str(input_file), "--k", params["k"], "--window", params["window"],
            "--window-by", params["window-by"], "--max-warnings", params["max-warnings"],
            "--format", "csv", "--quiet"]
    expected = {p.name: p.read_bytes() for p in case_dir.iterdir()
                if p.is_file() and p.name not in ("params.txt", "exit_code.txt")}
    want_exit = int((case_dir / "exit_code.txt").read_text().strip()) if (case_dir / "exit_code.txt").exists() else 0
    failures = []
    for name, extra in variants(input_file):
        out = tmp / f"{case_dir.name}-{name}"
        proc = subprocess.run(base + extra + ["--out-dir", str(out)], capture_output=True)
        if proc.returncode != want_exit:
            failures.append(f"{name}: ma thoat {proc.returncode}, mong doi {want_exit}")
            continue
        for fname, data in expected.items():
            got = proc.stderr if fname == "stderr.txt" else (out / fname).read_bytes() if (out / fname).exists() else None
            if got != data:
                failures.append(f"{name}: khac dap an {fname}")
    return failures


def error_cases(exe, tmp):
    blocker = tmp / "la_file"
    blocker.write_text("x")
    cases = [
        ("thieu --input", [], 2),
        ("tuy chon khong ro", ["--input", "a", "--thread", "2"], 2),
        ("--k 0", ["--input", "a", "--k", "0"], 2),
        ("file khong ton tai", ["--input", str(tmp / "khong_co.log")], 3),
        ("out-dir la file", ["--input", str(DATA / "sample.log"), "--out-dir", str(blocker / "x"), "--quiet"], 4),
        ("--help", ["--help"], 0),
        ("--version", ["--version"], 0),
    ]
    failures = []
    for name, args, want in cases:
        code = subprocess.run([str(exe)] + args, capture_output=True).returncode
        if code != want:
            failures.append(f"{name}: ma thoat {code}, mong doi {want}")
    return failures


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, default=ROOT / "build" / "logstat.exe")
    args = parser.parse_args()
    if not args.exe.exists():
        print(f"Khong thay {args.exe}", file=sys.stderr)
        return 2

    total_fail = 0
    with tempfile.TemporaryDirectory(prefix="logstat-e2e-") as t:
        tmp = Path(t)
        cases = sorted(p for p in EXPECTED.iterdir() if (p / "params.txt").exists())
        for case_dir in cases:
            fails = run_case(args.exe, case_dir, tmp)
            total_fail += len(fails)
            print(f"[{'DAT     ' if not fails else 'KHONG DAT'}] {case_dir.name}")
            for f in fails[:5]:
                print(f"    {f}")
        fails = error_cases(args.exe, tmp)
        total_fail += len(fails)
        print(f"[{'DAT     ' if not fails else 'KHONG DAT'}] ma thoat khi loi")
        for f in fails:
            print(f"    {f}")
    print(f"\nTong: {len(cases) + 1} nhom, {total_fail} loi")
    return 0 if total_fail == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
