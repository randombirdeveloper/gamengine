#ifndef ASSETS_LOADER_ANIMATION_CLIP_DEFS_H
#define ASSETS_LOADER_ANIMATION_CLIP_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ANIM_HEADER_MAGIC 0x4D494E41U
#define ANIM_VERSION_1 1U
#define ANIM_MAX_NAME_LEN 64U
#define ANIM_MAX_EVENT_NAME 32U
#define ANIM_MAX_FRAMES 64U

#define ANIM_HEADER_SIZE 84U
#define ANIM_FRAME_RECORD_SIZE 44U

#define ANIM_OFFSET_MAGIC 0U
#define ANIM_OFFSET_VERSION 4U
#define ANIM_OFFSET_NAME_LEN 8U
#define ANIM_OFFSET_NAME 12U
#define ANIM_OFFSET_FRAME_COUNT 76U
#define ANIM_OFFSET_LOOPS 80U

#define ANIM_FRAME_OFFSET_REGION 0U
#define ANIM_FRAME_OFFSET_DURATION 4U
#define ANIM_FRAME_OFFSET_EVENT_LEN 8U
#define ANIM_FRAME_OFFSET_EVENT_TAG 12U

#define ANIM_ALIGN_DEFAULT 16U
#define ANIM_INDEX_ZERO 0U
#define ANIM_BYTE_OFFSET_1 1U
#define ANIM_BYTE_OFFSET_2 2U
#define ANIM_BYTE_OFFSET_3 3U
#define ANIM_SHIFT_8 8U
#define ANIM_SHIFT_16 16U
#define ANIM_SHIFT_24 24U
#define ANIM_FLOAT_ZERO 0.0f
#define ANIM_SIZE_ZERO ((size_t)0U)

typedef struct AnimationFrame {
    uint32_t atlas_region_index;
    float duration_seconds;
    char event_tag[ANIM_MAX_EVENT_NAME];
    uint64_t event_tag_hash;
    bool has_event;
} AnimationFrame;

typedef struct AssetAnimationClip {
    char name[ANIM_MAX_NAME_LEN];
    uint64_t name_hash;
    float total_duration_seconds;
    uint32_t frame_count;
    bool loops;
    AnimationFrame *frames;
} AssetAnimationClip;

#endif
