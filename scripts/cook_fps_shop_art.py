import argparse
import struct
from pathlib import Path
from PIL import Image, ImageOps

NAMES = ("glock", "shotgun", "ak47", "sniper", "ammo_pistol", "ammo_shotgun", "ammo_rifle", "ammo_sniper", "armor_light", "armor_heavy", "medkit")
COLUMNS = 4
ROWS = 3
OUTPUT_SIZE = (512, 256)
MAGIC = 0x54584554


def cook(source, destination):
    image = Image.open(source).convert("RGBA")
    destination.mkdir(parents=True, exist_ok=True)
    for index, name in enumerate(NAMES):
        column, row = index % COLUMNS, index // COLUMNS
        tile = image.crop((column * image.width // COLUMNS, row * image.height // ROWS,
                           (column + 1) * image.width // COLUMNS, (row + 1) * image.height // ROWS))
        bounds = tile.getchannel("A").point(lambda value: 255 if value > 100 else 0).getbbox()
        if bounds:
            tile = tile.crop(bounds)
        tile = ImageOps.contain(tile, (OUTPUT_SIZE[0] - 32, OUTPUT_SIZE[1] - 16), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", OUTPUT_SIZE)
        canvas.alpha_composite(tile, ((OUTPUT_SIZE[0] - tile.width) // 2, (OUTPUT_SIZE[1] - tile.height) // 2))
        (destination / f"fps_shop_{name}.tex").write_bytes(struct.pack("<4I", MAGIC, *OUTPUT_SIZE, 4) + canvas.tobytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    arguments = parser.parse_args()
    cook(arguments.source, arguments.destination)
