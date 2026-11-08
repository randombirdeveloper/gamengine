#ifndef GAME_FPS_NOISE_FIELD_DEFS_H
#define GAME_FPS_NOISE_FIELD_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_weapon_defs.h"
#include "math/vec3.h"

#define FPS_NOISE_FRENZY_THRESHOLD 60.0f
#define FPS_NOISE_MAX_ACCUMULATION 150.0f
#define FPS_NOISE_DECAY_RATE_PER_SEC 20.0f
#define FPS_NOISE_FRENZY_DURATION_SEC 5.0f

#define FPS_NOISE_SHOT_KNIFE 0.0f
#define FPS_NOISE_SHOT_GLOCK 28.0f
#define FPS_NOISE_SHOT_P90 42.0f
#define FPS_NOISE_SHOT_AK47 65.0f
#define FPS_NOISE_SHOT_SHOTGUN 85.0f
#define FPS_NOISE_SHOT_SNIPER 95.0f

#define FPS_NOISE_FRENZY_SPEED_BONUS 1.50f
#define FPS_NOISE_FRENZY_DAMAGE_BONUS 1.40f

#define FPS_NOISE_RAPID_INTERVAL 0.45f
#define FPS_NOISE_REQUIRED_SHOTS 3U

#define FPS_NOISE_F32_ZERO 0.0f
#define FPS_NOISE_F32_ONE 1.0f

typedef struct FpsNoiseField {
    float accumulated_noise;
    Vec3 last_noise_origin;
    bool is_frenzy;
    float frenzy_timer;
    uint32_t rapid_shot_counter;
    float seconds_since_shot;
    float shot_interval_seconds;
    uint32_t required_shots;
} FpsNoiseField;

#endif
