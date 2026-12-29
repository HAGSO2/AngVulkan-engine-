#include "clock.h"

#include "platform/platform.h"

Clock::Clock(): start_time{0}, elapsed{0}{};

f64 Clock::update() {
    if (start_time != 0) {
        elapsed = platform_get_absolute_time() - start_time;
        return elapsed;
    }
    return 0;
}

void Clock::start() {
    start_time = platform_get_absolute_time();
    elapsed = 0;
}

void Clock::stop() {
    start_time = 0;
}