#ifndef GAME_DUNGEON_TILE_H
#define GAME_DUNGEON_TILE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/string_view.h"
#include "math/vec4.h"

ENGINE_NODISCARD bool dungeon_tile_is_solid(uint32_t tile_type);

ENGINE_NODISCARD bool dungeon_tile_is_walkable(uint32_t tile_type);

ENGINE_NODISCARD Vec4 dungeon_tile_get_color(uint32_t tile_type);

ENGINE_NODISCARD StringView dungeon_tile_get_name(uint32_t tile_type);

#endif
