#ifndef RENDERER_PASSES_2D_SPRITE_ANIMATOR_DEFS_H
#define RENDERER_PASSES_2D_SPRITE_ANIMATOR_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "assets/loader_animation_clip_defs.h"

#define SPRITE_ANIM_MAX_STATES 16U
#define SPRITE_ANIM_MAX_EVENTS 8U
#define SPRITE_ANIM_DEFAULT_SPEED 1.0f
#define SPRITE_ANIM_INVALID_STATE 0xFFFFFFFFU

#define SPRITE_ANIM_U32_ZERO 0U
#define SPRITE_ANIM_U32_ONE 1U
#define SPRITE_ANIM_FLOAT_ZERO 0.0f
#define SPRITE_ANIM_FLOAT_ONE 1.0f

typedef struct SpriteAnimationEvent {
    uint64_t event_tag_hash;
    char event_tag[ANIM_MAX_EVENT_NAME];
    uint32_t frame_index;
} SpriteAnimationEvent;

typedef struct SpriteAnimationState {
    char name[ANIM_MAX_NAME_LEN];
    uint64_t name_hash;
    const AssetAnimationClip *clip;
    float playback_speed;
} SpriteAnimationState;

#endif
