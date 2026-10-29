#include "test_suites_game.h"
#include "game/test_dungeon_enemy.h"
#include "game/test_dungeon_font.h"
#include "game/test_dungeon_game.h"
#include "game/test_dungeon_gen.h"
#include "game/test_dungeon_inventory.h"
#include "game/test_dungeon_matrix.h"
#include "game/test_dungeon_menu.h"
#include "game/test_dungeon_minimap.h"
#include "game/test_dungeon_player.h"
#include "game/test_dungeon_renderer.h"
#include "game/test_dungeon_sprite.h"
#include "game/test_dungeon_tile.h"
#include "game/test_dungeon_ui.h"
#include "game/test_dungeon_view.h"
#include "game/test_dungeon_weapon.h"

void test_suites_game_register(TestRunner *runner)
{
    test_dungeon_tile_register_suite(runner);
    test_dungeon_matrix_register_suite(runner);
    test_dungeon_gen_register_suite(runner);
    test_dungeon_weapon_register_suite(runner);
    test_dungeon_inventory_register_suite(runner);
    test_dungeon_enemy_register_suite(runner);
    test_dungeon_player_register_suite(runner);
    test_dungeon_minimap_register_suite(runner);
    test_dungeon_game_register_suite(runner);
    test_dungeon_renderer_register_suite(runner);
    test_dungeon_font_register_suite(runner);
    test_dungeon_sprite_register_suite(runner);
    test_dungeon_menu_register_suite(runner);
    test_dungeon_ui_register_suite(runner);
    test_dungeon_view_register_suite(runner);
}
