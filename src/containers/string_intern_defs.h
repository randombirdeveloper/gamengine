#ifndef CONTAINERS_STRING_INTERN_DEFS_H
#define CONTAINERS_STRING_INTERN_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define STRING_ID_INVALID ((uint32_t)0U)
#define STRING_INTERN_DEFAULT_PAGE_BYTES ((size_t)4096U)
#define STRING_INTERN_MAX_ENTRIES ((size_t)UINT32_MAX - (size_t)1U)

#endif
