#include "game/fps_equipment.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_equipment_defs.h"

EngineResult fps_equipment_init(FpsEquipment *equipment)
{
    if (equipment == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsEquipmentSlot *helmet = &equipment->slots[FPS_EQUIP_HELMET];
    helmet->is_equipped = true;
    helmet->defense_value = FPS_HELMET_DEFENSE;
    helmet->durability = FPS_DURABILITY_FULL;
    helmet->mesh_asset_path = FPS_PATH_HELMET;

    FpsEquipmentSlot *jacket = &equipment->slots[FPS_EQUIP_JACKET];
    jacket->is_equipped = true;
    jacket->defense_value = FPS_JACKET_DEFENSE;
    jacket->durability = FPS_DURABILITY_FULL;
    jacket->mesh_asset_path = FPS_PATH_JACKET;

    FpsEquipmentSlot *jeans = &equipment->slots[FPS_EQUIP_JEANS];
    jeans->is_equipped = true;
    jeans->defense_value = FPS_JEANS_DEFENSE;
    jeans->durability = FPS_DURABILITY_FULL;
    jeans->mesh_asset_path = FPS_PATH_JEANS;

    FpsEquipmentSlot *boots = &equipment->slots[FPS_EQUIP_BOOTS];
    boots->is_equipped = true;
    boots->defense_value = FPS_BOOTS_DEFENSE;
    boots->durability = FPS_DURABILITY_FULL;
    boots->mesh_asset_path = FPS_PATH_BOOTS;

    FpsEquipmentSlot *gloves = &equipment->slots[FPS_EQUIP_GLOVES];
    gloves->is_equipped = true;
    gloves->defense_value = FPS_GLOVES_DEFENSE;
    gloves->durability = FPS_DURABILITY_FULL;
    gloves->mesh_asset_path = FPS_PATH_GLOVES;

    FpsEquipmentSlot *backpack = &equipment->slots[FPS_EQUIP_BACKPACK];
    backpack->is_equipped = false;
    backpack->defense_value = FPS_U32_ZERO;
    backpack->durability = FPS_DURABILITY_FULL;
    backpack->mesh_asset_path = FPS_PATH_BACKPACK;

    return ENGINE_RESULT_OK;
}

EngineResult fps_equipment_toggle_slot(
    FpsEquipment *equipment,
    uint32_t slot_index,
    uint32_t *out_audio_event)
{
    if (equipment == NULL || slot_index >= FPS_EQUIP_SLOT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    equipment->slots[slot_index].is_equipped = !equipment->slots[slot_index].is_equipped;
    if (out_audio_event != NULL) {
        *out_audio_event = FPS_AUDIO_EVENT_EQUIP;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_equipment_get_total_defense(
    const FpsEquipment *equipment,
    uint32_t *out_total_defense)
{
    if (equipment == NULL || out_total_defense == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t total = FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < FPS_EQUIP_SLOT_COUNT; i += FPS_U32_ONE) {
        if (equipment->slots[i].is_equipped) {
            total += equipment->slots[i].defense_value;
        }
    }
    *out_total_defense = total;
    return ENGINE_RESULT_OK;
}

EngineResult fps_equipment_is_slot_equipped(
    const FpsEquipment *equipment,
    uint32_t slot_index,
    bool *out_is_equipped)
{
    if (equipment == NULL || slot_index >= FPS_EQUIP_SLOT_COUNT || out_is_equipped == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_is_equipped = equipment->slots[slot_index].is_equipped;
    return ENGINE_RESULT_OK;
}

EngineResult fps_equipment_get_slot_mesh_path(
    const FpsEquipment *equipment,
    uint32_t slot_index,
    const char **out_mesh_path)
{
    if (equipment == NULL || slot_index >= FPS_EQUIP_SLOT_COUNT || out_mesh_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mesh_path = equipment->slots[slot_index].mesh_asset_path;
    return ENGINE_RESULT_OK;
}
