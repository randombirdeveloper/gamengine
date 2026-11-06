#include "core/engine_run_options.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_run_options_defs.h"
#include "vfs/vfs_path.h"

static EngineResult parse_unsigned(const char *text, uint32_t maximum, uint32_t *out_value)
{
    if (text == NULL || text[INDEX_FIRST] == CHAR_NULL_TERMINATOR) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t value = U32_ZERO;
    for (size_t index = INDEX_FIRST; text[index] != CHAR_NULL_TERMINATOR; index += INDEX_STEP) {
        if (text[index] < ENGINE_RUN_DIGIT_ZERO || text[index] > ENGINE_RUN_DIGIT_NINE) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        uint32_t digit = (uint32_t)(text[index] - ENGINE_RUN_DIGIT_ZERO);
        if (value > maximum / ENGINE_RUN_DECIMAL_BASE ||
            (value == maximum / ENGINE_RUN_DECIMAL_BASE && digit > maximum % ENGINE_RUN_DECIMAL_BASE)) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        value = value * ENGINE_RUN_DECIMAL_BASE + digit;
    }
    if (value == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_value = value;
    return ENGINE_RESULT_OK;
}

EngineResult engine_run_options_parse(int argc, char **argv, EngineRunOptions *out_options)
{
    if (out_options == NULL || argc < I32_ZERO || (argc > I32_ZERO && argv == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineRunOptions options = {0};
    for (int argument_index = ENGINE_RUN_ARGUMENT_STEP; argument_index < argc; argument_index += ENGINE_RUN_ARGUMENT_STEP) {
        const char *argument = argv[argument_index];
        if (argument == NULL) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (strcmp(argument, ENGINE_RUN_FLAG_BENCHMARK) == I32_ZERO) {
            options.benchmark = true;
            continue;
        }
        uint32_t *numeric = NULL;
        uint32_t maximum = ENGINE_RUN_MAX_DIMENSION;
        if (strcmp(argument, ENGINE_RUN_FLAG_FRAMES) == I32_ZERO) {
            numeric = &options.frame_limit;
            maximum = ENGINE_RUN_MAX_FRAMES;
        } else if (strcmp(argument, ENGINE_RUN_FLAG_WIDTH) == I32_ZERO) {
            numeric = &options.width;
        } else if (strcmp(argument, ENGINE_RUN_FLAG_HEIGHT) == I32_ZERO) {
            numeric = &options.height;
        } else if (strcmp(argument, ENGINE_RUN_FLAG_SECONDS) == I32_ZERO) {
            numeric = &options.duration_seconds;
            maximum = ENGINE_RUN_MAX_SECONDS;
        } else if (strcmp(argument, ENGINE_RUN_FLAG_VARIANT) == I32_ZERO) {
            numeric = &options.snapshot_variant;
            maximum = UINT32_MAX;
        }
        bool telemetry = strcmp(argument, ENGINE_RUN_FLAG_TELEMETRY) == I32_ZERO;
        bool snapshot = strcmp(argument, ENGINE_RUN_FLAG_SNAPSHOT) == I32_ZERO;
        bool locale = strcmp(argument, ENGINE_RUN_FLAG_LOCALE) == I32_ZERO;
        bool route = strcmp(argument, ENGINE_RUN_FLAG_ROUTE) == I32_ZERO;
        bool project = strcmp(argument, ENGINE_RUN_FLAG_PROJECT) == I32_ZERO;
        if (numeric == NULL && !telemetry && !snapshot && !locale && !route && !project) {
            continue;
        }
        argument_index += ENGINE_RUN_ARGUMENT_STEP;
        if (argument_index >= argc || argv[argument_index] == NULL) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (numeric != NULL) {
            EngineResult status = parse_unsigned(argv[argument_index], maximum, numeric);
            if (status != ENGINE_RESULT_OK) {
                return status;
            }
        } else if (route) {
            if (strcmp(argv[argument_index], ENGINE_RUN_ROUTE_FULL_LEVEL) != I32_ZERO &&
                strcmp(argv[argument_index], ENGINE_RUN_ROUTE_HEAVY_COMBAT) != I32_ZERO &&
                strcmp(argv[argument_index], ENGINE_RUN_ROUTE_FULL_INTERACTIONS) != I32_ZERO &&
                strcmp(argv[argument_index], ENGINE_RUN_ROUTE_SPAWN_ROTATION) != I32_ZERO) {
                return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
            }
            options.route_name = string_view_from_cstr(argv[argument_index]);
        } else if (project) {
            StringView root = string_view_from_cstr(argv[argument_index]);
            if (string_view_is_empty(root)) {
                return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
            }
            options.project_root = root;
        } else {
            StringView uri = string_view_from_cstr(argv[argument_index]);
            VfsParsedUri path = {0};
            if (string_view_is_empty(uri) || (!locale && vfs_path_parse_uri(uri, &path) != ENGINE_RESULT_OK)) {
                return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
            }
            if (locale) { options.locale_tag = uri; }
            else if (snapshot) { options.snapshot_uri = uri; }
            else { options.telemetry_uri = uri; }
        }
    }
    if (!string_view_is_empty(options.telemetry_uri) && options.frame_limit == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (string_view_is_empty(options.snapshot_uri) && options.snapshot_variant != U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!string_view_is_empty(options.snapshot_uri) &&
        (!string_view_is_empty(options.telemetry_uri) || options.benchmark)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_options = options;
    return ENGINE_RESULT_OK;
}
