#ifndef SCRIPT_CONTEXT_H
#define SCRIPT_CONTEXT_H

#include "blueprint/blueprint_vm.h"
#include "memory/allocator.h"
#include "script/script_defs.h"

typedef struct ScriptContext
{
    Allocator *allocator;
    ScriptState state;
    ScriptLanguage default_language;
    uint32_t binding_count;
    ScriptBinding bindings[SCRIPT_MAX_BINDINGS];
    uint32_t script_count;
    ScriptDescriptor scripts[SCRIPT_MAX_LOADED_SCRIPTS];
    size_t total_memory_allocated;
    BlueprintProgram blueprint_program;
    BlueprintVm blueprint_vm;
} ScriptContext;

EngineResult script_context_init(
    ScriptContext *ctx,
    Allocator *allocator,
    ScriptLanguage default_lang);

EngineResult script_context_cleanup(
    ScriptContext *ctx);

EngineResult script_context_register_function(
    ScriptContext *ctx,
    const char *name,
    ScriptNativeFn fn,
    void *user_data);

EngineResult script_context_find_binding(
    const ScriptContext *ctx,
    const char *name,
    const ScriptBinding **out_binding);

EngineResult script_context_call_binding(
    ScriptContext *ctx,
    const char *name,
    const void *in_args,
    size_t in_size,
    void *out_res,
    size_t out_size);

EngineResult script_context_load_script(
    ScriptContext *ctx,
    const char *name,
    const char *vfs_path,
    ScriptLanguage lang,
    uint32_t *out_script_idx);

EngineResult script_context_unload_script(
    ScriptContext *ctx,
    uint32_t script_idx);

EngineResult script_context_get_script_count(
    const ScriptContext *ctx,
    uint32_t *out_count);

EngineResult script_context_execute_chunk(
    ScriptContext *ctx,
    const char *source,
    size_t source_len);

EngineResult script_context_execute_blueprint(
    ScriptContext *ctx,
    const BlueprintGraph *graph,
    uint32_t max_steps);

#endif
