#ifndef CORE_JOB_SYSTEM_DEFS_H
#define CORE_JOB_SYSTEM_DEFS_H

#include "core/core_defs.h"

#define JOB_SYSTEM_DEFAULT_WORKER_COUNT ((uint32_t)4U)
#define JOB_SYSTEM_MAX_WORKER_COUNT ((uint32_t)64U)
#define JOB_SYSTEM_DEFAULT_QUEUE_CAPACITY ((size_t)256U)
#define JOB_SYSTEM_MAX_QUEUE_CAPACITY ((size_t)65536U)
#define JOB_SYSTEM_ALIGN_BYTES ((size_t)16U)
#define JOB_HANDLE_INVALID_ID ((uint64_t)0ULL)

#endif
