# -*- coding: utf-8 -*-
from pathlib import Path

def blank():
	return [0] * 32

def set_px(g, x, y):
	if 0 <= x < 16 and 0 <= y < 32:
		g[y] |= (0x8000 >> x)

def fill_circ(g, cx, cy, r):
	for y in range(32):
		for x in range(16):
			if (x - cx) ** 2 + (y - cy) ** 2 <= r * r + 0.5:
				set_px(g, x, y)

def thick_line(g, x0, y0, x1, y1, t=2):
	steps = max(abs(x1 - x0), abs(y1 - y0), 1)
	for i in range(steps + 1):
		x = x0 + (x1 - x0) * i / steps
		y = y0 + (y1 - y0) * i / steps
		for dy in range(-t, t + 1):
			for dx in range(-t, t + 1):
				if dx * dx + dy * dy <= t * t + 1:
					set_px(g, int(round(x + dx)), int(round(y + dy)))

def digit_oval(g):
	cx, cy = 7.5, 15.5
	rx, ry = 5.5, 12.5
	for y in range(32):
		for x in range(16):
			nx = (x - cx) / rx
			ny = (y - cy) / ry
			d = (nx * nx + ny * ny) ** 0.5
			if 0.72 <= d <= 1.05:
				set_px(g, x, y)

glyphs = {}
glyphs[' '] = blank()
g = blank(); digit_oval(g); glyphs['0'] = g
g = blank(); thick_line(g, 8, 4, 8, 27, 2); thick_line(g, 5, 7, 8, 4, 2); thick_line(g, 4, 27, 12, 27, 2); glyphs['1'] = g
g = blank()
cx, cy, rx, ry = 7.5, 9, 5.5, 6
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.7 <= d <= 1.05 and y <= 12:
			set_px(g, x, y)
thick_line(g, 12, 12, 3, 27, 2); thick_line(g, 3, 27, 13, 27, 2); glyphs['2'] = g
g = blank()
cx, cy, rx, ry = 7.5, 9, 5.5, 5.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.7 <= d <= 1.05 and x >= 6:
			set_px(g, x, y)
cx, cy, rx, ry = 7.5, 22, 5.5, 6
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.7 <= d <= 1.05 and x >= 5:
			set_px(g, x, y)
glyphs['3'] = g
g = blank(); thick_line(g, 10, 4, 10, 27, 2); thick_line(g, 10, 4, 3, 18, 2); thick_line(g, 3, 18, 13, 18, 2); glyphs['4'] = g
g = blank(); thick_line(g, 4, 4, 12, 4, 2); thick_line(g, 4, 4, 4, 14, 2); thick_line(g, 4, 14, 10, 14, 2)
cx, cy, rx, ry = 8, 21, 5.2, 6.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.7 <= d <= 1.05 and (x >= 5 or y >= 18):
			set_px(g, x, y)
glyphs['5'] = g
g = blank()
cx, cy, rx, ry = 7.5, 15.5, 5.5, 12.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.72 <= d <= 1.05 and (x <= 9 or y >= 14):
			set_px(g, x, y)
cx, cy, rx, ry = 7.5, 20, 4.2, 5.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.65 <= d <= 1.05:
			set_px(g, x, y)
glyphs['6'] = g
g = blank(); thick_line(g, 3, 4, 13, 4, 2); thick_line(g, 13, 4, 6, 27, 2); glyphs['7'] = g
g = blank()
for cy, ry in [(9.5, 5.8), (21.5, 6.2)]:
	cx, rx = 7.5, 5.2
	for y in range(32):
		for x in range(16):
			nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
			if 0.68 <= d <= 1.05:
				set_px(g, x, y)
glyphs['8'] = g
g = blank()
cx, cy, rx, ry = 7.5, 15.5, 5.5, 12.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.72 <= d <= 1.05 and (x >= 6 or y <= 16):
			set_px(g, x, y)
cx, cy, rx, ry = 7.5, 11, 4.2, 5.5
for y in range(32):
	for x in range(16):
		nx = (x - cx) / rx; ny = (y - cy) / ry; d = (nx * nx + ny * ny) ** 0.5
		if 0.65 <= d <= 1.05:
			set_px(g, x, y)
glyphs['9'] = g
g = blank(); fill_circ(g, 4, 8, 2); fill_circ(g, 11, 23, 2); thick_line(g, 12, 5, 3, 26, 2); glyphs['%'] = g
g = blank(); fill_circ(g, 7, 26, 2); glyphs['.'] = g
g = blank(); fill_circ(g, 7, 10, 2); fill_circ(g, 7, 22, 2); glyphs[':'] = g
g = blank(); thick_line(g, 3, 15, 12, 15, 2); glyphs['-'] = g
g = blank(); thick_line(g, 2, 5, 13, 5, 2); thick_line(g, 7, 5, 7, 27, 2); glyphs['T'] = g
g = blank(); thick_line(g, 3, 5, 12, 27, 2); thick_line(g, 12, 5, 3, 27, 2); glyphs['X'] = g
g = blank(); thick_line(g, 3, 5, 7, 15, 2); thick_line(g, 12, 5, 7, 15, 2); thick_line(g, 7, 15, 7, 27, 2); glyphs['Y'] = g
g = blank(); thick_line(g, 3, 5, 12, 5, 2); thick_line(g, 12, 5, 3, 27, 2); thick_line(g, 3, 27, 12, 27, 2); glyphs['Z'] = g
g = blank(); thick_line(g, 7, 8, 7, 23, 2); thick_line(g, 2, 15, 12, 15, 2); glyphs['+'] = g

order = list('0123456789.:- %TXYZ+')
# fix space in order - use explicit
order = ['0','1','2','3','4','5','6','7','8','9','.',':','-',' ','%','T','X','Y','Z','+']

out = Path(__file__).with_name('ui_font16.c')
lines = []
lines.append('/* Auto-generated smooth 16x32 ASCII (digits / TXYZ / %%) */\n')
lines.append('#include <stdint.h>\n\n')
lines.append('const uint16_t ui_font16x32[][32] = {\n')
for ch in order:
	g = glyphs[ch]
	lines.append('  { /* %r */\n' % ch)
	for row in range(32):
		lines.append('    0x%04Xu%s\n' % (g[row] & 0xFFFF, ',' if row < 31 else ''))
	lines.append('  },\n')
lines.append('};\n')
out.write_text(''.join(lines), encoding='utf-8')
print('wrote', out, out.stat().st_size)
