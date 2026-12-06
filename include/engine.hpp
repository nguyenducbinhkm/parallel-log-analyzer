#pragma once

namespace logstat
{
    struct Buffer;
    struct Config;
    struct PhaseTimes;
    struct Stats;

    // cấu hình cho 2 chương trình tuần tự và song song
    Stats run_seq(const Buffer &, const Config &, PhaseTimes &);
    Stats run_par(const Buffer &, const Config &, PhaseTimes &);
}