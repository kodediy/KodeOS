#!/usr/bin/env python3
"""The launcher's folder art: one colour emoji a folder, as RGB565A8 C images.

    tools/folder_art.py                  write glyphs/kgui_folder_<key>.c and kgui_folder_art.{h,c}
    tools/folder_art.py --check          exit 1 when a file on disk is not what this script draws
    tools/folder_art.py --sheet OUT.png  also write the review sheet
    tools/folder_art.py --png DIR        also write each image as DIR/<key>.png

Each folder (the keys of s_art, kgui_group.c) wears an emoji of Microsoft's
Fluent Emoji, the Flat style (https://github.com/microsoft/fluentui-emoji,
MIT): a picture in its own colours, which a person tells apart at a glance.
The sources are glyphs/assets/folder_<key>.svg, one a folder, on a 32 x 32
grid. The image is the emoji alone, on transparent, and that is how a folder
stands on the page. The screen draws the Off Grey disc under the folder in
focus only, dark so that every colour of an emoji stands off it.

Two drawings wear a lighter colour than Fluent's, out of the violets of the
same set. Music is #c790f1 and not #402a32, which reads at 1.6:1 on the black
page and 1.1:1 on the disc. Maker's plug is #8d65c5 and not #533566, at 2.1:1
and 1.4:1.

Each is drawn at 8x and brought down in premultiplied alpha, so an edge
against the transparent ground stays clean and the alpha stays straight. Fully
transparent pixels are written as 0.

The colour goes out in 16 bits, the glass's own depth, so a picture takes 6,912
bytes and not ARGB8888's 9,216 and the screen shows the same.

Needs cairosvg and Pillow, and an interpreter that keeps DYLD_* for cairosvg,
as tools/glyphgen.py explains:

    DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib \\
        /Library/Developer/CommandLineTools/usr/bin/python3 -B tools/folder_art.py

The C files are checked in, so building never needs any of this.
"""
import argparse
import io
import sys
from pathlib import Path

import cairosvg
from PIL import Image, ImageDraw, ImageFont

KGUI = Path(__file__).resolve().parent.parent
OUT = KGUI / "glyphs"
SRC = OUT / "assets"
SIZE = 48
SS = 8
DISC = (0x2A, 0x2A, 0x2A)     # Off Grey, the disc's colour: the sheet only
BRAND_FONT = Path(__file__).resolve().parents[3] / "sdk/components/kui/fonts/assets/Outfit-Bold.ttf"

# key -> (the title, the emoji's name in Fluent Emoji)
ART = {
    "games": ("Games", "Video game"),
    "tools": ("Tools", "Hammer and wrench"),
    "communication": ("Communication", "Speech balloon"),
    "wireless": ("Wireless", "Antenna bars"),
    "creative": ("Creative", "Artist palette"),
    "maker": ("Maker", "Electric plug"),
    "ai": ("AI", "Sparkles"),
    "sensors": ("Sensors", "Thermometer"),
    "radio": ("Radio", "Satellite antenna"),
    "security": ("Security", "Shield"),
    "music": ("Music", "Musical notes"),
    "camera": ("Camera", "Camera"),
    "robotics": ("Robotics", "Robot"),
    "home": ("Home", "House"),
    "health": ("Health", "Red heart"),
    "navigation": ("Navigation", "Round pushpin"),
    "time": ("Time", "Hourglass not done"),
    "productivity": ("Productivity", "Clipboard"),
    "education": ("Education", "Open book"),
    "developer": ("Developer", "Laptop"),
    "all": ("All", "Card file box"),
}


def render(key):
    """A folder's emoji as a 48 x 48 RGBA picture in straight alpha."""
    px = SIZE * SS
    png = cairosvg.svg2png(url=str(SRC / f"folder_{key}.svg"), output_width=px, output_height=px)
    big = Image.open(io.BytesIO(png)).convert("RGBA")
    small = big.convert("RGBa").resize((SIZE, SIZE), Image.BOX).convert("RGBA")
    data = bytearray(small.tobytes())
    for i in range(0, len(data), 4):
        if data[i + 3] == 0:
            data[i:i + 3] = b"\0\0\0"
    return Image.frombytes("RGBA", small.size, bytes(data))


def c_image(key, image):
    """The picture as a C image: the colour in RGB565, low byte first, then the alpha, LVGL's RGB565A8."""
    sym = f"kgui_folder_{key}"
    rgba = image.tobytes()
    colour = bytearray()
    for i in range(0, len(rgba), 4):
        r, g, b = rgba[i:i + 3]
        colour += ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3).to_bytes(2, "little")
    stride = SIZE * 2
    lines = [colour[i:i + stride] for i in range(0, len(colour), stride)]
    alpha = rgba[3::4]
    lines += [alpha[i:i + SIZE] for i in range(0, len(alpha), SIZE)]
    rows = ["    " + ",".join(f"0x{v:02x}" for v in line) + "," for line in lines]
    return f'''/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Written by tools/folder_art.py: never by hand. */
#include "lvgl.h"

static const LV_ATTRIBUTE_MEM_ALIGN uint8_t {sym}_map[] = {{
''' + "\n".join(rows) + f'''
}};

const lv_image_dsc_t {sym} = {{
  .header = {{
    .magic = LV_IMAGE_HEADER_MAGIC,
    .cf = LV_COLOR_FORMAT_RGB565A8,
    .flags = 0,
    .w = {SIZE},
    .h = {SIZE},
    .stride = {stride},
    .reserved_2 = 0,
  }},
  .data_size = sizeof({sym}_map),
  .data = {sym}_map,
  .reserved = NULL,
}};
'''


def header_text():
    return f'''/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_folder_art.h
 * @brief The launcher's folder art: one colour emoji a folder.
 *
 * Generated by tools/folder_art.py. Do not edit.
 */
#ifndef KGUI_FOLDER_ART_H
#define KGUI_FOLDER_ART_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {{
#endif

/**
 * @brief A folder's art.
 *
 * @param key The folder's key in s_art (kgui_group.c), such as `games`.
 * @return Its image, or NULL when there is no folder of that key.
 */
const lv_image_dsc_t *kgui_folder_art(const char *key);

#ifdef __cplusplus
}}
#endif

#endif /* KGUI_FOLDER_ART_H */
'''


def source_text():
    externs = "\n".join(f"extern const lv_image_dsc_t kgui_folder_{k}; /**< {v[1]}. */" for k, v in ART.items())
    rows = "\n".join(f'    {{ "{k}", &kgui_folder_{k} }},' for k in ART)
    return f'''/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kgui_folder_art.c
 * @brief The folder art by key.
 *
 * Generated by tools/folder_art.py. Do not edit.
 */
#include "kgui_folder_art.h"

#include <stddef.h>
#include <string.h>

{externs}

/** @brief A folder's key and its image. */
typedef struct {{
    const char           *key;   /**< The folder's key in s_art (kgui_group.c). */
    const lv_image_dsc_t *image; /**< Its art. */
}} folder_art_t;

static const folder_art_t s_folders[] = {{
{rows}
}};

const lv_image_dsc_t *kgui_folder_art(const char *key)
{{
    const lv_image_dsc_t *image = NULL;

    if ( NULL != key )
    {{
        for ( size_t i = 0U; (i < (sizeof(s_folders) / sizeof(s_folders[0]))) && (NULL == image); ++i )
        {{
            if ( strcmp(key, s_folders[i].key) == 0 )
            {{
                image = s_folders[i].image;
            }}
        }}
    }}
    return image;
}}
'''


def font(size):
    """The kit's Outfit Bold for the sheet's names when it is there, any font when not."""
    try:
        return ImageFont.truetype(str(BRAND_FONT), size)
    except OSError:
        return ImageFont.load_default()


def disc_tile(image, scale):
    """A folder on its 80 px disc, at a scale, drawn the way the screen does."""
    d = 80 * scale
    aa = 4
    tile = Image.new("L", (d * aa, d * aa), 0)
    ImageDraw.Draw(tile).ellipse((0, 0, d * aa - 1, d * aa - 1), fill=255)
    out = Image.new("RGBA", (d, d), (0, 0, 0, 255))
    out.paste(Image.new("RGBA", (d, d), DISC + (255,)), (0, 0), tile.resize((d, d), Image.LANCZOS))
    art = image.resize((SIZE * scale, SIZE * scale), Image.NEAREST) if scale > 1 else image
    pos = (d - art.width) // 2
    out.alpha_composite(art, (pos, pos))
    return out


def sheet(images, path):
    """Every folder at real size with its name and, under them, at twice the size."""
    cols = 7
    cell_1, row_1 = 124, 124
    cell_2, row_2 = 184, 200
    pad = 24
    width = pad * 2 + cols * cell_2
    rows = (len(images) + cols - 1) // cols
    height = pad * 2 + rows * row_1 + rows * row_2 + pad
    page = Image.new("RGBA", (width, height), (0, 0, 0, 255))
    draw = ImageDraw.Draw(page)
    small = font(15)
    for i, (key, image) in enumerate(images.items()):
        x = pad + (i % cols) * cell_2 + (cell_2 - cell_1) // 2
        y = pad + (i // cols) * row_1
        page.alpha_composite(disc_tile(image, 1), (x + (cell_1 - 80) // 2, y))
        name = ART[key][0]
        draw.text((x + cell_1 // 2, y + 90), name, font=small, fill=(230, 226, 222, 255), anchor="ma")
        x = pad + (i % cols) * cell_2
        y = pad + rows * row_1 + pad + (i // cols) * row_2
        page.alpha_composite(disc_tile(image, 2), (x + (cell_2 - 160) // 2, y))
        draw.text((x + cell_2 // 2, y + 168), name, font=small, fill=(230, 226, 222, 255), anchor="ma")
    page.convert("RGB").save(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--sheet", type=Path)
    ap.add_argument("--png", type=Path)
    args = ap.parse_args()
    images = {k: render(k) for k in ART}
    jobs = [(OUT / f"kgui_folder_{k}.c", c_image(k, im)) for k, im in images.items()]
    jobs.append((OUT / "kgui_folder_art.h", header_text()))
    jobs.append((OUT / "kgui_folder_art.c", source_text()))
    if args.check:
        stale = [p for p, text in jobs if not p.exists() or p.read_text() != text]
        for p in stale:
            print(f"{p.relative_to(KGUI)} is stale: run tools/folder_art.py")
        return 1 if stale else 0
    for path, text in jobs:
        path.write_text(text)
    if args.png:
        args.png.mkdir(parents=True, exist_ok=True)
        for k, im in images.items():
            im.save(args.png / f"{k}.png")
    if args.sheet:
        sheet(images, args.sheet)
    print(f"wrote {len(images)} folders and kgui_folder_art.{{h,c}}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
