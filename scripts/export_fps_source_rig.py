import argparse
import hashlib
import json
import pathlib
import sys
import traceback

import bpy
from mathutils import Matrix

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from fps_source_rig_clips import export_clips
from fps_source_rig_mesh import conversion_matrix, export_geometry, export_skeleton, ordered_bones


def export(profile_path, destination, report_path):
    profile = json.loads(profile_path.read_text(encoding="utf-8"))
    rig = bpy.data.objects[profile["rig"]]
    objects = [bpy.data.objects[name] for name in profile["meshes"]]
    bpy.context.scene.frame_set(profile["source_frame"])
    rig.animation_data_clear()
    if profile["reset_pose"]:
        for bone in rig.pose.bones:
            bone.matrix_basis = Matrix.Identity(4)
    bpy.context.scene.update()
    bones = ordered_bones(rig)
    conversion = conversion_matrix(rig, objects, profile)
    name = profile["name"]
    model_dir = destination / "models"
    mesh = export_geometry(rig, objects, bones, conversion, profile, model_dir / (name + ".smesh"))
    export_skeleton(rig, bones, conversion, profile["sockets"], model_dir / (name + ".skel"))
    clips = export_clips(rig, bones, conversion, profile, profile_path.parent, destination / "animations")
    report = dict(name=name, rig=rig.name, joints=len(bones), mesh=mesh, clips=clips,
                  source_name=pathlib.Path(bpy.data.filepath).name,
                  source_sha256=hashlib.sha256(pathlib.Path(bpy.data.filepath).read_bytes()).hexdigest(),
                  profile_sha256=hashlib.sha256(profile_path.read_bytes()).hexdigest(),
                  clip_profiles={file: hashlib.sha256((profile_path.parent / file).read_bytes()).hexdigest() for file in profile["clips"]},
                  bone_names=[bone.name for bone in bones], blender=bpy.app.version_string)
    output = report_path if report_path else profile_path.parent / (name + "_source_rig_provenance.json")
    output.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print("FPS_SOURCE_RIG_EXPORTED " + json.dumps(dict(name=name, joints=len(bones), mesh=mesh)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--profile", type=pathlib.Path, required=True)
    parser.add_argument("--destination", type=pathlib.Path, required=True)
    parser.add_argument("--report", type=pathlib.Path)
    options = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    try:
        export(options.profile.resolve(), options.destination.resolve(), options.report.absolute() if options.report else None)
    except Exception:
        traceback.print_exc(file=sys.stdout)
        sys.stdout.flush()
        raise
