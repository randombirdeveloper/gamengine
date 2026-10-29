#ifndef EDITOR_EDITOR_LAYOUT_PRESETS_H
#define EDITOR_EDITOR_LAYOUT_PRESETS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_dockspace.h"
#include "editor/editor_layout_presets_defs.h"

ENGINE_NODISCARD EngineResult editor_layout_apply_preset(
    EditorDockspace *dockspace,
    EditorLayoutPreset preset);

ENGINE_NODISCARD const char *editor_layout_preset_name(
    EditorLayoutPreset preset);

ENGINE_NODISCARD EditorLayoutPreset editor_layout_next_preset(
    EditorLayoutPreset current);

#endif
