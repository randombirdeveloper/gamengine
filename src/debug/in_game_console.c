#include "debug/in_game_console.h"
#include <string.h>
#include "memory/memory_defs.h"

static EngineResult help_callback(
    void *user_data,
    int argc,
    const char **argv,
    char *out_response,
    size_t response_cap)
{
    (void)argc;
    (void)argv;
    InGameConsole *console = (InGameConsole *)user_data;
    if (out_response == NULL || response_cap == CONSOLE_INDEX_ZERO) {
        return ENGINE_RESULT_OK;
    }
    out_response[CONSOLE_INDEX_ZERO] = CONSOLE_CHAR_NULL;
    size_t written = CONSOLE_COUNT_ZERO;
    for (size_t i = CONSOLE_INDEX_ZERO; i < console->command_count; i += CONSOLE_STEP_ONE) {
        const char *cmd_name = console->commands[i].name;
        size_t len = strlen(cmd_name);
        if (written + len + CONSOLE_COUNT_ONE < response_cap) {
            if (written > CONSOLE_COUNT_ZERO) {
                out_response[written] = CONSOLE_CHAR_SPACE;
                written += CONSOLE_COUNT_ONE;
            }
            memcpy(&out_response[written], cmd_name, len);
            written += len;
            out_response[written] = CONSOLE_CHAR_NULL;
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult in_game_console_create(
    Allocator *allocator,
    InGameConsole **out_console)
{
    if (allocator == NULL || out_console == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_console = NULL;
    InGameConsole *c = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(InGameConsole), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&c);
    if (engine_result_is_error(res)) {
        return res;
    }
    c->allocator = allocator;
    c->is_visible = false;
    c->command_count = CONSOLE_COUNT_ZERO;
    c->history_count = CONSOLE_COUNT_ZERO;
    c->output_count = CONSOLE_COUNT_ZERO;

    engine_result_ignore(in_game_console_register_command(
        c,
        CONSOLE_CMD_HELP,
        CONSOLE_CMD_HELP_DESC,
        help_callback,
        c));

    *out_console = c;
    return ENGINE_RESULT_OK;
}

EngineResult in_game_console_destroy(
    InGameConsole *console)
{
    if (console == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(console->allocator, console, sizeof(InGameConsole));
}

ENGINE_NODISCARD EngineResult in_game_console_register_command(
    InGameConsole *console,
    const char *name,
    const char *help,
    ConsoleCommandFn callback,
    void *user_data)
{
    if (console == NULL || name == NULL || callback == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = CONSOLE_INDEX_ZERO; i < console->command_count; i += CONSOLE_STEP_ONE) {
        if (strcmp(console->commands[i].name, name) == CONSOLE_MEMSET_ZERO) {
            console->commands[i].callback = callback;
            console->commands[i].user_data = user_data;
            return ENGINE_RESULT_OK;
        }
    }
    if (console->command_count >= CONSOLE_MAX_COMMANDS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    ConsoleCommand *cmd = &console->commands[console->command_count];
    memset(cmd, CONSOLE_MEMSET_ZERO, sizeof(ConsoleCommand));
    size_t name_len = strlen(name);
    size_t copy_name = name_len < CONSOLE_MAX_NAME_LEN - CONSOLE_COUNT_ONE ? name_len : CONSOLE_MAX_NAME_LEN - CONSOLE_COUNT_ONE;
    memcpy(cmd->name, name, copy_name);
    cmd->name[copy_name] = CONSOLE_CHAR_NULL;

    if (help != NULL) {
        size_t help_len = strlen(help);
        size_t copy_help = help_len < CONSOLE_MAX_HELP_LEN - CONSOLE_COUNT_ONE ? help_len : CONSOLE_MAX_HELP_LEN - CONSOLE_COUNT_ONE;
        memcpy(cmd->help, help, copy_help);
        cmd->help[copy_help] = CONSOLE_CHAR_NULL;
    }

    cmd->callback = callback;
    cmd->user_data = user_data;
    console->command_count += CONSOLE_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult in_game_console_execute(
    InGameConsole *console,
    const char *command_line,
    char *out_response,
    size_t response_cap)
{
    if (console == NULL || command_line == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (console->history_count < CONSOLE_HISTORY_CAPACITY) {
        size_t cl_len = strlen(command_line);
        size_t cp_len = cl_len < CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE ? cl_len : CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE;
        memcpy(console->history[console->history_count], command_line, cp_len);
        console->history[console->history_count][cp_len] = CONSOLE_CHAR_NULL;
        console->history_count += CONSOLE_COUNT_ONE;
    }

    char line_buf[CONSOLE_MAX_LINE_LEN] = {0};
    size_t in_len = strlen(command_line);
    size_t copy_in = in_len < CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE ? in_len : CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE;
    memcpy(line_buf, command_line, copy_in);
    line_buf[copy_in] = CONSOLE_CHAR_NULL;

    const char *argv[CONSOLE_MAX_ARGS];
    int argc = (int)CONSOLE_COUNT_ZERO;
    char *token = line_buf;
    while (*token != CONSOLE_CHAR_NULL && argc < (int)CONSOLE_MAX_ARGS) {
        while (*token == CONSOLE_CHAR_SPACE) {
            *token++ = CONSOLE_CHAR_NULL;
        }
        if (*token == CONSOLE_CHAR_NULL) {
            break;
        }
        argv[argc++] = token;
        while (*token != CONSOLE_CHAR_NULL && *token != CONSOLE_CHAR_SPACE) {
            token++;
        }
    }

    if (argc == (int)CONSOLE_COUNT_ZERO) {
        return ENGINE_RESULT_OK;
    }

    for (size_t i = CONSOLE_INDEX_ZERO; i < console->command_count; i += CONSOLE_STEP_ONE) {
        if (strcmp(console->commands[i].name, argv[CONSOLE_INDEX_ZERO]) == CONSOLE_MEMSET_ZERO) {
            EngineResult res = console->commands[i].callback(
                console->commands[i].user_data,
                argc,
                argv,
                out_response,
                response_cap);
            if (out_response != NULL && console->output_count < CONSOLE_OUTPUT_CAPACITY) {
                size_t resp_len = strlen(out_response);
                size_t cp_resp = resp_len < CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE ? resp_len : CONSOLE_MAX_LINE_LEN - CONSOLE_COUNT_ONE;
                memcpy(console->output_logs[console->output_count], out_response, cp_resp);
                console->output_logs[console->output_count][cp_resp] = CONSOLE_CHAR_NULL;
                console->output_count += CONSOLE_COUNT_ONE;
            }
            return res;
        }
    }

    if (out_response != NULL && response_cap > strlen(CONSOLE_MSG_NOT_FOUND)) {
        memcpy(out_response, CONSOLE_MSG_NOT_FOUND, strlen(CONSOLE_MSG_NOT_FOUND) + CONSOLE_COUNT_ONE);
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

void in_game_console_toggle(
    InGameConsole *console)
{
    if (console != NULL) {
        console->is_visible = !console->is_visible;
    }
}

bool in_game_console_is_visible(
    const InGameConsole *console)
{
    return (console != NULL) && console->is_visible;
}

size_t in_game_console_history_count(
    const InGameConsole *console)
{
    return (console != NULL) ? console->history_count : CONSOLE_COUNT_ZERO;
}

size_t in_game_console_output_count(
    const InGameConsole *console)
{
    return (console != NULL) ? console->output_count : CONSOLE_COUNT_ZERO;
}
