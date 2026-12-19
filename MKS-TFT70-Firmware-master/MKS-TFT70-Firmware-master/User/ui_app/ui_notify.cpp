#include "ui_notify.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_pages.h"
#include "time_tick.h"
#include <string.h>

#define NTF_MS		2200

static char s_msg[40];
static char s_pending[40];
static int s_kind;
static int s_pending_kind;
static volatile int s_pending_set;
static int s_on;
static unsigned s_t0;

/* 阻塞弹窗（串口断开）：不超时，重连后 unblock */
static int s_block;
static char s_block_title[24];
static char s_block_sub[24];
static int s_block_x, s_block_y, s_block_w, s_block_h;

static uint16_t kind_col(int kind)
{
	if (kind == 1) return UI_COL_BTN1;
	if (kind == 2) return UI_COL_BTN3;
	return UI_COL_TITLE2;
}

/* 叠在顶栏内，消失时只重画顶栏，不动下面内容 */
static void draw_banner(void)
{
	int pad = 10, by = 14;
	int bw = UI_LOG_W - pad * 2;
	int bh = UI_TITLE_H - by - 12;

	ui_gfx_round_fill(pad, by, bw, bh, 14, kind_col(s_kind));
	ui_font_draw_center(pad + 6, by + (bh - ui_font_text_h()) / 2,
			    bw - 12, ui_font_text_h() + 4, s_msg, UI_COL_WHITE);
	ui_gfx_restore_window();
}

static void clear_banner(void)
{
	ui_chrome_invalidate();
	ui_chrome_title(0, 0);
	ui_gfx_restore_window();
}

static void draw_block_dlg(void)
{
	int th, y;

	s_block_w = 400;
	s_block_h = 220;
	s_block_x = (UI_LOG_W - s_block_w) / 2;
	s_block_y = (UI_LOG_H - s_block_h) / 2;
	th = ui_font_text_h();

	ui_gfx_round_fill(s_block_x + 2, s_block_y + 3, s_block_w - 2, s_block_h - 2,
			  14, UI_COL_SHADOW);
	ui_gfx_round_fill(s_block_x, s_block_y, s_block_w - 2, s_block_h - 2,
			  14, UI_COL_BTN3);

	y = s_block_y + 56;
	ui_font_draw_center(s_block_x + 10, y, s_block_w - 20, th + 8,
			    s_block_title, UI_COL_WHITE);
	y += th + 28;
	if (s_block_sub[0])
		ui_font_draw_center(s_block_x + 10, y, s_block_w - 20, th + 8,
				    s_block_sub, UI_COL_WHITE);
	ui_gfx_restore_window();
}

void ui_notify_push(const char *msg, int kind)
{
	if (!msg || !msg[0])
		return;
	/* 阻塞弹窗期间不插普通横幅，避免盖住/误消 */
	if (s_block)
		return;
	strncpy(s_pending, msg, sizeof(s_pending) - 1);
	s_pending[sizeof(s_pending) - 1] = 0;
	s_pending_kind = kind;
	s_pending_set = 1;
}

void ui_notify_block(const char *title, const char *sub)
{
	if (!title || !title[0])
		return;
	/* 已在阻塞中：只更新文案缓存，不再重画整窗（防闪烁） */
	if (s_block) {
		strncpy(s_block_title, title, sizeof(s_block_title) - 1);
		s_block_title[sizeof(s_block_title) - 1] = 0;
		if (sub && sub[0]) {
			strncpy(s_block_sub, sub, sizeof(s_block_sub) - 1);
			s_block_sub[sizeof(s_block_sub) - 1] = 0;
		}
		return;
	}
	strncpy(s_block_title, title, sizeof(s_block_title) - 1);
	s_block_title[sizeof(s_block_title) - 1] = 0;
	if (sub && sub[0]) {
		strncpy(s_block_sub, sub, sizeof(s_block_sub) - 1);
		s_block_sub[sizeof(s_block_sub) - 1] = 0;
	} else {
		s_block_sub[0] = 0;
	}
	s_pending_set = 0;
	if (s_on) {
		s_on = 0;
		clear_banner();
	}
	s_block = 1;
	draw_block_dlg();
}

void ui_notify_unblock(void)
{
	const ui_page_vtbl_t *v;

	if (!s_block)
		return;
	s_block = 0;
	/* 整页重画，去掉阻塞窗并恢复可操作界面 */
	v = ui_page_vtbl();
	if (v && v->on_paint)
		v->on_paint();
	else if (s_block_w > 0)
		ui_gfx_fill(s_block_x, s_block_y, s_block_w + 8, s_block_h + 10, UI_COL_BG);
	ui_gfx_restore_window();
}

int ui_notify_blocking(void)
{
	return s_block ? 1 : 0;
}

int ui_notify_active(void)
{
	return (s_on || s_pending_set || s_block) ? 1 : 0;
}

void ui_notify_redraw(void)
{
	/* 阻塞弹窗期间不重画（避免刷窗闪烁），仅维持普通横幅 */
	if (s_block)
		return;
	if (s_on)
		draw_banner();
}

void ui_notify_poll(void)
{
	if (s_block)
		return; /* 弹窗保持不动，不超时、不周期性刷新 */

	if (s_pending_set) {
		s_pending_set = 0;
		strncpy(s_msg, s_pending, sizeof(s_msg) - 1);
		s_msg[sizeof(s_msg) - 1] = 0;
		s_kind = s_pending_kind;
		s_on = 1;
		s_t0 = getTick();
		draw_banner();
	}

	if (!s_on)
		return;
	if (getTickDiff(getTick(), s_t0) < NTF_MS)
		return;
	s_on = 0;
	clear_banner();
}
