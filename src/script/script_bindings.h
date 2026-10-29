#ifndef SCRIPT_BINDINGS_H
#define SCRIPT_BINDINGS_H

#include "script/script_context.h"

EngineResult script_bindings_register_all(
    ScriptContext *ctx);

EngineResult script_binding_math_vec3_add(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size);

EngineResult script_binding_math_vec3_dot(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size);

EngineResult script_binding_engine_log(
    void *user_data,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size);

#endif
