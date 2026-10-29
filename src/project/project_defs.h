#ifndef PROJECT_PROJECT_DEFS_H
#define PROJECT_PROJECT_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROJECT_NAME_MAX_LEN ((size_t)32U)
#define PROJECT_AUTHOR_MAX_LEN ((size_t)32U)
#define PROJECT_URI_MAX_LEN ((size_t)64U)
#define PROJECT_DESC_MAX_LEN ((size_t)64U)

#define PROJECT_DEFAULT_FPS ((uint32_t)60U)
#define PROJECT_DEFAULT_WIDTH ((uint32_t)1280U)
#define PROJECT_DEFAULT_HEIGHT ((uint32_t)720U)
#define PROJECT_VERSION_MAJOR ((uint32_t)1U)
#define PROJECT_VERSION_MINOR ((uint32_t)0U)
#define PROJECT_MANIFEST_MAGIC ((uint32_t)0x50524F4AU)
#define PROJECT_MANIFEST_BINARY_SIZE ((size_t)156U)

#define PROJECT_DEFAULT_NAME "NewProject"
#define PROJECT_DEFAULT_AUTHOR "Developer"
#define PROJECT_DEFAULT_SCENE "@scenes://main.scene"
#define PROJECT_CONFIG_FILENAME "project.cfg"
#define PROJECT_MOUNT_PROJECT "@project://"
#define PROJECT_MOUNT_SCENES "@scenes://"
#define PROJECT_MOUNT_ASSETS "@assets://"
#define PROJECT_MOUNT_SCRIPTS "@scripts://"

#define PROJECT_ZERO_U32 ((uint32_t)0U)
#define PROJECT_ONE_U32 ((uint32_t)1U)
#define PROJECT_ZERO_SZ ((size_t)0U)
#define PROJECT_ONE_SZ ((size_t)1U)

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
