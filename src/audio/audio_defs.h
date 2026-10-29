#ifndef AUDIO_AUDIO_DEFS_H
#define AUDIO_AUDIO_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define AUDIO_SAMPLE_RATE_DEFAULT ((uint32_t)48000U)
#define AUDIO_CHANNELS_DEFAULT ((uint32_t)2U)
#define AUDIO_BUFFER_FRAMES_DEFAULT ((uint32_t)1024U)

#define AUDIO_VOLUME_MIN (0.0f)
#define AUDIO_VOLUME_MAX (1.0f)
#define AUDIO_PAN_LEFT (-1.0f)
#define AUDIO_PAN_CENTER (0.0f)
#define AUDIO_PAN_RIGHT (1.0f)
#define AUDIO_HALF_GAIN (0.5f)
#define AUDIO_CLIP_MIN (-1.0f)
#define AUDIO_CLIP_MAX (1.0f)

#define AUDIO_DEFAULT_POS_X (0.0f)
#define AUDIO_DEFAULT_POS_Y (0.0f)
#define AUDIO_DEFAULT_POS_Z (0.0f)
#define AUDIO_DEFAULT_FORWARD_X (0.0f)
#define AUDIO_DEFAULT_FORWARD_Y (0.0f)
#define AUDIO_DEFAULT_FORWARD_Z (1.0f)
#define AUDIO_DEFAULT_UP_X (0.0f)
#define AUDIO_DEFAULT_UP_Y (1.0f)
#define AUDIO_DEFAULT_UP_Z (0.0f)

#define AUDIO_DEFAULT_MIN_DISTANCE (1.0f)
#define AUDIO_DEFAULT_MAX_DISTANCE (50.0f)
#define AUDIO_DEFAULT_ROLLOFF (1.0f)
#define AUDIO_EPSILON (0.0001f)

#define AUDIO_MAX_VOICES ((size_t)32U)
#define AUDIO_MAX_BUSES ((size_t)8U)
#define AUDIO_MOCK_BUFFER_CAP_FRAMES ((size_t)8192U)
#define AUDIO_VOICE_RESOURCE_TYPE_ID ((uint16_t)1U)
#define AUDIO_QUEUED_FRAMES_LIMIT ((size_t)2048U)

typedef enum AudioBusId {
    AUDIO_BUS_MASTER = 0,
    AUDIO_BUS_MUSIC = 1,
    AUDIO_BUS_SFX = 2,
    AUDIO_BUS_UI = 3,
    AUDIO_BUS_VOICE = 4,
    AUDIO_BUS_COUNT = 5
} AudioBusId;

typedef enum AudioAttenuationModel {
    AUDIO_ATTENUATION_LINEAR = 0,
    AUDIO_ATTENUATION_INVERSE = 1,
    AUDIO_ATTENUATION_EXPONENTIAL = 2
} AudioAttenuationModel;

#endif
