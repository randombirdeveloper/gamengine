#ifndef GAME_FPS_SCENE_BINDINGS_H
#define GAME_FPS_SCENE_BINDINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "game/fps_hospital.h"
#include "game/fps_scene_bindings_defs.h"
#include "math/vec3.h"
#include "scene/property_reflection.h"

typedef enum FpsInteractableRole {
    FPS_INTERACTABLE_ROLE_NONE = 0,
    FPS_INTERACTABLE_ROLE_DOOR = 1,
    FPS_INTERACTABLE_ROLE_FRIDGE = 2,
    FPS_INTERACTABLE_ROLE_GURNEY = 3,
    FPS_INTERACTABLE_ROLE_VENDING = 4,
    FPS_INTERACTABLE_ROLE_TRAINING_TARGET = 5,
    FPS_INTERACTABLE_ROLE_COUNT = 6
} FpsInteractableRole;

typedef enum FpsInteractableProfileId {
    FPS_INTERACT_PROFILE_NONE = 0,
    FPS_INTERACT_PROFILE_HOSPITAL_DOOR = 1,
    FPS_INTERACT_PROFILE_QUARANTINE_DOOR = 2,
    FPS_INTERACT_PROFILE_MEDICAL_FRIDGE = 3,
    FPS_INTERACT_PROFILE_HOSPITAL_GURNEY = 4,
    FPS_INTERACT_PROFILE_VENDING_MACHINE = 5,
    FPS_INTERACT_PROFILE_TRAINING_TARGET = 6,
    FPS_INTERACT_PROFILE_COUNT = 7
} FpsInteractableProfileId;

typedef enum FpsInteractableAssetId {
    FPS_INTERACT_ASSET_NONE = 0,
    FPS_INTERACT_ASSET_DOOR = 1,
    FPS_INTERACT_ASSET_GURNEY = 2,
    FPS_INTERACT_ASSET_VENDING = 3,
    FPS_INTERACT_ASSET_FRIDGE = 4,
    FPS_INTERACT_ASSET_TARGET = 5,
    FPS_INTERACT_ASSET_COUNT = 6
} FpsInteractableAssetId;

typedef enum FpsInteractableSocketId {
    FPS_INTERACT_SOCKET_NONE = 0,
    FPS_INTERACT_SOCKET_DOOR_HANDLE = 1,
    FPS_INTERACT_SOCKET_FRIDGE_HANDLE = 2,
    FPS_INTERACT_SOCKET_GURNEY_LYING = 3,
    FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT = 4,
    FPS_INTERACT_SOCKET_GURNEY_EXIT_RIGHT = 5,
    FPS_INTERACT_SOCKET_COUNT = 6
} FpsInteractableSocketId;

typedef struct FpsInteractableComponent {
    uint32_t persistent_id;
    uint32_t role;
    uint32_t profile_id;
    uint32_t asset_id;
    uint32_t primary_socket_id;
    uint32_t secondary_socket_id;
    uint32_t room_index;
    float reach_distance;
    Vec3 local_bounds_size;
    bool is_enabled;
} FpsInteractableComponent;

typedef struct FpsHingeComponent {
    uint32_t door_index;
    Vec3 hinge_offset;
    Vec3 handle_offset;
    Vec3 leaf_dimensions;
    float closed_angle_deg;
    float open_angle_deg;
    float current_angle_deg;
    int32_t open_direction;
    bool is_locked;
    bool is_open;
} FpsHingeComponent;

typedef struct FpsGurneyComponent {
    Vec3 entry_offset;
    Vec3 lying_offset;
    Vec3 exit_offset_primary;
    Vec3 exit_offset_secondary;
    float look_yaw_deg;
    float max_yaw_delta_deg;
    float max_pitch_delta_deg;
    uint32_t occupant_generation;
    bool is_occupied;
} FpsGurneyComponent;

typedef struct FpsSceneComponentTypes {
    ComponentTypeId transform_type;
    ComponentTypeId interactable_type;
    ComponentTypeId hinge_type;
    ComponentTypeId gurney_type;
    bool is_registered;
} FpsSceneComponentTypes;

const ComponentReflectionDesc *fps_interactable_component_get_reflection_desc(void);
const ComponentReflectionDesc *fps_hinge_component_get_reflection_desc(void);
const ComponentReflectionDesc *fps_gurney_component_get_reflection_desc(void);

ENGINE_NODISCARD EngineResult fps_scene_bindings_register(
    EcsWorld *ecs,
    PropertyReflectionRegistry *optional_reflection,
    FpsSceneComponentTypes *out_types);

ENGINE_NODISCARD EngineResult fps_scene_bindings_validate_interactable(
    const FpsInteractableComponent *comp);

ENGINE_NODISCARD EngineResult fps_scene_bindings_populate_defaults(
    EcsWorld *ecs,
    const FpsSceneComponentTypes *types,
    const FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_scene_bindings_apply_to_hospital(
    const EcsWorld *ecs,
    const FpsSceneComponentTypes *types,
    FpsHospital *hospital);

#include "game/fps_scene_json.h"

#endif
