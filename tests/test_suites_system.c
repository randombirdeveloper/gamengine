#include "test_suites_system.h"
#include "audio/backend_mock/test_mock_audio_backend.h"
#include "audio/backend_sdl3/test_sdl3_audio_backend.h"
#include "audio/test_audio_backend.h"
#include "audio/test_audio_engine.h"
#include "audio/test_audio_mixer.h"
#include "audio/test_audio_spatial3d.h"
#include "config/test_config_lexer.h"
#include "config/test_config_number.h"
#include "config/test_config_parser.h"
#include "config/test_config_schema.h"
#include "config/test_config_store.h"
#include "config/test_config_watcher.h"
#include "i18n/test_i18n_catalog.h"
#include "i18n/test_i18n_context.h"
#include "i18n/test_i18n_formatter.h"
#include "i18n/test_i18n_manifest.h"
#include "i18n/test_i18n_plural.h"
#include "i18n/test_i18n_utf8.h"
#include "input/test_input_action_map.h"
#include "input/test_input_binding_loader.h"
#include "input/test_input_binding_state.h"
#include "input/test_input_binding_prompt.h"
#include "input/test_input_device_state.h"
#include "input/test_input_manager.h"
#include "audio/test_audio_clip_convert.h"
#include "platform/backend_mock/test_mock_platform_backend.h"
#include "platform/backend_mock/test_mock_dynamic_library.h"
#include "platform/backend_sdl3/test_sdl3_dynamic_library.h"
#include "platform/backend_sdl3/test_sdl3_event_translator.h"
#include "platform/backend_sdl3/test_sdl3_platform_backend.h"
#include "platform/test_platform_events.h"
#include "platform/test_platform_window.h"
#include "platform/test_dynamic_library.h"
#include "vfs/test_vfs_archive_format.h"
#include "vfs/test_vfs_backend.h"
#include "vfs/test_vfs_backend_archive.h"
#include "vfs/test_vfs_backend_mock.h"
#include "vfs/test_vfs_backend_os.h"
#include "vfs/test_vfs_context.h"
#include "vfs/test_vfs_path.h"

void test_suites_system_register(TestRunner *runner)
{
    test_vfs_path_register_suite(runner);
    test_vfs_backend_register_suite(runner);
    test_vfs_context_register_suite(runner);
    test_vfs_backend_mock_register_suite(runner);
    test_vfs_backend_os_register_suite(runner);
    test_vfs_archive_format_register_suite(runner);
    test_vfs_backend_archive_register_suite(runner);

    test_config_lexer_register_suite(runner);
    test_config_number_register_suite(runner);
    test_config_store_register_suite(runner);
    test_config_parser_register_suite(runner);
    test_config_schema_register_suite(runner);
    test_config_watcher_register_suite(runner);

    test_i18n_utf8_register_suite(runner);
    test_i18n_plural_register_suite(runner);
    test_i18n_catalog_register_suite(runner);
    test_i18n_formatter_register_suite(runner);
    test_i18n_manifest_register_suite(runner);
    test_i18n_context_register_suite(runner);

    test_platform_events_register_suite(runner);
    test_platform_window_register_suite(runner);
    test_dynamic_library_register_suite(runner);
    test_mock_dynamic_library_register_suite(runner);
    test_sdl3_dynamic_library_register_suite(runner);
    test_mock_platform_backend_register_suite(runner);
    test_sdl3_event_translator_register_suite(runner);
    test_sdl3_platform_backend_register_suite(runner);

    test_input_device_state_register_suite(runner);
    test_input_action_map_register_suite(runner);
    test_input_binding_loader_register_suite(runner);
    test_input_binding_state_register_suite(runner);
    test_input_binding_prompt_register_suite(runner);
    test_input_manager_register_suite(runner);

    test_audio_backend_register_suite(runner);
    test_mock_audio_backend_register_suite(runner);
    test_sdl3_audio_backend_register_suite(runner);
    test_audio_clip_convert_register_suite(runner);
    test_audio_mixer_register_suite(runner);
    test_audio_spatial3d_register_suite(runner);
    test_audio_engine_register_suite(runner);
}
