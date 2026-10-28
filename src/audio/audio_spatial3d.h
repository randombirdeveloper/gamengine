#ifndef AUDIO_AUDIO_SPATIAL3D_H
#define AUDIO_AUDIO_SPATIAL3D_H

#include "audio/audio_defs.h"

typedef struct AudioSpatialListener {
    float pos_x;
    float pos_y;
    float pos_z;
    float forward_x;
    float forward_y;
    float forward_z;
    float up_x;
    float up_y;
    float up_z;
} AudioSpatialListener;

typedef struct AudioSpatialEmitter {
    float pos_x;
    float pos_y;
    float pos_z;
    float min_distance;
    float max_distance;
    float rolloff;
    AudioAttenuationModel model;
} AudioSpatialEmitter;

AudioSpatialListener audio_spatial_listener_default(void);

AudioSpatialEmitter audio_spatial_emitter_default(void);

void audio_spatial_calculate(
    const AudioSpatialListener *listener,
    const AudioSpatialEmitter *emitter,
    float *out_attenuation,
    float *out_pan);

#endif
