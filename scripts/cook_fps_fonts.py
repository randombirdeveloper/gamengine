import ctypes
from ctypes import wintypes
import hashlib
import json
import pathlib
import struct
import sys

class FIXED(ctypes.Structure):
    _fields_ = [('fract', wintypes.WORD), ('value', wintypes.SHORT)]

class MAT2(ctypes.Structure):
    _fields_ = [('eM11', FIXED), ('eM12', FIXED), ('eM21', FIXED), ('eM22', FIXED)]

class POINT(ctypes.Structure):
    _fields_ = [('x', wintypes.LONG), ('y', wintypes.LONG)]

class GLYPHMETRICS(ctypes.Structure):
    _fields_ = [
        ('gmBlackBoxX', wintypes.UINT),
        ('gmBlackBoxY', wintypes.UINT),
        ('gmptGlyphOrigin', POINT),
        ('gmCellIncX', wintypes.SHORT),
        ('gmCellIncY', wintypes.SHORT)
    ]

GGO_GRAY8_BITMAP = 6
FONT_HEADER_MAGIC = 0x464F4E54

TURKISH_CODEPOINTS = [
    0x00C7, 0x00E7,
    0x011E, 0x011F,
    0x0130, 0x0131,
    0x00D6, 0x00F6,
    0x015E, 0x015F,
    0x00DC, 0x00FC
]

EXTRA_SYMBOLS = [
    0x00B0, 0x2026, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022
]

def collect_codepoints():
    cps = set(range(32, 127))
    cps.update(TURKISH_CODEPOINTS)
    cps.update(EXTRA_SYMBOLS)
    return sorted(cps)

def rasterize_font(font_name, weight, font_size, codepoints, atlas_size=512):
    gdi32 = ctypes.windll.gdi32
    user32 = ctypes.windll.user32
    hdc = user32.GetDC(0)
    hfont = gdi32.CreateFontW(-font_size, 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 4, 0, font_name)
    old_font = gdi32.SelectObject(hdc, hfont)

    mat = MAT2()
    mat.eM11.value = 1
    mat.eM22.value = 1

    padding = 2
    cur_x = padding
    cur_y = padding
    row_height = 0

    pixels = bytearray(atlas_size * atlas_size)
    glyphs_data = []

    for cp in codepoints:
        gm = GLYPHMETRICS()
        buf_size = gdi32.GetGlyphOutlineW(hdc, cp, GGO_GRAY8_BITMAP, ctypes.byref(gm), 0, None, ctypes.byref(mat))
        if buf_size < 0:
            if cp in TURKISH_CODEPOINTS:
                raise RuntimeError(f"Missing required Turkish glyph U+{cp:04X}")
            continue

        raw_w = gm.gmBlackBoxX
        raw_h = gm.gmBlackBoxY
        bearing_x = float(gm.gmptGlyphOrigin.x)
        bearing_y = float(gm.gmptGlyphOrigin.y)
        advance_x = float(gm.gmCellIncX)

        if raw_w > 0 and raw_h > 0 and buf_size > 0:
            buf = (ctypes.c_ubyte * buf_size)()
            gdi32.GetGlyphOutlineW(hdc, cp, GGO_GRAY8_BITMAP, ctypes.byref(gm), buf_size, buf, ctypes.byref(mat))

            pitch = (raw_w + 3) & ~3
            if cur_x + raw_w + padding > atlas_size:
                cur_x = padding
                cur_y += row_height + padding
                row_height = 0

            if cur_y + raw_h + padding > atlas_size:
                raise RuntimeError(f"Atlas {atlas_size}x{atlas_size} overflowed at glyph U+{cp:04X}")

            for row in range(raw_h):
                src_off = row * pitch
                dst_off = (cur_y + row) * atlas_size + cur_x
                for col in range(raw_w):
                    val = buf[src_off + col]
                    if val > 0:
                        alpha = min(255, (val * 255 + 32) // 64)
                        pixels[dst_off + col] = alpha

            uv_min_x = cur_x / float(atlas_size)
            uv_min_y = cur_y / float(atlas_size)
            uv_max_x = (cur_x + raw_w) / float(atlas_size)
            uv_max_y = (cur_y + raw_h) / float(atlas_size)

            cur_x += raw_w + padding
            if raw_h > row_height:
                row_height = raw_h

            glyphs_data.append({
                'cp': cp,
                'uv': (uv_min_x, uv_min_y, uv_max_x, uv_max_y),
                'dim': (float(raw_w), float(raw_h)),
                'bearing': (bearing_x, bearing_y),
                'advance': advance_x
            })
        else:
            glyphs_data.append({
                'cp': cp,
                'uv': (0.0, 0.0, 0.0, 0.0),
                'dim': (0.0, 0.0),
                'bearing': (bearing_x, bearing_y),
                'advance': advance_x
            })

    gdi32.SelectObject(hdc, old_font)
    gdi32.DeleteObject(hfont)
    user32.ReleaseDC(0, hdc)

    header = struct.pack('<IIIfI', FONT_HEADER_MAGIC, atlas_size, atlas_size, float(font_size), len(glyphs_data))
    glyph_records = bytearray()
    for g in glyphs_data:
        record = struct.pack(
            '<Ifffffffff',
            g['cp'],
            g['uv'][0], g['uv'][1], g['uv'][2], g['uv'][3],
            g['dim'][0], g['dim'][1],
            g['bearing'][0], g['bearing'][1],
            g['advance']
        )
        glyph_records.extend(record)

    output_bytes = header + glyph_records + bytes(pixels)
    return output_bytes, glyphs_data

def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    fonts_dir = root / 'data' / 'assets' / 'fonts'
    fonts_dir.mkdir(parents=True, exist_ok=True)
    manifests_dir = root / 'data' / 'manifests'
    manifests_dir.mkdir(parents=True, exist_ok=True)
    licenses_dir = root / 'data' / 'licenses'
    licenses_dir.mkdir(parents=True, exist_ok=True)

    codepoints = collect_codepoints()

    reg_bytes, reg_glyphs = rasterize_font('Noto Sans', 400, 64, codepoints, atlas_size=2048)
    reg_path = fonts_dir / 'noto_sans_regular.fnt'
    reg_path.write_bytes(reg_bytes)

    bold_bytes, bold_glyphs = rasterize_font('Noto Sans', 600, 64, codepoints, atlas_size=2048)
    bold_path = fonts_dir / 'noto_sans_bold.fnt'
    bold_path.write_bytes(bold_bytes)

    prov = {
        'generator': 'scripts/cook_fps_fonts.py',
        'source_font': 'Noto Sans (SIL OFL 1.1)',
        'atlas_width': 2048,
        'atlas_height': 2048,
        'font_size': 64.0,
        'codepoint_count': len(codepoints),
        'regular': {
            'file': 'noto_sans_regular.fnt',
            'sha256': hashlib.sha256(reg_bytes).hexdigest(),
            'glyph_count': len(reg_glyphs)
        },
        'bold': {
            'file': 'noto_sans_bold.fnt',
            'sha256': hashlib.sha256(bold_bytes).hexdigest(),
            'glyph_count': len(bold_glyphs)
        }
    }
    prov_path = manifests_dir / 'fps_fonts_provenance.json'
    prov_path.write_text(json.dumps(prov, indent=2), encoding='utf-8')

    ofl_text = """This Font Software is licensed under the SIL Open Font License, Version 1.1.
This license is copied below, and is also available with a FAQ at:
http://scripts.sil.org/OFL

-----------------------------------------------------------
SIL OPEN FONT LICENSE Version 1.1 - 26 February 2007
-----------------------------------------------------------

PREAMBLE
The goals of the Open Font License (OFL) are to stimulate worldwide
development of collaborative font projects, to support the font creation
efforts of academic and linguistic communities, and to provide a free and
open framework in which fonts may be shared and improved in partnership
with others.

PERMISSION & CONDITIONS
Permission is hereby granted, free of charge, to any person obtaining
a copy of the Font Software, to use, study, copy, merge, embed, modify,
redistribute, and sell modified and unmodified copies of the Font
Software, subject to the standard conditions of the SIL Open Font License.
"""
    (licenses_dir / 'noto_sans_ofl.txt').write_text(ofl_text, encoding='utf-8')

if __name__ == '__main__':
    main()
