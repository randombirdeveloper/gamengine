#include "core/engine_game_runtime.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/game_module_loader_defs.h"
#include "platform/platform_defs.h"
#include "memory/allocator.h"
#include "memory/memory_defs.h"

struct EngineGameRuntime {
    Allocator *allocator;
    GameModuleLoader loader;
    EngineGameModuleApi api;
    EngineGameModuleDescriptor descriptor;
    void *instance;
    bool is_loaded;
    bool is_initialized;
    bool is_dynamic;
};

static void resolve_module_path(const char *name_or_path, char *out_buf, size_t out_capacity)
{
    if (name_or_path == NULL || out_buf == NULL || out_capacity == SIZE_ZERO) { return; }
    const char *base = name_or_path;
    if (strcmp(name_or_path, ENGINE_GAME_MODULE_ID_FPS3D) == I32_ZERO) {
        base = ENGINE_GAME_MODULE_NAME_FPS;
    } else if (strcmp(name_or_path, ENGINE_GAME_MODULE_ID_DUNGEON) == I32_ZERO) {
        base = ENGINE_GAME_MODULE_NAME_DUNGEON;
    }
    bool has_ext = false;
    for (size_t i = INDEX_FIRST; base[i] != CHAR_NULL_TERMINATOR; i += INDEX_STEP) {
        if (base[i] == ENGINE_GAME_CHAR_DOT || base[i] == ENGINE_GAME_CHAR_SLASH ||
            base[i] == ENGINE_GAME_CHAR_BACKSLASH) {
            has_ext = true;
            break;
        }
    }
    out_buf[INDEX_FIRST] = CHAR_NULL_TERMINATOR;
    if (has_ext) {
        size_t len = strlen(base);
        if (len < out_capacity) { memcpy(out_buf, base, len + SIZE_ONE); }
        return;
    }
    size_t pfx_len = strlen(ENGINE_GAME_MODULE_LIB_PREFIX);
    size_t base_len = strlen(base);
    size_t sfx_len = strlen(ENGINE_GAME_MODULE_LIB_SUFFIX);
    if (pfx_len + base_len + sfx_len + SIZE_ONE <= out_capacity) {
        memcpy(out_buf, ENGINE_GAME_MODULE_LIB_PREFIX, pfx_len);
        memcpy(out_buf + pfx_len, base, base_len);
        memcpy(out_buf + pfx_len + base_len, ENGINE_GAME_MODULE_LIB_SUFFIX, sfx_len + SIZE_ONE);
    }
}

static bool check_capabilities(const EngineGameModuleDescriptor *desc, const EngineGameHostServices *services)
{
    if (desc == NULL || services == NULL) { return false; }
    uint64_t missing = desc->required_capabilities & ~services->capabilities;
    if (missing != U64_ZERO) {
        if (services->log_key != NULL) {
            engine_result_ignore(services->log_key(services->host_context, U32_ONE, GAME_MODULE_LOCALE_KEY_ERR_CAPABILITY));
        }
        return false;
    }
    return true;
}

EngineResult engine_game_runtime_create(Allocator *allocator, EngineGameRuntime **out_runtime)
{
    if (allocator == NULL || out_runtime == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_runtime = NULL;
    EngineGameRuntime *rt = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(EngineGameRuntime),
        MEMORY_PTR_ALIGNMENT_BYTES, (void **)&rt);
    if (res != ENGINE_RESULT_OK) { return res; }
    rt->allocator = allocator;
    *out_runtime = rt;
    return ENGINE_RESULT_OK;
}

EngineResult engine_game_runtime_load_module(
    EngineGameRuntime *runtime,
    const char *module_name_or_path,
    const DynamicLibraryVTable *dl_vtable,
    void *dl_backend_state,
    const EngineGameHostServices *services)
{
    if (runtime == NULL || module_name_or_path == NULL || dl_vtable == NULL || services == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (runtime->is_loaded) { engine_result_ignore(engine_game_runtime_shutdown(runtime)); }
    char path_buf[ENGINE_GAME_RUNTIME_PATH_MAX_LEN] = {0};
    resolve_module_path(module_name_or_path, path_buf, sizeof(path_buf));
    if (path_buf[INDEX_FIRST] == CHAR_NULL_TERMINATOR) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult res = game_module_loader_open(&runtime->loader, dl_vtable, dl_backend_state, path_buf);
    if (res != ENGINE_RESULT_OK) { return res; }
    runtime->api = *game_module_loader_api(&runtime->loader);
    runtime->descriptor = *game_module_loader_descriptor(&runtime->loader);
    runtime->is_dynamic = true;
    if (!check_capabilities(&runtime->descriptor, services)) {
        engine_result_ignore(game_module_loader_close(&runtime->loader));
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    res = runtime->api.create(services, &runtime->instance);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(game_module_loader_close(&runtime->loader));
        return res;
    }
    res = runtime->api.initialize(runtime->instance);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(runtime->api.destroy(runtime->instance));
        runtime->instance = NULL;
        engine_result_ignore(game_module_loader_close(&runtime->loader));
        return res;
    }
    runtime->is_loaded = true;
    runtime->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult engine_game_runtime_bind_api(
    EngineGameRuntime *runtime,
    const EngineGameModuleApi *api,
    const EngineGameHostServices *services)
{
    if (runtime == NULL || api == NULL || services == NULL || api->create == NULL || api->query == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (runtime->is_loaded) { engine_result_ignore(engine_game_runtime_shutdown(runtime)); }
    runtime->api = *api;
    runtime->is_dynamic = false;
    EngineResult res = api->query(&runtime->descriptor);
    if (res != ENGINE_RESULT_OK) { return res; }
    if (!check_capabilities(&runtime->descriptor, services)) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    res = runtime->api.create(services, &runtime->instance);
    if (res != ENGINE_RESULT_OK) { return res; }
    if (runtime->api.initialize != NULL) {
        res = runtime->api.initialize(runtime->instance);
        if (res != ENGINE_RESULT_OK) {
            if (runtime->api.destroy != NULL) {
                engine_result_ignore(runtime->api.destroy(runtime->instance));
                runtime->instance = NULL;
            }
            return res;
        }
    }
    runtime->is_loaded = true;
    runtime->is_initialized = true;
    return ENGINE_RESULT_OK;
}

bool engine_game_runtime_is_loaded(const EngineGameRuntime *runtime)
{
    return runtime != NULL && runtime->is_loaded;
}

bool engine_game_runtime_wants_mouse_capture(const EngineGameRuntime *runtime)
{
    if (runtime == NULL || !runtime->is_loaded || runtime->api.query_capability == NULL) { return false; }
    bool capture = false;
    EngineResult res = runtime->api.query_capability(runtime->instance,
        ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE, &capture, sizeof(capture));
    return (res == ENGINE_RESULT_OK) ? capture : false;
}

void engine_game_runtime_focus_changed(EngineGameRuntime *runtime, bool has_focus)
{
    if (runtime != NULL && runtime->is_loaded && runtime->api.focus_changed != NULL) {
        engine_result_ignore(runtime->api.focus_changed(runtime->instance, has_focus));
    }
}

void engine_game_runtime_resize(EngineGameRuntime *runtime, uint32_t width, uint32_t height)
{
    if (runtime != NULL && runtime->is_loaded && runtime->api.resize != NULL) {
        engine_result_ignore(runtime->api.resize(runtime->instance, width, height));
    }
}

void engine_game_runtime_handle_key_down(EngineGameRuntime *runtime, uint32_t scancode)
{
    if (runtime != NULL && runtime->is_loaded && runtime->api.handle_event != NULL) {
        EngineGameEvent ev = {0};
        ev.type = (uint32_t)PLATFORM_EVENT_KEY_DOWN;
        ev.code = scancode;
        engine_result_ignore(runtime->api.handle_event(runtime->instance, &ev));
    }
}

EngineResult engine_game_runtime_load_scene(EngineGameRuntime *runtime, const char *scene_uri)
{
    if (runtime == NULL || !runtime->is_loaded || scene_uri == NULL || runtime->api.load_scene == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return runtime->api.load_scene(runtime->instance, scene_uri);
}

EngineResult engine_game_runtime_fixed_update(EngineGameRuntime *runtime, float fixed_delta_seconds)
{
    if (runtime == NULL || !runtime->is_loaded || runtime->api.fixed_update == NULL) { return ENGINE_RESULT_OK; }
    EngineGameFrameContext frame = {0};
    frame.fixed_delta_seconds = fixed_delta_seconds;
    return runtime->api.fixed_update(runtime->instance, &frame);
}

EngineResult engine_game_runtime_render_extract(EngineGameRuntime *runtime, float fixed_delta_seconds)
{
    if (runtime == NULL || !runtime->is_loaded || runtime->api.render_extract == NULL) { return ENGINE_RESULT_OK; }
    EngineGameFrameContext frame = {0};
    frame.fixed_delta_seconds = fixed_delta_seconds;
    return runtime->api.render_extract(runtime->instance, &frame);
}

EngineResult engine_game_runtime_render(
    EngineGameRuntime *runtime,
    uint64_t frame_id,
    float frame_delta_seconds,
    float render_alpha)
{
    if (runtime == NULL || !runtime->is_loaded || runtime->api.render == NULL) { return ENGINE_RESULT_OK; }
    EngineGameFrameContext frame = {0};
    frame.frame_id = frame_id;
    frame.frame_delta_seconds = frame_delta_seconds;
    frame.render_alpha = render_alpha;
    return runtime->api.render(runtime->instance, &frame);
}

EngineResult engine_game_runtime_save_snapshot(EngineGameRuntime *runtime, StringView uri, uint32_t variant)
{
    if (runtime == NULL || !runtime->is_loaded || runtime->api.query_capability == NULL) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    char uri_buf[ENGINE_GAME_RUNTIME_PATH_MAX_LEN] = {0};
    if (uri.length_bytes >= sizeof(uri_buf)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memcpy(uri_buf, uri.bytes, uri.length_bytes);
    uri_buf[uri.length_bytes] = CHAR_NULL_TERMINATOR;
    EngineGameSnapshotQuery snap = {0};
    snap.uri = uri_buf;
    snap.variant = variant;
    return runtime->api.query_capability(runtime->instance,
        ENGINE_GAME_CAPABILITY_SNAPSHOT, &snap, sizeof(snap));
}

EngineResult engine_game_runtime_save_state(EngineGameRuntime *runtime, const char *save_uri)
{
    if (runtime == NULL || !runtime->is_loaded || save_uri == NULL || runtime->api.save_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return runtime->api.save_state(runtime->instance, save_uri);
}

EngineResult engine_game_runtime_load_state(EngineGameRuntime *runtime, const char *save_uri)
{
    if (runtime == NULL || !runtime->is_loaded || save_uri == NULL || runtime->api.load_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return runtime->api.load_state(runtime->instance, save_uri);
}

const EngineGameModuleDescriptor *engine_game_runtime_descriptor(const EngineGameRuntime *runtime)
{
    return (runtime != NULL && runtime->is_loaded) ? &runtime->descriptor : NULL;
}

EngineResult engine_game_runtime_shutdown(EngineGameRuntime *runtime)
{
    if (runtime == NULL || !runtime->is_loaded) { return ENGINE_RESULT_OK; }
    if (runtime->is_initialized && runtime->api.shutdown != NULL) {
        engine_result_ignore(runtime->api.shutdown(runtime->instance));
        runtime->is_initialized = false;
    }
    if (runtime->instance != NULL && runtime->api.destroy != NULL) {
        engine_result_ignore(runtime->api.destroy(runtime->instance));
        runtime->instance = NULL;
    }
    if (runtime->is_dynamic) {
        engine_result_ignore(game_module_loader_close(&runtime->loader));
        runtime->is_dynamic = false;
    }
    runtime->is_loaded = false;
    return ENGINE_RESULT_OK;
}

EngineResult engine_game_runtime_destroy(EngineGameRuntime *runtime)
{
    if (runtime == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = runtime->allocator;
    engine_result_ignore(engine_game_runtime_shutdown(runtime));
    return allocator_free(allocator, runtime, sizeof(EngineGameRuntime));
}
