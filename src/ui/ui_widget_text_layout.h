#ifndef UI_UI_WIDGET_TEXT_LAYOUT_H
#define UI_UI_WIDGET_TEXT_LAYOUT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct UiWidget UiWidget;
typedef struct UiWidgetTree UiWidgetTree;

ENGINE_NODISCARD EngineResult ui_widget_text_layout_reshape(
    UiWidgetTree *tree,
    UiWidget *widget);

#endif
