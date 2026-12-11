# parallel-log-analyzer

Xử lý và thống kê log hệ thống bằng C++17 + OpenMP. Chương trình `logstat` đọc một file log và đếm số dòng theo level, code, user, session. Nó cũng tính top-k và số sự kiện theo cửa sổ thời gian, rồi ghi kết quả ra CSV/JSON. Có hai chế độ: tuần tự (`seq`) và song song (`par`). Hai chế độ cho kết quả giống hệt nhau từng byte.

## 1. Yêu cầu

| Công cụ | Phiên bản đã dùng | Ghi chú |
|---|---|---|
| g++ có OpenMP | 16.2.0 (MSYS2 UCRT64) | Cần ≥ 9 (C++17) |
| CMake | 4.4.3 | Cần ≥ 3.16 |
| Ninja | 1.13.2 | |
| Python | 3.x | Cho `ctest` (test `cli_e2e`) và các script |
| matplotlib | ≥ 3.5 | Chỉ cần khi vẽ biểu đồ: `pip install -r requirements.txt` |

Trên Windows, thư mục `C:\msys64\ucrt64\bin` phải nằm trong `PATH` để chạy được `g++`, `cmake`, `ninja` và các file `.exe` đã build.

Kiểm tra nhanh:

```powershell
g++ --version
```

```powershell
cmake --version
```

## 2. Build

Chạy tại thư mục gốc của kho:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLOGSTAT_BUILD_LOGGEN=ON
```

```powershell
cmake --build build
```

Lệnh build tạo ra các file sau trong `build\`:

| File | Vai trò |
|---|---|
| `logstat.exe` | Chương trình chính |
| `loggen.exe` | Bộ sinh log tổng hợp |
| `unit_tests.exe` | Kiểm thử đơn vị |
| `omp_check.exe` | Kiểm tra OpenMP có hoạt động |

Trên MinGW, các file `.exe` được **liên kết tĩnh** thư viện C++ và OpenMP (tuỳ chọn `LOGSTAT_STATIC_RUNTIME`, mặc định ON), nên chạy được mà không cần `C:\msys64\ucrt64\bin` trong `PATH`. Nếu một bản build cũ báo mã thoát `3221225785` (`0xC0000139`), nghĩa là Windows đã nạp nhầm DLL `libstdc++` cũ hơn nằm trước trong `PATH` (ví dụ của Git hoặc iverilog). Chạy lại `cmake -S . -B build` rồi `cmake --build build` để build bản liên kết tĩnh.

Bản Debug (có kiểm tra `assert`) dùng thư mục riêng:

```powershell
cmake -S . -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DLOGSTAT_BUILD_LOGGEN=ON
```

```powershell
cmake --build build-debug
```

## 3. Kiểm thử

Chạy toàn bộ: kiểm thử đơn vị, rồi chạy `logstat` thật trên mọi bộ đáp án trong `tests/expected` ở chế độ `seq` và nhiều cấu hình `par`:

```powershell
ctest --test-dir build --output-on-failure
```

Kết quả mong đợi: `100% tests passed out of 2` (khoảng 25 giây).

Có thể chạy riêng từng phần:

```powershell
.\build\unit_tests.exe
```

```powershell
python tests/run_tests.py --exe build\logstat.exe
```

Kiểm tra OpenMP:

```powershell
.\build\omp_check.exe
```

## 4. Chạy thử `logstat`

**Cách nhanh nhất:** một lệnh build (nếu cần), chạy `seq` và `par`, so kết quả từng byte và thử một ca lỗi:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\chay_thu.ps1
```

Tuỳ chọn: `-LogFile <file>` (mặc định `tests/data/sample.log`), `-Threads N` (mặc định 4), `-OutDir <thư mục>` (mặc định `out/chay_thu`). Script dừng với `THAT BAI: …` và mã 1 nếu một bước sai. Ví dụ với file lớn:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\chay_thu.ps1 -LogFile data\synthetic_1e5_uniform_seed42_malformed.log -Threads 8
```

Các mục dưới đây là từng lệnh riêng lẻ.

### 4.1. File mẫu nhỏ (chế độ tuần tự)

```powershell
.\build\logstat.exe --input tests\data\sample.log --mode seq --out-dir out\seq
```

Chương trình in ra:

- **stderr:** cảnh báo cho các dòng sai định dạng, tối đa 10 dòng, mỗi dòng ghi byte offset và mã lỗi E01–E11.
- **stdout:** bảng tóm tắt với số dòng, số khoá, top-10 code/user/session, các cửa sổ 1 phút và thời gian từng pha.

Ví dụ (phần đầu):

```
logstat 0.1.0 | mode=seq threads=1 chunks=1 | input=tests/data/sample.log (1315 byte)
Dong      : vat ly=20 trong=1 tong=19 hop le=14 sai dinh dang=5 (E01=1 E02=1 E04=1 E05=1 E11=1)
Top-10 code    : 1.OK(5) 2.E500(3) 3.E404(2) 4.W301(2) 5.D100(1) 6.E900(1)
```

Thư mục `out\seq` gồm 9 file CSV và `summary.json`:

| File | Nội dung |
|---|---|
| `counts_by_level.csv`, `counts_by_code.csv`, `counts_by_user.csv`, `counts_by_session.csv` | Số lần xuất hiện của từng khoá |
| `topk_code.csv`, `topk_user.csv`, `topk_session.csv` | k khoá xuất hiện nhiều nhất |
| `windows.csv`, `windows_total.csv` | Số sự kiện theo cửa sổ thời gian |
| `summary.json` | Tổng hợp, tham số chạy, thời gian, `output_hash` |

### 4.2. Chế độ song song và so với bản tuần tự

```powershell
.\build\logstat.exe --input tests\data\sample.log --mode par --threads 4 --out-dir out\par --quiet
```

```powershell
python scripts\compare.py out\seq out\par
```

Kết quả mong đợi: `Giong het 9 file CSV`.

### 4.3. Tham số thường dùng

| Tham số | Mặc định | Ý nghĩa |
|---|---|---|
| `--input FILE` | (bắt buộc) | File log đầu vào |
| `--mode seq\|par` | `par` | Tuần tự hay song song |
| `--threads N` | số luồng OpenMP | 1–1024, chỉ dùng ở `par` |
| `--chunks-per-thread C` | 1 | Số đoạn chia cho mỗi luồng |
| `--chunk-bytes B` | — | Chia theo kích thước đoạn (byte), thay cho `--chunks-per-thread` |
| `--k K` | 10 | Số phần tử top-k |
| `--window W` | `1m` | Độ dài cửa sổ: `500ms`, `30s`, `1m`, `1h`, `1d` |
| `--window-by code\|level` | `code` | Đếm cửa sổ theo code hay level |
| `--out-dir DIR` | `out` | Thư mục kết quả |
| `--format csv\|json\|all\|none` | `all` | Loại file được ghi |
| `--max-warnings N` | 10 | Số cảnh báo tối đa in ra stderr |
| `--quiet` | — | Không in bảng tóm tắt |
| `--help`, `--version` | — | Trợ giúp / phiên bản |

Ví dụ: top-5 với cửa sổ 30 giây, 8 luồng, mỗi luồng 4 đoạn.

```powershell
.\build\logstat.exe --input tests\data\sample.log --k 5 --window 30s --threads 8 --chunks-per-thread 4 --out-dir out\thu
```

### 4.4. Mã thoát

| Mã | Ý nghĩa |
|---|---|
| 0 | Thành công |
| 1 | Lỗi nội bộ (vi phạm bất biến thống kê) |
| 2 | Tham số sai |
| 3 | Không đọc được file input |
| 4 | Không ghi được kết quả |
| 5 | Không đủ bộ nhớ |

Thử một ca lỗi:

```powershell
.\build\logstat.exe --input khong_co.log
```

```powershell
$LASTEXITCODE
```

Lệnh trên in `loi: khong mo duoc file input: khong_co.log`, mã thoát 3.

### 4.5. Giao diện

```powershell
python ui\app.py
```

Cần build `logstat` và `loggen` trước (mục 2). Giao diện dùng tkinter, có sẵn trong Python, không cần cài thêm. Nó không tự phân tích log: nó gọi `loggen.exe` và `logstat.exe` rồi đọc `summary.json` để hiển thị.

Mỗi tab có cột tham số bên trái và vùng kết quả bên phải. Phía trên vùng kết quả là các ô số liệu chính.

- **1. Sinh log:** bấm nút **…** để chọn nơi lưu, đặt các tham số rồi bấm **Sinh log**. Kèm file log là file `<tên>.log.meta.json` chứa đáp án. Các ô số liệu hiện số dòng hợp lệ và số dòng lỗi lấy từ file đáp án. File vừa sinh được chọn sẵn ở tab 2 và tab 3.
- **2. Đọc và thống kê:** chọn file log và thư mục kết quả, chế độ, số luồng, top-k, cửa sổ, rồi bấm **Chạy thống kê**. Kết quả có các tab: Tổng quan, Theo level, Top code/user/session, Cửa sổ thời gian (tối đa 5000 dòng; đầy đủ trong `windows.csv`), Dòng lỗi (theo mã E01–E11), Thời gian các pha, và Đầu ra logstat.
- **3. So sánh tuần tự – song song:**
  - Chọn file log, danh sách số luồng (ví dụ `1 2 4`), số lần đo, số lần khởi động, rồi bấm **Chạy so sánh**.
  - Mỗi lần đo chạy tuần tự trước, rồi lần lượt các cấu hình song song. Mỗi lần chạy là một tiến trình riêng, chỉ ghi `summary.json`. Lấy trung vị của các lần đo.
  - Kết quả gồm: bảng thời gian (trung vị, nhỏ nhất, lớn nhất), speedup S(p) = T_tuần tự / T_p, hiệu suất E(p) = S(p)/p, và hai biểu đồ thời gian và speedup (đường nét đứt là speedup lý tưởng).
  - Cột **Kết quả** kiểm tra mỗi cấu hình song song cho đúng số liệu như tuần tự (so phần `counts`, `topk`, `windows` của `summary.json`).
  - Có thể chọn so **phần tính toán** (phân tích + gộp) hoặc **toàn bộ chương trình**.
  - Số đo này chỉ để minh hoạ; số liệu cho báo cáo dùng `scripts/bench.py` (mục 6).

Kết quả mặc định ghi vào `out\giao_dien\`. File sinh mặc định lưu ở `data\log_tu_giao_dien.log`. Cả hai không được commit.

## 5. Sinh dữ liệu lớn

Các file `.log` lớn không có trong kho. Sinh lại bằng `loggen`. Cùng tham số sẽ ra file giống hệt nhau (SHA-256 ghi trong `data/README.md`).

Sinh toàn bộ bộ D1–D10 (D4 khoảng 1 GB). Script tự bỏ qua file đã có:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\gen_datasets.ps1
```

Hoặc sinh một file:

```powershell
.\build\loggen.exe --out data\synthetic_1e5_uniform_seed42.log --lines 100000 --dist uniform --seed 42
```

Chạy `logstat` trên file lớn:

```powershell
.\build\logstat.exe --input data\synthetic_1e5_uniform_seed42.log --threads 4 --out-dir out\d2
```

So `par` với `seq` trên một file, với nhiều cấu hình luồng/đoạn:

```powershell
python tests\test_parallel.py build\logstat.exe data\synthetic_1e5_uniform_seed42_malformed.log scripts\compare.py
```

## 6. Đo hiệu năng (benchmark)

Nên dùng bản Release, cắm sạc, tắt các chương trình nặng.

1. Ghi cấu hình máy:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\machine_info.ps1
   ```

2. Đo. Lần lặp 0 chỉ để khởi động và không được tính. Mọi lần chạy `par` đều được kiểm tra `output_hash` có trùng với bản `seq` không.

   ```powershell
   python scripts\bench.py --input data\synthetic_1e6_uniform_seed42.log --threads 1 2 4 8 --repeats 5 --tag size=1e6
   ```

3. Tổng hợp và vẽ biểu đồ thời gian, speedup và efficiency:

   ```powershell
   python scripts\plot.py results\raw_<ten_may>.csv
   ```

   Lệnh này tạo `results\agg_<ten_may>.csv` và ảnh trong `results\figures\`. Thêm `--metric t_compute_ms` để chỉ tính phần xử lý, bỏ thời gian ghi file.

Chỉ `results/raw_*.csv`, `results/agg_*.csv`, `results/machine_*.json` và `results/figures/` được đưa vào git. Các thư mục `out/`, `build*/` không được commit.

## 7. Cấu trúc thư mục

```
include/, src/   mã nguồn logstat (parser, stats, topk, windows, output, engine seq/par, cli)
tools/           loggen, omp_check
tests/unit/      kiểm thử đơn vị
tests/data/      file log kiểm thử (sample, t01–t14)
tests/expected/  đáp án từng byte cho từng ca
scripts/         sinh dữ liệu, so sánh, benchmark, vẽ biểu đồ
data/            dữ liệu tổng hợp (chỉ README.md được commit)
```
