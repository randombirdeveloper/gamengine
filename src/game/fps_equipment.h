#ifndef GAME_FPS_EQUIPMENT_H
#define GAME_FPS_EQUIPMENT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"

typedef struct FpsEquipmentSlot {
    bool is_equipped;
    uint32_t defense_value;
    uint32_t durability;
    const char *mesh_asset_path;
} FpsEquipmentSlot;

typedef struct FpsEquipment {
    FpsEquipmentSlot slots[FPS_EQUIP_SLOT_COUNT];
} FpsEquipment;

ENGINE_NODISCARD EngineResult fps_equipment_init(
    FpsEquipment *equipment);

ENGINE_NODISCARD EngineResult fps_equipment_toggle_slot(
    FpsEquipment *equipment,
    uint32_t slot_index,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_equipment_get_total_defense(
    const FpsEquipment *equipment,
    uint32_t *out_total_defense);

ENGINE_NODISCARD EngineResult fps_equipment_is_slot_equipped(
    const FpsEquipment *equipment,
    uint32_t slot_index,
    bool *out_is_equipped);

ENGINE_NODISCARD EngineResult fps_equipment_get_slot_mesh_path(
    const FpsEquipment *equipment,
    uint32_t slot_index,
    const char **out_mesh_path);

#endif
