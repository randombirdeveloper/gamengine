#include "game/fps_scope_overlay.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_scope_reticle.h"
#include "game/fps_ui_renderer.h"
#include "math/scalar_ops.h"

static float calculate_scope_alpha(float blend)
{
    if (blend < FPS_SCOPE_BLEND_MIN) {
        return FLOAT_ZERO;
    }
    if (blend >= FPS_SCOPE_BLEND_MAX) {
        return FPS_F32_ONE;
    }
    float t = (blend - FPS_SCOPE_BLEND_MIN) / (FPS_SCOPE_BLEND_MAX - FPS_SCOPE_BLEND_MIN);
    t = math_clamp_f32(t, FLOAT_ZERO, FPS_F32_ONE);
    return t * t * (FPS_SCOPE_SMOOTH_FACTOR_3 - FPS_SCOPE_SMOOTH_FACTOR_2 * t);
}

static void calculate_mask_rects(
    float screen_w,
    float screen_h,
    FpsScopeRect lens,
    FpsScopeRect black_rects[FPS_SCOPE_BLACK_RECT_COUNT])
{
    float left_w = math_clamp_f32(lens.x, FLOAT_ZERO, screen_w);
    black_rects[FPS_SCOPE_RECT_LEFT] = (FpsScopeRect){FLOAT_ZERO, FLOAT_ZERO, left_w, screen_h};

    float right_x = lens.x + lens.width;
    float right_w = math_clamp_f32(screen_w - right_x, FLOAT_ZERO, screen_w);
    black_rects[FPS_SCOPE_RECT_RIGHT] = (FpsScopeRect){right_x, FLOAT_ZERO, right_w, screen_h};

    float top_h = math_clamp_f32(lens.y, FLOAT_ZERO, screen_h);
    black_rects[FPS_SCOPE_RECT_TOP] = (FpsScopeRect){lens.x, FLOAT_ZERO, lens.width, top_h};

    float bottom_y = lens.y + lens.height;
    float bottom_h = math_clamp_f32(screen_h - bottom_y, FLOAT_ZERO, screen_h);
    black_rects[FPS_SCOPE_RECT_BOTTOM] = (FpsScopeRect){lens.x, bottom_y, lens.width, bottom_h};
}

EngineResult fps_scope_overlay_calculate(
    bool overlay_active,
    float blend,
    uint32_t screen_width,
    uint32_t screen_height,
    Vec2 sway_offset,
    float lens_ratio,
    FpsScopeGeometry *out_geometry)
{
    if (out_geometry == NULL || screen_width == U32_ZERO || screen_height == U32_ZERO ||
        lens_ratio <= FLOAT_ZERO || lens_ratio > FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (!overlay_active || blend < FPS_SCOPE_BLEND_MIN) {
        *out_geometry = (FpsScopeGeometry)CORE_ZERO_INIT;
        return ENGINE_RESULT_OK;
    }

    float screen_w = (float)screen_width;
    float screen_h = (float)screen_height;
    float min_dim = fminf(screen_w, screen_h);
    float lens_dim = floorf(min_dim * lens_ratio);

    float cx = screen_w * FPS_SCOPE_HALF + sway_offset.x;
    float cy = screen_h * FPS_SCOPE_HALF + sway_offset.y;

    FpsScopeRect lens = {
        cx - lens_dim * FPS_SCOPE_HALF,
        cy - lens_dim * FPS_SCOPE_HALF,
        lens_dim,
        lens_dim
    };

    out_geometry->active = true;
    out_geometry->alpha = calculate_scope_alpha(blend);
    out_geometry->hide_viewmodel = (blend >= FPS_SCOPE_VIEWMODEL_HIDE_BLEND);
    out_geometry->lens_rect = lens;
    calculate_mask_rects(screen_w, screen_h, lens, out_geometry->black_rects);

    return ENGINE_RESULT_OK;
}

float fps_scope_overlay_crosshair_alpha(uint32_t weapon_slot, float blend)
{
    float target_alpha = FPS_SCOPE_ALPHA_DEFAULT;
    if (weapon_slot == FPS_WEAPON_SNIPER) {
        target_alpha = FPS_SCOPE_ALPHA_SNIPER;
    } else if (weapon_slot == FPS_WEAPON_AK47) {
        target_alpha = FPS_SCOPE_ALPHA_AK47;
    } else if (weapon_slot == FPS_WEAPON_P90) {
        target_alpha = FPS_SCOPE_ALPHA_P90;
    } else if (weapon_slot == FPS_WEAPON_GLOCK) {
        target_alpha = FPS_SCOPE_ALPHA_GLOCK;
    }

    float clamped_blend = math_clamp_f32(blend, FLOAT_ZERO, FPS_F32_ONE);
    return math_lerp_f32(FPS_SCOPE_ALPHA_DEFAULT, target_alpha, clamped_blend);
}

EngineResult fps_scope_overlay_build_widgets(
    FpsUiRenderer *renderer,
    const FpsRenderSnapshot *snapshot)
{
    if (renderer == NULL || snapshot == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (snapshot->weapons.active_slot != FPS_WEAPON_SNIPER || snapshot->weapons.aim.blend < FPS_SCOPE_BLEND_MIN) {
        return ENGINE_RESULT_OK;
    }
    FpsScopeGeometry geom = (FpsScopeGeometry)CORE_ZERO_INIT;
    EngineResult status = fps_scope_overlay_calculate(
        true,
        snapshot->weapons.aim.blend,
        (uint32_t)renderer->canvas_width,
        (uint32_t)renderer->canvas_height,
        snapshot->weapons.sway.last_sway_degrees,
        FPS_SCOPE_LENS_RATIO_DEFAULT,
        &geom);
    if (status != ENGINE_RESULT_OK || !geom.active) {
        return status;
    }
    for (size_t i = INDEX_FIRST; i < FPS_SCOPE_BLACK_RECT_COUNT; ++i) {
        const FpsScopeRect *r = &geom.black_rects[i];
        if (r->width > FLOAT_ZERO && r->height > FLOAT_ZERO) {
            Vec4 black = vec4_create(FLOAT_ZERO, FLOAT_ZERO, FLOAT_ZERO, geom.alpha);
            status = fps_ui_renderer_add_panel(renderer, r->x, r->y, r->width, r->height, black, NULL);
            if (engine_result_is_error(status)) {
                return status;
            }
        }
    }
    FpsScopeReticleDesc rdesc = {0};
    rdesc.lens_rect = (UiRect){ geom.lens_rect.x, geom.lens_rect.y, geom.lens_rect.width, geom.lens_rect.height };
    rdesc.alpha = geom.alpha;
    rdesc.illuminated = true;
    return fps_scope_reticle_draw(renderer, &rdesc);
}
