#include "test_suites_fps_combat.h"
#include "game/test_fps_save_slot_state.h"
#include "game/test_fps_game_aim.h"
#include "game/test_fps_build_placement.h"
#include "game/test_fps_build_fragments.h"
#include "game/test_fps_build_wall_spatial.h"
#include "game/test_fps_game_item_actions.h"
#include "game/test_fps_monster_hearing.h"

#include "game/test_fps_decal_geometry.h"
#include "game/test_fps_impact_pool.h"
#include "game/test_fps_muzzle_effects.h"
#include "game/test_fps_recoil.h"
#include "game/test_fps_hud_model.h"
#include "game/test_fps_training_target.h"
#include "game/test_fps_shot.h"
#include "game/test_fps_shot_apply.h"
#include "game/test_fps_weapon_pose.h"
#include "game/test_fps_weapon_settings.h"
#include "game/test_fps_combat.h"
#include "game/test_fps_magazine_props.h"
#include "game/test_fps_melee.h"
#include "game/test_fps_reload_state.h"
#include "game/test_fps_reload_timeline.h"
#include "game/test_fps_viewmodel_anim.h"
#include "game/test_fps_weapon.h"
#include "game/test_fps_throwable_tuning.h"
#include "game/test_fps_throwables.h"
#include "game/test_fps_game_items.h"
#include "game/test_fps_aim.h"
#include "game/test_fps_aim_rules.h"
#include "game/test_fps_aim_tuning.h"
#include "game/test_fps_aim_optics.h"
#include "game/test_fps_aim_modifiers.h"
#include "game/test_fps_hit_zone.h"
#include "game/test_fps_viewmodel_ads.h"
#include "game/test_fps_scope_overlay.h"
#include "game/test_fps_scope_reticle.h"
#include "game/test_fps_scope_sway.h"
#include "game/test_fps_weapon_inspect.h"

void test_suites_fps_combat_register(TestRunner *runner)
{
    test_fps_save_slot_state_register_suite(runner);
    test_fps_game_aim_register_suite(runner);
    test_fps_build_placement_register_suite(runner);
    test_fps_build_fragments_register_suite(runner);
    test_fps_build_wall_spatial_register_suite(runner);
    test_fps_game_item_actions_register_suite(runner);
    test_fps_monster_hearing_register_suite(runner);

    test_fps_decal_geometry_register_suite(runner);
    test_fps_impact_pool_register_suite(runner);
    test_fps_muzzle_effects_register_suite(runner);
    test_fps_recoil_register_suite(runner);
    test_fps_hud_model_register_suite(runner);
    test_fps_training_target_register_suite(runner);
    test_fps_shot_register_suite(runner);
    test_fps_shot_apply_register_suite(runner);
    test_fps_weapon_pose_register_suite(runner);
    test_fps_weapon_settings_register_suite(runner);
    test_fps_combat_register_suite(runner);
    test_fps_magazine_props_register_suite(runner);
    test_fps_melee_register_suite(runner);
    test_fps_reload_state_register_suite(runner);
    test_fps_reload_timeline_register_suite(runner);
    test_fps_viewmodel_anim_register_suite(runner);
    test_fps_weapon_register_suite(runner);
    test_fps_throwable_tuning_register_suite(runner);
    test_fps_throwables_register_suite(runner);
    test_fps_game_items_register_suite(runner);
    test_fps_aim_register_suite(runner);
    test_fps_aim_rules_register_suite(runner);
    test_fps_aim_tuning_register_suite(runner);
    test_fps_aim_optics_register_suite(runner);
    test_fps_aim_modifiers_register_suite(runner);
    test_fps_hit_zone_register_suite(runner);
    test_fps_viewmodel_ads_register_suite(runner);
    test_fps_scope_overlay_register_suite(runner);
    test_fps_scope_reticle_register_suite(runner);
    test_fps_scope_sway_register_suite(runner);
    test_fps_weapon_inspect_register_suite(runner);
}
