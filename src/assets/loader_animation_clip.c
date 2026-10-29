#include "assets/loader_animation_clip.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult loader_animation_clip_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_ANIMATION_CLIP;
    out_vtable->load_from_bytes = loader_animation_clip_load;
    out_vtable->unload_resource = loader_animation_clip_unload;
    out_vtable->can_hot_reload = loader_animation_clip_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t anim_read_u32(const uint8_t *p)
{
    return (uint32_t)p[ANIM_INDEX_ZERO] |
           ((uint32_t)p[ANIM_INDEX_ZERO + ANIM_BYTE_OFFSET_1] << ANIM_SHIFT_8) |
           ((uint32_t)p[ANIM_INDEX_ZERO + ANIM_BYTE_OFFSET_2] << ANIM_SHIFT_16) |
           ((uint32_t)p[ANIM_INDEX_ZERO + ANIM_BYTE_OFFSET_3] << ANIM_SHIFT_24);
}

static float anim_read_f32(const uint8_t *p)
{
    uint32_t u = anim_read_u32(p);
    float f = ANIM_FLOAT_ZERO;
    memcpy(&f, &u, sizeof(float));
    return f;
}

ENGINE_NODISCARD EngineResult loader_animation_clip_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < ANIM_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = anim_read_u32(&bytes[ANIM_OFFSET_MAGIC]);
    if (magic != ANIM_HEADER_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t name_len = anim_read_u32(&bytes[ANIM_OFFSET_NAME_LEN]);
    uint32_t frame_count = anim_read_u32(&bytes[ANIM_OFFSET_FRAME_COUNT]);
    uint32_t loops_u32 = anim_read_u32(&bytes[ANIM_OFFSET_LOOPS]);

    if (name_len >= ANIM_MAX_NAME_LEN || frame_count > ANIM_MAX_FRAMES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t frames_bytes = (size_t)frame_count * ANIM_FRAME_RECORD_SIZE;
    size_t expected_size = ANIM_HEADER_SIZE + frames_bytes;
    if (byte_count < expected_size) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    size_t alloc_bytes = sizeof(AssetAnimationClip) + ((size_t)frame_count * sizeof(AnimationFrame));
    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, alloc_bytes, ANIM_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetAnimationClip *clip = (AssetAnimationClip *)mem;
    memcpy(clip->name, &bytes[ANIM_OFFSET_NAME], (size_t)name_len);
    clip->name[name_len] = ASSET_CHAR_NULL_TERMINATOR;
    clip->name_hash = hash_fnv1a64_string_view(string_view_from_parts(clip->name, (size_t)name_len));
    clip->frame_count = frame_count;
    clip->loops = loops_u32 != ANIM_INDEX_ZERO;
    clip->total_duration_seconds = ANIM_FLOAT_ZERO;

    if (frame_count > ANIM_INDEX_ZERO) {
        clip->frames = (AnimationFrame *)((uint8_t *)mem + sizeof(AssetAnimationClip));
        for (uint32_t i = ANIM_INDEX_ZERO; i < frame_count; ++i) {
            const uint8_t *fp = &bytes[ANIM_HEADER_SIZE + (i * ANIM_FRAME_RECORD_SIZE)];
            AnimationFrame *f = &clip->frames[i];
            f->atlas_region_index = anim_read_u32(&fp[ANIM_FRAME_OFFSET_REGION]);
            f->duration_seconds = anim_read_f32(&fp[ANIM_FRAME_OFFSET_DURATION]);
            clip->total_duration_seconds += f->duration_seconds;

            uint32_t ev_len = anim_read_u32(&fp[ANIM_FRAME_OFFSET_EVENT_LEN]);
            if (ev_len > ANIM_INDEX_ZERO && ev_len < ANIM_MAX_EVENT_NAME) {
                memcpy(f->event_tag, &fp[ANIM_FRAME_OFFSET_EVENT_TAG], (size_t)ev_len);
                f->event_tag[ev_len] = ASSET_CHAR_NULL_TERMINATOR;
                f->event_tag_hash = hash_fnv1a64_string_view(string_view_from_parts(f->event_tag, (size_t)ev_len));
                f->has_event = true;
            } else {
                f->event_tag[ANIM_INDEX_ZERO] = ASSET_CHAR_NULL_TERMINATOR;
                f->event_tag_hash = ANIM_INDEX_ZERO;
                f->has_event = false;
            }
        }
    } else {
        clip->frames = NULL;
    }

    *out_asset_data = clip;
    return ENGINE_RESULT_OK;
}

EngineResult loader_animation_clip_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetAnimationClip *clip = (AssetAnimationClip *)asset_data;
    size_t alloc_bytes = sizeof(AssetAnimationClip) + ((size_t)clip->frame_count * sizeof(AnimationFrame));
    return allocator_free(allocator, asset_data, alloc_bytes);
}

bool loader_animation_clip_can_hot_reload(void)
{
    return true;
}

ENGINE_NODISCARD EngineResult asset_animation_clip_get_frame(
    const AssetAnimationClip *clip,
    uint32_t frame_index,
    const AnimationFrame **out_frame)
{
    if (clip == NULL || out_frame == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (frame_index >= clip->frame_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_frame = &clip->frames[frame_index];
    return ENGINE_RESULT_OK;
}
