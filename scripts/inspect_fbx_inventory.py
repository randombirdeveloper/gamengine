import hashlib
import json
import pathlib
import sys
import bpy

def run():
    source = pathlib.Path(r"C:\Users\Syrox\Desktop\Anti+Mat+Rifle.fbx")
    if not source.exists():
        sys.exit(1)
    sha256 = hashlib.sha256(source.read_bytes()).hexdigest()
    size = source.stat().st_size
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source))
    objects = []
    total_verts = 0
    total_tris = 0
    for obj in bpy.data.objects:
        if obj.type == "MESH":
            verts = len(obj.data.vertices)
            tris = len(obj.data.polygons)
            total_verts += verts
            total_tris += tris
            mats = [m.name for m in obj.data.materials if m]
            objects.append({
                "name": obj.name,
                "vertices": verts,
                "triangles": tris,
                "materials": mats,
                "dimensions": [round(d, 4) for d in obj.dimensions]
            })
    doc_path = pathlib.Path("docs/validation/fps_sniper_fbx_inventory.md")
    doc_path.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        "# Anti-Materiel Sniper Rifle FBX Inventory",
        "",
        "Source: Anti+Mat+Rifle.fbx",
        "Size: " + str(size) + " bytes",
        "SHA256: " + sha256,
        "Total Vertices: " + str(total_verts),
        "Total Polygons: " + str(total_tris),
        "",
        "## Objects",
        ""
    ]
    for o in objects:
        lines.append("- " + o["name"] + ": " + str(o["vertices"]) + " vertices, " + str(o["triangles"]) + " tris, dims " + str(o["dimensions"]) + ", mats " + str(o["materials"]))
    doc_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("FBX_INVENTORY_WRITTEN")

if __name__ == "__main__":
    run()
