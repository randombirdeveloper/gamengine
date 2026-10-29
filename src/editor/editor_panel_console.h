#ifndef EDITOR_PANEL_CONSOLE_H
#define EDITOR_PANEL_CONSOLE_H

#include "editor/editor_defs.h"

typedef struct EditorConsoleEntry
{
    char message[EDITOR_CONSOLE_MSG_MAX_LEN];
    EditorConsoleSeverity severity;
    uint64_t timestamp_ticks;
} EditorConsoleEntry;

typedef struct EditorPanelConsole
{
    Allocator *allocator;
    uint32_t entry_count;
    EditorConsoleEntry entries[EDITOR_CONSOLE_MAX_ENTRIES];
    uint32_t severity_mask;
    bool auto_scroll;
} EditorPanelConsole;

EngineResult editor_panel_console_init(
    EditorPanelConsole *panel,
    Allocator *allocator);

EngineResult editor_panel_console_cleanup(
    EditorPanelConsole *panel);

EngineResult editor_panel_console_log(
    EditorPanelConsole *panel,
    const char *message,
    EditorConsoleSeverity severity,
    uint64_t timestamp);

EngineResult editor_panel_console_clear(
    EditorPanelConsole *panel);

EngineResult editor_panel_console_set_severity_mask(
    EditorPanelConsole *panel,
    uint32_t mask);

EngineResult editor_panel_console_get_entry(
    const EditorPanelConsole *panel,
    uint32_t index,
    const EditorConsoleEntry **out_entry);

EngineResult editor_panel_console_get_count(
    const EditorPanelConsole *panel,
    uint32_t *out_count);

#endif
