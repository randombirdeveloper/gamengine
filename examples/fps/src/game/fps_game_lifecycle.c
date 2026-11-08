#include "game/fps_game_lifecycle.h"
#include "game/fps_ceiling_light.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_monster_spawn.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_training_target.h"
#include "game/fps_training_target_defs.h"
#include "math/scalar_ops.h"
#include "memory/memory_defs.h"

EngineResult fps_game_create(Allocator *allocator, const FpsWeaponSettings *settings, FpsGame **out_game)
{
    if (allocator == NULL || out_game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_game = NULL;
    EngineResult validation = fps_weapon_settings_validate(settings);
    if (validation != ENGINE_RESULT_OK) { return validation; }
    FpsGame *game = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(FpsGame), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&game);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    game->allocator = allocator;
    game->weapons.settings = *settings;
    res = fps_game_restart(game);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_game_destroy(game));
        return res;
    }
    *out_game = game;
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_destroy(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(fps_progression_cleanup(&game->progression));
    Allocator *allocator = game->allocator;
    return allocator_free(allocator, game, sizeof(FpsGame));
}

static void init_progression_and_encounters(FpsGame *game)
{
    engine_result_ignore(fps_progression_init(&game->progression, game->allocator));
    engine_result_ignore(fps_noise_field_init(&game->noise_field));
    engine_result_ignore(fps_physical_carrying_init(&game->physical_carrying));
    if (!game->has_aim_settings) {
        game->aim_settings = (FpsAimSettings){
            .mode = FPS_AIM_MODE_HOLD,
            .wheel_deadzone = FPS_AIM_DEFAULT_WHEEL_DEADZONE,
            .stage_blend_seconds = FPS_AIM_DEFAULT_STAGE_BLEND_SECONDS,
            .look_sensitivity_scale = FPS_AIM_DEFAULT_SENSITIVITY_SCALE
        };
    }
    bool activated_first = false;
    for (uint32_t r = FPS_U32_ONE; r < FPS_HOSPITAL_ROOM_COUNT; r += FPS_U32_ONE) {
        const FpsHospitalRoom *rm = &game->hospital.rooms[r];
        if (rm->monster_spawn_count > FPS_U32_ZERO) {
            FpsObjectiveDesc obj = {r, r, FPS_OBJECTIVE_TYPE_KILL_ENCOUNTER, (uint64_t)r, rm->monster_spawn_count};
            uint32_t st = !activated_first ? FPS_OBJECTIVE_STATUS_ACTIVE : FPS_OBJECTIVE_STATUS_LOCKED;
            activated_first = true;
            engine_result_ignore(fps_objective_manager_add(&game->progression.objectives, &obj, st));
        }
        FpsEncounterDesc ed = {0};
        ed.encounter_id = r;
        ed.section_id = r;
        ed.trigger_min = vec3_sub(rm->center, rm->extents);
        ed.trigger_max = vec3_add(rm->center, rm->extents);
        ed.max_concurrent = FPS_ENCOUNTER_MAX_CONCURRENT_DEFAULT;
        ed.wave_count = FPS_U32_ONE;
        ed.waves[FPS_U32_ZERO].spawn_count = rm->monster_spawn_count;
        ed.linked_door_id = r;
        ed.checkpoint_id = r;
        ed.is_boss = (r == (FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE));
        game->encounter_descs[r] = ed;
        engine_result_ignore(fps_encounter_init(&game->encounters[r], &game->encounter_descs[r]));
    }
}

EngineResult fps_game_restart(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    game->monster_count = FPS_U32_ZERO;
    game->nav_query_cursor = U32_ZERO;
    game->kill_count = FPS_U32_ZERO;
    game->score = FPS_U32_ZERO;
    game->elapsed_seconds = FPS_F32_ZERO;
    game->is_game_over = false;
    game->is_victory = false;
    game->is_paused = false;
    game->flashlight_enabled = false;
    game->tick = U64_ZERO;
    game->next_shot_id = U64_ONE;
    game->last_applied_shot_id = U64_ZERO;
    game->last_applied_attack_id = U32_ZERO;
    game->wave_spawned_mask = FPS_U32_ZERO;
    game->current_wave = FPS_U32_ONE;
    game->session_generation = game->session_generation == UINT32_MAX ? U32_ONE : game->session_generation + U32_ONE;

    if (game->has_level_hospital) { game->hospital = game->level_hospital; }
    else { engine_result_ignore(fps_hospital_init(&game->hospital)); }
    init_progression_and_encounters(game);
    Vec3 spawn_pos = {0};
    engine_result_ignore(fps_hospital_get_spawn_position(&game->hospital, &spawn_pos));
    engine_result_ignore(fps_player_init(&game->player, spawn_pos));
    engine_result_ignore(fps_gurney_mobility_init(&game->gurney_mobility));
    engine_result_ignore(fps_weapon_inventory_init(&game->weapons, &game->weapons.settings));
    engine_result_ignore(fps_equipment_init(&game->equipment));
    engine_result_ignore(fps_binoculars_init(&game->binoculars));
    EngineResult light_status = fps_room_light_init(&game->room_lights, &game->hospital);
    if (light_status != ENGINE_RESULT_OK) { return light_status; }
    light_status = fps_ceiling_light_configure(&game->room_lights, &game->hospital, &game->weapons.settings.presentation);
    if (light_status != ENGINE_RESULT_OK) { return light_status; }
    engine_result_ignore(fps_build_wall_manager_init(&game->build_walls));
    engine_result_ignore(fps_graffiti_init(&game->graffiti, &game->hospital, game->graffiti.is_turkish));
    engine_result_ignore(fps_scare_director_init(&game->scare_director, FPS_DEFAULT_SEED_FALLBACK, false));
    FpsInteractionFocusConfig saved_cfg = game->interaction.config;
    const FpsInteractionFocusConfig *cfg_ptr = (saved_cfg.reach_distance > FPS_F32_ZERO) ? &saved_cfg : NULL;
    if (game->has_interaction_tuning) {
        const FpsTacticalTuning *tactical = &game->interaction_tuning.tactical;
        EngineResult energy_status = fps_energy_init(&game->energy, &game->interaction_tuning.energy);
        if (energy_status != ENGINE_RESULT_OK) { return energy_status; }
        game->build_walls.placement_distance = tactical->placement_distance;
        game->build_walls.fragment_seconds = tactical->fragment_seconds;
        game->build_walls.fragment_speed = tactical->fragment_speed;
        game->build_walls.crack_gap = tactical->crack_gap;
        game->build_walls.gravity = game->interaction_tuning.throwable.gravity;
        game->noise_field.shot_interval_seconds = tactical->shot_interval_seconds;
        game->noise_field.required_shots = tactical->required_shots;
        engine_result_ignore(fps_interaction_state_init_with_tuning(
            &game->interaction, cfg_ptr, &game->interaction_tuning));
        engine_result_ignore(fps_throwables_init(&game->throwables, &game->interaction_tuning.throwable));
        engine_result_ignore(fps_weapon_pickups_init(
            &game->weapon_pickups, &game->interaction_tuning.pickup, spawn_pos));
        for (uint32_t p = FPS_U32_ZERO; p < FPS_WEAPON_PICKUP_INITIAL_COUNT; ++p) {
            game->weapon_pickups.items[p].is_active = false;
        }
        for (uint32_t w = FPS_U32_ZERO; w < FPS_WEAPON_COUNT; w += FPS_U32_ONE) {
            bool unlocked = (w == FPS_WEAPON_KNIFE);
            game->weapons.slots[w].is_unlocked = unlocked;
            if (!unlocked) {
                game->weapons.slots[w].current_mag = FPS_U32_ZERO;
                game->weapons.slots[w].reserve_ammo = FPS_U32_ZERO;
            }
        }
        game->weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_WEAPON_COUNT;
        game->weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_WEAPON_COUNT;
        game->weapons.active_loadout_slot = FPS_LOADOUT_SLOT_KNIFE;
        game->weapons.active_slot = FPS_WEAPON_KNIFE;
    } else {
        engine_result_ignore(fps_interaction_state_init(&game->interaction, cfg_ptr));
    }
    return fps_game_spawn_monsters(game);
}

EngineResult fps_game_spawn_monsters(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t total = FPS_U32_ZERO;
    for (uint32_t room = FPS_U32_ONE; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        if (game->hospital.rooms[room].monster_spawn_count > FPS_MONSTER_MAX_COUNT - total) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        total += game->hospital.rooms[room].monster_spawn_count;
    }
    for (uint32_t prop = FPS_U32_ZERO; prop < game->hospital.prop_instance_count; prop += FPS_U32_ONE) {
        const FpsHospitalPropInstance *instance = &game->hospital.prop_instances[prop];
        if (instance->role_id != FPS_INTERACTABLE_ROLE_TRAINING_TARGET || instance->is_despawned) { continue; }
        if (total == FPS_MONSTER_MAX_COUNT) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        total += FPS_U32_ONE;
    }
    FpsMonster spawned[FPS_MONSTER_MAX_COUNT] = {0};
    uint32_t spawned_count = FPS_U32_ZERO;
    uint32_t previous_generation = game->next_monster_generation;
    for (uint32_t r = FPS_U32_ONE; r < FPS_HOSPITAL_ROOM_COUNT; r += FPS_U32_ONE) {
        const FpsHospitalRoom *room = &game->hospital.rooms[r];
        uint32_t to_spawn = room->monster_spawn_count;
        if (to_spawn == FPS_U32_ZERO) { continue; }
        uint32_t columns = (uint32_t)ceilf(sqrtf((float)to_spawn));
        uint32_t rows = (to_spawn + columns - FPS_U32_ONE) / columns;
        float spacing_x = math_min_f32(FPS_SPAWN_OFFSET_X, room->extents.x * FPS_F32_TWO / (float)(columns + FPS_U32_ONE));
        float spacing_z = math_min_f32(FPS_SPAWN_OFFSET_Z, room->extents.z * FPS_F32_TWO / (float)(rows + FPS_U32_ONE));
        for (uint32_t m = FPS_U32_ZERO; m < to_spawn; m += FPS_U32_ONE) {
            Vec3 pos = room->center;
            pos.x += ((float)(m % columns) - (float)(columns - FPS_U32_ONE) * FPS_F32_HALF) * spacing_x;
            pos.z += ((float)(m / columns) - (float)(rows - FPS_U32_ONE) * FPS_F32_HALF) * spacing_z;
            EngineResult status = fps_hospital_check_wall_collision(&game->hospital, pos, FPS_F32_HALF, &pos);
            if (status != ENGINE_RESULT_OK) { game->next_monster_generation = previous_generation; return status; }
            uint32_t kind = (r + m) % FPS_MONSTER_KIND_COUNT;
            if ((r == FPS_U32_FOUR || r == (FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE)) && m == FPS_U32_ZERO) {
                kind = FPS_MONSTER_GOLEM;
            }
            FpsMonsterSpawnRequest request = {kind, pos, FPS_MONSTER_PATROL_RADIUS_DEFAULT};
            status = fps_monster_spawn(game, &spawned[spawned_count], &request);
            if (status != ENGINE_RESULT_OK) { game->next_monster_generation = previous_generation; return status; }
            spawned_count += FPS_U32_ONE;
        }
    }
    for (uint32_t p = FPS_U32_ZERO; p < game->hospital.prop_instance_count; p += FPS_U32_ONE) {
        const FpsHospitalPropInstance *inst = &game->hospital.prop_instances[p];
        if (inst->role_id != FPS_INTERACTABLE_ROLE_TRAINING_TARGET || inst->is_despawned) { continue; }
        FpsMonster target = {0};
        FpsMonsterSpawnRequest request = {FPS_MONSTER_ZOMBIE, inst->position, FPS_F32_ZERO};
        EngineResult status = fps_monster_spawn(game, &target, &request);
        if (status == ENGINE_RESULT_OK) { status = fps_training_target_configure(&target, inst->persistent_id, game->hospital.training_target_health); }
        if (status != ENGINE_RESULT_OK) { game->next_monster_generation = previous_generation; return status; }
        spawned[spawned_count++] = target;
    }
    for (uint32_t index = FPS_U32_ZERO; index < spawned_count; index += FPS_U32_ONE) {
        game->monsters[index] = spawned[index];
    }
    game->monster_count = spawned_count;
    return ENGINE_RESULT_OK;
}
