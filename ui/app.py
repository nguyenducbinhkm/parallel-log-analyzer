"""Giao diện cho loggen và logstat.

Giao diện không tự phân tích log: nó gọi loggen.exe / logstat.exe rồi đọc
summary.json để hiển thị. Chạy: python ui/app.py
"""

from __future__ import annotations

import json
import os
import queue
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

ROOT = Path(__file__).resolve().parents[1]
EXE_SUFFIX = ".exe" if os.name == "nt" else ""
MAX_WINDOW_ROWS = 5000
HINT_COLOR = "#555555"

# Nhãn hiển thị -> giá trị truyền cho chương trình.
DIST_CHOICES = {"Đều (uniform)": "uniform", "Lệch (zipf)": "zipf"}
ORDER_CHOICES = {"Tăng dần (sorted)": "sorted", "Gần tăng dần (jitter)": "jitter",
                 "Xáo trộn (shuffled)": "shuffled"}
EOL_CHOICES = {"LF (Linux)": "lf", "CRLF (Windows)": "crlf"}
MODE_CHOICES = {"Song song (par)": "par", "Tuần tự (seq)": "seq"}
BY_CHOICES = {"Theo code": "code", "Theo level": "level"}

PHASE_NAMES = {
    "read": "Đọc file", "parse_count": "Phân tích + đếm", "merge": "Gộp kết quả các luồng",
    "topk": "Tính top-k", "window": "Tính cửa sổ", "output": "Ghi file kết quả",
    "total": "Tổng", "compute": "Phần tính toán (phân tích + gộp)",
}

ERROR_NAMES = {
    "E01": "timestamp sai mẫu", "E02": "giá trị thời gian không hợp lệ", "E03": "thiếu level",
    "E04": "level không hợp lệ", "E05": "thiếu code", "E06": "code không hợp lệ",
    "E07": "user không hợp lệ", "E08": "session không hợp lệ", "E09": "trường lạ hoặc sai thứ tự",
    "E10": "dòng quá dài", "E11": "dòng bắt đầu bằng khoảng trắng",
}


def find_exe(name: str) -> Path:
    for folder in ("build", "build-release", "build-debug"):
        p = ROOT / folder / (name + EXE_SUFFIX)
        if p.exists():
            return p
    return ROOT / "build" / (name + EXE_SUFFIX)


def loggen_args(exe: Path, out: str, lines: int, seed: int, dist: str, order: str,
                eol: str, malformed: float, blank: float) -> list[str]:
    return [str(exe), "--out", out, "--lines", str(lines), "--seed", str(seed),
            "--dist", dist, "--order", order, "--eol", eol,
            "--malformed-rate", str(malformed), "--blank-rate", str(blank)]


def logstat_args(exe: Path, log_file: str, out_dir: str, mode: str, threads: int,
                 k: int, window: str, window_by: str) -> list[str]:
    args = [str(exe), "--input", log_file, "--out-dir", out_dir, "--mode", mode,
            "--k", str(k), "--window", window, "--window-by", window_by, "--format", "all"]
    if mode == "par" and threads > 0:
        args += ["--threads", str(threads)]
    return args


def explain_exit(code: int) -> str:
    # Mã NTSTATUS khi Windows không nạp được .exe, thường do DLL sai phiên bản.
    if code in (0xC0000135, 0xC0000139, 0xC000007B):
        return (f"chương trình không khởi động được (0x{code:08X}: thiếu hoặc nạp nhầm DLL). "
                "Hãy build lại: cmake -S . -B build rồi cmake --build build")
    return ""


def run_process(args: list[str]) -> tuple[int, str, str]:
    flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
    proc = subprocess.run(args, capture_output=True, cwd=ROOT, creationflags=flags)
    return (proc.returncode,
            proc.stdout.decode("utf-8", errors="replace"),
            proc.stderr.decode("utf-8", errors="replace"))


def load_summary(out_dir: str) -> dict:
    with open(Path(out_dir) / "summary.json", encoding="utf-8") as f:
        return json.load(f)


def human_size(n: float) -> str:
    for unit in ("B", "KB", "MB", "GB"):
        if n < 1024 or unit == "GB":
            return f"{n:.0f} {unit}" if unit == "B" else f"{n:.1f} {unit}"
        n /= 1024
    return str(n)


class App(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("Xử lý và thống kê log hệ thống")
        self.geometry("1150x760")
        self.minsize(950, 650)
        self.jobs: queue.Queue = queue.Queue()
        self.busy = False

        nb = ttk.Notebook(self)
        nb.pack(fill="both", expand=True, padx=6, pady=6)
        self.nb = nb
        self.gen_tab = ttk.Frame(nb)
        self.read_tab = ttk.Frame(nb)
        nb.add(self.gen_tab, text="  Sinh log  ")
        nb.add(self.read_tab, text="  Đọc log  ")
        self._build_gen_tab()
        self._build_read_tab()

        self.status = tk.StringVar(value=f"Chương trình thống kê: {find_exe('logstat')}")
        ttk.Label(self, textvariable=self.status, anchor="w", relief="sunken").pack(fill="x", side="bottom")
        self.after(100, self._poll)

    def _start(self, label: str, work, done) -> None:
        if self.busy:
            messagebox.showinfo("Đang chạy", "Vui lòng đợi lần chạy trước kết thúc.")
            return
        self.busy = True
        self.status.set(label)
        self.config(cursor="watch")

        def target():
            try:
                self.jobs.put((done, work(), None))
            except Exception as e:  # lỗi hệ thống: không tìm thấy exe, không đủ quyền...
                self.jobs.put((done, None, e))

        threading.Thread(target=target, daemon=True).start()

    def _poll(self) -> None:
        try:
            while True:
                done, result, err = self.jobs.get_nowait()
                self.busy = False
                self.config(cursor="")
                done(result, err)
        except queue.Empty:
            pass
        self.after(100, self._poll)

    def _row(self, parent, row: int, label: str, var: tk.StringVar, hint: str,
             choices: dict | None = None, width: int = 22) -> None:
        ttk.Label(parent, text=label + ":").grid(row=row, column=0, sticky="w", padx=6, pady=3)
        if choices:
            w = ttk.Combobox(parent, textvariable=var, values=list(choices), state="readonly", width=width)
        else:
            w = ttk.Entry(parent, textvariable=var, width=width + 2)
        w.grid(row=row, column=1, sticky="w", padx=6)
        ttk.Label(parent, text=hint, foreground=HINT_COLOR).grid(row=row, column=2, columnspan=2, sticky="w", padx=6)

    def _path_row(self, parent, row: int, label: str, var: tk.StringVar, button: str, command) -> None:
        ttk.Label(parent, text=label + ":").grid(row=row, column=0, sticky="w", padx=6, pady=4)
        ttk.Entry(parent, textvariable=var).grid(row=row, column=1, columnspan=2, sticky="we", padx=6)
        ttk.Button(parent, text=button, command=command).grid(row=row, column=3, padx=6)

    def _build_gen_tab(self) -> None:
        f = ttk.LabelFrame(self.gen_tab, text="Tham số sinh log (dữ liệu tổng hợp, không phải log thật)")
        f.pack(fill="x", padx=8, pady=8)
        self.g_out = tk.StringVar(value=str(ROOT / "data" / "log_tu_giao_dien.log"))
        self.g_lines = tk.StringVar(value="100000")
        self.g_seed = tk.StringVar(value="42")
        self.g_dist = tk.StringVar(value="Đều (uniform)")
        self.g_order = tk.StringVar(value="Gần tăng dần (jitter)")
        self.g_eol = tk.StringVar(value="LF (Linux)")
        self.g_malformed = tk.StringVar(value="0.01")
        self.g_blank = tk.StringVar(value="0.0")

        self._path_row(f, 0, "Lưu vào file", self.g_out, "Chọn...", self._choose_gen_out)
        rows = [
            ("Số dòng", self.g_lines, "Số dòng log cần sinh. 100 000 dòng ≈ 10 MB; 10 000 000 dòng ≈ 1 GB.", None),
            ("Seed", self.g_seed, "Hạt giống ngẫu nhiên: cùng seed + cùng tham số ⇒ file giống hệt từng byte.", None),
            ("Phân phối khoá", self.g_dist, "Đều: mọi code/user/session xuất hiện ngang nhau. "
             "Lệch: vài khoá xuất hiện rất nhiều (giống log thật).", DIST_CHOICES),
            ("Thứ tự thời gian", self.g_order, "Tăng dần / gần tăng dần (lệch vài giây) / xáo trộn hoàn toàn.", ORDER_CHOICES),
            ("Kết thúc dòng", self.g_eol, "Ký tự xuống dòng: LF như Linux, CRLF như Windows.", EOL_CHOICES),
            ("Tỉ lệ dòng lỗi", self.g_malformed, "Từ 0 đến 1. Ví dụ 0.05 ⇒ khoảng 5% dòng sai định dạng (để thử phần cảnh báo).", None),
            ("Tỉ lệ dòng trống", self.g_blank, "Từ 0 đến 1. Ví dụ 0.02 ⇒ khoảng 2% dòng trống.", None),
        ]
        for i, (label, var, hint, choices) in enumerate(rows, start=1):
            self._row(f, i, label, var, hint, choices)
        f.columnconfigure(2, weight=1)

        b = ttk.Frame(self.gen_tab)
        b.pack(fill="x", padx=8)
        ttk.Button(b, text="Sinh log", command=self._generate).pack(side="left")
        self.g_then_read = tk.BooleanVar(value=True)
        ttk.Checkbutton(b, text="Sinh xong thì chuyển sang tab Đọc log với file vừa sinh",
                        variable=self.g_then_read).pack(side="left", padx=12)

        self.g_log = tk.Text(self.gen_tab, height=16, wrap="word", font=("Consolas", 10))
        self.g_log.pack(fill="both", expand=True, padx=8, pady=8)

    def _choose_gen_out(self) -> None:
        cur = Path(self.g_out.get())
        path = filedialog.asksaveasfilename(
            title="Chọn nơi lưu file log", defaultextension=".log",
            initialdir=str(cur.parent if cur.parent.exists() else ROOT),
            initialfile=cur.name, filetypes=[("File log", "*.log"), ("Tất cả", "*.*")])
        if path:
            self.g_out.set(path)

    def _generate(self) -> None:
        try:
            out = self.g_out.get().strip()
            if not out:
                raise ValueError("chưa chọn nơi lưu file")
            lines = int(self.g_lines.get())
            if lines < 1:
                raise ValueError("số dòng phải ≥ 1")
            malformed, blank = float(self.g_malformed.get()), float(self.g_blank.get())
            if not (0 <= malformed <= 1 and 0 <= blank <= 1):
                raise ValueError("tỉ lệ phải nằm trong khoảng 0 đến 1")
            args = loggen_args(find_exe("loggen"), out, lines, int(self.g_seed.get()),
                               DIST_CHOICES[self.g_dist.get()], ORDER_CHOICES[self.g_order.get()],
                               EOL_CHOICES[self.g_eol.get()], malformed, blank)
        except ValueError as e:
            messagebox.showerror("Tham số sai", f"Tham số sai: {e}")
            return
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        self.g_log.delete("1.0", "end")
        self.g_log.insert("end", "Lệnh: " + " ".join(args) + "\n\n")
        self._start(f"Đang sinh {lines} dòng...", lambda: run_process(args),
                    lambda res, err: self._generate_done(out, res, err))

    def _generate_done(self, out: str, res, err) -> None:
        if err:
            self.g_log.insert("end", f"Lỗi: {err}\n")
            self.status.set("Sinh log thất bại")
            return
        code, stdout, stderr = res
        self.g_log.insert("end", stdout + stderr)
        if code != 0:
            self.g_log.insert("end", f"\nloggen trả mã lỗi {code} {explain_exit(code)}\n")
            self.status.set("Sinh log thất bại")
            return
        size = Path(out).stat().st_size
        self.g_log.insert("end", f"\nĐã lưu: {out} ({human_size(size)})\n")
        meta = Path(out + ".meta.json")
        if meta.exists():
            self.g_log.insert("end", f"File mô tả (đáp án để đối chiếu): {meta}\n")
        self.status.set(f"Đã sinh {out}")
        if self.g_then_read.get():
            self.r_file.set(out)
            self.nb.select(self.read_tab)

    def _build_read_tab(self) -> None:
        f = ttk.LabelFrame(self.read_tab, text="Chọn file log và tham số thống kê")
        f.pack(fill="x", padx=8, pady=8)
        self.r_file = tk.StringVar(value=str(ROOT / "tests" / "data" / "sample.log"))
        self.r_out = tk.StringVar(value=str(ROOT / "out" / "giao_dien"))
        self.r_mode = tk.StringVar(value="Song song (par)")
        self.r_threads = tk.StringVar(value=str(os.cpu_count() or 4))
        self.r_k = tk.StringVar(value="10")
        self.r_window = tk.StringVar(value="1m")
        self.r_by = tk.StringVar(value="Theo code")

        self._path_row(f, 0, "File log", self.r_file, "Chọn file...", self._choose_log)
        self._path_row(f, 1, "Thư mục kết quả", self.r_out, "Chọn...", self._choose_out_dir)
        rows = [
            ("Chế độ", self.r_mode, "Tuần tự: 1 luồng. Song song: chia file thành nhiều đoạn, "
             "mỗi luồng xử lý một phần rồi gộp lại. Kết quả hai chế độ luôn giống hệt.", MODE_CHOICES),
            ("Số luồng", self.r_threads, f"Chỉ dùng ở chế độ song song (1–1024). Máy này có {os.cpu_count()} luồng CPU.", None),
            ("Top-k", self.r_k, "Số code / user / session xuất hiện nhiều nhất cần liệt kê.", None),
            ("Độ dài cửa sổ", self.r_window, "Chia thời gian thành các khoảng bằng nhau để đếm sự kiện: "
             "500ms, 30s, 1m, 1h, 1d.", None),
            ("Đếm cửa sổ", self.r_by, "Trong mỗi khoảng thời gian, đếm số sự kiện theo từng code hay từng level.", BY_CHOICES),
        ]
        for i, (label, var, hint, choices) in enumerate(rows, start=2):
            self._row(f, i, label, var, hint, choices)
        f.columnconfigure(2, weight=1)

        b = ttk.Frame(self.read_tab)
        b.pack(fill="x", padx=8)
        ttk.Button(b, text="Chạy thống kê", command=self._analyze).pack(side="left")
        self.r_info = tk.StringVar(value="Chọn file log rồi bấm \"Chạy thống kê\".")
        ttk.Label(b, textvariable=self.r_info, font=("Segoe UI", 10, "bold")).pack(side="left", padx=12)

        res = ttk.Notebook(self.read_tab)
        res.pack(fill="both", expand=True, padx=8, pady=8)
        self.t_overview = self._make_table(res, "Tổng quan", ("Chỉ số", "Giá trị", "Ý nghĩa"))
        self.t_level = self._make_table(res, "Theo level", ("Level", "Số dòng"))
        self.t_code = self._make_table(res, "Top code", ("Hạng", "Code", "Số lần"))
        self.t_user = self._make_table(res, "Top user", ("Hạng", "User", "Số lần"))
        self.t_session = self._make_table(res, "Top session", ("Hạng", "Session", "Số lần"))
        self.t_windows = self._make_table(res, "Cửa sổ thời gian", ("Bắt đầu", "Kết thúc", "Tổng", "Chi tiết"))
        self.t_time = self._make_table(res, "Thời gian (ms)", ("Pha", "Mili-giây"))
        frame = ttk.Frame(res)
        res.add(frame, text="Màn hình logstat")
        self.r_console = tk.Text(frame, wrap="none", font=("Consolas", 10))
        self.r_console.pack(fill="both", expand=True)

    def _make_table(self, nb: ttk.Notebook, title: str, cols: tuple[str, ...]) -> ttk.Treeview:
        frame = ttk.Frame(nb)
        nb.add(frame, text=title)
        tree = ttk.Treeview(frame, columns=cols, show="headings")
        for c in cols:
            tree.heading(c, text=c)
            tree.column(c, width=520 if c in ("Chi tiết", "Ý nghĩa") else 170, anchor="w")
        sb = ttk.Scrollbar(frame, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="right", fill="y")
        return tree

    def _choose_log(self) -> None:
        cur = Path(self.r_file.get())
        path = filedialog.askopenfilename(
            title="Chọn file log cần đọc",
            initialdir=str(cur.parent if cur.parent.exists() else ROOT),
            filetypes=[("File log", "*.log *.txt"), ("Tất cả", "*.*")])
        if path:
            self.r_file.set(path)

    def _choose_out_dir(self) -> None:
        path = filedialog.askdirectory(title="Chọn thư mục ghi kết quả", initialdir=str(ROOT))
        if path:
            self.r_out.set(path)

    def _analyze(self) -> None:
        log_file = self.r_file.get().strip()
        if not Path(log_file).is_file():
            messagebox.showerror("Không có file", f"Không tìm thấy file log:\n{log_file}")
            return
        try:
            args = logstat_args(find_exe("logstat"), log_file, self.r_out.get().strip(),
                                MODE_CHOICES[self.r_mode.get()], int(self.r_threads.get() or 0),
                                int(self.r_k.get()), self.r_window.get().strip(), BY_CHOICES[self.r_by.get()])
        except ValueError:
            messagebox.showerror("Tham số sai", "Số luồng và top-k phải là số nguyên.")
            return
        self.r_info.set(f"Đang xử lý {Path(log_file).name} ({human_size(Path(log_file).stat().st_size)})...")
        self._start("Đang chạy logstat...", lambda: run_process(args),
                    lambda res, err: self._analyze_done(args, res, err))

    def _analyze_done(self, args: list[str], res, err) -> None:
        self.r_console.delete("1.0", "end")
        if err:
            self.r_info.set(f"Lỗi: {err}")
            self.status.set("Chạy thất bại")
            return
        code, stdout, stderr = res
        self.r_console.insert("end", "Lệnh: " + " ".join(args) + "\n\n" + stderr + stdout)
        if code != 0:
            errors = [ln for ln in stderr.splitlines() if ln.startswith("loi")]
            detail = errors[0] if errors else (explain_exit(code) or stderr.strip()[:200])
            self.r_info.set(f"logstat trả mã lỗi {code}: {detail}")
            self.status.set("Chạy thất bại")
            return
        out_dir = args[args.index("--out-dir") + 1]
        try:
            self._show_summary(load_summary(out_dir))
        except (OSError, ValueError) as e:
            self.r_info.set(f"Không đọc được summary.json: {e}")
            return
        self.status.set(f"Xong. Kết quả ghi tại {out_dir}")

    def _fill(self, tree: ttk.Treeview, rows) -> None:
        tree.delete(*tree.get_children())
        for r in rows:
            tree.insert("", "end", values=r)

    def _show_summary(self, s: dict) -> None:
        run, c, t = s["run"], s["counts"], s["timing_ms"]
        mode = "song song" if run["mode"] == "par" else "tuần tự"
        self.r_info.set(
            f"{Path(run['input']).name}: {c['total_lines']} dòng, {c['valid_events']} hợp lệ, "
            f"{c['malformed_lines']} lỗi | {mode}, {run['threads_used']} luồng, {run['chunks']} đoạn | "
            f"tổng {t['total']:.1f} ms")
        reasons = ", ".join(f"{k} {ERROR_NAMES.get(k, '')}: {v}"
                            for k, v in c["malformed_by_reason"].items() if v)
        self._fill(self.t_overview, [
            ("File", run["input"], "File log đã đọc"),
            ("Kích thước", f"{run['input_bytes']} byte ({human_size(run['input_bytes'])})", ""),
            ("Dòng vật lý", c["physical_lines"], "Tổng số dòng trong file, kể cả dòng trống"),
            ("Dòng trống", c["blank_lines"], "Dòng rỗng, bỏ qua không tính"),
            ("Dòng không trống", c["total_lines"], "= hợp lệ + sai định dạng"),
            ("Sự kiện hợp lệ", c["valid_events"], "Dòng đúng mẫu, được đưa vào thống kê"),
            ("Dòng sai định dạng", c["malformed_lines"], "Bị bỏ qua và báo cảnh báo"),
            ("Lý do lỗi", reasons or "-", "Số dòng theo từng mã lỗi E01–E11"),
            ("Số code / user / session khác nhau", f"{c['distinct_codes']} / {c['distinct_users']} / {c['distinct_sessions']}", ""),
            ("Không có user / session", f"{c['events_without_user']} / {c['events_without_session']}",
             "Sự kiện ghi user=- hoặc session=-"),
            ("Thời điểm đầu → cuối", f"{c['min_ts']}  →  {c['max_ts']}", "Sự kiện sớm nhất và muộn nhất"),
            ("Cách chạy", f"{mode}, {run['threads_used']} luồng, {run['chunks']} đoạn",
             "Số luồng thực tế và số đoạn file được chia"),
        ])
        self._fill(self.t_level, sorted(c["by_level"].items()))
        self._fill(self.t_code, [(x["rank"], x["key"], x["count"]) for x in s["topk"]["code"]])
        self._fill(self.t_user, [(x["rank"], x["key"], x["count"]) for x in s["topk"]["user"]])
        self._fill(self.t_session, [(x["rank"], x["key"], x["count"]) for x in s["topk"]["session"]])
        windows = s["windows"]
        rows = [(w["start"], w["end"], w["total"], ", ".join(f"{k}={v}" for k, v in w["by"].items()))
                for w in windows[:MAX_WINDOW_ROWS]]
        if len(windows) > MAX_WINDOW_ROWS:
            rows.append(("...", "", "", f"chỉ hiện {MAX_WINDOW_ROWS}/{len(windows)} cửa sổ; đầy đủ trong windows.csv"))
        self._fill(self.t_windows, rows)
        self._fill(self.t_time, [(PHASE_NAMES.get(k, k), f"{v:.3f}") for k, v in t.items()])


def main() -> None:
    missing = [n for n in ("logstat", "loggen") if not find_exe(n).exists()]
    app = App()
    if missing:
        messagebox.showwarning(
            "Chưa build",
            "Không tìm thấy " + ", ".join(missing) + " trong build/.\n"
            "Build trước: cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLOGSTAT_BUILD_LOGGEN=ON\n"
            "rồi: cmake --build build")
    app.mainloop()


if __name__ == "__main__":
    sys.exit(main())
