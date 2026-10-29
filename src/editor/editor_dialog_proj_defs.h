#ifndef EDITOR_EDITOR_DIALOG_PROJ_DEFS_H
#define EDITOR_EDITOR_DIALOG_PROJ_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "project/project_defs.h"

#define DIALOG_PROJ_ZERO_U32 ((uint32_t)0U)
#define DIALOG_PROJ_ONE_U32 ((uint32_t)1U)

#define DIALOG_PROJ_DEF_NAME "MyProject"
#define DIALOG_PROJ_DEF_AUTHOR "User"

typedef enum ProjectDialogType {
    PROJECT_DIALOG_NONE = 0,
    PROJECT_DIALOG_NEW = 1,
    PROJECT_DIALOG_OPEN = 2,
    PROJECT_DIALOG_SAVE_CONFIRM = 3
} ProjectDialogType;

typedef enum ProjectDialogResult {
    PROJECT_DIALOG_RESULT_NONE = 0,
    PROJECT_DIALOG_RESULT_CONFIRMED = 1,
    PROJECT_DIALOG_RESULT_CANCELLED = 2
} ProjectDialogResult;

#endif
