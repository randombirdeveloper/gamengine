import argparse
import hashlib
import json
import pathlib
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector


def export_pose(rig, arms, profile, grips, destination):
    if set(grips) != set(profile["grips"]):
        raise ValueError("Every pose must define both configured hand controls")
    modern = bpy.app.version >= (2, 80, 0)
    for name, position in grips.items():
        bone = rig.pose.bones.get(name)
        if bone is None:
            raise ValueError("Configured hand control is missing: " + name)
        matrix = bone.matrix.copy()
        matrix.translation = Vector(position)
        bone.matrix = matrix
    if modern:
        bpy.context.view_layer.update()
        evaluated = arms.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = evaluated.to_mesh()
    else:
        bpy.context.scene.update()
        evaluated = arms
        mesh = arms.to_mesh(bpy.context.scene, True, "PREVIEW")
    basis = Matrix(profile["basis"])
    origin = Vector(profile["camera_origin"])
    scale = float(profile["unit_scale"])
    temporary = destination.with_suffix(destination.suffix + ".tmp")
    try:
        bm = bmesh.new()
        try:
            bm.from_mesh(mesh)
            bmesh.ops.triangulate(bm, faces=list(bm.faces))
            bm.to_mesh(mesh)
        finally:
            bm.free()
        with temporary.open("w", encoding="utf-8", newline="\n") as output:
            for vertex in mesh.vertices:
                world = evaluated.matrix_world @ vertex.co if modern else evaluated.matrix_world * vertex.co
                position = (basis @ (world - origin) if modern else basis * (world - origin)) * scale
                output.write("v {:.8f} {:.8f} {:.8f}\n".format(*position))
            for triangle in mesh.polygons:
                output.write("f {} {} {}\n".format(*[index + 1 for index in triangle.vertices]))
        temporary.replace(destination)
        return dict(file=destination.name, vertices=len(mesh.vertices), triangles=len(mesh.polygons))
    finally:
        if modern:
            evaluated.to_mesh_clear()
        else:
            bpy.data.meshes.remove(mesh)
        if temporary.exists():
            temporary.unlink()


def prepare(source, destination, profile_path):
    profile = json.loads(profile_path.read_text(encoding="utf-8"))
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False)
    rig = bpy.data.objects.get(profile["rig"])
    arms = bpy.data.objects.get(profile["mesh"])
    if rig is None or arms is None:
        raise ValueError("Configured arm rig or mesh is missing")
    destination.parent.mkdir(parents=True, exist_ok=True)
    reports = []
    variants = profile.get("variants", [dict(file=destination.name, grips=profile["grips"])])
    for variant in variants:
        reports.append(export_pose(rig, arms, profile, variant["grips"], destination.parent / variant["file"]))
    if variants[0]["file"] != destination.name:
        destination.write_bytes((destination.parent / variants[0]["file"]).read_bytes())
    report = dict(source_name=source.name, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                  profile_sha256=hashlib.sha256(profile_path.read_bytes()).hexdigest(),
                  assets=reports, blender=bpy.app.version_string)
    print("FPS_ARMS_PREPARED " + json.dumps(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    parser.add_argument("--profile", type=pathlib.Path, required=True)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    prepare(options.source.resolve(), options.destination.resolve(), options.profile.resolve())
