// loggen — chuong trinh sinh log tong hop (tai lieu 06 §4). Phan sinh nam o loggen_core.cpp.
//   loggen --out data/x.log [--lines N | --size-mb M] [--seed S] [...]
// Ma thoat: 0 thanh cong, 2 loi tham so, 4 khong ghi duoc file.
#include <cstdio>
#include <fstream>
#include <string>

#include "loggen_core.hpp"

int main(int argc, char** argv) {
    loggen::GenParams p;
    std::string err;
    if (!loggen::parse_args(argc, argv, p, err)) {
        std::fprintf(stderr, "loi: %s\n", err.c_str());
        std::fprintf(stderr, "cach dung: loggen --out <file> [--lines N | --size-mb M] [--seed S] [--dist uniform|zipf] ...\n");
        return 2;
    }
    std::string cmd = "loggen";
    for (int i = 1; i < argc; ++i) cmd += std::string(" ") + argv[i];

    std::ofstream out(p.out, std::ios::binary | std::ios::trunc);   // nhi phan: giu dung LF/CRLF
    if (!out) {
        std::fprintf(stderr, "loi: khong ghi duoc file: %s\n", p.out.c_str());
        return 4;
    }
    const loggen::GenResult r = loggen::generate(p, out);
    out.close();
    if (!out) {
        std::fprintf(stderr, "loi: khong ghi duoc file: %s\n", p.out.c_str());
        return 4;
    }
    std::ofstream meta(p.meta, std::ios::binary | std::ios::trunc);
    meta << loggen::meta_json(p, r, cmd);
    if (!meta) {
        std::fprintf(stderr, "loi: khong ghi duoc file: %s\n", p.meta.c_str());
        return 4;
    }
    std::printf("da sinh %s: %llu dong vat ly, %llu byte (hop le %llu, loi %llu, trong %llu)\n",
                p.out.c_str(), static_cast<unsigned long long>(r.physical_lines),
                static_cast<unsigned long long>(r.bytes), static_cast<unsigned long long>(r.valid_events),
                static_cast<unsigned long long>(r.malformed_lines), static_cast<unsigned long long>(r.blank_lines));
    return 0;
}
