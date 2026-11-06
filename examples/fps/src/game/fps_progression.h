#ifndef GAME_FPS_PROGRESSION_H
#define GAME_FPS_PROGRESSION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_encounter.h"
#include "game/fps_objective.h"
#include "game/fps_progression_defs.h"
#include "game/fps_tutorial.h"
#include "memory/allocator.h"

typedef struct FpsMissionSummary {
    float elapsed_seconds;
    uint32_t total_kills;
    uint32_t shots_fired;
    uint32_t shots_hit;
    float accuracy_pct;
    float damage_taken;
    uint32_t health_packs_used;
    uint32_t throwables_used;
    bool is_victory;
} FpsMissionSummary;

typedef struct FpsProgression {
    Allocator *allocator;
    uint32_t current_section;
    uint32_t highest_section;
    uint32_t last_checkpoint_id;
    bool power_restored;
    bool security_keycard_acquired;
    bool blast_doors_unlocked;
    FpsObjectiveManager objectives;
    FpsTutorialState tutorials;
    FpsMissionSummary summary;
} FpsProgression;

ENGINE_NODISCARD EngineResult fps_progression_init(
    FpsProgression *prog,
    Allocator *allocator);

ENGINE_NODISCARD EngineResult fps_progression_cleanup(
    FpsProgression *prog);

ENGINE_NODISCARD EngineResult fps_progression_advance_section(
    FpsProgression *prog,
    uint32_t new_section);

ENGINE_NODISCARD EngineResult fps_progression_register_checkpoint(
    FpsProgression *prog,
    uint32_t checkpoint_id);

ENGINE_NODISCARD EngineResult fps_progression_record_shot(
    FpsProgression *prog,
    bool is_hit);

ENGINE_NODISCARD EngineResult fps_progression_record_damage_taken(
    FpsProgression *prog,
    float damage);

ENGINE_NODISCARD EngineResult fps_progression_record_resource_used(
    FpsProgression *prog,
    bool is_health_pack);

ENGINE_NODISCARD EngineResult fps_progression_complete_mission(
    FpsProgression *prog,
    float elapsed_time,
    bool victory);

ENGINE_NODISCARD const FpsMissionSummary *fps_progression_get_summary(
    const FpsProgression *prog);

#endif
