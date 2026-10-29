#ifndef EDITOR_EDITOR_ATTRIBUTE_EDITOR_H
#define EDITOR_EDITOR_ATTRIBUTE_EDITOR_H

#include <stdbool.h>
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_attribute_editor_defs.h"

typedef struct EditorAttributeEditor {
    Handle target_entity;
    bool has_target;
    char bound_script[ATTR_NAME_MAX_LEN];
    bool has_script;
    ScriptAttributeParam params[ATTR_MAX_PARAMS];
    size_t param_count;
    bool foldout_open[ATTR_MAX_SECTIONS];
} EditorAttributeEditor;

ENGINE_NODISCARD EngineResult editor_attr_editor_init(
    EditorAttributeEditor *editor);

ENGINE_NODISCARD EngineResult editor_attr_editor_set_target(
    EditorAttributeEditor *editor,
    Handle entity);

ENGINE_NODISCARD EngineResult editor_attr_editor_clear_target(
    EditorAttributeEditor *editor);

ENGINE_NODISCARD EngineResult editor_attr_editor_bind_script(
    EditorAttributeEditor *editor,
    const char *script_name);

ENGINE_NODISCARD EngineResult editor_attr_editor_unbind_script(
    EditorAttributeEditor *editor);

ENGINE_NODISCARD EngineResult editor_attr_editor_set_param(
    EditorAttributeEditor *editor,
    size_t index,
    const char *key,
    float value);

ENGINE_NODISCARD EngineResult editor_attr_editor_get_param(
    const EditorAttributeEditor *editor,
    size_t index,
    const char **out_key,
    float *out_value);

ENGINE_NODISCARD EngineResult editor_attr_editor_toggle_foldout(
    EditorAttributeEditor *editor,
    size_t section_index);

ENGINE_NODISCARD bool editor_attr_editor_is_foldout_open(
    const EditorAttributeEditor *editor,
    size_t section_index);

#endif
