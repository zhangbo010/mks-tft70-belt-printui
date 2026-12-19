#!/usr/bin/env python3
import glob, os, sys
from PIL import Image
d = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), 'out')
for f in sorted(glob.glob(os.path.join(d, '*.ppm'))):
    Image.open(f).save(f[:-4] + '.png')
