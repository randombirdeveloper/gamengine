#ifndef GAME_FPS_ANIMATION_PRESENTATION_DEFS_H
#define GAME_FPS_ANIMATION_PRESENTATION_DEFS_H
#define FPS_ANIMATION_ATTACK_MARKER_NAME "attack_hit"
#define FPS_ANIMATION_SETTINGS_URI "@config://fps_animation.cfg"
#define FPS_ANIMATION_BLEND_KEY "fps.animation.blend_seconds"
#define FPS_ANIMATION_MAX_BLEND 2.0
#define FPS_ANIMATION_CRAWLER_PITCH_KEY "fps.animation.crawler_pitch_degrees"
#define FPS_ANIMATION_CRAWLER_LIFT_KEY "fps.animation.crawler_lift"
#define FPS_ANIMATION_CRAWLER_MIN_PITCH 30.0
#define FPS_ANIMATION_CRAWLER_MAX_PITCH 90.0
#define FPS_ANIMATION_CRAWLER_MAX_LIFT 1.0
#define FPS_ANIMATION_ASSET_CAPACITY 64U
#define FPS_ANIMATION_SKELETON_KEYS {"fps_arms_skel", "fps_zombie_skel"}
#define FPS_ANIMATION_CLIP_KEYS {"fps_arms_clip_idle", "fps_arms_clip_fire", "fps_arms_clip_equip", "fps_arms_clip_knife", "fps_arms_clip_reload", "fps_arms_clip_reach", "fps_arms_clip_grasp", "fps_arms_clip_reload_tube", "fps_zombie_clip_idle", "fps_zombie_clip_walk", "fps_zombie_clip_chase", "fps_zombie_clip_attack", "fps_zombie_clip_hit", "fps_zombie_clip_death"}
#define FPS_ARMS_JOINT_LEFT_UPPERARM 8U
#define FPS_ARMS_JOINT_LEFT_FOREARM 10U
#define FPS_ARMS_JOINT_LEFT_HAND 12U
#define FPS_ARMS_SOCKET_MUZZLE 0U
#define FPS_ARMS_SOCKET_GRIP 1U
#define FPS_ARMS_SOCKET_MAGWELL 2U
#endif
