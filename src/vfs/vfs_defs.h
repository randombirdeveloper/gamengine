#ifndef VFS_VFS_DEFS_H
#define VFS_VFS_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define VFS_SCHEME_CONFIG "config"
#define VFS_SCHEME_LOCALES "locales"
#define VFS_SCHEME_ASSETS "assets"
#define VFS_SCHEME_SHADERS "shaders"
#define VFS_SCHEME_SCENES "scenes"
#define VFS_SCHEME_USER "user"

#define VFS_URI_PREFIX_CONFIG "@config://"
#define VFS_URI_PREFIX_LOCALES "@locales://"
#define VFS_URI_PREFIX_ASSETS "@assets://"
#define VFS_URI_PREFIX_SHADERS "@shaders://"
#define VFS_URI_PREFIX_SCENES "@scenes://"
#define VFS_URI_PREFIX_USER "@user://"

#define VFS_BOOTSTRAP_DEFAULT_FILENAME "mounts.cfg"

#define VFS_CHAR_AT '@'
#define VFS_CHAR_COLON ':'
#define VFS_CHAR_SLASH '/'
#define VFS_CHAR_BACKSLASH '\\'
#define VFS_CHAR_DOT '.'
#define VFS_CHAR_UNDERSCORE '_'
#define VFS_CHAR_HYPHEN '-'
#define VFS_CHAR_LOWER_A 'a'
#define VFS_CHAR_LOWER_Z 'z'
#define VFS_CHAR_UPPER_A 'A'
#define VFS_CHAR_UPPER_Z 'Z'
#define VFS_CHAR_DIGIT_0 '0'
#define VFS_CHAR_DIGIT_9 '9'
#define VFS_ASCII_CONTROL_LIMIT ((uint8_t)0x20U)
#define VFS_ASCII_DEL_BYTE ((uint8_t)0x7FU)

#define VFS_SCHEME_DELIMITER "://"
#define VFS_SCHEME_DELIMITER_LEN ((size_t)3U)
#define VFS_SEGMENT_DOT "."
#define VFS_SEGMENT_DOTDOT ".."

#define VFS_MAX_SCHEME_BYTES ((size_t)32U)
#define VFS_MAX_RELATIVE_PATH_BYTES ((size_t)512U)
#define VFS_MAX_OS_PATH_BYTES ((size_t)1024U)
#define VFS_INITIAL_MOUNT_CAPACITY ((size_t)8U)

#define VFS_TEMP_WRITE_SUFFIX ".tmp"
#define VFS_TEMP_WRITE_SUFFIX_LEN ((size_t)4U)

#define VFS_OS_MODE_READ_BINARY "rb"
#define VFS_OS_MODE_WRITE_BINARY "wb"
#define VFS_OS_SEEK_SET_ORIGIN 0
#define VFS_OS_SEEK_END_ORIGIN 2
#define VFS_OS_NEGATIVE_FTEL (-1L)
#define VFS_OS_CALL_OK 0
#define VFS_OS_POSIX_DIR_MODE 0755

#define VFS_ARCHIVE_MAGIC_U32 ((uint32_t)0x314B4150U)
#define VFS_ARCHIVE_VERSION_U32 ((uint32_t)1U)
#define VFS_ARCHIVE_MAX_ENTRIES ((uint32_t)65536U)
#define VFS_ARCHIVE_PATH_FIELD_BYTES ((size_t)128U)
#define VFS_ARCHIVE_MIN_HASH_CAPACITY ((size_t)16U)
#define VFS_ARCHIVE_NO_CHAIN_INDEX ((size_t)SIZE_MAX)

#define VFS_MOCK_INITIAL_FILE_CAPACITY ((size_t)16U)

#endif
