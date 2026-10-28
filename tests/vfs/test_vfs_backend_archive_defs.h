#ifndef TESTS_VFS_TEST_VFS_BACKEND_ARCHIVE_DEFS_H
#define TESTS_VFS_TEST_VFS_BACKEND_ARCHIVE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_VFS_ARCH_SUITE_NAME "vfs_backend_archive"
#define TEST_CASE_VFS_ARCH_MOUNT_READ_AND_STREAM "mount_archive_read_stat_and_stream"
#define TEST_CASE_VFS_ARCH_CORRUPT_PAYLOAD_READONLY_AND_OOM "corrupt_payload_readonly_and_oom"

#define TEST_VFS_ARCH_PATH_HERO "textures/hero.bin"
#define TEST_VFS_ARCH_PATH_LEVEL "scenes/level1.scene"
#define TEST_VFS_ARCH_PATH_MISSING "textures/missing.bin"
#define TEST_VFS_ARCH_DATA_HERO "HERO_PIXELS_1234"
#define TEST_VFS_ARCH_DATA_LEVEL "SCENE_GRAPH_DATA"
#define TEST_VFS_ARCH_TICKS ((uint64_t)900ULL)
#define TEST_VFS_ARCH_BUF_CAP ((size_t)32U)
#define TEST_VFS_ARCH_XOR_CORRUPT ((uint8_t)0x55U)

#endif
