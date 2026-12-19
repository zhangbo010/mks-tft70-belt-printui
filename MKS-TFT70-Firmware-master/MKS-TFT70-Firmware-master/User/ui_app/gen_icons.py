# -*- coding: utf-8 -*-
"""Download standard SVG icons (Lucide/MDI via Iconify), rasterize with resvg (AA), emit C arrays."""
from __future__ import annotations

import io
import subprocess
import tempfile
import urllib.request
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent
RESVG = Path(r"C:\Users\Administrator\AppData\Local\Temp\resvg\resvg.exe")
SIZE = 64  # on-screen icon pixel size (logical)
RENDER = 256  # supersample then LANCZOS down for smoother AA

# ui_ico_t name -> iconify "collection:name"
ICONS = [
    ("UP", "lucide:arrow-up"),
    ("DOWN", "lucide:arrow-down"),
    ("REFRESH", "lucide:refresh-cw"),
    ("BACK", "lucide:arrow-left"),
    ("EXTRUDE", "mdi:printer-3d-nozzle-outline"),
    ("TOOL", "lucide:wrench"),
    ("SET", "lucide:settings"),
    ("MORE", "lucide:ellipsis"),
    ("PREHEAT", "lucide:flame"),
    ("MOVE", "lucide:move"),
    ("HOME", "lucide:home"),
    ("LEVEL", "lucide:layers-2"),
    ("FILAMENT", "mdi:postage-stamp"),  # fallback spool-like; try cable
    ("LOAD", "lucide:arrow-down-to-line"),
    ("UNLOAD", "lucide:arrow-up-from-line"),
    ("HEAT", "lucide:thermometer"),
    ("STOP", "lucide:square"),
    ("BED", "lucide:square-stack"),
    ("CLOSE", "lucide:x"),
    ("ALL", "lucide:layout-grid"),
    ("AXIS_X", "lucide:move-horizontal"),
    ("AXIS_Y", "lucide:move-vertical"),
    ("AXIS_Z", "lucide:move-vertical"),
    ("STEP", "lucide:ruler"),
    ("T0", "mdi:printer-3d-nozzle-outline"),
    ("T1", "mdi:printer-3d-nozzle-outline"),
    ("FILE", "lucide:file"),
]

# Prefer better filament icon if available
ICONS = [(n, "mdi:printer-3d" if n == "FILAMENT" else i) for n, i in ICONS]


def fetch_svg(icon_id: str) -> bytes:
    url = f"https://api.iconify.design/{icon_id}.svg"
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 TFT70-IconGen"})
    with urllib.request.urlopen(req, timeout=40) as r:
        svg = r.read().decode("utf-8")
    svg = svg.replace("currentColor", "#FFFFFF")
    if 'width="1em"' in svg:
        svg = svg.replace('width="1em"', 'width="24"').replace('height="1em"', 'height="24"')
    # pad + slightly thicker stroke for TFT readability
    if 'viewBox="0 0 24 24"' in svg:
        svg = svg.replace('viewBox="0 0 24 24"', 'viewBox="-2 -2 28 28"')
    svg = svg.replace('stroke-width="2"', 'stroke-width="2.25"')
    return svg.encode("utf-8")


def rasterize(svg: bytes) -> Image.Image:
    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        svg_path = td / "in.svg"
        png_path = td / "out.png"
        svg_path.write_bytes(svg)
        subprocess.check_call(
            [str(RESVG), "-w", str(RENDER), "-h", str(RENDER), str(svg_path), str(png_path)],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        im = Image.open(png_path).convert("RGBA")
    # downscale with LANCZOS for smooth edges
    im = im.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
    return im


def to_alpha4(im: Image.Image) -> bytes:
    """Pack 4-bit alpha, 2 pixels/byte, row-major."""
    a = im.split()[3]
    pix = list(a.getdata())
    out = bytearray()
    for i in range(0, len(pix), 2):
        a0 = pix[i] >> 4
        a1 = pix[i + 1] >> 4 if i + 1 < len(pix) else 0
        out.append((a0 << 4) | a1)
    return bytes(out)


def main() -> None:
    if not RESVG.exists():
        raise SystemExit(f"resvg missing: {RESVG}")

    arrays = []
    decls = []
    table = []
    preview_dir = ROOT / "_icon_preview"
    preview_dir.mkdir(exist_ok=True)

    for name, icon_id in ICONS:
        print(f"fetch {name} <- {icon_id}")
        try:
            svg = fetch_svg(icon_id)
        except Exception as e:
            print(f"  FAIL {e}, try lucide:circle")
            svg = fetch_svg("lucide:circle")
        im = rasterize(svg)
        im.save(preview_dir / f"{name}.png")
        data = to_alpha4(im)
        sym = f"ui_ico_bmp_{name.lower()}"
        decls.append(f"extern const uint8_t {sym}[];")
        hexes = ", ".join(f"0x{b:02X}" for b in data)
        arrays.append(
            f"const uint8_t {sym}[{len(data)}] = {{\n\t{hexes}\n}};\n"
        )
        table.append((name, sym, len(data)))

    h = ROOT / "ui_icon_data.h"
    c = ROOT / "ui_icon_data.c"
    h.write_text(
        "#ifndef UI_ICON_DATA_H\n"
        "#define UI_ICON_DATA_H\n\n"
        "#include <stdint.h>\n\n"
        f"#define UI_ICO_BMP_SIZE\t{SIZE}\n"
        "#define UI_ICO_BMP_STRIDE\t((UI_ICO_BMP_SIZE + 1) / 2)\n\n"
        + "\n".join(decls)
        + "\n\n#endif\n",
        encoding="utf-8",
    )
    c.write_text(
        '#include "ui_icon_data.h"\n\n' + "\n".join(arrays),
        encoding="utf-8",
    )
    print("wrote", h.name, c.name, "icons", len(ICONS), "size", SIZE)
    print("preview", preview_dir)


if __name__ == "__main__":
    main()
