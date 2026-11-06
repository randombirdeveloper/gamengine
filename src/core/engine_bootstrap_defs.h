#ifndef CORE_ENGINE_BOOTSTRAP_DEFS_H
#define CORE_ENGINE_BOOTSTRAP_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define ENGINE_BOOTSTRAP_CONFIG_CAPACITY (64U)
#define ENGINE_BOOTSTRAP_LOG_CAPACITY (128U)
#define ENGINE_BOOTSTRAP_LOCALE_DEFAULT "tr-TR"
#define ENGINE_BOOTSTRAP_LOCALE_FALLBACK "en-US"

#define ENGINE_BOOTSTRAP_SCHEME_CONFIG "config"
#define ENGINE_BOOTSTRAP_SCHEME_LOCALES "locales"
#define ENGINE_BOOTSTRAP_SCHEME_ASSETS "assets"
#define ENGINE_BOOTSTRAP_SCHEME_SCENES "scenes"
#define ENGINE_BOOTSTRAP_SCHEME_SHADERS "shaders"
#define ENGINE_BOOTSTRAP_SCHEME_SCRIPTS "scripts"
#define ENGINE_BOOTSTRAP_SCHEME_PREFABS "prefabs"
#define ENGINE_BOOTSTRAP_SCHEME_USER "user"
#define ENGINE_BOOTSTRAP_SCHEME_MANIFESTS "manifests"
#define ENGINE_BOOTSTRAP_SCHEME_PROJECT "project"
#define ENGINE_BOOTSTRAP_SCHEME_ENGINE "engine"

#define ENGINE_BOOTSTRAP_MOUNT_PRIORITY (0U)
#define ENGINE_BOOTSTRAP_PATH_CONFIG "data/configs"
#define ENGINE_BOOTSTRAP_PATH_LOCALES "data/locales"
#define ENGINE_BOOTSTRAP_PATH_ASSETS "data/assets"
#define ENGINE_BOOTSTRAP_PATH_SCENES "data/scenes"
#define ENGINE_BOOTSTRAP_PATH_SHADERS "data/shaders"
#define ENGINE_BOOTSTRAP_PATH_SCRIPTS "data/scripts"
#define ENGINE_BOOTSTRAP_PATH_PREFABS "data/prefabs"
#define ENGINE_BOOTSTRAP_PATH_USER "data/user"
#define ENGINE_BOOTSTRAP_PATH_MANIFESTS "data/manifests"
#define ENGINE_BOOTSTRAP_PATH_ENGINE "data"
#define ENGINE_BOOTSTRAP_FILE_ENGINE_CFG "@config://engine.cfg"
#define ENGINE_BOOTSTRAP_FILE_RENDERER_CFG "@config://renderer.cfg"
#define ENGINE_BOOTSTRAP_FILE_PHYSICS_CFG "@config://physics.cfg"
#define ENGINE_BOOTSTRAP_FILE_AUDIO_CFG "@config://audio.cfg"
#define ENGINE_BOOTSTRAP_FILE_INPUT_CFG "@config://input_bindings.cfg"
#define ENGINE_BOOTSTRAP_FILE_MEMORY_CFG "@config://memory.cfg"
#define ENGINE_BOOTSTRAP_FILE_USER_CFG "@config://user.cfg"
#define ENGINE_BOOTSTRAP_FILE_LOCALE_MANIFEST "@locales://locale_manifest.cfg"

#define ENGINE_BOOTSTRAP_CFG_KEY_MANIFEST_URI "engine.localization.locale_manifest_uri"
#define ENGINE_BOOTSTRAP_CFG_KEY_STARTUP_LOCALE "engine.localization.startup_locale"
#define ENGINE_BOOTSTRAP_CFG_KEY_USER_LOCALE "user.preferences.active_locale"

#endif
