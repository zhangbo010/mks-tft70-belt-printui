#include "ui_icon.h"
#include "ui_icon_data.h"
#include "ui_gfx.h"

typedef struct {
	const uint8_t *bmp;
} ui_ico_entry_t;

static const ui_ico_entry_t s_map[] = {
	{ 0 }, /* NONE */
	{ ui_ico_bmp_up },
	{ ui_ico_bmp_down },
	{ ui_ico_bmp_refresh },
	{ ui_ico_bmp_back },
	{ ui_ico_bmp_extrude },
	{ ui_ico_bmp_tool },
	{ ui_ico_bmp_set },
	{ ui_ico_bmp_more },
	{ ui_ico_bmp_preheat },
	{ ui_ico_bmp_move },
	{ ui_ico_bmp_home },
	{ ui_ico_bmp_level },
	{ ui_ico_bmp_filament },
	{ ui_ico_bmp_load },
	{ ui_ico_bmp_unload },
	{ ui_ico_bmp_heat },
	{ ui_ico_bmp_stop },
	{ ui_ico_bmp_bed },
	{ ui_ico_bmp_close },
	{ ui_ico_bmp_all },
	{ ui_ico_bmp_axis_x },
	{ ui_ico_bmp_axis_y },
	{ ui_ico_bmp_axis_z },
	{ ui_ico_bmp_step },
	{ ui_ico_bmp_t0 },
	{ ui_ico_bmp_t1 },
	{ ui_ico_bmp_file },
	{ ui_ico_bmp_infinity },
};

static uint16_t blend565(uint16_t ink, uint16_t bg, unsigned a4)
{
	unsigned ir, ig, ib, br, bgc, bb, r, g, b;

	if (a4 >= 15)
		return ink;
	if (a4 == 0)
		return bg;

	ir = (ink >> 11) & 0x1F;
	ig = (ink >> 5) & 0x3F;
	ib = ink & 0x1F;
	br = (bg >> 11) & 0x1F;
	bgc = (bg >> 5) & 0x3F;
	bb = bg & 0x1F;

	r = (br * (15 - a4) + ir * a4) / 15;
	g = (bgc * (15 - a4) + ig * a4) / 15;
	b = (bb * (15 - a4) + ib * a4) / 15;
	return (uint16_t)((r << 11) | (g << 5) | b);
}

static unsigned sample_a4(const uint8_t *bmp, int x, int y)
{
	int idx = y * UI_ICO_BMP_SIZE + x;
	uint8_t b = bmp[idx >> 1];
	if (idx & 1)
		return b & 0x0F;
	return b >> 4;
}

/* 区域平均采样，缩小时保留抗锯齿 */
static unsigned sample_a4_box(const uint8_t *bmp, int x0, int y0, int x1, int y1)
{
	int x, y, sum = 0, n = 0;
	if (x1 <= x0) x1 = x0 + 1;
	if (y1 <= y0) y1 = y0 + 1;
	if (x1 > UI_ICO_BMP_SIZE) x1 = UI_ICO_BMP_SIZE;
	if (y1 > UI_ICO_BMP_SIZE) y1 = UI_ICO_BMP_SIZE;
	for (y = y0; y < y1; y++) {
		for (x = x0; x < x1; x++) {
			sum += (int)sample_a4(bmp, x, y);
			n++;
		}
	}
	if (n <= 0) return 0;
	return (unsigned)((sum + n / 2) / n);
}

static void blit_icon(int dx, int dy, int dw, int dh, const uint8_t *bmp,
		      uint16_t ink, uint16_t bg)
{
	int y, x, run_x, run_a, a, sx0, sy0, sx1, sy1;
	uint16_t col;

	if (!bmp || dw <= 0 || dh <= 0)
		return;

	for (y = 0; y < dh; y++) {
		sy0 = (y * UI_ICO_BMP_SIZE) / dh;
		sy1 = ((y + 1) * UI_ICO_BMP_SIZE) / dh;
		run_x = -1;
		run_a = -1;
		for (x = 0; x <= dw; x++) {
			if (x < dw) {
				sx0 = (x * UI_ICO_BMP_SIZE) / dw;
				sx1 = ((x + 1) * UI_ICO_BMP_SIZE) / dw;
				a = (int)sample_a4_box(bmp, sx0, sy0, sx1, sy1);
			} else {
				a = -2; /* flush */
			}
			if (a == run_a && x < dw)
				continue;
			if (run_a > 0 && run_x >= 0) {
				col = blend565(ink, bg, (unsigned)run_a);
				ui_gfx_fill(dx + run_x, dy + y, x - run_x, 1, col);
			}
			run_x = x;
			run_a = a;
		}
	}
}

void ui_icon_draw_box(int lx, int ly, int lw, int lh, ui_ico_t id,
		      uint16_t ink, uint16_t bg)
{
	const uint8_t *bmp;
	int size, ox, oy;

	if (id <= UI_ICO_NONE || (int)id >= (int)(sizeof(s_map) / sizeof(s_map[0])))
		return;
	bmp = s_map[id].bmp;
	if (!bmp || lw < 8 || lh < 8)
		return;

	/* Fit inside box with padding, keep square */
	size = (lw < lh ? lw : lh) * 78 / 100;
	if (size < 20)
		size = (lw < lh ? lw : lh) - 2;
	/* 不放大，避免近邻放大发糊/发块；盒大则居中原尺寸 */
	if (size > UI_ICO_BMP_SIZE)
		size = UI_ICO_BMP_SIZE;

	ox = lx + (lw - size) / 2;
	oy = ly + (lh - size) / 2;
	blit_icon(ox, oy, size, size, bmp, ink, bg);
}
