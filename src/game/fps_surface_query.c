#include "game/fps_surface_query.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"
#include "game/fps_hospital_props.h"
#include "game/fps_surface_query_defs.h"
#include "math/quat.h"

typedef struct FpsSurfaceBuilder {
    FpsSurfaceList *list;
    uint32_t room;
    EngineResult status;
    bool door_placed[FPS_HOSPITAL_DOOR_COUNT];
} FpsSurfaceBuilder;

typedef struct FpsWallSpan {
    bool along_x;
    float plane;
    float minimum;
    float maximum;
    float height;
} FpsWallSpan;

static void append_surface(FpsSurfaceBuilder *builder, FpsSurfaceKind kind, uint32_t index, AABB3 bounds)
{
    if (builder->list->count >= FPS_HOSPITAL_SOLID_CAPACITY) {
        builder->status = ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        return;
    }
    FpsWorldSurface surface = {0};
    surface.kind = kind;
    surface.receiver = (FpsObjectRef){(uint32_t)kind, index, FPS_U32_ONE, FPS_U32_ZERO};
    surface.material = kind == FPS_SURFACE_DOOR ? FPS_MATERIAL_WOOD : FPS_MATERIAL_CONCRETE;
    surface.bounds = bounds;
    surface.transform = mat4_from_translation(aabb3_center(bounds));
    surface.collision_mask = FPS_SURFACE_BLOCK_SHOT;
    if (kind != FPS_SURFACE_FLOOR && kind != FPS_SURFACE_CEILING) { surface.collision_mask |= FPS_SURFACE_BLOCK_MOVE; }
    builder->list->entries[builder->list->count] = surface;
    builder->list->count += FPS_SZ_ONE;
}

static void add_wall(FpsSurfaceBuilder *builder, FpsWallSpan span, FpsSurfaceKind kind, uint32_t index)
{
    if (span.maximum <= span.minimum) {
        return;
    }
    float near_plane = span.plane - FPS_HOSPITAL_WALL_HALF_THICK;
    float far_plane = span.plane + FPS_HOSPITAL_WALL_HALF_THICK;
    AABB3 bounds = aabb3_create(
        vec3_create(span.along_x ? span.minimum : near_plane, FPS_F32_ZERO, span.along_x ? near_plane : span.minimum),
        vec3_create(span.along_x ? span.maximum : far_plane, span.height, span.along_x ? far_plane : span.maximum));
    append_surface(builder, kind, index, bounds);
}

static void add_room_wall(
    const FpsHospital *hospital, const FpsHospitalRoom *room, uint32_t side, FpsSurfaceBuilder *builder)
{
    bool along_x = side < FPS_U32_TWO;
    bool positive = side % FPS_U32_TWO == FPS_U32_ZERO;
    float plane = (along_x ? room->center.z : room->center.x) +
        (positive ? FPS_F32_ONE : -FPS_F32_ONE) * (along_x ? room->extents.z : room->extents.x);
    float center = along_x ? room->center.x : room->center.z;
    float extent = along_x ? room->extents.x : room->extents.z;
    float cursor = center - extent;
    float end = center + extent;
    for (uint32_t step = FPS_U32_ZERO; step < FPS_HOSPITAL_DOOR_COUNT; step += FPS_U32_ONE) {
        const FpsHospitalDoor *next = NULL;
        float next_center = end;
        for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_DOOR_COUNT; index += FPS_U32_ONE) {
            const FpsHospitalDoor *door = &hospital->doors[index];
            if (door->is_despawned) { continue; }
            float door_plane = along_x ? door->position.z : door->position.x;
            float door_center = along_x ? door->position.x : door->position.z;
            if (fabsf(door_plane - plane) <= MATH_EPSILON_F32 &&
                door_center - FPS_DOORWAY_HALF_WIDTH >= cursor &&
                door_center + FPS_DOORWAY_HALF_WIDTH <= end && door_center < next_center) {
                next = door;
                next_center = door_center;
            }
        }
        if (next == NULL) { break; }
        uint32_t door_index = (uint32_t)(next - hospital->doors);
        builder->door_placed[door_index] = true;
        uint32_t wall_index = builder->room * FPS_SURFACE_ROOM_STRIDE + side * FPS_SURFACE_SEGMENT_STRIDE + door_index;
        add_wall(builder, (FpsWallSpan){along_x, plane, cursor, next_center - FPS_DOORWAY_HALF_WIDTH, room->extents.y}, FPS_SURFACE_WALL, wall_index);
        if (!next->is_open) {
            add_wall(builder, (FpsWallSpan){along_x, plane, next_center - FPS_DOORWAY_HALF_WIDTH,
                next_center + FPS_DOORWAY_HALF_WIDTH, room->extents.y}, FPS_SURFACE_DOOR, door_index);
        }
        cursor = next_center + FPS_DOORWAY_HALF_WIDTH;
    }
    uint32_t final_index = builder->room * FPS_SURFACE_ROOM_STRIDE + side * FPS_SURFACE_SEGMENT_STRIDE + FPS_HOSPITAL_DOOR_COUNT;
    add_wall(builder, (FpsWallSpan){along_x, plane, cursor, end, room->extents.y}, FPS_SURFACE_WALL, final_index);
}

static void add_interior_doors(const FpsHospital *hospital, const FpsHospitalRoom *room, FpsSurfaceBuilder *builder)
{
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_DOOR_COUNT; index += FPS_U32_ONE) {
        if (builder->door_placed[index]) { continue; }
        const FpsHospitalDoor *door = &hospital->doors[index];
        if (door->is_open || door->is_despawned) { continue; }
        float dx = fabsf(door->position.x - room->center.x);
        float dz = fabsf(door->position.z - room->center.z);
        if (dx < room->extents.x - MATH_EPSILON_F32 && dz < room->extents.z - MATH_EPSILON_F32) {
            bool along_x = fabsf(fmodf(door->yaw_degrees, FPS_HALF_TURN_DEG)) < FPS_QUARTER_TURN_DEG;
            float plane = along_x ? door->position.z : door->position.x;
            float center = along_x ? door->position.x : door->position.z;
            add_wall(builder, (FpsWallSpan){along_x, plane, center - FPS_DOORWAY_HALF_WIDTH,
                center + FPS_DOORWAY_HALF_WIDTH, room->extents.y}, FPS_SURFACE_DOOR, index);
        }
    }
}

static EngineResult add_room_props(const FpsHospital *hospital, uint32_t room_index, FpsSurfaceBuilder *builder)
{
    if (hospital->prop_instance_count > FPS_U32_ZERO) {
        if (hospital->prop_instance_count > FPS_HOSPITAL_PROP_INSTANCE_CAPACITY) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        for (uint32_t idx = FPS_U32_ZERO; idx < hospital->prop_instance_count; idx += FPS_U32_ONE) {
            const FpsHospitalPropInstance *inst = &hospital->prop_instances[idx];
            if (inst->room_index != room_index || inst->is_despawned) { continue; }
            Mat4 model = {0};
            AABB3 bounds = {0};
            EngineResult status = fps_hospital_prop_instance_geometry(inst, &model, &bounds);
            if (status != ENGINE_RESULT_OK) { return status; }
            append_surface(builder, FPS_SURFACE_PROP, idx, bounds);
            if (builder->status != ENGINE_RESULT_OK) { return builder->status; }
            FpsWorldSurface *surface = &builder->list->entries[builder->list->count - FPS_SZ_ONE];
            surface->transform = model;
            surface->material = FPS_MATERIAL_METAL;
            surface->model_kind = inst->model_kind;
        }
        return ENGINE_RESULT_OK;
    }
    if (hospital->has_props) {
        for (uint32_t kind = FPS_U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += FPS_U32_ONE) {
            Mat4 model = {0};
            AABB3 bounds = {0};
            EngineResult status = fps_hospital_prop_geometry(hospital, room_index, kind, &model, &bounds);
            if (status != ENGINE_RESULT_OK) { return status; }
            append_surface(builder, FPS_SURFACE_PROP, room_index * FPS_HOSPITAL_PROP_KIND_COUNT + kind, bounds);
            if (builder->status != ENGINE_RESULT_OK) { return builder->status; }
            FpsWorldSurface *surface = &builder->list->entries[builder->list->count - FPS_SZ_ONE];
            surface->transform = model;
            surface->material = FPS_MATERIAL_METAL;
            surface->model_kind = kind;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_surface_query_room(const FpsHospital *hospital, uint32_t room_index, FpsSurfaceList *out_surfaces)
{
    if (hospital == NULL || out_surfaces == NULL || room_index >= FPS_HOSPITAL_ROOM_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsSurfaceList list = {0};
    FpsSurfaceBuilder builder = {0};
    builder.list = &list;
    builder.room = room_index;
    builder.status = ENGINE_RESULT_OK;
    const FpsHospitalRoom *room = &hospital->rooms[room_index];
    if (!isfinite(room->center.x) || !isfinite(room->center.y) || !isfinite(room->center.z) ||
        !isfinite(room->extents.x) || !isfinite(room->extents.y) || !isfinite(room->extents.z) ||
        room->extents.x <= FPS_F32_ZERO || room->extents.y <= FPS_F32_ZERO || room->extents.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    append_surface(&builder, FPS_SURFACE_FLOOR, room_index, aabb3_create(
        vec3_create(room->center.x - room->extents.x, -FPS_HOSPITAL_WALL_THICK, room->center.z - room->extents.z),
        vec3_create(room->center.x + room->extents.x, FPS_F32_ZERO, room->center.z + room->extents.z)));
    append_surface(&builder, FPS_SURFACE_CEILING, room_index, aabb3_create(
        vec3_create(room->center.x - room->extents.x, room->extents.y, room->center.z - room->extents.z),
        vec3_create(room->center.x + room->extents.x, room->extents.y + FPS_HOSPITAL_WALL_THICK, room->center.z + room->extents.z)));
    for (uint32_t side = FPS_U32_ZERO; side < FPS_HOSPITAL_SIDE_COUNT; side += FPS_U32_ONE) {
        add_room_wall(hospital, room, side, &builder);
    }
    add_interior_doors(hospital, room, &builder);
    EngineResult prop_status = add_room_props(hospital, room_index, &builder);
    if (prop_status != ENGINE_RESULT_OK) { return prop_status; }
    if (builder.status != ENGINE_RESULT_OK) { return builder.status; }
    *out_surfaces = list;
    return ENGINE_RESULT_OK;
}

static bool intersect_surface(const FpsHospital *hospital, const FpsWorldSurface *surface, Ray3 ray, FpsSurfaceHit *hit)
{
    Mat4 inverse = {0};
    if (!mat4_inverse(surface->transform, &inverse)) { return false; }
    Ray3 local = {mat4_transform_vec3(inverse, ray.origin), mat4_transform_vec3_dir(inverse, ray.direction)};
    AABB3 bounds = aabb3_transform(surface->bounds, inverse);
    if (surface->kind == FPS_SURFACE_PROP) {
        Vec3 size = (hospital->prop_instance_count > FPS_U32_ZERO && surface->receiver.index < hospital->prop_instance_count)
            ? hospital->prop_instances[surface->receiver.index].dimensions
            : hospital->props[surface->model_kind % FPS_HOSPITAL_PROP_KIND_COUNT].dimensions;
        bounds = aabb3_create(vec3_create(-size.x * FPS_F32_HALF, FPS_F32_ZERO, -size.z * FPS_F32_HALF),
            vec3_create(size.x * FPS_F32_HALF, size.y, size.z * FPS_F32_HALF));
    }
    Ray3AabbContact contact = {0};
    if (!ray3_intersect_aabb_contact(local, bounds, true, &contact)) { return false; }
    float distance = (float)fmax(contact.entry, DOUBLE_ZERO);
    if (distance > hit->distance || (hit->hit && distance == hit->distance)) { return false; }
    hit->surface = *surface;
    hit->distance = distance;
    hit->hit = true;
    hit->position = ray3_at(ray, distance);
    hit->local_position = ray3_at(local, distance);
    hit->normal = contact.entry < DOUBLE_ZERO ? vec3_scale(ray.direction, -FPS_F32_ONE) :
        vec3_normalize(mat4_transform_vec3_dir(mat4_transpose(inverse), contact.normal));
    return true;
}

EngineResult fps_surface_query_ray(const FpsHospital *hospital, Ray3 ray, float maximum, FpsSurfaceHit *out_hit)
{
    if (hospital == NULL || out_hit == NULL || !isfinite(maximum) || maximum <= FPS_F32_ZERO ||
        !isfinite(ray.origin.x) || !isfinite(ray.origin.y) || !isfinite(ray.origin.z) ||
        !isfinite(ray.direction.x) || !isfinite(ray.direction.y) || !isfinite(ray.direction.z) ||
        !isfinite(vec3_length_sq(ray.direction)) || vec3_length_sq(ray.direction) <= MATH_EPSILON_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsSurfaceHit hit = {0};
    hit.distance = maximum;
    ray = ray3_create(ray.origin, ray.direction);
    hit.position = ray3_at(ray, maximum);
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        FpsSurfaceList list = {0};
        EngineResult status = fps_surface_query_room(hospital, room, &list);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = FPS_SZ_ZERO; index < list.count; index += FPS_SZ_ONE) {
            if ((list.entries[index].collision_mask & FPS_SURFACE_BLOCK_SHOT) != FPS_U32_ZERO) {
                (void)intersect_surface(hospital, &list.entries[index], ray, &hit);
            }
        }
    }
    *out_hit = hit;
    return ENGINE_RESULT_OK;
}

EngineResult fps_surface_query_receiver(const FpsHospital *hospital, FpsObjectRef receiver, FpsWorldSurface *out_surface)
{
    if (hospital == NULL || out_surface == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        FpsSurfaceList list = {0};
        EngineResult status = fps_surface_query_room(hospital, room, &list);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = FPS_SZ_ZERO; index < list.count; index += FPS_SZ_ONE) {
            const FpsWorldSurface *surface = &list.entries[index];
            if (surface->receiver.kind == receiver.kind && surface->receiver.index == receiver.index &&
                surface->receiver.generation == receiver.generation) { *out_surface = *surface; return ENGINE_RESULT_OK; }
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
