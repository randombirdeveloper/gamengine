import argparse
import hashlib
import json
import pathlib
import sys

import bmesh
import bpy
from mathutils import Matrix


def prepare(source, profile_path, destination):
    profile = json.loads(profile_path.read_text(encoding="utf-8"))
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False)
    basis = Matrix(profile["basis"])
    destination.mkdir(parents=True, exist_ok=True)
    reports = []
    for asset in profile["assets"]:
        obj = bpy.data.objects.get(asset["object"])
        if obj is None or obj.type != "MESH":
            raise ValueError("Configured hospital mesh is missing: " + asset["object"])
        mesh = obj.to_mesh(bpy.context.scene, True, "PREVIEW")
        temporary = destination / (asset["file"] + ".tmp")
        try:
            bm = bmesh.new()
            try:
                bm.from_mesh(mesh)
                bmesh.ops.triangulate(bm, faces=list(bm.faces))
                bm.to_mesh(mesh)
            finally:
                bm.free()
            vertices = [basis * (obj.matrix_world * vertex.co) for vertex in mesh.vertices]
            minimum = [min(v[axis] for v in vertices) for axis in range(3)]
            maximum = [max(v[axis] for v in vertices) for axis in range(3)]
            origin = [(minimum[0] + maximum[0]) * 0.5, minimum[1], (minimum[2] + maximum[2]) * 0.5]
            scale = float(asset.get("scale", profile["unit_scale"]))
            with temporary.open("w", encoding="utf-8", newline="\n") as output:
                for vertex in vertices:
                    position = [(vertex[axis] - origin[axis]) * scale for axis in range(3)]
                    output.write("v {:.8f} {:.8f} {:.8f}\n".format(*position))
                for face in mesh.polygons:
                    output.write("f {} {} {}\n".format(*[index + 1 for index in face.vertices]))
            temporary.replace(destination / asset["file"])
            reports.append(dict(object=asset["object"], file=asset["file"], vertices=len(vertices),
                                triangles=len(mesh.polygons), dimensions=[(maximum[a] - minimum[a]) * scale for a in range(3)]))
        finally:
            bpy.data.meshes.remove(mesh)
            if temporary.exists():
                temporary.unlink()
    report = dict(source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                  profile_sha256=hashlib.sha256(profile_path.read_bytes()).hexdigest(),
                  blender=bpy.app.version_string, assets=reports)
    print("HOSPITAL_ASSETS_PREPARED " + json.dumps(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--profile", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    prepare(options.source.resolve(), options.profile.resolve(), options.destination.resolve())
