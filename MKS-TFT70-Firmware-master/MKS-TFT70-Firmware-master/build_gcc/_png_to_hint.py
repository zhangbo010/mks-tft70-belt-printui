# Just verify PNG exists and size; full RGB565 cannot fit in 512KB flash.
from pathlib import Path
try:
    from PIL import Image
except ImportError:
    import subprocess
    subprocess.check_call(["python", "-m", "pip", "install", "pillow", "-q"])
    from PIL import Image

src = Path(r"C:\Users\Administrator\.cursor\projects\e-4lianxuprint-MKS-TFT70-Firmware-master-MKS-TFT70-Firmware-master\assets\tft70_test_800x480.png")
img = Image.open(src).convert("RGB").resize((800, 480))
out = Path(__file__).resolve().parents[1] / "build_gcc" / "tft70_test_800x480.bin"
# write RGB565 little-endian for optional SPI/SD use (768000 bytes)
raw = bytearray()
for y in range(480):
    for x in range(800):
        r, g, b = img.getpixel((x, y))
        c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        raw.append(c & 0xFF)
        raw.append((c >> 8) & 0xFF)
out.write_bytes(raw)
print("wrote", out, "bytes", len(raw))
