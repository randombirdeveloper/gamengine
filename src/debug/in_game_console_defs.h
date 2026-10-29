#ifndef DEBUG_IN_GAME_CONSOLE_DEFS_H
#define DEBUG_IN_GAME_CONSOLE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define CONSOLE_MAX_COMMANDS (32U)
#define CONSOLE_MAX_NAME_LEN (32U)
#define CONSOLE_MAX_HELP_LEN (64U)
#define CONSOLE_MAX_LINE_LEN (128U)
#define CONSOLE_MAX_ARGS (8U)
#define CONSOLE_HISTORY_CAPACITY (16U)
#define CONSOLE_OUTPUT_CAPACITY (32U)

#define CONSOLE_CHAR_SPACE ' '
#define CONSOLE_CHAR_NULL '\0'
#define CONSOLE_INDEX_ZERO (0U)
#define CONSOLE_COUNT_ZERO (0U)
#define CONSOLE_COUNT_ONE (1U)
#define CONSOLE_STEP_ONE (1U)
#define CONSOLE_MEMSET_ZERO (0)

#define CONSOLE_CMD_HELP "help"
#define CONSOLE_CMD_HELP_DESC "Show all registered commands"
#define CONSOLE_CMD_EXIT "exit"
#define CONSOLE_CMD_EXIT_DESC "Exit application"

#define CONSOLE_MSG_OK "Command executed successfully"
#define CONSOLE_MSG_NOT_FOUND "Command not found"
#define CONSOLE_MSG_UNKNOWN "unknown"

#endif
