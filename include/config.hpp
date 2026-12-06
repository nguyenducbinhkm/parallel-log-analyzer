#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace logstat
{
    enum class Mode
    {
        sequential,
        parallel
    };

    struct Config
    {
        std::filesystem::path input_path;
        std::filesystem::path output_dir = "results/run";
        Mode mode = Mode::sequential;
        int threads = 0;
        std::size_t top_k = 10;
        std::int64_t window_ms = 60'000;
        bool quiet = false;
    };

    bool parse_args(int argc, char *argv[], Config &config, std::string &error);
}