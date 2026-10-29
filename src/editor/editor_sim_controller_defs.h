#ifndef EDITOR_EDITOR_SIM_CONTROLLER_DEFS_H
#define EDITOR_EDITOR_SIM_CONTROLLER_DEFS_H

#include <stdbool.h>
#include <stdint.h>

#define SIM_TOTAL_TIME_SCALES 6U
#define SIM_DEFAULT_TIME_SCALE_IDX 3U
#define SIM_FIXED_DELTA_SEC 0.01666667f
#define SIM_DEFAULT_MULTIPLIER 1.0f

#define SIM_MULT_0_1X 0.10f
#define SIM_MULT_0_25X 0.25f
#define SIM_MULT_0_5X 0.50f
#define SIM_MULT_1_0X 1.00f
#define SIM_MULT_2_0X 2.00f
#define SIM_MULT_4_0X 4.00f

#define SIM_LABEL_0_1X "0.10x"
#define SIM_LABEL_0_25X "0.25x"
#define SIM_LABEL_0_5X "0.50x"
#define SIM_LABEL_1_0X "1.00x"
#define SIM_LABEL_2_0X "2.00x"
#define SIM_LABEL_4_0X "4.00x"

#define SIM_ZERO_U32 ((uint32_t)0U)
#define SIM_ONE_U32 ((uint32_t)1U)
#define SIM_ZERO_F32 0.0f

#endif
