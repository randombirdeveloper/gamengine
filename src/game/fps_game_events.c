#include "game/fps_game_events.h"
#include "game/fps_game_module_types.h"
#include "platform/platform_defs.h"
void fps_game_module_handle_key_down(FpsGameModule *mod, uint32_t scancode)
{
    if (mod == NULL || mod->game == NULL) {
        return;
    }
    if (scancode == PLATFORM_SCANCODE_ESCAPE) {
        mod->game->is_paused = !mod->game->is_paused;
        return;
    }
    if (scancode == PLATFORM_SCANCODE_F10 && mod->i18n != NULL) {
        bool turkish = string_view_equals(i18n_active_locale_tag(mod->i18n), string_view_from_cstr(FPS_HUD_LOCALE_TR));
        EngineResult status = i18n_set_active_locale(mod->i18n, string_view_from_cstr(turkish ? FPS_HUD_LOCALE_EN : FPS_HUD_LOCALE_TR));
        if (status == ENGINE_RESULT_OK) { engine_result_ignore(fps_hud_texts_refresh(mod->i18n, &mod->hud_texts)); }
        return;
    }
    if (scancode == PLATFORM_SCANCODE_R && (mod->game->is_game_over || mod->game->is_paused || mod->game->is_victory)) {
        engine_result_ignore(fps_game_restart(mod->game));
        mod->has_previous_state = false;
        return;
    }
    if (mod->game->is_game_over || mod->game->is_paused || mod->game->is_victory) { return; }
    if (scancode == PLATFORM_SCANCODE_C || scancode == PLATFORM_SCANCODE_Z) {
        uint32_t s = (scancode == PLATFORM_SCANCODE_C) ? ((mod->game->player.stance == FPS_STANCE_CROUCH) ? FPS_STANCE_STAND : FPS_STANCE_CROUCH) : ((mod->game->player.stance == FPS_STANCE_PRONE) ? FPS_STANCE_STAND : FPS_STANCE_PRONE);
        uint32_t ev = FPS_AUDIO_EVENT_NONE;
        if (fps_player_set_stance(&mod->game->player, s, &ev) == ENGINE_RESULT_OK) {
            fps_game_module_play_audio(mod, ev);
        }
        return;
    }
    if (scancode >= PLATFORM_SCANCODE_1 && scancode <= PLATFORM_SCANCODE_5) {
        uint32_t slot = (uint32_t)(scancode - PLATFORM_SCANCODE_1);
        uint32_t ev = FPS_AUDIO_EVENT_NONE;
        if (fps_weapon_switch_slot(&mod->game->weapons, slot, &ev) == ENGINE_RESULT_OK) {
            fps_game_module_play_audio(mod, ev);
        }
        return;
    }
    if (scancode == PLATFORM_SCANCODE_E) {
        float min_dist_sq = FPS_DOOR_INTERACT_DIST_SQ;
        int32_t best_door = FPS_TARGET_INDEX_NONE;
        for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
            float dx = mod->game->player.position.x - mod->game->hospital.doors[d].position.x;
            float dz = mod->game->player.position.z - mod->game->hospital.doors[d].position.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < min_dist_sq) {
                min_dist_sq = d2;
                best_door = (int32_t)d;
            }
        }
        if (best_door != FPS_TARGET_INDEX_NONE) {
            uint32_t ev = FPS_AUDIO_EVENT_NONE;
            if (fps_hospital_toggle_door(&mod->game->hospital, (uint32_t)best_door, &ev) == ENGINE_RESULT_OK) {
                fps_game_module_play_audio(mod, ev);
            }
        }
    }
}
