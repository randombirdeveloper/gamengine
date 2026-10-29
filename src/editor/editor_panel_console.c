#include "editor/editor_panel_console.h"
#include <string.h>

static void console_copy_string(
    char *dest,
    size_t dest_size,
    const char *src)
{
    size_t idx = (size_t)EDITOR_U32_ZERO;
    if (dest == NULL || dest_size == (size_t)EDITOR_U32_ZERO) {
        return;
    }
    if (src == NULL) {
        dest[(size_t)EDITOR_U32_ZERO] = (char)EDITOR_U32_ZERO;
        return;
    }
    while (idx + (size_t)EDITOR_U32_ONE < dest_size && src[idx] != (char)EDITOR_U32_ZERO) {
        dest[idx] = src[idx];
        idx += (size_t)EDITOR_U32_ONE;
    }
    dest[idx] = (char)EDITOR_U32_ZERO;
}

EngineResult editor_panel_console_init(
    EditorPanelConsole *panel,
    Allocator *allocator)
{
    if (panel == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelConsole));
    panel->allocator = allocator;
    panel->entry_count = EDITOR_U32_ZERO;
    panel->severity_mask = EDITOR_CONSOLE_MASK_ALL;
    panel->auto_scroll = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_cleanup(
    EditorPanelConsole *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelConsole));
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_log(
    EditorPanelConsole *panel,
    const char *message,
    EditorConsoleSeverity severity,
    uint64_t timestamp)
{
    if (panel == NULL || message == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t idx = panel->entry_count;
    if (idx >= EDITOR_CONSOLE_MAX_ENTRIES) {
        for (uint32_t i = EDITOR_U32_ZERO; i + EDITOR_U32_ONE < EDITOR_CONSOLE_MAX_ENTRIES; ++i) {
            panel->entries[i] = panel->entries[i + EDITOR_U32_ONE];
        }
        idx = EDITOR_CONSOLE_MAX_ENTRIES - EDITOR_U32_ONE;
    } else {
        panel->entry_count += EDITOR_U32_ONE;
    }
    console_copy_string(panel->entries[idx].message, EDITOR_CONSOLE_MSG_MAX_LEN, message);
    panel->entries[idx].severity = severity;
    panel->entries[idx].timestamp_ticks = timestamp;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_clear(
    EditorPanelConsole *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->entry_count = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_set_severity_mask(
    EditorPanelConsole *panel,
    uint32_t mask)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->severity_mask = mask;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_get_entry(
    const EditorPanelConsole *panel,
    uint32_t index,
    const EditorConsoleEntry **out_entry)
{
    if (panel == NULL || index >= panel->entry_count || out_entry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_entry = &panel->entries[index];
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_console_get_count(
    const EditorPanelConsole *panel,
    uint32_t *out_count)
{
    if (panel == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_count = panel->entry_count;
    return ENGINE_RESULT_OK;
}
