import json
import math

import bpy
from mathutils import Euler, Matrix, Vector

from fps_skeletal_format import cook_skeletal_clip


def interpolate_frames(frames, seconds, field):
    before, after = frames[0], frames[-1]
    for first, second in zip(frames, frames[1:]):
        if first["time"] <= seconds <= second["time"]:
            before, after = first, second
            break
    span = after["time"] - before["time"]
    weight = min(1.0, max(0.0, (seconds - before["time"]) / span)) if span > 0 else 0.0
    keys = set(before.get(field, {})) | set(after.get(field, {}))
    result = {}
    for key in keys:
        first = before.get(field, {}).get(key, [0.0, 0.0, 0.0])
        second = after.get(field, {}).get(key, [0.0, 0.0, 0.0])
        result[key] = [a + (b - a) * weight for a, b in zip(first, second)]
    return result


def apply_direction(rig, name, direction):
    bone = rig.pose.bones[name]
    matrix = bone.matrix.copy()
    current = matrix.to_3x3() * Vector((0.0, 1.0, 0.0))
    target = Vector(direction)
    if target.length <= 0:
        raise ValueError("Authored bone direction cannot be zero")
    rotation = current.normalized().rotation_difference(target.normalized())
    adjusted = rotation.to_matrix().to_4x4() * matrix
    adjusted.translation = matrix.translation
    bone.matrix = adjusted
    bpy.context.scene.update()


def sample_pose(rig, bones, conversion, clip, seconds, baseline, grips):
    for bone in rig.pose.bones:
        bone.matrix_basis = baseline[bone.name].copy()
    for name, angles in interpolate_frames(clip["frames"], seconds, "rotations").items():
        rig.pose.bones[name].matrix_basis = baseline[name] * Euler(angles, "XYZ").to_matrix().to_4x4()
    offsets = interpolate_frames(clip["frames"], seconds, "grip_offsets")
    bpy.context.scene.update()
    directions = interpolate_frames(clip["frames"], seconds, "directions")
    for bone in bones:
        if bone.name in directions:
            apply_direction(rig, bone.name, directions[bone.name])
    for name, position in grips.items():
        bone = rig.pose.bones[name]
        matrix = bone.matrix.copy()
        matrix.translation = Vector(position) + Vector(offsets.get(name, [0.0, 0.0, 0.0]))
        bone.matrix = matrix
    bpy.context.scene.update()
    actor = interpolate_frames(clip["frames"], seconds, "actor")
    rotation = Euler(actor.get("rotation", [0.0, 0.0, 0.0]), "XYZ").to_matrix().to_4x4()
    root = Matrix.Translation(Vector(actor.get("translation", [0.0, 0.0, 0.0]))) * rotation
    globals_now = {bone.name: root * conversion * rig.pose.bones[bone.name].matrix for bone in bones}
    local = []
    for bone in bones:
        matrix = globals_now[bone.name]
        if bone.parent:
            matrix = globals_now[bone.parent.name].inverted() * matrix
        position, orientation, scale = matrix.decompose()
        local.append((tuple(position), (orientation.x, orientation.y, orientation.z, orientation.w), tuple(scale)))
    return local


def export_clips(rig, bones, conversion, profile, profile_dir, destination):
    rig.data.pose_position = "POSE"
    base_directions = profile.get("base_directions", {})
    for bone in bones:
        if bone.name in base_directions:
            apply_direction(rig, bone.name, base_directions[bone.name])
    baseline = {bone.name: bone.matrix_basis.copy() for bone in rig.pose.bones}
    reports = []
    for clip_file in profile["clips"]:
        clip = json.loads((profile_dir / clip_file).read_text(encoding="utf-8"))
        duration = float(clip["duration"])
        if duration <= 0 or clip["frames"][0]["time"] != 0 or clip["frames"][-1]["time"] != duration:
            raise ValueError("Clip endpoints must span its positive duration")
        tracks = [(index, []) for index in range(len(bones))]
        count = max(1, int(math.ceil(duration * profile["sample_hz"])))
        grips = clip.get("grips", profile.get("grips", {}))
        for sample in range(count + 1):
            seconds = duration * sample / count
            pose = sample_pose(rig, bones, conversion, clip, seconds, baseline, grips)
            for index, keys in tracks:
                keys.append((seconds,) + pose[index])
        markers = [(marker["name"], marker["event"], marker["time"]) for marker in clip["markers"]]
        path = destination / (clip["name"] + ".sclip")
        cook_skeletal_clip(path, clip["name"], duration, tracks, markers)
        reports.append(dict(name=clip["name"], joints=len(bones), samples=count + 1, markers=len(markers)))
    return reports
