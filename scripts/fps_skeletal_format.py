import struct

def identity_mat4():
    return [
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0
    ]

def calc_bounds(verts):
    return (
        min(v[0][0] for v in verts),
        min(v[0][1] for v in verts),
        min(v[0][2] for v in verts),
        max(v[0][0] for v in verts),
        max(v[0][1] for v in verts),
        max(v[0][2] for v in verts)
    )

def cook_skeleton(path, joints, sockets):
    hdr = struct.pack("<8s4I", b"SKEL0001", 1, len(joints), len(sockets), 0)
    body = bytearray(hdr)
    for name, parent_idx, inv_bind in joints:
        name_bytes = name.encode("utf-8")[:31].ljust(32, b"\x00")
        body.extend(name_bytes)
        body.extend(struct.pack("<i", parent_idx))
        body.extend(struct.pack("<16f", *inv_bind))
    for name, j_idx, rel_xf in sockets:
        name_bytes = name.encode("utf-8")[:31].ljust(32, b"\x00")
        body.extend(name_bytes)
        body.extend(struct.pack("<I", j_idx))
        body.extend(struct.pack("<16f", *rel_xf))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(body)

def cook_skinned_mesh(path, vertices, indices, submeshes, bounds):
    hdr = struct.pack("<8s4I6f", b"SKMS0001", 1, len(vertices), len(indices), len(submeshes), *bounds)
    body = bytearray(hdr)
    for pos, nrm, uv, j_idx, j_w in vertices:
        body.extend(struct.pack("<3f", *pos))
        body.extend(struct.pack("<3f", *nrm))
        body.extend(struct.pack("<2f", *uv))
        body.extend(struct.pack("<4B", *j_idx))
        body.extend(struct.pack("<4f", *j_w))
    for idx in indices:
        body.extend(struct.pack("<I", idx))
    for first_idx, idx_count, mat_slot, sub_bounds in submeshes:
        body.extend(struct.pack("<3I6f", first_idx, idx_count, mat_slot, *sub_bounds))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(body)

def cook_skeletal_clip(path, name, duration, tracks, markers):
    name_bytes = name.encode("utf-8")[:31].ljust(32, b"\x00")
    hdr = struct.pack("<8sI32sfII", b"SACL0001", 1, name_bytes, duration, len(tracks), len(markers))
    body = bytearray(hdr)
    for j_idx, keyframes in tracks:
        body.extend(struct.pack("<2I", j_idx, len(keyframes)))
        for t, pos, rot, scale in keyframes:
            body.extend(struct.pack("<f3f4f3f", t, *pos, *rot, *scale))
    for m_name, ev_id, m_time in markers:
        m_name_bytes = m_name.encode("utf-8")[:31].ljust(32, b"\x00")
        body.extend(m_name_bytes)
        body.extend(struct.pack("<If", ev_id, m_time))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(body)

