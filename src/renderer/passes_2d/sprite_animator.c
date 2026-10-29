#include "renderer/passes_2d/sprite_animator.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult sprite_animator_init(
    SpriteAnimatorComponent *animator)
{
    if (animator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(animator, (int)SPRITE_ANIM_U32_ZERO, sizeof(SpriteAnimatorComponent));
    animator->active_state_idx = SPRITE_ANIM_INVALID_STATE;
    animator->playback_speed = SPRITE_ANIM_DEFAULT_SPEED;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_animator_add_state(
    SpriteAnimatorComponent *animator,
    StringView state_name,
    const AssetAnimationClip *clip,
    float speed)
{
    if (animator == NULL || clip == NULL || string_view_is_empty(state_name) ||
        state_name.length_bytes >= ANIM_MAX_NAME_LEN || speed <= SPRITE_ANIM_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (animator->state_count >= SPRITE_ANIM_MAX_STATES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = animator->state_count++;
    SpriteAnimationState *st = &animator->states[idx];
    memcpy(st->name, state_name.bytes, state_name.length_bytes);
    st->name[state_name.length_bytes] = ASSET_CHAR_NULL_TERMINATOR;
    st->name_hash = hash_fnv1a64_string_view(state_name);
    st->clip = clip;
    st->playback_speed = speed;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_animator_play_clip(
    SpriteAnimatorComponent *animator,
    const AssetAnimationClip *clip,
    bool loop)
{
    if (animator == NULL || clip == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    animator->active_clip = clip;
    animator->current_time = SPRITE_ANIM_FLOAT_ZERO;
    animator->current_frame = SPRITE_ANIM_U32_ZERO;
    animator->loop = loop;
    animator->is_playing = true;
    animator->is_paused = false;
    animator->pending_event_count = SPRITE_ANIM_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_animator_transition_to(
    SpriteAnimatorComponent *animator,
    StringView state_name,
    bool loop)
{
    if (animator == NULL || string_view_is_empty(state_name)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint64_t target_hash = hash_fnv1a64_string_view(state_name);
    for (uint32_t i = SPRITE_ANIM_U32_ZERO; i < animator->state_count; ++i) {
        if (animator->states[i].name_hash == target_hash) {
            animator->active_state_idx = i;
            animator->playback_speed = animator->states[i].playback_speed;
            return sprite_animator_play_clip(animator, animator->states[i].clip, loop);
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

void sprite_animator_pause(SpriteAnimatorComponent *animator)
{
    if (animator != NULL) animator->is_paused = true;
}

void sprite_animator_resume(SpriteAnimatorComponent *animator)
{
    if (animator != NULL) animator->is_paused = false;
}

void sprite_animator_stop(SpriteAnimatorComponent *animator)
{
    if (animator == NULL) return;
    animator->is_playing = false;
    animator->is_paused = false;
    animator->current_time = SPRITE_ANIM_FLOAT_ZERO;
    animator->current_frame = SPRITE_ANIM_U32_ZERO;
}

static void sprite_animator_push_event(
    SpriteAnimatorComponent *animator,
    const AnimationFrame *frame,
    uint32_t frame_idx)
{
    if (!frame->has_event || animator->pending_event_count >= SPRITE_ANIM_MAX_EVENTS) {
        return;
    }
    SpriteAnimationEvent *ev = &animator->pending_events[animator->pending_event_count++];
    ev->event_tag_hash = frame->event_tag_hash;
    ev->frame_index = frame_idx;
    memcpy(ev->event_tag, frame->event_tag, sizeof(ev->event_tag));
}

ENGINE_NODISCARD EngineResult sprite_animator_step(
    SpriteAnimatorComponent *animator,
    float delta_time,
    const AssetSpriteAtlas *atlas,
    Sprite2DComponent *inout_sprite)
{
    if (animator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!animator->is_playing || animator->is_paused || animator->active_clip == NULL) {
        return ENGINE_RESULT_OK;
    }

    const AssetAnimationClip *clip = animator->active_clip;
    if (clip->frame_count == SPRITE_ANIM_U32_ZERO || clip->total_duration_seconds <= SPRITE_ANIM_FLOAT_ZERO) {
        return ENGINE_RESULT_OK;
    }

    animator->current_time += delta_time * animator->playback_speed;
    if (animator->current_time >= clip->total_duration_seconds) {
        if (animator->loop) {
            while (animator->current_time >= clip->total_duration_seconds) {
                animator->current_time -= clip->total_duration_seconds;
            }
        } else {
            animator->current_time = clip->total_duration_seconds;
            animator->is_playing = false;
        }
    }

    float acc = SPRITE_ANIM_FLOAT_ZERO;
    uint32_t target_frame = SPRITE_ANIM_U32_ZERO;
    for (uint32_t i = SPRITE_ANIM_U32_ZERO; i < clip->frame_count; ++i) {
        acc += clip->frames[i].duration_seconds;
        if (animator->current_time < acc || i == (clip->frame_count - SPRITE_ANIM_U32_ONE)) {
            target_frame = i;
            break;
        }
    }

    if (target_frame != animator->current_frame) {
        const AnimationFrame *f = &clip->frames[target_frame];
        sprite_animator_push_event(animator, f, target_frame);
        animator->current_frame = target_frame;

        if (atlas != NULL && inout_sprite != NULL) {
            uint32_t reg_idx = f->atlas_region_index;
            if (reg_idx < atlas->region_count) {
                const SpriteAtlasRegion *r = &atlas->regions[reg_idx];
                engine_result_ignore(sprite_component_set_region(inout_sprite, r->u_min, r->v_min, r->u_max, r->v_max));
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_animator_pop_event(
    SpriteAnimatorComponent *animator,
    SpriteAnimationEvent *out_event)
{
    if (animator == NULL || out_event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (animator->pending_event_count == SPRITE_ANIM_U32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_event = animator->pending_events[SPRITE_ANIM_U32_ZERO];
    for (uint32_t i = SPRITE_ANIM_U32_ONE; i < animator->pending_event_count; ++i) {
        animator->pending_events[i - SPRITE_ANIM_U32_ONE] = animator->pending_events[i];
    }
    animator->pending_event_count -= SPRITE_ANIM_U32_ONE;
    return ENGINE_RESULT_OK;
}

bool sprite_animator_has_events(const SpriteAnimatorComponent *animator)
{
    return animator != NULL && animator->pending_event_count > SPRITE_ANIM_U32_ZERO;
}
