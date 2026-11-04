#ifndef TEST_FPS_GPU_FIXTURE_DEFS_H
#define TEST_FPS_GPU_FIXTURE_DEFS_H

#define TEST_GPU_SHADER_BYTES {3U,2U,35U,7U}
#define TEST_GPU_OBJ "v 0 0 0\nv 1 0 0\nv 0 1 1\nf 1 2 3\n"
#define TEST_GPU_SHADER_DIRECTORY "spirv/"
#define TEST_GPU_FIXTURE_DIMENSION 64U
#define TEST_GPU_DISPLAY_WIDTH 1920U
#define TEST_GPU_DISPLAY_HEIGHT 1080U
#define TEST_GPU_HUD_WIDTH 960U
#define TEST_GPU_HUD_HEIGHT 540U
#define TEST_GPU_FIXTURE_OOM_LIMIT 2048U
#define TEST_GPU_VIEW_SUITE "fps_gpu_view"
#define TEST_GPU_VIEW_CASE "render_mesh_hud_and_minimized"
#define TEST_GPU_VIEW_OOM "initialization_failure_rollback"
#define TEST_GPU_VIEW_SKIN_GUARD "reject_mesh_joint_outside_bound_source_skeleton"
#define TEST_GPU_ASSETS_SUITE "fps_gpu_assets"
#define TEST_GPU_ASSETS_CASE "transactional_resize"
#define TEST_GPU_DRAW_SUITE "fps_gpu_draw"
#define TEST_GPU_DRAW_CASE "world_and_weapon_commands"
#define TEST_GPU_EVENTS_SUITE "fps_game_events"
#define TEST_GPU_EVENTS_CASE "pause_restart_and_weapon_switch"
#define TEST_MESH_GPU_SUITE "renderer.mesh_gpu"
#define TEST_MESH_GPU_CASE "upload_rollback_and_invalid_indices"
#define TEST_MESH_PIPELINE_SUITE "renderer.mesh_pipeline"
#define TEST_MESH_PIPELINE_CASE "shader_pipeline_failures"
#define TEST_RHI_UNIFORMS_SUITE "renderer.rhi_uniforms"
#define TEST_RHI_UNIFORMS_CASE "copied_uniform_payload_and_capacity"

#define TEST_GPU_CONFIG_SCHEME "config"
#define TEST_GPU_RENDER_CONFIG_FILE "fps_renderer.cfg"
#define TEST_GPU_RENDER_SETTINGS "[fps.camera]\nfov_degrees = 65.0\nnear_plane = 0.08\nfar_plane = 250.0\n\n[fps.viewmodel]\nmotion = (8.0, 0.012, 0.006, 30.0)\n\n[fps.hud]\nreference_height = 540\n\n[fps.ak47]\noffset = (0.18, -0.22, 0.65)\nrotation = (0.0, 180.0, 0.0)\nscale = 0.85\n\n[fps.p90]\noffset = (0.18, -0.24, 0.60)\nrotation = (0.0, 180.0, 0.0)\nscale = 0.50\n\n[fps.glock]\noffset = (0.16, -0.20, 0.48)\nrotation = (0.0, 180.0, 0.0)\nscale = 0.25\n\n[fps.knife]\noffset = (0.20, -0.20, 0.45)\nrotation = (0.0, 0.0, 0.0)\nscale = 0.32\n\n[fps.shotgun]\noffset = (0.20, -0.24, 0.70)\nrotation = (0.0, 180.0, 0.0)\nscale = 0.95\n"
#define TEST_GPU_SHADER_MESH_VERTEX "spirv/fps_mesh.vert.spv"
#define TEST_GPU_SHADER_MESH_FRAGMENT "spirv/fps_mesh.frag.spv"
#define TEST_GPU_SHADER_HUD_VERTEX "spirv/fps_hud.vert.spv"
#define TEST_GPU_SHADER_HUD_FRAGMENT "spirv/fps_hud.frag.spv"
#define TEST_GPU_SHADER_SKINNED_VERTEX "spirv/fps_skinned.vert.spv"
#define TEST_GPU_SHADER_SKINNED_FRAGMENT "spirv/fps_skinned.frag.spv"
#define TEST_GPU_SHADER_UI_VERTEX "spirv/ui_batch.vert.spv"
#define TEST_GPU_SHADER_UI_FRAGMENT "spirv/ui_batch.frag.spv"
#define TEST_GPU_FONT_REGULAR "@assets://fonts/noto_sans_regular.fnt"
#define TEST_GPU_FONT_BOLD "@assets://fonts/noto_sans_bold.fnt"
#define TEST_GPU_FONT_BYTES {0x54U, 0x4EU, 0x4FU, 0x46U, 1U, 0U, 0U, 0U, 1U, 0U, 0U, 0U, 0U, 0U, 0x80U, 0x41U, 0U, 0U, 0U, 0U, 0U}
#define TEST_GPU_SHADER_SCHEME "shaders"
#define TEST_GPU_MODEL_ZOMBIE "models/monster_zombie.mesh3d"
#define TEST_GPU_MODEL_AK47 "models/fps_ak47.mesh3d"
#define TEST_GPU_MODEL_P90 "models/fps_p90.mesh3d"
#define TEST_GPU_MODEL_GLOCK "models/fps_glock.mesh3d"
#define TEST_GPU_MODEL_KNIFE "models/fps_knife.mesh3d"
#define TEST_GPU_MODEL_SHOTGUN "models/spas12_shotgun.mesh3d"
#define TEST_GPU_MODEL_ARMS "models/fps_arms_ak47.mesh3d"
#define TEST_GPU_MODEL_ARMS_P90 "models/fps_arms_p90.mesh3d"
#define TEST_GPU_MODEL_ARMS_GLOCK "models/fps_arms_glock.mesh3d"
#define TEST_GPU_MODEL_ARMS_KNIFE "models/fps_arms_knife.mesh3d"
#define TEST_GPU_MODEL_ARMS_SHOTGUN "models/fps_arms_shotgun.mesh3d"
#define TEST_GPU_ASSET_SCHEME "assets"
#define TEST_GPU_LEVEL_BASE "[fps.level]\nroom0 = (0.0, -24.0, 0.0)\nroom1 = (0.0, -8.0, 2.0)\nroom2 = (-20.0, -8.0, 3.0)\nroom3 = (-20.0, 8.0, 3.0)\nroom4 = (0.0, 8.0, 4.0)\nroom5 = (20.0, 8.0, 2.0)\nroom6 = (20.0, 24.0, 3.0)\nroom7 = (0.0, 24.0, 5.0)\ndoor0 = (0.0, -16.0)\ndoor1 = (-10.0, -8.0)\ndoor2 = (-20.0, 0.0)\ndoor3 = (-10.0, 8.0)\ndoor4 = (0.0, 0.0)\ndoor5 = (10.0, 8.0)\ndoor6 = (20.0, 16.0)\ndoor7 = (10.0, 24.0)\n\n[fps.props.gurney]\nplacement = (-3.0, 4.0, 90.0, 1.0)\ndimensions = (1.11048474, 0.87473073, 2.34114358)\n\n[fps.props.vending]\nplacement = (5.0, 6.0, 180.0, 1.0)\ndimensions = (1.09840240, 2.16093459, 1.18581657)\n"
#define TEST_GPU_NAV_SETTINGS "[fps.navigation]\nwaypoint_reach = 0.35\ntarget_displacement = 1.5\nstuck_timeout = 1.0\nstuck_speed = 0.1\navoidance_force = 1.2\nclearance = 0.6\n"
#define TEST_GPU_LEVEL_SETTINGS TEST_GPU_LEVEL_BASE TEST_GPU_NAV_SETTINGS
#define TEST_GPU_ASSET_MANIFEST "[asset.fps_zombie]\ntype=\"mesh_3d\"\nuri=\"@assets://models/monster_zombie.mesh3d\"\n[asset.fps_zombie_albedo]\ntype=\"texture\"\nuri=\"@assets://models/monster_zombie.tex\"\n[asset.fps_ak47]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_ak47.mesh3d\"\n[asset.fps_ak47_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_ak47.tex\"\n[asset.fps_p90]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_p90.mesh3d\"\n[asset.fps_p90_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_p90.tex\"\n[asset.fps_glock]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_glock.mesh3d\"\n[asset.fps_glock_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_glock.tex\"\n[asset.fps_knife]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_knife.mesh3d\"\n[asset.fps_knife_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_knife.tex\"\n[asset.fps_shotgun]\ntype=\"mesh_3d\"\nuri=\"@assets://models/spas12_shotgun.mesh3d\"\n[asset.fps_shotgun_albedo]\ntype=\"texture\"\nuri=\"@assets://models/spas12_shotgun.tex\"\n[asset.fps_arms_ak47]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_arms_ak47.mesh3d\"\n[asset.fps_arms_ak47_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_arms_ak47.tex\"\n[asset.fps_arms_p90]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_arms_p90.mesh3d\"\n[asset.fps_arms_p90_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_arms_p90.tex\"\n[asset.fps_arms_glock]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_arms_glock.mesh3d\"\n[asset.fps_arms_glock_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_arms_glock.tex\"\n[asset.fps_arms_knife]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_arms_knife.mesh3d\"\n[asset.fps_arms_knife_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_arms_knife.tex\"\n[asset.fps_arms_shotgun]\ntype=\"mesh_3d\"\nuri=\"@assets://models/fps_arms_shotgun.mesh3d\"\n[asset.fps_arms_shotgun_albedo]\ntype=\"texture\"\nuri=\"@assets://models/fps_arms_shotgun.tex\"\n[asset.fps_gurney]\ntype=\"mesh_3d\"\nuri=\"@assets://models/hospital_gurney.mesh3d\"\n[asset.fps_gurney_albedo]\ntype=\"texture\"\nuri=\"@assets://models/hospital_gurney.tex\"\n[asset.fps_vending]\ntype=\"mesh_3d\"\nuri=\"@assets://models/hospital_vending.mesh3d\"\n[asset.fps_vending_albedo]\ntype=\"texture\"\nuri=\"@assets://models/hospital_vending.tex\"\n[asset.fps_arms_skel]\ntype=\"skeleton\"\nuri=\"@assets://models/fps_arms.skel\"\n[asset.fps_arms_smesh]\ntype=\"skinned_mesh\"\nuri=\"@assets://models/fps_arms.smesh\"\n[asset.fps_arms_clip_idle]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_idle.sclip\"\n[asset.fps_arms_clip_fire]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_fire.sclip\"\n[asset.fps_arms_clip_equip]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_equip.sclip\"\n[asset.fps_arms_clip_knife]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_knife.sclip\"\n[asset.fps_arms_clip_reload]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_reload.sclip\"\n[asset.fps_arms_clip_reach]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_reach.sclip\"\n[asset.fps_arms_clip_grasp]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_arms_grasp.sclip\"\n[asset.fps_zombie_skel]\ntype=\"skeleton\"\nuri=\"@assets://models/fps_zombie.skel\"\n[asset.fps_zombie_smesh]\ntype=\"skinned_mesh\"\nuri=\"@assets://models/fps_zombie.smesh\"\n[asset.fps_zombie_clip_idle]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_idle.sclip\"\n[asset.fps_zombie_clip_walk]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_walk.sclip\"\n[asset.fps_zombie_clip_chase]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_chase.sclip\"\n[asset.fps_zombie_clip_attack]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_attack.sclip\"\n[asset.fps_zombie_clip_hit]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_hit.sclip\"\n[asset.fps_zombie_clip_death]\ntype=\"skeletal_clip\"\nuri=\"@assets://animations/fps_zombie_death.sclip\"\n[asset.fps_fridge]\ntype=\"mesh_3d\"\nuri=\"@assets://models/hospital_fridge.mesh3d\"\n[asset.fps_fridge_albedo]\ntype=\"texture\"\nuri=\"@assets://models/hospital_fridge.tex\"\n[asset.fps_fridge_door]\ntype=\"mesh_3d\"\nuri=\"@assets://models/hospital_fridge_door.mesh3d\"\n[asset.fps_fridge_door_albedo]\ntype=\"texture\"\nuri=\"@assets://models/hospital_fridge_door.tex\"\n"
#define TEST_GPU_MANIFEST_SCHEME "manifests"
#define TEST_GPU_MANIFEST_FILE "fps_assets.manifest"
#define TEST_GPU_MODEL_GURNEY "models/hospital_gurney.mesh3d"
#define TEST_GPU_MODEL_VENDING "models/hospital_vending.mesh3d"
#define TEST_GPU_MODEL_FRIDGE "models/hospital_fridge.mesh3d"
#define TEST_GPU_MODEL_FRIDGE_DOOR "models/hospital_fridge_door.mesh3d"
#define TEST_GPU_COOKED_MESH {77U,69U,83U,72U,51U,68U,48U,49U,1U,0U,0U,0U,3U,0U,0U,0U,3U,0U,0U,0U,1U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,0U,0U,1U,0U,0U,0U,2U,0U,0U,0U,0U,0U,0U,0U,3U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U,128U,63U,0U,0U,128U,63U,0U,0U,128U,63U}
#define TEST_GPU_ALBEDO_TEXTURE {84U,69U,88U,84U,1U,0U,0U,0U,1U,0U,0U,0U,4U,0U,0U,0U,255U,255U,255U,255U}
#define TEST_GPU_ALBEDO_PATHS {"@assets://models/monster_zombie.tex","@assets://models/fps_ak47.tex","@assets://models/fps_p90.tex","@assets://models/fps_glock.tex","@assets://models/fps_knife.tex","@assets://models/spas12_shotgun.tex","@assets://models/fps_arms_ak47.tex","@assets://models/fps_arms_p90.tex","@assets://models/fps_arms_glock.tex","@assets://models/fps_arms_knife.tex","@assets://models/fps_arms_shotgun.tex","@assets://models/hospital_gurney.tex","@assets://models/hospital_vending.tex","@assets://models/hospital_fridge.tex","@assets://models/hospital_fridge_door.tex"}
#define TEST_GPU_ANIMATION_URIS {"@assets://models/fps_arms.skel","@assets://models/fps_arms.smesh","@assets://animations/fps_arms_idle.sclip","@assets://animations/fps_arms_fire.sclip","@assets://animations/fps_arms_equip.sclip","@assets://animations/fps_arms_knife.sclip","@assets://animations/fps_arms_reload.sclip","@assets://animations/fps_arms_reach.sclip","@assets://animations/fps_arms_grasp.sclip","@assets://models/fps_zombie.skel","@assets://models/fps_zombie.smesh","@assets://animations/fps_zombie_idle.sclip","@assets://animations/fps_zombie_walk.sclip","@assets://animations/fps_zombie_chase.sclip","@assets://animations/fps_zombie_attack.sclip","@assets://animations/fps_zombie_hit.sclip","@assets://animations/fps_zombie_death.sclip"}
#define TEST_GPU_ANIMATION_SETTINGS "[fps.animation]\nblend_seconds = 0.12\n"
#define FPS_TEST_PALETTE_ELEMENTS 16U
#endif
