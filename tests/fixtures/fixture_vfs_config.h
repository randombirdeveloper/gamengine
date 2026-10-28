#ifndef TESTS_FIXTURES_FIXTURE_VFS_CONFIG_H
#define TESTS_FIXTURES_FIXTURE_VFS_CONFIG_H

#include <stdbool.h>
#include "config/config_store.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "i18n/i18n_context.h"
#include "log/log_context.h"
#include "log/log_sink_memory.h"
#include "log/log_sink_vfs.h"
#include "memory/allocator.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

typedef struct FixtureDataTriad {
    Allocator *allocator;
    VfsContext vfs;
    bool has_vfs;
    VfsBackendMock *config_mock;
    VfsBackendMock *locales_mock;
    VfsBackendMock *user_mock;
    ConfigStore *engine_config;
    I18nContext *i18n;
    LogContext *logger;
    LogMemorySink *memory_log_sink;
    LogVfsSink *vfs_log_sink;
} FixtureDataTriad;

ENGINE_NODISCARD EngineResult fixture_data_triad_create_mock(
    Allocator *allocator,
    FixtureDataTriad *out_triad);

void fixture_data_triad_destroy(FixtureDataTriad *triad);

#endif
