#include "script/script_bindings.h"
#include <string.h>
#include "math/vec3.h"

typedef struct ScriptVec3BinaryArgs
{
    Vec3 a;
    Vec3 b;
} ScriptVec3BinaryArgs;

EngineResult script_binding_math_vec3_add(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size)
{
    (void)user_data;
    if (in_args == NULL || in_size != sizeof(ScriptVec3BinaryArgs) ||
        out_res == NULL || out_size != sizeof(Vec3)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const ScriptVec3BinaryArgs *args = (const ScriptVec3BinaryArgs *)in_args;
    Vec3 *res = (Vec3 *)out_res;
    *res = vec3_add(args->a, args->b);
    return ENGINE_RESULT_OK;
}

EngineResult script_binding_math_vec3_dot(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size)
{
    (void)user_data;
    if (in_args == NULL || in_size != sizeof(ScriptVec3BinaryArgs) ||
        out_res == NULL || out_size != sizeof(float)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const ScriptVec3BinaryArgs *args = (const ScriptVec3BinaryArgs *)in_args;
    float *res = (float *)out_res;
    *res = vec3_dot(args->a, args->b);
    return ENGINE_RESULT_OK;
}

EngineResult script_binding_engine_log(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size)
{
    (void)user_data;
    (void)out_res;
    (void)out_size;
    if (in_args == NULL || in_size == SCRIPT_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult script_bindings_register_all(
    ScriptContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = script_context_register_function(
        ctx,
        SCRIPT_BINDING_NAME_VEC3_ADD,
        script_binding_math_vec3_add,
        NULL);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = script_context_register_function(
        ctx,
        SCRIPT_BINDING_NAME_VEC3_DOT,
        script_binding_math_vec3_dot,
        NULL);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = script_context_register_function(
        ctx,
        SCRIPT_BINDING_NAME_LOG,
        script_binding_engine_log,
        NULL);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return ENGINE_RESULT_OK;
}
