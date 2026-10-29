#ifndef EDITOR_EDITOR_BUILD_H
#define EDITOR_EDITOR_BUILD_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_build_defs.h"

typedef struct EditorBuild {
    EditorBuildState state;
    bool is_dialog_open;
    uint32_t progress_percent;
    char project_name[BUILD_NAME_MAX_LEN];
    char output_exe_path[BUILD_PATH_MAX_LEN];
    char main_scene[BUILD_NAME_MAX_LEN];
    char status_message[BUILD_MSG_MAX_LEN];
    char logs[BUILD_MAX_LOGS][BUILD_MSG_MAX_LEN];
    size_t log_count;
} EditorBuild;

ENGINE_NODISCARD EngineResult editor_build_init(
    EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_open_dialog(
    EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_close_dialog(
    EditorBuild *build);

ENGINE_NODISCARD bool editor_build_is_dialog_open(
    const EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_set_config(
    EditorBuild *build,
    const char *project_name,
    const char *output_exe_path,
    const char *main_scene);

ENGINE_NODISCARD EngineResult editor_build_start(
    EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_step(
    EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_execute_all(
    EditorBuild *build);

ENGINE_NODISCARD EditorBuildState editor_build_get_state(
    const EditorBuild *build);

ENGINE_NODISCARD uint32_t editor_build_get_progress(
    const EditorBuild *build);

ENGINE_NODISCARD EngineResult editor_build_render_dialog(
    const EditorBuild *build,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h);

ENGINE_NODISCARD EngineResult editor_build_handle_click(
    EditorBuild *build,
    float mouse_x,
    float mouse_y,
    uint32_t fb_w,
    uint32_t fb_h,
    bool *out_run_game);

#endif
