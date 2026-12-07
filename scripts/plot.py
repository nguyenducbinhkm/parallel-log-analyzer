"""Tong hop file benchmark tho va ve bieu do thoi gian, speedup, efficiency tu so do that.

Cach dung: python scripts/plot.py results/raw_<may>.csv [--output-dir results/figures]

- Chi dung cac dong rep >= 1, exit_code = 0 (rep 0 la lan khoi dong).
- Bo cau hinh co output_hash khac ban seq cung input (dau ra sai thi khong dung so do).
- S(p) = trung vi T_seq / trung vi T_p ; E(p) = S(p) / p. Thanh sai so = do lech chuan.
- Ghi them bang tong hop agg_<may>.csv canh file tho.
"""
import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("raw_csv", type=Path)
    parser.add_argument("--output-dir", type=Path, default=Path("results/figures"))
    parser.add_argument("--metric", choices=["t_total_ms", "t_compute_ms"], default="t_total_ms")
    args = parser.parse_args()

    rows = [r for r in csv.DictReader(args.raw_csv.open(newline="", encoding="utf-8"))
            if r["exit_code"] == "0" and int(r["rep"]) >= 1]
    groups = defaultdict(list)
    for r in rows:
        groups[(r["input_file"], r["tag"], r["mode"], int(r["threads"]))].append(r)

    args.output_dir.mkdir(parents=True, exist_ok=True)
    agg_path = args.raw_csv.with_name(args.raw_csv.name.replace("raw_", "agg_", 1))
    agg_rows = []
    inputs = sorted({(k[0], k[1]) for k in groups})
    for input_file, tag in inputs:
        seq = groups.get((input_file, tag, "seq", 1), [])
        if not seq:
            print(f"Bo qua {input_file} {tag}: khong co lan seq hop le")
            continue
        seq_hash = {r["output_hash"] for r in seq}
        t_seq = statistics.median(float(r[args.metric]) for r in seq)
        threads, med, err, speedup, eff = [], [], [], [], []
        for (inp, tg, mode, p), rs in sorted(groups.items()):
            if inp != input_file or tg != tag:
                continue
            values = [float(r[args.metric]) for r in rs]
            ok = {r["output_hash"] for r in rs} <= seq_hash
            m = statistics.median(values)
            sd = statistics.stdev(values) if len(values) > 1 else 0.0
            s = t_seq / m if m > 0 else 0.0
            agg_rows.append({"input_file": inp, "tag": tg, "mode": mode, "threads": p, "n": len(values),
                             "median_ms": f"{m:.3f}", "mean_ms": f"{statistics.mean(values):.3f}",
                             "std_ms": f"{sd:.3f}", "min_ms": f"{min(values):.3f}", "max_ms": f"{max(values):.3f}",
                             "speedup": f"{s:.4f}", "efficiency": f"{s / p:.4f}", "hash_match_seq": int(ok)})
            if mode == "par" and ok:
                threads.append(p)
                med.append(m)
                err.append(sd)
                speedup.append(s)
                eff.append(s / p)
        if not threads:
            continue
        name = Path(input_file).stem + (f"_{tag}" if tag else "")
        for ylabel, ys, fname, ideal in (("Thoi gian trung vi (ms)", med, "time", None),
                                         ("Speedup", speedup, "speedup", threads),
                                         ("Efficiency", eff, "efficiency", [1.0] * len(threads))):
            plt.figure()
            if fname == "time":
                plt.errorbar(threads, ys, yerr=err, marker="o", capsize=3, label="par")
                plt.axhline(t_seq, linestyle=":", label="seq")
            else:
                plt.plot(threads, ys, marker="o", label="Do duoc")
                plt.plot(threads, ideal, "--", label="Ly tuong")
            plt.xlabel("So luong")
            plt.ylabel(ylabel)
            plt.title(name)
            plt.grid(True)
            plt.legend()
            plt.savefig(args.output_dir / f"{name}_{fname}.png", dpi=150)
            plt.close()

    if agg_rows:
        with agg_path.open("w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldnames=list(agg_rows[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(agg_rows)
        print(f"Da ghi {agg_path} va bieu do trong {args.output_dir}")
    else:
        raise SystemExit("Khong co so do hop le de tong hop")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
