#ifndef GAME_FPS_SAVE_SLOT_STATE_H
#define GAME_FPS_SAVE_SLOT_STATE_H
#include "game/fps_save_slots.h"
ENGINE_NODISCARD EngineResult fps_save_slot_state_capture(const FpsGame *game, FpsSaveSlotPayload *payload);
ENGINE_NODISCARD EngineResult fps_save_slot_state_restore(FpsGame *game, const FpsSaveSlotPayload *payload);
#endif
