#ifndef TESTS_VFS_TEST_VFS_BACKEND_OS_DEFS_H
#define TESTS_VFS_TEST_VFS_BACKEND_OS_DEFS_H

#include <stddef.h>

#define TEST_VFS_OS_SUITE_NAME "vfs_backend_os"
#define TEST_CASE_VFS_OS_ATOMIC_WRITE_READ_AND_STREAM "atomic_write_read_stat_and_stream"
#define TEST_CASE_VFS_OS_READONLY_MISSING_AND_OOM "readonly_missing_and_oom"

#define TEST_VFS_OS_SCRATCH_ROOT "."
#define TEST_VFS_OS_SCRATCH_FILE "vfs_os_unit_scratch.bin"
#define TEST_VFS_OS_MISSING_FILE "nonexistent_vfs_os_probe.bin"
#define TEST_VFS_OS_PAYLOAD_1 "os_atomic_payload_alpha"
#define TEST_VFS_OS_PAYLOAD_2 "os_atomic_payload_beta_updated"
#define TEST_VFS_OS_STREAM_PEEK_LEN ((size_t)9U)
#define TEST_VFS_OS_STREAM_PEEK_EXP "os_atomic"

#endif
