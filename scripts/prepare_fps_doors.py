import math
import pathlib
import struct
from PIL import Image

def vector_sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])

def normalize_vec(v):
    length = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    return (v[0] / length, v[1] / length, v[2] / length) if length > 1e-8 else (0.0, 1.0, 0.0)

def cross_vec(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])

def face_normal(p0, p1, p2):
    return normalize_vec(cross_vec(vector_sub(p1, p0), vector_sub(p2, p0)))

def compute_tangent(vn):
    ref = (0.0, 1.0, 0.0) if abs(vn[2]) > 0.9 else (0.0, 0.0, 1.0)
    return normalize_vec(cross_vec(ref, vn))

def bounds(pts):
    return (
        min(p[0] for p in pts), min(p[1] for p in pts), min(p[2] for p in pts),
        max(p[0] for p in pts), max(p[1] for p in pts), max(p[2] for p in pts)
    )

def wood_uv(x, y):
    u = 0.05 + (x + 0.5) * 0.90
    v = 0.04 + (y + 0.5) * 0.80
    return (u, v)

def append_tri(vertices, indices, p0, p1, p2, uv0, uv1, uv2, custom_normals=None):
    fn = face_normal(p0, p1, p2)
    n0, n1, n2 = custom_normals if custom_normals is not None else (fn, fn, fn)
    for pos, vn, uv in ((p0, n0, uv0), (p1, n1, uv1), (p2, n2, uv2)):
        tang = compute_tangent(vn)
        indices.append(len(vertices))
        vertices.append(pos + vn + tang + (1.0,) + uv)

def append_quad(vertices, indices, p0, p1, p2, p3, uv0, uv1, uv2, uv3):
    append_tri(vertices, indices, p0, p1, p2, uv0, uv1, uv2)
    append_tri(vertices, indices, p0, p2, p3, uv0, uv2, uv3)

def append_front_quad(vertices, indices, x0, y0, x1, y1, z, front):
    p0 = (x0, y0, z)
    p1 = (x1, y0, z)
    p2 = (x1, y1, z)
    p3 = (x0, y1, z)
    uv0, uv1, uv2, uv3 = wood_uv(x0, y0), wood_uv(x1, y0), wood_uv(x1, y1), wood_uv(x0, y1)
    if front:
        append_quad(vertices, indices, p0, p1, p2, p3, uv0, uv1, uv2, uv3)
    else:
        append_quad(vertices, indices, p1, p0, p3, p2, uv1, uv0, uv3, uv2)

def append_bevel_loop(vertices, indices, outer_rect, inner_rect, z_outer, z_inner, front):
    ox0, oy0, ox1, oy1 = outer_rect
    ix0, iy0, ix1, iy1 = inner_rect
    o_pts = [(ox0, oy0, z_outer), (ox1, oy0, z_outer), (ox1, oy1, z_outer), (ox0, oy1, z_outer)]
    i_pts = [(ix0, iy0, z_inner), (ix1, iy0, z_inner), (ix1, iy1, z_inner), (ix0, iy1, z_inner)]
    for k in range(4):
        kn = (k + 1) % 4
        a0, a1, b1, b0 = o_pts[k], o_pts[kn], i_pts[kn], i_pts[k]
        uva0, uva1 = wood_uv(a0[0], a0[1]), wood_uv(a1[0], a1[1])
        uvb1, uvb0 = wood_uv(b1[0], b1[1]), wood_uv(b0[0], b0[1])
        if front:
            append_quad(vertices, indices, a0, a1, b1, b0, uva0, uva1, uvb1, uvb0)
        else:
            append_quad(vertices, indices, a1, a0, b0, b1, uva1, uva0, uvb0, uvb1)

def append_recessed_panel(vertices, indices, x0, y0, x1, y1, z_face, front):
    sign = 1.0 if front else -1.0
    z_trough = z_face - sign * 0.080
    z_Boss = z_face - sign * 0.035
    outer = (x0, y0, x1, y1)
    mid = (x0 + 0.040, y0 + 0.030, x1 - 0.040, y1 - 0.030)
    inner = (x0 + 0.085, y0 + 0.065, x1 - 0.085, y1 - 0.065)
    append_bevel_loop(vertices, indices, outer, mid, z_face, z_trough, front)
    append_bevel_loop(vertices, indices, mid, inner, z_trough, z_Boss, front)
    append_front_quad(vertices, indices, inner[0], inner[1], inner[2], inner[3], z_Boss, front)

def append_door_face(vertices, indices, z_face, front):
    px0, px1 = -0.320, 0.260
    ly0, ly1 = -0.360, 0.020
    uy0, uy1 = 0.140, 0.380
    append_front_quad(vertices, indices, -0.500, -0.500, 0.500, ly0, z_face, front)
    append_front_quad(vertices, indices, -0.500, ly0, px0, ly1, z_face, front)
    append_front_quad(vertices, indices, px1, ly0, 0.500, ly1, z_face, front)
    append_front_quad(vertices, indices, -0.500, ly1, 0.500, uy0, z_face, front)
    append_front_quad(vertices, indices, -0.500, uy0, px0, uy1, z_face, front)
    append_front_quad(vertices, indices, px1, uy0, 0.500, uy1, z_face, front)
    append_front_quad(vertices, indices, -0.500, uy1, 0.500, 0.500, z_face, front)
    append_recessed_panel(vertices, indices, px0, ly0, px1, ly1, z_face, front)
    append_recessed_panel(vertices, indices, px0, uy0, px1, uy1, z_face, front)

def append_door_slab(vertices, indices):
    zf = 0.220
    append_door_face(vertices, indices, zf, True)
    append_door_face(vertices, indices, -zf, False)
    append_quad(
        vertices, indices,
        (-0.500, -0.500, -zf), (-0.500, -0.500, zf), (-0.500, 0.500, zf), (-0.500, 0.500, -zf),
        (0.05, 0.05), (0.12, 0.05), (0.12, 0.82), (0.05, 0.82)
    )
    append_quad(
        vertices, indices,
        (0.500, -0.500, zf), (0.500, -0.500, -zf), (0.500, 0.500, -zf), (0.500, 0.500, zf),
        (0.88, 0.05), (0.95, 0.05), (0.95, 0.82), (0.88, 0.82)
    )
    append_quad(
        vertices, indices,
        (-0.500, 0.500, zf), (0.500, 0.500, zf), (0.500, 0.500, -zf), (-0.500, 0.500, -zf),
        (0.05, 0.78), (0.95, 0.78), (0.95, 0.84), (0.05, 0.84)
    )
    append_quad(
        vertices, indices,
        (-0.500, -0.500, -zf), (0.500, -0.500, -zf), (0.500, -0.500, zf), (-0.500, -0.500, zf),
        (0.05, 0.04), (0.95, 0.04), (0.95, 0.10), (0.05, 0.10)
    )

def append_brass_handles(vertices, indices, source_obj_path):
    if not source_obj_path.exists():
        return
    positions = []
    normals = []
    faces = []
    current_obj = "none"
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
            elif tag == "f" and current_obj == "Entrance_Door_002":
                corners = []
                for token in parts[1:]:
                    idxs = token.split("/")
                    v_idx = int(idxs[0]) - 1
                    n_idx = int(idxs[2]) - 1 if len(idxs) > 2 and idxs[2] else None
                    corners.append((v_idx, n_idx))
                faces.append(corners)
    used_pts = [positions[c[0]] for f in faces for c in f]
    min_x, min_y, min_z, max_x, max_y, max_z = bounds(used_pts)
    sx, sy, sz = max_x - min_x, max_y - min_y, max_z - min_z
    cx, cy, cz = (min_x + max_x) * 0.5, (min_y + max_y) * 0.5, (min_z + max_z) * 0.5
    parent = {}
    def find(x):
        while parent.get(x, x) != x:
            parent[x] = parent.get(parent[x], parent[x])
            x = parent[x]
        return x
    for f in faces:
        r0 = find(f[0][0])
        for v_idx, _ in f[1:]:
            rv = find(v_idx)
            if r0 != rv:
                parent[r0] = rv
                r0 = rv
    comps = {}
    for f in faces:
        comps.setdefault(find(f[0][0]), []).append(f)
    sorted_comps = sorted(comps.items(), key=lambda kv: -len(kv[1]))
    for ci in (0, 1, 6, 7):
        if ci >= len(sorted_comps):
            continue
        for f in sorted_comps[ci][1]:
            for i in range(1, len(f) - 1):
                tri = (f[0], f[i], f[i + 1])
                pts = []
                vns = []
                uvs = []
                for v_idx, n_idx in tri:
                    p = positions[v_idx]
                    nx = (p[0] - cx) / sx
                    ny = (p[1] - cy) / sy
                    nz = (p[2] - cz) / sz
                    pts.append((nx, ny, nz))
                    vn = normalize_vec(normals[n_idx]) if n_idx is not None and n_idx < len(normals) else (0.0, 0.0, 1.0)
                    vns.append(vn)
                    u = 0.10 + ((nx + 0.5) % 1.0) * 0.80
                    v = 0.90 + ((ny + 0.5) % 1.0) * 0.08
                    uvs.append((u, v))
                fn = face_normal(pts[0], pts[1], pts[2])
                safe_vns = tuple(
                    vn if (vn[0] * fn[0] + vn[1] * fn[1] + vn[2] * fn[2]) > 0.35 else fn
                    for vn in vns
                )
                append_tri(vertices, indices, pts[0], pts[1], pts[2], uvs[0], uvs[1], uvs[2], safe_vns)

def prepare_doors(source_obj_path, source_tex_dir, out_dir):
    vertices = []
    indices = []
    append_door_slab(vertices, indices)
    append_brass_handles(vertices, indices, source_obj_path)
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
    if mahogany_path.exists():
        im_wood = Image.open(mahogany_path).convert("RGBA").resize((1024, 1024), Image.LANCZOS)
        if brass_path.exists():
            im_brass = Image.open(brass_path).convert("RGBA").resize((1024, 128), Image.LANCZOS)
            im_wood.paste(im_brass, (0, 896))
        raw_pixels = im_wood.tobytes()
        tex_hdr = struct.pack("<4I", 0x54584554, 1024, 1024, 4)
        tex_path = out_dir / "hospital_door.tex"
        tex_path.write_bytes(tex_hdr + raw_pixels)

if __name__ == "__main__":
    src_obj = pathlib.Path(r"C:\Users\Syrox\Desktop\52-entrance_door\export\Entrance_Door__vray.obj")
    src_tex = pathlib.Path(r"C:\Users\Syrox\Desktop\52-entrance_door\maps")
    dst_dir = pathlib.Path("data/assets/models")
    prepare_doors(src_obj, src_tex, dst_dir)
