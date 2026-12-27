# Nhật ký sử dụng AI — Nguyễn Đức Bình

Dự án `parallel-log-analyzer` được xây dựng bằng C++17 và OpenMP để xử lý, thống kê log hệ thống.

Trong các công việc được liệt kê dưới đây, AI được sử dụng làm nguồn tham khảo. Em chủ động thực hiện phần lớn việc thiết kế, lập trình, tích hợp và hoàn thiện sản phẩm.

## Lịch sử công việc

### 1. Khởi tạo cấu trúc dự án

- **Thời gian:** 04/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Tạo bộ khung ban đầu cho repository và các thư mục, file cần thiết của dự án.
- **Kết quả:** Khởi tạo cấu trúc thư mục và các file nền tảng cho mã nguồn, kiểm thử, script và tài liệu.
- **Vai trò của AI:** Tham khảo và hỗ trợ làm rõ các lựa chọn kỹ thuật.
- **Phần em thực hiện:** Chủ động tổ chức và khởi tạo cấu trúc dự án.
- **Căn cứ trong Git:** `3717a76`.

### 2. Cấu hình chương trình và chia dữ liệu thành chunk

- **Thời gian:** 06/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Xây dựng cấu hình chạy và cơ chế chia dữ liệu đầu vào thành các chunk.
- **Kết quả:** Bổ sung `Config`, khai báo cấu trúc `Chunk` và triển khai logic tạo chunk trong `include/config.hpp`, `include/chunker.hpp`, `src/chunker.cpp`.
- **Vai trò của AI:** Tham khảo hướng tiếp cận và giải đáp vấn đề kỹ thuật.
- **Phần em thực hiện:** Chủ động thiết kế, viết và tích hợp phần triển khai chính.
- **Căn cứ trong Git:** `4a48feb`, `5004a7a`, `baaf2ca`.

### 3. Xây dựng engine xử lý song song

- **Thời gian:** 06/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Cài đặt luồng phân tích log song song bằng OpenMP.
- **Kết quả:** Trong `run_par`, chương trình tạo các chunk từ buffer, mở vùng OpenMP, dùng `omp for schedule(static)` phân phối các lượt xử lý chunk cho các luồng. Mỗi luồng lấy ID OpenMP và cập nhật một `Stats` riêng; sau khi các luồng hoàn tất, các thống kê cục bộ được gộp thành kết quả chung.
- **Vai trò của AI:** Tham khảo cách tiếp cận và hỗ trợ giải đáp vấn đề kỹ thuật.
- **Phần em thực hiện:** Chủ yếu tự thiết kế, viết và tích hợp engine song song.
- **Ghi chú:** Phiên bản ban đầu gộp `Stats` tuần tự sau vùng OpenMP. Cách gộp theo cây song song được bổ sung sau trong quá trình phát triển của Sáng, không ghi nhận là phần triển khai ban đầu của em.
- **Căn cứ trong Git:** `b4120fc`.

### 4. Kết nối CLI và bổ sung đo thời gian

- **Thời gian:** 06/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Cho phép chạy chương trình qua dòng lệnh và theo dõi thời gian các pha xử lý.
- **Kết quả:** Bổ sung phần phân tích tham số CLI, luồng chạy chính và các thành phần timer trong `src/cli.cpp`, `src/main.cpp`, `include/timer.hpp`, `src/timer.cpp`; kết nối khai báo engine trong `include/engine.hpp`.
- **Vai trò của AI:** Tham khảo cách tổ chức và giải đáp vấn đề kỹ thuật.
- **Phần em thực hiện:** Chủ yếu tự viết mã, tích hợp các thành phần và quyết định cách triển khai.
- **Căn cứ trong Git:** `72f9ed2`, `3eb967a` và phần khai báo engine trong `b4120fc`.

### 5. Xây dựng công cụ kiểm tra OpenMP

- **Thời gian:** 06/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Kiểm tra chương trình có được biên dịch với OpenMP và nhóm luồng có hoạt động như cấu hình hay không.
- **Kết quả:** Cập nhật `tools/omp_check.cpp` để kiểm tra số luồng thực tế và trạng thái OpenMP.
- **Vai trò của AI:** Cung cấp tài liệu tham khảo và gợi ý kỹ thuật.
- **Phần em thực hiện:** Tự triển khai và tích hợp công cụ kiểm tra.
- **Căn cứ trong Git:** `910e8ce`.

### 6. Xây dựng công cụ benchmark

- **Thời gian:** 06/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Hỗ trợ thu thập, so sánh và trực quan hóa kết quả đo hiệu năng.
- **Kết quả:** Thêm hoặc cập nhật `scripts/bench.py`, `scripts/compare.py`, `scripts/machine_info.ps1` và `scripts/plot.py`.
- **Vai trò của AI:** Tham khảo phương pháp và gợi ý kỹ thuật.
- **Phần em thực hiện:** Chủ động xây dựng, chỉnh sửa và tích hợp các script.
- **Căn cứ trong Git:** `3508d17`.

### 7. Bổ sung kiểm thử cho chế độ song song

- **Thời gian:** 07/12/2026
- **Người sử dụng:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Kiểm tra hành vi của chương trình khi chạy ở chế độ song song.
- **Kết quả:** Thêm `tests/test_parallel.py`.
- **Vai trò của AI:** Tham khảo hướng kiểm thử.
- **Phần em thực hiện:** Tự viết và tích hợp bộ kiểm thử vào nhánh.
- **Căn cứ trong Git:** `0f08e53`.

### 8. Điều chỉnh cấu hình MinGW/OpenMP trên Windows

- **Thời gian:**  15/12/2026
- **Người thực hiện:** Nguyễn Đức Bình
- **Công cụ:** AI assistant sử dụng Copilot SDK trong VS Code.
- **Mục đích:** Điều chỉnh cấu hình liên kết runtime GCC/C++ và OpenMP trên Windows, đồng thời cập nhật hướng dẫn build.
- **Kết quả:** Điều chỉnh `CMakeLists.txt` để liên kết tĩnh runtime GCC/C++ trong khi OpenMP sử dụng import library; cập nhật `README.md` để nêu rõ chương trình cần DLL OpenMP của toolchain khi chạy.
- **Vai trò của AI:** Gợi ý hướng xử lý; em xem xét, điều chỉnh cho phù hợp với môi trường và đưa thay đổi vào dự án.
