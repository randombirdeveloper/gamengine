#ifndef GAME_DUNGEON_MENU_H
#define GAME_DUNGEON_MENU_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_menu_defs.h"
#include "memory/allocator.h"

typedef struct DungeonMenu DungeonMenu;

ENGINE_NODISCARD EngineResult dungeon_menu_create(
    Allocator *allocator,
    DungeonMenu **out_menu);

ENGINE_NODISCARD EngineResult dungeon_menu_destroy(
    DungeonMenu *menu);

void dungeon_menu_toggle(
    DungeonMenu *menu);

void dungeon_menu_open(
    DungeonMenu *menu);

void dungeon_menu_close(
    DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_open(
    const DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_quit_requested(
    const DungeonMenu *menu);

void dungeon_menu_clear_quit_requested(
    DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_restart_requested(
    const DungeonMenu *menu);

void dungeon_menu_clear_restart_requested(
    DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_scanlines_enabled(
    const DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_glow_boost_enabled(
    const DungeonMenu *menu);

ENGINE_NODISCARD bool dungeon_menu_is_brightness_high(
    const DungeonMenu *menu);

void dungeon_menu_handle_key_down(
    DungeonMenu *menu,
    uint32_t scancode);

void dungeon_menu_render(
    const DungeonMenu *menu,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height);

void dungeon_menu_apply_crt(
    const DungeonMenu *menu,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height);

#endif
