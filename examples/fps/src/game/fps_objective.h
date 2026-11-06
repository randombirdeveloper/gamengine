#ifndef GAME_FPS_OBJECTIVE_H
#define GAME_FPS_OBJECTIVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_objective_defs.h"
#include "memory/allocator.h"

typedef struct FpsObjectiveDesc {
    uint32_t objective_id;
    uint32_t section_id;
    uint32_t type;
    uint64_t target_hash;
    uint32_t required_count;
} FpsObjectiveDesc;

typedef struct FpsObjectiveState {
    uint32_t objective_id;
    uint32_t status;
    uint32_t current_count;
    uint32_t required_count;
} FpsObjectiveState;

typedef struct FpsObjectiveManager {
    Allocator *allocator;
    FpsObjectiveDesc descs[FPS_OBJECTIVE_MAX_ENTRIES];
    FpsObjectiveState states[FPS_OBJECTIVE_MAX_ENTRIES];
    uint32_t count;
    uint32_t active_index;
} FpsObjectiveManager;

ENGINE_NODISCARD EngineResult fps_objective_manager_init(
    FpsObjectiveManager *mgr,
    Allocator *allocator);

ENGINE_NODISCARD EngineResult fps_objective_manager_cleanup(
    FpsObjectiveManager *mgr);

ENGINE_NODISCARD EngineResult fps_objective_manager_add(
    FpsObjectiveManager *mgr,
    const FpsObjectiveDesc *desc,
    uint32_t initial_status);

ENGINE_NODISCARD EngineResult fps_objective_manager_notify_event(
    FpsObjectiveManager *mgr,
    uint32_t type,
    uint64_t target_hash,
    uint32_t delta);

ENGINE_NODISCARD EngineResult fps_objective_manager_get_state(
    const FpsObjectiveManager *mgr,
    uint32_t objective_id,
    FpsObjectiveState *out_state);

ENGINE_NODISCARD EngineResult fps_objective_manager_set_status(
    FpsObjectiveManager *mgr,
    uint32_t objective_id,
    uint32_t status);

ENGINE_NODISCARD bool fps_objective_manager_is_all_completed(
    const FpsObjectiveManager *mgr);

ENGINE_NODISCARD uint32_t fps_objective_manager_get_active_id(
    const FpsObjectiveManager *mgr);

#endif
