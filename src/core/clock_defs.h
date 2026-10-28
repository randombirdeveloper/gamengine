#ifndef CORE_CLOCK_DEFS_H
#define CORE_CLOCK_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define CLOCK_TICKS_ZERO ((uint64_t)0ULL)
#define CLOCK_FREQ_ZERO ((uint64_t)0ULL)
#define CLOCK_FREQ_DEFAULT ((uint64_t)1000000000ULL)
#define CLOCK_SECONDS_ZERO (0.0)
#define CLOCK_SECONDS_ONE (1.0)
#define CLOCK_DEFAULT_TIMESTEP_HZ ((uint32_t)60U)
#define CLOCK_DEFAULT_DT_SECONDS (1.0 / 60.0)
#define CLOCK_DEFAULT_MAX_CLAMP_SECONDS (0.1)
#define CLOCK_DEFAULT_TIME_SCALE (1.0)
#define CLOCK_ALPHA_MIN (0.0)
#define CLOCK_ALPHA_MAX (1.0)
#define CLOCK_MAX_STEPS_PER_FRAME ((size_t)8U)
#define CLOCK_TEST_TICK_DELTA ((uint64_t)16666667ULL)

#endif
