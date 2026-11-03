#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "game/fps_game_module_types.h"

EngineResult fixture_fps_game_create(Allocator *allocator, FpsGame **out_game)
{
    const FpsWeaponSettings settings = FIXTURE_FPS_SETTINGS;
    return fps_game_create(allocator, &settings, out_game);
}

EngineResult fixture_fps_weapon_init(FpsWeaponInventory *inventory)
{
    const FpsWeaponSettings settings = FIXTURE_FPS_SETTINGS;
    return fps_weapon_inventory_init(inventory, &settings);
}

EngineResult fixture_fps_module_create(Allocator *allocator, PlatformWindow *window, InputManager *input, FpsGameModule **out_module)
{
    EngineResult status = fps_game_module_create(allocator, window, input, out_module);
    if (status == ENGINE_RESULT_OK) {
        const FpsWeaponSettings settings = FIXTURE_FPS_SETTINGS;
        (*out_module)->feedback_config = (FpsFeedbackConfig)FIXTURE_FPS_FEEDBACK_CONFIG;
        status = fps_game_module_set_weapon_settings(*out_module, &settings);
    }
    return status;
}
