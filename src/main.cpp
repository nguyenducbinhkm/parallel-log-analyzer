#include "buffer.hpp"
#include "config.hpp"
#include "engine.hpp"
#include "output.hpp" // cần check lại với e sáng
#include "stats.hpp"
#include "timer.hpp"

#include <exception>
#include <iostream>
#include <new>

int main(int argc, char *argv[])
{
    using namespace logstat;

    Config config;
    std::string error;
    if (!parse_args(argc, argv, config, error))
    {
        std::cerr << "loi: " << error << '\n';
        return 2;
    }

    PhaseTimes times;
    const double start = now_seconds();

    try
    {
        Buffer buffer;
        {
            ScopedTimer timer(times.read_seconds);
            buffer = read_file(config.input_path);
        }

        Stats stats = config.mode == Mode::sequential
                          ? run_seq(buffer, config, times)
                          : run_par(buffer, config, times);

        check_invariants(stats);

        {
            ScopedTimer timer(times.output_seconds);
            write_outputs(config, stats, times);
        }

        times.total_seconds = now_seconds() - start;
        if (!config.quiet)
            print_summary(stats, times);
        return 0;
    }
    catch (const std::bad_alloc &)
    {
        std::cerr << "loi: khong du bo nho";
        return 5;
    }
    catch (const std::exception &e)
    {
        std::cerr << "loi: " << e.what() << '\n';
        return 1;
    }
}