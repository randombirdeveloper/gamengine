#ifndef EDITOR_EDITOR_ITEM_PALETTE_H
#define EDITOR_EDITOR_ITEM_PALETTE_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "editor/editor_item_palette_defs.h"
#include "math/math_defs.h"

typedef struct EditorItemPalette {
    EditorPaletteEntry entries[ITEM_PALETTE_MAX_ENTRIES];
    size_t count;
} EditorItemPalette;

ENGINE_NODISCARD EngineResult editor_item_palette_init(
    EditorItemPalette *palette);

ENGINE_NODISCARD size_t editor_item_palette_get_count(
    const EditorItemPalette *palette);

ENGINE_NODISCARD const EditorPaletteEntry *editor_item_palette_get_entry(
    const EditorItemPalette *palette,
    size_t index);

ENGINE_NODISCARD EngineResult editor_item_palette_spawn(
    const EditorItemPalette *palette,
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    EditorItemPresetType preset_type,
    Vec3 spawn_position,
    EntityId *out_entity);

#endif
