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
#define TEST_GPU_FIXTURE_OOM_LIMIT 512U
#define TEST_GPU_VIEW_SUITE "fps_gpu_view"
#define TEST_GPU_VIEW_CASE "render_mesh_hud_and_minimized"
#define TEST_GPU_VIEW_OOM "initialization_failure_rollback"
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
#define TEST_GPU_SHADER_SCHEME "shaders"
#define TEST_GPU_MODEL_ZOMBIE "models/monster_zombie.obj"
#define TEST_GPU_MODEL_AK47 "models/fps_ak47.obj"
#define TEST_GPU_MODEL_P90 "models/fps_p90.obj"
#define TEST_GPU_MODEL_GLOCK "models/fps_glock.obj"
#define TEST_GPU_MODEL_KNIFE "models/fps_knife.obj"
#define TEST_GPU_MODEL_SHOTGUN "models/spas12_shotgun.obj"
#define TEST_GPU_MODEL_ARMS "models/fps_arms_ak47.obj"
#define TEST_GPU_MODEL_ARMS_P90 "models/fps_arms_p90.obj"
#define TEST_GPU_MODEL_ARMS_GLOCK "models/fps_arms_glock.obj"
#define TEST_GPU_MODEL_ARMS_KNIFE "models/fps_arms_knife.obj"
#define TEST_GPU_MODEL_ARMS_SHOTGUN "models/fps_arms_shotgun.obj"
#define TEST_GPU_ASSET_SCHEME "assets"
#define TEST_GPU_LEVEL_SETTINGS "[fps.level]\nroom0 = (0.0, -24.0, 0.0)\nroom1 = (0.0, -8.0, 2.0)\nroom2 = (-20.0, -8.0, 3.0)\nroom3 = (-20.0, 8.0, 3.0)\nroom4 = (0.0, 8.0, 4.0)\nroom5 = (20.0, 8.0, 2.0)\nroom6 = (20.0, 24.0, 3.0)\nroom7 = (0.0, 24.0, 5.0)\ndoor0 = (0.0, -16.0)\ndoor1 = (-10.0, -8.0)\ndoor2 = (-20.0, 0.0)\ndoor3 = (-10.0, 8.0)\ndoor4 = (0.0, 0.0)\ndoor5 = (10.0, 8.0)\ndoor6 = (20.0, 16.0)\ndoor7 = (10.0, 24.0)\n\n[fps.props.gurney]\nplacement = (-3.0, 4.0, 90.0, 1.0)\ndimensions = (1.11048474, 0.87473073, 2.34114358)\n\n[fps.props.vending]\nplacement = (5.0, 6.0, 180.0, 1.0)\ndimensions = (1.09840240, 2.16093459, 1.18581657)\n"
#define TEST_GPU_ASSET_MANIFEST "[asset.fps_zombie]\ntype = \"raw_binary\"\nuri = \"@assets://models/monster_zombie.obj\"\n\n[asset.fps_ak47]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_ak47.obj\"\n\n[asset.fps_p90]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_p90.obj\"\n\n[asset.fps_glock]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_glock.obj\"\n\n[asset.fps_knife]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_knife.obj\"\n\n[asset.fps_shotgun]\ntype = \"raw_binary\"\nuri = \"@assets://models/spas12_shotgun.obj\"\n\n[asset.fps_arms_ak47]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_arms_ak47.obj\"\n\n[asset.fps_arms_p90]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_arms_p90.obj\"\n\n[asset.fps_arms_glock]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_arms_glock.obj\"\n\n[asset.fps_arms_knife]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_arms_knife.obj\"\n\n[asset.fps_arms_shotgun]\ntype = \"raw_binary\"\nuri = \"@assets://models/fps_arms_shotgun.obj\"\n\n[asset.fps_gurney]\ntype = \"raw_binary\"\nuri = \"@assets://models/hospital_gurney.obj\"\n\n[asset.fps_vending]\ntype = \"raw_binary\"\nuri = \"@assets://models/hospital_vending.obj\"\n"
#define TEST_GPU_MANIFEST_SCHEME "manifests"
#define TEST_GPU_MANIFEST_FILE "fps_assets.manifest"
#define TEST_GPU_MODEL_GURNEY "models/hospital_gurney.obj"
#define TEST_GPU_MODEL_VENDING "models/hospital_vending.obj"
#endif
