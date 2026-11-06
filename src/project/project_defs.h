#ifndef PROJECT_PROJECT_DEFS_H
#define PROJECT_PROJECT_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROJECT_SCHEMA_VERSION_1 ((uint32_t)1U)
#define PROJECT_SCHEMA_VERSION_2 ((uint32_t)2U)
#define PROJECT_SCHEMA_VERSION_3 ((uint32_t)3U)
#define PROJECT_REQUIRED_ENGINE_VERSION_CANONICAL "0.1.0"
#define PROJECT_REQUIRED_MODULE_ABI_CANONICAL ((uint32_t)3U)
#define PROJECT_REQUIRED_SAVE_SCHEMA_CANONICAL ((uint32_t)1U)

#define PROJECT_ID_MAX_LEN ((size_t)64U)
#define PROJECT_NAME_MAX_LEN ((size_t)64U)
#define PROJECT_AUTHOR_MAX_LEN ((size_t)64U)
#define PROJECT_VERSION_STRING_MAX_LEN ((size_t)32U)
#define PROJECT_MODULE_MAX_LEN ((size_t)64U)
#define PROJECT_LOCALE_MAX_LEN ((size_t)16U)
#define PROJECT_URI_MAX_LEN ((size_t)128U)
#define PROJECT_PATH_MAX_LEN ((size_t)128U)
#define PROJECT_DESC_MAX_LEN ((size_t)64U)
#define PROJECT_EXTRA_JSON_MAX_LEN ((size_t)1024U)
#define PROJECT_MANIFEST_JSON_CAPACITY ((size_t)4096U)
#define PROJECT_TEMP_NUM_BUF_CAP ((size_t)16U)

#define PROJECT_DEFAULT_FPS ((uint32_t)60U)
#define PROJECT_DEFAULT_WIDTH ((uint32_t)1280U)
#define PROJECT_DEFAULT_HEIGHT ((uint32_t)720U)
#define PROJECT_DEFAULT_FULLSCREEN false
#define PROJECT_VERSION_MAJOR ((uint32_t)1U)
#define PROJECT_VERSION_MINOR ((uint32_t)0U)
#define PROJECT_MANIFEST_MAGIC ((uint32_t)0x50524F4AU)
#define PROJECT_MANIFEST_BINARY_SIZE ((size_t)156U)

#define PROJECT_DEFAULT_ID "hospital_fps"
#define PROJECT_DEFAULT_NAME "HospitalFPS"
#define PROJECT_DEFAULT_AUTHOR "Developer"
#define PROJECT_DEFAULT_GAME_VERSION "0.1.0"
#define PROJECT_DEFAULT_ENGINE_VERSION "0.1.0"
#define PROJECT_DEFAULT_MODULE "example_fps"
#define PROJECT_DEFAULT_MODULE_ABI ((uint32_t)3U)
#define PROJECT_DEFAULT_LOCALE "tr-TR"
#define PROJECT_DEFAULT_FALLBACK_LOCALE "en-US"
#define PROJECT_DEFAULT_SCENE "@scenes://hospital_main.scene"
#define PROJECT_DEFAULT_VFS_ROOT "data"
#define PROJECT_DEFAULT_SAVE_SCHEMA ((uint32_t)1U)

#define PROJECT_KEY_SCHEMA_VERSION "SchemaVersion"
#define PROJECT_KEY_PROJECT_ID "ProjectId"
#define PROJECT_KEY_PROJECT_NAME "ProjectName"
#define PROJECT_KEY_GAME_VERSION "GameVersion"
#define PROJECT_KEY_REQUIRED_ENGINE_VERSION "RequiredEngineVersion"
#define PROJECT_KEY_GAME_MODULE "GameModule"
#define PROJECT_KEY_GAME_MODULE_ABI "GameModuleAbi"
#define PROJECT_KEY_DEFAULT_LOCALE "DefaultLocale"
#define PROJECT_KEY_FALLBACK_LOCALE "FallbackLocale"
#define PROJECT_KEY_TARGET_FPS "TargetFps"
#define PROJECT_KEY_WINDOW "Window"
#define PROJECT_KEY_WIDTH "Width"
#define PROJECT_KEY_HEIGHT "Height"
#define PROJECT_KEY_FULLSCREEN "Fullscreen"
#define PROJECT_KEY_START_SCENE "StartScene"
#define PROJECT_KEY_VFS_ROOT "VfsRoot"
#define PROJECT_KEY_SAVE_SCHEMA_VERSION "SaveSchemaVersion"

#define PROJECT_LEGACY_KEY_ENGINE_VERSION "EngineVersion"
#define PROJECT_LEGACY_KEY_WINDOW_WIDTH "WindowWidth"
#define PROJECT_LEGACY_KEY_WINDOW_HEIGHT "WindowHeight"
#define PROJECT_LEGACY_KEY_AUTHOR "Author"
#define PROJECT_LEGACY_KEY_IS_3D "Is3DMode"
#define PROJECT_LEGACY_KEY_TEMPLATE "TemplateType"
#define PROJECT_LEGACY_KEY_AUTOSAVE "AutoSaveEnabled"
#define PROJECT_LEGACY_KEY_LAST_SAVED "LastSavedTimestamp"
#define PROJECT_LEGACY_KEY_SCENES "Scenes"

#define PROJECT_CONFIG_FILENAME "project.cfg"
#define PROJECT_MOUNT_PROJECT "@project://"
#define PROJECT_MOUNT_SCENES "@scenes://"
#define PROJECT_MOUNT_ASSETS "@assets://"
#define PROJECT_MOUNT_SCRIPTS "@scripts://"

#define PROJECT_ZERO_U32 ((uint32_t)0U)
#define PROJECT_ONE_U32 ((uint32_t)1U)
#define PROJECT_ZERO_SZ ((size_t)0U)
#define PROJECT_ONE_SZ ((size_t)1U)
#define PROJECT_CHAR_OBJECT_OPEN '{'
#define PROJECT_CHAR_OBJECT_CLOSE '}'
#define PROJECT_CHAR_QUOTE '"'
#define PROJECT_CHAR_COLON ':'
#define PROJECT_CHAR_COMMA ','
#define PROJECT_CHAR_SPACE ' '
#define PROJECT_CHAR_TAB '\t'
#define PROJECT_CHAR_CR '\r'
#define PROJECT_CHAR_LF '\n'
#define PROJECT_CHAR_ESCAPE '\\'
#define PROJECT_CHAR_DIGIT_ZERO '0'
#define PROJECT_CHAR_DIGIT_NINE '9'
#define PROJECT_DECIMAL_BASE ((uint32_t)10U)

#define PROJECT_STR_TRUE "true"
#define PROJECT_STR_FALSE "false"
#define PROJECT_LEN_TRUE ((size_t)4U)
#define PROJECT_LEN_FALSE ((size_t)5U)

#define PROJECT_JSON_PREFIX_SCHEMA "{\n  \"SchemaVersion\": "
#define PROJECT_JSON_PREFIX_PROJECT_ID ",\n  \"ProjectId\": \""
#define PROJECT_JSON_PREFIX_PROJECT_NAME "\",\n  \"ProjectName\": \""
#define PROJECT_JSON_PREFIX_GAME_VERSION "\",\n  \"GameVersion\": \""
#define PROJECT_JSON_PREFIX_REQ_ENGINE "\",\n  \"RequiredEngineVersion\": \""
#define PROJECT_JSON_PREFIX_GAME_MODULE "\",\n  \"GameModule\": \""
#define PROJECT_JSON_PREFIX_GAME_ABI "\",\n  \"GameModuleAbi\": "
#define PROJECT_JSON_PREFIX_DEF_LOCALE ",\n  \"DefaultLocale\": \""
#define PROJECT_JSON_PREFIX_FALLBACK_LOCALE "\",\n  \"FallbackLocale\": \""
#define PROJECT_JSON_PREFIX_TARGET_FPS "\",\n  \"TargetFps\": "
#define PROJECT_JSON_PREFIX_WINDOW ",\n  \"Window\": {\n    \"Width\": "
#define PROJECT_JSON_PREFIX_HEIGHT ",\n    \"Height\": "
#define PROJECT_JSON_PREFIX_FULLSCREEN ",\n    \"Fullscreen\": "
#define PROJECT_JSON_PREFIX_START_SCENE "\n  },\n  \"StartScene\": \""
#define PROJECT_JSON_PREFIX_VFS_ROOT "\",\n  \"VfsRoot\": \""
#define PROJECT_JSON_PREFIX_SAVE_SCHEMA "\",\n  \"SaveSchemaVersion\": "
#define PROJECT_JSON_SUFFIX "\n}\n"

typedef enum ProjectDimensionMode {
    PROJECT_DIMENSION_2D = 0,
    PROJECT_DIMENSION_3D = 1
} ProjectDimensionMode;

typedef enum ProjectStatus {
    PROJECT_STATUS_UNLOADED = 0,
    PROJECT_STATUS_LOADED = 1,
    PROJECT_STATUS_MODIFIED = 2
} ProjectStatus;

#endif
