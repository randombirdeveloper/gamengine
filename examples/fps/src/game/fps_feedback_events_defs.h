#ifndef GAME_FPS_FEEDBACK_EVENTS_DEFS_H
#define GAME_FPS_FEEDBACK_EVENTS_DEFS_H

#include "game/fps_defs.h"
#include "game/fps_weapon_settings_defs.h"

#define FPS_FEEDBACK_BASE_EVENTS (16U)
#define FPS_FEEDBACK_MIN_TICK_EVENTS (FPS_MONSTER_MAX_COUNT * FPS_U32_THREE + FPS_WEAPON_MAX_PELLETS * FPS_U32_THREE + FPS_FEEDBACK_BASE_EVENTS)
#define FPS_FEEDBACK_MAX_CAPACITY (1048576.0)
#define FPS_FEEDBACK_MAX_BUFFERED_TICKS (64.0)
#define FPS_FEEDBACK_SETTINGS_URI "@config://fps_effects.cfg"
#define FPS_FEEDBACK_CAPACITY_KEY "fps.feedback.capacity"
#define FPS_FEEDBACK_TICK_KEY "fps.feedback.per_tick"
#define FPS_FEEDBACK_BUFFERED_KEY "fps.feedback.buffered_ticks"

#endif
