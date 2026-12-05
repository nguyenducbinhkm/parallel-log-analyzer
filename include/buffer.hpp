// buffer.hpp — noi dung file log trong bo nho (tai lieu 09 §3.2, 10 §4.1).
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace logstat {

// Toan bo file doc mot lan vao mot vung nho lien tuc.
// - base = 3 neu file bat dau bang BOM UTF-8 (EF BB BF), nguoc lai 0 (06 §2.4).
//   Du lieu can xu ly la [base, size()).
// - Chi doc sau khi tao xong -> nhieu luong doc chung khong can khoa.
// - Khong cho sao chep (tranh vo tinh nhan doi file lon, va tranh string_view tro nham
//   ban sao). Cho phep di chuyen: di chuyen vector giu nguyen vung nho, nen cac
//   string_view da tao van hop le.
class Buffer {
public:
    Buffer() = default;
    explicit Buffer(std::vector<char> bytes);

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer&&) noexcept = default;

    std::size_t size() const noexcept { return bytes_.size(); }
    std::size_t base() const noexcept { return base_; }

    // Toan bo buffer (ke ca BOM) — offset trong canh bao tinh theo view nay (06 §2.6).
    std::string_view view() const noexcept {
        return std::string_view(bytes_.data(), bytes_.size());
    }

private:
    std::vector<char> bytes_;
    std::size_t base_ = 0;
};

// Loi mo/doc file input -> chuong trinh chinh doi thanh exit code 3 (06 §3.4).
class InputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Doc toan bo file o che do nhi phan. Nem InputError neu khong mo/doc du duoc;
// thieu bo nho thi std::bad_alloc lan ra ngoai (exit code 5).
Buffer read_file(const std::string& path);

}  // namespace logstat
