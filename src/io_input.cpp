// io_input.cpp — doc file log vao Buffer (tai lieu 07 §4.2, 10 §4.1).
#include <fstream>
#include <ios>
#include <utility>

#include "buffer.hpp"

namespace logstat {

Buffer::Buffer(std::vector<char> bytes) : bytes_(std::move(bytes)) {
    // BOM UTF-8 chi duoc bo khi nam o byte 0 (06 §2.4).
    if (bytes_.size() >= 3 &&
        static_cast<unsigned char>(bytes_[0]) == 0xEF &&
        static_cast<unsigned char>(bytes_[1]) == 0xBB &&
        static_cast<unsigned char>(bytes_[2]) == 0xBF) {
        base_ = 3;
    }
}

Buffer read_file(const std::string& path) {
    // Che do nhi phan: khong doi \r\n -> \n, kich thuoc doc duoc = kich thuoc file,
    // offset trong buffer = offset byte that trong file.
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("khong mo duoc file input: " + path);
    }

    in.seekg(0, std::ios::end);
    const std::streamoff end = in.tellg();
    if (end < 0) {
        throw InputError("khong xac dinh duoc kich thuoc file input: " + path);
    }
    in.seekg(0, std::ios::beg);

    const auto size = static_cast<std::size_t>(end);
    std::vector<char> bytes(size);          // mot lan cap phat; thieu RAM -> std::bad_alloc
    if (size > 0) {
        in.read(bytes.data(), static_cast<std::streamsize>(size));
        const auto got = static_cast<std::size_t>(in.gcount());
        if (got != size) {
            throw InputError("doc file input khong du: doc " + std::to_string(got) + "/" +
                             std::to_string(size) + " byte: " + path);
        }
    }
    // in tu dong dong khi ra khoi ham (RAII), ke ca khi nem ngoai le.
    return Buffer(std::move(bytes));
}

}  // namespace logstat
