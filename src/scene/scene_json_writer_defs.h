#ifndef SCENE_SCENE_JSON_WRITER_DEFS_H
#define SCENE_SCENE_JSON_WRITER_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SCENE_WRITER_DEFAULT_SCHEMA_VERSION ((uint32_t)3U)
#define SCENE_WRITER_DEFAULT_SCENE_ID "hospital_main"
#define SCENE_WRITER_INITIAL_CAPACITY ((size_t)8192U)
#define SCENE_WRITER_GROWTH_FACTOR ((size_t)2U)
#define SCENE_WRITER_BAK_SUFFIX ".bak"
#define SCENE_WRITER_TMP_SUFFIX ".tmp"
#define SCENE_WRITER_PATH_MAX ((size_t)256U)
#define SCENE_WRITER_TEMP_BUF_SIZE ((size_t)64U)
#define SCENE_WRITER_SCRATCH_ALIGN ((size_t)16U)
#define SCENE_WRITER_FMT_U32 "%u"
#define SCENE_WRITER_NL "\n"

#define SCENE_WRITER_PFX_SCHEMA "{\n  \"SchemaVersion\": "
#define SCENE_WRITER_PFX_SCENE_ID ",\n  \"SceneId\": \""
#define SCENE_WRITER_PFX_ENTITIES "\",\n  \"Entities\": [\n"
#define SCENE_WRITER_SFX_CLOSE "\n  ]\n}\n"
#define SCENE_WRITER_ENTITY_OPEN "    {\n      \"EntityId\": "
#define SCENE_WRITER_PARENT_PART ",\n      \"ParentId\": "
#define SCENE_WRITER_COMP_OPEN ",\n      \"Components\": [\n"
#define SCENE_WRITER_COMP_CLOSE "      ]\n    }"
#define SCENE_WRITER_COMMA_NL ",\n"
#define SCENE_WRITER_TYPE_OPEN "        {\n          \"Type\": \""
#define SCENE_WRITER_TYPE_MID "\",\n          \"Data\": {"
#define SCENE_WRITER_TYPE_CLOSE "}\n        }"
#define SCENE_WRITER_FMT_F32 "%.4f"
#define SCENE_WRITER_FMT_I32 "%d"
#define SCENE_WRITER_STR_TRUE "true"
#define SCENE_WRITER_STR_FALSE "false"
#define SCENE_WRITER_KEY_OPEN "\""
#define SCENE_WRITER_KEY_SEP "\": "
#define SCENE_WRITER_FIELD_SEP ", "
#define SCENE_WRITER_TF_FMT "\"PosX\": %.4f, \"PosY\": %.4f, \"PosZ\": %.4f, \"ScaleX\": %.4f, \"ScaleY\": %.4f, \"ScaleZ\": %.4f"
#define SCENE_WRITER_TF_BUF_SIZE ((size_t)160U)
#define SCENE_WRITER_MAX_ENTITIES ((size_t)256U)
#define SCENE_WRITER_JSON_EXT ".json"
#define SCENE_WRITER_CHAR_LBRACE '{'
#define SCENE_WRITER_CHAR_RBRACE '}'

typedef struct SceneLoadOptions {
    bool allow_partial_load;
    bool preserve_unknown_components;
    uint32_t expected_schema_version;
} SceneLoadOptions;

typedef struct SceneSaveOptions {
    const char *scene_id;
    uint32_t schema_version;
    bool create_backup;
} SceneSaveOptions;

#endif
