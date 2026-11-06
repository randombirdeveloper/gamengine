#include "host/host_history.h"
#include "host/host_internal.h"
#include "core/core_defs.h"

EngineResult host_history_undo(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EditorHistory *history = host_internal_get_history(host);
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return editor_history_undo(history);
}

EngineResult host_history_redo(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EditorHistory *history = host_internal_get_history(host);
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return editor_history_redo(history);
}

bool host_history_can_undo(const EngineHost *host)
{
    if (host == NULL) {
        return false;
    }
    EditorHistory *history = host_internal_get_history((EngineHost *)host);
    return (history != NULL) && editor_history_can_undo(history);
}

bool host_history_can_redo(const EngineHost *host)
{
    if (host == NULL) {
        return false;
    }
    EditorHistory *history = host_internal_get_history((EngineHost *)host);
    return (history != NULL) && editor_history_can_redo(history);
}

EngineResult host_history_clear(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EditorHistory *history = host_internal_get_history(host);
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return editor_history_clear(history);
}

uint32_t host_history_count(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    EditorHistory *history = host_internal_get_history((EngineHost *)host);
    return (history != NULL) ? history->count : HOST_U32_ZERO;
}
