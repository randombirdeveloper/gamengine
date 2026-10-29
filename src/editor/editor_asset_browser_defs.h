#ifndef EDITOR_EDITOR_ASSET_BROWSER_DEFS_H
#define EDITOR_EDITOR_ASSET_BROWSER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define ASSET_BROWSER_MAX_ITEMS ((size_t)16U)
#define ASSET_BROWSER_NAME_MAX_LEN ((size_t)32U)
#define ASSET_BROWSER_PATH_MAX_LEN ((size_t)64U)
#define ASSET_BROWSER_NO_SELECTION ((int32_t)-1)

#define ASSET_BROWSER_ZERO_SZ ((size_t)0U)
#define ASSET_BROWSER_ONE_SZ ((size_t)1U)
#define ASSET_BROWSER_DEF_FILE_SIZE ((size_t)1024U)

#define DIR_ROOT_PATH "Assets"
#define DIR_SCRIPTS_PATH "Assets/scripts"
#define DIR_MOVEMENTS_PATH "Assets/scripts/movements"
#define DIR_SCENES_PATH "Assets/scenes"
#define DIR_TEXTURES_PATH "Assets/textures"

#define DIR_NAME_SCRIPTS "scripts"
#define DIR_NAME_MOVEMENTS "movements"
#define DIR_NAME_SCENES "scenes"
#define DIR_NAME_TEXTURES "textures"

#define FILE_NAME_PLAYER_MOV "player_movement.c"
#define FILE_NAME_ACTION_TRIG "action_trigger.c"
#define FILE_NAME_CAM_FOLLOW "camera_follow.c"
#define FILE_NAME_MAIN_SCN "main.scene"
#define FILE_NAME_HERO_TEX "hero_atlas.png"

typedef enum AssetBrowserItemType {
    ASSET_ITEM_DIR = 0,
    ASSET_ITEM_SCRIPT = 1,
    ASSET_ITEM_SCENE = 2,
    ASSET_ITEM_TEXTURE = 3,
    ASSET_ITEM_AUDIO = 4,
    ASSET_ITEM_MATERIAL = 5
} AssetBrowserItemType;

typedef struct AssetBrowserItem {
    char name[ASSET_BROWSER_NAME_MAX_LEN];
    AssetBrowserItemType type;
    size_t size_bytes;
} AssetBrowserItem;

#endif
