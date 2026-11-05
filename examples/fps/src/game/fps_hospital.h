#ifndef GAME_FPS_HOSPITAL_H
#define GAME_FPS_HOSPITAL_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "game/fps_hospital_defs.h"
#include "math/quat.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "game/fps_navigation_types.h"

typedef struct FpsHospitalPropProfile {
    Vec4 placement;
    Vec3 dimensions;
} FpsHospitalPropProfile;

typedef struct FpsHospitalPropInstance {
    uint32_t entity_id;
    uint32_t persistent_id;
    uint32_t room_index;
    uint32_t model_kind;
    uint32_t role_id;
    uint32_t profile_id;
    uint32_t asset_id;
    uint32_t socket_id;
    Vec3 position;
    float yaw_degrees;
    Quat rotation;
    Vec3 scale;
    Vec3 dimensions;
    Vec3 hinge_offset;
    Vec3 handle_offset;
    Vec3 leaf_dimensions;
    Vec3 entry_offset;
    Vec3 lying_offset;
    Vec3 exit_offset_primary;
    Vec3 exit_offset_secondary;
    float closed_angle_deg;
    float open_angle_deg;
    float current_angle_deg;
    float target_angle_deg;
    float look_yaw_deg;
    float max_yaw_delta_deg;
    float max_pitch_delta_deg;
    int32_t open_direction;
    uint32_t obstruction_policy;
    uint32_t generation;
    uint32_t occupant_generation;
    uint32_t health;
    uint32_t max_health;
    bool is_breakable;
    bool is_open;
    bool is_occupied;
    bool is_despawned;
    bool has_hinge_state;
    bool has_explicit_angle;
    bool has_gurney_profile;
    bool is_moving;
    bool obstructed;
} FpsHospitalPropInstance;

typedef struct FpsHospitalRoom {
    Vec3 center;
    Vec3 extents;
    uint32_t monster_spawn_count;
    bool is_cleared;
} FpsHospitalRoom;

typedef struct FpsHospitalDoor {
    uint32_t entity_id;
    uint32_t profile_id;
    uint32_t asset_id;
    uint32_t socket_id;
    Vec3 position;
    float yaw_degrees;
    Vec3 hinge_offset;
    Vec3 handle_offset;
    Vec3 leaf_dimensions;
    float closed_angle_deg;
    float open_angle_deg;
    float current_angle_deg;
    float target_angle_deg;
    int32_t open_direction;
    uint32_t obstruction_policy;
    uint32_t generation;
    bool is_locked;
    bool is_open;
    bool is_despawned;
    bool has_hinge_state;
    bool has_explicit_angle;
    bool is_moving;
    bool obstructed;
} FpsHospitalDoor;

typedef struct FpsHospital {
    FpsNavigationSettings navigation;
    uint32_t training_target_health;
    FpsHospitalRoom rooms[FPS_HOSPITAL_ROOM_COUNT];
    FpsHospitalDoor doors[FPS_HOSPITAL_DOOR_COUNT];
    FpsHospitalPropProfile props[FPS_HOSPITAL_PROP_KIND_COUNT];
    FpsHospitalPropInstance prop_instances[FPS_HOSPITAL_PROP_INSTANCE_CAPACITY];
    uint32_t prop_instance_count;
    bool has_props;
    uint32_t active_room_index;
    uint32_t nav_revision;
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
