#ifndef GAME_FPS_TUTORIAL_DEFS_H
#define GAME_FPS_TUTORIAL_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define FPS_TUTORIAL_FACT_MOVEMENT (1u << 0)
#define FPS_TUTORIAL_FACT_INTERACT (1u << 1)
#define FPS_TUTORIAL_FACT_PICKUP_WEAPON (1u << 2)
#define FPS_TUTORIAL_FACT_RELOAD (1u << 3)
#define FPS_TUTORIAL_FACT_FLASH (1u << 4)
#define FPS_TUTORIAL_FACT_GRENADE (1u << 5)
#define FPS_TUTORIAL_FACT_CUBE_THROW (1u << 6)
#define FPS_TUTORIAL_FACT_CHECKPOINT (1u << 7)

#define FPS_TUTORIAL_MAX_PROMPT_LEN 64u

#define FPS_TUTORIAL_U32_ZERO 0u
#define FPS_TUTORIAL_U32_ONE 1u
#define FPS_TUTORIAL_SZ_ZERO ((size_t)0u)
#define FPS_TUTORIAL_SZ_ONE ((size_t)1u)
#define FPS_TUTORIAL_CHAR_NULL '\0'

#define FPS_TUTORIAL_FMT_MOVE "fps.tutorial.move"
#define FPS_TUTORIAL_FMT_INTERACT "fps.tutorial.interact"
#define FPS_TUTORIAL_FMT_PICKUP "fps.tutorial.pickup"
#define FPS_TUTORIAL_FMT_RELOAD "fps.tutorial.reload"
#define FPS_TUTORIAL_FMT_FLASH "fps.tutorial.flash"
#define FPS_TUTORIAL_FMT_GRENADE "fps.tutorial.grenade"
#define FPS_TUTORIAL_FMT_THROW "fps.tutorial.throw"
#define FPS_TUTORIAL_FMT_CHECKPOINT "fps.tutorial.checkpoint"

#endif
