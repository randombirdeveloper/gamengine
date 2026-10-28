#ifndef TESTS_VFS_TEST_VFS_BACKEND_MOCK_DEFS_H
#define TESTS_VFS_TEST_VFS_BACKEND_MOCK_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_VFS_MOCK_SUITE_NAME "vfs_backend_mock"
#define TEST_CASE_VFS_MOCK_CRUD_TOUCH_AND_STREAM "put_overwrite_touch_and_stream"
#define TEST_CASE_VFS_MOCK_FAULT_INJECTION_AND_OOM "fault_injection_and_oom"

#define TEST_VFS_MOCK_FILE_A "dir/alpha.txt"
#define TEST_VFS_MOCK_FILE_EMPTY "dir/empty.txt"
#define TEST_VFS_MOCK_DATA_V1 "hello_v1"
#define TEST_VFS_MOCK_DATA_V2 "hello_updated_v2"
#define TEST_VFS_MOCK_TICKS_1 ((uint64_t)10ULL)
#define TEST_VFS_MOCK_TICKS_2 ((uint64_t)55ULL)
#define TEST_VFS_MOCK_BUF_BYTES ((size_t)32U)

#endif
