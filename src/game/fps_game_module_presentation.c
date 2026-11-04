#include "game/fps_game_module_presentation.h"
#include <math.h>
#include "game/fps_game_module_types.h"
#include "game/fps_audio_playback.h"

EngineResult fps_game_module_dispatch_feedback(FpsGameModule *module)
{
    if (module == NULL || module->game == NULL || module->feedback == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t consumer = U32_ZERO; consumer < FPS_FEEDBACK_CONSUMER_COUNT; consumer += U32_ONE) {
        bool available = true;
        while (available) {
            FpsFeedbackEvent event = {0};
            EngineResult status = fps_feedback_next(module->feedback, (FpsFeedbackConsumer)consumer, &event, &available);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (!available) { break; }
            if (consumer == FPS_FEEDBACK_CONSUMER_AUDIO && event.kind == FPS_FEEDBACK_AUDIO) {
                status = fps_game_module_play_audio(module, event.audio_event);
                if (status != ENGINE_RESULT_OK) { return status; }
            } else if (consumer == FPS_FEEDBACK_CONSUMER_VFX && module->gpu_view != NULL) {
                status = fps_gpu_view_consume_feedback_event(module->gpu_view, &event, &module->game->hospital);
                if (status != ENGINE_RESULT_OK) { return status; }
            } else if (consumer == FPS_FEEDBACK_CONSUMER_HUD && module->gpu_view != NULL) {
                status = fps_gpu_view_consume_hud_event(module->gpu_view, &event);
                if (status != ENGINE_RESULT_OK) { return status; }
            }
            module->feedback_consumed[consumer] = event.sequence;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_module_update_terminal(FpsGameModule *module, float delta_time)
{
    if (module == NULL || module->game == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!module->game->is_paused && !module->game->is_victory && !module->game->is_game_over) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    if (module->game->is_paused) { return ENGINE_RESULT_OK; }
    FpsGameInput input = {0};
    input.switch_slot = module->game->weapons.active_slot;
    EngineResult status = fps_render_snapshot_capture(module->game, &module->previous_snapshot);
    if (status == ENGINE_RESULT_OK) { status = fps_game_update(module->game, &input, delta_time, NULL); }
    if (status == ENGINE_RESULT_OK) { status = fps_render_snapshot_capture(module->game, &module->current_snapshot); }
    if (status == ENGINE_RESULT_OK && module->view != NULL) { status = fps_view_update(module->view, &module->current_snapshot, delta_time); }
    if (status == ENGINE_RESULT_OK && module->gpu_view != NULL) { status = fps_gpu_view_update_effects(module->gpu_view, delta_time, &module->game->hospital); }
    if (status == ENGINE_RESULT_OK) { module->has_previous_state = true; }
    return status;
}
