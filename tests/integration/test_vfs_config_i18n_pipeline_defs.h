#ifndef TESTS_INTEGRATION_TEST_VFS_CONFIG_I18N_PIPELINE_DEFS_H
#define TESTS_INTEGRATION_TEST_VFS_CONFIG_I18N_PIPELINE_DEFS_H

#include <stdint.h>

#define TEST_PIPELINE_SUITE_NAME "integration_vfs_config_i18n_pipeline"
#define TEST_CASE_PIPELINE_MOCK_TRIAD_REORDER_AND_LOG "mock_triad_bootstrap_locale_reorder_and_logging"
#define TEST_CASE_PIPELINE_REAL_DATA_PARITY_AND_OOM "real_disk_configs_locale_parity_and_triad_oom"

#define TEST_PIPE_KEY_INTERACT "ui.hud.interact_prompt"
#define TEST_PIPE_PARAM_BINDING "binding_label"
#define TEST_PIPE_PARAM_TARGET "target_name"
#define TEST_PIPE_VAL_KEY_E "E"
#define TEST_PIPE_VAL_TARGET_TR "Kapı"
#define TEST_PIPE_VAL_TARGET_EN "Door"
#define TEST_PIPE_EXP_PROMPT_TR "Kapı ile etkileşime geçmek için [E] tuşuna basın"
#define TEST_PIPE_EXP_PROMPT_EN "Press [E] to interact with Door"

#define TEST_PIPE_LOCALE_TR "tr-TR"
#define TEST_PIPE_LOCALE_EN "en-US"
#define TEST_PIPE_LOG_URI "@user://logs/engine_session.log"
#define TEST_PIPE_LOG_CODE "diag.triad.locale_switched"
#define TEST_PIPE_LOG_FIELD_LOCALE "active_locale"

#define TEST_PIPE_SCHEME_BOOT "bootstrap"
#define TEST_PIPE_SCHEME_CFG "config"
#define TEST_PIPE_SCHEME_LOC "locales"
#define TEST_PIPE_DIR_BOOT "data/bootstrap"
#define TEST_PIPE_DIR_CFG "data/configs"
#define TEST_PIPE_DIR_LOC "data/locales"

#define TEST_PIPE_URI_MOUNTS "@bootstrap://mounts.cfg"
#define TEST_PIPE_URI_MEMORY "@config://memory.cfg"
#define TEST_PIPE_URI_ENGINE "@config://engine.cfg"
#define TEST_PIPE_URI_RENDERER "@config://renderer.cfg"
#define TEST_PIPE_URI_PHYSICS "@config://physics.cfg"
#define TEST_PIPE_URI_AUDIO "@config://audio.cfg"
#define TEST_PIPE_URI_MANIFEST "@locales://locale_manifest.cfg"

#define TEST_PIPE_KEY_WIN_W "renderer.window.initial_width_pixels"
#define TEST_PIPE_KEY_GRAV_2D "physics.world_2d.gravity_vec3"
#define TEST_PIPE_KEY_AUDIO_RATE "audio.device.sample_rate_hz"
#define TEST_PIPE_KEY_PERM_MB "memory.arenas.permanent_arena_megabytes"
#define TEST_PIPE_KEY_MOUNT_CFG "vfs.mounts.config_root"

#define TEST_PIPE_MIN_POS 1.0
#define TEST_PIPE_MAX_BIG 1000000.0
#define TEST_PIPE_GRAV_MIN (-1000.0)
#define TEST_PIPE_GRAV_MAX 1000.0
#define TEST_PIPE_PRIO ((int32_t)10)
#define TEST_PIPE_OOM_MAX_CALLS ((uint64_t)256ULL)

#endif
