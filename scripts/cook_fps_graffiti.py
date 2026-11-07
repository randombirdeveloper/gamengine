import math
import random
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ATLAS_SIZE = 2048
CELL_SIZE = 512
GRID_COUNT = 4
MAGIC = 0x54584554
OUTPUT_TEX = Path("data/assets/textures/fps_graffiti_atlas.tex")
OUTPUT_PNG = Path("data/assets/textures/fps_graffiti_atlas.png")
FONT_CANDIDATES = [
    "C:/Windows/Fonts/impact.ttf",
    "C:/Windows/Fonts/arialbd.ttf",
    "C:/Windows/Fonts/segoeui.ttf"
]

def resolve_font(size):
    for candidate in FONT_CANDIDATES:
        path = Path(candidate)
        if path.exists():
            return ImageFont.truetype(str(path), size)
    return ImageFont.load_default()

def draw_drips(draw, x_base, y_base, count, min_len, max_len):
    for _ in range(count):
        dx = x_base + random.uniform(-15.0, 15.0)
        length = random.uniform(min_len, max_len)
        cur_x = dx
        cur_y = y_base
        steps = int(length / 4.0)
        width = random.uniform(2.0, 5.0)
        for s in range(steps):
            next_x = cur_x + random.uniform(-0.8, 0.8)
            next_y = cur_y + 4.0
            alpha = int(220 * (1.0 - (s / steps) * 0.3))
            color = (random.randint(90, 130), random.randint(4, 12), random.randint(4, 12), alpha)
            draw.line([(cur_x, cur_y), (next_x, next_y)], fill=color, width=max(1, int(width * (1.0 - s / steps))))
            cur_x = next_x
            cur_y = next_y
        drop_r = random.uniform(2.0, 4.5)
        drop_color = (random.randint(80, 110), 4, 4, 240)
        draw.ellipse([cur_x - drop_r, cur_y - drop_r, cur_x + drop_r, cur_y + drop_r], fill=drop_color)

def draw_splatter(draw, cx, cy, count, radius):
    for _ in range(count):
        ang = random.uniform(0.0, math.tau)
        dist = random.uniform(4.0, radius) * random.uniform(0.2, 1.0)
        sx = cx + math.cos(ang) * dist
        sy = cy + math.sin(ang) * dist
        r = random.uniform(1.0, 5.0)
        alpha = random.randint(120, 240)
        c = (random.randint(100, 140), random.randint(6, 16), random.randint(6, 16), alpha)
        draw.ellipse([sx - r, sy - r, sx + r, sy + r], fill=c)

def draw_blood_text(image, text, cx, cy, font_size):
    font = resolve_font(font_size)
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    bbox = sdraw.textbbox((0, 0), text, font=font)
    tw = bbox[2] - bbox[0]
    th = bbox[3] - bbox[1]
    tx = (CELL_SIZE - tw) // 2
    ty = (CELL_SIZE - th) // 2
    offsets = [(-2, -2), (2, -2), (-2, 2), (2, 2), (-3, 0), (3, 0), (0, -3), (0, 3)]
    for ox, oy in offsets:
        c = (random.randint(70, 95), 4, 4, random.randint(140, 200))
        sdraw.text((tx + ox, ty + oy), text, font=font, fill=c)
    main_color = (130, 8, 8, 240)
    sdraw.text((tx, ty), text, font=font, fill=main_color)
    drip_count = max(4, len(text) * 2)
    for _ in range(drip_count):
        dx = random.uniform(tx + 10, tx + tw - 10)
        draw_drips(sdraw, dx, ty + th - random.uniform(0, 10), 1, 30.0, 120.0)
    draw_splatter(sdraw, CELL_SIZE // 2, CELL_SIZE // 2, 60, 220.0)
    image.alpha_composite(scratch, (cx, cy))

def draw_handprint(image, cx, cy, is_left):
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    palm_x = CELL_SIZE // 2
    palm_y = CELL_SIZE // 2 + 30
    palm_rx = 50.0
    palm_ry = 65.0
    for _ in range(12):
        ox = random.uniform(-6.0, 6.0)
        oy = random.uniform(-6.0, 6.0)
        c = (random.randint(85, 120), random.randint(4, 10), random.randint(4, 10), random.randint(180, 230))
        sdraw.ellipse([palm_x - palm_rx + ox, palm_y - palm_ry + oy, palm_x + palm_rx + ox, palm_y + palm_ry + oy], fill=c)
    finger_angles = [-0.45, -0.22, 0.0, 0.22, 0.55] if is_left else [-0.55, -0.22, 0.0, 0.22, 0.45]
    finger_lengths = [95.0, 130.0, 145.0, 125.0, 75.0]
    for ang, flen in zip(finger_angles, finger_lengths):
        fx = palm_x + math.sin(ang) * (palm_ry * 0.7)
        fy = palm_y - math.cos(ang) * (palm_ry * 0.7)
        steps = 14
        r_base = 14.0
        cur_x = fx
        cur_y = fy
        for s in range(steps):
            next_x = fx + math.sin(ang) * (flen * (s + 1) / steps) + random.uniform(-1.5, 1.5)
            next_y = fy - math.cos(ang) * (flen * (s + 1) / steps) + random.uniform(-1.5, 1.5)
            r = max(4.0, r_base * (1.0 - s * 0.04))
            c = (random.randint(90, 135), random.randint(4, 12), random.randint(4, 12), random.randint(190, 240))
            sdraw.ellipse([cur_x - r, cur_y - r, cur_x + r, cur_y + r], fill=c)
            cur_x = next_x
            cur_y = next_y
        draw_drips(sdraw, cur_x, cur_y, 1, 40.0, 130.0)
    draw_drips(sdraw, palm_x - 20, palm_y + 50, 2, 20.0, 80.0)
    draw_drips(sdraw, palm_x + 20, palm_y + 50, 2, 20.0, 80.0)
    draw_splatter(sdraw, palm_x, palm_y, 50, 180.0)
    image.alpha_composite(scratch, (cx, cy))

def draw_wall_drips(image, cx, cy):
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    top_y = 60.0
    for i in range(16):
        hx = 40.0 + i * 28.0 + random.uniform(-6.0, 6.0)
        draw_drips(sdraw, hx, top_y, random.randint(1, 3), 120.0, 380.0)
    draw_splatter(sdraw, CELL_SIZE // 2, int(top_y) + 30, 80, 200.0)
    image.alpha_composite(scratch, (cx, cy))

def draw_claw_scratches(image, cx, cy):
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    offsets = [-80.0, -25.0, 30.0, 85.0]
    for x_off in offsets:
        start_x = CELL_SIZE // 2 + x_off
        start_y = 70.0 + random.uniform(-10.0, 10.0)
        end_x = start_x + random.uniform(30.0, 60.0)
        end_y = 420.0 + random.uniform(-20.0, 20.0)
        for w in [7, 5, 3]:
            c = (random.randint(90, 130), 4, 4, 210)
            sdraw.line([(start_x, start_y), (end_x, end_y)], fill=c, width=w)
        draw_drips(sdraw, end_x, end_y, 2, 20.0, 70.0)
    draw_splatter(sdraw, CELL_SIZE // 2, CELL_SIZE // 2, 50, 180.0)
    image.alpha_composite(scratch, (cx, cy))

def draw_tally_marks(image, cx, cy):
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    base_x = 90.0
    base_y = 130.0
    for g in range(3):
        gx = base_x + g * 120.0
        gy = base_y + g * 60.0
        for i in range(4):
            sx = gx + i * 22.0
            sy = gy
            ey = gy + 110.0
            for w in [5, 3]:
                sdraw.line([(sx, sy), (sx + random.uniform(-2.0, 2.0), ey)], fill=(120, 8, 8, 230), width=w)
            if i % 2 == 0:
                draw_drips(sdraw, sx, ey, 1, 15.0, 50.0)
        sdraw.line([(gx - 10.0, gy + 90.0), (gx + 80.0, gy + 20.0)], fill=(140, 6, 6, 240), width=6)
    draw_splatter(sdraw, CELL_SIZE // 2, CELL_SIZE // 2, 40, 160.0)
    image.alpha_composite(scratch, (cx, cy))

def draw_radial_splatter(image, cx, cy):
    scratch = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    sdraw = ImageDraw.Draw(scratch)
    center_x = CELL_SIZE // 2
    center_y = CELL_SIZE // 2
    for _ in range(16):
        r = random.uniform(15.0, 45.0)
        c = (random.randint(85, 125), 4, 4, random.randint(200, 250))
        sdraw.ellipse([center_x - r, center_y - r, center_x + r, center_y + r], fill=c)
    for _ in range(18):
        ang = random.uniform(0.0, math.tau)
        burst_len = random.uniform(60.0, 190.0)
        cur_x = center_x
        cur_y = center_y
        for step in range(8):
            next_x = cur_x + math.cos(ang) * (burst_len / 8.0) + random.uniform(-2.0, 2.0)
            next_y = cur_y + math.sin(ang) * (burst_len / 8.0) + random.uniform(-2.0, 2.0)
            w = max(1, int(4.0 * (1.0 - step / 8.0)))
            sdraw.line([(cur_x, cur_y), (next_x, next_y)], fill=(110, 6, 6, 210), width=w)
            cur_x = next_x
            cur_y = next_y
        draw_drips(sdraw, cur_x, cur_y, 1, 15.0, 60.0)
    draw_splatter(sdraw, center_x, center_y, 90, 210.0)
    image.alpha_composite(scratch, (cx, cy))

def generate_graffiti_atlas():
    random.seed(42)
    atlas = Image.new("RGBA", (ATLAS_SIZE, ATLAS_SIZE), (0, 0, 0, 0))
    draw_blood_text(atlas, "BEHIND YOU", 0 * CELL_SIZE, 0 * CELL_SIZE, 62)
    draw_blood_text(atlas, "RUN", 1 * CELL_SIZE, 0 * CELL_SIZE, 110)
    draw_blood_text(atlas, "DON'T LOOK", 2 * CELL_SIZE, 0 * CELL_SIZE, 60)
    draw_blood_text(atlas, "NO ESCAPE", 3 * CELL_SIZE, 0 * CELL_SIZE, 62)
    draw_blood_text(atlas, "ARKANDA", 0 * CELL_SIZE, 1 * CELL_SIZE, 74)
    draw_blood_text(atlas, "KACMA", 1 * CELL_SIZE, 1 * CELL_SIZE, 96)
    draw_blood_text(atlas, "BAKMA", 2 * CELL_SIZE, 1 * CELL_SIZE, 90)
    draw_blood_text(atlas, "KURTULUS YOK", 3 * CELL_SIZE, 1 * CELL_SIZE, 52)
    draw_handprint(atlas, 0 * CELL_SIZE, 2 * CELL_SIZE, True)
    draw_handprint(atlas, 1 * CELL_SIZE, 2 * CELL_SIZE, False)
    draw_wall_drips(atlas, 2 * CELL_SIZE, 2 * CELL_SIZE)
    draw_claw_scratches(atlas, 3 * CELL_SIZE, 2 * CELL_SIZE)
    draw_tally_marks(atlas, 0 * CELL_SIZE, 3 * CELL_SIZE)
    draw_radial_splatter(atlas, 1 * CELL_SIZE, 3 * CELL_SIZE)
    draw_blood_text(atlas, "HELP", 2 * CELL_SIZE, 3 * CELL_SIZE, 110)
    draw_blood_text(atlas, "YARDIM", 3 * CELL_SIZE, 3 * CELL_SIZE, 85)
    atlas = atlas.filter(ImageFilter.SMOOTH_MORE)
    OUTPUT_TEX.parent.mkdir(parents=True, exist_ok=True)
    header = struct.pack("<4I", MAGIC, ATLAS_SIZE, ATLAS_SIZE, 4)
    OUTPUT_TEX.write_bytes(header + atlas.tobytes())
    atlas.save(OUTPUT_PNG)
    print(f"Generated {OUTPUT_TEX} and {OUTPUT_PNG} successfully.")

if __name__ == "__main__":
    generate_graffiti_atlas()
