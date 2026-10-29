#ifndef ASSETS_LOADER_ANIMATION_CLIP_H
#define ASSETS_LOADER_ANIMATION_CLIP_H

#include "assets/asset_defs.h"
#include "assets/loader_animation_clip_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_animation_clip_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_animation_clip_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

ENGINE_NODISCARD EngineResult loader_animation_clip_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_animation_clip_can_hot_reload(void);

ENGINE_NODISCARD EngineResult asset_animation_clip_get_frame(
    const AssetAnimationClip *clip,
    uint32_t frame_index,
    const AnimationFrame **out_frame);

#endif
