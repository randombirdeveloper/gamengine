#include "test_suites_fps_world.h"
#include "game/test_fps_surface_query.h"
#include "game/test_fps_hospital_props.h"
#include "game/test_fps_level_settings.h"
#include "game/test_fps_monster_world.h"
#include "game/test_fps_monster_spawn.h"
#include "game/test_fps_monster_simulation.h"
#include "game/test_fps_hospital_geometry.h"
#include "game/test_fps_hospital_motion.h"
#include "game/test_fps_monster.h"
#include "game/test_fps_monster_visuals.h"
#include "game/test_fps_monster_animation.h"
#include "game/test_fps_monster_navigation.h"
#include "game/test_fps_navigation_graph.h"
#include "game/test_fps_hospital.h"
#include "game/test_fps_room_light.h"
#include "game/test_fps_graffiti.h"
#include "game/test_fps_scare_director.h"
#include "game/test_fps_noise_field.h"
#include "game/test_fps_binoculars.h"
#include "game/test_fps_thermal_pass.h"
#include "game/test_fps_build_wall.h"
#include "game/test_fps_scene_bindings.h"
#include "game/test_fps_scene_identity.h"
#include "game/test_fps_scene_entity_codec.h"
#include "game/test_fps_scene_json.h"
#include "game/test_fps_interaction_focus.h"
#include "game/test_fps_interaction_state.h"
#include "game/test_fps_hinged_object.h"
#include "game/test_fps_hand_interaction.h"
#include "game/test_fps_gurney_interaction.h"
#include "game/test_fps_gurney_geometry.h"
#include "game/test_fps_gurney_mobility.h"
#include "game/test_fps_ui_renderer.h"
#include "game/test_fps_ui_hud_widgets.h"
#include "game/test_fps_ui_ink_bounds.h"
#include "game/test_fps_ui_theme.h"
#include "game/test_fps_hud_layout.h"
#include "game/test_fps_minimap.h"
#include "game/test_fps_ui_minimap.h"
#include "game/test_fps_minimap_floorplan.h"
#include "game/test_fps_ui_loadout.h"
#include "game/test_fps_ui_menu.h"
#include "game/test_fps_ui_menu_draw.h"
#include "game/test_fps_ui_preferences.h"
#include "game/test_fps_settings.h"
#include "game/test_fps_settings_store.h"
#include "game/test_fps_settings_apply.h"
#include "game/test_fps_ui_perf_overlay.h"
#include "game/test_fps_ui_settings_view.h"
#include "game/test_fps_ui_settings_view_draw.h"
#include "game/test_fps_save_slots.h"
#include "game/test_fps_input_menu.h"
#include "game/test_fps_input_settings.h"
#include "game/test_fps_ui_palette.h"
#include "game/test_fps_ui_frontend.h"
#include "game/test_fps_ui_hud_pass.h"
#include "game/test_fps_ui_shop_view.h"
#include "game/test_fps_ui_settings_layout.h"
#include "game/test_fps_interaction_tuning.h"
#include "game/test_fps_gurney_profile.h"
#include "game/test_fps_ui_feedback.h"
#include "game/test_fps_weapon_pickups.h"
#include "game/test_fps_physical_carrying.h"
#include "game/test_fps_ai_perception.h"
#include "game/test_fps_economy.h"
#include "game/test_fps_monster_scaling.h"
#include "game/test_fps_shop.h"
#include "game/test_fps_ui_cards.h"
#include "game/test_fps_weapon_thumbnails.h"

#include "game/test_fps_interaction_actions.h"

#include "game/test_fps_ceiling_light.h"

void test_suites_fps_world_register(TestRunner *runner)
{
    test_fps_ceiling_light_register_suite(runner);
    test_fps_interaction_actions_register_suite(runner);
    test_fps_surface_query_register_suite(runner);
    test_fps_hospital_props_register_suite(runner);
    test_fps_level_settings_register_suite(runner);
    test_fps_monster_world_register_suite(runner);
    test_fps_monster_spawn_register_suite(runner);
    test_fps_monster_simulation_register_suite(runner);
    test_fps_hospital_geometry_register_suite(runner);
    test_fps_hospital_motion_register_suite(runner);
    test_fps_monster_register_suite(runner);
    test_fps_monster_visuals_register_suite(runner);
    test_fps_monster_animation_register_suite(runner);
    test_fps_monster_navigation_register_suite(runner);
    test_fps_navigation_graph_register_suite(runner);
    test_fps_hospital_register_suite(runner);
    test_fps_room_light_register_suite(runner);
    test_fps_graffiti_register_suite(runner);
    test_fps_scare_director_register_suite(runner);
    test_fps_noise_field_register_suite(runner);
    test_fps_binoculars_register_suite(runner);
    test_fps_thermal_pass_register_suite(runner);
    test_fps_build_wall_register_suite(runner);
    test_fps_scene_bindings_register_suite(runner);
    test_fps_scene_identity_register_suite(runner);
    test_fps_scene_entity_codec_register_suite(runner);
    test_fps_scene_json_register_suite(runner);
    test_fps_interaction_focus_register_suite(runner);
    test_fps_interaction_state_register_suite(runner);
    test_fps_hinged_object_register_suite(runner);
    test_fps_hand_interaction_register_suite(runner);
    test_fps_gurney_interaction_register_suite(runner);
    test_fps_gurney_geometry_register_suite(runner);
    test_fps_gurney_mobility_register_suite(runner);
    test_fps_ui_renderer_register_suite(runner);
    test_fps_ui_hud_widgets_register_suite(runner);
    test_fps_ui_ink_bounds_register_suite(runner);
    test_fps_ui_theme_register_suite(runner);
    test_fps_hud_layout_register_suite(runner);
    test_fps_minimap_register_suite(runner);
    test_fps_ui_minimap_register_suite(runner);
    test_fps_minimap_floorplan_register_suite(runner);
    test_fps_ui_loadout_register_suite(runner);
    test_fps_ui_menu_register_suite(runner);
    test_fps_ui_menu_draw_register_suite(runner);
    test_fps_ui_preferences_register_suite(runner);
    test_fps_settings_register_suite(runner);
    test_fps_settings_store_register_suite(runner);
    test_fps_settings_apply_register_suite(runner);
    test_fps_ui_perf_overlay_register_suite(runner);
    test_fps_ui_settings_view_register_suite(runner);
    test_fps_ui_settings_view_draw_register_suite(runner);
    test_fps_save_slots_register_suite(runner);
    test_fps_input_menu_register_suite(runner);
    test_fps_input_settings_register_suite(runner);
    test_fps_ui_palette_register_suite(runner);
    test_fps_ui_frontend_register_suite(runner);
    test_fps_ui_hud_pass_register_suite(runner);
    test_fps_ui_shop_view_register_suite(runner);
    test_fps_ui_settings_layout_register_suite(runner);
    test_fps_interaction_tuning_register_suite(runner);
    test_fps_gurney_profile_register_suite(runner);
    test_fps_ui_feedback_register_suite(runner);
    test_fps_weapon_pickups_register_suite(runner);
    test_fps_physical_carrying_register_suite(runner);
    test_fps_ai_perception_register_suite(runner);
    test_fps_economy_register_suite(runner);
    test_fps_monster_scaling_register_suite(runner);
    test_fps_shop_register_suite(runner);
    test_fps_ui_cards_register_suite(runner);
    test_fps_weapon_thumbnails_register_suite(runner);
}
