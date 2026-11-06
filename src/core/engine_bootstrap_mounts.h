#ifndef CORE_ENGINE_BOOTSTRAP_MOUNTS_H
#define CORE_ENGINE_BOOTSTRAP_MOUNTS_H
#include "core/engine_bootstrap.h"
ENGINE_NODISCARD EngineResult engine_bootstrap_mount_defaults(EngineBootstrap *bootstrap, bool isolate_writes);
ENGINE_NODISCARD EngineResult engine_bootstrap_mount_project(
    EngineBootstrap *bootstrap,
    StringView project_root,
    bool isolate_writes);
#endif
