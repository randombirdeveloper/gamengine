#include "editor/editor_layout_presets.h"

EngineResult editor_layout_apply_preset(
    EditorDockspace *dockspace,
    EditorLayoutPreset preset)
{
    if (dockspace == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float lr = LAYOUT_RATIO_DEF_LEFT;
    float rr = LAYOUT_RATIO_DEF_RIGHT;
    float br = LAYOUT_RATIO_DEF_BOTTOM;

    switch (preset) {
    case EDITOR_LAYOUT_DEFAULT:
        lr = LAYOUT_RATIO_DEF_LEFT;
        rr = LAYOUT_RATIO_DEF_RIGHT;
        br = LAYOUT_RATIO_DEF_BOTTOM;
        break;
    case EDITOR_LAYOUT_2_BY_3:
        lr = LAYOUT_RATIO_2BY3_LEFT;
        rr = LAYOUT_RATIO_2BY3_RIGHT;
        br = LAYOUT_RATIO_2BY3_BOTTOM;
        break;
    case EDITOR_LAYOUT_TALL:
        lr = LAYOUT_RATIO_TALL_LEFT;
        rr = LAYOUT_RATIO_TALL_RIGHT;
        br = LAYOUT_RATIO_TALL_BOTTOM;
        break;
    case EDITOR_LAYOUT_WIDE:
        lr = LAYOUT_RATIO_WIDE_LEFT;
        rr = LAYOUT_RATIO_WIDE_RIGHT;
        br = LAYOUT_RATIO_WIDE_BOTTOM;
        break;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EngineResult res = editor_dockspace_set_split_ratios(dockspace, lr, rr, br);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return editor_dockspace_recalculate(dockspace);
}

const char *editor_layout_preset_name(
    EditorLayoutPreset preset)
{
    switch (preset) {
    case EDITOR_LAYOUT_DEFAULT:
        return LAYOUT_NAME_DEFAULT;
    case EDITOR_LAYOUT_2_BY_3:
        return LAYOUT_NAME_2_BY_3;
    case EDITOR_LAYOUT_TALL:
        return LAYOUT_NAME_TALL;
    case EDITOR_LAYOUT_WIDE:
        return LAYOUT_NAME_WIDE;
    default:
        return LAYOUT_NAME_DEFAULT;
    }
}

EditorLayoutPreset editor_layout_next_preset(
    EditorLayoutPreset current)
{
    uint32_t next = ((uint32_t)current + (uint32_t)EDITOR_U32_ONE) % (uint32_t)LAYOUT_PRESET_COUNT;
    return (EditorLayoutPreset)next;
}
