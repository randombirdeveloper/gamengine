#include "game/fps_objective.h"
#include <string.h>

EngineResult fps_objective_manager_init(
    FpsObjectiveManager *mgr,
    Allocator *allocator)
{
    if (mgr == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mgr, (int)FPS_OBJECTIVE_U32_ZERO, sizeof(FpsObjectiveManager));
    mgr->allocator = allocator;
    return ENGINE_RESULT_OK;
}

EngineResult fps_objective_manager_cleanup(FpsObjectiveManager *mgr)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mgr, (int)FPS_OBJECTIVE_U32_ZERO, sizeof(FpsObjectiveManager));
    return ENGINE_RESULT_OK;
}

EngineResult fps_objective_manager_add(
    FpsObjectiveManager *mgr,
    const FpsObjectiveDesc *desc,
    uint32_t initial_status)
{
    if (mgr == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (mgr->count >= FPS_OBJECTIVE_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = mgr->count;
    mgr->descs[idx] = *desc;
    mgr->states[idx].objective_id = desc->objective_id;
    mgr->states[idx].status = initial_status;
    mgr->states[idx].current_count = FPS_OBJECTIVE_U32_ZERO;
    mgr->states[idx].required_count = desc->required_count;
    if (initial_status == FPS_OBJECTIVE_STATUS_ACTIVE && mgr->active_index == FPS_OBJECTIVE_U32_ZERO) {
        mgr->active_index = idx;
    }
    mgr->count += FPS_OBJECTIVE_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_objective_manager_notify_event(
    FpsObjectiveManager *mgr,
    uint32_t type,
    uint64_t target_hash,
    uint32_t delta)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = FPS_OBJECTIVE_U32_ZERO; i < mgr->count; i += FPS_OBJECTIVE_U32_ONE) {
        if (mgr->states[i].status != FPS_OBJECTIVE_STATUS_ACTIVE) {
            continue;
        }
        if (mgr->descs[i].type == type && mgr->descs[i].target_hash == target_hash) {
            mgr->states[i].current_count += delta;
            if (mgr->states[i].current_count >= mgr->states[i].required_count) {
                mgr->states[i].current_count = mgr->states[i].required_count;
                mgr->states[i].status = FPS_OBJECTIVE_STATUS_COMPLETED;
                for (uint32_t j = i + FPS_OBJECTIVE_U32_ONE; j < mgr->count; j += FPS_OBJECTIVE_U32_ONE) {
                    if (mgr->states[j].status == FPS_OBJECTIVE_STATUS_LOCKED) {
                        mgr->states[j].status = FPS_OBJECTIVE_STATUS_ACTIVE;
                        mgr->active_index = j;
                        break;
                    }
                }
            }
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_objective_manager_get_state(
    const FpsObjectiveManager *mgr,
    uint32_t objective_id,
    FpsObjectiveState *out_state)
{
    if (mgr == NULL || out_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = FPS_OBJECTIVE_U32_ZERO; i < mgr->count; i += FPS_OBJECTIVE_U32_ONE) {
        if (mgr->states[i].objective_id == objective_id) {
            *out_state = mgr->states[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult fps_objective_manager_set_status(
    FpsObjectiveManager *mgr,
    uint32_t objective_id,
    uint32_t status)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = FPS_OBJECTIVE_U32_ZERO; i < mgr->count; i += FPS_OBJECTIVE_U32_ONE) {
        if (mgr->states[i].objective_id == objective_id) {
            mgr->states[i].status = status;
            if (status == FPS_OBJECTIVE_STATUS_ACTIVE) {
                mgr->active_index = i;
            }
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

bool fps_objective_manager_is_all_completed(const FpsObjectiveManager *mgr)
{
    if (mgr == NULL || mgr->count == FPS_OBJECTIVE_U32_ZERO) {
        return false;
    }
    for (uint32_t i = FPS_OBJECTIVE_U32_ZERO; i < mgr->count; i += FPS_OBJECTIVE_U32_ONE) {
        if (mgr->states[i].status != FPS_OBJECTIVE_STATUS_COMPLETED) {
            return false;
        }
    }
    return true;
}

uint32_t fps_objective_manager_get_active_id(const FpsObjectiveManager *mgr)
{
    if (mgr == NULL || mgr->count == FPS_OBJECTIVE_U32_ZERO) {
        return FPS_OBJECTIVE_U32_ZERO;
    }
    for (uint32_t i = FPS_OBJECTIVE_U32_ZERO; i < mgr->count; i += FPS_OBJECTIVE_U32_ONE) {
        if (mgr->states[i].status == FPS_OBJECTIVE_STATUS_ACTIVE) {
            return mgr->states[i].objective_id;
        }
    }
    return FPS_OBJECTIVE_U32_ZERO;
}
