import json
import math
import pathlib
import struct


def read_positions(path):
    return [tuple(map(float, line.split()[1:4])) for line in path.read_text().splitlines() if line.startswith("v ")]


def verify(root):
    directory = root / "data/assets/models"
    profile = json.loads((root / "data/manifests/fps_static_cook.json").read_text())
    checked = 0
    for asset in profile["assets"]:
        if "normalization_reference" not in asset:
            continue
        body = read_positions(directory / asset["normalization_reference"])
        magazine = read_positions(directory / asset["source"])
        minimum = [min(vertex[axis] for vertex in body) for axis in range(3)]
        maximum = [max(vertex[axis] for vertex in body) for axis in range(3)]
        center = [(minimum[0] + maximum[0]) / 2, minimum[1], (minimum[2] + maximum[2]) / 2]
        extent = max(maximum[axis] - minimum[axis] for axis in range(3))
        data = (directory / asset["output"]).read_bytes()
        count = struct.unpack_from("<I", data, 12)[0]
        actual = [struct.unpack_from("<3f", data, 48 + index * 48) for index in range(count)]
        for axis in range(3):
            expected_min = (min(vertex[axis] for vertex in magazine) - center[axis]) / extent
            expected_max = (max(vertex[axis] for vertex in magazine) - center[axis]) / extent
            actual_min = min(vertex[axis] for vertex in actual)
            actual_max = max(vertex[axis] for vertex in actual)
            if not math.isclose(expected_min, actual_min, abs_tol=1e-6) or not math.isclose(expected_max, actual_max, abs_tol=1e-6):
                raise ValueError("Magazine does not share its weapon frame: " + asset["output"])
        checked += 1
    if checked != 3:
        raise ValueError("Missing detachable magazine frame checks")
    print("FPS_WEAPON_FRAMES_PASSED: three magazines share body origin and scale")


if __name__ == "__main__":
    verify(pathlib.Path(__file__).resolve().parents[1])
