#ifndef CORE_ENGINE_BOOTSTRAP_H
#define CORE_ENGINE_BOOTSTRAP_H

#include "audio/audio_engine.h"
#include "config/config_store.h"
#include "core/compiler_attributes.h"
#include "core/engine_bootstrap_defs.h"
#include "core/engine_result.h"
#include "core/time_accumulator.h"
#include "i18n/i18n_context.h"
#include "input/input_manager.h"
#include "log/log_context.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"
#include "vfs/vfs_context.h"

typedef struct EngineBootstrap {
    Allocator *allocator;
    VfsContext vfs;
    bool has_vfs;
    ConfigStore *config_store;
    I18nContext *i18n;
    LogContext *logger;
} EngineBootstrap;

ENGINE_NODISCARD EngineResult engine_bootstrap_init(
    EngineBootstrap *boot,
    Allocator *allocator,
    bool is_headless);

ENGINE_NODISCARD EngineResult engine_bootstrap_init_project(
    EngineBootstrap *boot,
    Allocator *allocator,
    bool is_headless,
    StringView project_root);

EngineResult engine_bootstrap_cleanup(
    EngineBootstrap *boot);

bool engine_bootstrap_check_arg_flag(
    int argc,
    char **argv,
    const char *flag);

const char *engine_bootstrap_get_arg_value(
    int argc,
    char **argv,
    const char *flag);

void engine_bootstrap_apply_app_config(
    const EngineBootstrap *boot,
    TimeAccumulatorConfig *time_cfg,
    PlatformWindowConfig *win_cfg);

void engine_bootstrap_apply_audio_config(
    const EngineBootstrap *boot,
    AudioEngine *audio_engine);

ENGINE_NODISCARD EngineResult engine_bootstrap_create_input(
    const EngineBootstrap *boot,
    Allocator *allocator,
    bool is_headless,
    const char *uri,
    InputManager **out_mgr);

bool engine_bootstrap_ensure_pixel_buffer(
    Allocator *allocator,
    uint32_t **pixels,
    uint32_t *px_w,
    uint32_t *px_h,
    uint32_t win_w,
    uint32_t win_h);

#endif
