#include "game/fps_navigation_graph.h"
#include <float.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_navigation_graph_defs.h"
#include "game/fps_surface_query.h"
#include "math/math_defs.h"
typedef struct FpsNavigationNode {
    Vec3 position;
    uint32_t rooms;
    uint32_t parent;
    float cost;
    bool closed;
} FpsNavigationNode;
typedef struct FpsNavigationGraph {
    FpsNavigationNode nodes[FPS_NAV_GRAPH_CAPACITY];
    uint32_t count;
    const FpsHospital *hospital;
    float radius;
} FpsNavigationGraph;
static EngineResult add_node(FpsNavigationGraph *graph, Vec3 position)
{
    if (graph->count == FPS_NAV_GRAPH_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    uint32_t rooms = U32_ZERO;
    for (uint32_t room = U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += U32_ONE) {
        const FpsHospitalRoom *bounds = &graph->hospital->rooms[room];
        if (fabsf(position.x - bounds->center.x) <= bounds->extents.x + MATH_EPSILON_F32 &&
            fabsf(position.z - bounds->center.z) <= bounds->extents.z + MATH_EPSILON_F32) { rooms |= U32_ONE << room; }
    }
    graph->nodes[graph->count++] = (FpsNavigationNode){position, rooms, UINT32_MAX, FLT_MAX, false};
    return ENGINE_RESULT_OK;
}
static EngineResult add_corners(FpsNavigationGraph *graph, AABB3 bounds, float height)
{
    float margin = graph->hospital->navigation.clearance - FPS_F32_HALF;
    float clearance = fmaxf(graph->hospital->navigation.clearance, graph->radius + margin);
    for (uint32_t corner = U32_ZERO; corner < FPS_NAV_GRAPH_CORNERS; corner += U32_ONE) {
        Vec3 position = vec3_create((corner & U32_ONE) != U32_ZERO ? bounds.max.x + clearance : bounds.min.x - clearance,
            height, (corner & U32_TWO) != U32_ZERO ? bounds.max.z + clearance : bounds.min.z - clearance);
        EngineResult status = add_node(graph, position);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
static EngineResult build_graph(const FpsNavigationRequest *request, FpsNavigationGraph *graph)
{
    graph->hospital = request->hospital;
    graph->radius = request->radius;
    EngineResult status = add_node(graph, request->start);
    if (status == ENGINE_RESULT_OK) { status = add_node(graph, request->target); }
    for (uint32_t door = U32_ZERO; status == ENGINE_RESULT_OK && door < FPS_HOSPITAL_DOOR_COUNT; door += U32_ONE) {
        const FpsHospitalDoor *portal = &request->hospital->doors[door];
        if (portal->is_despawned || (!portal->is_locked && fps_hinged_object_door_is_passable(portal))) {
            Vec3 position = portal->position;
            position.y = request->start.y;
            status = add_node(graph, position);
        }
    }
    for (uint32_t room = U32_ZERO; status == ENGINE_RESULT_OK && room < FPS_HOSPITAL_ROOM_COUNT; room += U32_ONE) {
        Vec3 center = request->hospital->rooms[room].center;
        center.y = request->start.y;
        status = add_node(graph, center);
        FpsSurfaceList surfaces = {0};
        if (status == ENGINE_RESULT_OK) { status = fps_surface_query_room(request->hospital, room, &surfaces); }
        for (size_t index = SIZE_ZERO; status == ENGINE_RESULT_OK && index < surfaces.count; index += SIZE_ONE) {
            if (surfaces.entries[index].kind == FPS_SURFACE_PROP) { status = add_corners(graph, surfaces.entries[index].bounds, request->start.y); }
        }
    }
    return status;
}
static EngineResult relax_neighbors(FpsNavigationGraph *graph, uint32_t current)
{
    FpsNavigationNode *from = &graph->nodes[current];
    for (uint32_t index = U32_ZERO; index < graph->count; index += U32_ONE) {
        FpsNavigationNode *to = &graph->nodes[index];
        if (to->closed || (from->rooms & to->rooms) == U32_ZERO) { continue; }
        float cost = from->cost + vec3_distance(from->position, to->position);
        if (cost >= to->cost) { continue; }
        Vec3 reached = {0};
        EngineResult status = fps_hospital_resolve_movement(graph->hospital, from->position, to->position, graph->radius, &reached);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (vec3_distance(reached, to->position) > MATH_EPSILON_F32) { continue; }
        to->cost = cost;
        to->parent = current;
    }
    return ENGINE_RESULT_OK;
}
static EngineResult reconstruct(const FpsNavigationGraph *graph, FpsMonsterNavPath *path)
{
    uint32_t cursor = FPS_NAV_GRAPH_TARGET;
    while (cursor != FPS_NAV_GRAPH_START) {
        if (path->waypoint_count == FPS_MONSTER_NAV_MAX_WAYPOINTS) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        path->waypoints[path->waypoint_count++] = graph->nodes[cursor].position;
        cursor = graph->nodes[cursor].parent;
    }
    for (uint32_t index = U32_ZERO; index < path->waypoint_count / U32_TWO; index += U32_ONE) {
        uint32_t opposite = path->waypoint_count - U32_ONE - index;
        Vec3 temporary = path->waypoints[index];
        path->waypoints[index] = path->waypoints[opposite];
        path->waypoints[opposite] = temporary;
    }
    path->has_path = true;
    return ENGINE_RESULT_OK;
}
EngineResult fps_navigation_graph_search(const FpsNavigationRequest *request, FpsMonsterNavPath *out_path)
{
    if (request == NULL || request->hospital == NULL || out_path == NULL ||
        !isfinite(request->radius) || request->radius < FPS_F32_ZERO ||
        request->radius >= (FPS_HOSPITAL_BOUND_MAX_X - FPS_HOSPITAL_BOUND_MIN_X) * FPS_F32_HALF ||
        request->radius >= (FPS_HOSPITAL_BOUND_MAX_Z - FPS_HOSPITAL_BOUND_MIN_Z) * FPS_F32_HALF ||
        !isfinite(request->start.x) || !isfinite(request->start.y) || !isfinite(request->start.z) ||
        !isfinite(request->target.x) || !isfinite(request->target.y) || !isfinite(request->target.z)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    out_path->has_path = false;
    out_path->waypoint_count = U32_ZERO;
    out_path->current_waypoint = U32_ZERO;
    FpsNavigationGraph graph = {0};
    EngineResult status = build_graph(request, &graph);
    if (status != ENGINE_RESULT_OK) { return status; }
    graph.nodes[FPS_NAV_GRAPH_START].cost = FPS_F32_ZERO;
    for (uint32_t step = U32_ZERO; step < graph.count; step += U32_ONE) {
        uint32_t best = UINT32_MAX;
        float best_score = FLT_MAX;
        for (uint32_t index = U32_ZERO; index < graph.count; index += U32_ONE) {
            if (graph.nodes[index].closed || graph.nodes[index].cost == FLT_MAX) { continue; }
            float score = graph.nodes[index].cost + vec3_distance(graph.nodes[index].position, request->target);
            if (score < best_score) { best = index; best_score = score; }
        }
        if (best == UINT32_MAX) { return ENGINE_RESULT_OK; }
        if (best == FPS_NAV_GRAPH_TARGET) { return reconstruct(&graph, out_path); }
        graph.nodes[best].closed = true;
        status = relax_neighbors(&graph, best);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
