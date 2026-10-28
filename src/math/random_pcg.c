#include "math/random_pcg.h"
#include "core/core_defs.h"

Pcg32 pcg32_default(void)
{
    Pcg32 rng = {PCG32_DEFAULT_STATE, PCG32_DEFAULT_INC};
    return rng;
}

void pcg32_init(Pcg32 *rng, uint64_t init_state, uint64_t init_seq)
{
    if (rng == NULL) {
        return;
    }
    rng->state = U64_ZERO;
    rng->inc = (init_seq << PCG32_INIT_ADVANCE) | PCG32_ONE_ULL;
    uint32_t discard0 = pcg32_next_u32(rng);
    (void)discard0;
    rng->state += init_state;
    uint32_t discard1 = pcg32_next_u32(rng);
    (void)discard1;
}

uint32_t pcg32_next_u32(Pcg32 *rng)
{
    if (rng == NULL) {
        return U32_ZERO;
    }
    uint64_t old_state = rng->state;
    rng->state = old_state * PCG32_MULTIPLIER + rng->inc;
    uint32_t xor_shifted = (uint32_t)(((old_state >> PCG32_ROT_SHIFT) ^ old_state) >> PCG32_XSH_SHIFT);
    uint32_t rot = (uint32_t)(old_state >> PCG32_ROT_OFFSET);
    return (xor_shifted >> rot) | (xor_shifted << ((-rot) & PCG32_ROT_MASK));
}

uint32_t pcg32_next_u32_bounded(Pcg32 *rng, uint32_t bound)
{
    if (rng == NULL || bound <= U32_ZERO) {
        return U32_ZERO;
    }
    uint32_t threshold = (uint32_t)(-((int32_t)bound) % (int32_t)bound);
    for (;;) {
        uint32_t r = pcg32_next_u32(rng);
        if (r >= threshold) {
            return r % bound;
        }
    }
}

float pcg32_next_f32(Pcg32 *rng)
{
    return (float)pcg32_next_u32(rng) * PCG32_FLOAT_SCALE;
}

float pcg32_next_f32_range(Pcg32 *rng, float min_val, float max_val)
{
    float t = pcg32_next_f32(rng);
    return min_val + (max_val - min_val) * t;
}
