#pragma once
#include "defines.h"

class Clock {
    f64 start_time;
    f64 elapsed;

   public:
    Clock();

    // Updates the provided clock. Should be called just before checking elapsed time.
    // Has no effect on non-started clocks.
    f64 update();

    // Starts the provided clock. Resets elapsed time.
    void start();

    // Stops the provided clock. Does not reset elapsed time.
    void stop();
};