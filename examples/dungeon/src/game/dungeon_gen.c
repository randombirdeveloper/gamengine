#include "game/dungeon_gen.h"
#include <string.h>
#include "math/random_pcg.h"

DungeonGenConfig dungeon_gen_config_default(void)
{
    DungeonGenConfig config = {
        .seed = DUNGEON_GEN_DEFAULT_SEED,
        .sequence = DUNGEON_GEN_SEQUENCE_DEFAULT,
        .room_attempts = DUNGEON_GEN_ROOM_ATTEMPTS,
        .min_room_size = DUNGEON_GEN_ROOM_MIN_SIZE,
        .max_room_size = DUNGEON_GEN_ROOM_MAX_SIZE
    };
    return config;
}

static bool rooms_overlap(const DungeonRoom *first_room, const DungeonRoom *second_room)
{
    uint32_t first_right = first_room->x + first_room->width + DUNGEON_GEN_PADDING;
    uint32_t first_bottom = first_room->y + first_room->height + DUNGEON_GEN_PADDING;
    uint32_t second_right = second_room->x + second_room->width + DUNGEON_GEN_PADDING;
    uint32_t second_bottom = second_room->y + second_room->height + DUNGEON_GEN_PADDING;

    if (first_room->x >= second_right || second_room->x >= first_right) {
        return false;
    }
    if (first_room->y >= second_bottom || second_room->y >= first_bottom) {
        return false;
    }
    return true;
}

static void carve_room(DungeonMatrix *matrix, const DungeonRoom *room)
{
    for (uint32_t row = room->y; row < room->y + room->height; row += DUNGEON_U32_ONE) {
        for (uint32_t col = room->x; col < room->x + room->width; col += DUNGEON_U32_ONE) {
            engine_result_ignore(dungeon_matrix_set(matrix, col, row, DUNGEON_TILE_FLOOR));
        }
    }
}

static void carve_horizontal_corridor(DungeonMatrix *matrix, uint32_t start_col, uint32_t end_col, uint32_t row)
{
    uint32_t left_col = (start_col < end_col) ? start_col : end_col;
    uint32_t right_col = (start_col < end_col) ? end_col : start_col;
    for (uint32_t col = left_col; col <= right_col; col += DUNGEON_CORRIDOR_STEP) {
        engine_result_ignore(dungeon_matrix_set(matrix, col, row, DUNGEON_TILE_FLOOR));
        if (row + DUNGEON_U32_ONE < DUNGEON_GRID_HEIGHT - DUNGEON_GEN_PADDING) {
            engine_result_ignore(dungeon_matrix_set(matrix, col, row + DUNGEON_U32_ONE, DUNGEON_TILE_FLOOR));
        }
    }
}

static void carve_vertical_corridor(DungeonMatrix *matrix, uint32_t col, uint32_t start_row, uint32_t end_row)
{
    uint32_t top_row = (start_row < end_row) ? start_row : end_row;
    uint32_t bottom_row = (start_row < end_row) ? end_row : start_row;
    for (uint32_t row = top_row; row <= bottom_row; row += DUNGEON_CORRIDOR_STEP) {
        engine_result_ignore(dungeon_matrix_set(matrix, col, row, DUNGEON_TILE_FLOOR));
        if (col + DUNGEON_U32_ONE < DUNGEON_GRID_WIDTH - DUNGEON_GEN_PADDING) {
            engine_result_ignore(dungeon_matrix_set(matrix, col + DUNGEON_U32_ONE, row, DUNGEON_TILE_FLOOR));
        }
    }
}

static void connect_rooms(DungeonMatrix *matrix, const DungeonRoom *first_room, const DungeonRoom *second_room)
{
    carve_horizontal_corridor(matrix, first_room->center_x, second_room->center_x, first_room->center_y);
    carve_vertical_corridor(matrix, second_room->center_x, first_room->center_y, second_room->center_y);
}

static void place_room_features(DungeonMatrix *matrix, DungeonGenResult *out_result)
{
    uint32_t first_room_idx = DUNGEON_U32_ZERO;
    uint32_t last_room_idx = out_result->room_count - DUNGEON_U32_ONE;

    const DungeonRoom *spawn_room = &out_result->rooms[first_room_idx];
    out_result->spawn_tile_x = spawn_room->center_x;
    out_result->spawn_tile_y = spawn_room->center_y;
    engine_result_ignore(dungeon_matrix_set(matrix, spawn_room->center_x, spawn_room->center_y, DUNGEON_TILE_SPAWN));

    const DungeonRoom *boss_room = &out_result->rooms[last_room_idx];
    out_result->boss_tile_x = boss_room->center_x;
    out_result->boss_tile_y = boss_room->center_y;
    engine_result_ignore(dungeon_matrix_set(matrix, boss_room->center_x, boss_room->center_y, DUNGEON_TILE_BOSS_ROOM));
    uint32_t exit_col = (boss_room->center_x + DUNGEON_U32_ONE < boss_room->x + boss_room->width) ? (boss_room->center_x + DUNGEON_U32_ONE) : boss_room->x;
    engine_result_ignore(dungeon_matrix_set(matrix, exit_col, boss_room->center_y, DUNGEON_TILE_EXIT));

    out_result->chest_count = DUNGEON_U32_ZERO;
    for (uint32_t room_idx = DUNGEON_U32_ONE; room_idx < last_room_idx; room_idx += DUNGEON_U32_ONE) {
        const DungeonRoom *current_room = &out_result->rooms[room_idx];
        uint32_t chest_col = current_room->x + DUNGEON_U32_ONE;
        uint32_t chest_row = current_room->y + DUNGEON_U32_ONE;
        engine_result_ignore(dungeon_matrix_set(matrix, chest_col, chest_row, DUNGEON_TILE_CHEST));
        out_result->chest_count += DUNGEON_U32_ONE;
    }
}

EngineResult dungeon_gen_execute(
    DungeonMatrix *matrix,
    const DungeonGenConfig *config,
    DungeonGenResult *out_result)
{
    if (matrix == NULL || config == NULL || out_result == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_result, (int)DUNGEON_U32_ZERO, sizeof(DungeonGenResult));
    EngineResult status = dungeon_matrix_init(matrix, DUNGEON_TILE_WALL);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    Pcg32 rng;
    pcg32_init(&rng, config->seed, config->sequence);
    uint32_t size_span = (config->max_room_size > config->min_room_size) ? (config->max_room_size - config->min_room_size + DUNGEON_U32_ONE) : DUNGEON_U32_ONE;

    for (uint32_t attempt = DUNGEON_U32_ZERO; attempt < config->room_attempts; attempt += DUNGEON_U32_ONE) {
        if (out_result->room_count >= DUNGEON_GEN_MAX_ROOMS) {
            break;
        }
        uint32_t room_width = config->min_room_size + pcg32_next_u32_bounded(&rng, size_span);
        uint32_t room_height = config->min_room_size + pcg32_next_u32_bounded(&rng, size_span);
        uint32_t max_col = DUNGEON_GRID_WIDTH - room_width - DUNGEON_GEN_PADDING;
        uint32_t max_row = DUNGEON_GRID_HEIGHT - room_height - DUNGEON_GEN_PADDING;
        uint32_t room_col = DUNGEON_GEN_PADDING + pcg32_next_u32_bounded(&rng, max_col);
        uint32_t room_row = DUNGEON_GEN_PADDING + pcg32_next_u32_bounded(&rng, max_row);

        DungeonRoom candidate = {
            .x = room_col, .y = room_row, .width = room_width, .height = room_height,
            .center_x = room_col + (room_width / DUNGEON_U32_TWO),
            .center_y = room_row + (room_height / DUNGEON_U32_TWO)
        };
        bool overlaps = false;
        for (uint32_t existing_idx = DUNGEON_U32_ZERO; existing_idx < out_result->room_count; existing_idx += DUNGEON_U32_ONE) {
            if (rooms_overlap(&candidate, &out_result->rooms[existing_idx])) {
                overlaps = true;
                break;
            }
        }
        if (!overlaps) {
            carve_room(matrix, &candidate);
            if (out_result->room_count > DUNGEON_U32_ZERO) {
                const DungeonRoom *prev_room = &out_result->rooms[out_result->room_count - DUNGEON_U32_ONE];
                connect_rooms(matrix, prev_room, &candidate);
            }
            out_result->rooms[out_result->room_count] = candidate;
            out_result->room_count += DUNGEON_U32_ONE;
        }
    }
    if (out_result->room_count < DUNGEON_ROOM_MIN_COUNT) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    place_room_features(matrix, out_result);
    return ENGINE_RESULT_OK;
}
