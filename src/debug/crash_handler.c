#include "debug/crash_handler.h"
#include <stdio.h>
#include <string.h>

EngineResult crash_handler_init(CrashContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctx, (int)CRASH_U32_ZERO, sizeof(CrashContext));
    memcpy(ctx->engine_version, CRASH_VERSION_STR, CRASH_VERSION_STR_LEN);
    memcpy(ctx->module_version, CRASH_VERSION_STR, CRASH_VERSION_STR_LEN);
#if defined(__clang__)
    memcpy(ctx->compiler_version, CRASH_COMPILER_CLANG_STR, CRASH_COMPILER_CLANG_LEN);
#elif defined(__GNUC__)
    memcpy(ctx->compiler_version, CRASH_COMPILER_GCC_STR, CRASH_COMPILER_GCC_LEN);
#elif defined(_MSC_VER)
    memcpy(ctx->compiler_version, CRASH_COMPILER_MSVC_STR, CRASH_COMPILER_MSVC_LEN);
#else
    memcpy(ctx->compiler_version, CRASH_COMPILER_UNKNOWN_STR, CRASH_COMPILER_UNKNOWN_LEN);
#endif
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_record_log(CrashContext *ctx, const char *line)
{
    if (ctx == NULL || line == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t slot = ctx->log_head;
    size_t len = strlen(line);
    size_t max_copy = CRASH_LOG_ENTRY_MAX_LEN - CRASH_SZ_ONE;
    if (len > max_copy) {
        len = max_copy;
    }
    memcpy(ctx->logs[slot], line, len);
    ctx->logs[slot][len] = CRASH_CHAR_NULL;
    ctx->log_head = (ctx->log_head + CRASH_U32_ONE) % CRASH_LOG_RING_CAPACITY;
    if (ctx->log_count < CRASH_LOG_RING_CAPACITY) {
        ctx->log_count += CRASH_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_record_input(CrashContext *ctx, uint32_t action_id)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->inputs[ctx->input_head] = action_id;
    ctx->input_head = (ctx->input_head + CRASH_U32_ONE) % CRASH_INPUT_RING_CAPACITY;
    if (ctx->input_count < CRASH_INPUT_RING_CAPACITY) {
        ctx->input_count += CRASH_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_record_event(CrashContext *ctx, uint32_t event_id)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->events[ctx->event_head] = event_id;
    ctx->event_head = (ctx->event_head + CRASH_U32_ONE) % CRASH_EVENT_RING_CAPACITY;
    if (ctx->event_count < CRASH_EVENT_RING_CAPACITY) {
        ctx->event_count += CRASH_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_set_checkpoint(CrashContext *ctx, const char *checkpoint_id)
{
    if (ctx == NULL || checkpoint_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t len = strlen(checkpoint_id);
    size_t max_copy = CRASH_DESC_STR_MAX - CRASH_SZ_ONE;
    if (len > max_copy) {
        len = max_copy;
    }
    memcpy(ctx->last_checkpoint_id, checkpoint_id, len);
    ctx->last_checkpoint_id[len] = CRASH_CHAR_NULL;
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_set_hashes(
    CrashContext *ctx,
    uint64_t manifest,
    uint64_t config,
    uint64_t scene)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->manifest_hash = manifest;
    ctx->config_hash = config;
    ctx->scene_hash = scene;
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_set_memory_stats(
    CrashContext *ctx,
    size_t active_bytes,
    size_t peak_bytes)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->allocator_active_bytes = active_bytes;
    ctx->allocator_peak_bytes = peak_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_sanitize_path(
    const char *in_path,
    char *out_buf,
    size_t out_capacity)
{
    if (in_path == NULL || out_buf == NULL || out_capacity <= CRASH_SZ_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const char *users = strstr(in_path, CRASH_USERS_KEYWORD);
    if (users == NULL) {
        users = strstr(in_path, CRASH_HOME_KEYWORD);
    }

    if (users != NULL) {
        size_t prefix_len = (size_t)(users - in_path);
        size_t keyword_len = (users[CRASH_U32_ZERO] == CRASH_CHAR_UPPER_U) ? CRASH_USERS_KEYWORD_LEN : CRASH_HOME_KEYWORD_LEN;
        size_t header_len = prefix_len + keyword_len;

        const char *username_start = in_path + header_len;
        char sep = (users[CRASH_U32_ZERO] == CRASH_CHAR_UPPER_U) ? CRASH_CHAR_BACKSLASH : CRASH_CHAR_SLASH;
        const char *next_slash = strchr(username_start, (int)sep);

        size_t redacted_len = strlen(CRASH_REDACTED_STR);
        size_t rest_len = (next_slash != NULL) ? strlen(next_slash) : CRASH_SZ_ZERO;

        if (header_len + redacted_len + rest_len + CRASH_SZ_ONE > out_capacity) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }

        memcpy(out_buf, in_path, header_len);
        memcpy(out_buf + header_len, CRASH_REDACTED_STR, redacted_len);
        if (next_slash != NULL) {
            memcpy(out_buf + header_len + redacted_len, next_slash, rest_len);
        }
        out_buf[header_len + redacted_len + rest_len] = CRASH_CHAR_NULL;
        return ENGINE_RESULT_OK;
    }

    size_t in_len = strlen(in_path);
    if (in_len + CRASH_SZ_ONE > out_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    memcpy(out_buf, in_path, in_len);
    out_buf[in_len] = CRASH_CHAR_NULL;
    return ENGINE_RESULT_OK;
}

EngineResult crash_handler_write_report(
    const CrashContext *ctx,
    char *out_report,
    size_t report_capacity,
    size_t *out_len)
{
    if (ctx == NULL || out_report == NULL || report_capacity == CRASH_SZ_ZERO || out_len == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    int written = snprintf(
        out_report, report_capacity,
        CRASH_REPORT_FMT_SPEC,
        ctx->engine_version,
        ctx->module_version,
        ctx->compiler_version,
        ctx->last_checkpoint_id,
        (unsigned long long)ctx->manifest_hash,
        (unsigned long long)ctx->config_hash,
        (unsigned long long)ctx->scene_hash,
        ctx->allocator_active_bytes,
        ctx->allocator_peak_bytes,
        ctx->log_count,
        ctx->input_count,
        ctx->event_count);

    if (written < (int)CRASH_U32_ZERO || (size_t)written >= report_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    *out_len = (size_t)written;
    return ENGINE_RESULT_OK;
}
