#include "script/script_context.h"
#include <string.h>

static void script_copy_string(
    char *dest,
    size_t dest_size,
    const char *src)
{
    size_t idx = SCRIPT_SIZE_ZERO;
    if (dest == NULL || dest_size == SCRIPT_SIZE_ZERO) {
        return;
    }
    if (src == NULL) {
        dest[SCRIPT_SIZE_ZERO] = (char)SCRIPT_U32_ZERO;
        return;
    }
    while (idx + SCRIPT_SIZE_ONE < dest_size && src[idx] != (char)SCRIPT_U32_ZERO) {
        dest[idx] = src[idx];
        idx += SCRIPT_SIZE_ONE;
    }
    dest[idx] = (char)SCRIPT_U32_ZERO;
}

static bool script_strings_equal(const char *a, const char *b)
{
    size_t i = SCRIPT_SIZE_ZERO;
    if (a == NULL || b == NULL) {
        return false;
    }
    while (a[i] != (char)SCRIPT_U32_ZERO && b[i] != (char)SCRIPT_U32_ZERO) {
        if (a[i] != b[i]) {
            return false;
        }
        i += SCRIPT_SIZE_ONE;
    }
    return a[i] == b[i];
}

static EngineResult script_bp_action_bridge(
    void *user_data,
    uint32_t action_id,
    const BlueprintValue *args,
    uint32_t arg_count,
    BlueprintValue *out_res)
{
    ScriptContext *ctx = (ScriptContext *)user_data;
    if (ctx == NULL || action_id >= ctx->binding_count || ctx->bindings[action_id].fn == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    return ctx->bindings[action_id].fn(
        ctx->bindings[action_id].user_data,
        args,
        (size_t)arg_count * sizeof(BlueprintValue),
        out_res,
        (out_res != NULL) ? sizeof(BlueprintValue) : SCRIPT_SIZE_ZERO);
}

EngineResult script_context_init(
    ScriptContext *ctx,
    Allocator *allocator,
    ScriptLanguage default_lang)
{
    if (ctx == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctx, (int)SCRIPT_U32_ZERO, sizeof(ScriptContext));
    ctx->allocator = allocator;
    ctx->state = SCRIPT_STATE_READY;
    ctx->default_language = default_lang;
    ctx->binding_count = SCRIPT_U32_ZERO;
    ctx->script_count = SCRIPT_U32_ZERO;
    ctx->total_memory_allocated = SCRIPT_SIZE_ZERO;
    EngineResult res = blueprint_program_init(&ctx->blueprint_program, allocator);
    if (res == ENGINE_RESULT_OK) {
        res = blueprint_vm_init(&ctx->blueprint_vm, allocator);
    }
    if (res == ENGINE_RESULT_OK) {
        res = blueprint_vm_set_action_handler(&ctx->blueprint_vm, script_bp_action_bridge, ctx);
    }
    return res;
}

EngineResult script_context_cleanup(
    ScriptContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(blueprint_vm_cleanup(&ctx->blueprint_vm));
    engine_result_ignore(blueprint_program_cleanup(&ctx->blueprint_program));
    memset(ctx, (int)SCRIPT_U32_ZERO, sizeof(ScriptContext));
    return ENGINE_RESULT_OK;
}

EngineResult script_context_register_function(
    ScriptContext *ctx,
    const char *name,
    ScriptNativeFn fn,
    void *user_data)
{
    if (ctx == NULL || name == NULL || fn == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->binding_count >= SCRIPT_MAX_BINDINGS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t i = SCRIPT_U32_ZERO; i < ctx->binding_count; ++i) {
        if (script_strings_equal(ctx->bindings[i].name, name)) {
            ctx->bindings[i].fn = fn;
            ctx->bindings[i].user_data = user_data;
            return ENGINE_RESULT_OK;
        }
    }
    uint32_t idx = ctx->binding_count;
    script_copy_string(ctx->bindings[idx].name, SCRIPT_NAME_MAX_BYTES, name);
    ctx->bindings[idx].type = SCRIPT_BINDING_TYPE_FUNCTION;
    ctx->bindings[idx].fn = fn;
    ctx->bindings[idx].user_data = user_data;
    ctx->binding_count += SCRIPT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult script_context_find_binding(
    const ScriptContext *ctx,
    const char *name,
    const ScriptBinding **out_binding)
{
    if (ctx == NULL || name == NULL || out_binding == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = SCRIPT_U32_ZERO; i < ctx->binding_count; ++i) {
        if (script_strings_equal(ctx->bindings[i].name, name)) {
            *out_binding = &ctx->bindings[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult script_context_call_binding(
    ScriptContext *ctx,
    const char *name,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size)
{
    if (ctx == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const ScriptBinding *binding = NULL;
    EngineResult find_res = script_context_find_binding(ctx, name, &binding);
    if (find_res != ENGINE_RESULT_OK) {
        return find_res;
    }
    if (binding->fn == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->state = SCRIPT_STATE_RUNNING;
    EngineResult call_res = binding->fn(binding->user_data, in_args, in_size, out_res, out_size);
    ctx->state = (call_res == ENGINE_RESULT_OK) ? SCRIPT_STATE_READY : SCRIPT_STATE_ERROR;
    return call_res;
}

EngineResult script_context_load_script(
    ScriptContext *ctx,
    const char *name,
    const char *vfs_path,
    ScriptLanguage lang,
    uint32_t *out_script_idx)
{
    if (ctx == NULL || name == NULL || vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->script_count >= SCRIPT_MAX_LOADED_SCRIPTS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = ctx->script_count;
    script_copy_string(ctx->scripts[idx].name, SCRIPT_NAME_MAX_BYTES, name);
    script_copy_string(ctx->scripts[idx].path, SCRIPT_PATH_MAX_BYTES, vfs_path);
    ctx->scripts[idx].language = lang;
    ctx->scripts[idx].is_loaded = true;
    ctx->scripts[idx].byte_count = strlen(vfs_path);
    ctx->script_count += SCRIPT_U32_ONE;
    if (out_script_idx != NULL) {
        *out_script_idx = idx;
    }
    return ENGINE_RESULT_OK;
}

EngineResult script_context_unload_script(
    ScriptContext *ctx,
    uint32_t script_idx)
{
    if (ctx == NULL || script_idx >= ctx->script_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (script_idx + SCRIPT_U32_ONE < ctx->script_count) {
        ctx->scripts[script_idx] = ctx->scripts[ctx->script_count - SCRIPT_U32_ONE];
    }
    ctx->script_count -= SCRIPT_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult script_context_get_script_count(
    const ScriptContext *ctx,
    uint32_t *out_count)
{
    if (ctx == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_count = ctx->script_count;
    return ENGINE_RESULT_OK;
}

EngineResult script_context_execute_chunk(
    ScriptContext *ctx,
    const char *source,
    size_t source_len)
{
    if (ctx == NULL || source == NULL || source_len == SCRIPT_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->state = SCRIPT_STATE_RUNNING;
    uint8_t scratch_out[SCRIPT_NAME_MAX_BYTES] = {0};
    for (uint32_t i = SCRIPT_U32_ZERO; i < ctx->binding_count; ++i) {
        if (ctx->bindings[i].fn != NULL && strstr(source, ctx->bindings[i].name) != NULL) {
            (void)ctx->bindings[i].fn(ctx->bindings[i].user_data, source, source_len, scratch_out, sizeof(scratch_out));
        }
    }
    if (ctx->blueprint_program.instruction_count > SCRIPT_U32_ZERO) {
        engine_result_ignore(blueprint_vm_reset(&ctx->blueprint_vm));
        engine_result_ignore(blueprint_vm_run(&ctx->blueprint_vm, SCRIPT_DEFAULT_BP_MAX_STEPS));
    }
    ctx->state = SCRIPT_STATE_READY;
    return ENGINE_RESULT_OK;
}

EngineResult script_context_execute_blueprint(
    ScriptContext *ctx,
    const BlueprintGraph *graph,
    uint32_t max_steps)
{
    if (ctx == NULL || graph == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->state = SCRIPT_STATE_RUNNING;
    EngineResult res = blueprint_compiler_compile(graph, &ctx->blueprint_program);
    if (res == ENGINE_RESULT_OK) {
        res = blueprint_vm_load_program(&ctx->blueprint_vm, &ctx->blueprint_program);
    }
    if (res == ENGINE_RESULT_OK) {
        uint32_t steps = (max_steps > SCRIPT_U32_ZERO) ? max_steps : SCRIPT_DEFAULT_BP_MAX_STEPS;
        res = blueprint_vm_run(&ctx->blueprint_vm, steps);
    }
    ctx->state = (res == ENGINE_RESULT_OK) ? SCRIPT_STATE_READY : SCRIPT_STATE_ERROR;
    return res;
}
