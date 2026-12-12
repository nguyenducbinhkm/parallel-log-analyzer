# Giao diện không tự phân tích log: chỉ gọi loggen.exe / logstat.exe rồi đọc summary.json.

from __future__ import annotations

import json
import os
import queue
import statistics
import subprocess
import sys
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

ROOT = Path(__file__).resolve().parents[1]
EXE_SUFFIX = ".exe" if os.name == "nt" else ""
MAX_WINDOW_ROWS = 5000
CPU_COUNT = os.cpu_count() or 4

FONT = "Segoe UI"
ACCENT = "#1f5fa8"
BG = "#f4f6f9"
CARD_BG = "#ffffff"
MUTED = "#6b7280"
GOOD = "#1a7f37"
BAD = "#c62828"

DIST_CHOICES = {"Đều (uniform)": "uniform", "Lệch (zipf)": "zipf"}
ORDER_CHOICES = {"Tăng dần (sorted)": "sorted", "Gần tăng dần (jitter)": "jitter",
                 "Xáo trộn (shuffled)": "shuffled"}
EOL_CHOICES = {"LF (Linux)": "lf", "CRLF (Windows)": "crlf"}
MODE_CHOICES = {"Song song (par)": "par", "Tuần tự (seq)": "seq"}
BY_CHOICES = {"Theo code": "code", "Theo level": "level"}
METRIC_CHOICES = {"Phần tính toán": "compute", "Toàn bộ chương trình": "total"}

PHASE_NAMES = {
    "read": "Đọc file", "parse_count": "Phân tích + đếm", "merge": "Gộp kết quả các luồng",
    "topk": "Tính top-k", "window": "Tính cửa sổ", "output": "Ghi file kết quả",
    "total": "Tổng", "compute": "Tính toán (phân tích + gộp)",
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
                 k: int, window: str, window_by: str, fmt: str = "all") -> list[str]:
    args = [str(exe), "--input", log_file, "--out-dir", out_dir, "--mode", mode,
            "--k", str(k), "--window", window, "--window-by", window_by, "--format", fmt]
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


def result_signature(summary: dict) -> str:
    # Bỏ phần run và timing_ms: chỉ so kết quả thống kê giữa seq và par.
    return json.dumps({key: summary[key] for key in ("counts", "topk", "windows")}, sort_keys=True)


def parse_thread_list(text: str) -> list[int]:
    values = sorted({int(x) for x in text.replace(",", " ").split()})
    if not values or values[0] < 1 or values[-1] > 1024:
        raise ValueError("số luồng phải trong khoảng 1–1024")
    return values


def compare_rows(samples: dict[tuple[str, int], list[float]], matches: dict[tuple[str, int], bool]):
    t_seq = statistics.median(samples[("seq", 1)])
    rows = []
    for (mode, p), values in samples.items():
        med = statistics.median(values)
        speedup = t_seq / med if med > 0 else float("nan")
        rows.append({
            "mode": mode, "threads": p, "median": med, "min": min(values), "max": max(values),
            "speedup": speedup, "efficiency": speedup / p, "match": matches[(mode, p)],
        })
    return rows


def human_size(n: float) -> str:
    for unit in ("B", "KB", "MB", "GB"):
        if n < 1024 or unit == "GB":
            return f"{n:.0f} {unit}" if unit == "B" else f"{n:.1f} {unit}"
        n /= 1024
    return str(n)


def fmt_int(n: int) -> str:
    return f"{n:,}".replace(",", " ")


class App(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("Xử lý và thống kê log hệ thống")
        self.geometry("1280x820")
        self.minsize(1100, 700)
        self.configure(bg=BG)
        self._setup_style()
        self.jobs: queue.Queue = queue.Queue()
        self.busy = False

        header = tk.Frame(self, bg=ACCENT)
        header.pack(fill="x")
        tk.Label(header, text="Xử lý và thống kê log hệ thống", bg=ACCENT, fg="white",
                 font=(FONT, 15, "bold")).pack(side="left", padx=16, pady=(10, 10))

        nb = ttk.Notebook(self)
        nb.pack(fill="both", expand=True, padx=10, pady=(8, 4))
        self.nb = nb
        self.gen_tab = ttk.Frame(nb, padding=8)
        self.read_tab = ttk.Frame(nb, padding=8)
        self.cmp_tab = ttk.Frame(nb, padding=8)
        nb.add(self.gen_tab, text="  1. Sinh log  ")
        nb.add(self.read_tab, text="  2. Đọc và thống kê  ")
        nb.add(self.cmp_tab, text="  3. So sánh tuần tự – song song  ")
        self._build_gen_tab()
        self._build_read_tab()
        self._build_cmp_tab()

        self.status = tk.StringVar(value=f"Sẵn sàng · {find_exe('logstat')}")
        tk.Label(self, textvariable=self.status, anchor="w", bg="#e5e9f0", fg="#333",
                 font=(FONT, 9), padx=10, pady=3).pack(fill="x", side="bottom")
        self.after(100, self._poll)

    def _setup_style(self) -> None:
        st = ttk.Style(self)
        st.theme_use("clam")
        st.configure(".", font=(FONT, 10), background=BG)
        st.configure("TFrame", background=BG)
        st.configure("Card.TFrame", background=CARD_BG, relief="solid", borderwidth=1)
        st.configure("TLabelframe", background=BG, bordercolor="#c9d1dc")
        st.configure("TLabelframe.Label", background=BG, foreground=ACCENT, font=(FONT, 10, "bold"))
        st.configure("TLabel", background=BG)
        st.configure("Hint.TLabel", background=BG, foreground=MUTED, font=(FONT, 8))
        st.configure("Info.TLabel", background=BG, font=(FONT, 10, "bold"))
        st.configure("TNotebook", background=BG, borderwidth=0)
        st.configure("TNotebook.Tab", padding=(10, 5), font=(FONT, 10))
        st.map("TNotebook.Tab", background=[("selected", CARD_BG)], foreground=[("selected", ACCENT)])
        st.configure("Accent.TButton", background=ACCENT, foreground="white", font=(FONT, 10, "bold"), padding=(14, 6))
        st.map("Accent.TButton", background=[("active", "#174a85"), ("disabled", "#9bb3cf")])
        st.configure("Treeview", rowheight=24, font=(FONT, 10), background=CARD_BG, fieldbackground=CARD_BG)
        st.configure("Treeview.Heading", font=(FONT, 10, "bold"), background="#e8edf4")
        st.configure("TCheckbutton", background=BG)

    def _start(self, label: str, work, done) -> None:
        if self.busy:
            messagebox.showinfo("Đang chạy", "Vui lòng đợi lần chạy trước kết thúc.")
            return
        self.busy = True
        self.status.set(label)
        self.config(cursor="watch")

        def target():
            try:
                self.jobs.put(("done", done, work(), None))
            except Exception as e:
                self.jobs.put(("done", done, None, e))

        threading.Thread(target=target, daemon=True).start()

    def _report(self, callback, value) -> None:
        # Gọi từ luồng phụ: widget Tk chỉ được cập nhật trên luồng giao diện.
        self.jobs.put(("progress", callback, value, None))

    def _poll(self) -> None:
        try:
            while True:
                kind, callback, value, err = self.jobs.get_nowait()
                if kind == "done":
                    self.busy = False
                    self.config(cursor="")
                    callback(value, err)
                else:
                    callback(value)
        except queue.Empty:
            pass
        self.after(100, self._poll)

    def _form(self, parent, title: str) -> ttk.LabelFrame:
        f = ttk.LabelFrame(parent, text=title, padding=(10, 6))
        f.columnconfigure(1, weight=1)
        return f

    def _field(self, form, row: int, label: str, var: tk.StringVar, hint: str = "",
               choices: dict | None = None) -> None:
        ttk.Label(form, text=label).grid(row=2 * row, column=0, sticky="w", pady=(6, 0))
        if choices:
            w = ttk.Combobox(form, textvariable=var, values=list(choices), state="readonly")
        else:
            w = ttk.Entry(form, textvariable=var)
        w.grid(row=2 * row, column=1, sticky="we", padx=(8, 0), pady=(6, 0))
        if hint:
            ttk.Label(form, text=hint, style="Hint.TLabel").grid(row=2 * row + 1, column=1, sticky="w", padx=(8, 0))

    def _path_field(self, form, row: int, label: str, var: tk.StringVar, command) -> None:
        ttk.Label(form, text=label).grid(row=2 * row, column=0, sticky="w", pady=(6, 0))
        box = ttk.Frame(form)
        box.grid(row=2 * row, column=1, sticky="we", padx=(8, 0), pady=(6, 0))
        ttk.Entry(box, textvariable=var).pack(side="left", fill="x", expand=True)
        ttk.Button(box, text="…", width=3, command=command).pack(side="left", padx=(4, 0))

    def _card(self, parent, title: str | tk.StringVar) -> tk.StringVar:
        col = len(parent.grid_slaves())
        parent.columnconfigure(col, weight=1, uniform="card")
        frame = tk.Frame(parent, bg=CARD_BG, highlightbackground="#d5dbe3", highlightthickness=1)
        frame.grid(row=0, column=col, sticky="nsew", padx=4)
        var = tk.StringVar(value="–")
        tk.Label(frame, textvariable=var, bg=CARD_BG, fg=ACCENT, font=(FONT, 15, "bold")).pack(anchor="w", padx=12, pady=(8, 0))
        caption = {"textvariable": title} if isinstance(title, tk.StringVar) else {"text": title}
        tk.Label(frame, bg=CARD_BG, fg=MUTED, font=(FONT, 9), **caption).pack(anchor="w", padx=12, pady=(0, 8))
        return var

    def _make_table(self, parent, cols: tuple[str, ...], widths: dict | None = None,
                    title: str | None = None) -> ttk.Treeview:
        frame = ttk.Frame(parent)
        if isinstance(parent, ttk.Notebook):
            parent.add(frame, text=title)
        else:
            frame.pack(fill="both", expand=True)
        tree = ttk.Treeview(frame, columns=cols, show="headings")
        for c in cols:
            tree.heading(c, text=c)
            tree.column(c, width=(widths or {}).get(c, 140), anchor="w")
        tree.tag_configure("odd", background="#f7f9fc")
        tree.tag_configure("bad", foreground=BAD)
        sb = ttk.Scrollbar(frame, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=sb.set)
        tree.pack(side="left", fill="both", expand=True)
        sb.pack(side="right", fill="y")
        return tree

    def _fill(self, tree: ttk.Treeview, rows, bad=lambda r: False) -> None:
        tree.delete(*tree.get_children())
        for i, r in enumerate(rows):
            tags = ("odd",) if i % 2 else ()
            if bad(r):
                tags += ("bad",)
            tree.insert("", "end", values=r, tags=tags)

    def _left_right(self, tab) -> tuple[ttk.Frame, ttk.Frame]:
        left = ttk.Frame(tab, width=360)
        left.pack(side="left", fill="y", padx=(0, 10))
        left.pack_propagate(False)
        right = ttk.Frame(tab)
        right.pack(side="left", fill="both", expand=True)
        return left, right

    def _build_gen_tab(self) -> None:
        left, right = self._left_right(self.gen_tab)
        self.g_out = tk.StringVar(value=str(ROOT / "data" / "log_tu_giao_dien.log"))
        self.g_lines = tk.StringVar(value="100000")
        self.g_seed = tk.StringVar(value="42")
        self.g_dist = tk.StringVar(value="Đều (uniform)")
        self.g_order = tk.StringVar(value="Gần tăng dần (jitter)")
        self.g_eol = tk.StringVar(value="LF (Linux)")
        self.g_malformed = tk.StringVar(value="0.01")
        self.g_blank = tk.StringVar(value="0.0")

        f = self._form(left, "Nơi lưu")
        f.pack(fill="x")
        self._path_field(f, 0, "File", self.g_out, self._choose_gen_out)

        f = self._form(left, "Tham số sinh")
        f.pack(fill="x", pady=8)
        self._field(f, 0, "Số dòng", self.g_lines, "100 000 dòng ≈ 10 MB")
        self._field(f, 1, "Seed", self.g_seed, "Cùng seed ⇒ cùng file")
        self._field(f, 2, "Phân phối khoá", self.g_dist, "Zipf: vài khoá chiếm đa số", DIST_CHOICES)
        self._field(f, 3, "Thứ tự thời gian", self.g_order, "Mức xáo trộn thời gian", ORDER_CHOICES)
        self._field(f, 4, "Xuống dòng", self.g_eol, "", EOL_CHOICES)
        self._field(f, 5, "Tỉ lệ dòng lỗi", self.g_malformed, "0–1, ví dụ 0.05 = 5%")
        self._field(f, 6, "Tỉ lệ dòng trống", self.g_blank, "0–1")

        self.g_then_read = tk.BooleanVar(value=True)
        ttk.Checkbutton(left, text="Sinh xong thì mở ở tab Đọc", variable=self.g_then_read).pack(anchor="w")
        ttk.Button(left, text="Sinh log", style="Accent.TButton", command=self._generate).pack(fill="x", pady=10)
        ttk.Label(left, text="Dữ liệu tổng hợp, không phải log thật.", style="Hint.TLabel").pack(anchor="w")

        cards = ttk.Frame(right)
        cards.pack(fill="x", pady=(0, 8))
        self.g_card_lines = self._card(cards, "Số dòng")
        self.g_card_size = self._card(cards, "Kích thước")
        self.g_card_valid = self._card(cards, "Dòng hợp lệ (theo meta)")
        self.g_card_bad = self._card(cards, "Dòng lỗi (theo meta)")
        box = ttk.LabelFrame(right, text="Nhật ký", padding=4)
        box.pack(fill="both", expand=True)
        self.g_log = tk.Text(box, wrap="word", font=("Consolas", 10), relief="flat", bg=CARD_BG)
        self.g_log.pack(fill="both", expand=True)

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
        self._start(f"Đang sinh {fmt_int(lines)} dòng...", lambda: run_process(args),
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
        self.g_card_size.set(human_size(size))
        meta = Path(out + ".meta.json")
        if meta.exists():
            self.g_log.insert("end", f"File đáp án: {meta}\n")
            try:
                m = json.loads(meta.read_text(encoding="utf-8"))
                counts = m["actual"]
                self.g_card_lines.set(fmt_int(counts.get("physical_lines", int(self.g_lines.get()))))
                self.g_card_valid.set(fmt_int(counts["valid_events"]))
                self.g_card_bad.set(fmt_int(counts["malformed_lines"]))
            except (OSError, ValueError, KeyError):
                self.g_card_lines.set(fmt_int(int(self.g_lines.get())))
        self.status.set(f"Đã sinh {out}")
        if self.g_then_read.get():
            self.r_file.set(out)
            self.c_file.set(out)
            self.nb.select(self.read_tab)

    def _build_read_tab(self) -> None:
        left, right = self._left_right(self.read_tab)
        self.r_file = tk.StringVar(value=str(ROOT / "tests" / "data" / "sample.log"))
        self.r_out = tk.StringVar(value=str(ROOT / "out" / "giao_dien"))
        self.r_mode = tk.StringVar(value="Song song (par)")
        self.r_threads = tk.StringVar(value=str(CPU_COUNT))
        self.r_k = tk.StringVar(value="10")
        self.r_window = tk.StringVar(value="1m")
        self.r_by = tk.StringVar(value="Theo code")

        f = self._form(left, "Dữ liệu")
        f.pack(fill="x")
        self._path_field(f, 0, "File log", self.r_file, self._choose_log)
        self._path_field(f, 1, "Thư mục kết quả", self.r_out, self._choose_out_dir)

        f = self._form(left, "Tham số")
        f.pack(fill="x", pady=8)
        self._field(f, 0, "Chế độ", self.r_mode, "Hai chế độ cho cùng kết quả", MODE_CHOICES)
        self._field(f, 1, "Số luồng", self.r_threads, "Chỉ dùng khi song song")
        self._field(f, 2, "Top-k", self.r_k, "Số khoá nhiều nhất cần liệt kê")
        self._field(f, 3, "Độ dài cửa sổ", self.r_window, "500ms, 30s, 1m, 1h, 1d")
        self._field(f, 4, "Đếm cửa sổ", self.r_by, "", BY_CHOICES)
        ttk.Button(left, text="Chạy thống kê", style="Accent.TButton", command=self._analyze).pack(fill="x", pady=10)

        cards = ttk.Frame(right)
        cards.pack(fill="x", pady=(0, 6))
        self.r_card_lines = self._card(cards, "Dòng không trống")
        self.r_card_valid = self._card(cards, "Sự kiện hợp lệ")
        self.r_card_bad = self._card(cards, "Dòng sai định dạng")
        self.r_card_time = self._card(cards, "Thời gian tổng")
        self.r_info = tk.StringVar(value="Chọn file log rồi bấm \"Chạy thống kê\".")
        ttk.Label(right, textvariable=self.r_info, style="Info.TLabel").pack(anchor="w", pady=(0, 4))

        res = ttk.Notebook(right)
        res.pack(fill="both", expand=True)
        self.t_overview = self._make_table(res, ("Chỉ số", "Giá trị"), {"Chỉ số": 240, "Giá trị": 600}, "Tổng quan")
        self.t_level = self._make_table(res, ("Level", "Số dòng", "Tỉ lệ"), title="Theo level")
        self.t_code = self._make_table(res, ("Hạng", "Code", "Số lần"), title="Top code")
        self.t_user = self._make_table(res, ("Hạng", "User", "Số lần"), title="Top user")
        self.t_session = self._make_table(res, ("Hạng", "Session", "Số lần"), title="Top session")
        self.t_windows = self._make_table(res, ("Bắt đầu", "Kết thúc", "Tổng", "Chi tiết"),
                                          {"Bắt đầu": 190, "Kết thúc": 190, "Tổng": 70, "Chi tiết": 500}, "Cửa sổ thời gian")
        self.t_errors = self._make_table(res, ("Mã", "Ý nghĩa", "Số dòng"), {"Ý nghĩa": 320}, "Dòng lỗi")
        self.t_time = self._make_table(res, ("Pha", "Mili-giây", "Tỉ lệ"), {"Pha": 260}, "Thời gian các pha")
        frame = ttk.Frame(res)
        res.add(frame, text="Đầu ra logstat")
        self.r_console = tk.Text(frame, wrap="none", font=("Consolas", 10), relief="flat", bg=CARD_BG)
        self.r_console.pack(fill="both", expand=True)

    def _choose_log(self) -> None:
        cur = Path(self.r_file.get())
        path = filedialog.askopenfilename(
            title="Chọn file log cần đọc",
            initialdir=str(cur.parent if cur.parent.exists() else ROOT),
            filetypes=[("File log", "*.log *.txt"), ("Tất cả", "*.*")])
        if path:
            self.r_file.set(path)
            self.c_file.set(path)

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
        self.status.set(f"Xong · kết quả ghi tại {out_dir}")

    def _show_summary(self, s: dict) -> None:
        run, c, t = s["run"], s["counts"], s["timing_ms"]
        mode = "song song" if run["mode"] == "par" else "tuần tự"
        self.r_card_lines.set(fmt_int(c["total_lines"]))
        self.r_card_valid.set(fmt_int(c["valid_events"]))
        self.r_card_bad.set(fmt_int(c["malformed_lines"]))
        self.r_card_time.set(f"{t['total']:.1f} ms")
        self.r_info.set(f"{Path(run['input']).name} · {mode}, {run['threads_used']} luồng, {run['chunks']} đoạn")
        self._fill(self.t_overview, [
            ("File", run["input"]),
            ("Kích thước", f"{fmt_int(run['input_bytes'])} byte ({human_size(run['input_bytes'])})"),
            ("Dòng vật lý / dòng trống", f"{fmt_int(c['physical_lines'])} / {fmt_int(c['blank_lines'])}"),
            ("Dòng không trống", fmt_int(c["total_lines"])),
            ("Sự kiện hợp lệ", fmt_int(c["valid_events"])),
            ("Dòng sai định dạng", fmt_int(c["malformed_lines"])),
            ("Số code / user / session", f"{c['distinct_codes']} / {c['distinct_users']} / {c['distinct_sessions']}"),
            ("Không có user / session", f"{c['events_without_user']} / {c['events_without_session']}"),
            ("Khoảng thời gian", f"{c['min_ts']}  →  {c['max_ts']}"),
            ("Cách chạy", f"{mode}, {run['threads_used']} luồng, {run['chunks']} đoạn"),
            ("Top-k / cửa sổ", f"k = {run['k']}, cửa sổ {run['window_ms']} ms theo {run['window_by']}"),
        ])
        valid = max(c["valid_events"], 1)
        self._fill(self.t_level, [(k, fmt_int(v), f"{100 * v / valid:.1f}%") for k, v in sorted(c["by_level"].items())])
        self._fill(self.t_code, [(x["rank"], x["key"], fmt_int(x["count"])) for x in s["topk"]["code"]])
        self._fill(self.t_user, [(x["rank"], x["key"], fmt_int(x["count"])) for x in s["topk"]["user"]])
        self._fill(self.t_session, [(x["rank"], x["key"], fmt_int(x["count"])) for x in s["topk"]["session"]])
        windows = s["windows"]
        rows = [(w["start"], w["end"], w["total"], ", ".join(f"{k}={v}" for k, v in w["by"].items()))
                for w in windows[:MAX_WINDOW_ROWS]]
        if len(windows) > MAX_WINDOW_ROWS:
            rows.append(("…", "", "", f"chỉ hiện {MAX_WINDOW_ROWS}/{len(windows)} cửa sổ; đầy đủ trong windows.csv"))
        self._fill(self.t_windows, rows)
        self._fill(self.t_errors, [(k, ERROR_NAMES.get(k, ""), fmt_int(v))
                                   for k, v in c["malformed_by_reason"].items() if v])
        total = t["total"] or 1
        self._fill(self.t_time, [(PHASE_NAMES.get(k, k), f"{v:.3f}", "" if k in ("total", "compute") else f"{100 * v / total:.1f}%")
                                 for k, v in t.items()])

    def _build_cmp_tab(self) -> None:
        left, right = self._left_right(self.cmp_tab)
        self.c_file = tk.StringVar(value=str(ROOT / "tests" / "data" / "sample.log"))
        default_threads = " ".join(str(p) for p in (1, 2, 4, 8, 16, 32) if p <= CPU_COUNT)
        self.c_threads = tk.StringVar(value=default_threads)
        self.c_repeats = tk.StringVar(value="5")
        self.c_warmup = tk.StringVar(value="1")
        self.c_metric = tk.StringVar(value="Phần tính toán")

        f = self._form(left, "Dữ liệu")
        f.pack(fill="x")
        self._path_field(f, 0, "File log", self.c_file, self._choose_cmp_log)

        f = self._form(left, "Cách đo")
        f.pack(fill="x", pady=8)
        self._field(f, 0, "Số luồng thử", self.c_threads, "Cách nhau bởi dấu cách")
        self._field(f, 1, "Số lần đo", self.c_repeats, "Lấy trung vị")
        self._field(f, 2, "Lần khởi động", self.c_warmup, "Chạy trước, không tính")
        self._field(f, 3, "Thời gian so", self.c_metric, "Tính toán: không gồm đọc/ghi file", METRIC_CHOICES)
        ttk.Button(left, text="Chạy so sánh", style="Accent.TButton", command=self._compare).pack(fill="x", pady=10)
        self.c_progress = ttk.Progressbar(left, mode="determinate")
        self.c_progress.pack(fill="x")
        self.c_progress_text = tk.StringVar(value="")
        ttk.Label(left, textvariable=self.c_progress_text, style="Hint.TLabel").pack(anchor="w", pady=(2, 8))
        ttk.Label(left, text="Speedup S(p) = T tuần tự / T song song (p luồng)\n"
                             "Hiệu suất E(p) = S(p) / p\n"
                             "Số đo ở đây để minh hoạ; số liệu báo cáo\n"
                             "dùng scripts/bench.py.", style="Hint.TLabel", justify="left").pack(anchor="w")

        cards = ttk.Frame(right)
        cards.pack(fill="x", pady=(0, 6))
        self.c_card_seq = self._card(cards, "Thời gian tuần tự (trung vị)")
        self.c_best_title = tk.StringVar(value="Song song nhanh nhất")
        self.c_speedup_title = tk.StringVar(value="Speedup cao nhất")
        self.c_card_best = self._card(cards, self.c_best_title)
        self.c_card_speedup = self._card(cards, self.c_speedup_title)
        self.c_card_match = self._card(cards, "Kết quả seq = par")
        self.c_info = tk.StringVar(value="Chọn file log rồi bấm \"Chạy so sánh\".")
        ttk.Label(right, textvariable=self.c_info, style="Info.TLabel").pack(anchor="w", pady=(0, 4))

        charts = ttk.Frame(right)
        charts.pack(fill="x")
        self.c_chart_time = tk.Canvas(charts, height=230, bg=CARD_BG, highlightthickness=1, highlightbackground="#d5dbe3")
        self.c_chart_time.pack(side="left", fill="x", expand=True, padx=(0, 4))
        self.c_chart_speed = tk.Canvas(charts, height=230, bg=CARD_BG, highlightthickness=1, highlightbackground="#d5dbe3")
        self.c_chart_speed.pack(side="left", fill="x", expand=True, padx=(4, 0))

        table = ttk.Frame(right)
        table.pack(fill="both", expand=True, pady=(8, 0))
        self.t_compare = self._make_table(
            table, ("Cấu hình", "Luồng", "Trung vị (ms)", "Nhỏ nhất", "Lớn nhất", "Speedup", "Hiệu suất", "Kết quả"),
            {"Cấu hình": 110, "Luồng": 60, "Trung vị (ms)": 110, "Nhỏ nhất": 90, "Lớn nhất": 90,
             "Speedup": 80, "Hiệu suất": 80, "Kết quả": 160})
        self.c_rows: list[dict] = []
        for cv in (self.c_chart_time, self.c_chart_speed):
            cv.bind("<Configure>", lambda e: self._draw_charts())

    def _choose_cmp_log(self) -> None:
        cur = Path(self.c_file.get())
        path = filedialog.askopenfilename(
            title="Chọn file log để so sánh",
            initialdir=str(cur.parent if cur.parent.exists() else ROOT),
            filetypes=[("File log", "*.log *.txt"), ("Tất cả", "*.*")])
        if path:
            self.c_file.set(path)

    def _compare(self) -> None:
        log_file = self.c_file.get().strip()
        if not Path(log_file).is_file():
            messagebox.showerror("Không có file", f"Không tìm thấy file log:\n{log_file}")
            return
        try:
            threads = parse_thread_list(self.c_threads.get())
            repeats, warmup = int(self.c_repeats.get()), int(self.c_warmup.get())
            if repeats < 1 or warmup < 0:
                raise ValueError("số lần đo ≥ 1, lần khởi động ≥ 0")
        except ValueError as e:
            messagebox.showerror("Tham số sai", f"Tham số sai: {e}")
            return
        metric = METRIC_CHOICES[self.c_metric.get()]
        configs = [("seq", 1)] + [("par", p) for p in threads]
        total_runs = (warmup + repeats) * len(configs)
        self.c_progress.configure(maximum=total_runs, value=0)
        exe = find_exe("logstat")
        base = Path(self.r_out.get().strip() or ROOT / "out" / "giao_dien") / "so_sanh"

        def work():
            samples = {cfg: [] for cfg in configs}
            signatures: dict = {}
            done = 0
            # Vòng ngoài là lần lặp, vòng trong là cấu hình: nhiễu của máy chia đều cho các cấu hình.
            for rep in range(warmup + repeats):
                for mode, p in configs:
                    out = str(base / f"{mode}_{p}")
                    args = logstat_args(exe, log_file, out, mode, p, 10, "1m", "code", fmt="json")
                    args += ["--quiet", "--max-warnings", "0"]
                    code, _, stderr = run_process(args)
                    if code != 0:
                        errors = [ln for ln in stderr.splitlines() if ln.startswith("loi")]
                        raise RuntimeError(f"logstat trả mã {code}: "
                                           f"{errors[0] if errors else explain_exit(code) or stderr.strip()[:200]}")
                    s = load_summary(out)
                    signatures.setdefault((mode, p), result_signature(s))
                    if rep >= warmup:
                        samples[(mode, p)].append(s["timing_ms"][metric])
                    done += 1
                    label = "khởi động" if rep < warmup else f"lần {rep - warmup + 1}/{repeats}"
                    self._report(self._compare_progress, (done, total_runs, f"{label} · {mode} {p} luồng"))
            matches = {cfg: signatures[cfg] == signatures[("seq", 1)] for cfg in configs}
            return compare_rows(samples, matches)

        self.c_info.set(f"Đang đo {Path(log_file).name}: {len(configs)} cấu hình × {warmup + repeats} lần...")
        self._start("Đang so sánh tuần tự – song song...", work,
                    lambda rows, err: self._compare_done(log_file, metric, rows, err))

    def _compare_progress(self, value) -> None:
        done, total, text = value
        self.c_progress.configure(value=done)
        self.c_progress_text.set(f"{done}/{total} · {text}")

    def _compare_done(self, log_file: str, metric: str, rows, err) -> None:
        if err:
            self.c_info.set(f"Lỗi: {err}")
            self.status.set("So sánh thất bại")
            return
        self.c_rows = rows
        seq = rows[0]
        par = [r for r in rows if r["mode"] == "par"]
        best = min(par, key=lambda r: r["median"]) if par else seq
        top = max(par, key=lambda r: r["speedup"]) if par else seq
        all_match = all(r["match"] for r in rows)
        self.c_card_seq.set(f"{seq['median']:.2f} ms")
        self.c_card_best.set(f"{best['median']:.2f} ms")
        self.c_best_title.set(f"Song song nhanh nhất · {best['threads']} luồng")
        self.c_card_speedup.set(f"{top['speedup']:.2f}×")
        self.c_speedup_title.set(f"Speedup cao nhất · {top['threads']} luồng")
        self.c_card_match.set("Khớp" if all_match else "KHÁC")
        name = "phần tính toán" if metric == "compute" else "toàn bộ chương trình"
        self.c_info.set(f"{Path(log_file).name} ({human_size(Path(log_file).stat().st_size)}) · thời gian {name}")
        self._fill(self.t_compare, [
            ("Tuần tự" if r["mode"] == "seq" else "Song song", r["threads"], f"{r['median']:.3f}",
             f"{r['min']:.3f}", f"{r['max']:.3f}", f"{r['speedup']:.2f}×", f"{100 * r['efficiency']:.0f}%",
             "Giống tuần tự" if r["match"] else "KHÁC tuần tự")
            for r in rows], bad=lambda row: row[-1].startswith("KHÁC"))
        self._draw_charts()
        self.status.set("So sánh xong" + ("" if all_match else " · CÓ CẤU HÌNH CHO KẾT QUẢ KHÁC"))

    def _draw_charts(self) -> None:
        rows = self.c_rows
        self._bar_chart(self.c_chart_time, "Thời gian (ms, trung vị)",
                        [("seq" if r["mode"] == "seq" else f"p={r['threads']}", r["median"]) for r in rows], None)
        par = [r for r in rows if r["mode"] == "par"]
        self._bar_chart(self.c_chart_speed, "Speedup (đường nét đứt: lý tưởng = p)",
                        [(f"p={r['threads']}", r["speedup"]) for r in par], [r["threads"] for r in par])

    def _bar_chart(self, cv: tk.Canvas, title: str, data: list[tuple[str, float]], ideal: list[int] | None) -> None:
        cv.delete("all")
        w, h = max(cv.winfo_width(), 200), max(cv.winfo_height(), 150)
        cv.create_text(12, 12, text=title, anchor="nw", font=(FONT, 10, "bold"), fill="#333")
        if not data:
            cv.create_text(w / 2, h / 2, text="Chưa có dữ liệu", fill=MUTED, font=(FONT, 10))
            return
        left, right, top, bottom = 50, 14, 40, 30
        top_val = max([v for _, v in data] + (ideal or [0])) * 1.15 or 1
        plot_h, plot_w = h - top - bottom, w - left - right
        for i in range(5):
            val = top_val * i / 4
            y = h - bottom - plot_h * i / 4
            cv.create_line(left, y, w - right, y, fill="#e5e9f0")
            cv.create_text(left - 6, y, text=f"{val:.3g}", anchor="e", font=(FONT, 8), fill=MUTED)
        slot = plot_w / len(data)
        bar_w = min(slot * 0.6, 60)
        for i, (label, val) in enumerate(data):
            cx = left + slot * (i + 0.5)
            y = h - bottom - plot_h * val / top_val
            cv.create_rectangle(cx - bar_w / 2, y, cx + bar_w / 2, h - bottom, fill=ACCENT, outline="")
            cv.create_text(cx, y - 4, text=f"{val:.2f}", anchor="s", font=(FONT, 8), fill="#333")
            cv.create_text(cx, h - bottom + 4, text=label, anchor="n", font=(FONT, 9), fill="#333")
        if ideal:
            points = []
            for i, p in enumerate(ideal):
                points += [left + slot * (i + 0.5), h - bottom - plot_h * p / top_val]
            if len(points) >= 4:
                cv.create_line(*points, fill=GOOD, dash=(4, 3), width=2)
            else:
                cv.create_oval(points[0] - 3, points[1] - 3, points[0] + 3, points[1] + 3, outline=GOOD)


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
