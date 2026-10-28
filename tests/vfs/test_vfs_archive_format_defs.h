#ifndef TESTS_VFS_TEST_VFS_ARCHIVE_FORMAT_DEFS_H
#define TESTS_VFS_TEST_VFS_ARCHIVE_FORMAT_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_VFS_PAK_FMT_SUITE_NAME "vfs_archive_format"
#define TEST_CASE_VFS_PAK_FMT_PACK_AND_VALIDATE "pack_and_validate_header_nominal"
#define TEST_CASE_VFS_PAK_FMT_CORRUPT_AND_OOM "corrupt_magic_crc_truncation_and_oom"

#define TEST_VFS_PAK_PATH_A "shaders/sprite.spv"
#define TEST_VFS_PAK_PATH_B "configs/game.cfg"
#define TEST_VFS_PAK_BODY_A "spirv_binary_stub"
#define TEST_VFS_PAK_BODY_B "[game]\nfps = 60\n"
#define TEST_VFS_PAK_TICKS ((uint64_t)777ULL)
#define TEST_VFS_PAK_EXPECTED_ENTRIES ((uint32_t)2U)
#define TEST_VFS_PAK_TINY_TRUNC_BYTES ((size_t)4U)
#define TEST_VFS_PAK_FLIP_MASK ((uint8_t)0xFFU)

#endif
