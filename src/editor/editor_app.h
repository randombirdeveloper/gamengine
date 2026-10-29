#ifndef EDITOR_EDITOR_APP_H
#define EDITOR_EDITOR_APP_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_app_defs.h"
#include "editor/editor_overlay.h"
#include "memory/allocator.h"

typedef struct EditorApp EditorApp;

ENGINE_NODISCARD EngineResult editor_app_create(
    Allocator *allocator,
    int argc,
    char **argv,
    EditorApp **out_app);

ENGINE_NODISCARD EngineResult editor_app_destroy(
    EditorApp *app);

ENGINE_NODISCARD EngineResult editor_app_run(
    EditorApp *app);

ENGINE_NODISCARD bool editor_app_is_running(
    const EditorApp *app);

ENGINE_NODISCARD EditorOverlay *editor_app_get_overlay(
    EditorApp *app);

int editor_app_main(int argc, char **argv);

#endif
