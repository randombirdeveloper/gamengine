#include "platform/backend_sdl3/sdl3_dynamic_library.h"
#include <stddef.h>
#include <SDL3/SDL.h>

static EngineResult open_library(void *backend_state, const char *path, void **out_handle)
{
    (void)backend_state;
    if (path == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_handle = SDL_LoadObject(path);
    return (*out_handle != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult load_symbol(void *backend_state, void *handle, const char *name, DynamicLibraryFunction *out_symbol)
{
    (void)backend_state;
    if (handle == NULL || name == NULL || out_symbol == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_symbol = SDL_LoadFunction(handle, name);
    return (*out_symbol != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult close_library(void *backend_state, void *handle)
{
    (void)backend_state;
    if (handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SDL_UnloadObject(handle);
    return ENGINE_RESULT_OK;
}

DynamicLibraryVTable sdl3_dynamic_library_vtable(void)
{
    DynamicLibraryVTable vtable = {open_library, load_symbol, close_library};
    return vtable;
}
