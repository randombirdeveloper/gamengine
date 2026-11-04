import argparse
import hashlib
import json
import pathlib
import shutil
import subprocess
import tempfile


def cook(blender, npc_source, arms_source):
    root = pathlib.Path(__file__).resolve().parent.parent
    destination = root / "data" / "assets"
    profiles = root / "data" / "manifests" / "fps_rig_sources"
    exporter = root / "scripts" / "export_fps_source_rig.py"
    with tempfile.TemporaryDirectory(prefix="fps_source_rig_", dir=str(root / "build")) as temporary:
        staging = pathlib.Path(temporary)
        reports = []
        for kind, source in (("npc", npc_source), ("arms", arms_source)):
            report = staging / (kind + "_report.json")
            command = [str(blender), "-b", str(source), "--python-exit-code", "1", "--python", str(exporter),
                       "--", "--profile", str(profiles / (kind + ".json")), "--destination", str(staging),
                       "--report", str(report)]
            subprocess.run(command, check=True, timeout=120)
            if not report.exists():
                raise RuntimeError("Source exporter did not produce its completion report")
            reports.append((kind, report))
        files = sorted(list((staging / "models").glob("*.s*")) + list((staging / "animations").glob("*.sclip")))
        manifest = dict(pipeline="source rigs and authored clip profiles", sources={}, cooked={}, tools={})
        manifest["tools"][blender.name] = hashlib.sha256(blender.read_bytes()).hexdigest()
        for script in ("cook_fps_skeletal.py", "export_fps_source_rig.py", "fps_source_rig_mesh.py", "fps_source_rig_clips.py", "fps_skeletal_format.py"):
            manifest["tools"][script] = hashlib.sha256((root / "scripts" / script).read_bytes()).hexdigest()
        for kind, report in reports:
            details = json.loads(report.read_text(encoding="utf-8"))
            manifest["sources"][kind] = dict(name=details["source_name"], sha256=details["source_sha256"],
                                              profile_sha256=details["profile_sha256"], joints=details["joints"], clip_profiles=details["clip_profiles"])
        for source in files:
            target = destination / source.parent.name / source.name
            target.parent.mkdir(parents=True, exist_ok=True)
            manifest["cooked"][source.name] = hashlib.sha256(source.read_bytes()).hexdigest()
            shutil.copyfile(str(source), str(target))
        for kind, report in reports:
            name = "fps_zombie" if kind == "npc" else "fps_arms"
            shutil.copyfile(str(report), str(profiles / (name + "_source_rig_provenance.json")))
        (profiles.parent / "fps_skeletal_provenance.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
    print("FPS_SOURCE_SKELETAL_COOKED")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--blender", type=pathlib.Path, required=True)
    parser.add_argument("--npc-source", type=pathlib.Path, required=True)
    parser.add_argument("--arms-source", type=pathlib.Path, required=True)
    options = parser.parse_args()
    for path in (options.blender, options.npc_source, options.arms_source):
        if not path.is_file():
            parser.error("Required source file does not exist: " + str(path))
    cook(options.blender.resolve(), options.npc_source.resolve(), options.arms_source.resolve())
