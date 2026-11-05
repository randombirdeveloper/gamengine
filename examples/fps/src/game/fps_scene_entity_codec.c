#include "game/fps_scene_entity_codec.h"
#include "core/core_defs.h"
#include "scene/scene_json_reader.h"

uint32_t fps_scene_entity_resolve_role(const char *text, size_t length)
{
    SceneJsonSlice value = { text, length };
    if (scene_json_slice_equals(value, FPS_JSON_STR_ROLE_DOOR)) { return FPS_INTERACTABLE_ROLE_DOOR; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_ROLE_FRIDGE)) { return FPS_INTERACTABLE_ROLE_FRIDGE; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_ROLE_GURNEY)) { return FPS_INTERACTABLE_ROLE_GURNEY; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_ROLE_VENDING)) { return FPS_INTERACTABLE_ROLE_VENDING; }
    return scene_json_slice_equals(value, FPS_JSON_STR_ROLE_TARGET) ? FPS_INTERACTABLE_ROLE_TRAINING_TARGET : FPS_INTERACTABLE_ROLE_NONE;
}

uint32_t fps_scene_entity_resolve_profile(const char *text, size_t length)
{
    SceneJsonSlice value = { text, length };
    if (scene_json_slice_equals(value, FPS_JSON_STR_PROF_DOOR)) { return FPS_INTERACT_PROFILE_HOSPITAL_DOOR; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_PROF_QUARANTINE)) { return FPS_INTERACT_PROFILE_QUARANTINE_DOOR; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_PROF_FRIDGE)) { return FPS_INTERACT_PROFILE_MEDICAL_FRIDGE; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_PROF_GURNEY)) { return FPS_INTERACT_PROFILE_HOSPITAL_GURNEY; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_PROF_VENDING)) { return FPS_INTERACT_PROFILE_VENDING_MACHINE; }
    return scene_json_slice_equals(value, FPS_JSON_STR_PROF_TARGET) ? FPS_INTERACT_PROFILE_TRAINING_TARGET : FPS_INTERACT_PROFILE_NONE;
}

uint32_t fps_scene_entity_resolve_asset(const char *text, size_t length)
{
    SceneJsonSlice value = { text, length };
    if (scene_json_slice_contains(value, FPS_JSON_STR_ASSET_DOOR)) { return FPS_INTERACT_ASSET_DOOR; }
    if (scene_json_slice_contains(value, FPS_JSON_STR_ASSET_GURNEY)) { return FPS_INTERACT_ASSET_GURNEY; }
    if (scene_json_slice_contains(value, FPS_JSON_STR_ASSET_VENDING)) { return FPS_INTERACT_ASSET_VENDING; }
    if (scene_json_slice_contains(value, FPS_JSON_STR_ASSET_FRIDGE)) { return FPS_INTERACT_ASSET_FRIDGE; }
    return scene_json_slice_contains(value, FPS_JSON_STR_ASSET_TARGET) ? FPS_INTERACT_ASSET_TARGET : FPS_INTERACT_ASSET_NONE;
}

uint32_t fps_scene_entity_resolve_socket(const char *text, size_t length)
{
    SceneJsonSlice value = { text, length };
    if (scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_DOOR_HANDLE) || scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_DOOR_HANDLE_EDITOR)) { return FPS_INTERACT_SOCKET_DOOR_HANDLE; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_FRIDGE_HANDLE) || scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_FRIDGE_HANDLE_EDITOR)) { return FPS_INTERACT_SOCKET_FRIDGE_HANDLE; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_LYING) || scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_LYING_EDITOR)) { return FPS_INTERACT_SOCKET_GURNEY_LYING; }
    if (scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_EXIT_LEFT) || scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_EXIT_EDITOR)) { return FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT; }
    return (scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT) || scene_json_slice_equals(value, FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT_EDITOR)) ? FPS_INTERACT_SOCKET_GURNEY_EXIT_RIGHT : FPS_INTERACT_SOCKET_NONE;
}

uint32_t fps_scene_entity_default_profile(uint32_t role)
{
    static const uint32_t values[] = {
        FPS_INTERACT_PROFILE_NONE, FPS_INTERACT_PROFILE_HOSPITAL_DOOR,
        FPS_INTERACT_PROFILE_MEDICAL_FRIDGE, FPS_INTERACT_PROFILE_HOSPITAL_GURNEY,
        FPS_INTERACT_PROFILE_VENDING_MACHINE, FPS_INTERACT_PROFILE_TRAINING_TARGET
    };
    return role < sizeof(values) / sizeof(values[INDEX_FIRST]) ? values[role] : FPS_INTERACT_PROFILE_NONE;
}

uint32_t fps_scene_entity_default_asset(uint32_t role)
{
    static const uint32_t values[] = {
        FPS_INTERACT_ASSET_NONE, FPS_INTERACT_ASSET_DOOR,
        FPS_INTERACT_ASSET_FRIDGE, FPS_INTERACT_ASSET_GURNEY,
        FPS_INTERACT_ASSET_VENDING, FPS_INTERACT_ASSET_TARGET
    };
    return role < sizeof(values) / sizeof(values[INDEX_FIRST]) ? values[role] : FPS_INTERACT_ASSET_NONE;
}

Vec3 fps_scene_entity_default_bounds(uint32_t role)
{
    if (role == FPS_INTERACTABLE_ROLE_GURNEY) { return vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z); }
    if (role == FPS_INTERACTABLE_ROLE_FRIDGE) { return vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_FRIDGE_DEFAULT_DIM_Z); }
    if (role == FPS_INTERACTABLE_ROLE_TRAINING_TARGET) { return vec3_create(FPS_F32_ONE, FPS_F32_TWO, FPS_F32_ONE); }
    return vec3_create(FPS_VENDING_DEFAULT_DIM_X, FPS_VENDING_DEFAULT_DIM_Y, FPS_VENDING_DEFAULT_DIM_Z);
}
