#ifndef AUDIO_AUDIO_CLIP_CONVERT_H
#define AUDIO_AUDIO_CLIP_CONVERT_H

#include <stdint.h>

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct AudioClipSource {
    const float *samples;
    size_t sample_count;
    uint32_t channels;
    uint32_t sample_rate_hz;
} AudioClipSource;

typedef struct AudioMonoClip {
    float *samples;
    size_t sample_count;
    uint32_t sample_rate_hz;
} AudioMonoClip;

ENGINE_NODISCARD EngineResult audio_clip_convert_create(Allocator *allocator, const AudioClipSource *source,
    uint32_t target_rate_hz, AudioMonoClip *out_clip);
void audio_clip_convert_destroy(Allocator *allocator, AudioMonoClip *clip);

#endif
