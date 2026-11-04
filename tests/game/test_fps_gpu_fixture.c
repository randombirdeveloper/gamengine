#include "game/test_fps_gpu_fixture.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "game/fps_weapon_settings_defs.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_gpu_view_defs.h"
#include "game/fps_level_settings_defs.h"
#include "game/fps_view_mesh_defs.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "vfs/vfs_backend_mock.h"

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
        TEST_GPU_SHADER_MESH_VERTEX, TEST_GPU_SHADER_MESH_FRAGMENT, TEST_GPU_SHADER_HUD_VERTEX, TEST_GPU_SHADER_HUD_FRAGMENT,
        TEST_GPU_SHADER_SKINNED_VERTEX, TEST_GPU_SHADER_SKINNED_FRAGMENT,
        TEST_GPU_SHADER_UI_VERTEX, TEST_GPU_SHADER_UI_FRAGMENT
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
        TEST_GPU_MODEL_KNIFE, TEST_GPU_MODEL_SHOTGUN, TEST_GPU_MODEL_ARMS, TEST_GPU_MODEL_ARMS_P90,
        TEST_GPU_MODEL_ARMS_GLOCK, TEST_GPU_MODEL_ARMS_KNIFE, TEST_GPU_MODEL_ARMS_SHOTGUN, TEST_GPU_MODEL_GURNEY,
        TEST_GPU_MODEL_VENDING, TEST_GPU_MODEL_FRIDGE, TEST_GPU_MODEL_FRIDGE_DOOR
    };
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_ASSET_SCHEME, mesh_paths,
            sizeof(mesh_paths) / sizeof(mesh_paths[INDEX_FIRST]), (ByteSpan){cooked, sizeof(cooked)});
    }
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(texture_paths) / sizeof(texture_paths[INDEX_FIRST]); index += INDEX_STEP) {
        status = vfs_context_write_atomic(&fixture->vfs, string_view_from_cstr(texture_paths[index]), (ByteSpan){texture, sizeof(texture)});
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
    static const char *const manifest_paths[] = {TEST_GPU_MANIFEST_FILE};
    if (status == ENGINE_RESULT_OK) {
        status = mount_fixture_files(fixture, allocator, TEST_GPU_MANIFEST_SCHEME, manifest_paths, U32_ONE,
            (ByteSpan){(const uint8_t *)TEST_GPU_ASSET_MANIFEST, sizeof(TEST_GPU_ASSET_MANIFEST) - INDEX_STEP});
    }
    if (status != ENGINE_RESULT_OK) { test_fps_gpu_fixture_cleanup(fixture); }
    return status;
}

void test_fps_gpu_fixture_cleanup(TestFpsGpuFixture *fixture)
{
    if (fixture->vfs.allocator != NULL) { engine_result_ignore(vfs_context_destroy(&fixture->vfs)); }
    engine_result_ignore(mock_rhi_device_cleanup(&fixture->backend));
}
