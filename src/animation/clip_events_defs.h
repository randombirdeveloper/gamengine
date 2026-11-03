#ifndef ANIMATION_CLIP_EVENTS_DEFS_H
#define ANIMATION_CLIP_EVENTS_DEFS_H

#include "animation/animation_defs.h"
#include "assets/skeletal_types.h"

typedef struct TriggeredMarker {
    uint32_t event_id;
    float time_seconds;
    char name[SKELETON_MAX_NAME_BYTES];
} TriggeredMarker;

typedef struct ClipEventBuffer {
    TriggeredMarker markers[ANIMATION_MAX_ACTIVE_MARKERS];
    uint32_t count;
} ClipEventBuffer;

#endif
