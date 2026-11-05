import argparse
import hashlib
import json
import pathlib
import sys

import bpy
import bmesh
from mathutils import Matrix


def prepare(source_root, profile_path, destination):
    modern = bpy.app.version >= (2, 80, 0)
    def multiply(a, b):
        return a @ b if modern else a * b
    profile = json.loads(profile_path.read_text(encoding="utf-8"))
    destination.mkdir(parents=True, exist_ok=True)
    loaded_source = None
    reports = []
    centers = {}
    for asset in profile["assets"]:
        source = source_root / asset["source"]
        if source != loaded_source:
            if source.suffix.lower() == ".fbx":
                bpy.ops.wm.read_factory_settings(use_empty=True)
                if hasattr(bpy.ops.wm, "fbx_import"):
                    bpy.ops.wm.fbx_import(filepath=str(source))
                elif hasattr(bpy.ops.import_scene, "fbx"):
                    bpy.ops.import_scene.fbx(filepath=str(source))
                else:
                    raise RuntimeError("No FBX import operator in Blender")
            else:
                bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False)
            loaded_source = source
        root = bpy.data.objects.get(asset.get("root", ""))
        if root is not None and root.type == "ARMATURE":
            root.data.pose_position = "REST"
        if modern:
            bpy.context.view_layer.update()
        else:
            bpy.context.scene.update()
        basis = Matrix(asset["basis"])
        origin = root.matrix_world.inverted() if root is not None else Matrix.Identity(4)
        vertices = []
        triangles = []
        for name in asset["objects"]:
            obj = bpy.data.objects.get(name)
            if obj is None or obj.type != "MESH":
                raise ValueError("Configured weapon component is missing: " + name)
            evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()) if modern else obj
            mesh = evaluated.to_mesh() if modern else obj.to_mesh(bpy.context.scene, True, "PREVIEW")
            try:
                bm = bmesh.new()
                try:
                    bm.from_mesh(mesh)
                    bmesh.ops.triangulate(bm, faces=list(bm.faces))
                    bm.to_mesh(mesh)
                finally:
                    bm.free()
                first = len(vertices)
                transform = multiply(origin, evaluated.matrix_world)
                vertices.extend([multiply(basis, multiply(transform, vertex.co)) for vertex in mesh.vertices])
                triangles.extend([tuple(first + index + 1 for index in face.vertices) for face in mesh.polygons])
            finally:
                if modern:
                    evaluated.to_mesh_clear()
                else:
                    bpy.data.meshes.remove(mesh)
        minimum = [min(v[axis] for v in vertices) for axis in range(3)]
        maximum = [max(v[axis] for v in vertices) for axis in range(3)]
        center = [(minimum[0] + maximum[0]) * 0.5, minimum[1], (minimum[2] + maximum[2]) * 0.5]
        if "parent_file" in asset:
            center = centers[asset["parent_file"]]
        centers[asset["file"]] = center
        temporary = destination / (asset["file"] + ".tmp")
        try:
            with temporary.open("w", encoding="utf-8", newline="\n") as output:
                for vertex in vertices:
                    output.write("v {:.8f} {:.8f} {:.8f}\n".format(*[vertex[axis] - center[axis] for axis in range(3)]))
                for triangle in triangles:
                    output.write("f {} {} {}\n".format(*triangle))
            temporary.replace(destination / asset["file"])
        finally:
            if temporary.exists():
                temporary.unlink()
        reports.append(dict(source=source.name, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                            components=asset["objects"], file=asset["file"], vertices=len(vertices), triangles=len(triangles),
                            dimensions=[maximum[a] - minimum[a] for a in range(3)]))
    print("FPS_WEAPONS_PREPARED " + json.dumps(dict(profile_sha256=hashlib.sha256(profile_path.read_bytes()).hexdigest(),
                                                  blender=bpy.app.version_string, assets=reports)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-root", type=pathlib.Path, required=True)
    parser.add_argument("--profile", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    prepare(options.source_root.resolve(), options.profile.resolve(), options.destination.resolve())
