#ifndef DEBUG_CRASH_HANDLER_H
#define DEBUG_CRASH_HANDLER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/crash_handler_defs.h"

typedef struct CrashContext {
    char engine_version[CRASH_VERSION_STR_MAX];
    char module_version[CRASH_VERSION_STR_MAX];
    char compiler_version[CRASH_DESC_STR_MAX];
    char cpu_info[CRASH_DESC_STR_MAX];
    char gpu_info[CRASH_DESC_STR_MAX];
    char last_checkpoint_id[CRASH_DESC_STR_MAX];
    uint64_t manifest_hash;
    uint64_t config_hash;
    uint64_t scene_hash;
    uint64_t tick_index;
    uint64_t frame_index;
    size_t allocator_active_bytes;
    size_t allocator_peak_bytes;
    char logs[CRASH_LOG_RING_CAPACITY][CRASH_LOG_ENTRY_MAX_LEN];
    uint32_t log_count;
    uint32_t log_head;
    uint32_t inputs[CRASH_INPUT_RING_CAPACITY];
    uint32_t input_count;
    uint32_t input_head;
    uint32_t events[CRASH_EVENT_RING_CAPACITY];
    uint32_t event_count;
    uint32_t event_head;
} CrashContext;

ENGINE_NODISCARD EngineResult crash_handler_init(
    CrashContext *ctx);

ENGINE_NODISCARD EngineResult crash_handler_record_log(
    CrashContext *ctx,
    const char *line);

ENGINE_NODISCARD EngineResult crash_handler_record_input(
    CrashContext *ctx,
    uint32_t action_id);

ENGINE_NODISCARD EngineResult crash_handler_record_event(
    CrashContext *ctx,
    uint32_t event_id);

ENGINE_NODISCARD EngineResult crash_handler_set_checkpoint(
    CrashContext *ctx,
    const char *checkpoint_id);

ENGINE_NODISCARD EngineResult crash_handler_set_hashes(
    CrashContext *ctx,
    uint64_t manifest,
    uint64_t config,
    uint64_t scene);

ENGINE_NODISCARD EngineResult crash_handler_set_memory_stats(
    CrashContext *ctx,
    size_t active_bytes,
    size_t peak_bytes);

ENGINE_NODISCARD EngineResult crash_handler_sanitize_path(
    const char *in_path,
    char *out_buf,
    size_t out_capacity);

ENGINE_NODISCARD EngineResult crash_handler_write_report(
    const CrashContext *ctx,
    char *out_report,
    size_t report_capacity,
    size_t *out_len);

#endif
