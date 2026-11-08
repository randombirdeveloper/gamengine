#include "game/fps_interaction_focus.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_props.h"
#include "game/fps_hud_texts_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_surface_query.h"
#include "input/input_binding_prompt.h"
#include "math/aabb3.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"
#include "platform/platform_defs.h"

EngineResult fps_interaction_focus_default_config(FpsInteractionFocusConfig *out_config)
{
    if (out_config == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_config = (FpsInteractionFocusConfig){FPS_INTERACT_DEFAULT_DISTANCE, FPS_INTERACT_DEFAULT_CONE_DEG, FPS_INTERACT_DEFAULT_HYSTERESIS, FPS_INTERACT_DEFAULT_LINGER_SEC};
    return ENGINE_RESULT_OK;
}

static bool los_clear(const FpsHospital *hospital, Vec3 eye, Vec3 target_pt, uint32_t self_surface_kind, uint32_t self_idx)
{
    Vec3 delta = vec3_sub(target_pt, eye);
    float dist = vec3_length(delta);
    if (dist <= FPS_INTERACT_LOS_EPSILON) { return true; }
    Ray3 ray = ray3_create(eye, vec3_scale(delta, FPS_F32_ONE / dist));
    FpsSurfaceHit hit = {0};
    if (fps_surface_query_ray(hospital, ray, dist - FPS_INTERACT_LOS_EPSILON, &hit) != ENGINE_RESULT_OK || !hit.hit) {
        return true;
    }
    return ((uint32_t)hit.surface.kind == self_surface_kind && hit.surface.receiver.index == self_idx);
}

static bool probe_bounds(
    Vec3 eye, Vec3 fwd, AABB3 bounds, float max_reach, float cos_cone,
    const FpsHospital *hospital, uint32_t self_surface_kind, uint32_t self_idx,
    Vec3 *out_pt, float *out_dist, float *out_score)
{
    float raw_max_y = bounds.max.y;
    if (bounds.max.y < FPS_INTERACT_TARGET_HEIGHT) { bounds.max.y = FPS_INTERACT_TARGET_HEIGHT; }
    Ray3 view_ray = ray3_create(eye, fwd);
    Ray3AabbContact contact = {0};
    Vec3 center = aabb3_center(bounds), target_pt = center;
    bool direct_hit = false;
    if (ray3_intersect_aabb_contact(view_ray, bounds, true, &contact) && contact.entry >= DOUBLE_ZERO && (float)contact.entry <= max_reach) {
        target_pt = ray3_at(view_ray, (float)contact.entry);
        direct_hit = true;
    } else {
        float proj_t = math_clamp_f32(vec3_dot(vec3_sub(center, eye), fwd), FPS_F32_ZERO, max_reach);
        Vec3 ray_pt = ray3_at(view_ray, proj_t);
        target_pt = vec3_create(math_clamp_f32(ray_pt.x, bounds.min.x, bounds.max.x),
                                math_clamp_f32(ray_pt.y, bounds.min.y, bounds.max.y),
                                math_clamp_f32(ray_pt.z, bounds.min.z, bounds.max.z));
    }
    Vec3 diff = vec3_sub(target_pt, eye);
    float dist = vec3_length(diff);
    if (dist > max_reach) { return false; }
    float dot_val = (dist > MATH_EPSILON_F32) ? vec3_dot(fwd, vec3_scale(diff, FPS_F32_ONE / dist)) : FPS_F32_ONE;
    if (!direct_hit && dot_val < cos_cone) { return false; }
    Vec3 los_pt = vec3_create(target_pt.x, math_min_f32(target_pt.y, raw_max_y), target_pt.z);
    if (!los_clear(hospital, eye, los_pt, self_surface_kind, self_idx)) { return false; }
    Vec3 to_center = vec3_sub(center, eye);
    float c_len = vec3_length(to_center);
    float c_dot = (c_len > MATH_EPSILON_F32) ? vec3_dot(fwd, vec3_scale(to_center, FPS_F32_ONE / c_len)) : FPS_F32_ONE;
    *out_pt = los_pt;
    *out_dist = dist;
    *out_score = dist + acosf(math_clamp_f32(c_dot, -FPS_F32_ONE, FPS_F32_ONE)) * FPS_INTERACT_ANGLE_WEIGHT;
    return true;
}

static void consider_candidate(const FpsInteractionFocus *cand, const FpsInteractionFocus *prev, FpsInteractionFocus *best, FpsInteractionFocus *matched_prev)
{
    if (prev != NULL && prev->has_focus && prev->target_kind == cand->target_kind &&
        prev->target_index == cand->target_index && prev->target_generation == cand->target_generation) {
        *matched_prev = *cand;
    }
    if (!best->has_focus || cand->score + FPS_INTERACT_TIE_EPSILON < best->score ||
        (fabsf(cand->score - best->score) <= FPS_INTERACT_TIE_EPSILON && cand->persistent_id < best->persistent_id)) {
        *best = *cand;
    }
}

EngineResult fps_interaction_focus_evaluate(
    const FpsInteractionFocusConfig *config, const FpsPlayer *player, const FpsHospital *hospital,
    const FpsMonster *monsters, uint32_t monster_count, bool is_lying_on_gurney, uint32_t occupied_gurney_index,
    const FpsInteractionFocus *previous_focus, float delta_time, FpsInteractionFocus *out_focus)
{
    if (config == NULL || player == NULL || hospital == NULL || out_focus == NULL ||
        (monster_count > FPS_U32_ZERO && monsters == NULL) || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_focus, I32_ZERO, sizeof(*out_focus));
    if (is_lying_on_gurney && occupied_gurney_index < hospital->prop_instance_count && !hospital->prop_instances[occupied_gurney_index].is_despawned) {
        const FpsHospitalPropInstance *inst = &hospital->prop_instances[occupied_gurney_index];
        *out_focus = (FpsInteractionFocus){
            true, FPS_FOCUS_TARGET_GURNEY, occupied_gurney_index, inst->generation > FPS_U32_ZERO ? inst->generation : FPS_U32_ONE,
            FPS_PERSISTENT_ID_PROP_BASE + occupied_gurney_index, FPS_INTERACT_ACTION_GURNEY_STAND,
            FPS_INTERACT_REASON_OK, FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT, true, inst->position, FPS_F32_ZERO, FPS_F32_ZERO, config->linger_seconds
        };
        return ENGINE_RESULT_OK;
    }
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    float yr = math_deg_to_rad_f32(player->yaw_degrees), pr = math_deg_to_rad_f32(player->pitch_degrees);
    Vec3 fwd = vec3_normalize(vec3_create(sinf(yr) * cosf(pr), -sinf(pr), cosf(yr) * cosf(pr)));
    float cos_cone = cosf(math_deg_to_rad_f32(config->cone_half_angle_degrees));
    FpsInteractionFocus best = {0}, matched_prev = {0};

    for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
        const FpsHospitalDoor *door = &hospital->doors[d];
        if (door->is_despawned) { continue; }
        AABB3 bounds = aabb3_create(vec3_create(door->position.x - FPS_DOORWAY_HALF_WIDTH, FPS_F32_ZERO, door->position.z - FPS_INTERACT_DOOR_HALF_T),
            vec3_create(door->position.x + FPS_DOORWAY_HALF_WIDTH, FPS_INTERACT_DOOR_CENTER_Y + FPS_INTERACT_DOOR_HALF_H, door->position.z + FPS_INTERACT_DOOR_HALF_T));
        Vec3 pt = {0}; float dist = FPS_F32_ZERO, score = FPS_F32_ZERO;
        if (probe_bounds(eye, fwd, bounds, config->reach_distance, cos_cone, hospital, (uint32_t)FPS_SURFACE_DOOR, d, &pt, &dist, &score)) {
            FpsInteractionFocus cand = {
                true, FPS_FOCUS_TARGET_DOOR, d, door->generation > FPS_U32_ZERO ? door->generation : FPS_U32_ONE, FPS_PERSISTENT_ID_DOOR_BASE + d,
                door->is_locked ? FPS_INTERACT_ACTION_DOOR_LOCKED : (door->is_open ? FPS_INTERACT_ACTION_DOOR_CLOSE : FPS_INTERACT_ACTION_DOOR_OPEN),
                door->is_locked ? FPS_INTERACT_REASON_LOCKED : FPS_INTERACT_REASON_OK, FPS_INTERACT_SOCKET_DOOR_HANDLE, !door->is_locked, pt, dist, score, config->linger_seconds
            };
            consider_candidate(&cand, previous_focus, &best, &matched_prev);
        }
    }
    for (uint32_t i = FPS_U32_ZERO; i < hospital->prop_instance_count; i += FPS_U32_ONE) {
        const FpsHospitalPropInstance *inst = &hospital->prop_instances[i];
        if (inst->is_despawned || inst->role_id == FPS_INTERACTABLE_ROLE_TRAINING_TARGET) { continue; }
        bool is_fridge = (inst->role_id == FPS_INTERACTABLE_ROLE_FRIDGE || inst->model_kind == FPS_HOSPITAL_PROP_FRIDGE);
        bool is_gurney = (inst->role_id == FPS_INTERACTABLE_ROLE_GURNEY || inst->model_kind == FPS_HOSPITAL_PROP_GURNEY);
        if (!is_fridge && !is_gurney) { continue; }
        Mat4 model = {0}; AABB3 bounds = {0};
        if (fps_hospital_prop_instance_geometry(inst, &model, &bounds) != ENGINE_RESULT_OK) { continue; }
        if (is_fridge) {
            FpsHingedObjectState hst = {0}; FpsHingedPose hp = {0};
            if (fps_hinged_object_from_prop(inst, &hst) == ENGINE_RESULT_OK && fps_hinged_object_compute_pose(&hst, &hp) == ENGINE_RESULT_OK) {
                bounds = aabb3_merge(bounds, hp.world_bounds);
            }
        }
        Vec3 pt = {0}; float dist = FPS_F32_ZERO, score = FPS_F32_ZERO;
        if (probe_bounds(eye, fwd, bounds, config->reach_distance, cos_cone, hospital, (uint32_t)FPS_SURFACE_PROP, i, &pt, &dist, &score)) {
            FpsInteractionFocus cand = {
                true, is_fridge ? FPS_FOCUS_TARGET_FRIDGE : FPS_FOCUS_TARGET_GURNEY, i, inst->generation > FPS_U32_ZERO ? inst->generation : FPS_U32_ONE,
                FPS_PERSISTENT_ID_PROP_BASE + i, is_fridge ? (inst->is_open ? FPS_INTERACT_ACTION_FRIDGE_CLOSE : FPS_INTERACT_ACTION_FRIDGE_OPEN) : FPS_INTERACT_ACTION_GURNEY_LIE,
                inst->is_occupied ? FPS_INTERACT_REASON_OCCUPIED : FPS_INTERACT_REASON_OK, is_fridge ? FPS_INTERACT_SOCKET_FRIDGE_HANDLE : FPS_INTERACT_SOCKET_GURNEY_LYING,
                !inst->is_occupied, pt, dist, score, config->linger_seconds
            };
            consider_candidate(&cand, previous_focus, &best, &matched_prev);
        }
    }
    for (uint32_t m = FPS_U32_ZERO; m < monster_count; m += FPS_U32_ONE) {
        const FpsMonster *mon = &monsters[m];
        if (mon->role != FPS_MONSTER_ROLE_TRAINING || mon->generation == FPS_U32_ZERO) { continue; }
        AABB3 bounds = aabb3_create(vec3_create(mon->position.x - FPS_INTERACT_TARGET_HALF_W, mon->position.y, mon->position.z - FPS_INTERACT_TARGET_HALF_W),
            vec3_create(mon->position.x + FPS_INTERACT_TARGET_HALF_W, mon->position.y + FPS_INTERACT_TARGET_HEIGHT, mon->position.z + FPS_INTERACT_TARGET_HALF_W));
        Vec3 pt = {0}; float dist = FPS_F32_ZERO, score = FPS_F32_ZERO;
        if (probe_bounds(eye, fwd, bounds, config->reach_distance, cos_cone, hospital, UINT32_MAX, m, &pt, &dist, &score)) {
            FpsInteractionFocus cand = {
                true, FPS_FOCUS_TARGET_TRAINING_TARGET, m, mon->generation,
                mon->persistent_id != FPS_U32_ZERO ? mon->persistent_id : (FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY + m),
                FPS_INTERACT_ACTION_TARGET_RESET, FPS_INTERACT_REASON_OK, FPS_INTERACT_SOCKET_NONE, true, pt, dist, score, config->linger_seconds
            };
            consider_candidate(&cand, previous_focus, &best, &matched_prev);
        }
    }
    if (matched_prev.has_focus && best.has_focus && matched_prev.score <= best.score + config->hysteresis_margin) { *out_focus = matched_prev; return ENGINE_RESULT_OK; }
    if (best.has_focus) { *out_focus = best; return ENGINE_RESULT_OK; }
    if (previous_focus != NULL && previous_focus->has_focus && previous_focus->linger_timer > delta_time) {
        bool valid = false;
        if (fps_interaction_focus_revalidate(config, player, hospital, monsters, monster_count, is_lying_on_gurney, occupied_gurney_index, previous_focus, &valid) == ENGINE_RESULT_OK && valid) {
            *out_focus = *previous_focus;
            out_focus->linger_timer -= delta_time;
        }
    }
    return ENGINE_RESULT_OK;
}

static bool target_matches(uint32_t focus_gen, uint32_t cur_gen, uint32_t focus_pid, uint32_t cur_pid, Vec3 a, Vec3 b, float max_dist)
{
    return (focus_gen == cur_gen && focus_pid == cur_pid && vec3_distance(a, b) <= max_dist);
}

EngineResult fps_interaction_focus_revalidate(
    const FpsInteractionFocusConfig *config, const FpsPlayer *player, const FpsHospital *hospital,
    const FpsMonster *monsters, uint32_t monster_count, bool is_lying_on_gurney, uint32_t occupied_gurney_index,
    const FpsInteractionFocus *focus, bool *out_valid)
{
    if (config == NULL || player == NULL || hospital == NULL || focus == NULL || out_valid == NULL ||
        (monster_count > FPS_U32_ZERO && monsters == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_valid = false;
    if (!focus->has_focus) { return ENGINE_RESULT_OK; }
    if (is_lying_on_gurney) {
        *out_valid = (focus->target_kind == FPS_FOCUS_TARGET_GURNEY && focus->target_index == occupied_gurney_index &&
                      occupied_gurney_index < hospital->prop_instance_count && !hospital->prop_instances[occupied_gurney_index].is_despawned);
        return ENGINE_RESULT_OK;
    }
    float reach = config->reach_distance + config->hysteresis_margin;
    if (focus->target_kind == FPS_FOCUS_TARGET_DOOR && focus->target_index < FPS_HOSPITAL_DOOR_COUNT) {
        const FpsHospitalDoor *d = &hospital->doors[focus->target_index];
        uint32_t exp_gen = d->generation > FPS_U32_ZERO ? d->generation : FPS_U32_ONE;
        *out_valid = (!d->is_despawned && target_matches(focus->target_generation, exp_gen, focus->persistent_id, FPS_PERSISTENT_ID_DOOR_BASE + focus->target_index, player->position, d->position, reach + FPS_DOORWAY_HALF_WIDTH));
    } else if ((focus->target_kind == FPS_FOCUS_TARGET_FRIDGE || focus->target_kind == FPS_FOCUS_TARGET_GURNEY) && focus->target_index < hospital->prop_instance_count) {
        const FpsHospitalPropInstance *p = &hospital->prop_instances[focus->target_index];
        uint32_t exp_gen = p->generation > FPS_U32_ZERO ? p->generation : FPS_U32_ONE;
        *out_valid = (!p->is_despawned && target_matches(focus->target_generation, exp_gen, focus->persistent_id, FPS_PERSISTENT_ID_PROP_BASE + focus->target_index, player->position, p->position, reach + FPS_INTERACT_DEFAULT_DISTANCE));
    } else if (focus->target_kind == FPS_FOCUS_TARGET_TRAINING_TARGET && monsters != NULL && focus->target_index < monster_count) {
        const FpsMonster *m = &monsters[focus->target_index];
        uint32_t exp_pid = m->persistent_id != FPS_U32_ZERO ? m->persistent_id : (FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY + focus->target_index);
        *out_valid = (m->role == FPS_MONSTER_ROLE_TRAINING && m->generation > FPS_U32_ZERO && target_matches(focus->target_generation, m->generation, focus->persistent_id, exp_pid, player->position, m->position, reach + FPS_INTERACT_DEFAULT_DISTANCE));
    } else if (focus->target_kind == FPS_FOCUS_TARGET_WEAPON_PICKUP || focus->target_kind == FPS_FOCUS_TARGET_LIGHT_SWITCH) { *out_valid = true; }
    return ENGINE_RESULT_OK;
}

static StringView resolve_action_text(uint32_t action_kind, I18nContext *i18n)
{
    static const char *const keys[FPS_INTERACT_ACTION_COUNT] = {
        FPS_INTERACT_EMPTY_STR, FPS_LOCALE_KEY_ACT_DOOR_OPEN, FPS_LOCALE_KEY_ACT_DOOR_CLOSE, FPS_LOCALE_KEY_ACT_DOOR_LOCKED,
        FPS_LOCALE_KEY_ACT_FRIDGE_OPEN, FPS_LOCALE_KEY_ACT_FRIDGE_CLOSE,
        FPS_LOCALE_KEY_ACT_GURNEY_LIE, FPS_LOCALE_KEY_ACT_GURNEY_STAND, FPS_LOCALE_KEY_ACT_TARGET_RESET,
        FPS_LOCALE_KEY_ACT_GURNEY_BLOCKED, FPS_LOCALE_KEY_ACT_WEAPON_PICKUP, FPS_LOCALE_KEY_ACT_AMMO_PICKUP, FPS_LOCALE_KEY_ACT_AMMO_FULL, FPS_LOCALE_KEY_ACT_ROCK_PICKUP, FPS_LOCALE_KEY_ACT_LIGHT_TOGGLE
    };
    if (action_kind == FPS_INTERACT_ACTION_NONE || action_kind >= FPS_INTERACT_ACTION_COUNT) {
        return string_view_from_cstr(FPS_INTERACT_EMPTY_STR);
    }
    if (i18n != NULL) {
        StringView sv = {0};
        if (i18n_get_text_by_key(i18n, string_view_from_cstr(keys[action_kind]), &sv) == ENGINE_RESULT_OK && sv.length_bytes > SIZE_ZERO) {
            return sv;
        }
    }
    return string_view_from_cstr(keys[action_kind]);
}

EngineResult fps_interaction_tooltip_format(
    const FpsInteractionFocus *focus, const InputActionMap *optional_map,
    I18nContext *optional_i18n, FpsInteractionTooltip *out_tooltip)
{
    if (focus == NULL || out_tooltip == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsInteractionTooltip zero_tip = {0};
    *out_tooltip = zero_tip;
    if (!focus->has_focus || focus->action_kind == FPS_INTERACT_ACTION_NONE) { return ENGINE_RESULT_OK; }

    StringView key_sv = string_view_from_cstr(FPS_INTERACT_DEFAULT_KEY_LABEL);
    char key_buf[FPS_INTERACT_KEY_CAP] = {0};
    if (optional_map != NULL && optional_i18n != NULL) {
        engine_result_ignore(input_binding_prompt_get(optional_map, optional_i18n, string_view_from_cstr(FPS_INTERACT_ACTION_NAME), &key_sv));
    } else if (optional_map != NULL) {
        InputActionDesc desc = {0};
        if (input_action_map_find_action(optional_map, string_view_from_cstr(FPS_INTERACT_ACTION_NAME), &desc) == ENGINE_RESULT_OK &&
            desc.binding_count > SIZE_ZERO && desc.bindings[INDEX_FIRST].type == INPUT_BINDING_KEY &&
            desc.bindings[INDEX_FIRST].code >= PLATFORM_SCANCODE_A && desc.bindings[INDEX_FIRST].code <= PLATFORM_SCANCODE_Z) {
            key_buf[INDEX_FIRST] = (char)((uint32_t)FPS_INTERACT_CHAR_UPPER_A + (desc.bindings[INDEX_FIRST].code - PLATFORM_SCANCODE_A));
            key_sv = string_view_from_cstr(key_buf);
        }
    }
    size_t klen = key_sv.length_bytes < (FPS_INTERACT_KEY_CAP - SIZE_ONE) ? key_sv.length_bytes : (FPS_INTERACT_KEY_CAP - SIZE_ONE);
    memcpy(out_tooltip->key_label, key_sv.bytes, klen);
    out_tooltip->key_label[klen] = CHAR_NULL_TERMINATOR;

    StringView act_sv = resolve_action_text(focus->action_kind, optional_i18n);
    size_t alen = act_sv.length_bytes < (FPS_INTERACT_ACTION_CAP - SIZE_ONE) ? act_sv.length_bytes : (FPS_INTERACT_ACTION_CAP - SIZE_ONE);
    memcpy(out_tooltip->action_label, act_sv.bytes, alen);
    out_tooltip->action_label[alen] = CHAR_NULL_TERMINATOR;

    StringView tpl_sv = string_view_from_cstr(FPS_INTERACT_DEFAULT_TEMPLATE);
    if (optional_i18n != NULL) {
        StringView t_sv = {0};
        const char *t_key = focus->is_available ? FPS_LOCALE_KEY_INTERACT_TEMPLATE : FPS_LOCALE_KEY_INTERACT_LOCKED_TPL;
        if (i18n_get_text_by_key(optional_i18n, string_view_from_cstr(t_key), &t_sv) == ENGINE_RESULT_OK && t_sv.length_bytes > SIZE_ZERO) {
            tpl_sv = t_sv;
        }
    }
    size_t out_pos = SIZE_ZERO;
    for (size_t i = SIZE_ZERO; i < tpl_sv.length_bytes && out_pos + SIZE_ONE < FPS_INTERACT_TOOLTIP_CAP;) {
        if (i + FPS_INTERACT_TOKEN_KEY_LEN <= tpl_sv.length_bytes && strncmp(tpl_sv.bytes + i, FPS_INTERACT_TOKEN_KEY, FPS_INTERACT_TOKEN_KEY_LEN) == I32_ZERO) {
            size_t copy_n = (out_pos + klen < FPS_INTERACT_TOOLTIP_CAP) ? klen : (FPS_INTERACT_TOOLTIP_CAP - SIZE_ONE - out_pos);
            memcpy(out_tooltip->text + out_pos, out_tooltip->key_label, copy_n);
            out_pos += copy_n;
            i += FPS_INTERACT_TOKEN_KEY_LEN;
        } else if (i + FPS_INTERACT_TOKEN_ACTION_LEN <= tpl_sv.length_bytes && strncmp(tpl_sv.bytes + i, FPS_INTERACT_TOKEN_ACTION, FPS_INTERACT_TOKEN_ACTION_LEN) == I32_ZERO) {
            size_t copy_n = (out_pos + alen < FPS_INTERACT_TOOLTIP_CAP) ? alen : (FPS_INTERACT_TOOLTIP_CAP - SIZE_ONE - out_pos);
            memcpy(out_tooltip->text + out_pos, out_tooltip->action_label, copy_n);
            out_pos += copy_n;
            i += FPS_INTERACT_TOKEN_ACTION_LEN;
        } else {
            out_tooltip->text[out_pos++] = tpl_sv.bytes[i++];
        }
    }
    out_tooltip->text[out_pos] = CHAR_NULL_TERMINATOR;
    out_tooltip->is_visible = true;
    out_tooltip->is_available = focus->is_available;
    out_tooltip->action_kind = focus->action_kind;
    out_tooltip->target_kind = focus->target_kind;
    out_tooltip->target_index = focus->target_index;
    return ENGINE_RESULT_OK;
}
