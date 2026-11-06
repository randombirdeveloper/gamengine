#include "core/game_module_loader.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "core/game_module_loader_defs.h"

typedef union GameModuleQueryConversion {
    DynamicLibraryFunction dynamic_function;
    EngineGameModuleQueryFunction query_function;
} GameModuleQueryConversion;

static bool api_is_complete(const EngineGameModuleApi *api)
{
    return api->struct_size >= sizeof(EngineGameModuleApi) &&
        api->abi_major == GAME_MODULE_LOADER_ABI_MAJOR &&
        api->module_id != NULL &&
        api->query != NULL &&
        api->create != NULL &&
        api->initialize != NULL &&
        api->load_scene != NULL &&
        api->handle_event != NULL &&
        api->fixed_update != NULL &&
        api->render_extract != NULL &&
        api->render != NULL &&
        api->resize != NULL &&
        api->focus_changed != NULL &&
        api->save_state != NULL &&
        api->load_state != NULL &&
        api->query_capability != NULL &&
        api->shutdown != NULL &&
        api->destroy != NULL;
}

static bool descriptor_is_valid(const EngineGameModuleDescriptor *desc)
{
    return desc != NULL &&
        desc->struct_size >= sizeof(EngineGameModuleDescriptor) &&
        desc->abi_major == GAME_MODULE_LOADER_ABI_MAJOR &&
        desc->module_id != NULL &&
        desc->game_version != NULL &&
        desc->required_engine_version != NULL;
}

EngineResult game_module_loader_open(
    GameModuleLoader *loader,
    const DynamicLibraryVTable *vtable,
    void *backend_state,
    const char *library_path)
{
    GameModuleQueryConversion conversion = {.dynamic_function = NULL};
    EngineGameModuleQuery query = {.struct_size = U32_ZERO};
    EngineGameModuleApi api = {.struct_size = U32_ZERO};
    EngineGameModuleDescriptor desc = {.struct_size = U32_ZERO};
    EngineResult status = ENGINE_RESULT_OK;
    if (loader == NULL || vtable == NULL || library_path == NULL || loader->is_loaded) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = dynamic_library_open(&loader->library, vtable, backend_state, library_path);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = dynamic_library_load_symbol(&loader->library,
        GAME_MODULE_LOADER_QUERY_SYMBOL, &conversion.dynamic_function);
    if (status == ENGINE_RESULT_OK) {
        query.struct_size = sizeof(EngineGameModuleQuery);
        query.host_abi_major = GAME_MODULE_LOADER_ABI_MAJOR;
        query.host_abi_minor = GAME_MODULE_LOADER_ABI_MINOR;
        status = conversion.query_function(&query, &api);
    }
    if (status == ENGINE_RESULT_OK && !api_is_complete(&api)) {
        status = ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    if (status == ENGINE_RESULT_OK) {
        status = api.query(&desc);
        if (status == ENGINE_RESULT_OK && !descriptor_is_valid(&desc)) {
            status = ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(dynamic_library_close(&loader->library));
        return status;
    }
    loader->api = api;
    loader->descriptor = desc;
    loader->is_loaded = true;
    return ENGINE_RESULT_OK;
}

const EngineGameModuleApi *game_module_loader_api(const GameModuleLoader *loader)
{
    return (loader != NULL && loader->is_loaded) ? &loader->api : NULL;
}

const EngineGameModuleDescriptor *game_module_loader_descriptor(const GameModuleLoader *loader)
{
    return (loader != NULL && loader->is_loaded) ? &loader->descriptor : NULL;
}

EngineResult game_module_loader_close(GameModuleLoader *loader)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (loader == NULL || !loader->is_loaded) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = dynamic_library_close(&loader->library);
    if (status == ENGINE_RESULT_OK) {
        *loader = (GameModuleLoader){.is_loaded = false};
    }
    return status;
}
