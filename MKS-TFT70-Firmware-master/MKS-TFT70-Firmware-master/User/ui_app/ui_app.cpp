#include "ui_app.h"

#if UI_APP_NEW

#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_pages.h"
#include "ui_marlin.h"
#include "ui_beep.h"
#include "ui_notify.h"
#include "ui_str.h"
#include "draw_ui.h"
#include "ili9320.h"
#include "GUI.h"
#include "at24cxx.h"
#include "time_tick.h"

extern volatile int16_t logo_time;

static int s_pressed;
static int s_press_lx, s_press_ly;
static int s_drag_lx, s_drag_ly;
static unsigned s_press_t0;
static int s_touch_need_idle; /* 粘连：强制抬起后先吞掉一段时间的按下 */

#define CAL_M		70
#define CAL_FLAG	0xC2u	/* EEPROM：ADC→逻辑两点校准（C1 为旧版无效数据） */

/* 两点 ADC → 逻辑坐标，不走 emWin 的 XY 对调 / Y 翻转 */
static int s_cal_ok;
static int s_ax0, s_ay0, s_ax1, s_ay1;
static int s_lx0, s_ly0, s_lx1, s_ly1;
static int s_ax_is_ly; /* 1：ADC-X 对应逻辑 Y（长边） */

static int cal_read_raw(int *ax, int *ay)
{
	unsigned short x, y;

	if (!GUI_TOUCH_X_MeasureXY(&x, &y))
		return 0;
	if (x <= 50 || y <= 50 || x >= 4060 || y >= 4060)
		return 0;
	*ax = (int)x;
	*ay = (int)y;
	return 1;
}

static void cal_wait_idle(void)
{
	int ax, ay;

	while (cal_read_raw(&ax, &ay))
		HAL_Delay(10);
	HAL_Delay(80);
}

static void cal_wait_adc(int *ax, int *ay)
{
	int sx, sy, n, x, y;

	cal_wait_idle();
	for (;;) {
		sx = 0;
		sy = 0;
		n = 0;
		while (cal_read_raw(&x, &y)) {
			sx += x;
			sy += y;
			n++;
			if (n >= 16)
				break;
			HAL_Delay(4);
		}
		if (n >= 8) {
			*ax = sx / n;
			*ay = sy / n;
			cal_wait_idle();
			return;
		}
		HAL_Delay(10);
	}
}

static int cal_lerp(int a, int a0, int a1, int v0, int v1)
{
	long da = (long)a1 - (long)a0;

	if (da == 0)
		return v0;
	return v0 + (int)(((long)(a - a0) * (v1 - v0)) / da);
}

static void cal_map(int ax, int ay, int *lx, int *ly)
{
	int x, y;

	if (s_ax_is_ly) {
		y = cal_lerp(ax, s_ax0, s_ax1, s_ly0, s_ly1);
		x = cal_lerp(ay, s_ay0, s_ay1, s_lx0, s_lx1);
	} else {
		x = cal_lerp(ax, s_ax0, s_ax1, s_lx0, s_lx1);
		y = cal_lerp(ay, s_ay0, s_ay1, s_ly0, s_ly1);
	}
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x >= UI_LOG_W) x = UI_LOG_W - 1;
	if (y >= UI_LOG_H) y = UI_LOG_H - 1;
	*lx = x;
	*ly = y;
}

static void cal_draw_target(int lx, int ly, const char *label)
{
	int th = ui_font_text_h();

	ui_gfx_clear(UI_COL_BG);
	ui_gfx_fill(lx - 48, ly - 2, 96, 5, UI_COL_WHITE);
	ui_gfx_fill(lx - 2, ly - 48, 5, 96, UI_COL_WHITE);
	ui_gfx_round_rect(lx - 22, ly - 22, 44, 44, 22, 2, UI_COL_ON);
	ui_font_draw_center(0, UI_LOG_H / 2 - th - 8, UI_LOG_W, th + 8,
			    "TAP CROSS", UI_COL_WHITE);
	ui_font_draw_center(0, UI_LOG_H / 2 + 8, UI_LOG_W, th + 8,
			    label, UI_COL_ON);
	ui_gfx_restore_window();
}

static int cal_commit(void)
{
	int dax, day;

	s_lx0 = CAL_M;
	s_ly0 = CAL_M;
	s_lx1 = UI_LOG_W - 1 - CAL_M;
	s_ly1 = UI_LOG_H - 1 - CAL_M;
	dax = s_ax1 - s_ax0;
	day = s_ay1 - s_ay0;
	if (dax < 0) dax = -dax;
	if (day < 0) day = -day;
	if (dax < 200 && day < 200)
		return 0;
	s_ax_is_ly = (dax >= day) ? 1 : 0;
	s_cal_ok = 1;
	return 1;
}

static void cal_save(void)
{
	bakup_cfg_inf(BAK_TOUCH_ADJ_XMIN_ID, (uint32_t)s_ax0);
	bakup_cfg_inf(BAK_TOUCH_ADJ_XMAX_ID, (uint32_t)s_ax1);
	bakup_cfg_inf(BAK_TOUCH_ADJ_YMIN_ID, (uint32_t)s_ay0);
	bakup_cfg_inf(BAK_TOUCH_ADJ_YMAX_ID, (uint32_t)s_ay1);
	bakup_cfg_inf(BAK_TOUCH_ADJ_FLAG_ID, CAL_FLAG);
}

static int cal_load(void)
{
	uint8_t flag = 0;
	int32_t ax0 = 0, ax1 = 0, ay0 = 0, ay1 = 0;

	HAL::AT24CXX_Read(BAK_TOUCH_ADJ_FLAG_ADDR, &flag, 1);
	if (flag != CAL_FLAG)
		return 0;
	HAL::AT24CXX_Read(BAK_TOUCH_ADJ_XMIN_ADDR, (uint8_t *)&ax0, 4);
	HAL::AT24CXX_Read(BAK_TOUCH_ADJ_XMAX_ADDR, (uint8_t *)&ax1, 4);
	HAL::AT24CXX_Read(BAK_TOUCH_ADJ_YMIN_ADDR, (uint8_t *)&ay0, 4);
	HAL::AT24CXX_Read(BAK_TOUCH_ADJ_YMAX_ADDR, (uint8_t *)&ay1, 4);
	s_ax0 = (int)ax0;
	s_ax1 = (int)ax1;
	s_ay0 = (int)ay0;
	s_ay1 = (int)ay1;
	return cal_commit();
}

void ui_touch_calibrate(void)
{
	s_cal_ok = 0;
	s_lx0 = CAL_M;
	s_ly0 = CAL_M;
	s_lx1 = UI_LOG_W - 1 - CAL_M;
	s_ly1 = UI_LOG_H - 1 - CAL_M;

	cal_draw_target(s_lx0, s_ly0, "1 / 2");
	cal_wait_adc(&s_ax0, &s_ay0);
	ui_beep_ok();

	cal_draw_target(s_lx1, s_ly1, "2 / 2");
	cal_wait_adc(&s_ax1, &s_ay1);
	ui_beep_ok();

	if (cal_commit())
		cal_save();
}

void ui_app_init(void)
{
	disp_state = PRINT_READY_UI;
	logo_time = 0;
	LCD_setWindowArea(0, 0, UI_PHYS_W, UI_PHYS_H);

	ui_gfx_init();
	ui_beep_init();
	s_pressed = 0;
	if (!cal_load())
		ui_touch_calibrate();
	ui_marlin_sd_request();
	ui_page_goto(UI_PAGE_HOME);
}

void ui_app_poll(void)
{
	GUI_PID_STATE st;
	const ui_page_vtbl_t *v;
	int lx, ly, down, ax, ay;

	ui_marlin_sd_poll();
	ui_marlin_link_poll();
	ui_notify_poll();	/* 横幅 / 串口断开阻塞窗 */
	if (ui_marlin_take_filament_pause()) {
		ui_beep_warn();
		if (ui_page_current() != UI_PAGE_HOME)
			ui_page_goto(UI_PAGE_HOME);
		ui_page_home_show_filament();
	}
	if (ui_marlin_take_no_filament()) {
		ui_beep_warn();
		ui_notify_push(UISTR_NTF_NO_FILAMENT, 2);
	}
	/* 断链不再锁窗：始终探活，否则收不到重连行、界面像死机 */
	ui_marlin_pos_poll();
	ui_marlin_temp_poll();
	ui_marlin_print_poll();
	ui_beep_poll();

	if (s_cal_ok) {
		down = cal_read_raw(&ax, &ay);
		if (down)
			cal_map(ax, ay, &lx, &ly);
	} else {
		GUI_TOUCH_Exec();
		GUI_TOUCH_GetState(&st);
		down = st.Pressed;
		if (down)
			ui_gfx_unmap_touch(st.x, st.y, &lx, &ly);
	}

	/*
	 * 连续打印后电阻屏易粘连：一直 down 则永远不发 on_tap，表现为触屏死机。
	 * 长按超过 2.5s 强制抬起，并吞掉随后 400ms 的按下，再允许新一次点击。
	 */
	if (s_touch_need_idle) {
		if (!down || getTickDiff(getTick(), s_press_t0) >= 400u)
			s_touch_need_idle = 0;
		down = 0;
	}
	if (down) {
		v = ui_page_vtbl();
		if (!s_pressed) {
			s_pressed = 1;
			s_press_t0 = getTick();
			if (s_press_t0 == 0)
				s_press_t0 = 1;
			s_press_lx = lx;
			s_press_ly = ly;
			s_drag_lx = lx;
			s_drag_ly = ly;
			ui_chrome_touch_busy();
			if (v && v->on_press)
				v->on_press(lx, ly);
		} else if (getTickDiff(getTick(), s_press_t0) >= 2500u) {
			s_pressed = 0;
			s_touch_need_idle = 1;
			s_press_t0 = getTick();
			if (s_press_t0 == 0)
				s_press_t0 = 1;
			ui_chrome_touch_busy();
			if (v && v->on_release)
				v->on_release(s_press_lx, s_press_ly);
		} else if (v && v->on_drag && (lx != s_drag_lx || ly != s_drag_ly)) {
			s_drag_lx = lx;
			s_drag_ly = ly;
			v->on_drag(lx, ly);
		}
	} else if (s_pressed) {
		s_pressed = 0;
		ui_chrome_touch_busy();
		v = ui_page_vtbl();
		if (v && v->on_release)
			v->on_release(s_press_lx, s_press_ly);
		if (v && v->on_tap)
			v->on_tap(s_press_lx, s_press_ly);
	}

	v = ui_page_vtbl();
	if (v && v->on_poll)
		v->on_poll();

	/*
	 * 按住拖拽时每轮 restore 会明显拖慢刷新；
	 * 仅在空闲或抬起后恢复全屏开窗，防止偏色。
	 */
	if (!s_pressed)
		ui_gfx_restore_window();
}

#endif /* UI_APP_NEW */
