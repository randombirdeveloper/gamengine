#include "platform/backend_mock/mock_dynamic_library.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"

static EngineResult open_library(void *backend_state, const char *path, void **out_handle)
{
    MockDynamicLibraryBackend *backend = backend_state;
    if (backend == NULL || path == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (backend->open_result != ENGINE_RESULT_OK) {
        return backend->open_result;
    }
    if (strcmp(path, backend->expected_path) != I32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    backend->loaded = true;
    backend->open_count += U32_ONE;
    *out_handle = backend;
    return ENGINE_RESULT_OK;
}

static EngineResult load_symbol(void *backend_state, void *handle, const char *name, DynamicLibraryFunction *out_symbol)
{
    MockDynamicLibraryBackend *backend = backend_state;
    if (backend == NULL || handle != backend || name == NULL || out_symbol == NULL || !backend->loaded) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (backend->symbol_result != ENGINE_RESULT_OK) {
        return backend->symbol_result;
    }
    if (strcmp(name, backend->expected_symbol) != I32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_symbol = backend->symbol_address;
    return ENGINE_RESULT_OK;
}

static EngineResult close_library(void *backend_state, void *handle)
{
    MockDynamicLibraryBackend *backend = backend_state;
    if (backend == NULL || handle != backend || !backend->loaded) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    backend->loaded = false;
    backend->close_count += U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult mock_dynamic_library_init(
    MockDynamicLibraryBackend *backend,
    const char *expected_path,
    const char *expected_symbol,
    DynamicLibraryFunction symbol_address)
{
    if (backend == NULL || expected_path == NULL || expected_symbol == NULL || symbol_address == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *backend = (MockDynamicLibraryBackend){.loaded = false};
    backend->expected_path = expected_path;
    backend->expected_symbol = expected_symbol;
    backend->symbol_address = symbol_address;
    backend->open_result = ENGINE_RESULT_OK;
    backend->symbol_result = ENGINE_RESULT_OK;
    return ENGINE_RESULT_OK;
}

void mock_dynamic_library_set_results(
    MockDynamicLibraryBackend *backend,
    EngineResult open_result,
    EngineResult symbol_result)
{
    if (backend != NULL) {
        backend->open_result = open_result;
        backend->symbol_result = symbol_result;
    }
}

DynamicLibraryVTable mock_dynamic_library_vtable(void)
{
    DynamicLibraryVTable vtable = {open_library, load_symbol, close_library};
    return vtable;
}
