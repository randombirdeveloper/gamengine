#ifndef TESTS_FIXTURES_FIXTURE_VFS_CONFIG_DEFS_H
#define TESTS_FIXTURES_FIXTURE_VFS_CONFIG_DEFS_H

#include <stdint.h>

#define FIXTURE_VFS_SCHEME_CONFIG "config"
#define FIXTURE_VFS_SCHEME_LOCALES "locales"
#define FIXTURE_VFS_SCHEME_USER "user"

#define FIXTURE_VFS_FILE_ENGINE_CFG "engine.cfg"
#define FIXTURE_VFS_URI_ENGINE_CFG "@config://engine.cfg"
#define FIXTURE_VFS_FILE_INPUT_CFG "input_bindings.cfg"
#define FIXTURE_VFS_URI_INPUT_CFG "@config://input_bindings.cfg"
#define FIXTURE_VFS_FILE_MANIFEST "locale_manifest.cfg"
#define FIXTURE_VFS_FILE_EN_LOC "en-US.loc"
#define FIXTURE_VFS_FILE_TR_LOC "tr-TR.loc"

#define FIXTURE_CFG_KEY_HZ "engine.loop.fixed_simulation_hz"
#define FIXTURE_CFG_KEY_STARTUP_LOC "engine.localization.startup_locale"
#define FIXTURE_CFG_KEY_MANIFEST_URI "engine.localization.locale_manifest_uri"
#define FIXTURE_CFG_KEY_LOG_SEV "engine.logging.minimum_severity"
#define FIXTURE_CFG_KEY_LOG_URI "engine.logging.log_output_uri"
#define FIXTURE_CFG_KEY_LOG_CAP "engine.logging.ring_buffer_entry_capacity"

#define FIXTURE_CFG_HZ_MIN 15.0
#define FIXTURE_CFG_HZ_MAX 1000.0
#define FIXTURE_CFG_LOG_CAP_MIN 4.0
#define FIXTURE_CFG_LOG_CAP_MAX 65536.0

#define FIXTURE_MOCK_PRIO ((int32_t)10)
#define FIXTURE_MOCK_TICKS ((uint64_t)100ULL)

#define FIXTURE_MOCK_ENGINE_CFG_TEXT \
    "[engine.loop]\n" \
    "fixed_simulation_hz = 60.0\n" \
    "[engine.localization]\n" \
    "startup_locale = \"tr-TR\"\n" \
    "fallback_locale = \"en-US\"\n" \
    "locale_manifest_uri = \"@locales://locale_manifest.cfg\"\n" \
    "[engine.logging]\n" \
    "minimum_severity = \"info\"\n" \
    "log_output_uri = \"@user://logs/engine_session.log\"\n" \
    "ring_buffer_entry_capacity = 16\n"

#define FIXTURE_MOCK_INPUT_CFG_TEXT \
    "[actions]\n" \
    "jump = \"key:space\"\n" \
    "fire = \"mouse:left\"\n" \
    "[axes_2d]\n" \
    "move = \"key:d,key:a,key:w,key:s\"\n" \
    "[axes_3d]\n" \
    "move_3d = \"key:d,key:a,key:w,key:s,key:e,key:q\"\n"

#define FIXTURE_MOCK_MANIFEST_TEXT \
    "[locales.registry]\n" \
    "supported_tags = [\"en-US\", \"tr-TR\"]\n" \
    "primary_fallback_tag = \"en-US\"\n" \
    "[locale.en_US]\n" \
    "tag = \"en-US\"\n" \
    "display_name_native = \"English (US)\"\n" \
    "catalog_uri = \"@locales://en-US.loc\"\n" \
    "plural_rule = \"one_other\"\n" \
    "text_direction = \"ltr\"\n" \
    "primary_font_asset = \"ui.font.noto_sans_sdf\"\n" \
    "unicode_ranges = [32, 126, 160, 255]\n" \
    "[locale.tr_TR]\n" \
    "tag = \"tr-TR\"\n" \
    "display_name_native = \"Türkçe (Türkiye)\"\n" \
    "catalog_uri = \"@locales://tr-TR.loc\"\n" \
    "plural_rule = \"turkish_one_other\"\n" \
    "text_direction = \"ltr\"\n" \
    "uppercase_dotted_i_mode = true\n" \
    "primary_font_asset = \"ui.font.noto_sans_sdf\"\n" \
    "unicode_ranges = [32, 126, 160, 255, 286, 287, 304, 305, 350, 351]\n"

#define FIXTURE_MOCK_EN_LOC_TEXT \
    "[app.window]\n" \
    "title = \"Modular 2D/3D Engine Runtime\"\n" \
    "[ui.hud]\n" \
    "interact_prompt = \"Press [{binding_label}] to interact with {target_name}\"\n" \
    "coins_collected.zero = \"No coins collected\"\n" \
    "coins_collected.one = \"{count} coin collected\"\n" \
    "coins_collected.other = \"{count} coins collected\"\n" \
    "[input.bindings]\n" \
    "key_space = \"Space\"\n" \
    "[input.keys]\nkey_e = \"E\"\nkey_f = \"F\"\nkey_space = \"Space\"\nunknown = \"Unbound\"\n"

#define FIXTURE_MOCK_TR_LOC_TEXT \
    "[app.window]\n" \
    "title = \"Modüler 2B/3B Oyun Motoru Çalışma Zamanı\"\n" \
    "[ui.hud]\n" \
    "interact_prompt = \"{target_name} ile etkileşime geçmek için [{binding_label}] tuşuna basın\"\n" \
    "coins_collected.zero = \"Hiç altın toplanmadı\"\n" \
    "coins_collected.one = \"{count} altın toplandı\"\n" \
    "coins_collected.other = \"{count} altın toplandı\"\n" \
    "[input.bindings]\n" \
    "key_space = \"Bo\xC5\x9Fluk\"\n" \
    "[input.keys]\nkey_e = \"E\"\nkey_f = \"F\"\nkey_space = \"Bo\xC5\x9Fluk\"\nunknown = \"Atanmam??\"\n"


#endif
