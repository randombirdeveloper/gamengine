#ifndef HOST_HOST_HISTORY_H
#define HOST_HOST_HISTORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"

ENGINE_API ENGINE_NODISCARD EngineResult host_history_undo(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_history_redo(
    EngineHost *host);

ENGINE_API bool host_history_can_undo(
    const EngineHost *host);

ENGINE_API bool host_history_can_redo(
    const EngineHost *host);

ENGINE_API EngineResult host_history_clear(
    EngineHost *host);

ENGINE_API uint32_t host_history_count(
    const EngineHost *host);

#endif
