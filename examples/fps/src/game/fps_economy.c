#include "game/fps_economy.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"

uint32_t fps_economy_calculate_kill_reward(
    uint32_t monster_kind,
    uint32_t max_health,
    bool is_headshot,
    bool is_backstab)
{
    uint32_t base = FPS_ECONOMY_REWARD_DEFAULT;
    if (monster_kind == FPS_MONSTER_ZOMBIE) {
        base = FPS_ECONOMY_REWARD_ZOMBIE;
    } else if (monster_kind == FPS_MONSTER_CRAWLER) {
        base = FPS_ECONOMY_REWARD_CRAWLER;
    } else if (monster_kind == FPS_MONSTER_MUTANT) {
        base = FPS_ECONOMY_REWARD_MUTANT;
    } else if (monster_kind == FPS_MONSTER_BRUTE) {
        base = FPS_ECONOMY_REWARD_BRUTE;
    } else if (monster_kind == FPS_MONSTER_TANK) {
        base = FPS_ECONOMY_REWARD_TANK;
    } else if (monster_kind == FPS_MONSTER_GOLEM) {
        base = FPS_ECONOMY_REWARD_GOLEM;
    }

    uint32_t hp_bonus = max_health / FPS_ECONOMY_HP_DIVISOR;
    if (hp_bonus > FPS_ECONOMY_MAX_HP_BONUS) {
        hp_bonus = FPS_ECONOMY_MAX_HP_BONUS;
    }

    uint32_t total = base + hp_bonus;
    if (is_headshot) {
        total += FPS_ECONOMY_HEADSHOT_BONUS;
    }
    if (is_backstab) {
        total += FPS_ECONOMY_BACKSTAB_BONUS;
    }
    return total;
}

EngineResult fps_economy_award_cash(
    uint32_t *cash_balance,
    uint32_t reward)
{
    if (cash_balance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t current = *cash_balance;
    if (current > FPS_ECONOMY_MAX_CASH - reward) {
        *cash_balance = FPS_ECONOMY_MAX_CASH;
    } else {
        *cash_balance = current + reward;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_economy_spend_cash(
    uint32_t *cash_balance,
    uint32_t cost)
{
    if (cash_balance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (*cash_balance < cost) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    *cash_balance -= cost;
    return ENGINE_RESULT_OK;
}
