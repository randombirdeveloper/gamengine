#ifndef CORE_GAME_MODULE_API_TYPES_H
#define CORE_GAME_MODULE_API_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"

typedef struct Allocator Allocator;
typedef struct PlatformWindow PlatformWindow;
typedef struct InputManager InputManager;
typedef struct AudioEngine AudioEngine;
typedef struct I18nContext I18nContext;
typedef struct EcsWorld EcsWorld;
typedef struct VfsContext VfsContext;

typedef struct EngineGameHostServices {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    void *host_context;
    EngineResult (*allocate)(void *host_context, size_t size_bytes, size_t alignment_bytes, void **out_memory);
    EngineResult (*release)(void *host_context, void *memory, size_t size_bytes);
    EngineResult (*read_file)(void *host_context, const char *uri, void *buffer, size_t capacity, size_t *out_size);
    EngineResult (*log_key)(void *host_context, uint32_t severity, const char *locale_key);
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    I18nContext *i18n;
    EcsWorld *ecs;
    VfsContext *vfs;
    bool is_headless;
    uint64_t seed;
    uint64_t capabilities;
} EngineGameHostServices;

typedef struct EngineGameFrameContext {
    uint64_t frame_id;
    float fixed_delta_seconds;
    float frame_delta_seconds;
    float render_alpha;
} EngineGameFrameContext;

typedef struct EngineGameEvent {
    uint32_t type;
    uint32_t code;
    float value_x;
    float value_y;
} EngineGameEvent;

typedef enum EngineGameCapability {
    ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE = 1,
    ENGINE_GAME_CAPABILITY_SNAPSHOT = 2,
    ENGINE_GAME_CAPABILITY_BENCHMARK_INPUT = 3,
    ENGINE_GAME_CAPABILITY_TELEMETRY = 4,
    ENGINE_GAME_CAPABILITY_EDITOR_PREVIEW = 5,
    ENGINE_GAME_CAPABILITY_SCENE_TEMPLATES = 6
} EngineGameCapability;

typedef struct EngineGameSnapshotQuery {
    const char *uri;
    uint32_t variant;
} EngineGameSnapshotQuery;

typedef struct EngineGameModuleQuery {
    uint32_t struct_size;
    uint32_t host_abi_major;
    uint32_t host_abi_minor;
} EngineGameModuleQuery;

typedef struct EngineGameModuleDescriptor {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    const char *module_id;
    const char *game_version;
    const char *required_engine_version;
    uint64_t required_capabilities;
} EngineGameModuleDescriptor;

typedef struct EngineGameModuleApi {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    const char *module_id;
    EngineResult (*query)(EngineGameModuleDescriptor *out_descriptor);
    EngineResult (*create)(const EngineGameHostServices *services, void **out_instance);
    EngineResult (*initialize)(void *instance);
    EngineResult (*load_scene)(void *instance, const char *scene_uri);
    EngineResult (*handle_event)(void *instance, const EngineGameEvent *event);
    EngineResult (*fixed_update)(void *instance, const EngineGameFrameContext *frame);
    EngineResult (*render_extract)(void *instance, const EngineGameFrameContext *frame);
    EngineResult (*render)(void *instance, const EngineGameFrameContext *frame);
    EngineResult (*resize)(void *instance, uint32_t width, uint32_t height);
    EngineResult (*focus_changed)(void *instance, bool has_focus);
    EngineResult (*save_state)(void *instance, const char *save_uri);
    EngineResult (*load_state)(void *instance, const char *save_uri);
    EngineResult (*query_capability)(void *instance, EngineGameCapability capability, void *out_data, size_t out_size);
    EngineResult (*shutdown)(void *instance);
    EngineResult (*destroy)(void *instance);
} EngineGameModuleApi;

typedef EngineResult (*EngineGameModuleQueryFunction)(
    const EngineGameModuleQuery *query,
    EngineGameModuleApi *out_api);

#endif
