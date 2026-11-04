#ifndef UI_UI_WIDGET_TEXT_LAYOUT_H
#define UI_UI_WIDGET_TEXT_LAYOUT_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct UiWidget UiWidget;
typedef struct UiWidgetTree UiWidgetTree;

void ui_widget_text_layout_reconcile_retained(
    UiWidgetTree *tree,
    bool locale_changed);

ENGINE_NODISCARD EngineResult ui_widget_text_layout_reshape(
    UiWidgetTree *tree,
    UiWidget *widget);

ENGINE_NODISCARD EngineResult ui_widget_text_layout_retain_or_reshape(
    UiWidgetTree *tree,
    UiWidget *widget);

#endif
