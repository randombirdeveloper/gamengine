import argparse
import hashlib
import json
import math
import pathlib
import struct


def vector_sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def normal(a, b):
    value = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    length = math.sqrt(sum(x * x for x in value))
    return tuple(x / length for x in value) if length else (0.0, 1.0, 0.0)


def bounds(vertices):
    return tuple(min(v[axis] for v in vertices) for axis in range(3)) + tuple(max(v[axis] for v in vertices) for axis in range(3))


def cook(source, destination, palette, normalize, texture_files):
    tile = 128 if texture_files else 8
    positions, normals, coordinates, faces = [], [], [], []
    materials = ["default"]
    material = 0
    for line in source.read_text(encoding="utf-8").splitlines():
        values = line.split()
        if not values:
            continue
        if values[0] == "v":
            positions.append(tuple(map(float, values[1:4])))
        elif values[0] == "vn":
            normals.append(tuple(map(float, values[1:4])))
        elif values[0] == "vt":
            coordinates.append(tuple(map(float, values[1:3])))
        elif values[0] == "usemtl":
            if values[1] not in materials:
                materials.append(values[1])
            material = materials.index(values[1])
        elif values[0] == "f":
            corners = []
            for token in values[1:]:
                indices = token.split("/")
                limits = (len(positions), len(coordinates), len(normals))
                corner = tuple((int(value) - 1 if int(value) > 0 else limits[axis] + int(value)) if value else None for axis, value in enumerate(indices))
                corners.append(corner)
            for index in range(1, len(corners) - 1):
                faces.append((material, (corners[0], corners[index], corners[index + 1])))
    minimum, maximum = bounds(positions)[:3], bounds(positions)[3:]
    extent = max(b - a for a, b in zip(minimum, maximum))
    if normalize:
        center = ((minimum[0] + maximum[0]) / 2, minimum[1], (minimum[2] + maximum[2]) / 2)
        positions = [tuple((v[a] - center[a]) / extent for a in range(3)) for v in positions]
    vertices, submeshes = [], []
    for slot in sorted(set(m for m, _ in faces)):
        first = len(vertices)
        for material, corners in faces:
            if material != slot:
                continue
            triangle = [positions[c[0]] for c in corners]
            face_normal = normal(vector_sub(triangle[1], triangle[0]), vector_sub(triangle[2], triangle[0]))
            for corner, position in zip(corners, triangle):
                vertex_normal = normals[corner[2]] if len(corner) > 2 and corner[2] is not None else face_normal
                uv = coordinates[corner[1]] if len(corner) > 1 and corner[1] is not None else (position[0], position[1])
                uv = ((uv[0] % 1.0 * (tile - 2) + 1) / tile, (slot * tile + uv[1] % 1.0 * (tile - 2) + 1) / (len(materials) * tile))
                tangent = normal((0.0, 0.0, 1.0), vertex_normal)
                vertices.append(position + vertex_normal + tangent + (1.0,) + uv)
        submeshes.append((first, len(vertices) - first, slot) + bounds([v[:3] for v in vertices[first:]]))
    if len(submeshes) > 32:
        raise ValueError("Mesh exceeds existing material capacity")
    blob = struct.pack("<8s4I6f", b"MESH3D01", 1, len(vertices), len(vertices), len(submeshes), *bounds(positions))
    blob += b"".join(struct.pack("<12f", *v) for v in vertices)
    blob += struct.pack("<" + "I" * len(vertices), *range(len(vertices)))
    blob += b"".join(struct.pack("<3I6f", *s) for s in submeshes)
    destination.write_bytes(blob)
    pixels = bytearray()
    textures = {}
    for key, file in texture_files.items():
        texture = source.with_name(file).read_bytes()
        width, height = struct.unpack_from("<2I", texture, 4)
        textures[key] = (width, height, texture[16:])
    for y in range(len(materials) * tile):
        name = materials[y // tile]
        color = palette.get(name, palette["default"])
        for x in range(tile):
            if name in textures:
                width, height, data = textures[name]
                u = max(0, min(width - 1, int((x - 1) / (tile - 2) * (width - 1))))
                v = max(0, min(height - 1, int((y % tile - 1) / (tile - 2) * (height - 1))))
                pixels.extend(data[(v * width + u) * 4:(v * width + u) * 4 + 4])
            else:
                shade = 0.90 + ((x * 13 + y * 7) % 11) / 100
                pixels.extend([min(255, int(c * shade)) for c in color] + [255])
    destination.with_suffix(".tex").write_bytes(struct.pack("<4I", 0x54584554, tile, len(materials) * tile, 4) + pixels)
    return dict(source=source.name, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                file=destination.name, sha256=hashlib.sha256(blob).hexdigest(), vertices=len(vertices),
                materials=materials, generated_normals=not bool(normals), generated_uv=not bool(coordinates))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[1])
    options = parser.parse_args()
    root = options.root
    profile = json.loads((root / "data/manifests/fps_static_cook.json").read_text())
    reports = []
    for asset in profile["assets"]:
        directory = root / "data/assets/models"
        reports.append(cook(directory / asset["source"], directory / asset["output"], asset["palette"], asset["normalize"], asset.get("textures", {})))
    (root / "data/manifests/fps_static_cook_report.json").write_text(json.dumps(reports, indent=2) + "\n")


if __name__ == "__main__":
    main()
