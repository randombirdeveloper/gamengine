#include "assets/loader_skeletal_clip.h"
#include <math.h>
#include <string.h>
#include "assets/loader_skeletal_clip_defs.h"
#include "core/core_defs.h"

static bool validate_floats(const float *values, size_t count)
{
    for (size_t i = SIZE_ZERO; i < count; i += SIZE_ONE) {
        if (!isfinite(values[i])) { return false; }
    }
    return true;
}

static void free_tracks(Allocator *allocator, SkeletalJointTrack *tracks, uint32_t track_count)
{
    if (tracks == NULL) { return; }
    for (uint32_t i = U32_ZERO; i < track_count; i += U32_ONE) {
        if (tracks[i].keyframes != NULL && tracks[i].keyframe_count > U32_ZERO) {
            engine_result_ignore(allocator_free(allocator, tracks[i].keyframes, tracks[i].keyframe_count * sizeof(SkeletalKeyframe)));
        }
    }
    engine_result_ignore(allocator_free(allocator, tracks, track_count * sizeof(SkeletalJointTrack)));
}

ENGINE_NODISCARD EngineResult loader_skeletal_clip_load(
    Allocator *allocator, const uint8_t *bytes, size_t byte_count, void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_asset_data = NULL;
    if (byte_count < LOADER_SKELETAL_CLIP_HEADER_SIZE) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (memcmp(bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_MAGIC, SKELETAL_CLIP_MAGIC, SKELETAL_CLIP_MAGIC_LEN) != I32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t version = U32_ZERO;
    float duration = LOADER_SKELETAL_CLIP_TIME_ZERO;
    uint32_t track_count = U32_ZERO;
    uint32_t marker_count = U32_ZERO;
    char name[SKELETON_MAX_NAME_BYTES] = {0};
    memcpy(&version, bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_VERSION, sizeof(version));
    memcpy(name, bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_NAME, SKELETON_MAX_NAME_BYTES);
    name[SKELETON_MAX_NAME_BYTES - U32_ONE] = LOADER_SKELETAL_CLIP_CHAR_TERMINATOR;
    memcpy(&duration, bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_DURATION, sizeof(duration));
    memcpy(&track_count, bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_TRACKS, sizeof(track_count));
    memcpy(&marker_count, bytes + LOADER_SKELETAL_CLIP_HEADER_OFF_MARKERS, sizeof(marker_count));
    if (version != SKELETAL_CLIP_FORMAT_VERSION || duration <= LOADER_SKELETAL_CLIP_TIME_ZERO || !isfinite(duration) ||
        track_count > SKELETAL_CLIP_MAX_TRACKS || marker_count > SKELETAL_CLIP_MAX_MARKERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SkeletalJointTrack *tracks = NULL;
    if (track_count > U32_ZERO) {
        EngineResult status = allocator_alloc_zeroed(allocator, track_count * sizeof(SkeletalJointTrack), _Alignof(SkeletalJointTrack), (void **)&tracks);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    SkeletalMarker *markers = NULL;
    if (marker_count > U32_ZERO) {
        EngineResult status = allocator_alloc_zeroed(allocator, marker_count * sizeof(SkeletalMarker), _Alignof(SkeletalMarker), (void **)&markers);
        if (status != ENGINE_RESULT_OK) {
            free_tracks(allocator, tracks, track_count);
            return status;
        }
    }
    const uint8_t *cursor = bytes + LOADER_SKELETAL_CLIP_HEADER_SIZE;
    for (uint32_t i = U32_ZERO; i < track_count; i += U32_ONE) {
        if ((size_t)(cursor - bytes) + LOADER_SKELETAL_CLIP_TRACK_HEADER_SIZE > byte_count) {
            if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
            free_tracks(allocator, tracks, track_count);
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        memcpy(&tracks[i].joint_index, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&tracks[i].keyframe_count, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        size_t kf_bytes = SIZE_ZERO;
        EngineResult status = memory_multiply_size_checked(tracks[i].keyframe_count, LOADER_SKELETAL_CLIP_KEYFRAME_DISK_SIZE, &kf_bytes);
        if (status != ENGINE_RESULT_OK || (size_t)(cursor - bytes) + kf_bytes > byte_count) {
            if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
            free_tracks(allocator, tracks, track_count);
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (tracks[i].keyframe_count > U32_ZERO) {
            status = allocator_alloc_zeroed(allocator, tracks[i].keyframe_count * sizeof(SkeletalKeyframe),
                _Alignof(SkeletalKeyframe), (void **)&tracks[i].keyframes);
            if (status != ENGINE_RESULT_OK) {
                if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
                free_tracks(allocator, tracks, track_count);
                return status;
            }
            float prev_time = LOADER_SKELETAL_CLIP_TIME_ZERO;
            for (uint32_t k = U32_ZERO; k < tracks[i].keyframe_count; k += U32_ONE) {
                memcpy(&tracks[i].keyframes[k].time_seconds, cursor, sizeof(float));
                cursor += sizeof(float);
                memcpy(&tracks[i].keyframes[k].position, cursor, sizeof(Vec3));
                cursor += sizeof(Vec3);
                memcpy(&tracks[i].keyframes[k].rotation, cursor, sizeof(Quat));
                cursor += sizeof(Quat);
                memcpy(&tracks[i].keyframes[k].scale, cursor, sizeof(Vec3));
                cursor += sizeof(Vec3);
                float quat_norm = quat_length_sq(tracks[i].keyframes[k].rotation);
                if (tracks[i].keyframes[k].time_seconds < prev_time ||
                    tracks[i].keyframes[k].time_seconds > duration ||
                    fabsf(quat_norm - LOADER_SKELETAL_CLIP_QUAT_TARGET) > LOADER_SKELETAL_CLIP_QUAT_TOLERANCE ||
                    !validate_floats((const float *)&tracks[i].keyframes[k].position, LOADER_SKELETAL_CLIP_VEC3_FLOATS) ||
                    !validate_floats((const float *)&tracks[i].keyframes[k].scale, LOADER_SKELETAL_CLIP_VEC3_FLOATS)) {
                    if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
                    free_tracks(allocator, tracks, track_count);
                    return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
                }
                prev_time = tracks[i].keyframes[k].time_seconds;
            }
        }
    }
    for (uint32_t i = U32_ZERO; i < marker_count; i += U32_ONE) {
        if ((size_t)(cursor - bytes) + LOADER_SKELETAL_CLIP_MARKER_DISK_SIZE > byte_count) {
            if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
            free_tracks(allocator, tracks, track_count);
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        memcpy(markers[i].name, cursor, SKELETON_MAX_NAME_BYTES);
        markers[i].name[SKELETON_MAX_NAME_BYTES - U32_ONE] = LOADER_SKELETAL_CLIP_CHAR_TERMINATOR;
        cursor += SKELETON_MAX_NAME_BYTES;
        memcpy(&markers[i].event_id, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&markers[i].time_seconds, cursor, sizeof(float));
        cursor += sizeof(float);
        if (markers[i].time_seconds < LOADER_SKELETAL_CLIP_TIME_ZERO || markers[i].time_seconds > duration || !isfinite(markers[i].time_seconds)) {
            if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
            free_tracks(allocator, tracks, track_count);
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    AssetSkeletalClip *clip = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(AssetSkeletalClip), _Alignof(AssetSkeletalClip), (void **)&clip);
    if (status != ENGINE_RESULT_OK) {
        if (markers != NULL) { engine_result_ignore(allocator_free(allocator, markers, marker_count * sizeof(SkeletalMarker))); }
        free_tracks(allocator, tracks, track_count);
        return status;
    }
    clip->allocator = allocator;
    memcpy(clip->name, name, SKELETON_MAX_NAME_BYTES);
    clip->duration_seconds = duration;
    clip->track_count = track_count;
    clip->tracks = tracks;
    clip->marker_count = marker_count;
    clip->markers = markers;
    *out_asset_data = clip;
    return ENGINE_RESULT_OK;
}

EngineResult loader_skeletal_clip_unload(Allocator *allocator, void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    AssetSkeletalClip *clip = (AssetSkeletalClip *)asset_data;
    if (clip->markers != NULL && clip->marker_count > U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, clip->markers, clip->marker_count * sizeof(SkeletalMarker)));
    }
    free_tracks(allocator, clip->tracks, clip->track_count);
    return allocator_free(allocator, clip, sizeof(AssetSkeletalClip));
}

bool loader_skeletal_clip_can_hot_reload(void)
{
    return false;
}

EngineResult loader_skeletal_clip_create_vtable(AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_vtable = (AssetLoaderVTable){
        .asset_type = ASSET_TYPE_SKELETAL_CLIP,
        .load_from_bytes = loader_skeletal_clip_load,
        .unload_resource = loader_skeletal_clip_unload,
        .can_hot_reload = loader_skeletal_clip_can_hot_reload
    };
    return ENGINE_RESULT_OK;
}
