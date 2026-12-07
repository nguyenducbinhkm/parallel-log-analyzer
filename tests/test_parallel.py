import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    if len(sys.argv) != 4:
        print("usage: test_parallel.py LOGSTAT INPUT COMPARE_SCRIPT")
        return 2

    exe, input_file, compare = [
        Path(value).resolve() for value in sys.argv[1:]
    ]

    with tempfile.TemporaryDirectory(prefix="logstat-test-") as temp:
        root = Path(temp)
        seq_dir = root / "seq"
        seq_dir.mkdir()

        result = subprocess.run([
            str(exe), "--input", str(input_file),
            "--mode", "seq", "--output-dir", str(seq_dir), "--quiet",
        ])
        if result.returncode:
            return result.returncode

        for threads in (1, 2, 4, 8):
            par_dir = root / f"par-{threads}"
            par_dir.mkdir()

            result = subprocess.run([
                str(exe), "--input", str(input_file),
                "--mode", "par", "--threads", str(threads),
                "--output-dir", str(par_dir), "--quiet",
            ])
            if result.returncode:
                return result.returncode

            result = subprocess.run([
                sys.executable, str(compare),
                str(seq_dir), str(par_dir),
            ])
            if result.returncode:
                return result.returncode

    print("Parallel integration test passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
"""Kiểm tra output song song khớp baseline tuần tự."""
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    if len(sys.argv) != 4:
        print("usage: test_parallel.py LOGSTAT INPUT COMPARE_SCRIPT")
        return 2

    exe, input_file, compare = [
        Path(value).resolve() for value in sys.argv[1:]
    ]

    with tempfile.TemporaryDirectory(prefix="logstat-test-") as temp:
        root = Path(temp)
        seq_dir = root / "seq"
        seq_dir.mkdir()

        result = subprocess.run([
            str(exe), "--input", str(input_file),
            "--mode", "seq", "--output-dir", str(seq_dir), "--quiet",
        ])
        if result.returncode:
            return result.returncode

        for threads in (1, 2, 4, 8):
            par_dir = root / f"par-{threads}"
            par_dir.mkdir()

            result = subprocess.run([
                str(exe), "--input", str(input_file),
                "--mode", "par", "--threads", str(threads),
                "--output-dir", str(par_dir), "--quiet",
            ])
            if result.returncode:
                return result.returncode

            result = subprocess.run([
                sys.executable, str(compare),
                str(seq_dir), str(par_dir),
            ])
            if result.returncode:
                return result.returncode

    print("Parallel integration test passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())