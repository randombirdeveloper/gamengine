#include "test_suites_game.h"
#include "game/test_fps_hud_texts.h"
#include "game/test_dungeon_font_unicode.h"
#include "game/test_fps_gpu_frame.h"
#include "game/test_fps_gpu_snapshot.h"
#include "game/test_fps_game_interpolation.h"
#include "game/test_fps_hospital_props.h"
#include "game/test_fps_gpu_mesh_assets.h"
#include "game/test_fps_level_settings.h"
#include "game/test_fps_combat.h"
#include "game/test_fps_view_buffers.h"
#include "game/test_fps_monster_world.h"
#include "game/test_fps_render_settings.h"
#include "game/test_fps_gpu_view.h"
#include "game/test_fps_gpu_assets.h"
#include "game/test_fps_gpu_draw.h"
#include "game/test_fps_game_events.h"
#include "renderer/rhi/test_rhi_uniforms.h"
#include "renderer/passes_3d/test_mesh_gpu.h"
#include "renderer/passes_3d/test_mesh_pipeline.h"
#include "game/test_fps_hospital_geometry.h"
#include "game/test_fps_hospital_motion.h"
#include "game/test_dungeon_enemy.h"
#include "game/test_dungeon_font.h"
#include "game/test_dungeon_game.h"
#include "game/test_dungeon_gen.h"
#include "game/test_dungeon_inventory.h"
#include "game/test_dungeon_matrix.h"
#include "game/test_dungeon_menu.h"
#include "game/test_dungeon_minimap.h"
#include "game/test_dungeon_player.h"
#include "game/test_dungeon_renderer.h"
#include "game/test_dungeon_sprite.h"
#include "game/test_dungeon_tile.h"
#include "game/test_dungeon_ui.h"
#include "game/test_dungeon_view.h"
#include "game/test_dungeon_weapon.h"
#include "game/test_dungeon_shake.h"
#include "game/test_dungeon_particles.h"
#include "game/test_dungeon_text.h"
#include "game/test_dungeon_projectile.h"
#include "game/test_dungeon_lighting.h"
#include "game/test_dungeon_floor.h"
#include "game/test_dungeon_save.h"
#include "game/test_dungeon_trap.h"
#include "game/test_dungeon_combat.h"
#include "game/test_dungeon_slash.h"
#include "game/test_dungeon_wall.h"
#include "game/test_dungeon_armor.h"
#include "game/test_dungeon_chest.h"
#include "game/test_dungeon_loot.h"
#include "game/test_dungeon_bow.h"
#include "game/test_dungeon_scene_bridge.h"
#include "game/test_fps_player.h"
#include "game/test_fps_weapon.h"
#include "game/test_fps_equipment.h"
#include "game/test_fps_monster.h"
#include "game/test_fps_hospital.h"
#include "game/test_fps_audio.h"
#include "game/test_fps_game.h"
#include "game/test_fps_view.h"
#include "game/test_fps_view_mesh.h"
#include "game/test_fps_view_hud.h"
#include "game/test_fps_view_raster.h"
#include "game/test_fps_game_module.h"
#include "game/test_dungeon_game_module.h"
#include "game/test_game_registry.h"

void test_suites_game_register(TestRunner *runner)
{
    test_fps_hud_texts_register_suite(runner);
    test_dungeon_font_unicode_register_suite(runner);
    test_fps_gpu_frame_register_suite(runner);
    test_fps_gpu_snapshot_register_suite(runner);
    test_fps_game_interpolation_register_suite(runner);
    test_fps_hospital_props_register_suite(runner);
    test_fps_gpu_mesh_assets_register_suite(runner);
    test_fps_level_settings_register_suite(runner);
    test_fps_combat_register_suite(runner);
    test_fps_view_buffers_register_suite(runner);
    test_fps_monster_world_register_suite(runner);
    test_fps_render_settings_register_suite(runner);
    test_fps_gpu_view_register_suite(runner);
    test_fps_gpu_assets_register_suite(runner);
    test_fps_gpu_draw_register_suite(runner);
    test_fps_game_events_register_suite(runner);
    test_rhi_uniforms_register_suite(runner);
    test_mesh_gpu_register_suite(runner);
    test_mesh_pipeline_register_suite(runner);
    test_fps_hospital_geometry_register_suite(runner);
    test_fps_hospital_motion_register_suite(runner);
    test_dungeon_tile_register_suite(runner);
    test_dungeon_matrix_register_suite(runner);
    test_dungeon_gen_register_suite(runner);
    test_dungeon_weapon_register_suite(runner);
    test_dungeon_inventory_register_suite(runner);
    test_dungeon_enemy_register_suite(runner);
    test_dungeon_player_register_suite(runner);
    test_dungeon_minimap_register_suite(runner);
    test_dungeon_game_register_suite(runner);
    test_dungeon_renderer_register_suite(runner);
    test_dungeon_font_register_suite(runner);
    test_dungeon_sprite_register_suite(runner);
    test_dungeon_menu_register_suite(runner);
    test_dungeon_ui_register_suite(runner);
    test_dungeon_view_register_suite(runner);
    test_dungeon_shake_register_suite(runner);
    test_dungeon_particles_register_suite(runner);
    test_dungeon_text_register_suite(runner);
    test_dungeon_projectile_register_suite(runner);
    test_dungeon_lighting_register_suite(runner);
    test_dungeon_floor_register_suite(runner);
    test_dungeon_save_register_suite(runner);
    test_dungeon_trap_register_suite(runner);
    test_dungeon_combat_register_suite(runner);
    test_dungeon_slash_register_suite(runner);
    test_dungeon_wall_register_suite(runner);
    test_dungeon_armor_register_suite(runner);
    test_dungeon_chest_register_suite(runner);
    test_dungeon_loot_register_suite(runner);
    test_dungeon_bow_register_suite(runner);
    test_dungeon_scene_bridge_register_suite(runner);
    test_fps_player_register_suite(runner);
    test_fps_weapon_register_suite(runner);
    test_fps_equipment_register_suite(runner);
    test_fps_monster_register_suite(runner);
    test_fps_hospital_register_suite(runner);
    test_fps_audio_register_suite(runner);
    test_fps_game_register_suite(runner);
    test_fps_view_register_suite(runner);
    test_fps_view_mesh_register_suite(runner);
    test_fps_view_hud_register_suite(runner);
    test_fps_view_raster_register_suite(runner);
    test_fps_game_module_register_suite(runner);
    test_dungeon_game_module_register_suite(runner);
    test_game_registry_register_suite(runner);
}
