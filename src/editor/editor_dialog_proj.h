#ifndef EDITOR_EDITOR_DIALOG_PROJ_H
#define EDITOR_EDITOR_DIALOG_PROJ_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_dialog_proj_defs.h"
#include "project/project_manifest.h"

typedef struct EditorProjectDialog {
    ProjectDialogType current_type;
    ProjectDialogResult last_result;
    ProjectManifest staging_manifest;
    char path_input[PROJECT_URI_MAX_LEN];
    bool is_open;
} EditorProjectDialog;

ENGINE_NODISCARD EngineResult editor_dialog_proj_init(
    EditorProjectDialog *dialog);

ENGINE_NODISCARD EngineResult editor_dialog_proj_open(
    EditorProjectDialog *dialog,
    ProjectDialogType type);

ENGINE_NODISCARD EngineResult editor_dialog_proj_close(
    EditorProjectDialog *dialog);

ENGINE_NODISCARD bool editor_dialog_proj_is_open(
    const EditorProjectDialog *dialog);

ENGINE_NODISCARD EngineResult editor_dialog_proj_set_name(
    EditorProjectDialog *dialog,
    const char *name);

ENGINE_NODISCARD EngineResult editor_dialog_proj_set_author(
    EditorProjectDialog *dialog,
    const char *author);

ENGINE_NODISCARD EngineResult editor_dialog_proj_set_mode(
    EditorProjectDialog *dialog,
    ProjectDimensionMode mode);

ENGINE_NODISCARD EngineResult editor_dialog_proj_confirm(
    EditorProjectDialog *dialog,
    ProjectManifest *out_manifest);

ENGINE_NODISCARD EngineResult editor_dialog_proj_cancel(
    EditorProjectDialog *dialog);

#endif
