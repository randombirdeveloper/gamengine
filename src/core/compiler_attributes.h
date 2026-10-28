#ifndef CORE_COMPILER_ATTRIBUTES_H
#define CORE_COMPILER_ATTRIBUTES_H

#if defined(__GNUC__) || defined(__clang__)
#define ENGINE_NODISCARD __attribute__((warn_unused_result))
#define ENGINE_MAYBE_UNUSED __attribute__((unused))
#elif defined(_MSC_VER)
#include <sal.h>
#define ENGINE_NODISCARD _Check_return_
#define ENGINE_MAYBE_UNUSED
#else
#define ENGINE_NODISCARD
#define ENGINE_MAYBE_UNUSED
#endif

#define ENGINE_ARRAY_COUNT(static_array) (sizeof(static_array) / sizeof((static_array)[0]))

#endif
