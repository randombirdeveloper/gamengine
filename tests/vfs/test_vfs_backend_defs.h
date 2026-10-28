#ifndef TESTS_VFS_TEST_VFS_BACKEND_DEFS_H
#define TESTS_VFS_TEST_VFS_BACKEND_DEFS_H

#include <stddef.h>

#define TEST_VFS_BACKEND_SUITE_NAME "vfs_backend"
#define TEST_CASE_VFS_BACKEND_MEMORY_STREAM_AND_SPAN "memory_stream_seek_read_and_span_copy"
#define TEST_CASE_VFS_BACKEND_GUARDS_FAULTS_AND_OOM "null_guards_fault_flags_and_oom"

#define TEST_VFS_STREAM_PAYLOAD "ABCDEFGHIJ012345"
#define TEST_VFS_STREAM_CHUNK_LEN ((size_t)4U)
#define TEST_VFS_STREAM_SEEK_POS ((size_t)10U)
#define TEST_VFS_STREAM_REMAIN_LEN ((size_t)6U)
#define TEST_VFS_STREAM_EXPECTED_HEAD "ABCD"
#define TEST_VFS_STREAM_EXPECTED_TAIL "012345"
#define TEST_VFS_STREAM_PAST_END ((size_t)99U)
#define TEST_VFS_REL_DUMMY "dummy.bin"

#endif
