#ifndef RENDERER_PASSES_2D_SPRITE_ANIMATOR_H
#define RENDERER_PASSES_2D_SPRITE_ANIMATOR_H

#include "assets/loader_animation_clip.h"
#include "assets/loader_sprite_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "renderer/passes_2d/sprite_animator_defs.h"
#include "renderer/passes_2d/sprite_component.h"

typedef struct SpriteAnimatorComponent {
    SpriteAnimationState states[SPRITE_ANIM_MAX_STATES];
    uint32_t state_count;
    uint32_t active_state_idx;
    const AssetAnimationClip *active_clip;
    float current_time;
    uint32_t current_frame;
    float playback_speed;
    bool is_playing;
    bool is_paused;
    bool loop;
    SpriteAnimationEvent pending_events[SPRITE_ANIM_MAX_EVENTS];
    uint32_t pending_event_count;
} SpriteAnimatorComponent;

ENGINE_NODISCARD EngineResult sprite_animator_init(
    SpriteAnimatorComponent *animator);

ENGINE_NODISCARD EngineResult sprite_animator_add_state(
    SpriteAnimatorComponent *animator,
    StringView state_name,
    const AssetAnimationClip *clip,
    float speed);

ENGINE_NODISCARD EngineResult sprite_animator_transition_to(
    SpriteAnimatorComponent *animator,
    StringView state_name,
    bool loop);

ENGINE_NODISCARD EngineResult sprite_animator_play_clip(
    SpriteAnimatorComponent *animator,
    const AssetAnimationClip *clip,
    bool loop);

void sprite_animator_pause(SpriteAnimatorComponent *animator);

void sprite_animator_resume(SpriteAnimatorComponent *animator);

void sprite_animator_stop(SpriteAnimatorComponent *animator);

ENGINE_NODISCARD EngineResult sprite_animator_step(
    SpriteAnimatorComponent *animator,
    float delta_time,
    const AssetSpriteAtlas *atlas,
    Sprite2DComponent *inout_sprite);

ENGINE_NODISCARD EngineResult sprite_animator_pop_event(
    SpriteAnimatorComponent *animator,
    SpriteAnimationEvent *out_event);

bool sprite_animator_has_events(const SpriteAnimatorComponent *animator);

#endif
