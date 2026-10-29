#ifndef DEBUG_IN_GAME_CONSOLE_H
#define DEBUG_IN_GAME_CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/in_game_console_defs.h"
#include "memory/allocator.h"

typedef EngineResult (*ConsoleCommandFn)(
    void *user_data,
    int argc,
    const char **argv,
    char *out_response,
    size_t response_cap);

typedef struct ConsoleCommand {
    char name[CONSOLE_MAX_NAME_LEN];
    char help[CONSOLE_MAX_HELP_LEN];
    ConsoleCommandFn callback;
    void *user_data;
} ConsoleCommand;

typedef struct InGameConsole {
    Allocator *allocator;
    ConsoleCommand commands[CONSOLE_MAX_COMMANDS];
    size_t command_count;
    char history[CONSOLE_HISTORY_CAPACITY][CONSOLE_MAX_LINE_LEN];
    size_t history_count;
    char output_logs[CONSOLE_OUTPUT_CAPACITY][CONSOLE_MAX_LINE_LEN];
    size_t output_count;
    bool is_visible;
} InGameConsole;

ENGINE_NODISCARD EngineResult in_game_console_create(
    Allocator *allocator,
    InGameConsole **out_console);

EngineResult in_game_console_destroy(
    InGameConsole *console);

ENGINE_NODISCARD EngineResult in_game_console_register_command(
    InGameConsole *console,
    const char *name,
    const char *help,
    ConsoleCommandFn callback,
    void *user_data);

ENGINE_NODISCARD EngineResult in_game_console_execute(
    InGameConsole *console,
    const char *command_line,
    char *out_response,
    size_t response_cap);

void in_game_console_toggle(
    InGameConsole *console);

bool in_game_console_is_visible(
    const InGameConsole *console);

size_t in_game_console_history_count(
    const InGameConsole *console);

size_t in_game_console_output_count(
    const InGameConsole *console);

#endif
