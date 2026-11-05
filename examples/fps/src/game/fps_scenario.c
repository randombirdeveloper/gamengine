#include "game/fps_scenario.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_gpu_view.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_hud_model.h"
#include "game/fps_monster_spawn.h"
#include "game/fps_player_defs.h"
#include "game/fps_monster_defs.h"

EngineResult fps_scenario_validate(const FpsScenario *scenario)
{
    if (scenario == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (scenario->monster_kind >= FPS_MONSTER_KIND_COUNT || !isfinite(scenario->look_pitch_degrees) ||
        fabsf(scenario->look_pitch_degrees) > FPS_PLAYER_PITCH_MAX) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    const Vec4 vectors[] = {scenario->pose, scenario->target, scenario->timing, scenario->actions};
    for (size_t index = INDEX_FIRST; index < sizeof(vectors) / sizeof(vectors[INDEX_FIRST]); index += INDEX_STEP) {
        Vec4 value = vectors[index];
        if (!isfinite(value.x) || !isfinite(value.y) || !isfinite(value.z) || !isfinite(value.w) ||
            fabsf(value.x) > (float)FPS_SCENARIO_LIMIT || fabsf(value.y) > (float)FPS_SCENARIO_LIMIT ||
            fabsf(value.z) > (float)FPS_SCENARIO_LIMIT || fabsf(value.w) > (float)FPS_SCENARIO_LIMIT) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    Vec4 timing = scenario->timing;
    Vec4 actions = scenario->actions;
    const float integers[] = {timing.y, timing.z, timing.w, actions.x, actions.y, actions.z, actions.w, scenario->target.w};
    for (size_t index = INDEX_FIRST; index < sizeof(integers) / sizeof(integers[INDEX_FIRST]); index += INDEX_STEP) {
        if (integers[index] < FLOAT_ZERO || floorf(integers[index]) != integers[index]) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    if (timing.x <= FLOAT_ZERO || timing.x > FPS_F32_ONE || timing.y < FPS_F32_ONE || timing.z > timing.y || timing.w > timing.y ||
        actions.x >= FPS_WEAPON_COUNT || actions.z >= FPS_WEAPON_COUNT || actions.y > timing.y || actions.w >= FPS_HOSPITAL_DOOR_COUNT ||
        scenario->target.w < FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_scenario_load(Allocator *allocator, VfsContext *vfs, uint32_t variant, FpsScenario *out_scenario)
{
    if (allocator == NULL || vfs == NULL || out_scenario == NULL || variant < FPS_SCENARIO_FIRST_VARIANT ||
        variant > FPS_SCENARIO_LAST_VARIANT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    static const char *const uris[] = FPS_SCENARIO_URIS;
    static const ConfigFieldSchema schema[] = {
        {FPS_SCENARIO_POSE, CONFIG_VALUE_TYPE_VEC4, true, -FPS_SCENARIO_LIMIT, FPS_SCENARIO_LIMIT},
        {FPS_SCENARIO_TARGET, CONFIG_VALUE_TYPE_VEC4, true, -FPS_SCENARIO_LIMIT, FPS_SCENARIO_LIMIT},
        {FPS_SCENARIO_TIMING, CONFIG_VALUE_TYPE_VEC4, true, FLOAT_ZERO, FPS_SCENARIO_LIMIT},
        {FPS_SCENARIO_ACTIONS, CONFIG_VALUE_TYPE_VEC4, true, FLOAT_ZERO, FPS_SCENARIO_LIMIT},
        {FPS_SCENARIO_KIND, CONFIG_VALUE_TYPE_INT64, true, DOUBLE_ZERO, (double)(FPS_MONSTER_KIND_COUNT - U32_ONE)},
        {FPS_SCENARIO_PITCH, CONFIG_VALUE_TYPE_FLOAT64, true, -(double)FPS_PLAYER_PITCH_MAX, (double)FPS_PLAYER_PITCH_MAX},
        {FPS_SCENARIO_TRAINING, CONFIG_VALUE_TYPE_BOOL, true, DOUBLE_ZERO, DOUBLE_ZERO}
    };
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(uris[variant - FPS_SCENARIO_FIRST_VARIANT]), allocator);
    if (status == ENGINE_RESULT_OK) {
        status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST]));
    }
    FpsScenario scenario = {0};
    Vec4 *outputs[] = {&scenario.pose, &scenario.target, &scenario.timing, &scenario.actions};
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(outputs) / sizeof(outputs[INDEX_FIRST]); index += INDEX_STEP) {
        double values[FPS_U32_FOUR] = {0};
        status = config_store_get_tuple(store, string_view_from_cstr(schema[index].key_path), FPS_U32_FOUR, values);
        if (status == ENGINE_RESULT_OK) {
            *outputs[index] = (Vec4){(float)values[U32_ZERO], (float)values[U32_ONE], (float)values[U32_TWO], (float)values[FPS_U32_THREE]};
        }
    }
    int64_t kind = I64_ZERO;
    if (status == ENGINE_RESULT_OK) { status = config_store_get_int64(store, string_view_from_cstr(FPS_SCENARIO_KIND), &kind); }
    double pitch = DOUBLE_ZERO;
    if (status == ENGINE_RESULT_OK) { status = config_store_get_float64(store, string_view_from_cstr(FPS_SCENARIO_PITCH), &pitch); }
    if (status == ENGINE_RESULT_OK) { status = config_store_get_bool(store, string_view_from_cstr(FPS_SCENARIO_TRAINING), &scenario.training_target); }
    if (status == ENGINE_RESULT_OK) { scenario.monster_kind = (uint32_t)kind; scenario.look_pitch_degrees = (float)pitch; status = fps_scenario_validate(&scenario); }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_scenario = scenario; }
    return status;
}

static EngineResult dispatch_scenario_feedback(
    FpsFeedbackStream *stream,
    FpsGpuView *gpu_view,
    const FpsHospital *hospital,
    FpsScenarioResult *result)
{
    for (uint32_t consumer = U32_ZERO; consumer < FPS_FEEDBACK_CONSUMER_COUNT; consumer += U32_ONE) {
        bool available = true;
        while (available) {
            FpsFeedbackEvent event = {0};
            EngineResult status = fps_feedback_next(stream, (FpsFeedbackConsumer)consumer, &event, &available);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (!available) { break; }
            if (consumer == FPS_FEEDBACK_CONSUMER_AUDIO) {
                result->event_hash = (result->event_hash ^ (uint64_t)event.kind) * FPS_SCENARIO_HASH_PRIME;
                result->event_hash = (result->event_hash ^ event.tick ^ event.audio_event ^ event.damage) * FPS_SCENARIO_HASH_PRIME;
                result->event_count += U32_ONE;
                if (event.kind == FPS_FEEDBACK_SHOT) { result->shot_count += U32_ONE; }
                else if (event.kind == FPS_FEEDBACK_DAMAGE) { result->damage_count += U32_ONE; }
                else if (event.kind == FPS_FEEDBACK_IMPACT) { result->impact_count += U32_ONE; }
            } else if (consumer == FPS_FEEDBACK_CONSUMER_VFX && gpu_view != NULL) {
                status = fps_gpu_view_consume_feedback_event(gpu_view, &event, hospital);
                if (status != ENGINE_RESULT_OK) { return status; }
            } else if (consumer == FPS_FEEDBACK_CONSUMER_HUD && gpu_view != NULL) {
                if (event.kind == FPS_FEEDBACK_DAMAGE) {
                    status = fps_gpu_view_consume_hud_event(gpu_view, &event);
                    if (status != ENGINE_RESULT_OK) { return status; }
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_scenario_run(const FpsScenarioContext *context, const FpsScenario *scenario, FpsScenarioResult *out_result)
{
    if (context == NULL || context->game == NULL || context->stream == NULL || out_result == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = fps_scenario_validate(scenario);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsGame *game = context->game;
    status = fps_game_restart(game);
    if (status == ENGINE_RESULT_OK) { status = fps_feedback_reset(context->stream, game->session_generation); }
    if (status == ENGINE_RESULT_OK && context->gpu_view != NULL) { status = fps_gpu_view_reset(context->gpu_view); }
    if (status != ENGINE_RESULT_OK) { return status; }
    game->player.position = vec3_create(scenario->pose.x, scenario->pose.y, scenario->pose.z);
    game->player.yaw_degrees = scenario->pose.w;
    game->player.pitch_degrees = scenario->look_pitch_degrees;
    game->hospital.has_props = false;
    game->hospital.doors[(uint32_t)scenario->actions.w].is_open = false;
    game->monster_count = U32_ONE;
    FpsMonster *monster = &game->monsters[INDEX_FIRST];
    FpsMonsterSpawnRequest spawn = {scenario->monster_kind, vec3_create(scenario->target.x, scenario->target.y, scenario->target.z), FLOAT_ZERO};
    status = fps_monster_spawn(game, monster, &spawn);
    if (status != ENGINE_RESULT_OK) { return status; }
    monster->health = (uint32_t)scenario->target.w;
    if (scenario->training_target) { monster->role = FPS_MONSTER_ROLE_TRAINING; }
    monster->max_health = monster->health;
    monster->move_speed = FLOAT_ZERO;
    monster->damage = U32_ZERO;
    game->weapons.active_slot = (uint32_t)scenario->actions.x;
    game->weapons.slots[game->weapons.active_slot].is_unlocked = true;
    game->weapons.slots[game->weapons.active_slot].current_mag = game->weapons.settings.weapons[game->weapons.active_slot].magazine_capacity;
    uint32_t switch_slot = (uint32_t)scenario->actions.z;
    if (switch_slot < FPS_WEAPON_COUNT) {
        game->weapons.slots[switch_slot].is_unlocked = true;
        game->weapons.slots[switch_slot].current_mag = game->weapons.settings.weapons[switch_slot].magazine_capacity;
    }
    FpsScenarioResult result = {0};
    result.event_hash = FPS_SCENARIO_HASH_BASE;
    for (uint32_t tick = U32_ONE; tick <= (uint32_t)scenario->timing.y; tick += U32_ONE) {
        FpsFeedbackWriter writer = {0};
        bool active = !game->is_paused && !game->is_victory && !game->is_game_over;
        if (active) {
            FpsFeedbackBatch batch = {game->tick + U64_ONE, game->session_generation, FPS_FEEDBACK_MIN_TICK_EVENTS};
            status = fps_feedback_begin(context->stream, &batch, &writer);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
        FpsGameInput input = {0};
        input.switch_slot = tick == (uint32_t)scenario->actions.y ? (uint32_t)scenario->actions.z : game->weapons.active_slot;
        input.fire = tick == (uint32_t)scenario->timing.z;
        input.reload = tick == (uint32_t)scenario->timing.w;
        status = fps_game_update(game, &input, scenario->timing.x, active ? &writer : NULL);
        if (status == ENGINE_RESULT_OK && active) {
            status = dispatch_scenario_feedback(context->stream, context->gpu_view, &game->hospital, &result);
        }
        if (status == ENGINE_RESULT_OK && context->gpu_view != NULL) {
            status = fps_gpu_view_update_effects(context->gpu_view, scenario->timing.x, &game->hospital);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    status = fps_render_snapshot_capture(game, &result.snapshot);
    if (status == ENGINE_RESULT_OK) { *out_result = result; }
    return status;
}
