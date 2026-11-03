#include "animation/clip_events.h"
#include <math.h>
#include <string.h>
#include "animation/animation_defs.h"
#include "core/core_defs.h"

EngineResult clip_events_collect(
    const AssetSkeletalClip *clip, float prev_time, float curr_time, bool looped, ClipEventBuffer *out_events)
{
    if (clip == NULL || out_events == NULL || !isfinite(prev_time) || !isfinite(curr_time)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_events->count = COUNT_ZERO;
    if (clip->marker_count == COUNT_ZERO || clip->markers == NULL) {
        return ENGINE_RESULT_OK;
    }
    for (uint32_t i = U32_ZERO; i < clip->marker_count; i += U32_ONE) {
        float mt = clip->markers[i].time_seconds;
        bool triggered = false;
        if (!looped) {
            if (mt > prev_time && mt <= curr_time) {
                triggered = true;
            }
        } else {
            if ((mt > prev_time && mt <= clip->duration_seconds) ||
                (mt >= ANIMATION_TIME_ZERO && mt <= curr_time)) {
                triggered = true;
            }
        }
        if (triggered && out_events->count < ANIMATION_MAX_ACTIVE_MARKERS) {
            uint32_t idx = out_events->count;
            out_events->markers[idx].event_id = clip->markers[i].event_id;
            out_events->markers[idx].time_seconds = mt;
            memcpy(out_events->markers[idx].name, clip->markers[i].name, SKELETON_MAX_NAME_BYTES);
            out_events->markers[idx].name[SKELETON_MAX_NAME_BYTES - U32_ONE] = CHAR_NULL_TERMINATOR;
            out_events->count += U32_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}
