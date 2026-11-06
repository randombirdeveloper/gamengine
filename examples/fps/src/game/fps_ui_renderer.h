#ifndef GAME_FPS_UI_RENDERER_H
#define GAME_FPS_UI_RENDERER_H

#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hud_layout.h"
#include "game/fps_hud_model.h"
#include "game/fps_hud_texts.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_ui_feedback.h"
#include "game/fps_ui_menu.h"
#include "game/fps_ui_renderer_defs.h"
#include "game/fps_ui_theme.h"
#include "game/fps_ui_perf_overlay.h"
#include "game/fps_shop_defs.h"
#include "i18n/i18n_context.h"
#include "input/input_action_map.h"
#include "memory/allocator.h"
#include "renderer/core/render_graph.h"
#include "renderer/rhi/rhi_device.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_render_pass.h"
#include "ui/ui_widget_tree.h"
#include "vfs/vfs_context.h"

typedef struct FpsUiRendererDesc {
    RhiTextureHandle white_texture;
    RhiSamplerHandle sampler;
    RhiPipelineHandle pipeline;
    const AssetFontAtlas *font_regular;
    const AssetFontAtlas *font_bold;
    RhiTextureHandle font_texture_regular;
    RhiTextureHandle font_texture_bold;
    RhiTextureHandle landing_bg_texture;
    I18nContext *i18n;
    float canvas_width;
    float canvas_height;
} FpsUiRendererDesc;

typedef struct FpsUiRenderer {
    Allocator *allocator;
    RhiDevice *device;
    UiCanvasPass canvas_pass;
    UiWidgetTree tree;
    RenderQueue queue;
    RhiTextureHandle white_texture;
    RhiTextureHandle font_texture_regular;
    RhiTextureHandle font_texture_bold;
    RhiTextureHandle landing_bg_texture;
    RhiSamplerHandle sampler;
    RhiPipelineHandle pipeline;
    const AssetFontAtlas *font_regular;
    const AssetFontAtlas *font_bold;
    UiFontCache font_cache_regular;
    UiFontCache font_cache_bold;
    I18nContext *i18n;
    VfsContext *vfs;
    const FpsHudTexts *hud_texts;
    FpsHudTexts owned_hud_texts;
    const InputActionMap *action_map;
    uint32_t last_locale_gen;
    uint32_t menu_widget_start_index;
    uint64_t current_frame_id;
    uint64_t last_consumed_frame_id;
    float current_frame_dt;
    bool has_frame_clock;
    float canvas_width;
    float canvas_height;
    FpsUiTheme theme;
    FpsUiPerfOverlay performance;
    FpsHudLayout layout;
    RhiTextureHandle shop_images[FPS_SHOP_ITEM_COUNT];
    FpsUiMenu menu;
    FpsUiFeedbackState feedback;
    bool is_initialized;
} FpsUiRenderer;

ENGINE_NODISCARD EngineResult fps_ui_renderer_init(
    FpsUiRenderer *renderer,
    Allocator *allocator,
    RhiDevice *device,
    const FpsUiRendererDesc *desc);

EngineResult fps_ui_renderer_cleanup(
    FpsUiRenderer *renderer);

ENGINE_NODISCARD EngineResult fps_ui_renderer_resize(
    FpsUiRenderer *renderer,
    float width,
    float height);

ENGINE_NODISCARD EngineResult fps_ui_renderer_prepare(
    FpsUiRenderer *renderer,
    const FpsRenderSnapshot *snapshot,
    const FpsHudModel *hud_model,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_ui_renderer_record(
    FpsUiRenderer *renderer,
    RhiCmdList *cmd_list,
    RhiTextureHandle color_target);

ENGINE_NODISCARD EngineResult fps_ui_renderer_add_panel(
    FpsUiRenderer *r, float x, float y, float w, float h, Vec4 col, uint32_t *out_idx);

ENGINE_NODISCARD EngineResult fps_ui_renderer_add_text(
    FpsUiRenderer *r, float x, float y, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx);

ENGINE_NODISCARD EngineResult fps_ui_renderer_add_text_box(
    FpsUiRenderer *r, UiRect box, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx);

ENGINE_NODISCARD EngineResult fps_ui_renderer_validate_ink_bounds(
    const FpsUiRenderer *renderer);

void fps_ui_renderer_resolve_font(
    const FpsUiRenderer *r, const AssetFontAtlas **out_font, RhiTextureHandle *out_tex);

void fps_ui_renderer_set_hud_texts(
    FpsUiRenderer *renderer, const FpsHudTexts *texts);

void fps_ui_renderer_set_action_map(
    FpsUiRenderer *renderer, const InputActionMap *action_map);

void fps_ui_renderer_set_vfs(
    FpsUiRenderer *renderer, VfsContext *vfs);

void fps_ui_renderer_set_frame_clock(
    FpsUiRenderer *renderer, uint64_t frame_id, float frame_delta_time);

ENGINE_NODISCARD EngineResult fps_ui_renderer_menu_nav_up(
    FpsUiRenderer *renderer);

ENGINE_NODISCARD EngineResult fps_ui_renderer_menu_nav_down(
    FpsUiRenderer *renderer);

ENGINE_NODISCARD EngineResult fps_ui_renderer_menu_activate(
    FpsUiRenderer *renderer,
    FpsMenuAction *out_action);

ENGINE_NODISCARD EngineResult fps_ui_renderer_menu_mouse_move(
    FpsUiRenderer *renderer,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult fps_ui_renderer_menu_mouse_click(
    FpsUiRenderer *renderer,
    float mouse_x,
    float mouse_y,
    FpsMenuAction *out_action);

uint32_t fps_ui_renderer_get_draw_call_count(const FpsUiRenderer *renderer);
uint32_t fps_ui_renderer_get_quad_count(const FpsUiRenderer *renderer);
uint32_t fps_ui_renderer_get_reshape_count(const FpsUiRenderer *renderer);
uint32_t fps_ui_renderer_get_uploaded_bytes(const FpsUiRenderer *renderer);

#endif
