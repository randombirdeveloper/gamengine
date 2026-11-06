#include "platform/dynamic_library.h"
#include <stddef.h>

EngineResult dynamic_library_open(
    DynamicLibrary *library,
    const DynamicLibraryVTable *vtable,
    void *backend_state,
    const char *path)
{
    void *handle = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    if (library == NULL || vtable == NULL || path == NULL ||
        vtable->open == NULL || vtable->load_symbol == NULL || vtable->close == NULL ||
        library->is_open) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = vtable->open(backend_state, path, &handle);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (handle == NULL) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    library->vtable = *vtable;
    library->backend_state = backend_state;
    library->handle = handle;
    library->is_open = true;
    return ENGINE_RESULT_OK;
}

EngineResult dynamic_library_load_symbol(
    DynamicLibrary *library,
    const char *name,
    DynamicLibraryFunction *out_symbol)
{
    if (library == NULL || name == NULL || out_symbol == NULL ||
        !library->is_open || library->handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_symbol = NULL;
    return library->vtable.load_symbol(
        library->backend_state,
        library->handle,
        name,
        out_symbol);
}

EngineResult dynamic_library_close(DynamicLibrary *library)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (library == NULL || !library->is_open || library->handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = library->vtable.close(library->backend_state, library->handle);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    *library = (DynamicLibrary){.is_open = false};
    return ENGINE_RESULT_OK;
}
