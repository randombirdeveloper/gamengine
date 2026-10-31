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

#endif
