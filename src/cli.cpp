#include "config.hpp"
#include <charconv>
#include <string_view>

namespace logstat
{
    namespace
    {
        template <class T>
        bool parse_number(std::string_view text, T &value)
        {
            T parsed{};
            const auto result =
                std::from_chars(text.data(), text.data() + text.size(), parsed);

            if (result.ec != std::errc{} ||
                result.ptr != text.data() + text.size())
            {
                return false;
            }

            value = parsed;
            return true;
        }
    }

    bool parse_args(int argc, char *argv[], Config &config, std::string &error)
    {
        for (int i = 1; i < argc; ++i)
        {
            const std::string_view arg(argv[i]);

            if (arg == "--quiet")
            {
                config.quiet = true;
                continue;
            }

            if (i + 1 >= argc)
            {
                error = "thieu gia tri cho " + std::string(arg);
                return false;
            }
            const std::string_view value(argv[++i]);

            if (arg == "--input")
            {
                config.input_path = value;
            }
            else if (arg == "--output-dir")
            {
                config.output_dir = value;
            }
            else if (arg == "--mode")
            {
                if (value == "seq")
                    config.mode = Mode::sequential;
                else if (value == "par")
                    config.mode = Mode::parallel;
                else
                {
                    error = "--mode chi nhan seq hoac par";
                    return false;
                }
            }
            else if (arg == "--threads")
            {
                if (!parse_number(value, config.threads) || config.threads < 1)
                {
                    error = "--threads phai la so nguyen duong";
                    return false;
                }
            }
            else if (arg == "--top-k")
            {
                if (!parse_number(value, config.top_k))
                {
                    error = "--top-k khong hop le";
                    return false;
                }
            }
            else if (arg == "--window-ms")
            {
                if (!parse_number(value, config.window_ms) ||
                    config.window_ms < 1)
                {
                    error = "--window-ms phai la so nguyen duong";
                    return false;
                }
            }
            else
            {
                error = "tham so khong hop le: " + std::string(arg);
                return false;
            }
        }

        if (config.input_path.empty())
        {
            error = "bat buoc co --input";
            return false;
        }
        return true;
    }
}