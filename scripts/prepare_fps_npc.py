import argparse
import hashlib
import json
import pathlib
import struct
import sys

import bmesh
import bpy
from mathutils import Matrix


def prepare(source, destination):
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False)
    root = bpy.data.objects["Armature.004"]
    root.data.pose_position = "REST"
    bpy.context.scene.update()
    basis = Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
    lines = []
    vertex_offset = 0
    uv_offset = 0
    reports = []
    for name in ("Zombie_Policeman_body", "Zombie_Policeman_head", "ZombiePolicemanEye"):
        obj = bpy.data.objects[name]
        mesh = obj.data.copy()
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.triangulate(bm, faces=list(bm.faces))
        bm.to_mesh(mesh)
        bm.free()
        mesh.calc_normals_split()
        transform = basis * root.matrix_world.inverted() * obj.matrix_world
        normals = transform.to_3x3().inverted().transposed()
        lines.append("o " + name)
        for vertex in mesh.vertices:
            lines.append("v {:.8f} {:.8f} {:.8f}".format(*(transform * vertex.co)))
        uv_layer = mesh.uv_layers.active
        for loop in mesh.loops:
            uv = uv_layer.data[loop.index].uv if uv_layer else (0.0, 0.0)
            lines.append("vt {:.8f} {:.8f}".format(*uv))
            lines.append("vn {:.8f} {:.8f} {:.8f}".format(*(normals * loop.normal).normalized()))
        lines.append("usemtl " + name)
        for polygon in mesh.polygons:
            corners = []
            for loop_index in polygon.loop_indices:
                vertex = mesh.loops[loop_index].vertex_index + vertex_offset + 1
                attribute = loop_index + uv_offset + 1
                corners.append("{}/{}/{}".format(vertex, attribute, attribute))
            lines.append("f " + " ".join(corners))
        vertex_offset += len(mesh.vertices)
        uv_offset += len(mesh.loops)
        reports.append(dict(object=name, modifiers_bypassed=[modifier.name for modifier in obj.modifiers], vertices=len(mesh.vertices)))
        bpy.data.meshes.remove(mesh)
    destination.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("NPC_REST_EXPORT " + json.dumps(dict(source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(), objects=reports)))
    textures = []
    for part in ("body", "head", "eye"):
        image = bpy.data.images["Zombie_Policeman_" + part + "_d.tga"]
        image.scale(128, 128)
        pixels = bytearray(int(max(0.0, min(1.0, value)) * 255.0) for value in image.pixels)
        texture = destination.with_name("zombie_" + part + "_source.tex")
        texture.write_bytes(struct.pack("<4I", 0x54584554, 128, 128, 4) + pixels)
        textures.append(dict(image=image.name, file=texture.name, sha256=hashlib.sha256(texture.read_bytes()).hexdigest()))
    destination.with_name("zombie_source_provenance.json").write_text(json.dumps(dict(source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(), objects=reports, textures=textures), indent=2) + "\n")



if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    prepare(options.source.resolve(), options.destination.resolve())
