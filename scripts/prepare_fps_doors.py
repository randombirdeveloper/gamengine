import math
import os
import pathlib
import struct
from PIL import Image

def vector_sub(a, b):
    return tuple(x - y for x, y in zip(a, b))

def normal(a, b):
    value = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    length = math.sqrt(sum(x * x for x in value))
    return tuple(x / length for x in value) if length > 0.0 else (0.0, 1.0, 0.0)

def bounds(vertices):
    return (
        min(v[0] for v in vertices), min(v[1] for v in vertices), min(v[2] for v in vertices),
        max(v[0] for v in vertices), max(v[1] for v in vertices), max(v[2] for v in vertices)
    )

def prepare_doors(source_obj_path, source_tex_dir, out_dir):
    positions = []
    normals = []
    coordinates = []
    faces = []
    current_obj = "none"
    include_objs = {"none", "Entrance_Door_002"}

    with open(source_obj_path, "r", encoding="utf-8") as f:
        for line in f:
            parts = line.split()
            if not parts:
                continue
            tag = parts[0]
            if tag == "o":
                current_obj = parts[1]
            elif tag == "v":
                positions.append(tuple(float(x) for x in parts[1:4]))
            elif tag == "vn":
                normals.append(tuple(float(x) for x in parts[1:4]))
            elif tag == "vt":
                coordinates.append(tuple(float(x) for x in parts[1:3]))
            elif tag == "f":
                if current_obj in include_objs:
                    corners = []
                    for token in parts[1:]:
                        idxs = token.split("/")
                        v_idx = int(idxs[0]) - 1 if int(idxs[0]) > 0 else len(positions) + int(idxs[0])
                        t_idx = int(idxs[1]) - 1 if len(idxs) > 1 and idxs[1] else None
                        n_idx = int(idxs[2]) - 1 if len(idxs) > 2 and idxs[2] else None
                        corners.append((v_idx, t_idx, n_idx))
                    for i in range(1, len(corners) - 1):
                        faces.append((corners[0], corners[i], corners[i + 1]))

    used_v_indices = set()
    for f in faces:
        for c in f:
            used_v_indices.add(c[0])

    used_positions = [positions[i] for i in used_v_indices]
    min_x, min_y, min_z, max_x, max_y, max_z = bounds(used_positions)
    size_x = max(max_x - min_x, 1e-4)
    size_y = max(max_y - min_y, 1e-4)
    size_z = max(max_z - min_z, 1e-4)
    center_x = (min_x + max_x) * 0.5
    center_y = (min_y + max_y) * 0.5
    center_z = (min_z + max_z) * 0.5

    norm_positions = []
    for p in positions:
        nx = (p[0] - center_x) / size_x
        ny = (p[1] - center_y) / size_y
        nz = (p[2] - center_z) / size_z
        norm_positions.append((nx, ny, nz))

    norm_coords = []
    for c in coordinates:
        u = c[0] % 1.0
        v = c[1] % 1.0
        if u < 0.0:
            u += 1.0
        if v < 0.0:
            v += 1.0
        norm_coords.append((u, v))

    vertices = []
    indices = []
    for f in faces:
        tri_pts = [norm_positions[c[0]] for c in f]
        fn = normal(vector_sub(tri_pts[1], tri_pts[0]), vector_sub(tri_pts[2], tri_pts[0]))
        for c, pos in zip(f, tri_pts):
            vn = normals[c[2]] if c[2] is not None and c[2] < len(normals) else fn
            uv = norm_coords[c[1]] if c[1] is not None and c[1] < len(norm_coords) else (0.5, 0.5)
            tang = normal((0.0, 0.0, 1.0), vn)
            indices.append(len(vertices))
            vertices.append(pos + vn + tang + (1.0,) + uv)

    out_dir.mkdir(parents=True, exist_ok=True)
    obj_path = out_dir / "hospital_door.obj"
    with open(obj_path, "w", encoding="utf-8") as f:
        f.write("mtllib hospital_door.mtl\n")
        f.write("o EntranceDoor\n")
        for v in vertices:
            f.write("v {:.6f} {:.6f} {:.6f}\n".format(v[0], v[1], v[2]))
            f.write("vn {:.6f} {:.6f} {:.6f}\n".format(v[3], v[4], v[5]))
            f.write("vt {:.6f} {:.6f}\n".format(v[10], v[11]))
        f.write("s 1\nusemtl door_wood\n")
        for i in range(0, len(indices), 3):
            f.write("f {0}/{0}/{0} {1}/{1}/{1} {2}/{2}/{2}\n".format(
                indices[i] + 1, indices[i + 1] + 1, indices[i + 2] + 1))

    total_bounds = bounds([v[:3] for v in vertices])
    submesh = (0, len(indices), 0) + total_bounds
    blob = struct.pack("<8s4I6f", b"MESH3D01", 1, len(vertices), len(indices), 1, *total_bounds)
    blob += b"".join(struct.pack("<12f", *v) for v in vertices)
    blob += struct.pack("<" + "I" * len(indices), *indices)
    blob += struct.pack("<3I6f", *submesh)
    mesh_path = out_dir / "hospital_door.mesh3d"
    mesh_path.write_bytes(blob)

    mahogany_path = source_tex_dir / "Entrance_Door_the mahogany.jpg"
    brass_path = source_tex_dir / "Entrance_Door_dark brass.jpg"
    im_wood = Image.open(mahogany_path).convert("RGBA").resize((1024, 1024), Image.LANCZOS)
    if brass_path.exists():
        im_brass = Image.open(brass_path).convert("RGBA").resize((256, 256), Image.LANCZOS)
        im_wood.paste(im_brass, (0, 0))
    raw_pixels = im_wood.tobytes()
    tex_hdr = struct.pack("<4I", 0x54584554, 1024, 1024, 4)
    tex_path = out_dir / "hospital_door.tex"
    tex_path.write_bytes(tex_hdr + raw_pixels)

if __name__ == "__main__":
    src_obj = pathlib.Path(r"C:\Users\Syrox\Desktop\52-entrance_door\export\Entrance_Door__vray.obj")
    src_tex = pathlib.Path(r"C:\Users\Syrox\Desktop\52-entrance_door\maps")
    dst_dir = pathlib.Path("data/assets/models")
    prepare_doors(src_obj, src_tex, dst_dir)
