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

#define FPS_TUNING_FIELD_COUNT 15U

#endif
