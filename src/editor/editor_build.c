#include "editor/editor_build.h"
#include <string.h>
#include "editor/editor_font.h"

static void build_fill_rect(
    uint32_t *pix,
    uint32_t w,
    uint32_t h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t col)
{
    int32_t x0 = (rx < BUILD_INT_ZERO) ? BUILD_INT_ZERO : rx;
    int32_t y0 = (ry < BUILD_INT_ZERO) ? BUILD_INT_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)w) ? (int32_t)w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)h) ? (int32_t)h : (ry + rh);
    for (int32_t py = y0; py < y1; ++py) {
        for (int32_t px = x0; px < x1; ++px) {
            pix[(size_t)py * (size_t)w + (size_t)px] = col;
        }
    }
}

static void copy_clamped(char *dst, size_t cap, const char *src)
{
    if (dst == NULL || cap == BUILD_ZERO_SZ) {
        return;
    }
    memset(dst, (int)BUILD_ZERO_SZ, cap);
    if (src == NULL) {
        return;
    }
    size_t len = strlen(src);
    if (len >= cap) {
        len = cap - BUILD_ONE_SZ;
    }
    memcpy(dst, src, len);
}

static void add_log(EditorBuild *b, const char *msg)
{
    if (b->log_count < BUILD_MAX_LOGS) {
        copy_clamped(b->logs[b->log_count], BUILD_MSG_MAX_LEN, msg);
        b->log_count += BUILD_ONE_SZ;
    }
}

EngineResult editor_build_init(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(build, (int)BUILD_ZERO_SZ, sizeof(EditorBuild));
    build->state = BUILD_STATE_IDLE;
    build->is_dialog_open = false;
    build->progress_percent = BUILD_INT_ZERO;
    copy_clamped(build->project_name, BUILD_NAME_MAX_LEN, BUILD_DEFAULT_NAME);
    copy_clamped(build->output_exe_path, BUILD_PATH_MAX_LEN, BUILD_DEFAULT_EXE_PATH);
    copy_clamped(build->main_scene, BUILD_NAME_MAX_LEN, BUILD_DEFAULT_SCENE);
    copy_clamped(build->status_message, BUILD_MSG_MAX_LEN, BUILD_LABEL_READY);
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_open_dialog(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    build->is_dialog_open = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_close_dialog(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    build->is_dialog_open = false;
    return ENGINE_RESULT_OK;
}

bool editor_build_is_dialog_open(const EditorBuild *build)
{
    return (build != NULL) && build->is_dialog_open;
}

EngineResult editor_build_set_config(
    EditorBuild *build,
    const char *project_name,
    const char *output_exe_path,
    const char *main_scene)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (project_name != NULL) {
        copy_clamped(build->project_name, BUILD_NAME_MAX_LEN, project_name);
    }
    if (output_exe_path != NULL) {
        copy_clamped(build->output_exe_path, BUILD_PATH_MAX_LEN, output_exe_path);
    }
    if (main_scene != NULL) {
        copy_clamped(build->main_scene, BUILD_NAME_MAX_LEN, main_scene);
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_start(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    build->state = BUILD_STATE_CONFIGURING;
    build->progress_percent = BUILD_PERCENT_CONFIG;
    build->log_count = BUILD_ZERO_SZ;
    memset(build->status_message, (int)BUILD_ZERO_SZ, BUILD_MSG_MAX_LEN);
    memcpy(build->status_message, BUILD_LABEL_CONFIG, strlen(BUILD_LABEL_CONFIG));
    add_log(build, BUILD_LOG_1);
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_step(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (build->state == BUILD_STATE_CONFIGURING) {
        build->state = BUILD_STATE_PACKAGING;
        build->progress_percent = BUILD_PERCENT_PACKAGE;
        memset(build->status_message, (int)BUILD_ZERO_SZ, BUILD_MSG_MAX_LEN);
        memcpy(build->status_message, BUILD_LABEL_PACKAGE, strlen(BUILD_LABEL_PACKAGE));
        add_log(build, BUILD_LOG_2);
    } else if (build->state == BUILD_STATE_PACKAGING) {
        build->state = BUILD_STATE_COMPILING;
        build->progress_percent = BUILD_PERCENT_COMPILE;
        memset(build->status_message, (int)BUILD_ZERO_SZ, BUILD_MSG_MAX_LEN);
        memcpy(build->status_message, BUILD_LABEL_COMPILE, strlen(BUILD_LABEL_COMPILE));
        add_log(build, BUILD_LOG_3);
    } else if (build->state == BUILD_STATE_COMPILING) {
        build->state = BUILD_STATE_SUCCESS;
        build->progress_percent = BUILD_PERCENT_DONE;
        memset(build->status_message, (int)BUILD_ZERO_SZ, BUILD_MSG_MAX_LEN);
        memcpy(build->status_message, BUILD_LABEL_SUCCESS, strlen(BUILD_LABEL_SUCCESS));
        add_log(build, BUILD_LOG_4);
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_execute_all(EditorBuild *build)
{
    if (build == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = editor_build_start(build);
    while (res == ENGINE_RESULT_OK && build->state != BUILD_STATE_SUCCESS && build->state != BUILD_STATE_FAILED) {
        res = editor_build_step(build);
    }
    return res;
}

EditorBuildState editor_build_get_state(const EditorBuild *build)
{
    return (build != NULL) ? build->state : BUILD_STATE_IDLE;
}

uint32_t editor_build_get_progress(const EditorBuild *build)
{
    return (build != NULL) ? build->progress_percent : BUILD_INT_ZERO;
}

EngineResult editor_build_render_dialog(
    const EditorBuild *build,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h)
{
    if (build == NULL || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!build->is_dialog_open) {
        return ENGINE_RESULT_OK;
    }
    int32_t dx = ((int32_t)fb_w - BUILD_DIALOG_WIDTH) / BUILD_INT_TWO;
    int32_t dy = ((int32_t)fb_h - BUILD_DIALOG_HEIGHT) / BUILD_INT_TWO;

    build_fill_rect(pixels, fb_w, fb_h, dx, dy, BUILD_DIALOG_WIDTH, BUILD_DIALOG_HEIGHT, BUILD_COLOR_BG);
    build_fill_rect(pixels, fb_w, fb_h, dx, dy, BUILD_DIALOG_WIDTH, BUILD_INT_TWO, BUILD_COLOR_BORDER);
    build_fill_rect(pixels, fb_w, fb_h, dx, dy + BUILD_DIALOG_HEIGHT - BUILD_INT_TWO, BUILD_DIALOG_WIDTH, BUILD_INT_TWO, BUILD_COLOR_BORDER);
    build_fill_rect(pixels, fb_w, fb_h, dx, dy, BUILD_INT_TWO, BUILD_DIALOG_HEIGHT, BUILD_COLOR_BORDER);
    build_fill_rect(pixels, fb_w, fb_h, dx + BUILD_DIALOG_WIDTH - BUILD_INT_TWO, dy, BUILD_INT_TWO, BUILD_DIALOG_HEIGHT, BUILD_COLOR_BORDER);

    int32_t ty = dy + BUILD_DIALOG_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, BUILD_TITLE_DIALOG, dx + BUILD_DIALOG_PAD_X, ty, BUILD_COLOR_TEXT_TITLE, BUILD_FONT_SCALE);
    ty += BUILD_INT_TWENTY;

    editor_font_draw_string(pixels, fb_w, fb_h, BUILD_DEFAULT_PLATFORM, dx + BUILD_DIALOG_PAD_X, ty, BUILD_COLOR_TEXT_DIM, BUILD_FONT_SCALE);
    ty += BUILD_INT_SIXTEEN;
    editor_font_draw_string(pixels, fb_w, fb_h, build->output_exe_path, dx + BUILD_DIALOG_PAD_X, ty, BUILD_COLOR_TEXT_BODY, BUILD_FONT_SCALE);
    ty += BUILD_INT_TWENTY;

    int32_t bw = BUILD_DIALOG_WIDTH - (BUILD_DIALOG_PAD_X * BUILD_INT_TWO);
    build_fill_rect(pixels, fb_w, fb_h, dx + BUILD_DIALOG_PAD_X, ty, bw, BUILD_BAR_HEIGHT, BUILD_COLOR_BAR_BG);
    if (build->progress_percent > BUILD_INT_ZERO) {
        int32_t fill_w = (bw * (int32_t)build->progress_percent) / (int32_t)BUILD_PERCENT_DONE;
        uint32_t bcol = (build->state == BUILD_STATE_SUCCESS) ? BUILD_COLOR_TEXT_SUCCESS : BUILD_COLOR_BAR_FILL;
        build_fill_rect(pixels, fb_w, fb_h, dx + BUILD_DIALOG_PAD_X, ty, fill_w, BUILD_BAR_HEIGHT, bcol);
    }
    ty += BUILD_BAR_HEIGHT + BUILD_INT_EIGHT;

    uint32_t scol = (build->state == BUILD_STATE_SUCCESS) ? BUILD_COLOR_TEXT_SUCCESS : BUILD_COLOR_TEXT_BODY;
    editor_font_draw_string(pixels, fb_w, fb_h, build->status_message, dx + BUILD_DIALOG_PAD_X, ty, scol, BUILD_FONT_SCALE);
    ty += BUILD_INT_TWENTY;

    for (size_t i = BUILD_ZERO_SZ; i < build->log_count; ++i) {
        editor_font_draw_string(pixels, fb_w, fb_h, build->logs[i], dx + BUILD_DIALOG_PAD_X, ty, BUILD_COLOR_TEXT_DIM, BUILD_FONT_SCALE);
        ty += BUILD_INT_SIXTEEN - BUILD_INT_TWO;
    }

    int32_t by = dy + BUILD_DIALOG_HEIGHT - BUILD_BTN_HEIGHT - BUILD_DIALOG_PAD_Y;
    int32_t b1_x = dx + BUILD_DIALOG_WIDTH - (BUILD_BTN_WIDTH * BUILD_INT_TWO) - BUILD_DIALOG_PAD_X - BUILD_INT_EIGHT;
    int32_t b2_x = dx + BUILD_DIALOG_WIDTH - BUILD_BTN_WIDTH - BUILD_DIALOG_PAD_X;

    build_fill_rect(pixels, fb_w, fb_h, b1_x, by, BUILD_BTN_WIDTH, BUILD_BTN_HEIGHT, BUILD_COLOR_BTN_PRIMARY);
    const char *action_lbl = (build->state == BUILD_STATE_SUCCESS) ? BUILD_BTN_RUN_LABEL : BUILD_BTN_BUILD_LABEL;
    editor_font_draw_string(pixels, fb_w, fb_h, action_lbl, b1_x + BUILD_INT_TEN, by + BUILD_INT_SIX, BUILD_COLOR_TEXT_TITLE, BUILD_FONT_SCALE);

    build_fill_rect(pixels, fb_w, fb_h, b2_x, by, BUILD_BTN_WIDTH, BUILD_BTN_HEIGHT, BUILD_COLOR_BTN_BG);
    editor_font_draw_string(pixels, fb_w, fb_h, BUILD_BTN_CANCEL_LABEL, b2_x + BUILD_INT_TWENTY, by + BUILD_INT_SIX, BUILD_COLOR_TEXT_BODY, BUILD_FONT_SCALE);
    return ENGINE_RESULT_OK;
}

EngineResult editor_build_handle_click(
    EditorBuild *build,
    float mouse_x,
    float mouse_y,
    uint32_t fb_w,
    uint32_t fb_h,
    bool *out_run_game)
{
    if (build == NULL || out_run_game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_run_game = false;
    if (!build->is_dialog_open) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    int32_t dx = ((int32_t)fb_w - BUILD_DIALOG_WIDTH) / BUILD_INT_TWO;
    int32_t dy = ((int32_t)fb_h - BUILD_DIALOG_HEIGHT) / BUILD_INT_TWO;

    int32_t by = dy + BUILD_DIALOG_HEIGHT - BUILD_BTN_HEIGHT - BUILD_DIALOG_PAD_Y;
    int32_t b1_x = dx + BUILD_DIALOG_WIDTH - (BUILD_BTN_WIDTH * BUILD_INT_TWO) - BUILD_DIALOG_PAD_X - BUILD_INT_EIGHT;
    int32_t b2_x = dx + BUILD_DIALOG_WIDTH - BUILD_BTN_WIDTH - BUILD_DIALOG_PAD_X;

    if (mouse_x >= (float)b1_x && mouse_x < (float)(b1_x + BUILD_BTN_WIDTH) &&
        mouse_y >= (float)by && mouse_y < (float)(by + BUILD_BTN_HEIGHT)) {
        if (build->state == BUILD_STATE_SUCCESS) {
            *out_run_game = true;
            build->is_dialog_open = false;
        } else {
            engine_result_ignore(editor_build_execute_all(build));
        }
        return ENGINE_RESULT_OK;
    }
    if (mouse_x >= (float)b2_x && mouse_x < (float)(b2_x + BUILD_BTN_WIDTH) &&
        mouse_y >= (float)by && mouse_y < (float)(by + BUILD_BTN_HEIGHT)) {
        build->is_dialog_open = false;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_OK;
}
