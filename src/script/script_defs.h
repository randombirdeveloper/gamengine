#ifndef SCRIPT_DEFS_H
#define SCRIPT_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"

#define SCRIPT_MAX_BINDINGS ((uint32_t)64U)
#define SCRIPT_MAX_LOADED_SCRIPTS ((uint32_t)32U)
#define SCRIPT_NAME_MAX_BYTES ((size_t)32U)
#define SCRIPT_PATH_MAX_BYTES ((size_t)64U)
#define SCRIPT_SOURCE_BUFFER_MAX_BYTES ((size_t)4096U)

#define SCRIPT_U32_ZERO ((uint32_t)0U)
#define SCRIPT_U32_ONE ((uint32_t)1U)
#define SCRIPT_U32_INVALID ((uint32_t)0xFFFFFFFFU)
#define SCRIPT_DEFAULT_BP_MAX_STEPS ((uint32_t)256U)

#define SCRIPT_SIZE_ZERO ((size_t)0U)
#define SCRIPT_SIZE_ONE ((size_t)1U)

#define SCRIPT_F32_ZERO ((float)0.0f)
#define SCRIPT_F32_ONE ((float)1.0f)
#define SCRIPT_F32_EPSILON ((float)0.0001f)

typedef enum ScriptLanguage
{
    SCRIPT_LANG_LUA_54 = 0,
    SCRIPT_LANG_BLUEPRINT = 1
} ScriptLanguage;

typedef enum ScriptState
{
    SCRIPT_STATE_UNINITIALIZED = 0,
    SCRIPT_STATE_READY = 1,
    SCRIPT_STATE_RUNNING = 2,
    SCRIPT_STATE_ERROR = 3
} ScriptState;

typedef enum ScriptBindingType
{
    SCRIPT_BINDING_TYPE_FUNCTION = 0,
    SCRIPT_BINDING_TYPE_VARIABLE = 1,
    SCRIPT_BINDING_TYPE_COMPONENT = 2
} ScriptBindingType;

typedef EngineResult (*ScriptNativeFn)(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size);

typedef struct ScriptBinding
{
    char name[SCRIPT_NAME_MAX_BYTES];
    ScriptBindingType type;
    ScriptNativeFn fn;
    void *user_data;
} ScriptBinding;

typedef struct ScriptDescriptor
{
    char name[SCRIPT_NAME_MAX_BYTES];
    char path[SCRIPT_PATH_MAX_BYTES];
    ScriptLanguage language;
    bool is_loaded;
    size_t byte_count;
} ScriptDescriptor;

#define SCRIPT_BINDING_NAME_VEC3_ADD "math_vec3_add"
#define SCRIPT_BINDING_NAME_VEC3_DOT "math_vec3_dot"
#define SCRIPT_BINDING_NAME_LOG "engine_log"

#endif
