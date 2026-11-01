#include "core/engine_bootstrap.h"
#include <string.h>
#include "config/config_parser.h"
#include "core/core_defs.h"
#include "core/engine_app_defs.h"
#include "core/string_view.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_backend_os.h"

static EngineResult mount_directory(
    VfsContext *vfs,
    Allocator *allocator,
    const char *scheme,
    const char *dir_path)
{
    VfsBackendOs *os_back = NULL;
    EngineResult res = vfs_backend_os_create(allocator, string_view_from_cstr(dir_path), false, &os_back);
    if (engine_result_is_error(res)) {
        VfsBackendMock *mock = NULL;
        res = vfs_backend_mock_create(allocator, false, &mock);
        if (engine_result_is_error(res)) {
            return res;
        }
        res = vfs_context_mount(vfs, string_view_from_cstr(scheme), ENGINE_BOOTSTRAP_MOUNT_PRIORITY, vfs_backend_mock_as_backend(mock), true);
        if (engine_result_is_error(res)) {
            engine_result_ignore(vfs_backend_mock_destroy(mock));
        }
        return res;
    }
    res = vfs_context_mount(vfs, string_view_from_cstr(scheme), ENGINE_BOOTSTRAP_MOUNT_PRIORITY, vfs_backend_os_as_backend(os_back), true);
    if (engine_result_is_error(res)) {
        engine_result_ignore(vfs_backend_os_destroy(os_back));
    }
    return res;
}

ENGINE_NODISCARD EngineResult engine_bootstrap_init(
    EngineBootstrap *boot,
    Allocator *allocator,
    bool is_headless)
{
    if (boot == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineBootstrap zero_boot = {0};
    *boot = zero_boot;
    boot->allocator = allocator;

    EngineResult res = vfs_context_create(allocator, &boot->vfs);
    if (engine_result_is_error(res)) {
        return res;
    }
    boot->has_vfs = true;

    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_CONFIG, ENGINE_BOOTSTRAP_PATH_CONFIG));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_LOCALES, ENGINE_BOOTSTRAP_PATH_LOCALES));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_ASSETS, ENGINE_BOOTSTRAP_PATH_ASSETS));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_SCENES, ENGINE_BOOTSTRAP_PATH_SCENES));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_SHADERS, ENGINE_BOOTSTRAP_PATH_SHADERS));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_SCRIPTS, ENGINE_BOOTSTRAP_PATH_SCRIPTS));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_PREFABS, ENGINE_BOOTSTRAP_PATH_PREFABS));
    engine_result_ignore(mount_directory(&boot->vfs, allocator, ENGINE_BOOTSTRAP_SCHEME_USER, ENGINE_BOOTSTRAP_PATH_USER));

    res = config_store_create(allocator, &boot->config_store);
    if (engine_result_is_error(res)) {
        engine_bootstrap_cleanup(boot);
        return res;
    }
    engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_ENGINE_CFG), allocator));

    res = log_context_create(allocator, LOG_SEVERITY_INFO, &boot->logger);
    if (engine_result_is_error(res)) {
        engine_bootstrap_cleanup(boot);
        return res;
    }

    if (!is_headless) {
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_RENDERER_CFG), allocator));
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_PHYSICS_CFG), allocator));
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_AUDIO_CFG), allocator));
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_INPUT_CFG), allocator));
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_MEMORY_CFG), allocator));
        engine_result_ignore(config_parser_load_vfs(boot->config_store, &boot->vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_USER_CFG), allocator));

        StringView manifest_uri = string_view_from_cstr(ENGINE_BOOTSTRAP_FILE_LOCALE_MANIFEST);
        StringView cfg_manifest = string_view_empty();
        if (config_store_get_string(boot->config_store, string_view_from_cstr(ENGINE_BOOTSTRAP_CFG_KEY_MANIFEST_URI), &cfg_manifest) == ENGINE_RESULT_OK &&
            cfg_manifest.length_bytes > (size_t)ENGINE_BOOTSTRAP_MOUNT_PRIORITY) {
            manifest_uri = cfg_manifest;
        }

        StringView startup_locale = string_view_from_cstr(ENGINE_BOOTSTRAP_LOCALE_DEFAULT);
        StringView cfg_locale = string_view_empty();
        if (config_store_get_string(boot->config_store, string_view_from_cstr(ENGINE_BOOTSTRAP_CFG_KEY_USER_LOCALE), &cfg_locale) == ENGINE_RESULT_OK &&
            cfg_locale.length_bytes > (size_t)ENGINE_BOOTSTRAP_MOUNT_PRIORITY) {
            startup_locale = cfg_locale;
        } else if (config_store_get_string(boot->config_store, string_view_from_cstr(ENGINE_BOOTSTRAP_CFG_KEY_STARTUP_LOCALE), &cfg_locale) == ENGINE_RESULT_OK &&
                   cfg_locale.length_bytes > (size_t)ENGINE_BOOTSTRAP_MOUNT_PRIORITY) {
            startup_locale = cfg_locale;
        }

        engine_result_ignore(i18n_context_create_from_vfs(
            allocator,
            &boot->vfs,
            manifest_uri,
            startup_locale,
            &boot->i18n));
    }

    return ENGINE_RESULT_OK;
}

EngineResult engine_bootstrap_cleanup(
    EngineBootstrap *boot)
{
    if (boot == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (boot->i18n != NULL) {
        engine_result_ignore(i18n_context_destroy(boot->i18n));
        boot->i18n = NULL;
    }
    if (boot->logger != NULL) {
        engine_result_ignore(log_context_destroy(boot->logger));
        boot->logger = NULL;
    }
    if (boot->config_store != NULL) {
        engine_result_ignore(config_store_destroy(boot->config_store));
        boot->config_store = NULL;
    }
    if (boot->has_vfs) {
        engine_result_ignore(vfs_context_destroy(&boot->vfs));
        boot->has_vfs = false;
    }
    boot->allocator = NULL;
    return ENGINE_RESULT_OK;
}

bool engine_bootstrap_check_arg_flag(int argc, char **argv, const char *flag)
{
    StringView v = string_view_from_cstr(flag);
    for (int i = ENGINE_APP_ARG_START; argv != NULL && i < argc; i += ENGINE_APP_ARG_STEP) {
        if (string_view_equals(string_view_from_cstr(argv[i]), v)) {
            return true;
        }
    }
    return false;
}

const char *engine_bootstrap_get_arg_value(int argc, char **argv, const char *flag)
{
    StringView v = string_view_from_cstr(flag);
    for (int i = ENGINE_APP_ARG_START; argv != NULL && i < argc - ENGINE_APP_ARG_STEP; i += ENGINE_APP_ARG_STEP) {
        if (string_view_equals(string_view_from_cstr(argv[i]), v)) {
            return argv[i + ENGINE_APP_ARG_STEP];
        }
    }
    return NULL;
}

void engine_bootstrap_apply_app_config(
    const EngineBootstrap *boot,
    TimeAccumulatorConfig *time_cfg,
    PlatformWindowConfig *win_cfg)
{
    if (boot == NULL || boot->config_store == NULL || time_cfg == NULL || win_cfg == NULL) {
        return;
    }
    double hz = ENGINE_APP_F32_ZERO;
    if (config_store_get_float64(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_HZ), &hz) == ENGINE_RESULT_OK && hz > (double)ENGINE_APP_F32_ONE) {
        time_cfg->fixed_dt_seconds = (double)ENGINE_APP_F32_ONE / hz;
    }
    engine_result_ignore(config_store_get_float64(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_CLAMP), &time_cfg->max_clamp_seconds));
    int64_t cfg_substeps = (int64_t)U32_ZERO;
    if (config_store_get_int64(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_SUBSTEPS), &cfg_substeps) == ENGINE_RESULT_OK && cfg_substeps > (int64_t)U32_ZERO) {
        time_cfg->max_substeps = (uint32_t)cfg_substeps;
    }
    int64_t cfg_w = (int64_t)U32_ZERO;
    int64_t cfg_h = (int64_t)U32_ZERO;
    if (config_store_get_int64(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_WIN_W), &cfg_w) == ENGINE_RESULT_OK && cfg_w >= (int64_t)ENGINE_APP_MIN_WINDOW_WIDTH) {
        win_cfg->width = (uint32_t)cfg_w;
    }
    if (config_store_get_int64(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_WIN_H), &cfg_h) == ENGINE_RESULT_OK && cfg_h >= (int64_t)ENGINE_APP_MIN_WINDOW_HEIGHT) {
        win_cfg->height = (uint32_t)cfg_h;
    }
    StringView title_key = string_view_empty();
    StringView loc_title = string_view_empty();
    if (boot->i18n != NULL &&
        config_store_get_string(boot->config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_TITLE_LOC), &title_key) == ENGINE_RESULT_OK &&
        i18n_get_text_by_key(boot->i18n, title_key, &loc_title) == ENGINE_RESULT_OK &&
        loc_title.length_bytes > SIZE_ZERO && loc_title.length_bytes < sizeof(win_cfg->title_utf8)) {
        memset(win_cfg->title_utf8, (int)U32_ZERO, sizeof(win_cfg->title_utf8));
        memcpy(win_cfg->title_utf8, loc_title.bytes, loc_title.length_bytes);
    }
}

void engine_bootstrap_apply_audio_config(const EngineBootstrap *boot, AudioEngine *audio_engine)
{
    if (boot == NULL || boot->config_store == NULL || audio_engine == NULL) {
        return;
    }
    static const char *const keys[] = {
        ENGINE_APP_CFG_KEY_MASTER_GAIN, ENGINE_APP_CFG_KEY_MUSIC_GAIN,
        ENGINE_APP_CFG_KEY_SFX_GAIN, ENGINE_APP_CFG_KEY_UI_GAIN, ENGINE_APP_CFG_KEY_VOICE_GAIN
    };
    static const AudioBusId buses[] = {
        AUDIO_BUS_MASTER, AUDIO_BUS_MUSIC, AUDIO_BUS_SFX, AUDIO_BUS_UI, AUDIO_BUS_VOICE
    };
    for (size_t i = INDEX_FIRST; i < sizeof(buses) / sizeof(buses[INDEX_FIRST]); i += INDEX_STEP) {
        double gain = (double)ENGINE_APP_F32_ONE;
        if (config_store_get_float64(boot->config_store, string_view_from_cstr(keys[i]), &gain) == ENGINE_RESULT_OK) {
            audio_engine_set_bus_volume(audio_engine, buses[i], (float)gain);
        }
    }
}

EngineResult engine_bootstrap_create_input(
    const EngineBootstrap *boot,
    Allocator *allocator,
    bool is_headless,
    const char *uri,
    InputManager **out_mgr)
{
    EngineResult s = input_manager_create(allocator, (is_headless || boot == NULL) ? NULL : &boot->vfs, is_headless ? string_view_empty() : string_view_from_cstr(uri), out_mgr);
    if (s != ENGINE_RESULT_OK && s != ENGINE_RESULT_ERR_OUT_OF_MEMORY) {
        s = input_manager_create(allocator, NULL, string_view_empty(), out_mgr);
    }
    return s;
}

bool engine_bootstrap_ensure_pixel_buffer(
    Allocator *allocator,
    uint32_t **pixels,
    uint32_t *px_w,
    uint32_t *px_h,
    uint32_t win_w,
    uint32_t win_h)
{
    if (allocator == NULL || pixels == NULL || px_w == NULL || px_h == NULL || win_w == U32_ZERO || win_h == U32_ZERO) {
        return false;
    }
    if (*pixels == NULL || *px_w != win_w || *px_h != win_h) {
        if (*pixels != NULL) {
            size_t old_bytes = (size_t)(*px_w) * (size_t)(*px_h) * sizeof(uint32_t);
            engine_result_ignore(allocator_free(allocator, *pixels, old_bytes));
            *pixels = NULL;
        }
        size_t new_bytes = (size_t)win_w * (size_t)win_h * sizeof(uint32_t);
        if (allocator_alloc_zeroed(allocator, new_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)pixels) == ENGINE_RESULT_OK) {
            *px_w = win_w;
            *px_h = win_h;
        }
    }
    return *pixels != NULL;
}
