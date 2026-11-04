import os
import struct
import pathlib
import hashlib
import json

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

def cook_arms(assets_dir):
    raw_path = assets_dir / "models" / "fps_arms.obj"
    ak_path = assets_dir / "models" / "fps_arms_ak47.obj"
    raw_lines = raw_path.read_text(encoding="utf-8").splitlines()
    ak_lines = ak_path.read_text(encoding="utf-8").splitlines()
    v_raw = [list(map(float, l.split()[1:4])) for l in raw_lines if l.startswith("v ")]
    v_cam = [list(map(float, l.split()[1:4])) for l in ak_lines if l.startswith("v ")]
    vts = [list(map(float, l.split()[1:3])) for l in raw_lines if l.startswith("vt ")]
    v_uv = {i: [0.0, 0.0] for i in range(len(v_cam))}
    for line in raw_lines:
        if line.startswith("f "):
            for tok in line.split()[1:]:
                parts = tok.split("/")
                vi = int(parts[0]) - 1
                if len(parts) > 1 and parts[1]:
                    v_uv[vi] = vts[int(parts[1]) - 1]
    faces = []
    for line in ak_lines:
        if line.startswith("f "):
            faces.append([int(p) - 1 for p in line.split()[1:4]])
    v_nrm = [[0.0, 0.0, 0.0] for _ in range(len(v_cam))]
    for i0, i1, i2 in faces:
        p0, p1, p2 = v_cam[i0], v_cam[i1], v_cam[i2]
        d1 = [p1[a] - p0[a] for a in range(3)]
        d2 = [p2[a] - p0[a] for a in range(3)]
        fn = [d1[1]*d2[2] - d1[2]*d2[1], d1[2]*d2[0] - d1[0]*d2[2], d1[0]*d2[1] - d1[1]*d2[0]]
        for vi in (i0, i1, i2):
            for a in range(3):
                v_nrm[vi][a] += fn[a]
    for vi in range(len(v_nrm)):
        l = (v_nrm[vi][0]**2 + v_nrm[vi][1]**2 + v_nrm[vi][2]**2)**0.5
        v_nrm[vi] = [v_nrm[vi][a]/l for a in range(3)] if l > 1e-6 else [0.0, 1.0, 0.0]
    verts = []
    for vi in range(len(v_cam)):
        pos = v_cam[vi]
        nrm = v_nrm[vi]
        uv = v_uv[vi]
        z = pos[2]
        if v_raw[vi][0] > 0:
            w1 = 1.0 if z <= 0.25 else (0.0 if z >= 0.45 else 1.0 - (z - 0.25) / 0.20)
            verts.append((pos, nrm, uv, (1, 2, 0, 0), (w1, 1.0 - w1, 0.0, 0.0)))
        else:
            w3 = 1.0 if z <= 0.25 else (0.0 if z >= 0.45 else 1.0 - (z - 0.25) / 0.20)
            verts.append((pos, nrm, uv, (3, 4, 0, 0), (w3, 1.0 - w3, 0.0, 0.0)))
    indices = [idx for f in faces for idx in f]
    bounds = calc_bounds(verts)
    submeshes = [(0, len(indices), 0, bounds)]
    cook_skinned_mesh(assets_dir / "models" / "fps_arms.smesh", verts, indices, submeshes, bounds)
    joints = [
        ("root", -1, identity_mat4()),
        ("arm_l", 0, identity_mat4()),
        ("hand_l", 1, identity_mat4()),
        ("arm_r", 0, identity_mat4()),
        ("hand_r", 3, identity_mat4())
    ]
    sockets = [
        ("weapon_socket", 4, identity_mat4()),
        ("support_socket", 2, identity_mat4())
    ]
    cook_skeleton(assets_dir / "models" / "fps_arms.skel", joints, sockets)

def cook_zombie(assets_dir):
    z_path = assets_dir / "models" / "monster_zombie.obj"
    lines = z_path.read_text(encoding="utf-8").splitlines()
    raw_v = [list(map(float, l.split()[1:4])) for l in lines if l.startswith("v ")]
    min_p = [min(v[a] for v in raw_v) for a in range(3)]
    max_p = [max(v[a] for v in raw_v) for a in range(3)]
    extent = max(max_p[a] - min_p[a] for a in range(3))
    center = [(min_p[0] + max_p[0]) / 2, min_p[1], (min_p[2] + max_p[2]) / 2]
    norm_v = [[(v[a] - center[a]) / extent for a in range(3)] for v in raw_v]
    curr_obj = "body"
    v_obj = []
    for l in lines:
        if l.startswith("o "):
            name = l.split()[1].lower()
            curr_obj = "head" if "head" in name or "eye" in name else "body"
        elif l.startswith("v "):
            v_obj.append(curr_obj)
    vts = [list(map(float, l.split()[1:3])) for l in lines if l.startswith("vt ")]
    vns = [list(map(float, l.split()[1:4])) for l in lines if l.startswith("vn ")]
    v_uv = {i: [0.0, 0.0] for i in range(len(norm_v))}
    v_nrm = {i: [0.0, 1.0, 0.0] for i in range(len(norm_v))}
    faces = []
    for l in lines:
        if l.startswith("f "):
            toks = l.split()[1:]
            for tok in toks:
                parts = tok.split("/")
                vi = int(parts[0]) - 1
                if len(parts) > 1 and parts[1]:
                    v_uv[vi] = vts[int(parts[1]) - 1]
                if len(parts) > 2 and parts[2]:
                    v_nrm[vi] = vns[int(parts[2]) - 1]
            faces.append([int(t.split("/")[0]) - 1 for t in toks[:3]])
    verts = []
    for vi in range(len(norm_v)):
        pos, nrm, uv, obj = norm_v[vi], v_nrm[vi], v_uv[vi], v_obj[vi]
        if obj == "head":
            verts.append((pos, nrm, uv, (2, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)))
        else:
            y, x = pos[1], pos[0]
            if y >= 0.55:
                verts.append((pos, nrm, uv, (1, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)))
            elif y <= 0.45:
                if x < -0.02:
                    verts.append((pos, nrm, uv, (3, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)))
                elif x > 0.02:
                    verts.append((pos, nrm, uv, (4, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)))
                else:
                    verts.append((pos, nrm, uv, (3, 4, 0, 0), (0.5, 0.5, 0.0, 0.0)))
            else:
                t = (y - 0.45) / 0.10
                leg = 3 if x < 0.0 else 4
                verts.append((pos, nrm, uv, (1, leg, 0, 0), (t, 1.0 - t, 0.0, 0.0)))
    indices = [idx for f in faces for idx in f]
    bounds = calc_bounds(verts)
    submeshes = [(0, len(indices), 0, bounds)]
    cook_skinned_mesh(assets_dir / "models" / "fps_zombie.smesh", verts, indices, submeshes, bounds)
    joints = [
        ("root", -1, identity_mat4()),
        ("spine", 0, identity_mat4()),
        ("head", 1, identity_mat4()),
        ("leg_l", 0, identity_mat4()),
        ("leg_r", 0, identity_mat4())
    ]
    sockets = [("head_socket", 2, identity_mat4())]
    cook_skeleton(assets_dir / "models" / "fps_zombie.skel", joints, sockets)

def cook_clips(anim_dir):
    arm_idle = [(1, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                     (1.0, (0.0, 0.005, 0.0), (0.01, 0.0, 0.0, 0.9999), (1.0, 1.0, 1.0)),
                     (2.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))]),
                (3, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                     (1.0, (0.0, 0.005, 0.0), (0.01, 0.0, 0.0, 0.9999), (1.0, 1.0, 1.0)),
                     (2.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_idle.sclip", "arms_idle", 2.0, arm_idle, [])

    arm_fire = [(4, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                     (0.04, (0.0, 0.02, -0.04), (0.04, 0.0, 0.0, 0.999), (1.0, 1.0, 1.0)),
                     (0.2, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_fire.sclip", "arms_fire", 0.2, arm_fire, [("muzzle_flash", 1, 0.0)])

    arm_equip = [(3, [(0.0, (0.0, -0.2, -0.1), (-0.2, 0.0, 0.0, 0.98), (1.0, 1.0, 1.0)),
                      (0.5, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_equip.sclip", "arms_equip", 0.5, arm_equip, [("weapon_ready", 2, 0.45)])

    arm_knife = [(4, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                      (0.15, (-0.05, 0.03, 0.1), (0.1, -0.1, 0.0, 0.99), (1.0, 1.0, 1.0)),
                      (0.4, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_knife.sclip", "arms_knife", 0.4, arm_knife, [("knife_strike", 3, 0.15)])

    arm_reload = [(2, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                       (0.4, (0.05, -0.1, -0.05), (0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                       (1.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                       (1.5, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_reload.sclip", "arms_reload", 1.5, arm_reload,
                       [("mag_out", 4, 0.4), ("mag_in", 5, 1.0), ("bolt_ready", 6, 1.3)])

    arm_reach = [(2, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                      (0.4, (0.05, 0.05, 0.25), (0.05, 0.0, 0.0, 0.998), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_reach.sclip", "arms_reach", 0.4, arm_reach, [])

    arm_grasp = [(2, [(0.0, (0.05, 0.05, 0.25), (0.05, 0.0, 0.0, 0.998), (1.0, 1.0, 1.0)),
                      (0.2, (0.05, 0.03, 0.2), (0.02, 0.0, 0.0, 0.999), (1.0, 1.0, 1.0)),
                      (0.5, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_arms_grasp.sclip", "arms_grasp", 0.5, arm_grasp, [("handle_contact", 7, 0.2)])

    z_idle = [(1, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                   (1.5, (0.0, 0.02, 0.0), (0.02, 0.01, 0.0, 0.999), (1.0, 1.0, 1.0)),
                   (3.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_idle.sclip", "zombie_idle", 3.0, z_idle, [])

    z_walk = [(3, [(0.0, (0.0, 0.0, 0.0), (-0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                   (0.4, (0.0, 0.02, 0.05), (0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                   (0.8, (0.0, 0.0, 0.0), (-0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0))]),
              (4, [(0.0, (0.0, 0.0, 0.0), (0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                   (0.4, (0.0, 0.02, 0.05), (-0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                   (0.8, (0.0, 0.0, 0.0), (0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_walk.sclip", "zombie_walk", 0.8, z_walk,
                       [("step_l", 1, 0.2), ("step_r", 2, 0.6)])

    z_chase = [(3, [(0.0, (0.0, 0.0, 0.0), (-0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0)),
                    (0.25, (0.0, 0.04, 0.08), (0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0)),
                    (0.5, (0.0, 0.0, 0.0), (-0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0))]),
               (4, [(0.0, (0.0, 0.0, 0.0), (0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0)),
                    (0.25, (0.0, 0.04, 0.08), (-0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0)),
                    (0.5, (0.0, 0.0, 0.0), (0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_chase.sclip", "zombie_chase", 0.5, z_chase,
                       [("step_l", 1, 0.12), ("step_r", 2, 0.37)])

    z_attack = [(1, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                     (0.2, (0.0, 0.0, -0.05), (-0.08, 0.0, 0.0, 0.996), (1.0, 1.0, 1.0)),
                     (0.4, (0.0, 0.0, 0.12), (0.15, 0.0, 0.0, 0.988), (1.0, 1.0, 1.0)),
                     (0.8, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_attack.sclip", "zombie_attack", 0.8, z_attack, [("attack_hit", 3, 0.4)])

    z_hit = [(1, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                  (0.08, (0.0, 0.0, -0.06), (-0.1, 0.0, 0.0, 0.995), (1.0, 1.0, 1.0)),
                  (0.3, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_hit.sclip", "zombie_hit", 0.3, z_hit, [])

    z_death = [(1, [(0.0, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 1.0)),
                    (0.4, (0.0, -0.3, 0.1), (0.3, 0.0, 0.0, 0.95), (1.0, 1.0, 1.0)),
                    (1.2, (0.0, -0.8, 0.2), (0.7, 0.0, 0.0, 0.71), (1.0, 1.0, 1.0))])]
    cook_skeletal_clip(anim_dir / "fps_zombie_death.sclip", "zombie_death", 1.2, z_death, [("fall_ground", 4, 0.75)])

def write_provenance(manifest_dir, assets_dir):
    prov = {
        "license": "CC-BY-4.0 / Game Engine Asset Pipeline",
        "sources": {
            "fps_arms.obj": hashlib.sha256((assets_dir / "models" / "fps_arms.obj").read_bytes()).hexdigest(),
            "monster_zombie.obj": hashlib.sha256((assets_dir / "models" / "monster_zombie.obj").read_bytes()).hexdigest()
        },
        "cooked": {}
    }
    for p in (assets_dir / "models").glob("fps_*.s*"):
        prov["cooked"][p.name] = hashlib.sha256(p.read_bytes()).hexdigest()
    for p in (assets_dir / "animations").glob("*.sclip"):
        prov["cooked"][p.name] = hashlib.sha256(p.read_bytes()).hexdigest()
    out_path = manifest_dir / "fps_skeletal_provenance.json"
    out_path.write_text(json.dumps(prov, indent=2) + "\n", encoding="utf-8")

def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    assets_dir = root / "data" / "assets"
    cook_arms(assets_dir)
    cook_zombie(assets_dir)
    cook_clips(assets_dir / "animations")
    write_provenance(root / "data" / "manifests", assets_dir)
    print("FPS_SKELETAL_COOKED")

if __name__ == "__main__":
    main()
