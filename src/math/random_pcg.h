#ifndef MATH_RANDOM_PCG_H
#define MATH_RANDOM_PCG_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "math/math_defs.h"

typedef struct Pcg32 {
    uint64_t state;
    uint64_t inc;
} Pcg32;

ENGINE_NODISCARD Pcg32 pcg32_default(void);

void pcg32_init(Pcg32 *rng, uint64_t init_state, uint64_t init_seq);

ENGINE_NODISCARD uint32_t pcg32_next_u32(Pcg32 *rng);

ENGINE_NODISCARD uint32_t pcg32_next_u32_bounded(Pcg32 *rng, uint32_t bound);

ENGINE_NODISCARD float pcg32_next_f32(Pcg32 *rng);

ENGINE_NODISCARD float pcg32_next_f32_range(Pcg32 *rng, float min_val, float max_val);

#endif
