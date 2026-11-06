#ifndef PLATFORM_DYNAMIC_LIBRARY_H
#define PLATFORM_DYNAMIC_LIBRARY_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef void (*DynamicLibraryFunction)(void);

typedef struct DynamicLibraryVTable {
    EngineResult (*open)(void *backend_state, const char *path, void **out_handle);
    EngineResult (*load_symbol)(void *backend_state, void *handle, const char *name, DynamicLibraryFunction *out_symbol);
    EngineResult (*close)(void *backend_state, void *handle);
} DynamicLibraryVTable;

typedef struct DynamicLibrary {
    DynamicLibraryVTable vtable;
    void *backend_state;
    void *handle;
    bool is_open;
} DynamicLibrary;

ENGINE_NODISCARD EngineResult dynamic_library_open(
    DynamicLibrary *library,
    const DynamicLibraryVTable *vtable,
    void *backend_state,
    const char *path);

ENGINE_NODISCARD EngineResult dynamic_library_load_symbol(
    DynamicLibrary *library,
    const char *name,
    DynamicLibraryFunction *out_symbol);

ENGINE_NODISCARD EngineResult dynamic_library_close(DynamicLibrary *library);

#endif
