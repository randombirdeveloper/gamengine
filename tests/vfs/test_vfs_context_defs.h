#ifndef TESTS_VFS_TEST_VFS_CONTEXT_DEFS_H
#define TESTS_VFS_TEST_VFS_CONTEXT_DEFS_H

#include <stdint.h>

#define TEST_VFS_CTX_SUITE_NAME "vfs_context"
#define TEST_CASE_VFS_CTX_OVERLAY_PRIORITY_AND_WRITE "overlay_priority_read_stream_and_atomic_write"
#define TEST_CASE_VFS_CTX_ERRORS_TRAVERSAL_AND_OOM "missing_mounts_readonly_traversal_and_oom"

#define TEST_VFS_CTX_SCHEME_CFG "config"
#define TEST_VFS_CTX_SCHEME_USER "user"
#define TEST_VFS_CTX_URI_CFG "@config://input.cfg"
#define TEST_VFS_CTX_URI_BASE_ONLY "@config://defaults.cfg"
#define TEST_VFS_CTX_URI_USER_SAVE "@user://saves/slot1.sav"
#define TEST_VFS_CTX_URI_UNMOUNTED "@shaders://unlit.spv"
#define TEST_VFS_CTX_URI_TRAVERSAL "@config://../escape.cfg"

#define TEST_VFS_CTX_REL_INPUT "input.cfg"
#define TEST_VFS_CTX_REL_DEFAULTS "defaults.cfg"
#define TEST_VFS_CTX_PAYLOAD_BASE "base_binding"
#define TEST_VFS_CTX_PAYLOAD_OVERLAY "overlay_binding"
#define TEST_VFS_CTX_PAYLOAD_SAVE "save_data_v1"

#define TEST_VFS_CTX_PRIO_LOW ((int32_t)10)
#define TEST_VFS_CTX_PRIO_HIGH ((int32_t)100)
#define TEST_VFS_CTX_TICKS_BASE ((uint64_t)100ULL)
#define TEST_VFS_CTX_TICKS_OVERLAY ((uint64_t)200ULL)

#endif
