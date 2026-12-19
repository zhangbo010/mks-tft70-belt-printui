#ifndef UI_WIDGET_H
#define UI_WIDGET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========== 通用矩形 ========== */
typedef struct {
	int x, y, w, h;
} ui_rect_t;

int  ui_rect_hit(const ui_rect_t *r, int lx, int ly);
void ui_rect_from_cell(int idx, ui_rect_t *r);

/* ========== 按钮（宫格 / 自由矩形） ========== */
typedef struct {
	ui_rect_t box;		/* 自由坐标；若 use_cell 则忽略 */
	int use_cell;		/* 1=用 2x4 宫格 idx */
	int cell;		/* 0..7 */
	const char *label;
	uint16_t color;
	int selected;		/* 倒角绿框 */
	int ascii_big;		/* 1=大号 ASCII，0=字库(GBK) */
} ui_btn_t;

void ui_btn_draw(const ui_btn_t *b);
int  ui_btn_hit(const ui_btn_t *b, int lx, int ly);

/* 快捷：画/点宫格按钮 */
void ui_btn_draw_cell(int cell, const char *label, uint16_t color, int selected, int ascii_big);
int  ui_btn_hit_grid(int lx, int ly); /* 0..7 / -1 */
uint16_t ui_btn_theme_color(int cell);

/* ========== 列表框 ========== */
typedef struct ui_list_s ui_list_t;

struct ui_list_s {
	ui_rect_t box;
	int row_h;
	int bar_h;		/* 底栏高度，含上下翻页+返回 */
	int scroll;
	int show_back;		/* 底栏是否显示返回 */

	int (*get_count)(void *user);
	/* 填 buf，返回显示串；dir 非 0 表示目录 */
	const char *(*get_item)(void *user, int index, char *buf, int buflen, int *is_dir);
	void (*on_item)(void *user, int index);
	void (*on_back)(void *user);
	void *user;

	/* 空列表提示（GBK） */
	const char *empty_busy;
	const char *empty_idle;
	int (*is_busy)(void *user);
};

void ui_list_draw(ui_list_t *list);
/* 点击处理：1=已消费 */
int  ui_list_tap(ui_list_t *list, int lx, int ly);
void ui_list_set_scroll(ui_list_t *list, int scroll);

/* ========== 进度条 ========== */
typedef struct {
	ui_rect_t box;
	int value;		/* 0 .. max */
	int maxv;		/* 默认 100 */
	uint16_t col_track;
	uint16_t col_fill;
	const char *label;	/* 可选，画在条上方 */
	int show_percent;	/* 1=显示百分比 ASCII */
} ui_progress_t;

void ui_progress_draw(const ui_progress_t *p);
void ui_progress_draw_bar(const ui_progress_t *p); /* 仅刷条，不画中文标签 */
void ui_progress_set(ui_progress_t *p, int value);

/* ========== 拖拽条（滑块） ========== */
typedef struct {
	ui_rect_t box;
	int value;
	int minv;
	int maxv;
	int dragging;
	uint16_t col_track;
	uint16_t col_fill;
	uint16_t col_knob;
	const char *label;	/* 可选 */
	void (*on_change)(void *user, int value);
	void *user;
	/* 内部：加速拖拽重绘，调用方勿改 */
	int _kx;
	unsigned _tick;
} ui_slider_t;

void ui_slider_draw(const ui_slider_t *s);
void ui_slider_draw_bar(const ui_slider_t *s); /* 仅刷轨道/滑块 */
void ui_slider_set(ui_slider_t *s, int value);
/* 触摸：press/drag/release，返回 1=已消费 */
int  ui_slider_press(ui_slider_t *s, int lx, int ly);
int  ui_slider_drag(ui_slider_t *s, int lx, int ly);
int  ui_slider_release(ui_slider_t *s);

#ifdef __cplusplus
}
#endif

#endif
