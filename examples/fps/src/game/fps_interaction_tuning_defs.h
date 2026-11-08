#ifndef GAME_FPS_INTERACTION_TUNING_DEFS_H
#define GAME_FPS_INTERACTION_TUNING_DEFS_H

#define FPS_INTERACTION_TUNING_URI "@config://fps_interactions.cfg"

#define FPS_TUNING_KEY_MAG_LIFETIME "fps.magazine.lifetime_seconds"
#define FPS_TUNING_KEY_MAG_GRAVITY "fps.magazine.gravity"
#define FPS_TUNING_KEY_MAG_DRAG "fps.magazine.drag"
#define FPS_TUNING_KEY_MAG_BOUNCE "fps.magazine.bounce"
#define FPS_TUNING_KEY_MAG_FLOOR "fps.magazine.floor_y"
#define FPS_TUNING_KEY_MAG_RAY_OFFSET "fps.magazine.ray_origin_offset_y"
#define FPS_TUNING_KEY_MAG_RAY_DISTANCE "fps.magazine.ray_max_distance"

#define FPS_TUNING_KEY_HAND_REACH "fps.hand.reach_seconds"
#define FPS_TUNING_KEY_HAND_GRASP "fps.hand.grasp_seconds"
#define FPS_TUNING_KEY_HAND_MOVE "fps.hand.move_leaf_seconds"
#define FPS_TUNING_KEY_HAND_LOCKED "fps.hand.locked_jiggle_seconds"
#define FPS_TUNING_KEY_HAND_RELEASE "fps.hand.release_seconds"

#define FPS_TUNING_KEY_GURNEY_APPROACH "fps.gurney.approach_seconds"
#define FPS_TUNING_KEY_GURNEY_LOWER "fps.gurney.lowering_seconds"
#define FPS_TUNING_KEY_GURNEY_RISE "fps.gurney.rising_seconds"
#define FPS_TUNING_KEY_GURNEY_GRAB_HOLD "fps.gurney.grab_hold_seconds"
#define FPS_TUNING_KEY_GURNEY_PUSH_SPEED "fps.gurney.push_speed"
#define FPS_TUNING_KEY_GURNEY_PULL_SPEED "fps.gurney.pull_speed"
#define FPS_TUNING_KEY_GURNEY_FAST_SPEED "fps.gurney.fast_push_speed"
#define FPS_TUNING_KEY_GURNEY_TURN_SPEED "fps.gurney.turn_degrees_per_second"
#define FPS_TUNING_KEY_GURNEY_SHOVE_SPEED "fps.gurney.shove_speed"
#define FPS_TUNING_KEY_GURNEY_DECEL "fps.gurney.rolling_deceleration"
#define FPS_TUNING_KEY_GURNEY_WHEEL_SOUND "fps.gurney.wheel_sound_radius"
#define FPS_TUNING_KEY_GURNEY_IMPACT_SOUND "fps.gurney.impact_sound_radius"
#define FPS_TUNING_KEY_GURNEY_SOUND_SECONDS "fps.gurney.sound_seconds"
#define FPS_TUNING_KEY_GURNEY_HIDE_EYE "fps.gurney.hide_eye_height"
#define FPS_TUNING_KEY_GURNEY_GRAB_DISTANCE "fps.gurney.grab_distance"
#define FPS_TUNING_KEY_GURNEY_IMPACT_DISTANCE "fps.gurney.impact_distance"
#define FPS_TUNING_KEY_GURNEY_BED_BOTTOM "fps.gurney.bed_bottom_ratio"
#define FPS_TUNING_KEY_GURNEY_BED_THICKNESS "fps.gurney.bed_thickness_ratio"
#define FPS_TUNING_KEY_GURNEY_CHASSIS_HEIGHT "fps.gurney.chassis_height_ratio"
#define FPS_TUNING_KEY_GURNEY_WHEEL_RADIUS "fps.gurney.wheel_radius_ratio"
#define FPS_TUNING_KEY_GURNEY_HIDE_CLEARANCE "fps.gurney.hide_clearance"

#define FPS_TUNING_KEY_ENERGY_MAX "fps.energy.maximum"
#define FPS_TUNING_KEY_ENERGY_SPRINT "fps.energy.sprint_drain_per_second"
#define FPS_TUNING_KEY_ENERGY_JUMP "fps.energy.jump_cost"
#define FPS_TUNING_KEY_ENERGY_PUSH "fps.energy.push_drain_per_second"
#define FPS_TUNING_KEY_ENERGY_FAST_PUSH "fps.energy.fast_push_drain_per_second"
#define FPS_TUNING_KEY_ENERGY_SHOVE "fps.energy.shove_cost"
#define FPS_TUNING_KEY_ENERGY_DELAY "fps.energy.recovery_delay_seconds"
#define FPS_TUNING_KEY_ENERGY_IDLE "fps.energy.idle_recovery_per_second"
#define FPS_TUNING_KEY_ENERGY_WALK "fps.energy.walk_recovery_per_second"
#define FPS_TUNING_KEY_ENERGY_BED "fps.energy.bed_recovery_per_second"
#define FPS_TUNING_KEY_ENERGY_SETTLE "fps.energy.bed_settle_seconds"
#define FPS_TUNING_KEY_ENERGY_LOW "fps.energy.low_threshold"
#define FPS_TUNING_KEY_ENERGY_ENTER "fps.energy.exhausted_enter"
#define FPS_TUNING_KEY_ENERGY_EXIT "fps.energy.exhausted_exit"
#define FPS_TUNING_KEY_ENERGY_MIN_WALK "fps.energy.minimum_walk_multiplier"
#define FPS_TUNING_KEY_ENERGY_MELEE "fps.energy.melee_cost"
#define FPS_TUNING_KEY_ENERGY_BREATH "fps.energy.breath_drain_per_second"

#define FPS_TUNING_KEY_THROW_GRAVITY "fps.throwable.gravity"
#define FPS_TUNING_KEY_THROW_DRAG "fps.throwable.drag"
#define FPS_TUNING_KEY_THROW_BOUNCE "fps.throwable.bounce"
#define FPS_TUNING_KEY_THROW_FLOOR "fps.throwable.floor_y"
#define FPS_TUNING_KEY_GRENADE_SPEED "fps.throwable.grenade_throw_speed"
#define FPS_TUNING_KEY_GRENADE_UP "fps.throwable.grenade_upward_speed"
#define FPS_TUNING_KEY_GRENADE_FUSE "fps.throwable.grenade_fuse_seconds"
#define FPS_TUNING_KEY_FLASH_SPEED "fps.throwable.flash_throw_speed"
#define FPS_TUNING_KEY_FLASH_UP "fps.throwable.flash_upward_speed"
#define FPS_TUNING_KEY_FLASH_FUSE "fps.throwable.flash_fuse_seconds"
#define FPS_TUNING_KEY_GRENADE_RADIUS "fps.throwable.grenade_radius"
#define FPS_TUNING_KEY_FLASH_RADIUS "fps.throwable.flash_radius"
#define FPS_TUNING_KEY_FLASH_SECONDS "fps.throwable.flash_seconds"
#define FPS_TUNING_KEY_THROW_SCALE "fps.throwable.model_scale"
#define FPS_TUNING_KEY_FLASH_OCCLUDED "fps.throwable.flash_occluded_factor"
#define FPS_TUNING_KEY_FLASH_FACING "fps.throwable.flash_facing_weight"
#define FPS_TUNING_KEY_MONSTER_BLIND_SEC "fps.throwable.monster_blind_seconds"
#define FPS_TUNING_KEY_MONSTER_BLIND_SPD "fps.throwable.monster_blind_speed_factor"
#define FPS_TUNING_KEY_MONSTER_BLIND_MIN "fps.throwable.monster_blind_min_falloff"
#define FPS_TUNING_KEY_GRENADE_LIGHT_RAD "fps.throwable.grenade_light_radius"
#define FPS_TUNING_KEY_GRENADE_LIGHT_SEC "fps.throwable.grenade_light_seconds"
#define FPS_TUNING_KEY_GRENADE_SHAKE_AMP "fps.throwable.grenade_shake_amplitude_degrees"
#define FPS_TUNING_KEY_GRENADE_SHAKE_SEC "fps.throwable.grenade_shake_seconds"
#define FPS_TUNING_KEY_GRENADE_SHAKE_RAD "fps.throwable.grenade_shake_radius"
#define FPS_TUNING_KEY_FLASH_LIGHT_RAD "fps.throwable.flash_light_radius"
#define FPS_TUNING_KEY_FLASH_SPHERE_SEC "fps.throwable.flash_sphere_seconds"
#define FPS_TUNING_KEY_AUDIBLE_RAD "fps.throwable.audible_radius"

#define FPS_TUNING_KEY_GRENADE_DAMAGE "fps.throwable.grenade_damage"
#define FPS_TUNING_KEY_GRENADE_COUNT "fps.throwable.initial_grenades"
#define FPS_TUNING_KEY_FLASH_COUNT "fps.throwable.initial_flashes"
#define FPS_TUNING_KEY_GRENADE_PARTICLES "fps.throwable.grenade_particle_count"

#define FPS_TUNING_KEY_PICKUP_REACH "fps.pickup.reach_distance"
#define FPS_TUNING_KEY_PICKUP_CONE "fps.pickup.cone_half_angle_degrees"
#define FPS_TUNING_KEY_PICKUP_FORWARD "fps.pickup.forward_offset"
#define FPS_TUNING_KEY_PICKUP_SPACING "fps.pickup.lateral_spacing"
#define FPS_TUNING_KEY_PICKUP_FLOOR "fps.pickup.floor_y"
#define FPS_TUNING_KEY_PICKUP_AMMO "fps.pickup.ammo_amount"

#define FPS_TUNING_KEY_TRICK_DURATION "fps.weapon_trick.duration_seconds"
#define FPS_TUNING_KEY_TRICK_LIFT "fps.weapon_trick.lift_height"
#define FPS_TUNING_KEY_TRICK_TURNS "fps.weapon_trick.spin_turns"
#define FPS_TUNING_KEY_TRICK_RELAX "fps.weapon_trick.relax_ratio"
#define FPS_TUNING_KEY_TRICK_LIFT_R "fps.weapon_trick.lift_ratio"
#define FPS_TUNING_KEY_TRICK_SPIN_R "fps.weapon_trick.spin_ratio"
#define FPS_TUNING_KEY_TRICK_CATCH_R "fps.weapon_trick.catch_ratio"
#define FPS_TUNING_KEY_TRICK_SETTLE_R "fps.weapon_trick.settle_ratio"
#define FPS_TUNING_KEY_TRICK_WRIST "fps.weapon_trick.wrist_pitch_degrees"

#define FPS_TUNING_MIN_DURATION 0.01
#define FPS_TUNING_MAX_DURATION 60.0
#define FPS_TUNING_MIN_GRAVITY 0.0
#define FPS_TUNING_MAX_GRAVITY 100.0
#define FPS_TUNING_MIN_DRAG 0.0
#define FPS_TUNING_MAX_DRAG 1.0
#define FPS_TUNING_MIN_BOUNCE 0.0
#define FPS_TUNING_MAX_BOUNCE 1.0
#define FPS_TUNING_MIN_POSITION (-100.0)
#define FPS_TUNING_MAX_POSITION 100.0
#define FPS_TUNING_MIN_DISTANCE 0.01
#define FPS_TUNING_MAX_DISTANCE 100.0
#define FPS_TUNING_MIN_RATIO 0.0
#define FPS_TUNING_MAX_RATIO 1.0
#define FPS_TUNING_MIN_TURNS 1.0
#define FPS_TUNING_MAX_TURNS 10.0
#define FPS_TUNING_MIN_ANGLE 0.0
#define FPS_TUNING_MAX_ANGLE 90.0

#define FPS_TUNING_FIELD_COUNT 100U
#define FPS_TUNING_U32_FIELD_COUNT 6U
#define FPS_TUNING_MIN_COUNT 0
#define FPS_TUNING_MAX_COUNT 8
#define FPS_TUNING_MIN_DAMAGE 1
#define FPS_TUNING_MAX_DAMAGE 1000
#define FPS_TUNING_MIN_PARTICLES 1
#define FPS_TUNING_MAX_PARTICLES 128
#define FPS_TUNING_MIN_AMMO 1
#define FPS_TUNING_MAX_AMMO 1000

#define FPS_TUNING_KEY_SHOT_INTERVAL "fps.tactical.shot_interval_seconds"
#define FPS_TUNING_KEY_HEARING_RADIUS "fps.tactical.hearing_radius"
#define FPS_TUNING_KEY_CLEAR_SOUND "fps.tactical.clear_sound_ratio"
#define FPS_TUNING_KEY_UNCERTAINTY "fps.tactical.uncertainty_radius"
#define FPS_TUNING_KEY_SEARCH_SECONDS "fps.tactical.search_seconds"
#define FPS_TUNING_KEY_PLACEMENT_DISTANCE "fps.tactical.placement_distance"
#define FPS_TUNING_KEY_FRAGMENT_SECONDS "fps.tactical.fragment_seconds"
#define FPS_TUNING_KEY_FRAGMENT_SPEED "fps.tactical.fragment_speed"
#define FPS_TUNING_KEY_CRACK_GAP "fps.tactical.crack_gap"
#define FPS_TUNING_KEY_REQUIRED_SHOTS "fps.tactical.required_shots"

#endif
