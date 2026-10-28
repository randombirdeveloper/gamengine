#ifndef TESTS_LOG_TEST_LOG_SINK_VFS_DEFS_H
#define TESTS_LOG_TEST_LOG_SINK_VFS_DEFS_H

#include <stdint.h>

#define TEST_LOG_VFS_SUITE_NAME "log_sink_vfs"
#define TEST_CASE_LOG_VFS_EMIT_FORMAT_AND_PERSIST "format_fields_and_flush_to_vfs"
#define TEST_CASE_LOG_VFS_IO_FAILURE_AND_OOM "io_fault_propagation_and_oom"

#define TEST_LOG_VFS_SCHEME "user"
#define TEST_LOG_VFS_URI "@user://logs/session.log"
#define TEST_LOG_VFS_CODE "diag.vfs.mounted"
#define TEST_LOG_VFS_KEY_COUNT "mounts"
#define TEST_LOG_VFS_KEY_MS "boot_ms"
#define TEST_LOG_VFS_KEY_OK "ready"
#define TEST_LOG_VFS_KEY_SCHEME "scheme"
#define TEST_LOG_VFS_VAL_COUNT ((int64_t)4LL)
#define TEST_LOG_VFS_VAL_MS (-1.25)
#define TEST_LOG_VFS_VAL_SCHEME "user"
#define TEST_LOG_VFS_EXPECTED_LINE "seq=1 level=info code=diag.vfs.mounted mounts=4 boot_ms=-1.250 ready=true scheme=\"user\"\n"
#define TEST_LOG_VFS_PRIO ((int32_t)10)

#endif
