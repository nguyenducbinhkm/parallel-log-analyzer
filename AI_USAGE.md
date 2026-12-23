# AI_USAGE — Nhật ký sử dụng AI trong giai đoạn cài đặt

Dự án **parallel-log-analyzer** dùng C++17 và OpenMP để xử lý, thống kê log hệ thống.

## Lịch sử

### 1
- Thời gian: 04/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Cấu hình CMake, Git và OpenMP cho dự án.
- Prompt hoặc tóm tắt prompt: Thiết lập môi trường biên dịch và bộ kiểm thử ban đầu .
- Kết quả: AI cấu hình CMake cho C++17 và OpenMP, viết chương trình `omp_check`, tạo bộ kiểm thử và bổ sung cấu hình Git.
- Phần đã sử dụng: Cấu hình build, các quy tắc Git, `omp_check` và bộ kiểm thử. File `test_smoke.cpp` chỉ dùng để chạy thử.
- Chỉnh sửa của nhóm: Sáng đã thêm `!tests/data/*.log` vào `.gitignore` và hai dòng `-text` vào `.gitattributes` trước khi dùng AI. Nhờ vậy, Git theo dõi các file log mẫu và giữ nguyên ký tự xuống dòng.
- Kiểm chứng: Bản Release và Debug đều biên dịch không có cảnh báo. OpenMP chạy đúng với 1, 2, 4 và 8 luồng. CTest đạt 100%.

### 2
- Thời gian: 05/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Dùng chung phần thống kê cho hai chế độ chạy.
- Prompt hoặc tóm tắt prompt: Tách việc đếm và gộp kết quả để từng luồng có thể xử lý riêng.
- Kết quả: AI viết Stats, process_buffer và merge_stats.
- Phần đã sử dụng: Các bộ đếm trong Stats và hai hàm xử lý, gộp dữ liệu.
- Chỉnh sửa của nhóm: Nhóm viết lại chú thích trong `stats.cpp` để nêu rõ tổng theo mã phải bằng tổng theo mức độ trong từng khoảng thời gian. Cách đếm và gộp dữ liệu không đổi.
- Kiểm chứng: Đạt 31/31 ca. Các số đếm trên sample.log khớp đáp án.

### 3
- Thời gian: 05/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Xếp hạng top-k và thống kê theo thời gian.
- Prompt hoặc tóm tắt prompt: Lấy k mục xuất hiện nhiều nhất và gom log theo từng khoảng thời gian.
- Kết quả: AI dùng partial_sort, ưu tiên khóa nhỏ hơn khi hai mục có cùng số lượt.
- Phần đã sử dụng: Hàm chọn top-k và phần thống kê theo khoảng thời gian.
- Chỉnh sửa của nhóm: Không thay đổi cách xếp hạng top-k hay chia khoảng thời gian.
- Kiểm chứng: Đạt 42/42 ca, gồm cả cách nhóm theo mã và theo mức độ.

### 4
- Thời gian: 05/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Chạy bản tuần tự từ đầu đến cuối.
- Prompt hoặc tóm tắt prompt: Nối phần đọc log, thống kê và xuất kết quả.
- Kết quả: AI viết run_seq và chương trình chạy thử.
- Phần đã sử dụng: Hàm `run_seq` và các ca kiểm thử.
- Chỉnh sửa của nhóm: Không sửa hàm `run_seq`. File `tam_seq_driver.cpp` chỉ dùng để chạy thử nên không đưa vào bản chính.
- Kiểm chứng: Đạt 60/60 ca. Cả 9 file CSV của sample.log khớp từng byte với đáp án.

### 5
- Thời gian: 05/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Kiểm tra các trường hợp biên.
- Prompt hoặc tóm tắt prompt: Chuẩn bị dữ liệu và đáp án cho T01–T14.
- Kết quả: AI tạo 14 file log và 15 bộ đáp án. Riêng T07 chạy với k = 1 và k = 100.
- Phần đã sử dụng: Các file log mẫu và bộ đáp án từ T01 đến T14.
- Chỉnh sửa của nhóm: Không thay đổi dữ liệu đầu vào hay đáp án của các ca T01–T14.
- Kiểm chứng: Đạt 78/78 ca kiểm thử.

### 6
- Thời gian: 05/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Sinh dữ liệu để đo hiệu năng.
- Prompt hoặc tóm tắt prompt: Tạo log theo phân phối đều và Zipf, cho phép đặt seed.
- Kết quả: AI viết loggen và script sinh các bộ dữ liệu.
- Phần đã sử dụng: Công cụ loggen và script tạo dữ liệu đo hiệu năng.
- Chỉnh sửa của nhóm: Nhóm rút gọn phần hướng dẫn ở đầu `gen_datasets.ps1`. Các tham số sinh dữ liệu vẫn giữ nguyên.
- Kiểm chứng: Đạt 91/91 ca. Hai lần chạy cùng tham số cho file có cùng SHA-256.

### 7
- Thời gian: 07/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Sửa lỗi sau khi gộp mã của Bình.
- Prompt hoặc tóm tắt prompt: Rà lại chương trình sau lần merge 930c6cf.
- Kết quả: AI sửa các lời gọi hàm chưa khớp và cách chia dữ liệu cho các luồng khi file có BOM.
- Phần đã sử dụng: Các bản sửa lỗi gọi hàm và chia đoạn log có BOM.
- Chỉnh sửa của nhóm: Chưa ghi nhận chỉnh sửa riêng sau khi AI sửa lỗi.
- Kiểm chứng: Trước khi sửa, cả 208 ca có BOM đều lệch. Sau khi sửa, 105/105 ca đạt và 8 cấu hình song song cho kết quả giống bản tuần tự.

### 8
- Thời gian: 07/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Chạy chương trình từ giao diện.
- Prompt hoặc tóm tắt prompt: Cho phép chọn file, sinh log và xem kết quả ngay trên ứng dụng.
- Kết quả: AI viết ui/app.py để gọi loggen và logstat.
- Phần đã sử dụng: Phần chọn file, sinh log và xem kết quả trên giao diện.
- Chỉnh sửa của nhóm: Chưa ghi nhận chỉnh sửa riêng của nhóm trên giao diện.
- Kiểm chứng: Với 5.000 dòng, bản tuần tự và bản 4 luồng cùng đếm được 4.753 dòng hợp lệ và 247 dòng lỗi.

### 9
- Thời gian: 07/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Sửa lỗi 3221225785 trên Windows.
- Prompt hoặc tóm tắt prompt: Tìm nguyên nhân logstat thoát khi bấm “Chạy thống kê”.
- Kết quả: AI phát hiện Windows nạp nhầm DLL và sửa cấu hình liên kết khi biên dịch.
- Phần đã sử dụng: Cấu hình liên kết tĩnh trong CMakeLists.txt để tránh nạp nhầm DLL.
- Chỉnh sửa của nhóm: Không chỉnh sửa.
- Kiểm chứng: Kiểm tra bằng ldd cho thấy bản Release chỉ còn phụ thuộc DLL của Windows.

### 10
- Thời gian: 11/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: So sánh hai chế độ chạy trên giao diện.
- Prompt hoặc tóm tắt prompt: Thêm mục so sánh thời gian chạy tuần tự và song song.
- Kết quả: AI sắp xếp lại giao diện và thêm tab so sánh theo số luồng.
- Phần đã sử dụng: Bố cục giao diện và bảng so sánh thời gian chạy theo số luồng.
- Chỉnh sửa của nhóm: Sau khi đổi thuật toán, phần nhận xét trên giao diện đã được sửa. Thay vì báo bước gộp chạy tuần tự, giao diện giải thích vì sao vòng cuối chỉ còn một cặp để gộp.
- Kiểm chứng: Thử với 200.000 dòng. Số dòng hợp lệ và dòng lỗi đều khớp dữ liệu sinh ra.

### 11
- Thời gian: 15/12/2026
- Người sử dụng: Sáng
- Công cụ/mô hình: Claude Code – Claude Opus 5.5
- Mục đích: Gộp kết quả song song theo cây.
- Prompt hoặc tóm tắt prompt: Thay bước gộp trên luồng chính bằng cách gộp từng cặp.
- Kết quả: AI sửa engine_par.cpp để các cặp được gộp đồng thời, với bước nhảy tăng gấp đôi sau mỗi vòng.
- Phần đã sử dụng: Phần gộp từng cặp kết quả bằng OpenMP.
- Chỉnh sửa của nhóm: không chỉnh sửa gì.
- Kiểm chứng: Đạt 105/105 ca. Kết quả từ 1 đến 8 luồng đều khớp bản tuần tự. Lần đo đầu dao động nhiều do máy thiếu RAM.
