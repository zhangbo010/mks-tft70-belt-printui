#include "ui_widget.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "time_tick.h"
#include <stdio.h>
#include <string.h>

#define UI_SLIDER_DRAG_MS	40	/* 滑钮移动节流 */
#define UI_SLIDER_PCT_MS	200	/* 百分比文字单独节流（点阵最耗） */
#define UI_SLIDER_PCT_W		88	/* 轨道前百分比占位 "150%" */

/* ---------- rect ---------- */
int ui_rect_hit(const ui_rect_t *r, int lx, int ly)
{
	if (!r) return 0;
	return (lx >= r->x && lx < r->x + r->w && ly >= r->y && ly < r->y + r->h);
}

void ui_rect_from_cell(int idx, ui_rect_t *r)
{
	int lx, ly, lw, lh;
	ui_gfx_cell(idx, &lx, &ly, &lw, &lh);
	r->x = lx; r->y = ly; r->w = lw; r->h = lh;
}

static uint16_t ui_col_lighten(uint16_t c)
{
	unsigned r = (c >> 11) & 0x1F;
	unsigned g = (c >> 5) & 0x3F;
	unsigned b = c & 0x1F;
	r = r + 4; if (r > 31) r = 31;
	g = g + 8; if (g > 63) g = 63;
	b = b + 4; if (b > 31) b = 31;
	return (uint16_t)((r << 11) | (g << 5) | b);
}

static const uint16_t s_theme[8] = {
	UI_COL_BTN0, UI_COL_BTN1, UI_COL_BTN2, UI_COL_BTN3,
	UI_COL_BTN4, UI_COL_BTN5, UI_COL_BTN6, UI_COL_BTN7
};

uint16_t ui_btn_theme_color(int cell)
{
	if (cell < 0) cell = 0;
	return s_theme[cell & 7];
}

/* ---------- button ---------- */
static void btn_resolve(const ui_btn_t *b, int *lx, int *ly, int *lw, int *lh)
{
	if (b->use_cell) {
		ui_gfx_cell(b->cell, lx, ly, lw, lh);
	} else {
		*lx = b->box.x; *ly = b->box.y; *lw = b->box.w; *lh = b->box.h;
	}
}

void ui_btn_draw(const ui_btn_t *b)
{
	int lx, ly, lw, lh, band, tw, tx, ty, scale;
	uint16_t col;

	if (!b) return;
	btn_resolve(b, &lx, &ly, &lw, &lh);
	col = b->color ? b->color : UI_COL_BTN0;
	scale = b->ascii_big ? 3 : 2;

	/* 轻量绘制：单次圆角填充 + 顶边高光条，去掉阴影叠层 */
	ui_gfx_round_fill(lx, ly, lw - 2, lh - 2, 8, col);
	band = lh / 6;
	if (band < 8) band = 8;
	ui_gfx_fill(lx + 8, ly + 6, lw - 18, band, ui_col_lighten(col));

	if (b->selected)
		ui_gfx_round_rect(lx, ly, lw - 2, lh - 2, 8, 4, UI_COL_ON);

	if (!b->label || !b->label[0])
		return;
	if (b->ascii_big) {
		tw = ui_gfx_text_w(b->label, scale);
		tx = lx + (lw - 2 - tw) / 2;
		ty = ly + (lh - ui_gfx_text_ch(scale)) / 2;
		if (tx < lx + 4) tx = lx + 4;
		ui_gfx_text(tx, ty, b->label, scale, UI_COL_WHITE);
	} else {
		ui_font_draw_center(lx, ly + band, lw - 2, lh - band - 8, b->label, UI_COL_WHITE);
	}
}

int ui_btn_hit(const ui_btn_t *b, int lx, int ly)
{
	int x, y, w, h;
	if (!b) return 0;
	btn_resolve(b, &x, &y, &w, &h);
	return (lx >= x && lx < x + w && ly >= y && ly < y + h);
}

void ui_btn_draw_cell(int cell, const char *label, uint16_t color, int selected, int ascii_big)
{
	ui_btn_t b;
	memset(&b, 0, sizeof(b));
	b.use_cell = 1;
	b.cell = cell;
	b.label = label;
	b.color = color ? color : ui_btn_theme_color(cell);
	b.selected = selected;
	b.ascii_big = ascii_big;
	ui_btn_draw(&b);
}

int ui_btn_hit_grid(int lx, int ly)
{
	int i;
	ui_rect_t r;
	for (i = 0; i < 8; i++) {
		ui_rect_from_cell(i, &r);
		if (ui_rect_hit(&r, lx, ly))
			return i;
	}
	return -1;
}

/* ---------- list ---------- */
#define UI_LIST_BAR_GAP	6

static void list_arrow_up(int cx, int cy, int size, uint16_t color)
{
	int i, half = size / 2;
	for (i = 0; i < size; i++) {
		int w = 1 + (i * half) / (size ? size : 1);
		if (w > half) w = half;
		ui_gfx_fill(cx - w, cy - size / 2 + i, w * 2 + 1, 1, color);
	}
}

static void list_arrow_dn(int cx, int cy, int size, uint16_t color)
{
	int i, half = size / 2;
	for (i = 0; i < size; i++) {
		int w = half - (i * half) / (size ? size : 1);
		if (w < 0) w = 0;
		ui_gfx_fill(cx - w, cy - size / 2 + i, w * 2 + 1, 1, color);
	}
}

static int list_vis_rows(const ui_list_t *list)
{
	int body = list->box.h - list->bar_h - 8;
	int n = body / list->row_h;
	return (n < 1) ? 1 : n;
}

void ui_list_set_scroll(ui_list_t *list, int scroll)
{
	int n, vis;
	if (!list) return;
	n = list->get_count ? list->get_count(list->user) : 0;
	vis = list_vis_rows(list);
	if (scroll < 0) scroll = 0;
	if (n > vis && scroll > n - vis) scroll = n - vis;
	if (n <= vis) scroll = 0;
	list->scroll = scroll;
}

void ui_list_draw(ui_list_t *list)
{
	int lx, ly, lw, lh, body_x, body_w, bar_y;
	int i, n, vis, idx, ry, bw, bx1, bx2, bx3, btn_h, nbtn;
	int is_dir;
	const char *name;
	char line[40];
	char buf[40];

	if (!list) return;
	lx = list->box.x; ly = list->box.y; lw = list->box.w; lh = list->box.h;
	if (list->row_h < 24) list->row_h = 50;
	if (list->bar_h < 40) list->bar_h = 64;

	ui_gfx_round_fill(lx, ly, lw - 2, lh - 2, 8, UI_COL_BTN0);

	body_x = lx + 8;
	body_w = lw - 18;
	bar_y = ly + lh - 2 - list->bar_h - 4;
	n = list->get_count ? list->get_count(list->user) : 0;
	vis = list_vis_rows(list);
	ui_list_set_scroll(list, list->scroll);

	if (n == 0) {
		name = (list->is_busy && list->is_busy(list->user) && list->empty_busy)
			? list->empty_busy
			: (list->empty_idle ? list->empty_idle : "-");
		ui_gfx_text(body_x + 8, ly + 16, name, 2, UI_COL_WHITE);
	} else {
		for (i = 0; i < vis; i++) {
			idx = list->scroll + i;
			if (idx >= n) break;
			ry = ly + 6 + i * list->row_h;
			if (ry + list->row_h - 4 > bar_y) break;
			ui_gfx_fill(body_x, ry, body_w, list->row_h - 4,
				    (i & 1) ? UI_COL_TITLE2 : UI_COL_TITLE);
			is_dir = 0;
			name = list->get_item
				? list->get_item(list->user, idx, buf, (int)sizeof(buf), &is_dir)
				: 0;
			if (!name) name = "-";
			if (is_dir) sprintf(line, "[%s]", name);
			else sprintf(line, "%s", name);
			ui_gfx_text(body_x + 10, ry + (list->row_h - 16) / 2, line, 1, UI_COL_WHITE);
		}
	}

	nbtn = list->show_back ? 3 : 2;
	bw = (lw - 2 - UI_LIST_BAR_GAP * (nbtn + 1)) / nbtn;
	btn_h = list->bar_h - 8;
	bx1 = lx + UI_LIST_BAR_GAP;
	bx2 = bx1 + bw + UI_LIST_BAR_GAP;
	bx3 = bx2 + bw + UI_LIST_BAR_GAP;

	ui_gfx_round_fill(bx1, bar_y, bw, btn_h, 6, UI_COL_BTN1);
	list_arrow_up(bx1 + bw / 2, bar_y + btn_h / 2, 16, UI_COL_WHITE);

	ui_gfx_round_fill(bx2, bar_y, bw, btn_h, 6, UI_COL_BTN2);
	list_arrow_dn(bx2 + bw / 2, bar_y + btn_h / 2, 16, UI_COL_WHITE);

	if (list->show_back) {
		int tw;
		ui_gfx_round_fill(bx3, bar_y, bw, btn_h, 6, UI_COL_BACK);
		/* ASCII 避免中文点阵拖慢列表刷新 */
		tw = ui_gfx_text_w("<<", 2);
		ui_gfx_text(bx3 + (bw - tw) / 2, bar_y + (btn_h - ui_gfx_text_ch(2)) / 2, "<<", 2, UI_COL_WHITE);
	}
}

int ui_list_tap(ui_list_t *list, int lx, int ly)
{
	int bar_y, btn_h, bw, bx1, bx2, bx3, nbtn, n, vis, row, idx;

	if (!list || !ui_rect_hit(&list->box, lx, ly))
		return 0;

	n = list->get_count ? list->get_count(list->user) : 0;
	vis = list_vis_rows(list);
	bar_y = list->box.y + list->box.h - 2 - list->bar_h - 4;
	btn_h = list->bar_h - 8;
	nbtn = list->show_back ? 3 : 2;
	bw = (list->box.w - 2 - UI_LIST_BAR_GAP * (nbtn + 1)) / nbtn;
	bx1 = list->box.x + UI_LIST_BAR_GAP;
	bx2 = bx1 + bw + UI_LIST_BAR_GAP;
	bx3 = bx2 + bw + UI_LIST_BAR_GAP;

	if (ly >= bar_y && ly < bar_y + btn_h) {
		if (lx >= bx1 && lx < bx1 + bw) {
			if (list->scroll > 0) {
				list->scroll--;
				ui_list_draw(list);
			}
		} else if (lx >= bx2 && lx < bx2 + bw) {
			if (n > vis && list->scroll < n - vis) {
				list->scroll++;
				ui_list_draw(list);
			}
		} else if (list->show_back && lx >= bx3 && lx < bx3 + bw) {
			list->scroll = 0;
			if (list->on_back) list->on_back(list->user);
			else ui_list_draw(list);
		}
		return 1;
	}

	row = (ly - list->box.y - 6) / list->row_h;
	if (row < 0 || row >= vis)
		return 1;
	idx = list->scroll + row;
	if (idx >= 0 && idx < n && list->on_item)
		list->on_item(list->user, idx);
	return 1;
}

/* ---------- progress ---------- */
void ui_progress_set(ui_progress_t *p, int value)
{
	if (!p) return;
	if (p->maxv <= 0) p->maxv = 100;
	if (value < 0) value = 0;
	if (value > p->maxv) value = p->maxv;
	p->value = value;
}

static void progress_bar_geom(const ui_progress_t *p, int *lx, int *ly, int *lw, int *lh)
{
	*lx = p->box.x; *ly = p->box.y; *lw = p->box.w; *lh = p->box.h;
	if (p->label && p->label[0]) {
		*ly += ui_font_text_h() + 6;
		*lh -= ui_font_text_h() + 6;
	}
	if (*lh < 16) *lh = 16;
}

void ui_progress_draw_bar(const ui_progress_t *p)
{
	int lx, ly, lw, lh, fill_w, ty;
	char pct[12];
	uint16_t track, fill;

	if (!p) return;
	progress_bar_geom(p, &lx, &ly, &lw, &lh);
	track = p->col_track ? p->col_track : UI_COL_TITLE;
	fill = p->col_fill ? p->col_fill : UI_COL_ON;

	ui_gfx_fill(lx, ly, lw, lh, track);
	fill_w = 0;
	if (p->maxv > 0)
		fill_w = (int)((long)(lw - 8) * p->value / p->maxv);
	if (fill_w > 0)
		ui_gfx_fill(lx + 4, ly + 4, fill_w, lh - 8, fill);

	if (p->show_percent) {
		sprintf(pct, "%d%%", p->maxv > 0 ? (p->value * 100 / p->maxv) : 0);
		ty = ly + (lh - 16) / 2;
		ui_gfx_text(lx + lw / 2 - 24, ty, pct, 1, UI_COL_WHITE);
	}
}

void ui_progress_draw(const ui_progress_t *p)
{
	if (!p) return;
	if (p->label && p->label[0])
		ui_font_draw(p->box.x, p->box.y, p->label, UI_COL_WHITE);
	ui_progress_draw_bar(p);
}

/* ---------- slider ---------- */
void ui_slider_set(ui_slider_t *s, int value)
{
	if (!s) return;
	if (s->maxv <= s->minv) s->maxv = s->minv + 1;
	if (value < s->minv) value = s->minv;
	if (value > s->maxv) value = s->maxv;
	s->value = value;
}

static void slider_track_geom(const ui_slider_t *s, int *track_x, int *track_y, int *track_w, int *track_h)
{
	int lx = s->box.x, ly = s->box.y, lw = s->box.w, lh = s->box.h;
	int left = UI_SLIDER_PCT_W; /* 左侧留给 100% */

	if (s->label && s->label[0]) {
		ly += ui_font_text_h() + 8;
		lh -= ui_font_text_h() + 8;
	}
	*track_h = lh / 3;
	if (*track_h < 12) *track_h = 12;
	if (*track_h > 24) *track_h = 24;
	*track_y = ly + (lh - *track_h) / 2;
	*track_x = lx + left;
	*track_w = lw - left - 12;
	if (*track_w < 40)
		*track_w = 40;
}

static int slider_value_from_x(const ui_slider_t *s, int lx)
{
	int track_x, track_y, track_w, track_h;
	int v, span;

	slider_track_geom(s, &track_x, &track_y, &track_w, &track_h);
	(void)track_y;
	(void)track_h;
	if (track_w < 1) track_w = 1;
	if (lx < track_x) lx = track_x;
	if (lx > track_x + track_w) lx = track_x + track_w;
	span = s->maxv - s->minv;
	if (span < 1) span = 1;
	v = s->minv + (int)((long)(lx - track_x) * span / track_w);
	if (v < s->minv) v = s->minv;
	if (v > s->maxv) v = s->maxv;
	return v;
}

static int slider_knob_x(const ui_slider_t *s, int track_x, int track_w)
{
	int span, fill_w, kx;
	span = s->maxv - s->minv;
	if (span < 1) span = 1;
	fill_w = (int)((long)track_w * (s->value - s->minv) / span);
	kx = track_x + fill_w;
	if (kx < track_x) kx = track_x;
	if (kx > track_x + track_w) kx = track_x + track_w;
	return kx;
}

/* 百分比画在拖拽条前方（左侧），带 %。点阵逐像素，比圆角轨道更耗。 */
static void slider_draw_percent(const ui_slider_t *s)
{
	char val[16];
	int track_x, track_y, track_w, track_h;
	int scale = 2, th, tw, tx, ty;

	slider_track_geom(s, &track_x, &track_y, &track_w, &track_h);
	(void)track_x;
	(void)track_w;
	th = ui_gfx_text_ch(scale);
	sprintf(val, "%d%%", s->value);
	tw = ui_gfx_text_w(val, scale);
	tx = s->box.x + (UI_SLIDER_PCT_W - tw) / 2;
	if (tx < s->box.x + 2)
		tx = s->box.x + 2;
	ty = track_y + (track_h - th) / 2;
	if (ty < s->box.y)
		ty = s->box.y;
	ui_gfx_fill(s->box.x, ty, UI_SLIDER_PCT_W - 4, th + 2, UI_COL_BG);
	ui_gfx_text(tx, ty, val, scale, UI_COL_WHITE);
}

static int slider_clamp_r(int lw, int lh, int want)
{
	int m = lw < lh ? lw : lh;
	if (want < 2) want = 2;
	if (want * 2 > m)
		want = m / 2;
	if (want < 1) want = 1;
	return want;
}

static void slider_knob_size(int track_h, int *knob_d, int *knob_r)
{
	*knob_d = track_h + 10;
	if (*knob_d < 22) *knob_d = 22;
	*knob_r = slider_clamp_r(*knob_d, *knob_d, *knob_d / 2);
}

/* 静态展示/抬起：圆角全量（可稍慢，只画一次） */
static void slider_paint_full(ui_slider_t *s)
{
	int track_x, track_y, track_w, track_h;
	int knob_d, knob_x, fill_w, ky, clear_x, clear_w;
	int track_r, fill_r, knob_r;
	uint16_t track, fill, knob;

	slider_track_geom(s, &track_x, &track_y, &track_w, &track_h);
	track = s->col_track ? s->col_track : UI_COL_TITLE;
	fill = s->col_fill ? s->col_fill : UI_COL_BTN1;
	knob = s->col_knob ? s->col_knob : UI_COL_WHITE;
	slider_knob_size(track_h, &knob_d, &knob_r);
	knob_x = slider_knob_x(s, track_x, track_w);
	ky = track_y + track_h / 2 - knob_d / 2;
	track_r = slider_clamp_r(track_w, track_h, track_h / 2);

	clear_x = track_x - knob_d / 2 - 2;
	clear_w = track_w + knob_d + 4;
	ui_gfx_fill(clear_x, ky - 1, clear_w, knob_d + 2, UI_COL_BG);
	ui_gfx_round_fill(track_x, track_y, track_w, track_h, track_r, track);
	fill_w = knob_x - track_x;
	if (fill_w > 0) {
		fill_r = slider_clamp_r(fill_w, track_h, track_h / 2);
		ui_gfx_round_fill(track_x, track_y, fill_w, track_h, fill_r, fill);
	}
	ui_gfx_round_fill(knob_x - knob_d / 2, ky, knob_d, knob_d, knob_r, knob);
	slider_draw_percent(s);
	s->_kx = knob_x;
}

/* 拖拽：只挪滑钮，不刷百分比文字（文字点阵才是卡顿主因） */
static void slider_paint_drag(ui_slider_t *s)
{
	int track_x, track_y, track_w, track_h;
	int knob_d, knob_r, old_kx, new_kx, ky;
	int x0, x1, erase_x, erase_w;
	uint16_t track, fill, knob;

	slider_track_geom(s, &track_x, &track_y, &track_w, &track_h);
	track = s->col_track ? s->col_track : UI_COL_TITLE;
	fill = s->col_fill ? s->col_fill : UI_COL_BTN1;
	knob = s->col_knob ? s->col_knob : UI_COL_WHITE;
	slider_knob_size(track_h, &knob_d, &knob_r);
	new_kx = slider_knob_x(s, track_x, track_w);
	ky = track_y + track_h / 2 - knob_d / 2;
	old_kx = s->_kx;

	if (old_kx < 0 || new_kx == old_kx) {
		s->_kx = new_kx;
		return;
	}

	erase_x = old_kx - knob_d / 2;
	erase_w = knob_d;
	ui_gfx_fill(erase_x, ky, erase_w, knob_d, UI_COL_BG);
	if (erase_x < track_x + track_w && erase_x + erase_w > track_x) {
		x0 = erase_x < track_x ? track_x : erase_x;
		x1 = erase_x + erase_w;
		if (x1 > track_x + track_w) x1 = track_x + track_w;
		if (x1 > x0) {
			if (x0 < old_kx) {
				int fw = old_kx - x0;
				if (fw > x1 - x0) fw = x1 - x0;
				ui_gfx_fill(x0, track_y, fw, track_h, fill);
				if (x0 + fw < x1)
					ui_gfx_fill(x0 + fw, track_y, x1 - x0 - fw, track_h, track);
			} else {
				ui_gfx_fill(x0, track_y, x1 - x0, track_h, track);
			}
		}
	}

	if (new_kx > old_kx)
		ui_gfx_fill(old_kx, track_y, new_kx - old_kx, track_h, fill);
	else
		ui_gfx_fill(new_kx, track_y, old_kx - new_kx, track_h, track);

	ui_gfx_fill(new_kx - knob_d / 2, ky, knob_d, knob_d, knob);
	s->_kx = new_kx;
}

void ui_slider_draw_bar(const ui_slider_t *s)
{
	if (!s) return;
	slider_paint_full((ui_slider_t *)s);
}

void ui_slider_draw(const ui_slider_t *s)
{
	if (!s) return;
	if (s->label && s->label[0])
		ui_font_draw(s->box.x, s->box.y, s->label, UI_COL_WHITE);
	ui_slider_draw_bar(s);
}

int ui_slider_press(ui_slider_t *s, int lx, int ly)
{
	int v;
	if (!s || !ui_rect_hit(&s->box, lx, ly))
		return 0;
	s->dragging = 1;
	v = slider_value_from_x(s, lx);
	s->value = v;
	s->_tick = getTick();
	if (s->on_change) s->on_change(s->user, v);
	/* 按下画一次圆角+百分比 */
	slider_paint_full(s);
	return 1;
}

int ui_slider_drag(ui_slider_t *s, int lx, int ly)
{
	int v;
	unsigned now;
	(void)ly;
	if (!s || !s->dragging)
		return 0;
	v = slider_value_from_x(s, lx);
	if (v == s->value)
		return 1;
	s->value = v;
	if (s->on_change) s->on_change(s->user, v);
	now = getTick();
	if (s->_tick && getTickDiff(now, s->_tick) < UI_SLIDER_DRAG_MS)
		return 1;
	s->_tick = now;
	slider_paint_drag(s);
	/* 百分比单独低频刷新，避免拖一下刷几十次点阵字 */
	{
		static unsigned pct_tick;
		static int pct_last = -1;
		if (pct_last != s->value &&
		    (!pct_tick || getTickDiff(now, pct_tick) >= UI_SLIDER_PCT_MS)) {
			pct_tick = now;
			pct_last = s->value;
			slider_draw_percent(s);
		}
	}
	return 1;
}

int ui_slider_release(ui_slider_t *s)
{
	if (!s || !s->dragging)
		return 0;
	s->dragging = 0;
	/* 抬起：圆角终态 + 最终百分比 */
	slider_paint_full(s);
	return 1;
}
