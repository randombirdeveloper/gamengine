#ifndef SCENE_SCENE_MIGRATION_REGISTRY_DEFS_H
#define SCENE_SCENE_MIGRATION_REGISTRY_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define SCENE_SCHEMA_VERSION_1 ((uint32_t)1U)
#define SCENE_SCHEMA_VERSION_2 ((uint32_t)2U)
#define SCENE_SCHEMA_VERSION_3 ((uint32_t)3U)

#define SCENE_DEFAULT_SCENE_ID "default_scene"
#define SCENE_KEY_SCHEMA_VERSION "SchemaVersion"
#define SCENE_KEY_SCENE_ID "SceneId"
#define SCENE_KEY_ENTITIES "Entities"
#define SCENE_KEY_ENTITIES_LOWER "entities"

#define SCENE_MIGRATION_BUF_CAP ((size_t)8192U)
#define SCENE_MIGRATION_ID_BUF_CAP ((size_t)64U)
#define SCENE_MIGRATION_HEADER_PAD ((size_t)80U)
#define SCENE_MIGRATION_TAIL_PAD ((size_t)32U)
#define SCENE_MIGRATION_QUOTE_LEN ((size_t)2U)

#define SCENE_MIGRATION_EMPTY_ARRAY "[]"
#define SCENE_MIGRATION_EMPTY_ARRAY_LEN ((size_t)2U)

#define SCENE_MIGRATION_PFX_HEADER "{\n  \"SchemaVersion\": 3,\n  \"SceneId\": \""
#define SCENE_MIGRATION_PFX_ENTITIES "\",\n  \"Entities\": "
#define SCENE_MIGRATION_SFX_CLOSE "\n}\n"

#define SCENE_MIGRATION_CHAR_SPACE ' '
#define SCENE_MIGRATION_CHAR_TAB '\t'
#define SCENE_MIGRATION_CHAR_CR '\r'
#define SCENE_MIGRATION_CHAR_LF '\n'
#define SCENE_MIGRATION_CHAR_BRACKET_OPEN '['
#define SCENE_MIGRATION_CHAR_QUOTE '"'

#endif
