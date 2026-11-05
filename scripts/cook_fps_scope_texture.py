import hashlib
import math
import pathlib
import struct
import sys

def generate_scope_texture(width=1024, height=1024):
    cx = (width - 1.0) / 2.0
    cy = (height - 1.0) / 2.0
    radius = min(cx, cy) * 0.96
    vignette_inner = radius * 0.88
    pixels = bytearray(width * height * 4)
    for y in range(height):
        dy = y - cy
        row_offset = y * width * 4
        for x in range(width):
            dx = x - cx
            dist = math.hypot(dx, dy)
            px_idx = row_offset + x * 4
            if dist >= radius:
                pixels[px_idx] = 0
                pixels[px_idx + 1] = 0
                pixels[px_idx + 2] = 0
                pixels[px_idx + 3] = 255
            elif dist > vignette_inner:
                t = (dist - vignette_inner) / (radius - vignette_inner)
                smooth = t * t * (3.0 - 2.0 * t)
                a = int(smooth * 255.0)
                pixels[px_idx] = 0
                pixels[px_idx + 1] = 0
                pixels[px_idx + 2] = 0
                pixels[px_idx + 3] = a
            else:
                is_reticle = False
                abs_x = abs(dx)
                abs_y = abs(dy)
                if (abs_x <= 1.0 and 8.0 <= abs_y <= 380.0) or (abs_y <= 1.0 and 8.0 <= abs_x <= 380.0):
                    is_reticle = True
                elif abs_x <= 2.5 and abs_y <= 2.5 and dist <= 2.0:
                    is_reticle = True
                if not is_reticle:
                    for d in (50, 100, 150, 200, 250, 300):
                        if (abs(abs_x - d) <= 1.0 and abs_y <= 6.0) or (abs(abs_y - d) <= 1.0 and abs_x <= 6.0):
                            is_reticle = True
                            break
                        if (abs(abs_x - (d - 25)) <= 0.8 and abs_y <= 3.0) or (abs(abs_y - (d - 25)) <= 0.8 and abs_x <= 3.0):
                            is_reticle = True
                            break
                if not is_reticle and dy > 40.0:
                    for line_step in range(1, 5):
                        grid_y = 60.0 + line_step * 45.0
                        tick_half_w = 12.0 * line_step
                        if abs(dy - grid_y) <= 0.8 and abs_x <= tick_half_w:
                            is_reticle = True
                            break
                if is_reticle:
                    pixels[px_idx] = 10
                    pixels[px_idx + 1] = 10
                    pixels[px_idx + 2] = 10
                    pixels[px_idx + 3] = 230
                else:
                    pixels[px_idx] = 0
                    pixels[px_idx + 1] = 0
                    pixels[px_idx + 2] = 0
                    pixels[px_idx + 3] = 0
    header = struct.pack("<4I", 0x54584554, width, height, 4)
    return header + pixels

def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    out_dir = root / "data" / "assets" / "textures"
    out_dir.mkdir(parents=True, exist_ok=True)
    out_path = out_dir / "fps_scope_reticle.tex"
    data = generate_scope_texture(1024, 1024)
    out_path.write_bytes(data)
    digest = hashlib.sha256(data).hexdigest()
    print("COOK_FPS_SCOPE_TEXTURE: {} {} bytes sha256={}".format(out_path.name, len(data), digest))

if __name__ == "__main__":
    main()
