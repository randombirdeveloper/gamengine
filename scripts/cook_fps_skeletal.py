import os
import struct
import pathlib

def identity_mat4():
    return [
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0
    ]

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

def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    assets_dir = root / "data" / "assets"

    arms_joints = [
        ("root", -1, identity_mat4()),
        ("arm_l", 0, identity_mat4()),
        ("hand_l", 1, identity_mat4()),
        ("arm_r", 0, identity_mat4()),
        ("hand_r", 3, identity_mat4())
    ]
    arms_sockets = [
        ("weapon_socket", 4, identity_mat4()),
        ("support_socket", 2, identity_mat4())
    ]
    cook_skeleton(assets_dir / "models" / "fps_arms.skel", arms_joints, arms_sockets)

    arms_verts = [
        ((-0.2, -0.2, 0.5), (0.0, 1.0, 0.0), (0.0, 0.0), (1, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)),
        ((0.2, -0.2, 0.5), (0.0, 1.0, 0.0), (1.0, 0.0), (3, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)),
        ((0.0, 0.2, 0.5), (0.0, 1.0, 0.0), (0.5, 1.0), (4, 0, 0, 0), (1.0, 0.0, 0.0, 0.0))
    ]
    arms_indices = [0, 1, 2]
    arms_submeshes = [(0, 3, 0, (-0.2, -0.2, 0.5, 0.2, 0.2, 0.5))]
    arms_bounds = (-0.2, -0.2, 0.5, 0.2, 0.2, 0.5)
    cook_skinned_mesh(assets_dir / "models" / "fps_arms.smesh", arms_verts, arms_indices, arms_submeshes, arms_bounds)

    arms_idle_tracks = [
        (4, [
            (0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
            (1.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))
        ])
    ]
    cook_skeletal_clip(assets_dir / "animations" / "fps_arms_idle.sclip", "arms_idle", 1.0, arms_idle_tracks, [])

    arms_fire_tracks = [
        (4, [
            (0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
            (0.05, (0.0, 0.02, -0.05), (0.05, 0.0, 0.0, 0.9987), (1.0, 1.0, 1.0)),
            (0.2, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))
        ])
    ]
    arms_fire_markers = [("muzzle_flash", 1, 0.0)]
    cook_skeletal_clip(assets_dir / "animations" / "fps_arms_fire.sclip", "arms_fire", 0.2, arms_fire_tracks, arms_fire_markers)

    zombie_joints = [
        ("root", -1, identity_mat4()),
        ("spine", 0, identity_mat4()),
        ("head", 1, identity_mat4()),
        ("leg_l", 0, identity_mat4()),
        ("leg_r", 0, identity_mat4())
    ]
    zombie_sockets = [
        ("head_socket", 2, identity_mat4())
    ]
    cook_skeleton(assets_dir / "models" / "fps_zombie.skel", zombie_joints, zombie_sockets)

    zombie_verts = [
        ((-0.3, 0.0, 0.0), (0.0, 0.0, 1.0), (0.0, 0.0), (1, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)),
        ((0.3, 0.0, 0.0), (0.0, 0.0, 1.0), (1.0, 0.0), (1, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)),
        ((0.0, 1.8, 0.0), (0.0, 0.0, 1.0), (0.5, 1.0), (2, 0, 0, 0), (1.0, 0.0, 0.0, 0.0))
    ]
    zombie_indices = [0, 1, 2]
    zombie_submeshes = [(0, 3, 0, (-0.3, 0.0, 0.0, 0.3, 1.8, 0.0))]
    zombie_bounds = (-0.3, 0.0, 0.0, 0.3, 1.8, 0.0)
    cook_skinned_mesh(assets_dir / "models" / "fps_zombie.smesh", zombie_verts, zombie_indices, zombie_submeshes, zombie_bounds)

    zombie_idle_tracks = [
        (1, [
            (0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
            (1.5, (0.0, 0.05, 0.0), (0.02, 0.0, 0.0, 0.9998), (1.0, 1.0, 1.0)),
            (3.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))
        ])
    ]
    cook_skeletal_clip(assets_dir / "animations" / "fps_zombie_idle.sclip", "zombie_idle", 3.0, zombie_idle_tracks, [])

    zombie_walk_tracks = [
        (3, [
            (0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
            (0.4, (0.0, 0.1, 0.2), (0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
            (0.8, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))
        ])
    ]
    zombie_walk_markers = [("step", 2, 0.4)]
    cook_skeletal_clip(assets_dir / "animations" / "fps_zombie_walk.sclip", "zombie_walk", 0.8, zombie_walk_tracks, zombie_walk_markers)
    print("FPS_SKELETAL_COOKED")

if __name__ == "__main__":
    main()
