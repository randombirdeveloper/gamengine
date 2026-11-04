#ifndef TEST_FPS_SKELETAL_ASSETS_DEFS_H
#define TEST_FPS_SKELETAL_ASSETS_DEFS_H
#define TEST_FPS_SKELETAL_SOURCE_ARMS_JOINTS 49U
#define TEST_FPS_SKELETAL_SOURCE_NPC_JOINTS 18U
#define TEST_FPS_SKELETAL_SEAM_EPSILON 0.000001

#define TEST_FPS_SKELETAL_SUITE "game.fps_skeletal_assets"
#define TEST_FPS_SKELETAL_CASE_ARMS "production_arms_skinned_mesh"
#define TEST_FPS_SKELETAL_CASE_ZOMBIE "production_zombie_skinned_mesh"
#define TEST_FPS_SKELETAL_CASE_SKELETON "production_skeleton_and_bind_identity"
#define TEST_FPS_SKELETAL_CASE_CLIPS "production_skeletal_clips"

#define TEST_FPS_SKELETAL_ASSETS_PATH "data/assets"
#define TEST_FPS_SKELETAL_SCHEME_ASSETS "assets"

#define TEST_FPS_SKELETAL_ARMS_SMESH "@assets://models/fps_arms.smesh"
#define TEST_FPS_SKELETAL_ZOMBIE_SMESH "@assets://models/fps_zombie.smesh"
#define TEST_FPS_SKELETAL_ARMS_SKEL "@assets://models/fps_arms.skel"
#define TEST_FPS_SKELETAL_ZOMBIE_SKEL "@assets://models/fps_zombie.skel"
#define TEST_FPS_SKELETAL_ARMS_CLIP_IDLE "@assets://animations/fps_arms_idle.sclip"
#define TEST_FPS_SKELETAL_ARMS_CLIP_FIRE "@assets://animations/fps_arms_fire.sclip"
#define TEST_FPS_SKELETAL_ZOMBIE_CLIP_IDLE "@assets://animations/fps_zombie_idle.sclip"
#define TEST_FPS_SKELETAL_ZOMBIE_CLIP_WALK "@assets://animations/fps_zombie_walk.sclip"

#define TEST_FPS_SKELETAL_MIN_PROD_VERTS 1000U
#define TEST_FPS_SKELETAL_MIN_PROD_INDICES 1000U
#define TEST_FPS_SKELETAL_MIN_JOINTS 5U
#define TEST_FPS_SKELETAL_ARMS_SOCKETS 2U
#define TEST_FPS_SKELETAL_ZOMBIE_SOCKETS 1U
#define TEST_FPS_SKELETAL_MIN_Z_DEPTH 0.5f
#define TEST_FPS_SKELETAL_MIN_Y_HEIGHT 0.8f
#define TEST_FPS_SKELETAL_IDENTITY_TOLERANCE 0.01f

#endif
