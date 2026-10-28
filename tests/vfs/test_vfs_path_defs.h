#ifndef TESTS_VFS_TEST_VFS_PATH_DEFS_H
#define TESTS_VFS_TEST_VFS_PATH_DEFS_H

#include <stddef.h>

#define TEST_VFS_PATH_SUITE_NAME "vfs_path"
#define TEST_CASE_VFS_PATH_PARSE_AND_NORMALIZE "parse_and_normalize_nominal"
#define TEST_CASE_VFS_PATH_SECURITY_AND_BOUNDS "security_traversal_and_bounds"

#define TEST_VFS_URI_VALID "@assets://textures//sprites/./hero_idle.png"
#define TEST_VFS_SCHEME_ASSETS "assets"
#define TEST_VFS_NORM_HERO "textures/sprites/hero_idle.png"

#define TEST_VFS_URI_DOTDOT "@assets://textures/../../secrets.cfg"
#define TEST_VFS_URI_DRIVE "@assets://C:/Windows/system.ini"
#define TEST_VFS_URI_LEADING_SLASH "@assets:///etc/passwd"
#define TEST_VFS_URI_BAD_PREFIX "assets://hero.png"
#define TEST_VFS_URI_UPPER_SCHEME "@Assets://hero.png"
#define TEST_VFS_URI_EMPTY_REL "@config://"

#define TEST_VFS_ROOT_DIR "data/configs"
#define TEST_VFS_REL_FILE "engine.cfg"
#define TEST_VFS_JOINED_EXPECTED "data/configs/engine.cfg"
#define TEST_VFS_TINY_BUF_CAP ((size_t)4U)
#define TEST_VFS_NULL_INJECT_LEN ((size_t)8U)
#define TEST_VFS_NULL_INJECT_RAW "ab\0cd.tx"

#endif
