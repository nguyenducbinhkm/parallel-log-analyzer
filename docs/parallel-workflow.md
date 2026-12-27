# Luồng xử lý song song

Tài liệu này mô tả cách chương trình phân tích file log ở chế độ song song (`--mode par`), tập trung vào `run_par`, cách chia chunk, phân phối công việc bằng OpenMP và gộp thống kê.

## 1. Luồng tổng thể của chương trình

```text
Nhận và kiểm tra tham số dòng lệnh
              ↓
Đọc toàn bộ file log vào bộ nhớ
              ↓
Chọn chế độ seq hoặc par
              ↓
Phân tích từng dòng và cập nhật thống kê
              ↓
Kiểm tra các bất biến của kết quả
              ↓
Tạo top-k và thống kê cửa sổ thời gian
              ↓
Ghi CSV/JSON và in báo cáo
```

Trong `main.cpp`, chương trình đọc file trước khi gọi `run_par`. Vì vậy, bước đọc file hiện là tuần tự; phần song song chính là phân tích và thống kê các dòng đã nằm trong bộ nhớ.

## 2. Vai trò của `run_par`

Hàm `run_par` trong [`src/engine_par.cpp`](../src/engine_par.cpp) điều phối toàn bộ phần xử lý song song:

1. Tạo một view đến buffer đầu vào, không sao chép nội dung file.
2. Xác định số luồng yêu cầu và số chunk mục tiêu.
3. Chia buffer thành các chunk không cắt ngang dòng.
4. Khởi tạo một `Stats` độc lập cho mỗi luồng OpenMP.
5. Phân phối các chunk cho luồng bằng `omp for`.
6. Chờ toàn bộ luồng xử lý xong.
7. Gộp thống kê cục bộ thành kết quả chung và trả về.

Hàm không trực tiếp mở file hoặc ghi CSV/JSON. Các phần đó thuộc luồng chính trong `main.cpp`.

## 3. Phân tích từng giai đoạn trong `run_par`

### 3.1. Truy cập dữ liệu đầu vào

```cpp
const std::string_view bytes = buffer.view();
```

`bytes` là một `string_view` trỏ đến vùng nhớ của `Buffer`; nó không tạo bản sao của file. Các luồng cùng đọc vùng dữ liệu này, nhưng không sửa nội dung.

`Buffer` có thể chứa UTF-8 BOM ở đầu file. `buffer.base()` bằng `3` nếu có BOM và bằng `0` nếu không có. Khi chia chunk, chương trình bắt đầu từ `base` để BOM không bị xem là nội dung dòng đầu tiên.

### 3.2. Xác định số luồng

```cpp
const int requested =
    config.threads > 0 ? config.threads : omp_get_max_threads();
```

- Nếu có `--threads N`, chương trình yêu cầu OpenMP tạo `N` luồng.
- Nếu không chỉ định, chương trình dùng `omp_get_max_threads()`.
- Nếu số luồng yêu cầu nhỏ hơn `1`, hàm ném lỗi thay vì tiếp tục.

`requested` là số luồng yêu cầu, không đảm bảo bằng số luồng OpenMP thực sự tạo. Số thực tế được lấy bằng `omp_get_num_threads()` và lưu vào `info.threads_used`.

### 3.3. Tính số chunk mục tiêu

```cpp
const std::size_t data_bytes = buffer.size() - buffer.base();
const std::size_t desired = config.chunk_bytes > 0
    ? chunks_for_bytes(data_bytes, config.chunk_bytes)
    : requested * config.chunks_per_thread;
```

Có hai cách xác định số chunk mục tiêu:

| Cấu hình | Số chunk mục tiêu |
|---|---|
| Có `--chunk-bytes B` | Làm tròn lên `data_bytes / B` |
| Không có `--chunk-bytes` | `threads × chunks-per-thread` |

Mặc định `chunks_per_thread = 1`, nên số chunk mục tiêu thường bằng số luồng yêu cầu. Số chunk thực tế có thể nhỏ hơn mục tiêu vì ranh giới chunk được điều chỉnh để không cắt giữa một dòng.

### 3.4. Chia buffer thành chunk theo ranh giới dòng

```cpp
const std::vector<Chunk> chunks =
    make_chunks(bytes, buffer.base(), desired);
info.chunks = chunks.size();
```

Việc chia được thực hiện trong [`src/chunker.cpp`](../src/chunker.cpp). Mỗi `Chunk` là một khoảng byte dạng `[begin, end)`:

- Các chunk liền kề nhau, không chồng lấn và phủ toàn bộ phần dữ liệu cần xử lý.
- Mỗi chunk bắt đầu tại đầu một dòng.
- Các ranh giới dự kiến được đặt gần đều nhau theo byte, sau đó dịch đến sau ký tự xuống dòng `\n`.
- Do phải dịch ranh giới theo dòng, số chunk thực tế có thể ít hơn số yêu cầu.

Việc chia gần đều theo byte không đảm bảo mỗi chunk có số dòng hoặc thời gian xử lý bằng nhau. Dòng dài hoặc dữ liệu có chi phí phân tích không đồng đều có thể làm một chunk mất nhiều thời gian hơn.

### 3.5. Cấp vùng thống kê riêng cho từng luồng

```cpp
std::vector<std::unique_ptr<Stats>> locals(requested);
```

`locals` có một vị trí cho mỗi luồng được yêu cầu. Khi vào vùng song song, mỗi luồng lấy ID của mình và tạo `Stats` riêng:

```cpp
const auto tid = static_cast<std::size_t>(omp_get_thread_num());
locals[tid] = std::make_unique<Stats>(max_warnings);
Stats& local = *locals[tid];
```

Mọi chunk mà luồng đó xử lý đều cập nhật vào `local` của luồng đó. Các luồng không cùng ghi vào một `Stats`, vì vậy vòng lặp đếm không cần khóa mutex quanh từng bộ đếm.

Nếu OpenMP tạo ít luồng hơn yêu cầu, các vị trí không được dùng trong `locals` vẫn rỗng và sẽ được bỏ qua khi gộp.

### 3.6. Ghi nhận số luồng OpenMP thực tế

```cpp
#pragma omp single
team = omp_get_num_threads();
```

`single` chỉ cho một luồng thực hiện thao tác này, để ghi số thành viên thực tế của nhóm vào `team`. Sau vùng song song, giá trị được trả qua `info.threads_used`.

### 3.7. Phân phối và xử lý chunk

```cpp
#pragma omp for schedule(static)
for (std::ptrdiff_t i = 0; i < n; ++i) {
    const Chunk& c = chunks[static_cast<std::size_t>(i)];
    process_buffer(bytes, c.begin, c.end, window_ms, local);
}
```

OpenMP phân phối các chỉ số chunk trong vòng lặp cho nhóm luồng:

- Một chunk chỉ được một luồng xử lý.
- Một luồng có thể xử lý nhiều chunk.
- Nếu số chunk ít hơn số luồng, một số luồng có thể không nhận chunk nào.
- `schedule(static)` dùng lịch phân phối tĩnh, không lấy thêm chunk theo kiểu động trong lúc chạy.

`default(none)` trong chỉ thị `parallel` yêu cầu khai báo rõ biến nào được chia sẻ. Điều này giúp kiểm soát cách các biến được truy cập giữa các luồng.

### 3.8. Công việc trên mỗi dòng

Mỗi chunk được đưa vào `process_buffer` trong [`src/stats.cpp`](../src/stats.cpp). Hàm này duyệt từng dòng và:

1. Tăng số dòng vật lý.
2. Nếu dòng trống, tăng số dòng trống và chuyển sang dòng kế.
3. Nếu không trống, gọi `parse_line` để kiểm tra định dạng và đọc event.
4. Nếu dòng sai định dạng, tăng bộ đếm lỗi và mã lỗi tương ứng; lưu cảnh báo nếu còn trong giới hạn.
5. Nếu event hợp lệ, cập nhật bộ đếm theo level, code, user, session và cửa sổ thời gian; đồng thời cập nhật timestamp nhỏ nhất/lớn nhất.

Các bảng đếm ở bước này thuộc `Stats` cục bộ của luồng đang xử lý chunk.

### 3.9. Chờ các luồng hoàn tất

Vòng `omp for` không dùng `nowait`, và khi ra khỏi vùng `parallel` có đồng bộ. Vì vậy, trước khi bắt đầu gộp, tất cả luồng đã kết thúc việc xử lý chunk được giao.

### 3.10. Gộp thống kê cục bộ

```cpp
Stats result(max_warnings);
for (const auto& local : locals) {
    if (local) merge_stats(result, *local);
}
```

`merge_stats` trong [`src/stats.cpp`](../src/stats.cpp) gộp từng `Stats` cục bộ vào `result`:

- Cộng số dòng, event hợp lệ, dòng lỗi và các bộ đếm theo level.
- Cộng các bảng đếm theo code, user và session.
- Cộng các thống kê theo cửa sổ thời gian.
- Chọn timestamp nhỏ nhất và lớn nhất.
- Gộp cảnh báo, giữ tối đa số cảnh báo có offset nhỏ nhất theo `--max-warnings`.

Giai đoạn gộp hiện chạy tuần tự sau vùng OpenMP. Cuối cùng, `run_par` trả `result` cho `main.cpp`.

## 4. Sơ đồ phối hợp giữa các luồng

```text
Buffer đầu vào (chỉ đọc)
       │
       ├── Chia thành các chunk theo ranh giới dòng
       │
       └── OpenMP schedule(static) phân phối chỉ số chunk
                 │
        ┌────────┼────────┐
        ▼        ▼        ▼
      Luồng 0  Luồng 1  Luồng N
      Stats 0  Stats 1  Stats N
        │        │        │
        └────────┼────────┘
                 │
       Chờ mọi luồng xử lý xong
                 │
       Gộp các Stats tuần tự
                 │
       Trả kết quả chung cho main.cpp
```

## 5. Ví dụ cấu hình chạy

```powershell
.\build\logstat.exe --input data\log_tu_giao_dien.log --mode par --threads 8 --chunks-per-thread 4 --window 1m --out-dir out\par
```

Trong ví dụ này:

- Chương trình yêu cầu 8 luồng.
- Số chunk mục tiêu là `8 × 4 = 32`.
- Chunk được căn theo ranh giới dòng.
- OpenMP phân phối các chunk cho nhóm luồng theo `schedule(static)`.
- Mỗi luồng cập nhật `Stats` riêng.
- Sau khi xử lý xong, các kết quả được gộp rồi mới tạo output.

## 6. Những điểm cần lưu ý về hiệu năng

- **Đọc file là tuần tự:** toàn bộ file được nạp vào RAM trước khi xử lý song song.
- **Chia gần đều theo byte:** không đảm bảo số dòng hoặc thời gian xử lý của mỗi chunk bằng nhau.
- **Số luồng không luôn bằng số chunk:** số chunk nhỏ hơn số luồng có thể để một số luồng nhàn rỗi.
- **Mỗi luồng có bảng thống kê riêng:** giảm tranh chấp khi đếm nhưng tốn thêm bộ nhớ, nhất là khi có nhiều key khác nhau.
- **Gộp kết quả là tuần tự:** bảng thống kê càng lớn thì bước gộp có thể càng đáng kể.
- **Tăng luồng không luôn tăng tốc:** hiệu năng còn phụ thuộc kích thước file, số lõi CPU, bộ nhớ, số key riêng biệt và mức cân bằng giữa các chunk.

## 7. Các file mã nguồn liên quan

- [`src/main.cpp`](../src/main.cpp): đọc input, gọi engine, kiểm tra kết quả và ghi output.
- [`src/io_input.cpp`](../src/io_input.cpp): đọc file vào buffer.
- [`src/engine_par.cpp`](../src/engine_par.cpp): điều phối xử lý song song.
- [`src/chunker.cpp`](../src/chunker.cpp): chia dữ liệu thành chunk theo dòng.
- [`src/stats.cpp`](../src/stats.cpp): xử lý dòng, cập nhật và gộp thống kê.
- [`src/parser.cpp`](../src/parser.cpp): phân tích cú pháp từng dòng log.
