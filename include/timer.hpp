#pragma once

namespace logstat {
// Thời gian của từng pha, đơn vị ở đây tính bằng giây.
struct PhaseTimes {
    double read_seconds = 0;
    double parse_count_seconds = 0;
    double merge_seconds = 0;
    double topk_seconds = 0;
    double windows_seconds = 0;
    double output_seconds = 0;
    double total_seconds = 0;
};

double now_seconds() noexcept;

class ScopedTimer {
public:
    explicit ScopedTimer(double& destination) noexcept;
    ~ScopedTimer();

    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    double& destination_;
    double start_;
};
}