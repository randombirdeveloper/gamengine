#ifndef TESTS_FIXTURES_FIXTURE_FPS_GAME_H
#define TESTS_FIXTURES_FIXTURE_FPS_GAME_H

#include "game/fps_game_module.h"

EngineResult fixture_fps_game_create(Allocator *allocator, FpsGame **out_game);
EngineResult fixture_fps_weapon_init(FpsWeaponInventory *inventory);
EngineResult fixture_fps_module_create(Allocator *allocator, PlatformWindow *window, InputManager *input, FpsGameModule **out_module);

#endif
