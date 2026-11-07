#include "game/fps_graffiti.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"

static void compute_cell_uvs(
    uint32_t cell_index,
    float *out_min_u, float *out_min_v, float *out_max_u, float *out_max_v)
{
    uint32_t col = cell_index % FPS_GRAFFITI_ATLAS_GRID_COLS;
    uint32_t row = cell_index / FPS_GRAFFITI_ATLAS_GRID_COLS;
    *out_min_u = (float)col * FPS_GRAFFITI_UV_CELL_SPAN;
    *out_min_v = (float)row * FPS_GRAFFITI_UV_CELL_SPAN;
    *out_max_u = *out_min_u + FPS_GRAFFITI_UV_CELL_SPAN;
    *out_max_v = *out_min_v + FPS_GRAFFITI_UV_CELL_SPAN;
}

static float resolve_decal_size(uint32_t cell_index)
{
    if (cell_index == FPS_GRAFFITI_CELL_HANDPRINT_LEFT || cell_index == FPS_GRAFFITI_CELL_HANDPRINT_RIGHT) {
        return FPS_GRAFFITI_HAND_SIZE;
    }
    if (cell_index == FPS_GRAFFITI_CELL_WALL_DRIPS) {
        return FPS_GRAFFITI_DRIP_SIZE;
    }
    if (cell_index == FPS_GRAFFITI_CELL_CLAW_SCRATCH) {
        return FPS_GRAFFITI_SCRATCH_SIZE;
    }
    if (cell_index == FPS_GRAFFITI_CELL_TALLY_MARKS) {
        return FPS_GRAFFITI_TALLY_SIZE;
    }
    return FPS_GRAFFITI_TEXT_SIZE;
}

static uint32_t select_decal_cell(uint32_t room_index, uint32_t wall_side, bool is_turkish)
{
    static const uint32_t tr_cells[] = {
        FPS_GRAFFITI_CELL_TR_ARKANDA, FPS_GRAFFITI_CELL_HANDPRINT_LEFT,
        FPS_GRAFFITI_CELL_WALL_DRIPS, FPS_GRAFFITI_CELL_TR_KACMA,
        FPS_GRAFFITI_CELL_CLAW_SCRATCH, FPS_GRAFFITI_CELL_TR_BAKMA,
        FPS_GRAFFITI_CELL_TALLY_MARKS, FPS_GRAFFITI_CELL_TR_KURTULUS_YOK,
        FPS_GRAFFITI_CELL_HANDPRINT_RIGHT, FPS_GRAFFITI_CELL_TR_YARDIM,
        FPS_GRAFFITI_CELL_RADIAL_SPLATTER, FPS_GRAFFITI_CELL_TR_ARKANDA
    };
    static const uint32_t en_cells[] = {
        FPS_GRAFFITI_CELL_EN_BEHIND_YOU, FPS_GRAFFITI_CELL_HANDPRINT_LEFT,
        FPS_GRAFFITI_CELL_WALL_DRIPS, FPS_GRAFFITI_CELL_EN_RUN,
        FPS_GRAFFITI_CELL_CLAW_SCRATCH, FPS_GRAFFITI_CELL_EN_DONT_LOOK,
        FPS_GRAFFITI_CELL_TALLY_MARKS, FPS_GRAFFITI_CELL_EN_NO_ESCAPE,
        FPS_GRAFFITI_CELL_HANDPRINT_RIGHT, FPS_GRAFFITI_CELL_EN_HELP,
        FPS_GRAFFITI_CELL_RADIAL_SPLATTER, FPS_GRAFFITI_CELL_EN_BEHIND_YOU
    };
    uint32_t idx = (room_index * FPS_GRAFFITI_WALL_COUNT + wall_side) % FPS_GRAFFITI_CELL_TABLE_COUNT;
    return is_turkish ? tr_cells[idx] : en_cells[idx];
}

static bool is_clear_of_doors(const FpsHospital *hospital, Vec3 pos)
{
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) {
        Vec3 door_pos = hospital->doors[d].position;
        float dx = pos.x - door_pos.x;
        float dz = pos.z - door_pos.z;
        float dist_sq = dx * dx + dz * dz;
        if (dist_sq < (FPS_GRAFFITI_DOORWAY_CLEARANCE * FPS_GRAFFITI_DOORWAY_CLEARANCE)) {
            return false;
        }
    }
    return true;
}

static void configure_wall_vectors(
    uint32_t side, Vec3 *out_norm, Vec3 *out_tangent, Vec3 *out_bitangent)
{
    *out_bitangent = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    if (side == U32_ZERO) {
        *out_norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE);
        *out_tangent = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
    } else if (side == U32_ONE) {
        *out_norm = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
        *out_tangent = vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
    } else if (side == U32_TWO) {
        *out_norm = vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
        *out_tangent = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE);
    } else {
        *out_norm = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
        *out_tangent = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE);
    }
}

EngineResult fps_graffiti_init(
    FpsGraffitiManager *mgr,
    const FpsHospital *hospital,
    bool is_turkish)
{
    if (mgr == NULL || hospital == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mgr, BYTE_ZERO, sizeof(*mgr));
    mgr->is_turkish = is_turkish;
    uint32_t count = U32_ZERO;

    for (uint32_t r = U32_ZERO; r < FPS_HOSPITAL_ROOM_COUNT && count < FPS_GRAFFITI_MAX_DECALS; r += U32_ONE) {
        Vec3 center = hospital->rooms[r].center;
        Vec3 extents = hospital->rooms[r].extents;

        for (uint32_t side = U32_ZERO; side < FPS_GRAFFITI_WALL_COUNT && count < FPS_GRAFFITI_MAX_DECALS; side += U32_ONE) {
            Vec3 norm = {0};
            Vec3 tangent = {0};
            Vec3 bitangent = {0};
            configure_wall_vectors(side, &norm, &tangent, &bitangent);

            float eye_y = FPS_GRAFFITI_EYE_HEIGHT_MIN +
                ((float)((r + side) % FPS_GRAFFITI_EYE_HEIGHT_MOD) * FPS_GRAFFITI_EYE_HEIGHT_STEP);
            Vec3 pos = {0};
            float lateral_offset = (side % U32_TWO == U32_ZERO) ? FPS_GRAFFITI_LATERAL_OFFSET : -FPS_GRAFFITI_LATERAL_OFFSET;

            if (side == U32_ZERO) {
                pos = vec3_create(center.x + lateral_offset, eye_y, center.z + extents.z - FPS_GRAFFITI_WALL_OFFSET);
            } else if (side == U32_ONE) {
                pos = vec3_create(center.x - lateral_offset, eye_y, center.z - extents.z + FPS_GRAFFITI_WALL_OFFSET);
            } else if (side == U32_TWO) {
                pos = vec3_create(center.x + extents.x - FPS_GRAFFITI_WALL_OFFSET, eye_y, center.z + lateral_offset);
            } else {
                pos = vec3_create(center.x - extents.x + FPS_GRAFFITI_WALL_OFFSET, eye_y, center.z - lateral_offset);
            }

            if (!is_clear_of_doors(hospital, pos)) {
                if (side == U32_ZERO || side == U32_ONE) {
                    pos.x = (pos.x > center.x) ? (center.x - extents.x + FPS_GRAFFITI_CORNER_INSET) : (center.x + extents.x - FPS_GRAFFITI_CORNER_INSET);
                } else {
                    pos.z = (pos.z > center.z) ? (center.z - extents.z + FPS_GRAFFITI_CORNER_INSET) : (center.z + extents.z - FPS_GRAFFITI_CORNER_INSET);
                }
                if (!is_clear_of_doors(hospital, pos)) {
                    continue;
                }
            }

            uint32_t cell = select_decal_cell(r, side, is_turkish);
            float u0 = FPS_F32_ZERO;
            float v0 = FPS_F32_ZERO;
            float u1 = FPS_F32_ZERO;
            float v1 = FPS_F32_ZERO;
            compute_cell_uvs(cell, &u0, &v0, &u1, &v1);

            FpsGraffitiDecal *decal = &mgr->decals[count];
            decal->world_position = pos;
            decal->world_normal = norm;
            decal->tangent = tangent;
            decal->bitangent = bitangent;
            decal->size = resolve_decal_size(cell);
            decal->uv_min_u = u0;
            decal->uv_min_v = v0;
            decal->uv_max_u = u1;
            decal->uv_max_v = v1;
            decal->color = FPS_GRAFFITI_COLOR_BLOOD;
            decal->room_index = r;
            decal->cell_index = cell;
            decal->is_active = true;
            count += U32_ONE;
        }
    }

    mgr->decal_count = count;
    return ENGINE_RESULT_OK;
}

EngineResult fps_graffiti_extract_instances(
    const FpsGraffitiManager *mgr,
    DecalPassInstance *out_instances,
    size_t capacity,
    size_t *out_count)
{
    if (mgr == NULL || out_instances == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t written = SIZE_ZERO;
    for (uint32_t i = U32_ZERO; i < mgr->decal_count && written < capacity; i += U32_ONE) {
        const FpsGraffitiDecal *decal = &mgr->decals[i];
        if (!decal->is_active) {
            continue;
        }
        DecalPassInstance *inst = &out_instances[written];
        inst->world_position = decal->world_position;
        inst->world_normal = decal->world_normal;
        inst->tangent = decal->tangent;
        inst->bitangent = decal->bitangent;
        inst->local_hit = decal->world_position;
        inst->size = decal->size;
        inst->alpha = FPS_GRAFFITI_ALPHA_FULL;
        inst->color = decal->color;
        inst->material_slot = U32_ZERO;
        inst->receiver_id = decal->room_index;
        inst->receiver_generation = U32_ONE;
        inst->session_id = U32_ZERO;

        float half_s = decal->size * FPS_GRAFFITI_HALF_FACTOR;
        Vec3 t_half = vec3_scale(decal->tangent, half_s);
        Vec3 b_half = vec3_scale(decal->bitangent, half_s);

        inst->world_vertices[FPS_GRAFFITI_QUAD_IDX_0] = vec3_sub(vec3_sub(decal->world_position, t_half), b_half);
        inst->world_vertices[FPS_GRAFFITI_QUAD_IDX_1] = vec3_sub(vec3_add(decal->world_position, t_half), b_half);
        inst->world_vertices[FPS_GRAFFITI_QUAD_IDX_2] = vec3_add(vec3_add(decal->world_position, t_half), b_half);
        inst->world_vertices[FPS_GRAFFITI_QUAD_IDX_3] = vec3_add(vec3_sub(decal->world_position, t_half), b_half);

        inst->uvs[FPS_GRAFFITI_QUAD_IDX_0] = vec2_create(decal->uv_min_u, decal->uv_max_v);
        inst->uvs[FPS_GRAFFITI_QUAD_IDX_1] = vec2_create(decal->uv_max_u, decal->uv_max_v);
        inst->uvs[FPS_GRAFFITI_QUAD_IDX_2] = vec2_create(decal->uv_max_u, decal->uv_min_v);
        inst->uvs[FPS_GRAFFITI_QUAD_IDX_3] = vec2_create(decal->uv_min_u, decal->uv_min_v);
        inst->vertex_count = FPS_GRAFFITI_QUAD_VERTS;

        written += SIZE_ONE;
    }
    *out_count = written;
    return ENGINE_RESULT_OK;
}

EngineResult fps_graffiti_get_decal(
    const FpsGraffitiManager *mgr,
    uint32_t index,
    const FpsGraffitiDecal **out_decal)
{
    if (mgr == NULL || out_decal == NULL || index >= mgr->decal_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_decal = &mgr->decals[index];
    return ENGINE_RESULT_OK;
}

uint32_t fps_graffiti_get_count(
    const FpsGraffitiManager *mgr)
{
    if (mgr == NULL) {
        return U32_ZERO;
    }
    return mgr->decal_count;
}
