#include "game/fps_hospital_geometry.h"
#include "game/fps_surface_query.h"
EngineResult fps_hospital_room_solids(const FpsHospital *hospital, uint32_t room,
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY], size_t *out_count)
{
    if (solids == NULL || out_count == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsSurfaceList list = {0};
    EngineResult status = fps_surface_query_room(hospital, room, &list);
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t index = FPS_SZ_ZERO; index < list.count; index += FPS_SZ_ONE) { solids[index] = list.entries[index].bounds; }
    *out_count = list.count;
    return ENGINE_RESULT_OK;
}
EngineResult fps_hospital_raycast(const FpsHospital *hospital, Ray3 ray, float maximum, float *out_distance, bool *out_hit)
{
    if (out_distance == NULL || out_hit == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsSurfaceHit hit = {0};
    EngineResult status = fps_surface_query_ray(hospital, ray, maximum, &hit);
    if (status == ENGINE_RESULT_OK) { *out_distance = hit.distance; *out_hit = hit.hit; }
    return status;
}
