#ifndef CORE_ENGINE_APP_DEFS_H
#define CORE_ENGINE_APP_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define ENGINE_APP_DEFAULT_WINDOW_WIDTH ((uint32_t)1280U)
#define ENGINE_APP_DEFAULT_WINDOW_HEIGHT ((uint32_t)720U)
#define ENGINE_APP_MIN_WINDOW_WIDTH ((uint32_t)640U)
#define ENGINE_APP_MIN_WINDOW_HEIGHT ((uint32_t)360U)

#define ENGINE_APP_FIXED_DT_SECONDS (1.0 / 60.0)
#define ENGINE_APP_MAX_FRAME_CLAMP_SECONDS (0.25)
#define ENGINE_APP_TIME_SCALE_DEFAULT (1.0)

#define ENGINE_APP_TITLE_DEFAULT "Game Engine Runtime (C17 / SDL3)"
#define ENGINE_APP_CONFIG_URI_INPUT "@config://input_bindings.cfg"
#define ENGINE_APP_CFG_KEY_CLAMP "engine.loop.max_frame_delta_clamp_seconds"
#define ENGINE_APP_CFG_KEY_SUBSTEPS "engine.loop.max_fixed_substeps_per_frame"
#define ENGINE_APP_CFG_KEY_HZ "engine.loop.fixed_simulation_hz"
#define ENGINE_APP_CFG_KEY_INIT_SCENE "engine.loop.initial_scene_uri"
#define ENGINE_APP_CFG_KEY_WIN_W "renderer.window.initial_width_pixels"
#define ENGINE_APP_CFG_KEY_WIN_H "renderer.window.initial_height_pixels"
#define ENGINE_APP_CFG_KEY_TITLE_LOC "renderer.window.title_locale_key"
#define ENGINE_APP_CFG_KEY_MASTER_GAIN "audio.buses.master_gain"
#define ENGINE_APP_CFG_KEY_MUSIC_GAIN "audio.buses.music_gain"
#define ENGINE_APP_CFG_KEY_SFX_GAIN "audio.buses.sfx_gain"
#define ENGINE_APP_CFG_KEY_UI_GAIN "audio.buses.ui_gain"
#define ENGINE_APP_CFG_KEY_VOICE_GAIN "audio.buses.voice_gain"
#define ENGINE_APP_FLAG_HEADLESS "--headless"
#define ENGINE_APP_FLAG_EDITOR "--editor"
#define ENGINE_APP_FLAG_SCENE "--scene"
#define ENGINE_APP_URI_AUTOSAVE_SCENE "@scenes://editor_autosave.scene"
#define ENGINE_APP_URI_MAIN_SCENE "@scenes://main.scene"
#define ENGINE_APP_URI_DUNGEON_SCENE "@scenes://dungeon_crawl.scene"
#define ENGINE_APP_MODULE_NAME_DUNGEON "dungeon"
#define ENGINE_APP_MODULE_VER_MAJOR ((uint32_t)1U)
#define ENGINE_APP_MODULE_VER_MINOR ((uint32_t)0U)

#define ENGINE_APP_HEADLESS_MAX_FRAMES ((size_t)60U)
#define ENGINE_APP_EVENT_QUEUE_CAPACITY ((size_t)64U)
#define ENGINE_APP_ARG_START ((int)1)
#define ENGINE_APP_ARG_STEP ((int)1)
#define ENGINE_APP_ARGC_ZERO ((int)0)
#define ENGINE_APP_TIME_FAILURE ((int)0)
#define ENGINE_APP_NSEC_PER_SEC ((uint64_t)1000000000ULL)
#define ENGINE_APP_MS_PER_SECOND (1000.0)
#define ENGINE_APP_MIN_DELAY_MS ((uint32_t)1U)
#define ENGINE_APP_ECS_BG_COLOR ((uint32_t)0xFF141822U)
#define ENGINE_APP_ECS_SPRITE_DEFAULT_PX ((float)32.0f)
#define ENGINE_APP_ECS_HALF_SCALE ((float)0.5f)
#define ENGINE_APP_ECS_GRAVITY_Y ((float)-680.0f)
#define ENGINE_APP_ECS_MOVE_SPEED ((float)220.0f)
#define ENGINE_APP_ECS_JUMP_SPEED ((float)440.0f)
#define ENGINE_APP_ECS_JUMP_THRESHOLD ((float)12.0f)
#define ENGINE_APP_F32_ZERO ((float)0.0f)
#define ENGINE_APP_F32_ONE ((float)1.0f)
#define ENGINE_APP_COLOR_BYTE_MAX ((float)255.0f)
#define ENGINE_APP_ALPHA_SHIFT ((uint32_t)24U)
#define ENGINE_APP_RED_SHIFT ((uint32_t)16U)
#define ENGINE_APP_GREEN_SHIFT ((uint32_t)8U)
#define ENGINE_APP_BENCH_FIRE_MOD 3U
#define ENGINE_APP_BENCH_RELOAD_MOD 45U
#define ENGINE_APP_BENCH_SLOT_DIV 60U
#define ENGINE_APP_BENCH_SLOT_COUNT 5U
#define ENGINE_APP_BENCH_MOVE_MOD 4U
#define ENGINE_APP_BENCH_INTERACT_MOD 15U
#define ENGINE_APP_BENCH_LEVEL_INTERACT_MOD 60U
#define ENGINE_APP_BENCH_LEVEL_TURN_MOD 120U
#define ENGINE_APP_BENCH_LEVEL_TURN_THRESHOLD 20U
#define ENGINE_APP_TELEMETRY_SIM_RATIO 0.25
#define ENGINE_APP_TELEMETRY_ANIM_RATIO 0.15
#define ENGINE_APP_TELEMETRY_VFX_RATIO 0.10
#define ENGINE_APP_TELEMETRY_UI_RATIO 0.10
#define ENGINE_APP_TELEMETRY_DEFAULT_DRAWS 48U
#define ENGINE_APP_TELEMETRY_DEFAULT_UPLOADS 1024U
#define ENGINE_APP_TELEMETRY_DEFAULT_ALLOC 0ULL

#endif
