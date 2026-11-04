#include "game/fps_hud_model.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_surface_query.h"
#include "math/scalar_ops.h"

EngineResult fps_hud_model_init(FpsHudModel *model)
{
    if (model == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(model, (int)FPS_U32_ZERO, sizeof(*model));
    return ENGINE_RESULT_OK;
}

EngineResult fps_hud_model_feed_damage(FpsHudModel *model, uint32_t damage)
{
    if (model == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    model->crosshair_hit_marker = true;
    model->hit_marker_timer = FPS_HUD_HIT_MARKER_DURATION;
    model->recent_damage_number += damage;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hud_model_update_timers(FpsHudModel *model, float delta_time)
{
    if (model == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (model->hit_marker_timer > FPS_F32_ZERO) {
        model->hit_marker_timer -= delta_time;
        if (model->hit_marker_timer <= FPS_F32_ZERO) {
            model->hit_marker_timer = FPS_F32_ZERO;
            model->crosshair_hit_marker = false;
            model->recent_damage_number = FPS_U32_ZERO;
        }
    }
    return ENGINE_RESULT_OK;
}

static bool project_head_anchor(
    Mat4 view_projection, Vec3 head, uint32_t width, uint32_t height,
    float *out_sx, float *out_sy)
{
    Vec4 clip = mat4_transform_vec4(view_projection, vec4_create(head.x, head.y, head.z, FPS_F32_ONE));
    if (clip.w <= MATH_EPSILON_F32) { return false; }
    float inv_w = FPS_F32_ONE / clip.w;
    float ndc_x = clip.x * inv_w;
    float ndc_y = clip.y * inv_w;
    float ndc_z = clip.z * inv_w;
    if (ndc_z < FPS_F32_ZERO || ndc_z > FPS_F32_ONE) { return false; }
    float sx = (ndc_x * FPS_F32_HALF + FPS_F32_HALF) * (float)width;
    float sy = (FPS_F32_HALF - ndc_y * FPS_F32_HALF) * (float)height;
    if (sx < FPS_F32_ZERO || sx > (float)width || sy < FPS_F32_ZERO || sy > (float)height) {
        return false;
    }
    *out_sx = sx;
    *out_sy = sy;
    return true;
}

static bool check_line_of_sight(const FpsHospital *hospital, Vec3 eye, Vec3 head, float dist)
{
    Vec3 dir = vec3_scale(vec3_sub(head, eye), FPS_F32_ONE / dist);
    Ray3 ray = ray3_create(eye, dir);
    FpsSurfaceHit hit = {0};
    EngineResult status = fps_surface_query_ray(hospital, ray, dist, &hit);
    if (status != ENGINE_RESULT_OK) { return false; }
    if (hit.hit && hit.distance < dist - FPS_HUD_LOS_CLEARANCE_EPSILON) {
        return false;
    }
    return true;
}

static EngineResult validate_hud_request(const FpsHudModelRequest *request, const FpsHudModel *out_model)
{
    if (request == NULL || out_model == NULL || request->snapshot == NULL ||
        request->screen_width == U32_ZERO || request->screen_height == U32_ZERO ||
        !isfinite(request->delta_time) || request->delta_time < FPS_F32_ZERO ||
        request->snapshot->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

static void stack_overlapping_bars(FpsHudEnemyBar *bars, uint32_t count)
{
    for (uint32_t a = FPS_U32_ZERO; a < count; a += FPS_U32_ONE) {
        for (uint32_t b = a + FPS_U32_ONE; b < count; b += FPS_U32_ONE) {
            float dx = fabsf(bars[a].screen_x - bars[b].screen_x);
            float dy = fabsf(bars[a].screen_y - bars[b].screen_y);
            if (dx < bars[a].bar_width * FPS_HUD_BAR_OVERLAP_X_THRESH && dy < bars[a].bar_height * FPS_HUD_BAR_OVERLAP_Y_THRESH) {
                bars[b].screen_y = bars[a].screen_y - bars[b].bar_height - FPS_HUD_BAR_STACK_GAP;
            }
        }
    }
}

EngineResult fps_hud_model_build(const FpsHudModelRequest *request, FpsHudModel *out_model)
{
    EngineResult status = validate_hud_request(request, out_model);
    if (status != ENGINE_RESULT_OK) { return status; }
    engine_result_ignore(fps_hud_model_update_timers(out_model, request->delta_time));
    out_model->enemy_bar_count = FPS_U32_ZERO;
    out_model->tooltip = request->snapshot->tooltip;
    Vec3 eye = request->snapshot->player.position;
    eye.y += request->snapshot->player.current_eye_height;
    for (uint32_t i = FPS_U32_ZERO; i < request->snapshot->monster_count; i += FPS_U32_ONE) {
        const FpsRenderMonster *monster = &request->snapshot->monsters[i];
        if (!monster->is_active || monster->health == FPS_U32_ZERO || monster->max_health == FPS_U32_ZERO) {
            out_model->monster_trail_ratio[i] = FPS_F32_ZERO;
            continue;
        }
        Vec3 head = monster->position;
        status = fps_monster_visuals_get_head_anchor(monster->monster_kind, monster->position, &head);
        if (status != ENGINE_RESULT_OK) { return status; }
        Vec3 to_head = vec3_sub(head, eye);
        float dist = vec3_length(to_head);
        if (dist < FPS_HUD_BAR_MIN_DISTANCE || dist > FPS_HUD_BAR_MAX_DISTANCE) { continue; }
        float sx = FPS_F32_ZERO, sy = FPS_F32_ZERO;
        if (!project_head_anchor(request->view_projection, head, request->screen_width, request->screen_height, &sx, &sy)) {
            continue;
        }
        if (!check_line_of_sight(&request->snapshot->hospital, eye, head, dist)) { continue; }
        float scale = FPS_HUD_BAR_DIST_SCALE / (dist * FPS_HUD_BAR_DIST_COEFF + FPS_HUD_BAR_DIST_BASE);
        float bar_w = math_clamp_f32(scale, FPS_HUD_BAR_MIN_WIDTH, FPS_HUD_BAR_MAX_WIDTH);
        float bar_h = FPS_HUD_BAR_HEIGHT;
        float ratio = math_clamp_f32((float)monster->health / (float)monster->max_health, FPS_F32_ZERO, FPS_F32_ONE);
        if (out_model->monster_trail_ratio[i] <= FPS_F32_ZERO || out_model->monster_trail_ratio[i] < ratio) {
            out_model->monster_trail_ratio[i] = ratio;
        } else if (out_model->monster_trail_ratio[i] > ratio) {
            float decay = request->delta_time * FPS_HUD_TRAIL_DECAY_RATE;
            out_model->monster_trail_ratio[i] = math_clamp_f32(out_model->monster_trail_ratio[i] - decay, ratio, FPS_F32_ONE);
        }
        float trail_w = math_clamp_f32(bar_w * out_model->monster_trail_ratio[i], bar_w * ratio, bar_w);
        uint32_t fill_color = (monster->role == FPS_MONSTER_ROLE_TRAINING) ?
            FPS_HUD_COLOR_BAR_FILL_TARGET : FPS_HUD_COLOR_BAR_FILL_ENEMY;
        out_model->enemy_bars[out_model->enemy_bar_count++] = (FpsHudEnemyBar){
            .monster_index = i, .role = monster->role, .health = monster->health,
            .max_health = monster->max_health, .screen_x = sx - bar_w * FPS_F32_HALF,
            .screen_y = sy - bar_h - FPS_F32_TWO, .bar_width = bar_w, .bar_height = bar_h,
            .fill_width = bar_w * ratio, .trail_width = trail_w, .fill_color = fill_color, .is_visible = true
        };
    }
    stack_overlapping_bars(out_model->enemy_bars, out_model->enemy_bar_count);
    return ENGINE_RESULT_OK;
}
