#include "editor/editor_attribute_editor.h"
#include <string.h>
#include "containers/handle.h"
#include "containers/handle_defs.h"

EngineResult editor_attr_editor_init(
    EditorAttributeEditor *editor)
{
    if (editor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(editor, (int)ATTR_ZERO_SZ, sizeof(EditorAttributeEditor));
    editor->has_target = false;
    editor->has_script = false;
    for (size_t i = ATTR_ZERO_SZ; i < ATTR_MAX_SECTIONS; ++i) {
        editor->foldout_open[i] = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_set_target(
    EditorAttributeEditor *editor,
    Handle entity)
{
    if (editor == NULL || entity.generation == HANDLE_INVALID_GENERATION) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    editor->target_entity = entity;
    editor->has_target = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_clear_target(
    EditorAttributeEditor *editor)
{
    if (editor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    editor->has_target = false;
    editor->has_script = false;
    editor->param_count = ATTR_ZERO_SZ;
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_bind_script(
    EditorAttributeEditor *editor,
    const char *script_name)
{
    if (editor == NULL || script_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t len = strlen(script_name);
    if (len == ATTR_ZERO_SZ || len >= ATTR_NAME_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(editor->bound_script, (int)ATTR_ZERO_SZ, ATTR_NAME_MAX_LEN);
    memcpy(editor->bound_script, script_name, len);
    editor->has_script = true;

    editor->param_count = ATTR_ZERO_SZ;
    EngineResult res = editor_attr_editor_set_param(
        editor, ATTR_ZERO_SZ, ATTR_KEY_MOVE_SPEED, ATTR_DEF_MOVE_SPEED);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_attr_editor_set_param(
        editor, ATTR_ONE_SZ, ATTR_KEY_JUMP_FORCE, ATTR_DEF_JUMP_FORCE);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_attr_editor_set_param(
        editor, ATTR_ONE_SZ + ATTR_ONE_SZ, ATTR_KEY_STAMINA, ATTR_DEF_STAMINA);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_unbind_script(
    EditorAttributeEditor *editor)
{
    if (editor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    editor->has_script = false;
    memset(editor->bound_script, (int)ATTR_ZERO_SZ, ATTR_NAME_MAX_LEN);
    editor->param_count = ATTR_ZERO_SZ;
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_set_param(
    EditorAttributeEditor *editor,
    size_t index,
    const char *key,
    float value)
{
    if (editor == NULL || key == NULL || index >= ATTR_MAX_PARAMS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t len = strlen(key);
    if (len == ATTR_ZERO_SZ || len >= ATTR_KEY_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ScriptAttributeParam *p = &editor->params[index];
    memset(p->key, (int)ATTR_ZERO_SZ, ATTR_KEY_MAX_LEN);
    memcpy(p->key, key, len);
    p->value = value;
    p->is_active = true;
    if (index >= editor->param_count) {
        editor->param_count = index + ATTR_ONE_SZ;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_get_param(
    const EditorAttributeEditor *editor,
    size_t index,
    const char **out_key,
    float *out_value)
{
    if (editor == NULL || out_key == NULL || out_value == NULL || index >= editor->param_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const ScriptAttributeParam *p = &editor->params[index];
    if (!p->is_active) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_key = p->key;
    *out_value = p->value;
    return ENGINE_RESULT_OK;
}

EngineResult editor_attr_editor_toggle_foldout(
    EditorAttributeEditor *editor,
    size_t section_index)
{
    if (editor == NULL || section_index >= ATTR_MAX_SECTIONS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    editor->foldout_open[section_index] = !editor->foldout_open[section_index];
    return ENGINE_RESULT_OK;
}

bool editor_attr_editor_is_foldout_open(
    const EditorAttributeEditor *editor,
    size_t section_index)
{
    if (editor == NULL || section_index >= ATTR_MAX_SECTIONS) {
        return false;
    }
    return editor->foldout_open[section_index];
}
