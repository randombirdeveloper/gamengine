#include "core/game_module.h"
#include <string.h>

EngineResult game_module_registry_init(GameModuleRegistry *reg)
{
    if (reg == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    reg->count = GAME_MODULE_ZERO_U32;
    reg->active_index = GAME_MODULE_NO_ACTIVE_INDEX;
    reg->is_active_initialized = false;
    for (uint32_t i = GAME_MODULE_ZERO_U32; i < GAME_MODULE_MAX_COUNT; ++i) {
        reg->modules[i].module_name = NULL;
        reg->modules[i].version_major = GAME_MODULE_ZERO_U32;
        reg->modules[i].version_minor = GAME_MODULE_ZERO_U32;
        reg->modules[i].user_data = NULL;
        reg->modules[i].vtable.init = NULL;
        reg->modules[i].vtable.update = NULL;
        reg->modules[i].vtable.render = NULL;
        reg->modules[i].vtable.shutdown = NULL;
    }
    return ENGINE_RESULT_OK;
}

EngineResult game_module_register(
    GameModuleRegistry *reg,
    const GameModuleDesc *desc)
{
    if (reg == NULL || desc == NULL || desc->module_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (reg->count >= GAME_MODULE_MAX_COUNT) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t i = GAME_MODULE_ZERO_U32; i < reg->count; ++i) {
        if (strcmp(reg->modules[i].module_name, desc->module_name) == GAME_MODULE_STR_MATCH) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    reg->modules[reg->count] = *desc;
    if (reg->active_index < GAME_MODULE_ZERO_I32) {
        reg->active_index = (int32_t)reg->count;
    }
    reg->count += GAME_MODULE_ONE_U32;
    return ENGINE_RESULT_OK;
}

EngineResult game_module_set_active(
    GameModuleRegistry *reg,
    const char *name)
{
    if (reg == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = GAME_MODULE_ZERO_U32; i < reg->count; ++i) {
        if (strcmp(reg->modules[i].module_name, name) == GAME_MODULE_STR_MATCH) {
            if (reg->is_active_initialized) {
                game_module_shutdown_active(reg);
            }
            reg->active_index = (int32_t)i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

const GameModuleDesc *game_module_get_active(
    const GameModuleRegistry *reg)
{
    if (reg == NULL || reg->active_index < GAME_MODULE_ZERO_I32 || (uint32_t)reg->active_index >= reg->count) {
        return NULL;
    }
    return &reg->modules[reg->active_index];
}

EngineResult game_module_init_active(GameModuleRegistry *reg)
{
    if (reg == NULL || reg->active_index < GAME_MODULE_ZERO_I32 || (uint32_t)reg->active_index >= reg->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    GameModuleDesc *desc = &reg->modules[reg->active_index];
    if (desc->vtable.init != NULL) {
        EngineResult res = desc->vtable.init(desc->user_data);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
    }
    reg->is_active_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult game_module_update_active(
    GameModuleRegistry *reg,
    float delta_time)
{
    if (reg == NULL || reg->active_index < GAME_MODULE_ZERO_I32 || (uint32_t)reg->active_index >= reg->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (!reg->is_active_initialized) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    GameModuleDesc *desc = &reg->modules[reg->active_index];
    if (desc->vtable.update != NULL) {
        return desc->vtable.update(desc->user_data, delta_time);
    }
    return ENGINE_RESULT_OK;
}

EngineResult game_module_render_active(GameModuleRegistry *reg)
{
    if (reg == NULL || reg->active_index < GAME_MODULE_ZERO_I32 || (uint32_t)reg->active_index >= reg->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (!reg->is_active_initialized) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    GameModuleDesc *desc = &reg->modules[reg->active_index];
    if (desc->vtable.render != NULL) {
        return desc->vtable.render(desc->user_data);
    }
    return ENGINE_RESULT_OK;
}

void game_module_shutdown_active(GameModuleRegistry *reg)
{
    if (reg == NULL || reg->active_index < GAME_MODULE_ZERO_I32 || (uint32_t)reg->active_index >= reg->count) {
        return;
    }
    if (!reg->is_active_initialized) {
        return;
    }
    GameModuleDesc *desc = &reg->modules[reg->active_index];
    if (desc->vtable.shutdown != NULL) {
        desc->vtable.shutdown(desc->user_data);
    }
    reg->is_active_initialized = false;
}
