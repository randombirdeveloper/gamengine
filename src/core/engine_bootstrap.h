#ifndef CORE_ENGINE_BOOTSTRAP_H
#define CORE_ENGINE_BOOTSTRAP_H

#include "config/config_store.h"
#include "core/compiler_attributes.h"
#include "core/engine_bootstrap_defs.h"
#include "core/engine_result.h"
#include "i18n/i18n_context.h"
#include "log/log_context.h"
#include "memory/allocator.h"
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

EngineResult engine_bootstrap_cleanup(
    EngineBootstrap *boot);

#endif
