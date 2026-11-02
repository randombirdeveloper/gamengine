#ifndef GAME_FPS_HOSPITAL_H
#define GAME_FPS_HOSPITAL_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "game/fps_hospital_defs.h"
#include "math/vec3.h"
#include "math/vec4.h"

typedef struct FpsHospitalPropProfile {
    Vec4 placement;
    Vec3 dimensions;
} FpsHospitalPropProfile;

typedef struct FpsHospitalRoom {
    const char *room_name;
    Vec3 center;
    Vec3 extents;
    uint32_t monster_spawn_count;
    bool is_cleared;
} FpsHospitalRoom;

typedef struct FpsHospitalDoor {
    Vec3 position;
    bool is_locked;
    bool is_open;
} FpsHospitalDoor;

typedef struct FpsHospital {
    FpsHospitalRoom rooms[FPS_HOSPITAL_ROOM_COUNT];
    FpsHospitalDoor doors[FPS_HOSPITAL_DOOR_COUNT];
    FpsHospitalPropProfile props[FPS_HOSPITAL_PROP_KIND_COUNT];
    bool has_props;
    uint32_t active_room_index;
    const char *structure_mesh_path;
} FpsHospital;

ENGINE_NODISCARD EngineResult fps_hospital_init(
    FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_hospital_get_spawn_position(
    const FpsHospital *hospital,
    Vec3 *out_spawn_position);

ENGINE_NODISCARD EngineResult fps_hospital_check_wall_collision(
    const FpsHospital *hospital,
    Vec3 position,
    float radius,
    Vec3 *out_corrected_position);

ENGINE_NODISCARD EngineResult fps_hospital_toggle_door(
    FpsHospital *hospital,
    uint32_t door_index,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_hospital_get_room_by_position(
    const FpsHospital *hospital,
    Vec3 position,
    uint32_t *out_room_index);

#endif
