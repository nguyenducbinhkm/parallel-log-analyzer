#include "timer.hpp"
#include <chrono>

namespace logstat
{
    double now_seconds() noexcept
    {
        using clock = std::chrono::steady_clock;
        return std::chrono::duration<double>(
                   clock::now().time_since_epoch())
            .count();
    }

    ScopedTimer::ScopedTimer(double &destination) noexcept
        : destination_(destination), start_(now_seconds()) {}

    ScopedTimer::~ScopedTimer()
    {
        destination_ += now_seconds() - start_;
    }
}