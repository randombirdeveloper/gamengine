#ifndef CONFIG_CONFIG_TYPES_H
#define CONFIG_CONFIG_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "config/config_defs.h"
#include "core/string_view.h"

typedef enum ConfigValueType {
    CONFIG_VALUE_TYPE_BOOL = 1,
    CONFIG_VALUE_TYPE_INT64 = 2,
    CONFIG_VALUE_TYPE_FLOAT64 = 3,
    CONFIG_VALUE_TYPE_STRING = 4,
    CONFIG_VALUE_TYPE_VEC2 = 5,
    CONFIG_VALUE_TYPE_VEC3 = 6,
    CONFIG_VALUE_TYPE_VEC4 = 7,
    CONFIG_VALUE_TYPE_ARRAY = 8
} ConfigValueType;

typedef struct ConfigValue ConfigValue;

struct ConfigValue {
    ConfigValueType type;
    bool bool_val;
    int64_t int64_val;
    double float64_val;
    StringView string_val;
    double tuple_elems[CONFIG_MAX_TUPLE_ARITY];
    size_t tuple_arity;
    const ConfigValue *array_elems;
    size_t array_count;
    ConfigValueType array_element_type;
};

#endif
