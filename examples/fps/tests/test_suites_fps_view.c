#include "test_suites_fps_view.h"
#include "game/test_fps_character_animation.h"
#include "game/test_fps_monster_anim_procedural.h"
#include "game/test_fps_animation_presentation.h"
#include "game/test_fps_render_snapshot.h"
#include "game/test_fps_hud_texts.h"
#include "game/test_fps_gpu_frame.h"
#include "game/test_fps_gpu_snapshot.h"
#include "game/test_fps_gpu_mesh_assets.h"
#include "game/test_fps_skeletal_assets.h"
#include "game/test_fps_view_buffers.h"
#include "game/test_fps_render_settings.h"
#include "game/test_fps_gpu_view.h"
#include "game/test_fps_gpu_assets.h"
#include "game/test_fps_gpu_draw.h"
#include "game/test_fps_gpu_camera.h"
#include "game/test_fps_gpu_draw_items.h"
#include "game/test_fps_view.h"
#include "game/test_fps_view_mesh.h"
#include "game/test_fps_view_hud.h"
#include "game/test_fps_view_raster.h"

#include "game/test_fps_gpu_material.h"

#include "game/test_fps_gpu_lighting.h"

void test_suites_fps_view_register(TestRunner *runner)
{
    test_fps_gpu_lighting_register_suite(runner);
    test_fps_gpu_material_register_suite(runner);
    test_fps_character_animation_register_suite(runner);
    test_fps_monster_anim_procedural_register_suite(runner);
    test_fps_animation_presentation_register_suite(runner);
    test_fps_render_snapshot_register_suite(runner);
    test_fps_hud_texts_register_suite(runner);
    test_fps_gpu_frame_register_suite(runner);
    test_fps_gpu_snapshot_register_suite(runner);
    test_fps_gpu_mesh_assets_register_suite(runner);
    test_fps_skeletal_assets_register_suite(runner);
    test_fps_view_buffers_register_suite(runner);
    test_fps_render_settings_register_suite(runner);
    test_fps_gpu_view_register_suite(runner);
    test_fps_gpu_assets_register_suite(runner);
    test_fps_gpu_draw_register_suite(runner);
    test_fps_gpu_camera_register_suite(runner);
    test_fps_gpu_draw_items_register_suite(runner);
    test_fps_view_register_suite(runner);
    test_fps_view_mesh_register_suite(runner);
    test_fps_view_hud_register_suite(runner);
    test_fps_view_raster_register_suite(runner);
}
