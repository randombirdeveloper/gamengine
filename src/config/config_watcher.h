#ifndef CONFIG_CONFIG_WATCHER_H
#define CONFIG_CONFIG_WATCHER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "config/config_schema.h"
#include "config/config_store.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef void (*ConfigReloadFn)(
    void *user_data,
    StringView config_uri,
    const ConfigStore *updated_store,
    uint32_t reload_generation);

typedef struct ConfigReloadCallback {
    ConfigReloadFn on_reload;
    void *user_data;
} ConfigReloadCallback;

typedef struct ConfigWatcherDesc {
    Allocator *allocator;
    const VfsContext *vfs;
    StringView config_uri;
    const ConfigFieldSchema *schema_fields;
    size_t schema_field_count;
} ConfigWatcherDesc;

typedef struct ConfigWatcher ConfigWatcher;

ENGINE_NODISCARD EngineResult config_watcher_create(
    const ConfigWatcherDesc *desc,
    ConfigWatcher **out_watcher);

ENGINE_NODISCARD EngineResult config_watcher_destroy(ConfigWatcher *watcher);

const ConfigStore *config_watcher_active_store(const ConfigWatcher *watcher);

uint32_t config_watcher_generation(const ConfigWatcher *watcher);

ENGINE_NODISCARD EngineResult config_watcher_subscribe(
    ConfigWatcher *watcher,
    ConfigReloadCallback callback);

ENGINE_NODISCARD EngineResult config_watcher_poll(
    ConfigWatcher *watcher,
    bool *out_reloaded);

#endif
