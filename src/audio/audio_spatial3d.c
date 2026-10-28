#include "audio/audio_spatial3d.h"
#include <math.h>
#include "audio/audio_defs.h"

AudioSpatialListener audio_spatial_listener_default(void)
{
    AudioSpatialListener l = {0};
    l.pos_x = AUDIO_DEFAULT_POS_X;
    l.pos_y = AUDIO_DEFAULT_POS_Y;
    l.pos_z = AUDIO_DEFAULT_POS_Z;
    l.forward_x = AUDIO_DEFAULT_FORWARD_X;
    l.forward_y = AUDIO_DEFAULT_FORWARD_Y;
    l.forward_z = AUDIO_DEFAULT_FORWARD_Z;
    l.up_x = AUDIO_DEFAULT_UP_X;
    l.up_y = AUDIO_DEFAULT_UP_Y;
    l.up_z = AUDIO_DEFAULT_UP_Z;
    return l;
}

AudioSpatialEmitter audio_spatial_emitter_default(void)
{
    AudioSpatialEmitter e = {0};
    e.pos_x = AUDIO_DEFAULT_POS_X;
    e.pos_y = AUDIO_DEFAULT_POS_Y;
    e.pos_z = AUDIO_DEFAULT_POS_Z;
    e.min_distance = AUDIO_DEFAULT_MIN_DISTANCE;
    e.max_distance = AUDIO_DEFAULT_MAX_DISTANCE;
    e.rolloff = AUDIO_DEFAULT_ROLLOFF;
    e.model = AUDIO_ATTENUATION_LINEAR;
    return e;
}

static float calculate_attenuation(float dist, const AudioSpatialEmitter *emitter)
{
    if (dist <= emitter->min_distance) {
        return AUDIO_VOLUME_MAX;
    }
    if (dist >= emitter->max_distance) {
        return AUDIO_VOLUME_MIN;
    }
    if (emitter->model == AUDIO_ATTENUATION_LINEAR) {
        return (emitter->max_distance - dist) / (emitter->max_distance - emitter->min_distance);
    }
    if (emitter->model == AUDIO_ATTENUATION_INVERSE) {
        return emitter->min_distance / (emitter->min_distance + emitter->rolloff * (dist - emitter->min_distance));
    }
    if (emitter->model == AUDIO_ATTENUATION_EXPONENTIAL) {
        float ratio = dist / emitter->min_distance;
        return powf(ratio, -emitter->rolloff);
    }
    return AUDIO_VOLUME_MAX;
}

void audio_spatial_calculate(
    const AudioSpatialListener *listener,
    const AudioSpatialEmitter *emitter,
    float *out_attenuation,
    float *out_pan)
{
    if (out_attenuation != NULL) { *out_attenuation = AUDIO_VOLUME_MAX; }
    if (out_pan != NULL) { *out_pan = AUDIO_PAN_CENTER; }
    if (listener == NULL || emitter == NULL || out_attenuation == NULL || out_pan == NULL) {
        return;
    }
    float dx = emitter->pos_x - listener->pos_x;
    float dy = emitter->pos_y - listener->pos_y;
    float dz = emitter->pos_z - listener->pos_z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);

    *out_attenuation = calculate_attenuation(dist, emitter);

    if (dist > AUDIO_EPSILON) {
        float rx = listener->up_y * listener->forward_z - listener->up_z * listener->forward_y;
        float ry = listener->up_z * listener->forward_x - listener->up_x * listener->forward_z;
        float rz = listener->up_x * listener->forward_y - listener->up_y * listener->forward_x;
        float r_len = sqrtf(rx * rx + ry * ry + rz * rz);
        if (r_len > AUDIO_EPSILON) {
            rx /= r_len;
            ry /= r_len;
            rz /= r_len;
        }
        float pan = (dx / dist) * rx + (dy / dist) * ry + (dz / dist) * rz;
        if (pan < AUDIO_PAN_LEFT) { pan = AUDIO_PAN_LEFT; }
        if (pan > AUDIO_PAN_RIGHT) { pan = AUDIO_PAN_RIGHT; }
        *out_pan = pan;
    } else {
        *out_pan = AUDIO_PAN_CENTER;
    }
}
