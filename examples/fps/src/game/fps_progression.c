#include "game/fps_progression.h"
#include <string.h>

EngineResult fps_progression_init(
    FpsProgression *prog,
    Allocator *allocator)
{
    if (prog == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(prog, (int)FPS_PROG_U32_ZERO, sizeof(FpsProgression));
    prog->allocator = allocator;
    prog->current_section = FPS_SECTION_ENTRANCE;
    prog->highest_section = FPS_SECTION_ENTRANCE;

    EngineResult res = fps_objective_manager_init(&prog->objectives, allocator);
    if (engine_result_is_error(res)) {
        return res;
    }
    return fps_tutorial_init(&prog->tutorials, FPS_PROG_U32_ZERO);
}

EngineResult fps_progression_cleanup(FpsProgression *prog)
{
    if (prog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = fps_objective_manager_cleanup(&prog->objectives);
    if (engine_result_is_error(res)) {
        return res;
    }
    memset(prog, (int)FPS_PROG_U32_ZERO, sizeof(FpsProgression));
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_advance_section(
    FpsProgression *prog,
    uint32_t new_section)
{
    if (prog == NULL || new_section == FPS_PROG_U32_ZERO || new_section > FPS_SECTION_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    prog->current_section = new_section;
    if (new_section > prog->highest_section) {
        prog->highest_section = new_section;
    }
    if (new_section == FPS_SECTION_EVACUATION) {
        prog->blast_doors_unlocked = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_register_checkpoint(
    FpsProgression *prog,
    uint32_t checkpoint_id)
{
    if (prog == NULL || checkpoint_id == FPS_PROG_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    prog->last_checkpoint_id = checkpoint_id;
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_record_shot(
    FpsProgression *prog,
    bool is_hit)
{
    if (prog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    prog->summary.shots_fired += FPS_PROG_U32_ONE;
    if (is_hit) {
        prog->summary.shots_hit += FPS_PROG_U32_ONE;
        prog->summary.total_kills += FPS_PROG_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_record_damage_taken(
    FpsProgression *prog,
    float damage)
{
    if (prog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    prog->summary.damage_taken += damage;
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_record_resource_used(
    FpsProgression *prog,
    bool is_health_pack)
{
    if (prog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (is_health_pack) {
        prog->summary.health_packs_used += FPS_PROG_U32_ONE;
    } else {
        prog->summary.throwables_used += FPS_PROG_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_progression_complete_mission(
    FpsProgression *prog,
    float elapsed_time,
    bool victory)
{
    if (prog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    prog->summary.elapsed_seconds = elapsed_time;
    prog->summary.is_victory = victory;
    if (prog->summary.shots_fired > FPS_PROG_U32_ZERO) {
        float hits = (float)prog->summary.shots_hit;
        float fired = (float)prog->summary.shots_fired;
        prog->summary.accuracy_pct = (hits * FPS_PROG_PCT_BASE) / fired;
    } else {
        prog->summary.accuracy_pct = FPS_PROG_F32_ZERO;
    }
    return ENGINE_RESULT_OK;
}

const FpsMissionSummary *fps_progression_get_summary(const FpsProgression *prog)
{
    if (prog == NULL) {
        return NULL;
    }
    return &prog->summary;
}
