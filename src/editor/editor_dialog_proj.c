#include "editor/editor_dialog_proj.h"
#include <string.h>

EngineResult editor_dialog_proj_init(
    EditorProjectDialog *dialog)
{
    if (dialog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dialog, (int)DIALOG_PROJ_ZERO_U32, sizeof(EditorProjectDialog));
    dialog->current_type = PROJECT_DIALOG_NONE;
    dialog->last_result = PROJECT_DIALOG_RESULT_NONE;
    dialog->staging_manifest = project_manifest_default();
    dialog->is_open = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_open(
    EditorProjectDialog *dialog,
    ProjectDialogType type)
{
    if (dialog == NULL || type == PROJECT_DIALOG_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dialog->current_type = type;
    dialog->last_result = PROJECT_DIALOG_RESULT_NONE;
    dialog->staging_manifest = project_manifest_default();
    memset(dialog->path_input, (int)DIALOG_PROJ_ZERO_U32, PROJECT_URI_MAX_LEN);
    dialog->is_open = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_close(
    EditorProjectDialog *dialog)
{
    if (dialog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dialog->is_open = false;
    dialog->current_type = PROJECT_DIALOG_NONE;
    return ENGINE_RESULT_OK;
}

bool editor_dialog_proj_is_open(
    const EditorProjectDialog *dialog)
{
    return (dialog != NULL) && dialog->is_open;
}

EngineResult editor_dialog_proj_set_name(
    EditorProjectDialog *dialog,
    const char *name)
{
    if (dialog == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t len = strlen(name);
    if (len == (size_t)DIALOG_PROJ_ZERO_U32 || len >= PROJECT_NAME_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dialog->staging_manifest.project_name, (int)DIALOG_PROJ_ZERO_U32, PROJECT_NAME_MAX_LEN);
    memcpy(dialog->staging_manifest.project_name, name, len);
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_set_author(
    EditorProjectDialog *dialog,
    const char *author)
{
    if (dialog == NULL || author == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t len = strlen(author);
    if (len == (size_t)DIALOG_PROJ_ZERO_U32 || len >= PROJECT_AUTHOR_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dialog->staging_manifest.author, (int)DIALOG_PROJ_ZERO_U32, PROJECT_AUTHOR_MAX_LEN);
    memcpy(dialog->staging_manifest.author, author, len);
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_set_mode(
    EditorProjectDialog *dialog,
    ProjectDimensionMode mode)
{
    if (dialog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dialog->staging_manifest.dimension_mode = mode;
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_confirm(
    EditorProjectDialog *dialog,
    ProjectManifest *out_manifest)
{
    if (dialog == NULL || !dialog->is_open) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dialog->last_result = PROJECT_DIALOG_RESULT_CONFIRMED;
    dialog->is_open = false;
    if (out_manifest != NULL) {
        *out_manifest = dialog->staging_manifest;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_dialog_proj_cancel(
    EditorProjectDialog *dialog)
{
    if (dialog == NULL || !dialog->is_open) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dialog->last_result = PROJECT_DIALOG_RESULT_CANCELLED;
    dialog->is_open = false;
    dialog->current_type = PROJECT_DIALOG_NONE;
    return ENGINE_RESULT_OK;
}
