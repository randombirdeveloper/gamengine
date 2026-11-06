#ifndef GAME_FPS_ROOM_LIGHT_H
#define GAME_FPS_ROOM_LIGHT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_room_light_defs.h"

struct FpsInteractionFocusConfig;
struct FpsInteractionFocus;
struct FpsPlayer;

ENGINE_NODISCARD EngineResult fps_room_light_init(
    FpsRoomLightManager *mgr,
    const FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_room_light_toggle(
    FpsRoomLightManager *mgr,
    uint32_t room_index,
    bool *out_new_state);

ENGINE_NODISCARD EngineResult fps_room_light_set(
    FpsRoomLightManager *mgr,
    uint32_t room_index,
    bool is_lit);

bool fps_room_light_is_lit(
    const FpsRoomLightManager *mgr,
    uint32_t room_index);

float fps_room_light_get_ambient(
    const FpsRoomLightManager *mgr,
    uint32_t room_index);

ENGINE_NODISCARD EngineResult fps_room_light_update(
    FpsRoomLightManager *mgr,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_room_light_find_switch(
    const FpsRoomLightManager *mgr,
    Vec3 player_pos,
    float reach,
    uint32_t *out_room_index,
    bool *out_found);

ENGINE_NODISCARD EngineResult fps_room_light_evaluate_focus(
    const FpsRoomLightManager *mgr,
    const struct FpsInteractionFocusConfig *config,
    const struct FpsPlayer *player,
    struct FpsInteractionFocus *out_focus);

#endif
