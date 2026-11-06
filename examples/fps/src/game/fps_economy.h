#ifndef GAME_FPS_ECONOMY_H
#define GAME_FPS_ECONOMY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_economy_defs.h"

ENGINE_NODISCARD uint32_t fps_economy_calculate_kill_reward(
    uint32_t monster_kind,
    uint32_t max_health,
    bool is_headshot,
    bool is_backstab);

ENGINE_NODISCARD EngineResult fps_economy_award_cash(
    uint32_t *cash_balance,
    uint32_t reward);

ENGINE_NODISCARD EngineResult fps_economy_spend_cash(
    uint32_t *cash_balance,
    uint32_t cost);

#endif
