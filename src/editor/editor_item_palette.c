#include "editor/editor_item_palette.h"
#include <string.h>
#include "math/quat.h"
#include "math/transform3d.h"
#include "math/vec3.h"
#include "scene/scene_commands.h"

static void init_entry(
    EditorPaletteEntry *entry,
    EditorItemPresetType type,
    const char *name,
    const char *desc)
{
    entry->preset_type = type;
    memset(entry->name, (int)ITEM_PALETTE_ZERO_U32, ITEM_PALETTE_NAME_MAX_LEN);
    memset(entry->description, (int)ITEM_PALETTE_ZERO_U32, ITEM_PALETTE_DESC_MAX_LEN);
    size_t nlen = strlen(name);
    if (nlen >= ITEM_PALETTE_NAME_MAX_LEN) {
        nlen = ITEM_PALETTE_NAME_MAX_LEN - (size_t)ITEM_PALETTE_ONE_U32;
    }
    size_t dlen = strlen(desc);
    if (dlen >= ITEM_PALETTE_DESC_MAX_LEN) {
        dlen = ITEM_PALETTE_DESC_MAX_LEN - (size_t)ITEM_PALETTE_ONE_U32;
    }
    memcpy(entry->name, name, nlen);
    memcpy(entry->description, desc, dlen);
}

EngineResult editor_item_palette_init(
    EditorItemPalette *palette)
{
    if (palette == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(palette, (int)ITEM_PALETTE_ZERO_U32, sizeof(EditorItemPalette));

    init_entry(&palette->entries[(size_t)ITEM_PRESET_PLAYER], ITEM_PRESET_PLAYER, ITEM_NAME_PLAYER, ITEM_DESC_PLAYER);
    init_entry(&palette->entries[(size_t)ITEM_PRESET_CAMERA], ITEM_PRESET_CAMERA, ITEM_NAME_CAMERA, ITEM_DESC_CAMERA);
    init_entry(&palette->entries[(size_t)ITEM_PRESET_LIGHT], ITEM_PRESET_LIGHT, ITEM_NAME_LIGHT, ITEM_DESC_LIGHT);
    init_entry(&palette->entries[(size_t)ITEM_PRESET_DUNGEON_FLOOR], ITEM_PRESET_DUNGEON_FLOOR, ITEM_NAME_FLOOR, ITEM_DESC_FLOOR);
    init_entry(&palette->entries[(size_t)ITEM_PRESET_ENEMY_SPAWNER], ITEM_PRESET_ENEMY_SPAWNER, ITEM_NAME_SPAWNER, ITEM_DESC_SPAWNER);
    init_entry(&palette->entries[(size_t)ITEM_PRESET_ITEM_PICKUP], ITEM_PRESET_ITEM_PICKUP, ITEM_NAME_PICKUP, ITEM_DESC_PICKUP);

    palette->count = ITEM_PALETTE_TOTAL_PRESETS;
    return ENGINE_RESULT_OK;
}

size_t editor_item_palette_get_count(
    const EditorItemPalette *palette)
{
    return (palette != NULL) ? palette->count : (size_t)ITEM_PALETTE_ZERO_U32;
}

const EditorPaletteEntry *editor_item_palette_get_entry(
    const EditorItemPalette *palette,
    size_t index)
{
    if (palette == NULL || index >= palette->count) {
        return NULL;
    }
    return &palette->entries[index];
}

EngineResult editor_item_palette_spawn(
    const EditorItemPalette *palette,
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    EditorItemPresetType preset_type,
    Vec3 spawn_position,
    EntityId *out_entity)
{
    (void)palette;
    (void)hier_type_id;
    if (world == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    Vec3 scale = vec3_create(ITEM_PAL_F_ONE, ITEM_PAL_F_ONE, ITEM_PAL_F_ONE);
    if (preset_type == ITEM_PRESET_DUNGEON_FLOOR) {
        scale = vec3_create(ITEM_PAL_F_TEN, ITEM_PAL_F_TEN, ITEM_PAL_F_ONE);
    }

    Transform3D t = transform3d_create(spawn_position, quat_identity(), scale);
    return scene_cmd_spawn_entity(world, transform_type_id, &t, out_entity);
}
