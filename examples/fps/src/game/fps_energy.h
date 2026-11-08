#ifndef GAME_FPS_ENERGY_H
#define GAME_FPS_ENERGY_H
#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
typedef struct FpsEnergyTuning {
    float maximum;
    float sprint_drain_per_second;
    float jump_cost;
    float push_drain_per_second;
    float fast_push_drain_per_second;
    float shove_cost;
    float recovery_delay_seconds;
    float idle_recovery_per_second;
    float walk_recovery_per_second;
    float bed_recovery_per_second;
    float bed_settle_seconds;
    float low_threshold;
    float exhausted_enter;
    float exhausted_exit;
    float minimum_walk_multiplier;
    float melee_cost;
    float breath_drain_per_second;
} FpsEnergyTuning;
typedef struct FpsEnergyState {
    float current;
    float recovery_delay_seconds;
    float bed_settle_seconds;
    bool exhausted;
} FpsEnergyState;
ENGINE_NODISCARD EngineResult fps_energy_init(FpsEnergyState *state, const FpsEnergyTuning *tuning);
ENGINE_NODISCARD EngineResult fps_energy_consume(FpsEnergyState *state, const FpsEnergyTuning *tuning, float amount, bool *out_accepted);
ENGINE_NODISCARD EngineResult fps_energy_step(FpsEnergyState *state, const FpsEnergyTuning *tuning, bool sprinting, bool moving, bool resting_on_gurney, float delta_time);
float fps_energy_speed_multiplier(const FpsEnergyState *state, const FpsEnergyTuning *tuning);
bool fps_energy_can_sprint(const FpsEnergyState *state);
#endif
