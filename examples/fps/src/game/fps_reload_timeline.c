#include "game/fps_reload_timeline.h"
#include <math.h>
#include <string.h>
#include "assets/asset_registry.h"
#include "assets/loader_skeletal_clip.h"
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "game/fps_reload_timeline_defs.h"
#include "math/math_defs.h"

EngineResult fps_reload_timeline_validate(const FpsReloadTimeline *timeline, bool tube)
{
    if (timeline == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    float sum = FLOAT_ZERO;
    for (uint32_t stage = FPS_RELOAD_STAGE_LOWER; stage < FPS_RELOAD_STAGE_COUNT; stage += U32_ONE) {
        bool used = !tube || stage == FPS_RELOAD_STAGE_LOWER || stage == FPS_RELOAD_STAGE_INSERT || stage == FPS_RELOAD_STAGE_READY;
        float value = timeline->stages[stage];
        if (!isfinite(value) || (used ? value <= FLOAT_ZERO : value != FLOAT_ZERO)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        sum += value;
    }
    if (!isfinite(timeline->duration) || !isfinite(sum) || timeline->duration <= FLOAT_ZERO ||
        fabsf(sum - timeline->duration) > MATH_EPSILON_F32) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_reload_timeline_from_clip(const AssetSkeletalClip *clip, bool tube, FpsReloadTimeline *out_timeline)
{
    if (clip == NULL || out_timeline == NULL || clip->markers == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    static const char *const magazine_names[] = FPS_RELOAD_MAG_MARKERS;
    static const char *const tube_names[] = FPS_RELOAD_TUBE_MARKERS;
    static const uint32_t tube_stages[] = {FPS_RELOAD_STAGE_LOWER, FPS_RELOAD_STAGE_INSERT, FPS_RELOAD_STAGE_READY};
    size_t count = tube ? sizeof(tube_names) / sizeof(tube_names[INDEX_FIRST]) : sizeof(magazine_names) / sizeof(magazine_names[INDEX_FIRST]);
    FpsReloadTimeline timeline = {0};
    timeline.duration = clip->duration_seconds;
    float previous = FLOAT_ZERO;
    for (size_t index = INDEX_FIRST; index < count; index += INDEX_STEP) {
        const char *name = tube ? tube_names[index] : magazine_names[index];
        bool found = false;
        float time = FLOAT_ZERO;
        for (uint32_t marker = U32_ZERO; marker < clip->marker_count; marker += U32_ONE) {
            if (memchr(clip->markers[marker].name, CHAR_NULL_TERMINATOR, sizeof(clip->markers[marker].name)) == NULL) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
            if (strcmp(clip->markers[marker].name, name) != I32_ZERO) { continue; }
            if (found) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
            found = true;
            time = clip->markers[marker].time_seconds;
        }
        if (!found || !isfinite(time) || time <= previous || time > timeline.duration) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        uint32_t stage = tube ? tube_stages[index] : (uint32_t)index + FPS_RELOAD_STAGE_LOWER;
        timeline.stages[stage] = time - previous;
        previous = time;
    }
    EngineResult status = fps_reload_timeline_validate(&timeline, tube);
    if (status == ENGINE_RESULT_OK) { *out_timeline = timeline; }
    return status;
}

EngineResult fps_reload_timeline_load(Allocator *allocator, VfsContext *vfs, FpsReloadTimeline *out_magazine, FpsReloadTimeline *out_tube)
{
    if (allocator == NULL || vfs == NULL || out_magazine == NULL || out_tube == NULL || out_magazine == out_tube) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    AssetManifest manifest = {0};
    AssetRegistry registry = {0};
    AssetLoaderVTable loader = {0};
    EngineResult status = asset_manifest_create(allocator, FPS_RELOAD_ASSET_CAPACITY, &manifest);
    if (status == ENGINE_RESULT_OK) { status = asset_manifest_load_vfs(allocator, vfs, string_view_from_cstr(FPS_GPU_ASSET_MANIFEST), &manifest); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_create(allocator, vfs, &manifest, FPS_RELOAD_ASSET_CAPACITY, &registry); }
    if (status == ENGINE_RESULT_OK) { status = loader_skeletal_clip_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    static const char *const keys[] = {FPS_RELOAD_MAG_ASSET_KEY, FPS_RELOAD_TUBE_ASSET_KEY};
    FpsReloadTimeline timelines[U32_TWO] = {0};
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < U32_TWO; index += U32_ONE) {
        AssetHandle handle = ASSET_HANDLE_INVALID;
        void *data = NULL;
        status = asset_registry_acquire_by_name(&registry, string_view_from_cstr(keys[index]), &handle);
        if (status == ENGINE_RESULT_OK) { status = asset_registry_get_data(&registry, handle, &data); }
        if (status == ENGINE_RESULT_OK) { status = fps_reload_timeline_from_clip(data, index == U32_ONE, &timelines[index]); }
    }
    if (registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&registry)); }
    if (manifest.allocator != NULL) { engine_result_ignore(asset_manifest_destroy(&manifest)); }
    if (status == ENGINE_RESULT_OK) {
        *out_magazine = timelines[U32_ZERO];
        *out_tube = timelines[U32_ONE];
    }
    return status;
}
