#ifndef ANIMATION_CLIP_EVENTS_H
#define ANIMATION_CLIP_EVENTS_H

#include <stdbool.h>
#include <stdint.h>
#include "animation/clip_events_defs.h"
#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

ENGINE_NODISCARD EngineResult clip_events_collect(
    const AssetSkeletalClip *clip, float prev_time, float curr_time, bool looped, ClipEventBuffer *out_events);

#endif
