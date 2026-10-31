#include "core/engine_bootstrap.h"
#include <string.h>
#include "config/config_parser.h"
#include "core/string_view.h"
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
