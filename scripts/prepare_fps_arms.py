import argparse
import hashlib
import json
import pathlib
import sys

import bpy
from mathutils import Matrix, Vector


def prepare(source, destination, profile_path):
    profile = json.loads(profile_path.read_text(encoding="utf-8"))
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False)
    rig = bpy.data.objects.get(profile["rig"])
    arms = bpy.data.objects.get(profile["mesh"])
    if rig is None or arms is None:
        raise ValueError("Configured arm rig or mesh is missing")
    for name, position in profile["grips"].items():
        bone = rig.pose.bones.get(name)
        if bone is None:
            raise ValueError("Configured hand control is missing: " + name)
        matrix = bone.matrix.copy()
        matrix.translation = Vector(position)
        bone.matrix = matrix
    bpy.context.view_layer.update()
    evaluated = arms.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    basis = Matrix(profile["basis"])
    origin = Vector(profile["camera_origin"])
    scale = float(profile["unit_scale"])
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_suffix(destination.suffix + ".tmp")
    try:
        mesh.calc_loop_triangles()
        with temporary.open("w", encoding="utf-8", newline="\n") as output:
            for vertex in mesh.vertices:
                position = basis @ ((evaluated.matrix_world @ vertex.co) - origin) * scale
                output.write("v {:.8f} {:.8f} {:.8f}\n".format(*position))
            for triangle in mesh.loop_triangles:
                indices = tuple(index + 1 for index in triangle.vertices)
                output.write("f {} {} {}\n".format(*indices))
        temporary.replace(destination)
        report = dict(source_name=source.name, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                      profile_sha256=hashlib.sha256(profile_path.read_bytes()).hexdigest(),
                      vertices=len(mesh.vertices), triangles=len(mesh.loop_triangles),
                      blender=bpy.app.version_string)
        print("FPS_ARMS_PREPARED " + json.dumps(report))
    finally:
        evaluated.to_mesh_clear()
        if temporary.exists():
            temporary.unlink()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    parser.add_argument("--profile", type=pathlib.Path, required=True)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    prepare(options.source.resolve(strict=True), options.destination.resolve(), options.profile.resolve(strict=True))
