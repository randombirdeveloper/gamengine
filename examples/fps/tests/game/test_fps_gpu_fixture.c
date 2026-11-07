#include "game/test_fps_gpu_fixture.h"
#include "assets/asset_manifest.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "game/fps_weapon_settings_defs.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_gpu_view_defs.h"
#include "game/fps_level_settings_defs.h"
#include "game/fps_interaction_tuning_defs.h"
#include "game/fps_ui_theme_defs.h"
#include "game/fps_view_mesh_defs.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/test_fps_ui_theme_defs.h"
#include "game/test_fps_interaction_tuning_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_backend_os.h"
#include "game/test_fps_skeletal_assets_defs.h"
#include "game/fps_animation_presentation_defs.h"

static EngineResult mount_fixture_files(TestFpsGpuFixture *fixture, Allocator *allocator, const char *scheme, const char *const *paths, size_t count, ByteSpan bytes)
{
    VfsBackendMock *mock = NULL;
    EngineResult status = vfs_backend_mock_create(allocator, false, &mock);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = vfs_context_mount(&fixture->vfs, string_view_from_cstr(scheme), I32_ZERO, vfs_backend_mock_as_backend(mock), true);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(vfs_backend_mock_destroy(mock));
        return status;
    }
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < count; index += INDEX_STEP) {
        status = vfs_backend_mock_put_file(mock, string_view_from_cstr(paths[index]), bytes, U64_ZERO);
    }
    return status;
}

static EngineResult mount_source(VfsContext *source, Allocator *allocator, const char *path, const char *scheme)
{
    VfsBackendOs *backend = NULL;
    EngineResult status = vfs_backend_os_create(allocator, string_view_from_cstr(path), true, &backend);
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_mount(source, string_view_from_cstr(scheme), I32_ZERO, vfs_backend_os_as_backend(backend), true);
        if (status != ENGINE_RESULT_OK) { engine_result_ignore(vfs_backend_os_destroy(backend)); }
    }
    return status;
}
static EngineResult copy_source(VfsContext *source, TestFpsGpuFixture *fixture, Allocator *allocator, StringView uri)
{
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(source, uri, allocator, &bytes, &count);
    if (status == ENGINE_RESULT_OK) { status = vfs_context_write_atomic(&fixture->vfs, uri, (ByteSpan){bytes, count}); }
    if (bytes != NULL) { engine_result_ignore(allocator_free(allocator, bytes, count)); }
    return status;
}
static EngineResult install_animation_files(TestFpsGpuFixture *fixture, Allocator *allocator)
{
    VfsContext source = {0};
    AssetManifest manifest = {0};
    EngineResult status = vfs_context_create(allocator, &source);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = mount_source(&source, allocator, TEST_FPS_SKELETAL_ASSETS_PATH, TEST_GPU_ASSET_SCHEME);
    if (status == ENGINE_RESULT_OK) { status = mount_source(&source, allocator, TEST_GPU_MANIFEST_SOURCE_PATH, TEST_GPU_MANIFEST_SCHEME); }
    StringView uri = string_view_from_cstr(FPS_GPU_ASSET_MANIFEST);
    if (status == ENGINE_RESULT_OK) { status = copy_source(&source, fixture, allocator, uri); }
    if (status == ENGINE_RESULT_OK) { status = asset_manifest_create(allocator, FPS_GPU_MANIFEST_CAPACITY, &manifest); }
    if (status == ENGINE_RESULT_OK) { status = asset_manifest_load_vfs(allocator, &source, uri, &manifest); }
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < manifest.count; index += INDEX_STEP) {
        const AssetManifestRecord *record = &manifest.records[index];
        if (record->asset_type != ASSET_TYPE_SKELETON && record->asset_type != ASSET_TYPE_SKINNED_MESH &&
            record->asset_type != ASSET_TYPE_SKELETAL_CLIP) { continue; }
        status = copy_source(&source, fixture, allocator, string_view_from_parts(record->uri, record->uri_length));
    }
    if (manifest.allocator != NULL) { engine_result_ignore(asset_manifest_destroy(&manifest)); }
    engine_result_ignore(vfs_context_destroy(&source));
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(FPS_ANIMATION_SETTINGS_URI),
            (ByteSpan){(const uint8_t *)TEST_GPU_ANIMATION_SETTINGS, sizeof(TEST_GPU_ANIMATION_SETTINGS) - SIZE_ONE});
    }
    return status;
}

EngineResult test_fps_gpu_fixture_init(TestFpsGpuFixture *fixture, Allocator *allocator)
{
    *fixture = (TestFpsGpuFixture){0};
    EngineResult status = mock_rhi_device_init(&fixture->backend, allocator);
    if (status == ENGINE_RESULT_OK) {
        mock_rhi_device_get_rhi_device(&fixture->backend, &fixture->device);
        fixture->backend.swapchain_width = TEST_GPU_FIXTURE_DIMENSION;
        fixture->backend.swapchain_height = TEST_GPU_FIXTURE_DIMENSION;
        status = vfs_context_create(allocator, &fixture->vfs);
    }
    static const char *const shader_paths[] = {
        TEST_GPU_SHADER_MESH_VERTEX, TEST_GPU_SHADER_MESH_FRAGMENT, TEST_GPU_SHADER_DECAL_VERTEX, TEST_GPU_SHADER_DECAL_FRAGMENT, TEST_GPU_SHADER_HUD_VERTEX, TEST_GPU_SHADER_HUD_FRAGMENT,
        TEST_GPU_SHADER_SKINNED_VERTEX, TEST_GPU_SHADER_SKINNED_FRAGMENT, TEST_GPU_SHADER_THERMAL_FRAGMENT,
        TEST_GPU_SHADER_UI_VERTEX, TEST_GPU_SHADER_UI_FRAGMENT, TEST_GPU_SHADER_LIT_FRAGMENT, TEST_GPU_SHADER_LIT_DECAL_FRAGMENT
    };
    static const uint8_t shader[] = TEST_GPU_SHADER_BYTES;
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_SHADER_SCHEME, shader_paths,
            sizeof(shader_paths) / sizeof(shader_paths[INDEX_FIRST]), (ByteSpan){shader, sizeof(shader)});
    }
    static const uint8_t cooked[] = TEST_GPU_COOKED_MESH;
    static const uint8_t texture[] = TEST_GPU_ALBEDO_TEXTURE;
    static const char *const texture_paths[] = TEST_GPU_ALBEDO_PATHS;
    static const char *const mesh_paths[] = {
        TEST_GPU_MODEL_ZOMBIE, TEST_GPU_MODEL_AK47, TEST_GPU_MODEL_P90, TEST_GPU_MODEL_GLOCK,
        TEST_GPU_MODEL_KNIFE, TEST_GPU_MODEL_SHOTGUN, TEST_GPU_MODEL_SNIPER, TEST_GPU_MODEL_ARMS, TEST_GPU_MODEL_ARMS_P90,
        TEST_GPU_MODEL_ARMS_GLOCK, TEST_GPU_MODEL_ARMS_KNIFE, TEST_GPU_MODEL_ARMS_SHOTGUN, TEST_GPU_MODEL_GURNEY,
        TEST_GPU_MODEL_VENDING, TEST_GPU_MODEL_FRIDGE, TEST_GPU_MODEL_FRIDGE_DOOR, TEST_GPU_MODEL_TARGET,
        TEST_GPU_MODEL_AK47_MAG, TEST_GPU_MODEL_P90_MAG, TEST_GPU_MODEL_GLOCK_MAG, TEST_GPU_MODEL_SNIPER_MAG,
        TEST_GPU_MODEL_GRENADE, TEST_GPU_MODEL_FLASHBANG,
        TEST_GPU_MODEL_KAYAADAM, TEST_GPU_MODEL_MUTANT, TEST_GPU_MODEL_BRUTE,
        TEST_GPU_MODEL_DOOR
    };
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_ASSET_SCHEME, mesh_paths,
            sizeof(mesh_paths) / sizeof(mesh_paths[INDEX_FIRST]), (ByteSpan){cooked, sizeof(cooked)});
    }
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(texture_paths) / sizeof(texture_paths[INDEX_FIRST]); index += INDEX_STEP) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(texture_paths[index]), (ByteSpan){texture, sizeof(texture)});
    }
    static const char *const ui_texture_paths[] = TEST_GPU_UI_TEXTURE_PATHS;
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(ui_texture_paths) / sizeof(ui_texture_paths[INDEX_FIRST]); index += INDEX_STEP) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(ui_texture_paths[index]), (ByteSpan){texture, sizeof(texture)});
    }
    static const uint8_t font_bytes[] = TEST_GPU_FONT_BYTES;
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(TEST_GPU_FONT_REGULAR), (ByteSpan){font_bytes, sizeof(font_bytes)});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(TEST_GPU_FONT_BOLD), (ByteSpan){font_bytes, sizeof(font_bytes)});
    }
    static const char *const config_paths[] = {TEST_GPU_RENDER_CONFIG_FILE};
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_CONFIG_SCHEME, config_paths, U32_ONE,
            (ByteSpan){(const uint8_t *)TEST_GPU_RENDER_SETTINGS, sizeof(TEST_GPU_RENDER_SETTINGS) - INDEX_STEP});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(FPS_LEVEL_SETTINGS_URI),
            (ByteSpan){(const uint8_t *)TEST_GPU_LEVEL_SETTINGS, sizeof(TEST_GPU_LEVEL_SETTINGS) - INDEX_STEP});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(FPS_WEAPON_SETTINGS_URI),
            (ByteSpan){(const uint8_t *)FIXTURE_FPS_WEAPON_CONFIG, sizeof(FIXTURE_FPS_WEAPON_CONFIG) - SIZE_ONE});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(FPS_FEEDBACK_SETTINGS_URI),
            (ByteSpan){(const uint8_t *)FIXTURE_FPS_EFFECT_CONFIG, sizeof(FIXTURE_FPS_EFFECT_CONFIG) - SIZE_ONE});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(FPS_UI_CONFIG_URI),
            (ByteSpan){(const uint8_t *)TEST_FPS_UI_CONFIG_VALID, sizeof(TEST_FPS_UI_CONFIG_VALID) - SIZE_ONE});
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(
            &fixture->vfs, string_view_from_cstr(FPS_INTERACTION_TUNING_URI),
            (ByteSpan){(const uint8_t *)TEST_FPS_TUNING_VALID,
                sizeof(TEST_FPS_TUNING_VALID) - SIZE_ONE});
    }
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_MANIFEST_SCHEME, NULL, SIZE_ZERO, byte_span_empty());
    }
    if (status == ENGINE_RESULT_OK) { status = install_animation_files(fixture, allocator); }
    if (status != ENGINE_RESULT_OK) { test_fps_gpu_fixture_cleanup(fixture); }
    return status;
}

void test_fps_gpu_fixture_cleanup(TestFpsGpuFixture *fixture)
{
    if (fixture->vfs.allocator != NULL) { engine_result_ignore(vfs_context_destroy(&fixture->vfs)); }
    engine_result_ignore(mock_rhi_device_cleanup(&fixture->backend));
}
