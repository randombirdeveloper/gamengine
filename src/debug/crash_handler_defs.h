#ifndef DEBUG_CRASH_HANDLER_DEFS_H
#define DEBUG_CRASH_HANDLER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define CRASH_LOG_RING_CAPACITY 256u
#define CRASH_LOG_ENTRY_MAX_LEN 96u
#define CRASH_INPUT_RING_CAPACITY 128u
#define CRASH_EVENT_RING_CAPACITY 128u

#define CRASH_VERSION_STR_MAX 32u
#define CRASH_DESC_STR_MAX 64u
#define CRASH_PATH_MAX 256u

#define CRASH_U32_ZERO 0u
#define CRASH_U32_ONE 1u
#define CRASH_SZ_ZERO ((size_t)0u)
#define CRASH_SZ_ONE ((size_t)1u)

#define CRASH_VERSION_STR "0.1.0"
#define CRASH_VERSION_STR_LEN 5u
#define CRASH_COMPILER_CLANG_STR "Clang"
#define CRASH_COMPILER_CLANG_LEN 5u
#define CRASH_COMPILER_GCC_STR "GCC"
#define CRASH_COMPILER_GCC_LEN 3u
#define CRASH_COMPILER_MSVC_STR "MSVC"
#define CRASH_COMPILER_MSVC_LEN 4u
#define CRASH_COMPILER_UNKNOWN_STR "Unknown"
#define CRASH_COMPILER_UNKNOWN_LEN 7u

#define CRASH_CHAR_NULL '\0'
#define CRASH_CHAR_UPPER_U 'U'
#define CRASH_CHAR_BACKSLASH '\\'
#define CRASH_CHAR_SLASH '/'

#define CRASH_USERS_KEYWORD "Users\\"
#define CRASH_HOME_KEYWORD "home/"
#define CRASH_USERS_KEYWORD_LEN 6u
#define CRASH_HOME_KEYWORD_LEN 5u
#define CRASH_REDACTED_STR "[REDACTED]"

#define CRASH_REPORT_FMT_SPEC "CRASH REPORT\nEngine: %s\nModule: %s\nCompiler: %s\nCheckpoint: %s\nManifestHash: 0x%llx\nConfigHash: 0x%llx\nSceneHash: 0x%llx\nActiveBytes: %zu\nPeakBytes: %zu\nLogsRecorded: %u\nInputsRecorded: %u\nEventsRecorded: %u\n"

#endif
