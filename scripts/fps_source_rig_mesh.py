import bmesh
import bpy
import math
from mathutils import Matrix, Vector

from fps_skeletal_format import calc_bounds, cook_skeleton, cook_skinned_mesh


def flattened(matrix):
    return [matrix[row][column] for column in range(4) for row in range(4)]


def ordered_bones(rig):
    bones = []
    pending = list(rig.data.bones)
    while pending:
        ready = [bone for bone in pending if bone.parent is None or bone.parent in bones]
        if not ready:
            raise ValueError("Cyclic source bone hierarchy")
        bones.extend(ready)
        pending = [bone for bone in pending if bone not in ready]
    if len(bones) > 64:
        raise ValueError("Source rig exceeds GPU palette capacity")
    if any(len(bone.name.encode("utf-8")) >= 32 for bone in bones):
        raise ValueError("Source bone name exceeds asset format")
    return bones


def conversion_matrix(rig, objects, profile):
    basis = Matrix(profile["basis"]).to_4x4()
    if profile["normalize"]:
        positions = [basis * rig.matrix_world.inverted() * obj.matrix_world * vertex.co
                     for obj in objects for vertex in obj.data.vertices]
        low = [min(position[axis] for position in positions) for axis in range(3)]
        high = [max(position[axis] for position in positions) for axis in range(3)]
        extent = max(high[axis] - low[axis] for axis in range(3))
        origin = Vector(((low[0] + high[0]) / 2, low[1], (low[2] + high[2]) / 2))
        return Matrix.Scale(1.0 / extent, 4) * Matrix.Translation(-origin) * basis
    origin = Vector(profile["camera_origin"])
    return Matrix.Scale(profile["unit_scale"], 4) * basis * Matrix.Translation(-origin) * rig.matrix_world


def pack_weights(combined):
    weights = sorted(combined.items(), key=lambda item: (-item[1], item[0]))[:4]
    total = sum(weight for index, weight in weights)
    if total <= 0:
        raise ValueError("Vertex has no positive rig weights")
    joints = [index for index, weight in weights]
    values = [weight / total for index, weight in weights]
    return tuple(joints + [0] * (4 - len(joints))), tuple(values + [0.0] * (4 - len(values)))


def source_weights(obj, vertex, indices, profile):
    retarget = profile.get("weight_retarget", {})
    combined = {}
    for group in vertex.groups:
        name = obj.vertex_groups[group.group].name
        if group.weight > 0 and name in indices:
            index = indices[name]
            combined[index] = combined.get(index, 0.0) + group.weight
    retargeted = not combined
    if not combined and retarget:
        for group in vertex.groups:
            name = obj.vertex_groups[group.group].name
            destination = retarget.get(name)
            if group.weight > 0 and destination in indices:
                index = indices[destination]
                combined[index] = combined.get(index, 0.0) + group.weight
    if not combined:
        raise ValueError("Source vertex has no rig weights: {}:{}".format(obj.name, vertex.index))
    joints, values = pack_weights(combined)
    return joints, values, retargeted


def weld_skin_seams(vertices, epsilon):
    if not math.isfinite(epsilon) or epsilon <= 0:
        raise ValueError("Skin seam tolerance must be finite and positive")
    groups = {}
    for index, vertex in enumerate(vertices):
        key = tuple(round(value / epsilon) for value in vertex[0])
        groups.setdefault(key, []).append(index)
    changed = 0
    for group in groups.values():
        if len(group) < 2:
            continue
        combined = {}
        for index in group:
            for joint, weight in zip(vertices[index][3], vertices[index][4]):
                if weight > 0:
                    combined[joint] = combined.get(joint, 0.0) + weight
        joints, weights = pack_weights(combined)
        for index in group:
            vertex = vertices[index]
            if (vertex[3], vertex[4]) != (joints, weights):
                changed += 1
            vertices[index] = (vertex[0], vertex[1], vertex[2], joints, weights)
    return changed


def export_geometry(rig, objects, bones, conversion, profile, path):
    indices = {bone.name: index for index, bone in enumerate(bones)}
    vertices, triangles, submeshes = [], [], []
    retargeted_vertices = 0
    for material, obj in enumerate(objects):
        mesh = obj.data.copy()
        try:
            builder = bmesh.new()
            try:
                builder.from_mesh(mesh)
                bmesh.ops.triangulate(builder, faces=list(builder.faces))
                builder.to_mesh(mesh)
            finally:
                builder.free()
            mesh.calc_normals_split()
            transform = conversion * rig.matrix_world.inverted() * obj.matrix_world
            normal_matrix = transform.to_3x3().inverted().transposed()
            uv_layer = mesh.uv_layers.active
            lookup, part_vertices = {}, []
            first = len(triangles)
            for polygon in mesh.polygons:
                face = []
                for loop_index in polygon.loop_indices:
                    loop = mesh.loops[loop_index]
                    vertex = mesh.vertices[loop.vertex_index]
                    uv = tuple(uv_layer.data[loop_index].uv) if uv_layer else (0.0, 0.0)
                    tile = profile["atlas_tile_size"]
                    uv = ((uv[0] % 1.0 * (tile - 2) + 1) / tile,
                          (material * tile + uv[1] % 1.0 * (tile - 2) + 1) / (profile["atlas_tiles"] * tile))
                    normal = tuple((normal_matrix * loop.normal).normalized())
                    key = (vertex.index, uv, normal)
                    if key not in lookup:
                        weights = source_weights(obj, vertex, indices, profile)
                        if weights[2]:
                            retargeted_vertices += 1
                        position = tuple(transform * vertex.co)
                        lookup[key] = len(vertices)
                        item = (position, normal, uv, weights[0], weights[1])
                        vertices.append(item)
                        part_vertices.append(item)
                    face.append(lookup[key])
                if transform.determinant() < 0:
                    face.reverse()
                triangles.extend(face)
            submeshes.append((first, len(triangles) - first, material, calc_bounds(part_vertices)))
        finally:
            bpy.data.meshes.remove(mesh)
    bounds = calc_bounds(vertices)
    welded_vertices = weld_skin_seams(vertices, profile["weight_weld_epsilon"])
    cook_skinned_mesh(path, vertices, triangles, submeshes, bounds)
    return dict(vertices=len(vertices), indices=len(triangles), bounds=bounds,
                retargeted_vertices=retargeted_vertices, welded_vertices=welded_vertices)


def export_skeleton(rig, bones, conversion, sockets, path):
    indices = {bone.name: index for index, bone in enumerate(bones)}
    joints = [(bone.name, indices[bone.parent.name] if bone.parent else -1,
               flattened((conversion * bone.matrix_local).inverted())) for bone in bones]
    authored = [(socket["name"], indices[socket["bone"]], flattened(Matrix.Identity(4))) for socket in sockets]
    cook_skeleton(path, joints, authored)
