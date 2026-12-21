#include "ui_pages.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_icon.h"
#include "ui_str.h"
#include "ui_widget.h"
#include "ui_marlin.h"
#include "ui_notify.h"
#include "ui_beep.h"
#include "ui_app.h"
#include "mks_cfg.h"
#include "time_tick.h"
#include <stdio.h>
#include <string.h>

/* 轻量页面：圆角色块 + 高光阴影 + 标准图标 + 中文 */
#define ROW_H		52
#define BAR_H		72
#define LABEL_H		28
#define EXT_CTRL_YOFF	10	/* 挤出页：温度/数值/左右键整体下移 */
#define BTN_R		18	/* 苹果风大圆角 */
#define PANEL_R		16
#define UI_COL_STOP	0xC145u	/* 停止键红色 */
#define HOME_CELL_PRINT	6
#define HOME_CELL_STOP	7
#define HOME_CELL_EXT	4

/* 按下目标：0..7 宫格；其它为首页特殊按钮 */
#define PT_NONE		(-1)
#define PT_LIST_UP	20
#define PT_LIST_DN	21
#define PT_LIST_RF	22
#define PT_PRINT_L	30
#define PT_PRINT_M	31
#define PT_PRINT_R	32
#define PT_DLG_OK	40
#define PT_DLG_CANCEL	41
#define PT_LOAD_L	50
#define PT_LOAD_M	51
#define PT_LOAD_R	52
#define PT_UNLOAD_L	53
#define PT_UNLOAD_M	54
#define PT_UNLOAD_R	55

static int s_press_tgt = PT_NONE;

static const uint16_t s_col[8] = {
	UI_COL_BTN0, UI_COL_BTN1, UI_COL_BTN2, UI_COL_BTN3,
	UI_COL_BTN4, UI_COL_BTN5, UI_COL_BTN6, UI_COL_BTN7
};
static char s_xyz_cache[48];
static int s_chrome_ok;		/* 顶栏已画过：切页可保留，减轻闪烁 */
static int s_body_layout;	/* 0无 1首页 2宫格 3挤出：同布局互切可少清屏 */
static int s_scroll;		/* 文件图标页码（每页最多 8 个） */
static int s_sel_idx = -1;	/* 当前焦点文件下标（用于改次数） */
static int s_repeat = 1;	/* 焦点文件次数：0=无限(∞)，1..99；与队列同步 */
static int s_print_hold_dir;	/* 打印键左右长按：-1/0/+1 */
static int s_print_hold_rep;
static unsigned s_print_hold_tick;
static int s_print_arrow_tap;

/* 排序打印点选队列（按点选顺序；每项独立次数） */
#define UI_PQ_MAX	UI_SD_MAX
typedef struct {
	int sd_idx;
	int repeat;
} ui_pq_t;
static ui_pq_t s_pq[UI_PQ_MAX];
static int s_pq_n;
static int s_pq_focus = -1;	/* 队列内焦点下标 */

/* 对话框：0无 1提示选文件 2确认打印计划 */
static int s_dlg;
static int s_dlg_box_x, s_dlg_box_y, s_dlg_box_w, s_dlg_box_h;
static int s_dlg_ok_x, s_dlg_ok_y, s_dlg_ok_w, s_dlg_ok_h;
static int s_dlg_cancel_x, s_dlg_cancel_y, s_dlg_cancel_w, s_dlg_cancel_h;
static int s_print_panel_on;	/* 打印状态面板已完整画过（之后只刷数字） */
static char s_ps_name_drawn[28]; /* 打印面板已画文件名，变了才重刷 */

static void home_paint(void);
static void draw_list(void);
static void draw_print_btn(void);
static void draw_stop_btn(void);
static void draw_btn(int idx, ui_ico_t ico, const char *lab, int pressed);
static void draw_home_extrude_btn(void);

static int pq_find(int sd_idx)
{
	int i;

	for (i = 0; i < s_pq_n; i++) {
		if (s_pq[i].sd_idx == sd_idx)
			return i;
	}
	return -1;
}

/* 1-based 顺序号；0=未入队 */
static int pq_order(int sd_idx)
{
	int q = pq_find(sd_idx);
	return (q < 0) ? 0 : (q + 1);
}

static void pq_sync_focus_ui(void)
{
	if (s_pq_focus < 0 || s_pq_focus >= s_pq_n) {
		s_pq_focus = -1;
		s_sel_idx = -1;
		s_repeat = 1;
		return;
	}
	s_sel_idx = s_pq[s_pq_focus].sd_idx;
	s_repeat = s_pq[s_pq_focus].repeat;
}

static void pq_clear(void)
{
	s_pq_n = 0;
	s_pq_focus = -1;
	s_sel_idx = -1;
	s_repeat = 1;
}

/* 列表刷新后剔除失效下标 */
static void pq_prune(void)
{
	int n = ui_marlin_sd_count();
	int w = 0, i, keep_sd = -1;

	if (s_pq_focus >= 0 && s_pq_focus < s_pq_n)
		keep_sd = s_pq[s_pq_focus].sd_idx;
	for (i = 0; i < s_pq_n; i++) {
		int idx = s_pq[i].sd_idx;
		if (idx < 0 || idx >= n)
			continue;
		if (ui_marlin_sd_is_dir(idx) || !ui_marlin_sd_path(idx))
			continue;
		s_pq[w++] = s_pq[i];
	}
	s_pq_n = w;
	s_pq_focus = (keep_sd >= 0) ? pq_find(keep_sd) : -1;
	if (s_pq_focus < 0 && s_pq_n > 0)
		s_pq_focus = s_pq_n - 1;
	pq_sync_focus_ui();
}

/*
 * 点选交互：
 *  - 未入队 → 入队并聚焦（顺序=点选顺序）
 *  - 已入队但非焦点 → 改焦点（便于改该文件次数）
 *  - 再点焦点 → 出队
 */
static void pq_tap(int idx)
{
	int q = pq_find(idx);
	int i;

	if (q < 0) {
		if (s_pq_n >= UI_PQ_MAX)
			return;
		/*
		 * 仅队列最后一项可 ∞。再追加时，原最后一项若是 ∞ 则改回 1，
		 * 否则后项永远轮不到。
		 */
		if (s_pq_n >= 1 && s_pq[s_pq_n - 1].repeat <= 0)
			s_pq[s_pq_n - 1].repeat = 1;
		s_pq[s_pq_n].sd_idx = idx;
		s_pq[s_pq_n].repeat = 1;
		s_pq_focus = s_pq_n;
		s_pq_n++;
		pq_sync_focus_ui();
		return;
	}
	if (q == s_pq_focus) {
		for (i = q; i < s_pq_n - 1; i++)
			s_pq[i] = s_pq[i + 1];
		s_pq_n--;
		if (s_pq_n <= 0) {
			pq_clear();
			return;
		}
		if (s_pq_focus >= s_pq_n)
			s_pq_focus = s_pq_n - 1;
		pq_sync_focus_ui();
		return;
	}
	s_pq_focus = q;
	pq_sync_focus_ui();
}

static int label_is_cn(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;
	if (!p) return 0;
	while (*p) {
		if (*p >= 0x80) return 1;
		p++;
	}
	return 0;
}

static uint16_t col_lighten(uint16_t c)
{
	unsigned r = (c >> 11) & 0x1F;
	unsigned g = (c >> 5) & 0x3F;
	unsigned b = c & 0x1F;
	r += 5; if (r > 31) r = 31;
	g += 10; if (g > 63) g = 63;
	b += 5; if (b > 31) b = 31;
	return (uint16_t)((r << 11) | (g << 5) | b);
}

static uint16_t col_darken(uint16_t c)
{
	unsigned r = (c >> 11) & 0x1F;
	unsigned g = (c >> 5) & 0x3F;
	unsigned b = c & 0x1F;
	r = r > 4 ? r - 4 : 0;
	g = g > 8 ? g - 8 : 0;
	b = b > 4 ? b - 4 : 0;
	return (uint16_t)((r << 11) | (g << 5) | b);
}

/* 苹果风圆角卡片；pressed=1 时内凹变暗 */
static void draw_raised(int lx, int ly, int lw, int lh, int r, uint16_t face, int pressed)
{
	int band, fw, fh, hi_r, inset;

	if (lw < 8 || lh < 8) return;
	fw = lw - 2;
	fh = lh - 2;
	if (fw < 8 || fh < 8) return;

	if (pressed) {
		/* 内凹：略变暗 + 下沉，保持原色调（绝不用纯黑遮罩） */
		face = col_darken(face);
		ui_gfx_round_fill(lx + 2, ly + 3, fw - 2, fh - 2, r, face);
		band = fh / 10;
		if (band < 4) band = 4;
		if (band > 10) band = 10;
		if (fw > 12)
			ui_gfx_round_fill(lx + 4, ly + 5, fw - 8, band, 5, col_darken(face));
		return;
	}

	/* 轻阴影 */
	ui_gfx_round_fill(lx + 2, ly + 3, fw, fh, r, UI_COL_SHADOW);
	ui_gfx_round_fill(lx, ly, fw, fh, r, face);

	/* 顶部圆角高光条：高度与原先一致，只把直角改成圆角 */
	band = fh / 8;
	if (band < 5) band = 5;
	if (band > 14) band = 14;
	inset = 3;
	hi_r = (band / 2) > 6 ? (band / 2) : 6;
	if (r > 4 && hi_r > r - 2) hi_r = r - 2;
	if (band > 4 && fw > inset * 2 + 8)
		ui_gfx_round_fill(lx + inset, ly + inset, fw - inset * 2, band, hi_r,
				  col_lighten(face));

	/* 底柔和暗边（高度同前） */
	if (fw > r * 2 + 4 && fh > 10)
		ui_gfx_fill(lx + r, ly + fh - 5, fw - r * 2, 2, col_darken(face));
}

static void cell_erase(int idx)
{
	int lx, ly, lw, lh;
	ui_gfx_cell(idx, &lx, &ly, &lw, &lh);
	ui_gfx_fill(lx, ly, lw, lh, UI_COL_BG);
}

static void format_xyz(char *line)
{
	const char *x = ui_marlin_pos_x();
	const char *y = ui_marlin_pos_y();
	const char *z = ui_marlin_pos_z();

	if (!x || !x[0]) x = "0.00";
	if (!y || !y[0]) y = "0.00";
	if (!z || !z[0]) z = "0.00";
	sprintf(line, "X:%s Y:%s Z:%s", x, y, z);
}

/* 适配宽度：屏宽 - 左右各 20px；标签固定大号，数值小号 */
#define UI_XYZ_MARGIN	20
#define UI_XYZ_MAX_W	(UI_LOG_W - UI_XYZ_MARGIN * 2)
#define UI_XYZ_LAB_SC	2
#define UI_XYZ_VAL_SC	1

/* 只刷坐标文字区：X:/Y:/Z: 固定三栏位置，仅数值用小字 */
static void chrome_xyz_text_paint(const char *line)
{
	const int by = 8;
	const char *labs[3] = { "X:", "Y:", "Z:" };
	const char *vals[3];
	int bh = UI_TITLE_H - by - 6;
	int clear_x = UI_XYZ_MARGIN;
	int clear_w = UI_XYZ_MAX_W;
	int max_th = ui_gfx_text_ch(UI_XYZ_LAB_SC);
	int clear_y = by + (bh - max_th) / 2;
	int col_w = clear_w / 3;
	int lab_h = ui_gfx_text_ch(UI_XYZ_LAB_SC);
	int val_h = ui_gfx_text_ch(UI_XYZ_VAL_SC);
	int lab_ty = by + (bh - lab_h) / 2;
	int val_ty = lab_ty + (lab_h - val_h) / 2;
	int i, lab_x, val_x, lab_w, max_val_w;

	(void)line;
	vals[0] = ui_marlin_pos_x();
	vals[1] = ui_marlin_pos_y();
	vals[2] = ui_marlin_pos_z();
	if (!vals[0] || !vals[0][0]) vals[0] = "0.00";
	if (!vals[1] || !vals[1][0]) vals[1] = "0.00";
	if (!vals[2] || !vals[2][0]) vals[2] = "0.00";

	ui_gfx_fill(clear_x, clear_y, clear_w, max_th, UI_COL_TITLE);
	for (i = 0; i < 3; i++) {
		lab_x = clear_x + i * col_w;
		lab_w = ui_gfx_text_w(labs[i], UI_XYZ_LAB_SC);
		ui_gfx_text(lab_x, lab_ty, labs[i], UI_XYZ_LAB_SC, UI_COL_WHITE);
		val_x = lab_x + lab_w + 2;
		max_val_w = col_w - lab_w - 6;
		if (max_val_w < 8)
			max_val_w = 8;
		/* 数值超出栏宽则从右侧裁剪绘制起点（仍显示前缀数字） */
		if (ui_gfx_text_w(vals[i], UI_XYZ_VAL_SC) > max_val_w) {
			/* 仍画，栏内可能略挤；栏宽已按屏宽/3 分配 */
		}
		ui_gfx_text(val_x, val_ty, vals[i], UI_XYZ_VAL_SC, UI_COL_WHITE);
	}
}

static void chrome_title_paint(void)
{
	char line[48];
	const int pad = 6, bar_r = 18;
	int bx = pad, by = 8;
	int bw = UI_LOG_W - pad * 2;
	int bh = UI_TITLE_H - by - 6;
	int hi_h = 14, hi_r;

	/* 顶栏：悬浮圆角，高光高度保持原先 14px */
	ui_gfx_fill(0, 0, UI_LOG_W, UI_TITLE_H, UI_COL_BG);
	ui_gfx_round_fill(bx + 2, by + 3, bw, bh, bar_r, UI_COL_SHADOW);
	ui_gfx_round_fill(bx, by, bw, bh, bar_r, UI_COL_TITLE);
	hi_r = 10;
	ui_gfx_round_fill(bx + 3, by + 3, bw - 6, hi_h, hi_r, UI_COL_TITLE2);
	ui_gfx_fill(bx + bar_r, by + hi_h, bw - bar_r * 2, 3, col_lighten(UI_COL_TITLE2));
	ui_gfx_round_fill(bx + 3, by + bh - 8, bw - 6, 6, 4, col_darken(UI_COL_TITLE));

	format_xyz(line);
	strncpy(s_xyz_cache, line, sizeof(s_xyz_cache) - 1);
	s_xyz_cache[sizeof(s_xyz_cache) - 1] = 0;
	/* 通知横幅显示中：顶栏只留底，叠回横幅，避免坐标盖住「已连接」 */
	if (ui_notify_active()) {
		ui_notify_redraw();
		return;
	}
	chrome_xyz_text_paint(line);
}

void ui_chrome_title(const char *title, int show_back)
{
	(void)title;
	(void)show_back; /* 返回只用宫格右下角 */
	chrome_title_paint();
	s_chrome_ok = 1;
}

#define LAY_NONE	0
#define LAY_HOME	1
#define LAY_GRID	2
#define LAY_EXTRUDE	3

/*
 * 切页起笔：顶栏各页相同则保留；内容区仅在布局变化时整块清。
 * 宫格↔宫格只重画各格，避免整屏/整块变底再出按钮的闪烁。
 */
static void page_paint_begin(int layout)
{
	if (!s_chrome_ok || ui_notify_active())
		ui_chrome_title(0, 0);
	if (!(layout == LAY_GRID && s_body_layout == LAY_GRID))
		ui_gfx_clear_body(UI_COL_BG);
	s_body_layout = layout;
}

int ui_chrome_hit_back(int lx, int ly)
{
	(void)lx;
	(void)ly;
	return 0;
}

static unsigned s_xyz_touch_busy;

void ui_chrome_touch_busy(void)
{
	s_xyz_touch_busy = getTick();
	if (!s_xyz_touch_busy)
		s_xyz_touch_busy = 1;
}

void ui_chrome_invalidate(void)
{
	s_chrome_ok = 0;
	s_body_layout = LAY_NONE;
}

static void chrome_xyz_refresh(int show_back)
{
	char now[48];
	static unsigned s_xyz_tick;
	unsigned now_t;
	(void)show_back;

	/* 横幅未结束前不刷坐标，否则会盖住「已连接/已断开」 */
	if (ui_notify_active())
		return;

	now_t = getTick();
	/* 点击期间及抬起后约 300ms 内不刷顶栏，避免按压反馈时顶栏跟着闪 */
	if (s_xyz_touch_busy && getTickDiff(now_t, s_xyz_touch_busy) < 300)
		return;

	/* 节流：与 M114 轮询对齐，约 300ms */
	if (s_xyz_tick && getTickDiff(now_t, s_xyz_tick) < 300)
		return;

	format_xyz(now);
	if (strcmp(now, s_xyz_cache) == 0)
		return;
	strncpy(s_xyz_cache, now, sizeof(s_xyz_cache) - 1);
	s_xyz_cache[sizeof(s_xyz_cache) - 1] = 0;
	s_xyz_tick = now_t;
	chrome_xyz_text_paint(now);
}

static void draw_btn(int idx, ui_ico_t ico, const char *label, int selected)
{
	int lx, ly, lw, lh, tw, tx, ty, scale, bw, bh, ox, oy, pressed;
	uint16_t bg, face;

	ui_gfx_cell(idx, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	bg = s_col[idx & 7];
	pressed = (s_press_tgt == idx);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(bg) : bg;
	draw_raised(lx, ly, bw, bh, BTN_R, bg, pressed);
	if (selected)
		ui_gfx_round_rect(lx + ox, ly + oy, bw - 3, bh - 3, BTN_R, 4, UI_COL_ON);

	if (ico != UI_ICO_NONE) {
		if (label && label[0] && label[0] != '-')
			ui_icon_draw_box(lx + ox, ly + 6 + oy, bw - 3, bh - LABEL_H - 10, ico, UI_COL_WHITE, face);
		else
			ui_icon_draw_box(lx + ox, ly + oy, bw - 3, bh - 3, ico, UI_COL_WHITE, face);
	}

	if (!label || !label[0] || label[0] == '-')
		return;

	if (label_is_cn(label)) {
		ui_font_draw_center(lx + ox, ly + bh - LABEL_H - 4 + oy, bw - 3, LABEL_H, label, UI_COL_WHITE);
		return;
	}

	/* 移动步距 0.1/1.0/10.0：固定字号，切换时不因位数变大变小 */
	if (label[0] >= '0' && label[0] <= '9' && strchr(label, '.'))
		scale = 2;
	else
		scale = (strlen(label) <= 3) ? 2 : 1;
	tw = ui_gfx_text_w(label, scale);
	tx = lx + ox + (bw - 3 - tw) / 2;
	ty = ly + oy + bh - LABEL_H + (LABEL_H - ui_gfx_text_ch(scale)) / 2 - 2;
	/* 挤出页 T0/T1 文字上移 4px */
	if (label[0] == 'T' && (label[1] == '0' || label[1] == '1') && label[2] == 0)
		ty -= 4;
	if (tx < lx + 2) tx = lx + 2;
	ui_gfx_text(tx, ty, label, scale, UI_COL_WHITE);
}

static void temp_fmt(int t, char *buf)
{
	if (t < -99)
		strcpy(buf, "--");
	else if (t > 999)
		sprintf(buf, "999");
	else
		sprintf(buf, "%d", t);
}

static void home_ext_geom(int *lx, int *ly, int *bw, int *bh)
{
	int lw, lh;

	ui_gfx_cell(HOME_CELL_EXT, lx, ly, &lw, &lh);
	*bw = lw - 6;
	*bh = lh - 6;
}

/* 左右只留 3 位整数宽，不挤中间图标 */
static int home_ext_side_w(void)
{
	return ui_gfx_text_w("000", 2) + 8;
}

static void home_ext_temp_y(int ly, int bh, int oy, int *lab_y, int *num_y)
{
	int ch1 = ui_gfx_text_ch(1);
	int ch2 = ui_gfx_text_ch(2);
	int stack = ch1 + 2 + ch2;
	int content_h = bh - LABEL_H - 10;
	int top = ly + 6 + oy + (content_h - stack) / 2;

	if (top < ly + 6 + oy)
		top = ly + 6 + oy;
	*lab_y = top;
	*num_y = top + ch1 + 2;
}

static void home_draw_ext_temp_value(int tool, uint16_t face, int ox, int oy)
{
	int lx, ly, bw, bh, side_w, zx, lab_y, num_y, tw, tx, pad_h;
	const char *lab = (tool == 0) ? "T0" : "T1";
	char num[8];

	home_ext_geom(&lx, &ly, &bw, &bh);
	home_ext_temp_y(ly, bh, oy, &lab_y, &num_y);
	side_w = home_ext_side_w();
	if (tool == 0)
		zx = lx + 4 + ox;
	else
		zx = lx + ox + bw - 3 - side_w - 4;
	pad_h = (num_y - lab_y) + ui_gfx_text_ch(2) + 2;
	ui_gfx_fill(zx, lab_y, side_w, pad_h, face);

	tw = ui_gfx_text_w(lab, 1);
	tx = zx + (side_w - tw) / 2;
	ui_gfx_text(tx, lab_y, lab, 1, UI_COL_WHITE);

	temp_fmt(ui_marlin_temp_cur(tool), num);
	tw = ui_gfx_text_w(num, 2);
	tx = zx + (side_w - tw) / 2;
	ui_gfx_text(tx, num_y, num, 2, UI_COL_WHITE);
}

static void draw_home_extrude_btn(void)
{
	int lx, ly, bw, bh, ox, oy, pressed, lab_y;
	uint16_t bg = s_col[HOME_CELL_EXT], face;

	home_ext_geom(&lx, &ly, &bw, &bh);
	pressed = (s_press_tgt == HOME_CELL_EXT);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(bg) : bg;
	draw_raised(lx, ly, bw, bh, BTN_R, bg, pressed);

	/* 与普通宫格相同的图标盒，不受左右温度宽度影响 */
	ui_icon_draw_box(lx + ox, ly + 6 + oy, bw - 3, bh - LABEL_H - 10,
			 UI_ICO_EXTRUDE, UI_COL_WHITE, face);

	home_draw_ext_temp_value(0, face, ox, oy);
	home_draw_ext_temp_value(1, face, ox, oy);

	lab_y = ly + bh - LABEL_H - 4 + oy;
	ui_font_draw_center(lx + ox, lab_y, bw - 3, LABEL_H, UISTR_EXTRUDE, UI_COL_WHITE);
}

static void home_draw_ext_temps(void)
{
	uint16_t face = s_col[HOME_CELL_EXT];

	if (s_press_tgt == HOME_CELL_EXT)
		return;
	home_draw_ext_temp_value(0, face, 0, 0);
	home_draw_ext_temp_value(1, face, 0, 0);
}

static int hit_btn(int lx, int ly)
{
	int i, x, y, w, h;
	for (i = 0; i < 8; i++) {
		ui_gfx_cell(i, &x, &y, &w, &h);
		if (lx >= x && lx < x + w - 4 && ly >= y && ly < y + h - 4)
			return i;
	}
	return -1;
}

static int s_list_chrome; /* 外框+底栏已画，避免反复重绘闪烁 */

/* 文件区：横向 4 列 × 2 行，每页最多 8 个 */
#define FILE_COLS	4
#define FILE_ROWS	2
#define FILE_PAGE_N	(FILE_COLS * FILE_ROWS)
#define FILE_GAP	6

static void list_box(int *lx, int *ly, int *lw, int *lh)
{
	int x0, y0, w0, h0, x3, y3, w3, h3;
	ui_gfx_cell(0, &x0, &y0, &w0, &h0);
	ui_gfx_cell(3, &x3, &y3, &w3, &h3);
	*lx = (x0 < x3) ? x0 : x3;
	*ly = (y0 < y3) ? y0 : y3;
	if (*ly < UI_TITLE_H + 4)
		*ly = UI_TITLE_H + 4;
	*lw = (((x0 + w0) > (x3 + w3)) ? (x0 + w0) : (x3 + w3)) - *lx;
	*lh = (((y0 + h0) > (y3 + h3)) ? (y0 + h0) : (y3 + h3)) - *ly;
}

static int file_page_count(int n)
{
	if (n <= 0) return 1;
	return (n + FILE_PAGE_N - 1) / FILE_PAGE_N;
}

/* slot 0..7 → 图标格坐标（相对文件内容区） */
static void file_slot_box(int slot, int *ix, int *iy, int *iw, int *ih)
{
	int lx, ly, lw, lh, bar_y, body_h, col, row, ox, oy, aw, ah;

	list_box(&lx, &ly, &lw, &lh);
	bar_y = ly + lh - BAR_H - 8;
	body_h = bar_y - (ly + 8);
	ox = lx + 8;
	oy = ly + 8;
	aw = lw - 16;
	ah = body_h;
	if (aw < 8) aw = 8;
	if (ah < 8) ah = 8;
	*iw = (aw - FILE_GAP * (FILE_COLS - 1)) / FILE_COLS;
	*ih = (ah - FILE_GAP * (FILE_ROWS - 1)) / FILE_ROWS;
	col = slot % FILE_COLS;
	row = slot / FILE_COLS;
	*ix = ox + col * (*iw + FILE_GAP);
	*iy = oy + row * (*ih + FILE_GAP);
}

static void draw_list_bar_btn(int which, int pressed)
{
	int lx, ly, lw, lh, bar_y, bw, bx, ox, oy;
	uint16_t col;
	ui_ico_t ico;

	list_box(&lx, &ly, &lw, &lh);
	bar_y = ly + lh - BAR_H - 8;
	bw = (lw - 28) / 3;
	if (which == 0) {
		bx = lx + 8;
		col = UI_COL_BTN1;
		ico = UI_ICO_UP;
	} else if (which == 1) {
		bx = lx + 8 + bw + 6;
		col = UI_COL_BTN2;
		ico = UI_ICO_DOWN;
	} else {
		bx = lx + 8 + 2 * (bw + 6);
		col = UI_COL_BACK;
		ico = UI_ICO_REFRESH;
	}
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	/* 直接叠画，不先擦底，避免大块闪烁 */
	draw_raised(bx, bar_y, bw, BAR_H - 10, 10, col, pressed);
	ui_icon_draw_box(bx + ox, bar_y + oy, bw - 3, BAR_H - 13, ico, UI_COL_WHITE,
			 pressed ? col_darken(col) : col);
}

/* 当前件进度 0..100；优先用 M27 字节比，避免大文件长时间停在 0% */
static int print_piece_pct(const ui_print_st_t *st)
{
	if (!st)
		return 0;
	if (st->sd_total > 0) {
		int n = (int)((st->sd_cur * 100ULL) / st->sd_total);
		if (n < 0) n = 0;
		if (n > 100) n = 100;
		return n;
	}
	return (st->pct < 0) ? 0 : st->pct;
}

/* 批量整体进度：已完成件数 + 当前件%；无限模式只显示当前件 */
static int print_overall_pct(void)
{
	const ui_print_st_t *st = ui_marlin_print_status();
	int cur = print_piece_pct(st);
	int p;

	if (st->plan <= 0)
		return cur;
	p = (int)(((long)st->done * 100L + (long)cur) / st->plan);
	if (p < 0) p = 0;
	if (p > 100) p = 100;
	return p;
}

/* 打印中底栏：整条进度条 + 百分比（替代上/下/刷新三键） */
static void draw_print_progress_bar(void)
{
	const ui_print_st_t *st = ui_marlin_print_status();
	int lx, ly, lw, lh, bar_y, bx, by, bw, bh, fill_w, pct, tw, track;
	char lab[12];
	unsigned long long num, den;

	list_box(&lx, &ly, &lw, &lh);
	bar_y = ly + lh - BAR_H - 8;
	bx = lx + 10;
	by = bar_y + 6;
	bw = lw - 26;
	bh = BAR_H - 22;
	if (bw < 24 || bh < 18)
		return;

	pct = print_overall_pct();
	track = bw - 8;
	/* 条宽按字节细算，整数 % 未变时条也能动 */
	if (st->plan <= 0) {
		if (st->sd_total > 0)
			fill_w = (int)((st->sd_cur * (unsigned long long)track) / st->sd_total);
		else
			fill_w = track * pct / 100;
	} else if (st->sd_total > 0) {
		num = (unsigned long long)st->done * st->sd_total + st->sd_cur;
		den = (unsigned long long)st->plan * st->sd_total;
		fill_w = (den > 0) ? (int)((num * (unsigned long long)track) / den) : 0;
	} else {
		fill_w = track * pct / 100;
	}
	if (fill_w < 0) fill_w = 0;
	if (fill_w > track) fill_w = track;

	ui_gfx_round_fill(bx, by, bw, bh, 12, UI_COL_TITLE);
	if (fill_w > 0) {
		if (fill_w < 12) fill_w = 12;
		ui_gfx_round_fill(bx + 4, by + 4, fill_w, bh - 8, 8, UI_COL_ON);
	}
	sprintf(lab, "%d%%", pct);
	tw = ui_gfx_text_w(lab, 1);
	ui_gfx_text(bx + (bw - tw) / 2, by + (bh - 16) / 2, lab, 1, UI_COL_WHITE);
}

static void draw_list_chrome(void)
{
	int lx, ly, lw, lh;

	list_box(&lx, &ly, &lw, &lh);
	draw_raised(lx, ly, lw - 2, lh - 2, PANEL_R, UI_COL_BTN0, 0);
	if (ui_marlin_print_active())
		draw_print_progress_bar();
	else {
		draw_list_bar_btn(0, s_press_tgt == PT_LIST_UP);
		draw_list_bar_btn(1, s_press_tgt == PT_LIST_DN);
		draw_list_bar_btn(2, s_press_tgt == PT_LIST_RF);
	}
	s_list_chrome = 1;
}

/* 命中底栏：0上一页 1下一页 2刷新；-1 内容区；-2 区外 */
static int hit_list_bar(int tx, int ty)
{
	int lx, ly, lw, lh, bar_y, bw, bx1, bx2, bx3;

	list_box(&lx, &ly, &lw, &lh);
	if (tx < lx || tx >= lx + lw || ty < ly || ty >= ly + lh)
		return -2;
	bar_y = ly + lh - BAR_H - 8;
	if (ty < bar_y)
		return -1;
	bw = (lw - 28) / 3;
	bx1 = lx + 8;
	bx2 = bx1 + bw + 6;
	bx3 = bx2 + bw + 6;
	if (tx >= bx1 && tx < bx1 + bw) return 0;
	if (tx >= bx2 && tx < bx2 + bw) return 1;
	if (tx >= bx3 && tx < bx3 + bw) return 2;
	return -1;
}

static int hit_file_slot(int tx, int ty)
{
	int i, ix, iy, iw, ih;

	for (i = 0; i < FILE_PAGE_N; i++) {
		file_slot_box(i, &ix, &iy, &iw, &ih);
		if (tx >= ix && tx < ix + iw && ty >= iy && ty < iy + ih)
			return i;
	}
	return -1;
}

static void draw_file_tile(int slot, int idx)
{
	int ix, iy, iw, ih, lab_h, icon_h, ox, oy, selected, focused, order;
	uint16_t bg, face;
	const char *name;
	char line[20];
	char badge[4];
	int maxc, nlen;

	file_slot_box(slot, &ix, &iy, &iw, &ih);
	if (iw < 20 || ih < 28)
		return;
	order = pq_order(idx);
	selected = (order > 0);
	focused = (idx == s_sel_idx);
	/* 文件格统一绿色；入队用稍亮青绿 + 绿边；焦点边更粗 */
	bg = selected ? UI_COL_BTN5 : UI_COL_BTN1;
	ox = oy = 0;
	face = bg;
	draw_raised(ix, iy, iw - 2, ih - 2, 12, bg, 0);
	if (selected)
		ui_gfx_round_rect(ix + 1, iy + 1, iw - 5, ih - 5, 12,
				  focused ? 4 : 3, UI_COL_ON);

	/* 文件名相对底部上移：压缩图标区，名称紧贴图标下方 */
	lab_h = 18;
	{
		const int name_lift = 4;
		int name_y;

		icon_h = ih - 8 - lab_h - name_lift;
		if (icon_h < 20) icon_h = 20;
		ui_icon_draw_box(ix + 4 + ox, iy + 4 + oy, iw - 10, icon_h, UI_ICO_FILE,
				 UI_COL_WHITE, face);

		/* 左上角顺序号角标 */
		if (order > 0) {
			int bx = ix + 4, by = iy + 4, bw = 22, bh = 18;
			sprintf(badge, "%d", order);
			ui_gfx_round_fill(bx, by, bw, bh, 6, UI_COL_SEL);
			ui_gfx_text(bx + (bw - ui_gfx_text_w(badge, 1)) / 2,
				    by + 2, badge, 1, UI_COL_WHITE);
		}

		name = ui_marlin_sd_name(idx);
		if (!name) name = "-";
		if (ui_marlin_sd_is_dir(idx))
			sprintf(line, "[%s]", name);
		else {
			strncpy(line, name, sizeof(line) - 1);
			line[sizeof(line) - 1] = 0;
		}
		/* 按格宽截断文件名 */
		maxc = (iw - 10) / 8;
		if (maxc < 3) maxc = 3;
		if (maxc > (int)sizeof(line) - 1) maxc = (int)sizeof(line) - 1;
		nlen = (int)strlen(line);
		if (nlen > maxc) {
			line[maxc - 1] = '.';
			line[maxc] = 0;
		}
		name_y = iy + 4 + icon_h;
		if (label_is_cn(line))
			ui_font_draw_center(ix + 2, name_y, iw - 6, lab_h, line, UI_COL_WHITE);
		else {
			int tw = ui_gfx_text_w(line, 1);
			int tx = ix + (iw - 2 - tw) / 2;
			int ascii_h = ui_gfx_text_ch(1);
			if (tx < ix + 2) tx = ix + 2;
			ui_gfx_text(tx, name_y + (lab_h - ascii_h) / 2, line, 1, UI_COL_WHITE);
		}
	}
}

static void fmt_hms(char *out, int out_len, unsigned ms)
{
	unsigned sec, h, m, s;

	if (!out || out_len < 8)
		return;
	sec = ms / 1000u;
	h = sec / 3600u;
	m = (sec % 3600u) / 60u;
	s = sec % 60u;
	if (h > 0)
		sprintf(out, "%u:%02u:%02u", h, m, s);
	else
		sprintf(out, "%02u:%02u", m, s);
}

/* 状态行数值区起点（与 draw_status_row 一致） */
static void status_val_geom(int x, int y, int w, int h, const char *lab,
			    int *vx, int *vy, int *vw)
{
	int iw, lab_w;

	iw = h - 8;
	lab_w = ui_font_text_w(lab);
	*vx = x + 6 + iw + 8 + lab_w + 10;
	if (*vx < x + w / 2)
		*vx = x + w / 2;
	*vy = y + (h - 16) / 2;
	*vw = (x + w - 6) - *vx;
	if (*vw < 8)
		*vw = 8;
}

static void print_status_fmt(const ui_print_st_t *st, int i, char *val, int vsz)
{
	if (i == 0) {
		strncpy(val, st->name[0] ? st->name : "-", (size_t)(vsz - 1));
		val[vsz - 1] = 0;
	} else if (i == 1) {
		if (st->plan <= 0)
			sprintf(val, "INF");
		else
			sprintf(val, "x%d", st->plan);
	} else if (i == 2) {
		sprintf(val, "%d", st->done);
	} else if (i == 3) {
		if (st->plan <= 0 || (st->eta_ms == 0 && st->piece_ms == 0 && st->pct <= 0))
			sprintf(val, "--:--");
		else
			fmt_hms(val, vsz, st->eta_ms);
	} else {
		if (st->piece_ms > 0)
			fmt_hms(val, vsz, st->piece_ms);
		else if (st->cur_ms > 0)
			fmt_hms(val, vsz, st->cur_ms);
		else
			sprintf(val, "--:--");
	}
}

/* 只重绘一行右侧数值（擦除旧字再写） */
static void draw_status_val(int x, int y, int w, int h, const char *lab,
			    const char *val, uint16_t bg)
{
	int vx, vy, vw;

	if (h < 28 || w < 40)
		return;
	status_val_geom(x, y, w, h, lab, &vx, &vy, &vw);
	ui_gfx_fill(vx, vy, vw, 16, bg);
	ui_gfx_text(vx, vy, val, 1, UI_COL_WHITE);
}

/* 打印状态一行：圆角图标底 + 标签 + 数值 */
static void draw_status_row(int x, int y, int w, int h, ui_ico_t ico,
			    const char *lab, const char *val, uint16_t bg)
{
	int iw;

	if (h < 28 || w < 40)
		return;
	ui_gfx_round_fill(x, y, w, h, 10, bg);
	iw = h - 8;
	ui_gfx_round_fill(x + 6, y + 4, iw, iw, 8, col_lighten(bg));
	ui_icon_draw_box(x + 8, y + 6, iw - 4, iw - 4, ico, UI_COL_WHITE, col_lighten(bg));
	ui_font_draw(x + 6 + iw + 8, y + (h - ui_font_text_h()) / 2, lab, UI_COL_WHITE);
	draw_status_val(x, y, w, h, lab, val, bg);
}

static void print_status_layout(int *lx, int *ly, int *lw, int *lh, int *bar_y,
				int *body_h, int *rh, int *gap, int *row_w, int *y0)
{
	list_box(lx, ly, lw, lh);
	*bar_y = *ly + *lh - BAR_H - 8;
	*body_h = *bar_y - (*ly + 8);
	*gap = 4;
	*rh = (*body_h - 28 - *gap * 4) / 5;
	if (*rh < 30) *rh = 30;
	*row_w = *lw - 20;
	*y0 = *ly + 30;
}

static void draw_print_status_body(void)
{
	const ui_print_st_t *st = ui_marlin_print_status();
	int lx, ly, lw, lh, bar_y, body_h, i, rh, gap, y, row_w;
	char val[28];
	static const ui_ico_t icos[5] = {
		UI_ICO_FILE, UI_ICO_STEP, UI_ICO_ALL, UI_ICO_HEAT, UI_ICO_MORE
	};
	static const char *const labs[5] = {
		UISTR_PS_FILE, UISTR_PS_PLAN, UISTR_PS_DONE, UISTR_PS_ETA, UISTR_PS_PIECE
	};
	static const uint16_t bgs[5] = {
		UI_COL_BTN0, UI_COL_BTN1, UI_COL_BTN2, UI_COL_BTN4, UI_COL_BTN5
	};

	print_status_layout(&lx, &ly, &lw, &lh, &bar_y, &body_h, &rh, &gap, &row_w, &y);
	if (body_h < 8) return;

	ui_gfx_fill(lx + 6, ly + 6, lw - 14, body_h, UI_COL_BTN0);
	ui_font_draw_center(lx + 8, ly + 8, lw - 20, 22, UISTR_PS_TITLE, UI_COL_WHITE);

	for (i = 0; i < 5; i++) {
		print_status_fmt(st, i, val, (int)sizeof(val));
		if (y + rh > bar_y - 2)
			break;
		draw_status_row(lx + 10, y, row_w, rh - 2, icos[i], labs[i], val, bgs[i]);
		if (i == 0) {
			strncpy(s_ps_name_drawn, val, sizeof(s_ps_name_drawn) - 1);
			s_ps_name_drawn[sizeof(s_ps_name_drawn) - 1] = 0;
		}
		y += rh + gap;
	}
	s_print_panel_on = 1;
}

/* 打印中定时刷新：只擦写数字区，不动图标/标签/底 */
static void draw_print_status_values(void)
{
	const ui_print_st_t *st = ui_marlin_print_status();
	int lx, ly, lw, lh, bar_y, body_h, i, rh, gap, y, row_w;
	char val[28];
	static const char *const labs[5] = {
		UISTR_PS_FILE, UISTR_PS_PLAN, UISTR_PS_DONE, UISTR_PS_ETA, UISTR_PS_PIECE
	};
	static const uint16_t bgs[5] = {
		UI_COL_BTN0, UI_COL_BTN1, UI_COL_BTN2, UI_COL_BTN4, UI_COL_BTN5
	};

	print_status_layout(&lx, &ly, &lw, &lh, &bar_y, &body_h, &rh, &gap, &row_w, &y);
	if (body_h < 8) return;

	for (i = 0; i < 5; i++) {
		if (y + rh > bar_y - 2)
			break;
		print_status_fmt(st, i, val, (int)sizeof(val));
		if (i == 0) {
			/* 排序切换文件时必须刷新文件名；未变则跳过防闪 */
			if (strcmp(val, s_ps_name_drawn) != 0) {
				strncpy(s_ps_name_drawn, val, sizeof(s_ps_name_drawn) - 1);
				s_ps_name_drawn[sizeof(s_ps_name_drawn) - 1] = 0;
				draw_status_val(lx + 10, y, row_w, rh - 2, labs[i], val, bgs[i]);
			}
		} else {
			draw_status_val(lx + 10, y, row_w, rh - 2, labs[i], val, bgs[i]);
		}
		y += rh + gap;
	}
	draw_print_progress_bar();
}

/* 只刷新内容区（不重画外框/底栏） */
static void draw_list_body(void)
{
	int lx, ly, lw, lh, bar_y, body_h, i, n, pages, idx;

	if (ui_marlin_print_active()) {
		draw_print_status_body();
		return;
	}

	s_print_panel_on = 0;
	list_box(&lx, &ly, &lw, &lh);
	bar_y = ly + lh - BAR_H - 8;
	body_h = bar_y - (ly + 8);
	if (body_h < 8) return;

	ui_gfx_fill(lx + 6, ly + 6, lw - 14, body_h, UI_COL_BTN0);

	n = ui_marlin_sd_count();
	pages = file_page_count(n);
	if (s_scroll < 0) s_scroll = 0;
	if (s_scroll >= pages) s_scroll = pages - 1;
	pq_prune();

	if (n == 0) {
		pq_clear();
		ui_font_draw_center(lx, ly + body_h / 2 - 10, lw - 5, 24,
			ui_marlin_sd_busy() ? UISTR_LOADING : UISTR_NOSD, UI_COL_WHITE);
		return;
	}

	for (i = 0; i < FILE_PAGE_N; i++) {
		idx = s_scroll * FILE_PAGE_N + i;
		if (idx >= n) break;
		draw_file_tile(i, idx);
	}
}

static void draw_list(void)
{
	draw_list_chrome();
	draw_list_body();
}

static void draw_list_update(void)
{
	if (!s_list_chrome) {
		draw_list();
		return;
	}
	if (ui_marlin_print_active()) {
		if (s_print_panel_on)
			draw_print_status_values();
		else {
			/* 首次进入打印：底栏三键换成进度条 */
			s_list_chrome = 0;
			draw_list();
		}
	} else if (s_print_panel_on) {
		/* 打印结束：整区重画以恢复底栏三键 */
		s_print_panel_on = 0;
		s_list_chrome = 0;
		draw_list();
	} else {
		draw_list_body();
	}
}

static int list_tap(int tx, int ty)
{
	int lx, ly, lw, lh, bar_y, bw, bx1, bx2, bx3, n, pages, slot, idx;

	list_box(&lx, &ly, &lw, &lh);
	if (tx < lx || tx >= lx + lw || ty < ly || ty >= ly + lh)
		return 0;
	bar_y = ly + lh - BAR_H - 8;
	n = ui_marlin_sd_count();
	pages = file_page_count(n);
	bw = (lw - 28) / 3;
	bx1 = lx + 8;
	bx2 = bx1 + bw + 6;
	bx3 = bx2 + bw + 6;

	/* 打印中：状态面板 + 进度条，底栏无按键 */
	if (ui_marlin_print_active())
		return 1;

	if (ty >= bar_y) {
		if (tx >= bx1 && tx < bx1 + bw) {
			if (s_scroll > 0) {
				s_scroll--;
				draw_list_body();
			}
		} else if (tx >= bx2 && tx < bx2 + bw) {
			if (s_scroll + 1 < pages) {
				s_scroll++;
				draw_list_body();
			}
		} else if (tx >= bx3 && tx < bx3 + bw) {
			s_scroll = 0;
			pq_clear();
			ui_marlin_sd_request();
		}
		return 1;
	}

	slot = hit_file_slot(tx, ty);
	if (slot < 0) return 1;
	idx = s_scroll * FILE_PAGE_N + slot;
	if (idx < 0 || idx >= n) return 1;
	if (ui_marlin_sd_is_dir(idx) || !ui_marlin_sd_path(idx)) {
		ui_marlin_sd_request();
	} else {
		/* 入队/改焦点/出队；次数由打印键左右改；不提前 M23 */
		pq_tap(idx);
		draw_list_body();
		draw_print_btn();
	}
	return 1;
}

/* 实心三角：left_tip=1 左尖◀，0 右尖▶ */
static void draw_tri(int x, int y, int w, int h, int left_tip, uint16_t c)
{
	int i, mid, half, fx, fw;

	if (w < 4 || h < 4) return;
	mid = h / 2;
	if (mid < 1) mid = 1;
	for (i = 0; i < h; i++) {
		half = (i <= mid) ? i : (h - 1 - i);
		fw = 1 + (half * (w - 1)) / mid;
		/* ◀：中间最宽且靠左；▶：中间最宽且靠右 */
		fx = left_tip ? (x + (w - fw)) : x;
		ui_gfx_fill(fx, y + i, fw, 1, c);
	}
}

/* 首页打印按钮（原设置位）— 左三角减 / 中间次数或∞ / 右三角加 */
static void draw_print_btn(void)
{
	int lx, ly, lw, lh, bw, bh, zone_w, mid_x, num_y, lab_y;
	int bx, by, bwz, bhz, tw, th, ox, oy, pressed;
	char num[8];
	uint16_t bg = s_col[HOME_CELL_PRINT], face, pad;

	ui_gfx_cell(HOME_CELL_PRINT, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	/* 仅中间打印区整键下沉；左右箭头不触发宫格按压 */
	pressed = (s_press_tgt == PT_PRINT_M);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(bg) : bg;
	draw_raised(lx, ly, bw, bh, BTN_R, bg, pressed);

	zone_w = (bw - 3) / 3;
	mid_x = lx + zone_w + ox;
	num_y = ly + (bh - LABEL_H - 36) / 2 + 4 + oy;
	if (num_y < ly + 10) num_y = ly + 10;

	bwz = zone_w - 12;
	bhz = 36;
	bx = lx + 8 + ox;
	by = num_y;
	pad = col_darken(face);
	ui_gfx_round_fill(bx, by, bwz, bhz, 10, pad);
	ui_gfx_round_fill(lx + 2 * zone_w + 4 + ox, by, bwz, bhz, 10, pad);

	/* 左右实心三角 */
	tw = 14;
	th = 22;
	draw_tri(bx + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 1, UI_COL_WHITE);
	draw_tri(lx + 2 * zone_w + 4 + ox + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 0, UI_COL_WHITE);

	if (s_repeat <= 0) {
		ui_icon_draw_box(mid_x, num_y - 4, zone_w, 44, UI_ICO_INFINITY, UI_COL_WHITE, face);
	} else {
		sprintf(num, "%d", s_repeat);
		{
			int ntw = ui_gfx_text_w(num, 2);
			int tx = mid_x + (zone_w - ntw) / 2;
			ui_gfx_text(tx, num_y + 1, num, 2, UI_COL_WHITE);
		}
	}

	lab_y = ly + bh - LABEL_H - 4 + oy;
	ui_font_draw_center(lx + ox, lab_y, bw - 3, LABEL_H, UISTR_PRINT, UI_COL_WHITE);
}

/* 只刷次数/∞，左右键加减用 */
static void print_draw_repeat_num(void)
{
	int lx, ly, lw, lh, bw, bh, zone_w, mid_x, num_y;
	char num[8];
	uint16_t face = s_col[HOME_CELL_PRINT];

	ui_gfx_cell(HOME_CELL_PRINT, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	zone_w = (bw - 3) / 3;
	mid_x = lx + zone_w;
	num_y = ly + (bh - LABEL_H - 36) / 2 + 4;
	if (num_y < ly + 10) num_y = ly + 10;
	ui_gfx_fill(mid_x + 2, num_y - 4, zone_w - 4, 44, face);
	if (s_repeat <= 0) {
		ui_icon_draw_box(mid_x, num_y - 4, zone_w, 44, UI_ICO_INFINITY, UI_COL_WHITE, face);
	} else {
		sprintf(num, "%d", s_repeat);
		{
			int ntw = ui_gfx_text_w(num, 2);
			int tx = mid_x + (zone_w - ntw) / 2;
			ui_gfx_text(tx, num_y + 1, num, 2, UI_COL_WHITE);
		}
	}
}

static void print_adjust_repeat(int dir)
{
	int old = s_repeat;
	/* 单文件，或焦点是队列最后一项时，允许 ∞ */
	int allow_inf = (s_pq_n <= 1) || (s_pq_focus == s_pq_n - 1);

	if (s_pq_n <= 0 || s_pq_focus < 0)
		return;

	if (dir < 0) {
		if (s_repeat > 1)
			s_repeat--;
		else if (s_repeat == 1 && allow_inf)
			s_repeat = 0; /* ∞ */
	} else if (dir > 0) {
		if (s_repeat <= 0)
			s_repeat = 1;
		else if (s_repeat < 99)
			s_repeat++;
	}
	if (s_repeat == old)
		return;
	s_pq[s_pq_focus].repeat = s_repeat;
	print_draw_repeat_num();
}

static void print_hold_start(int dir)
{
	s_print_hold_dir = dir;
	s_print_hold_rep = 0;
	s_print_hold_tick = getTick();
	s_print_arrow_tap = 1;
	s_press_tgt = PT_NONE;
	print_adjust_repeat(dir);
}

static void print_hold_stop(void)
{
	s_print_hold_dir = 0;
	s_print_hold_rep = 0;
}

/* 返回：-1 未点中；0 左减；1 中打印；2 右加 */
static int hit_print_btn(int tx, int ty)
{
	int lx, ly, lw, lh, bw, bh, zone_w, rel;

	ui_gfx_cell(HOME_CELL_PRINT, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	if (tx < lx || tx >= lx + bw || ty < ly || ty >= ly + bh)
		return -1;
	zone_w = (bw - 3) / 3;
	rel = tx - lx;
	if (rel < zone_w) return 0;
	if (rel >= 2 * zone_w) return 2;
	return 1;
}

static void draw_stop_btn(void)
{
	int lx, ly, lw, lh, bw, bh, ox, oy, pressed;
	uint16_t face;

	ui_gfx_cell(HOME_CELL_STOP, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	pressed = (s_press_tgt == HOME_CELL_STOP);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(UI_COL_STOP) : UI_COL_STOP;
	draw_raised(lx, ly, bw, bh, BTN_R, UI_COL_STOP, pressed);
	ui_icon_draw_box(lx + ox, ly + 6 + oy, bw - 3, bh - LABEL_H - 10, UI_ICO_STOP, UI_COL_WHITE, face);
	ui_font_draw_center(lx + ox, ly + bh - LABEL_H - 4 + oy, bw - 3, LABEL_H, UISTR_STOP, UI_COL_WHITE);
}

/* 只重绘对话框按钮，禁止全屏遮罩（按下反馈用） */
static void draw_dlg_btns(void)
{
	int ox, oy, bw, bh;

	if (!s_dlg)
		return;
	if (s_dlg_ok_w > 0) {
		bw = s_dlg_ok_w;
		bh = s_dlg_ok_h;
		ox = (s_press_tgt == PT_DLG_OK) ? 2 : 0;
		oy = (s_press_tgt == PT_DLG_OK) ? 2 : 0;
		ui_gfx_fill(s_dlg_ok_x - 1, s_dlg_ok_y - 1, bw + 6, bh + 6, UI_COL_TITLE2);
		draw_raised(s_dlg_ok_x, s_dlg_ok_y, bw, bh, 10, UI_COL_BTN1,
			    s_press_tgt == PT_DLG_OK);
		ui_font_draw_center(s_dlg_ok_x + ox, s_dlg_ok_y + oy, bw - 3, bh - 3,
				    UISTR_OK, UI_COL_WHITE);
	}
	if (s_dlg_cancel_w > 0) {
		bw = s_dlg_cancel_w;
		bh = s_dlg_cancel_h;
		ox = (s_press_tgt == PT_DLG_CANCEL) ? 2 : 0;
		oy = (s_press_tgt == PT_DLG_CANCEL) ? 2 : 0;
		ui_gfx_fill(s_dlg_cancel_x - 1, s_dlg_cancel_y - 1, bw + 6, bh + 6, UI_COL_TITLE2);
		draw_raised(s_dlg_cancel_x, s_dlg_cancel_y, bw, bh, 10,
			    (s_dlg == 3) ? UI_COL_STOP : UI_COL_BTN6,
			    s_press_tgt == PT_DLG_CANCEL);
		ui_font_draw_center(s_dlg_cancel_x + ox, s_dlg_cancel_y + oy, bw - 3, bh - 3,
				    (s_dlg == 3) ? UISTR_STOP : UISTR_CANCEL, UI_COL_WHITE);
	}
}

static void dlg_paint(void)
{
	int box_w = 420, box_h, box_x, box_y, th, y, bw, bh, gap;
	int i, show_n, line_h, list_top, list_bot;
	char line[56];
	const char *name;

	if (!s_dlg)
		return;

	th = ui_font_text_h();
	line_h = th + 6;
	if (s_dlg == 2) {
		show_n = s_pq_n;
		if (show_n < 1) show_n = 1;
		if (show_n > 12) show_n = 12;
		box_h = 120 + show_n * line_h + 80;
		if (box_h > 680) box_h = 680;
		if (box_h < 280) box_h = 280;
	} else {
		box_h = 220;
	}
	box_x = (UI_LOG_W - box_w) / 2;
	box_y = (UI_LOG_H - box_h) / 2;
	s_dlg_box_x = box_x;
	s_dlg_box_y = box_y;
	s_dlg_box_w = box_w;
	s_dlg_box_h = box_h;

	/* 保留主屏为背景，只叠画弹窗（不铺全屏黑底） */
	draw_raised(box_x, box_y, box_w, box_h, 14, UI_COL_TITLE2, 0);

	y = box_y + 24;
	if (s_dlg == 1) {
		ui_font_draw_center(box_x + 10, y, box_w - 20, th + 8, UISTR_TIP_SEL_FILE, UI_COL_WHITE);
		bw = 140;
		bh = 56;
		s_dlg_ok_x = box_x + (box_w - bw) / 2;
		s_dlg_ok_y = box_y + box_h - bh - 24;
		s_dlg_ok_w = bw;
		s_dlg_ok_h = bh;
		s_dlg_cancel_w = 0;
		draw_dlg_btns();
		return;
	}

	if (s_dlg == 3) {
		ui_font_draw_center(box_x + 10, y, box_w - 20, th + 8,
				    UISTR_NTF_NO_FILAMENT, UI_COL_WHITE);
		y += th + 20;
		ui_font_draw_center(box_x + 10, y, box_w - 20, th + 8,
				    UISTR_TIP_LOAD, UI_COL_WHITE);
		bw = 130;
		bh = 56;
		gap = 24;
		s_dlg_cancel_x = box_x + (box_w - bw * 2 - gap) / 2;
		s_dlg_cancel_y = box_y + box_h - bh - 24;
		s_dlg_cancel_w = bw;
		s_dlg_cancel_h = bh;
		s_dlg_ok_x = s_dlg_cancel_x + bw + gap;
		s_dlg_ok_y = s_dlg_cancel_y;
		s_dlg_ok_w = bw;
		s_dlg_ok_h = bh;
		draw_dlg_btns();
		return;
	}

	/* 确认排序打印计划：文件名 + 重复次数 */
	ui_font_draw_center(box_x + 10, y, box_w - 20, th + 4, UISTR_TIP_CFM_PRINT, UI_COL_WHITE);
	y += th + 12;
	list_top = y;
	list_bot = box_y + box_h - 56 - 36;
	show_n = s_pq_n;
	if (show_n > 12) show_n = 12;
	for (i = 0; i < show_n && y + line_h <= list_bot; i++) {
		int rep = s_pq[i].repeat;
		char shown[28];
		char rep_s[12];
		int tw;

		name = ui_marlin_sd_name(s_pq[i].sd_idx);
		if (!name) name = "-";
		strncpy(shown, name, sizeof(shown) - 1);
		shown[sizeof(shown) - 1] = 0;
		/* 过长截断 */
		if ((int)strlen(shown) > 18) {
			shown[17] = '.';
			shown[18] = 0;
		}
		if (rep <= 0)
			sprintf(rep_s, "xINF");
		else
			sprintf(rep_s, "x%d", rep);
		sprintf(line, "%d. %s", i + 1, shown);
		ui_gfx_text(box_x + 24, y + 2, line, 1, UI_COL_WHITE);
		tw = ui_gfx_text_w(rep_s, 1);
		ui_gfx_text(box_x + box_w - 24 - tw, y + 2, rep_s, 1, UI_COL_ON);
		y += line_h;
	}
	if (s_pq_n > show_n) {
		sprintf(line, "+%d", s_pq_n - show_n);
		ui_font_draw_center(box_x + 10, y, box_w - 20, th, line, UI_COL_WHITE);
	}
	(void)list_top;

	bw = 130;
	bh = 56;
	gap = 24;
	s_dlg_cancel_x = box_x + (box_w - bw * 2 - gap) / 2;
	s_dlg_cancel_y = box_y + box_h - bh - 24;
	s_dlg_cancel_w = bw;
	s_dlg_cancel_h = bh;
	s_dlg_ok_x = s_dlg_cancel_x + bw + gap;
	s_dlg_ok_y = s_dlg_cancel_y;
	s_dlg_ok_w = bw;
	s_dlg_ok_h = bh;
	draw_dlg_btns();
}

static void dlg_show_alert(void)
{
	s_dlg = 1;
	dlg_paint();
}

static void dlg_show_confirm(void)
{
	s_dlg = 2;
	dlg_paint();
}

static void dlg_show_filament(void)
{
	s_dlg = 3;
	dlg_paint();
}

void ui_page_home_show_filament(void)
{
	dlg_show_filament();
}

/* 关闭弹窗：只擦弹窗区域并重画被盖住的主屏控件（不全屏刷） */
static void dlg_close_restore(void)
{
	int x, y, w, h;

	s_dlg = 0;
	x = s_dlg_box_x;
	y = s_dlg_box_y;
	w = s_dlg_box_w + 8;
	h = s_dlg_box_h + 10;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x + w > UI_LOG_W) w = UI_LOG_W - x;
	if (y + h > UI_LOG_H) h = UI_LOG_H - y;
	if (w > 0 && h > 0)
		ui_gfx_fill(x, y, w, h, UI_COL_BG);

	s_list_chrome = 0;
	draw_list();
	draw_home_extrude_btn();
	draw_btn(5, UI_ICO_TOOL, UISTR_TOOL, 0);
	draw_print_btn();
	draw_stop_btn();
	if (ui_marlin_print_active())
		(void)ui_marlin_print_take_dirty();
}

static int dlg_hit(int lx, int ly, int x, int y, int w, int h)
{
	return (w > 0 && lx >= x && lx < x + w && ly >= y && ly < y + h);
}

/* 1=已处理 */
static int dlg_tap(int lx, int ly)
{
	if (!s_dlg)
		return 0;
	if (s_dlg == 1) {
		/* 提示框：点确定关闭 */
		if (dlg_hit(lx, ly, s_dlg_ok_x, s_dlg_ok_y, s_dlg_ok_w, s_dlg_ok_h))
			dlg_close_restore();
		return 1;
	}
	if (s_dlg == 3) {
		if (dlg_hit(lx, ly, s_dlg_ok_x, s_dlg_ok_y, s_dlg_ok_w, s_dlg_ok_h)) {
			ui_marlin_print_resume();
			dlg_close_restore();
			return 1;
		}
		if (dlg_hit(lx, ly, s_dlg_cancel_x, s_dlg_cancel_y, s_dlg_cancel_w, s_dlg_cancel_h)) {
			ui_marlin_print_stop();
			dlg_close_restore();
			return 1;
		}
		return 1;
	}
	if (dlg_hit(lx, ly, s_dlg_ok_x, s_dlg_ok_y, s_dlg_ok_w, s_dlg_ok_h)) {
		if (s_pq_n > 0) {
			ui_print_q_item_t items[UI_PQ_MAX];
			int i, w = 0;
			const char *path, *name;

			memset(items, 0, sizeof(items));
			for (i = 0; i < s_pq_n && w < UI_PQ_MAX; i++) {
				path = ui_marlin_sd_path(s_pq[i].sd_idx);
				name = ui_marlin_sd_name(s_pq[i].sd_idx);
				if (!path || ui_marlin_sd_is_dir(s_pq[i].sd_idx))
					continue;
				strncpy(items[w].path, path, sizeof(items[w].path) - 1);
				if (name)
					strncpy(items[w].name, name, sizeof(items[w].name) - 1);
				items[w].repeat = s_pq[i].repeat;
				w++;
			}
			if (w > 0) {
				ui_marlin_sd_print_queue(items, w);
				pq_clear(); /* 已提交运行队列，清点选 */
			}
		}
		dlg_close_restore();
		return 1;
	}
	if (dlg_hit(lx, ly, s_dlg_cancel_x, s_dlg_cancel_y, s_dlg_cancel_w, s_dlg_cancel_h)) {
		dlg_close_restore();
		return 1;
	}
	return 1; /* 吞掉背景点击 */
}

static void home_paint(void)
{
	page_paint_begin(LAY_HOME);
	s_list_chrome = 0;
	draw_list();
	draw_home_extrude_btn();
	draw_btn(5, UI_ICO_TOOL, UISTR_TOOL, 0);
	draw_print_btn();	/* 原设置位置 */
	draw_stop_btn();	/* 原打印位置，红色停止 */
	if (s_dlg)
		dlg_paint();
}

/* 按 s_press_tgt 重绘该控件（按下=内凹变暗，抬起=正常） */
static void home_redraw_press_tgt(int tgt)
{
	if (tgt == PT_LIST_UP) draw_list_bar_btn(0, s_press_tgt == PT_LIST_UP);
	else if (tgt == PT_LIST_DN) draw_list_bar_btn(1, s_press_tgt == PT_LIST_DN);
	else if (tgt == PT_LIST_RF) draw_list_bar_btn(2, s_press_tgt == PT_LIST_RF);
	else if (tgt == PT_PRINT_M)
		draw_print_btn();
	else if (tgt == HOME_CELL_STOP)
		draw_stop_btn();
	else if (tgt == 4)
		draw_home_extrude_btn();
	else if (tgt == 5)
		draw_btn(5, UI_ICO_TOOL, UISTR_TOOL, 0);
	else if (tgt == PT_DLG_OK || tgt == PT_DLG_CANCEL)
		draw_dlg_btns();
}

static void home_press(int lx, int ly)
{
	int z, bar, c;

	if (s_dlg) {
		if (dlg_hit(lx, ly, s_dlg_ok_x, s_dlg_ok_y, s_dlg_ok_w, s_dlg_ok_h))
			s_press_tgt = PT_DLG_OK;
		else if (dlg_hit(lx, ly, s_dlg_cancel_x, s_dlg_cancel_y, s_dlg_cancel_w, s_dlg_cancel_h))
			s_press_tgt = PT_DLG_CANCEL;
		else
			return;
		home_redraw_press_tgt(s_press_tgt);
		return;
	}

	s_print_arrow_tap = 0;
	bar = ui_marlin_print_active() ? -1 : hit_list_bar(lx, ly);
	if (bar == 0) s_press_tgt = PT_LIST_UP;
	else if (bar == 1) s_press_tgt = PT_LIST_DN;
	else if (bar == 2) s_press_tgt = PT_LIST_RF;
	else {
		z = hit_print_btn(lx, ly);
		if (z == 0) { print_hold_start(-1); return; }
		if (z == 2) { print_hold_start(+1); return; }
		if (z == 1) s_press_tgt = PT_PRINT_M;
		else {
			c = hit_btn(lx, ly);
			if (c == 4 || c == 5 || c == HOME_CELL_STOP)
				s_press_tgt = c;
			else
				return;
		}
	}
	home_redraw_press_tgt(s_press_tgt);
}

static void home_release(int lx, int ly)
{
	int tgt = s_press_tgt;
	(void)lx;
	(void)ly;
	if (s_print_hold_dir) {
		print_hold_stop();
		return;
	}
	if (tgt == PT_NONE)
		return;
	s_press_tgt = PT_NONE;
	home_redraw_press_tgt(tgt);
}

static void home_enter(void)
{
	s_scroll = 0;
	s_dlg = 0;
	s_print_panel_on = 0;
	s_press_tgt = PT_NONE;
	s_print_hold_dir = 0;
	s_print_arrow_tap = 0;
	pq_prune();
	if (s_repeat < 0) s_repeat = 1;
	if (!ui_marlin_sd_busy() && ui_marlin_sd_count() == 0)
		ui_marlin_sd_request();
	home_paint();
}

static void home_tap(int lx, int ly)
{
	int c, z;
	if (dlg_tap(lx, ly)) return;
	if (list_tap(lx, ly)) return;

	/* 左右箭头已在 press/长按改次数，不再刷整键、不触发打印 */
	if (s_print_arrow_tap) {
		s_print_arrow_tap = 0;
		return;
	}

	z = hit_print_btn(lx, ly);
	if (z == 1) {
		if (ui_marlin_print_active())
			return; /* 打印中不再弹确认 */
		pq_prune();
		if (s_pq_n > 0)
			dlg_show_confirm();
		else
			dlg_show_alert();
		return;
	}

	c = hit_btn(lx, ly);
	if (c == 4) ui_page_goto(UI_PAGE_EXTRUDE);
	else if (c == 5) ui_page_goto(UI_PAGE_TOOL);
	else if (c == HOME_CELL_STOP) {
		/* 停止：立即硬停（含 ∞/批量，先 M753 再中止 SD） */
		ui_marlin_print_stop();
	}
}

static void home_poll(void)
{
	unsigned now, need;

	if (s_print_hold_dir && !s_dlg) {
		now = getTick();
		need = s_print_hold_rep ? 80u : 400u;
		if (getTickDiff(now, s_print_hold_tick) >= need) {
			s_print_hold_tick = now;
			s_print_hold_rep = 1;
			print_adjust_repeat(s_print_hold_dir);
		}
	}

	if (s_dlg)
		return; /* 对话框打开时不刷新底图，避免盖住弹窗 */
	if (ui_marlin_print_take_dirty() || ui_marlin_sd_take_dirty())
		draw_list_update(); /* 打印状态 / 文件列表 */
	else
		chrome_xyz_refresh(0);
	{
		static int last0 = -1000, last1 = -1000;
		int dirty = ui_marlin_temp_take_dirty();
		int c0 = ui_marlin_temp_cur(0);
		int c1 = ui_marlin_temp_cur(1);

		/* 即使 dirty 标志漏了：值变化也重画（首页挤出按钮两侧温度） */
		if ((dirty || c0 != last0 || c1 != last1) && s_press_tgt != HOME_CELL_EXT) {
			last0 = c0;
			last1 = c1;
			home_draw_ext_temps();
		}
	}
}

void ui_page_home_bind(ui_page_vtbl_t *v)
{
	v->on_enter = home_enter;
	v->on_paint = home_paint;
	v->on_press = home_press;
	v->on_release = home_release;
	v->on_tap = home_tap;
	v->on_poll = home_poll;
}

typedef struct {
	const char *labs[8];
	ui_ico_t icos[8];
	void (*on_cell)(int);
} sub_def_t;

static sub_def_t *s_cur;

static void sub_paint(void)
{
	int i;
	s_press_tgt = PT_NONE;
	page_paint_begin(LAY_GRID);
	if (!s_cur) return;
	for (i = 0; i < 8; i++) {
		if (s_cur->labs[i] && s_cur->labs[i][0] && s_cur->labs[i][0] != '-')
			draw_btn(i, s_cur->icos[i], s_cur->labs[i], 0);
		else
			cell_erase(i); /* 宫格互切时擦掉空位旧按钮 */
	}
}

static void sub_poll(void)
{
	chrome_xyz_refresh(1);
}

static int sub_cell_valid(int c)
{
	return c >= 0 && c < 8 && s_cur && s_cur->labs[c] &&
	       s_cur->labs[c][0] && s_cur->labs[c][0] != '-';
}

static void sub_press(int lx, int ly)
{
	int c = hit_btn(lx, ly);
	if (!sub_cell_valid(c))
		return;
	s_press_tgt = c;
	draw_btn(c, s_cur->icos[c], s_cur->labs[c], 0);
}

static void sub_release(int lx, int ly)
{
	int c = s_press_tgt;
	(void)lx;
	(void)ly;
	if (c < 0 || c > 7)
		return;
	s_press_tgt = PT_NONE;
	if (sub_cell_valid(c))
		draw_btn(c, s_cur->icos[c], s_cur->labs[c], 0);
}

static void sub_tap(int lx, int ly)
{
	int c;
	if (ui_chrome_hit_back(lx, ly)) {
		ui_page_goto(UI_PAGE_HOME);
		return;
	}
	c = hit_btn(lx, ly);
	if (c >= 0 && s_cur && s_cur->on_cell)
		s_cur->on_cell(c);
}

static void sub_bind(ui_page_vtbl_t *v, void (*enter)(void))
{
	v->on_enter = enter;
	v->on_paint = sub_paint;
	v->on_press = sub_press;
	v->on_release = sub_release;
	v->on_tap = sub_tap;
	v->on_poll = sub_poll;
}

static int s_fan_on; /* 换料键：M106/M107 本地状态 */

static void tool_cell(int c)
{
	/* 顺序：移动 / 回零 / 换料(M106) / 蜂鸣器测试 / 触屏校准，返回固定右下角 */
	if (c == 0) {
		ui_page_goto(UI_PAGE_MOVE);
	} else if (c == 1) {
		ui_page_goto(UI_PAGE_HOME_AXES);
	} else if (c == 2) {
		/* 换料键改为风扇：关→M106 S255，开→M107 */
		if (s_fan_on) {
			ui_marlin_send("M107");
			s_fan_on = 0;
		} else {
			ui_marlin_send("M106 S255");
			s_fan_on = 1;
		}
		ui_beep_ms(80);
	} else if (c == 3) {
		ui_beep_ms(180); /* 蜂鸣器 I/O 测试 */
	} else if (c == 4) {
		ui_touch_calibrate();
		ui_page_goto(UI_PAGE_TOOL);
	} else if (c == 7) {
		ui_page_goto(UI_PAGE_HOME);
	}
}

static sub_def_t s_tool = {
	{ UISTR_MOVE, UISTR_HOME, UISTR_FILAMENT, UISTR_BEEP,
	  UISTR_CALIB, "-", "-", UISTR_BACK },
	{ UI_ICO_MOVE, UI_ICO_HOME, UI_ICO_FILAMENT, UI_ICO_STEP,
	  UI_ICO_LEVEL, UI_ICO_NONE, UI_ICO_NONE, UI_ICO_BACK },
	tool_cell
};

static void tool_enter(void) { s_cur = &s_tool; sub_paint(); }
void ui_page_tool_bind(ui_page_vtbl_t *v) { sub_bind(v, tool_enter); }

/*
 * 步距用 0.1mm 整数（1/10/100 = 0.1/1.0/10.0）。
 * nano.specs 下 sprintf 实际是 siprintf，%f 不会输出数字，
 * 以前 G1 变成 “G1 X F”，主板直接忽略，轴就不动。
 */
static int s_step_x10 = 10;
static char s_step_lab[8] = "1.0";
/* 移动轴点动/长按：cell 0..5；-1=无 */
static int s_move_hold_cell = -1;
static int s_move_hold_rep;
static unsigned s_move_hold_tick;
static int s_move_axis_tap; /* 轴键已在 press 处理，跳过 tap */
static int s_move_rel;	/* 已发 G91，松手再 G90 */

static void move_fmt_step_lab(void)
{
	sprintf(s_step_lab, "%d.%d", s_step_x10 / 10, s_step_x10 % 10);
}

/* 仅发一步 G1（相对）；按住期间勿夹 G91/G90/M114，FIFO 只有 15 格 */
static void move_step_g1(char axis, int neg, int feed)
{
	char cmd[40];
	int w = s_step_x10 / 10;
	int f = s_step_x10 % 10;

	if (neg)
		sprintf(cmd, "G1 %c-%d.%d F%d", axis, w, f, feed);
	else
		sprintf(cmd, "G1 %c%d.%d F%d", axis, w, f, feed);
	ui_marlin_send(cmd);
}

static void move_do_axis(int c)
{
	switch (c) {
	case 0: move_step_g1('X', 0, 3000); break;
	case 1: move_step_g1('X', 1, 3000); break;
	case 2: move_step_g1('Y', 0, 3000); break;
	case 3: move_step_g1('Y', 1, 3000); break;
	case 4: move_step_g1('Z', 0, 600); break;
	case 5: move_step_g1('Z', 1, 600); break;
	default: break;
	}
}

static void move_step_cycle(void)
{
	if (s_step_x10 <= 1)
		s_step_x10 = 10;
	else if (s_step_x10 <= 10)
		s_step_x10 = 100;
	else
		s_step_x10 = 1;
	move_fmt_step_lab();
	s_cur->labs[6] = s_step_lab;
	cell_erase(6);
	draw_btn(6, UI_ICO_STEP, s_step_lab, 0);
}

static void move_redraw_cell(int c)
{
	if (c < 0 || c > 7 || !s_cur)
		return;
	if (!s_cur->labs[c] || !s_cur->labs[c][0] || s_cur->labs[c][0] == '-')
		return;
	draw_btn(c, s_cur->icos[c], s_cur->labs[c], 0);
}

static void move_hold_start(int c)
{
	s_move_hold_cell = c;
	s_move_hold_rep = 0;
	s_move_hold_tick = getTick();
	s_move_axis_tap = 1;
	s_press_tgt = c;
	move_redraw_cell(c);
	ui_marlin_pos_pause(1); /* 暂停 M114，把带宽留给点动 */
	if (!s_move_rel) {
		ui_marlin_send("G91");
		s_move_rel = 1;
	}
	move_do_axis(c); /* 点动：按下立刻走一步 */
}

static void move_hold_stop(void)
{
	int c = s_move_hold_cell;

	s_move_hold_cell = -1;
	s_move_hold_rep = 0;
	if (s_move_rel) {
		ui_marlin_send("G90");
		s_move_rel = 0;
	}
	ui_marlin_pos_pause(0);
	ui_marlin_pos_kick(); /* 松手后再问一次坐标 */
	if (c >= 0 && c <= 5) {
		s_press_tgt = PT_NONE;
		move_redraw_cell(c);
	}
}

static sub_def_t s_move = {
	{ UISTR_XP, UISTR_XM, UISTR_YP, UISTR_YM, UISTR_ZP, UISTR_ZM, s_step_lab, UISTR_BACK },
	{ UI_ICO_AXIS_X, UI_ICO_AXIS_X, UI_ICO_AXIS_Y, UI_ICO_AXIS_Y,
	  UI_ICO_AXIS_Z, UI_ICO_AXIS_Z, UI_ICO_STEP, UI_ICO_BACK },
	0 /* 轴动作走 press/长按，不用 on_cell */
};

static void move_press(int lx, int ly)
{
	int c = hit_btn(lx, ly);

	s_move_axis_tap = 0;
	if (c >= 0 && c <= 5) {
		move_hold_start(c);
		return;
	}
	if (c == 6 || c == 7) {
		s_press_tgt = c;
		move_redraw_cell(c);
	}
}

static void move_release(int lx, int ly)
{
	int c = s_press_tgt;
	(void)lx;
	(void)ly;

	if (s_move_hold_cell >= 0) {
		move_hold_stop();
		return;
	}
	if (c == 6 || c == 7) {
		s_press_tgt = PT_NONE;
		move_redraw_cell(c);
	}
}

static void move_tap(int lx, int ly)
{
	int c;

	if (s_move_axis_tap) {
		s_move_axis_tap = 0;
		return; /* 轴键点动/长按已在 press/poll 完成 */
	}
	c = hit_btn(lx, ly);
	if (c == 6)
		move_step_cycle();
	else if (c == 7)
		ui_page_goto(UI_PAGE_TOOL);
}

static void move_poll(void)
{
	unsigned now, need;

	if (s_move_hold_cell >= 0) {
		now = getTick();
		/* 首步已在按下时发出；350ms 后连发，约 5 步/秒（每步仅 1 条 G1） */
		need = s_move_hold_rep ? 200u : 350u;
		if (getTickDiff(now, s_move_hold_tick) >= need) {
			s_move_hold_tick = now;
			s_move_hold_rep = 1;
			move_do_axis(s_move_hold_cell);
		}
		return; /* 按住时不刷顶栏，减轻负担 */
	}
	chrome_xyz_refresh(1);
}

static void move_leave(void)
{
	if (s_move_hold_cell >= 0 || s_move_rel)
		move_hold_stop();
	else
		ui_marlin_pos_pause(0);
}

static void move_enter(void)
{
	s_step_x10 = 10;
	move_fmt_step_lab();
	s_move.labs[6] = s_step_lab;
	s_move_hold_cell = -1;
	s_move_hold_rep = 0;
	s_move_axis_tap = 0;
	s_move_rel = 0;
	ui_marlin_pos_pause(0);
	s_cur = &s_move;
	sub_paint();
}

void ui_page_move_bind(ui_page_vtbl_t *v)
{
	v->on_enter = move_enter;
	v->on_paint = sub_paint;
	v->on_press = move_press;
	v->on_release = move_release;
	v->on_tap = move_tap;
	v->on_poll = move_poll;
}

static void home_axes_cell(int c)
{
	if (c == 0) ui_marlin_send("G28 X0");
	else if (c == 1) ui_marlin_send("G28 Y0");
	else if (c == 2) ui_marlin_send("G28 Z0");
	else if (c == 3) ui_marlin_send("G28");
	else if (c == 4) ui_marlin_send("M84");
	else if (c == 7) ui_page_goto(UI_PAGE_TOOL);
	if (c >= 0 && c <= 3)
		ui_marlin_pos_kick();
}

static sub_def_t s_home_axes = {
	{ "X", "Y", "Z", UISTR_ALL, UISTR_CLOSE, "-", "-", UISTR_BACK },
	{ UI_ICO_AXIS_X, UI_ICO_AXIS_Y, UI_ICO_AXIS_Z, UI_ICO_ALL,
	  UI_ICO_CLOSE, UI_ICO_NONE, UI_ICO_NONE, UI_ICO_BACK },
	home_axes_cell
};

static void home_axes_enter(void) { s_cur = &s_home_axes; sub_paint(); }
void ui_page_home_axes_bind(ui_page_vtbl_t *v) { sub_bind(v, home_axes_enter); }

static void preheat_cell(int c)
{
	char cmd[32];
	if (c == 0) { sprintf(cmd, "M104 T0 S%d", UI_TEMP_MAX); ui_marlin_send(cmd); }
	else if (c == 1) ui_marlin_send("M104 T0 S0");
	else if (c == 2) { sprintf(cmd, "M140 S%d", 60); ui_marlin_send(cmd); }
	else if (c == 3) ui_marlin_send("M140 S0");
	else if (c == 7) ui_page_goto(UI_PAGE_TOOL);
	if (c >= 0 && c <= 3)
		ui_marlin_temp_kick(); /* 预热/热床发完命令立刻回读一次温度 */
}

static sub_def_t s_preheat = {
	{ UISTR_HEAT, UISTR_STOP, UISTR_BED, UISTR_CLOSE, "-", "-", "-", UISTR_BACK },
	{ UI_ICO_HEAT, UI_ICO_STOP, UI_ICO_BED, UI_ICO_CLOSE,
	  UI_ICO_NONE, UI_ICO_NONE, UI_ICO_NONE, UI_ICO_BACK },
	preheat_cell
};

static void preheat_enter(void) { s_cur = &s_preheat; sub_paint(); }
void ui_page_preheat_bind(ui_page_vtbl_t *v) { sub_bind(v, preheat_enter); }

static int s_ext_tool;
static int s_ext_on_slider;
static int s_flow_pct = 100;
static int s_ext_len_load = 10;		/* 进料行程 1..100 */
static int s_ext_len_unload = 10;	/* 退料行程 1..100，互不同步 */
static int s_ext_hold_dir;	/* -1/0/+1 长按连加方向 */
static int s_ext_hold_cell;	/* 0/1=调温 2=进料 3=退料 */
static int s_ext_hold_rep;	/* 0=首击后等待，1=已进入连发 */
static unsigned s_ext_hold_tick;
static unsigned s_ext_hold_t0;	/* 按下时刻，调温满 2s 后改 10℃ 步进 */
static int s_ext_hold_coarse;	/* 1=已进入 10℃ 步进 */
static int s_ext_arrow_tap;	/* 1=左右箭头已处理，抬起不再 tap 运行 */
static int s_ext_tgt[2];		/* T0/T1 设定，箭头改这个 */
static int s_ext_sent[2] = { -1, -1 };
static int s_ext_user[2];		/* 本页用户改过，不再用回读温度覆盖设定 */
static ui_slider_t s_flow;

static int *ext_len_ptr(int cell)
{
	return (cell == 3) ? &s_ext_len_unload : &s_ext_len_load;
}

/* 进/退料键：左减 中运行 右加；两键数值独立。左右箭头不触发整键下沉 */
static void draw_ext_len_btn(int cell, const char *label)
{
	int lx, ly, lw, lh, bw, bh, zone_w, mid_x, num_y, lab_y;
	int bx, by, bwz, bhz, tw, th, ox, oy, pressed, zpress;
	int pl, pm, pr, len;
	char num[8];
	uint16_t bg = s_col[cell & 7], face, pad;

	if (cell == 2) {
		pl = PT_LOAD_L; pm = PT_LOAD_M; pr = PT_LOAD_R;
	} else {
		pl = PT_UNLOAD_L; pm = PT_UNLOAD_M; pr = PT_UNLOAD_R;
	}
	len = *ext_len_ptr(cell);

	ui_gfx_cell(cell, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	/* 仅中间“运行”区触发宫格按压下沉；左右箭头只亮局部 */
	pressed = (s_press_tgt == pm);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(bg) : bg;
	draw_raised(lx, ly, bw, bh, BTN_R, bg, pressed);

	zone_w = (bw - 3) / 3;
	mid_x = lx + zone_w + ox;
	num_y = ly + (bh - LABEL_H - 36) / 2 + 4 + oy + EXT_CTRL_YOFF;
	if (num_y < ly + 10) num_y = ly + 10;

	bwz = zone_w - 12;
	bhz = 36;
	bx = lx + 8 + ox;
	by = num_y;
	pad = col_darken(face);
	zpress = (s_press_tgt == pl);
	ui_gfx_round_fill(bx, by, bwz, bhz, 10, zpress ? col_darken(pad) : pad);
	zpress = (s_press_tgt == pr);
	ui_gfx_round_fill(lx + 2 * zone_w + 4 + ox, by, bwz, bhz, 10,
			  zpress ? col_darken(pad) : pad);

	tw = 14;
	th = 22;
	draw_tri(bx + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 1, UI_COL_WHITE);
	draw_tri(lx + 2 * zone_w + 4 + ox + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 0, UI_COL_WHITE);

	sprintf(num, "%d", len);
	{
		int ntw = ui_gfx_text_w(num, 2);
		int tx = mid_x + (zone_w - ntw) / 2;
		ui_gfx_text(tx, num_y + 1, num, 2, UI_COL_WHITE);
	}

	lab_y = ly + bh - LABEL_H - 4 + oy;
	ui_font_draw_center(lx + ox, lab_y, bw - 3, LABEL_H, label, UI_COL_WHITE);
}

/* 返回：-1 未点中；0 左减；1 中运行；2 右加 */
static int hit_ext_len_btn(int cell, int tx, int ty)
{
	int lx, ly, lw, lh, bw, bh, zone_w, rel;

	ui_gfx_cell(cell, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	if (tx < lx || tx >= lx + bw || ty < ly || ty >= ly + bh)
		return -1;
	zone_w = (bw - 3) / 3;
	rel = tx - lx;
	if (rel < zone_w) return 0;
	if (rel >= 2 * zone_w) return 2;
	return 1;
}

/* T0/T1：上当前 下设定；左右箭头调设定；中间点选当前工具 */
static void extrude_temp_layout(int cell, int *lx, int *ly, int *bw, int *bh,
			       int *zone_w, int *mid_x, int *tgt_y, int *cur_y)
{
	int lw, lh;

	ui_gfx_cell(cell, lx, ly, &lw, &lh);
	*bw = lw - 6;
	*bh = lh - 6;
	*zone_w = (*bw - 3) / 3;
	*mid_x = *lx + *zone_w;
	*tgt_y = *ly + (*bh - LABEL_H - 36) / 2 + 4 + EXT_CTRL_YOFF;
	if (*tgt_y < *ly + 10)
		*tgt_y = *ly + 10;
	*cur_y = *tgt_y - ui_gfx_text_ch(2) - 4;
	if (*cur_y < *ly + 6)
		*cur_y = *ly + 6;
}

static void extrude_draw_temp_num(int cell)
{
	int lx, ly, bw, bh, zone_w, mid_x, tgt_y, cur_y, ntw, tx;
	char num[8];
	uint16_t face = s_col[cell & 7];
	int ch = ui_gfx_text_ch(2);

	if (cell < 0 || cell > 1)
		return;
	extrude_temp_layout(cell, &lx, &ly, &bw, &bh, &zone_w, &mid_x, &tgt_y, &cur_y);
	ui_gfx_fill(mid_x + 2, cur_y, zone_w - 4, ch + 2, face);
	temp_fmt(ui_marlin_temp_cur(cell), num);
	ntw = ui_gfx_text_w(num, 2);
	tx = mid_x + (zone_w - ntw) / 2;
	ui_gfx_text(tx, cur_y, num, 2, UI_COL_WHITE);

	ui_gfx_fill(mid_x + 2, tgt_y, zone_w - 4, 40, face);
	temp_fmt(s_ext_tgt[cell], num);
	ntw = ui_gfx_text_w(num, 2);
	tx = mid_x + (zone_w - ntw) / 2;
	ui_gfx_text(tx, tgt_y + 1, num, 2, UI_COL_WHITE);
}

static void draw_ext_temp_btn(int cell)
{
	int lx, ly, bw, bh, zone_w, mid_x, tgt_y, cur_y, lab_y;
	int bx, by, bwz, bhz, tw, th, ox, oy, pressed, ntw, tx;
	char num[8];
	const char *lab = (cell == 0) ? "T0" : "T1";
	uint16_t bg = s_col[cell & 7], face, pad;

	extrude_temp_layout(cell, &lx, &ly, &bw, &bh, &zone_w, &mid_x, &tgt_y, &cur_y);
	pressed = (s_press_tgt == cell);
	ox = pressed ? 2 : 0;
	oy = pressed ? 2 : 0;
	face = pressed ? col_darken(bg) : bg;
	draw_raised(lx, ly, bw, bh, BTN_R, bg, pressed);
	if (s_ext_tool == cell)
		ui_gfx_round_rect(lx + ox, ly + oy, bw - 3, bh - 3, BTN_R, 4, UI_COL_ON);

	mid_x += ox;
	tgt_y += oy;
	cur_y += oy;

	bwz = zone_w - 12;
	bhz = 36;
	bx = lx + 8 + ox;
	by = tgt_y;
	pad = col_darken(face);
	ui_gfx_round_fill(bx, by, bwz, bhz, 10, pad);
	ui_gfx_round_fill(lx + 2 * zone_w + 4 + ox, by, bwz, bhz, 10, pad);
	tw = 14;
	th = 22;
	draw_tri(bx + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 1, UI_COL_WHITE);
	draw_tri(lx + 2 * zone_w + 4 + ox + (bwz - tw) / 2, by + (bhz - th) / 2, tw, th, 0, UI_COL_WHITE);

	temp_fmt(ui_marlin_temp_cur(cell), num);
	ntw = ui_gfx_text_w(num, 2);
	tx = mid_x + (zone_w - ntw) / 2;
	ui_gfx_text(tx, cur_y, num, 2, UI_COL_WHITE);

	temp_fmt(s_ext_tgt[cell], num);
	ntw = ui_gfx_text_w(num, 2);
	tx = mid_x + (zone_w - ntw) / 2;
	ui_gfx_text(tx, tgt_y + 1, num, 2, UI_COL_WHITE);

	lab_y = ly + oy + bh - LABEL_H + (LABEL_H - ui_gfx_text_ch(2)) / 2 - 6;
	ntw = ui_gfx_text_w(lab, 2);
	tx = lx + ox + (bw - 3 - ntw) / 2;
	ui_gfx_text(tx, lab_y, lab, 2, UI_COL_WHITE);
}

static void extrude_send_temp(int tool)
{
	int t;

	if (tool < 0 || tool > 1)
		return;
	t = s_ext_tgt[tool];
	if (t < 0)
		t = 0;
	if (t == s_ext_sent[tool])
		return;
	ui_marlin_temp_set(tool, t);
	s_ext_sent[tool] = t;
	ui_marlin_temp_kick();
}

static void extrude_sync_tgt(int tool)
{
	int t, cur;

	if (tool < 0 || tool > 1)
		return;
	if (s_ext_hold_dir && s_ext_hold_cell == tool)
		return;
	t = ui_marlin_temp_tgt(tool);
	cur = ui_marlin_temp_cur(tool);
	if (t < 0) {
		if (s_ext_tgt[tool] < 0)
			s_ext_tgt[tool] = 0;
		return;
	}
	/* 用户已改过：只有主板目标明显不是当前温度时才跟（G-code 改温） */
	if (s_ext_user[tool]) {
		if (cur >= 0 && t == cur)
			return;
		if (t == s_ext_tgt[tool])
			return;
	}
	if (cur >= 0 && t == cur && s_ext_tgt[tool] >= 0 && s_ext_tgt[tool] != t)
		return;
	s_ext_tgt[tool] = t;
	s_ext_sent[tool] = t;
}

static void extrude_adjust_temp(int tool, int dir)
{
	int old, t, coarse;

	if (tool < 0 || tool > 1)
		return;
	if (s_ext_tgt[tool] < 0)
		s_ext_tgt[tool] = 0;
	old = s_ext_tgt[tool];
	t = old;
	coarse = (s_ext_hold_dir &&
		  getTickDiff(getTick(), s_ext_hold_t0) >= 2000u);
	if (coarse) {
		if (!s_ext_hold_coarse) {
			s_ext_hold_coarse = 1;
			/* 第一次进 10℃：按方向对齐到 10 的倍数 */
			if (dir > 0)
				t = ((t + 10) / 10) * 10;
			else {
				t = (t / 10) * 10;
				if (t == old && t > 0)
					t -= 10;
			}
		} else if (dir > 0) {
			t += 10;
		} else {
			t -= 10;
		}
	} else if (dir < 0) {
		if (t > 0)
			t--;
	} else if (dir > 0) {
		if (t < UI_TEMP_MAX)
			t++;
	}
	if (t < 0)
		t = 0;
	if (t > UI_TEMP_MAX)
		t = UI_TEMP_MAX;
	if (t == old)
		return;
	s_ext_tgt[tool] = t;
	s_ext_user[tool] = 1;
	extrude_draw_temp_num(tool);
	if (!s_ext_hold_rep)
		extrude_send_temp(tool);
}

static void extrude_redraw_len_btns(void)
{
	draw_ext_len_btn(2, UISTR_LOAD);
	draw_ext_len_btn(3, UISTR_UNLOAD);
}

/* 只刷对应键中间数字，长按连加时避免整键重绘 */
static void extrude_draw_len_num(int cell)
{
	int lx, ly, lw, lh, bw, bh, zone_w, mid_x, num_y, len;
	char num[8];
	uint16_t face = s_col[cell & 7];

	len = *ext_len_ptr(cell);
	ui_gfx_cell(cell, &lx, &ly, &lw, &lh);
	bw = lw - 6;
	bh = lh - 6;
	zone_w = (bw - 3) / 3;
	mid_x = lx + zone_w;
	num_y = ly + (bh - LABEL_H - 36) / 2 + 4 + EXT_CTRL_YOFF;
	sprintf(num, "%d", len);
	{
		int ntw = ui_gfx_text_w(num, 2);
		int tx = mid_x + (zone_w - ntw) / 2;
		ui_gfx_text(tx, num_y + 1, num, 2, UI_COL_WHITE);
	}
}

static void extrude_adjust_len(int cell, int dir)
{
	int *plen = ext_len_ptr(cell);
	int old = *plen;

	if (dir < 0) {
		if (*plen > 1)
			(*plen)--;
	} else if (dir > 0) {
		if (*plen < 100)
			(*plen)++;
	}
	if (*plen == old)
		return;
	extrude_draw_len_num(cell); /* 只刷当前键数字，进退料不同步 */
}

static void extrude_hold_start(int cell, int dir)
{
	s_ext_hold_dir = dir;
	s_ext_hold_cell = cell;
	s_ext_hold_rep = 0;
	s_ext_hold_tick = getTick();
	s_ext_hold_t0 = s_ext_hold_tick;
	s_ext_hold_coarse = 0;
	s_ext_arrow_tap = 1;
	s_press_tgt = PT_NONE; /* 左右键不进按压态，避免刷整键 */
	if (cell <= 1)
		extrude_adjust_temp(cell, dir);
	else
		extrude_adjust_len(cell, dir);
}

static void extrude_hold_stop(void)
{
	int cell = s_ext_hold_cell;

	s_ext_hold_dir = 0;
	s_ext_hold_cell = 0;
	s_ext_hold_rep = 0;
	s_ext_hold_coarse = 0;
	if (cell == 0 || cell == 1)
		extrude_send_temp(cell);
}

static void extrude_run_len(int unload)
{
	char cmd[28];
	int len = unload ? s_ext_len_unload : s_ext_len_load;

	sprintf(cmd, "T%d", s_ext_tool);
	ui_marlin_send(cmd);
	ui_marlin_send("G91");
	if (unload)
		sprintf(cmd, "G1 E-%d F300", len);
	else
		sprintf(cmd, "G1 E%d F300", len);
	ui_marlin_send(cmd);
	ui_marlin_send("G90");
}

/* 挤出流量：M221 Snnn（中间默认 100%） */
static void extrude_send_flow(void)
{
	char cmd[24];
	sprintf(cmd, "M221 S%d", s_flow_pct);
	ui_marlin_send(cmd);
}

static void extrude_flow_on_change(void *user, int value)
{
	(void)user;
	s_flow_pct = value;
}

static void extrude_flow_layout(void)
{
	int x4, y4, w4, h4, x5, y5, w5, h5;

	ui_gfx_cell(4, &x4, &y4, &w4, &h4);
	ui_gfx_cell(5, &x5, &y5, &w5, &h5);
	s_flow.box.x = x4 + 4;
	s_flow.box.y = y4 + 10;
	s_flow.box.w = (x5 + w5) - x4 - 8;
	s_flow.box.h = h4 - 20;
	s_flow.minv = 50;
	s_flow.maxv = 150;
	s_flow.value = s_flow_pct;
	s_flow.dragging = 0;
	s_flow.col_track = UI_COL_TITLE;
	s_flow.col_fill = UI_COL_BTN1;
	s_flow.col_knob = UI_COL_WHITE;
	s_flow.label = UISTR_FLOW;
	s_flow.on_change = extrude_flow_on_change;
	s_flow.user = 0;
	s_flow._kx = -1;
	s_flow._tick = 0;
}

static void extrude_tools(void)
{
	extrude_sync_tgt(0);
	extrude_sync_tgt(1);
	draw_ext_temp_btn(0);
	draw_ext_temp_btn(1);
}

static void extrude_draw_cell(int c)
{
	if (c == 0 || c == 1)
		draw_ext_temp_btn(c);
	else if (c == 2)
		draw_ext_len_btn(2, UISTR_LOAD);
	else if (c == 3)
		draw_ext_len_btn(3, UISTR_UNLOAD);
	else if (c == 7)
		draw_btn(7, UI_ICO_BACK, UISTR_BACK, 0);
	else if (c == PT_LOAD_L || c == PT_LOAD_M || c == PT_LOAD_R)
		draw_ext_len_btn(2, UISTR_LOAD);
	else if (c == PT_UNLOAD_L || c == PT_UNLOAD_M || c == PT_UNLOAD_R)
		draw_ext_len_btn(3, UISTR_UNLOAD);
}

static void extrude_paint(void)
{
	s_press_tgt = PT_NONE;
	s_ext_on_slider = 0;
	s_ext_hold_dir = 0;
	s_ext_hold_rep = 0;
	s_ext_arrow_tap = 0;
	page_paint_begin(LAY_EXTRUDE);
	extrude_tools();
	extrude_redraw_len_btns();
	draw_btn(7, UI_ICO_BACK, UISTR_BACK, 0);
	extrude_flow_layout();
	ui_slider_draw(&s_flow);
}

static void extrude_press(int lx, int ly)
{
	int c, z;

	if (ui_slider_press(&s_flow, lx, ly)) {
		s_ext_on_slider = 1;
		s_press_tgt = PT_NONE;
		s_ext_hold_dir = 0;
		return;
	}
	s_ext_on_slider = 0;
	s_ext_arrow_tap = 0;

	z = hit_ext_len_btn(0, lx, ly);
	if (z == 0) { extrude_hold_start(0, -1); return; }
	if (z == 2) { extrude_hold_start(0, +1); return; }
	if (z == 1) {
		s_press_tgt = 0;
		draw_ext_temp_btn(0);
		return;
	}

	z = hit_ext_len_btn(1, lx, ly);
	if (z == 0) { extrude_hold_start(1, -1); return; }
	if (z == 2) { extrude_hold_start(1, +1); return; }
	if (z == 1) {
		s_press_tgt = 1;
		draw_ext_temp_btn(1);
		return;
	}

	z = hit_ext_len_btn(2, lx, ly);
	if (z == 0) { extrude_hold_start(2, -1); return; }
	if (z == 2) { extrude_hold_start(2, +1); return; }
	if (z == 1) {
		s_press_tgt = PT_LOAD_M;
		draw_ext_len_btn(2, UISTR_LOAD);
		return;
	}

	z = hit_ext_len_btn(3, lx, ly);
	if (z == 0) { extrude_hold_start(3, -1); return; }
	if (z == 2) { extrude_hold_start(3, +1); return; }
	if (z == 1) {
		s_press_tgt = PT_UNLOAD_M;
		draw_ext_len_btn(3, UISTR_UNLOAD);
		return;
	}

	c = hit_btn(lx, ly);
	if (c != 0 && c != 1 && c != 7)
		return;
	s_press_tgt = c;
	extrude_draw_cell(c);
}

static void extrude_drag(int lx, int ly)
{
	if (s_ext_on_slider)
		ui_slider_drag(&s_flow, lx, ly);
}

static void extrude_release(int lx, int ly)
{
	int c = s_press_tgt;
	(void)lx;
	(void)ly;

	if (s_ext_on_slider) {
		ui_slider_release(&s_flow);
		extrude_send_flow();
		return;
	}
	if (s_ext_hold_dir) {
		extrude_hold_stop();
		return;
	}
	if (c == PT_NONE)
		return;
	s_press_tgt = PT_NONE;
	extrude_draw_cell(c);
}

static void extrude_tap(int lx, int ly)
{
	int c, z;
	char cmd[8];

	if (s_ext_on_slider) {
		s_ext_on_slider = 0;
		return;
	}
	/* 左右箭头已在 press/长按里改完数值，不再走宫格 tap */
	if (s_ext_arrow_tap) {
		s_ext_arrow_tap = 0;
		return;
	}
	if (ui_chrome_hit_back(lx, ly)) {
		ui_page_goto(UI_PAGE_HOME);
		return;
	}

	z = hit_ext_len_btn(2, lx, ly);
	if (z == 1) { extrude_run_len(0); return; }

	z = hit_ext_len_btn(3, lx, ly);
	if (z == 1) { extrude_run_len(1); return; }

	c = hit_btn(lx, ly);
	if (c == 0 || c == 1) {
		/* 打印中：T0/T1 块只能（用箭头）调温，不能切换当前喷头 */
		if (ui_marlin_print_active())
			return;
		s_ext_tool = c;
		sprintf(cmd, "T%d", s_ext_tool);
		ui_marlin_send(cmd);
		extrude_tools();
		return;
	}
	if (c == 7) ui_page_goto(UI_PAGE_HOME);
}

static void extrude_poll(void)
{
	unsigned now, need;

	if (s_ext_hold_dir) {
		now = getTick();
		need = s_ext_hold_rep ? 80u : 400u; /* 首击后 400ms，之后约 12.5 次/秒 */
		if (s_ext_hold_cell <= 1 && s_ext_hold_coarse)
			need = 160u; /* 10℃ 步进稍慢，避免冲过 */
		if (getTickDiff(now, s_ext_hold_tick) >= need) {
			s_ext_hold_tick = now;
			s_ext_hold_rep = 1;
			if (s_ext_hold_cell <= 1)
				extrude_adjust_temp(s_ext_hold_cell, s_ext_hold_dir);
			else
				extrude_adjust_len(s_ext_hold_cell, s_ext_hold_dir);
		}
	}
	if (ui_marlin_temp_take_dirty()) {
		extrude_sync_tgt(0);
		extrude_sync_tgt(1);
		extrude_draw_temp_num(0);
		extrude_draw_temp_num(1);
	}
	chrome_xyz_refresh(1);
}

static void extrude_enter(void)
{
	s_ext_hold_dir = 0;
	s_ext_hold_cell = 0;
	s_ext_arrow_tap = 0;
	s_ext_tgt[0] = 0;
	s_ext_tgt[1] = 0;
	s_ext_sent[0] = -1;
	s_ext_sent[1] = -1;
	s_ext_user[0] = 0;
	s_ext_user[1] = 0;
	extrude_sync_tgt(0);
	extrude_sync_tgt(1);
	if (s_ext_len_load < 1) s_ext_len_load = 1;
	if (s_ext_len_load > 100) s_ext_len_load = 100;
	if (s_ext_len_unload < 1) s_ext_len_unload = 1;
	if (s_ext_len_unload > 100) s_ext_len_unload = 100;
	extrude_paint();
}

void ui_page_extrude_bind(ui_page_vtbl_t *v)
{
	v->on_enter = extrude_enter;
	v->on_paint = extrude_paint;
	v->on_press = extrude_press;
	v->on_drag = extrude_drag;
	v->on_release = extrude_release;
	v->on_tap = extrude_tap;
	v->on_poll = extrude_poll;
}

static void set_cell(int c)
{
	if (c == 0) ui_marlin_sd_request();
	else if (c == 1) {
		ui_touch_calibrate();
		ui_page_goto(UI_PAGE_SET);
	}
	else if (c == 7) ui_page_goto(UI_PAGE_HOME);
}

static sub_def_t s_set = {
	{ UISTR_REFRESH, UISTR_CALIB, "-", "-", "-", "-", "-", UISTR_BACK },
	{ UI_ICO_REFRESH, UI_ICO_LEVEL, UI_ICO_NONE, UI_ICO_NONE,
	  UI_ICO_NONE, UI_ICO_NONE, UI_ICO_NONE, UI_ICO_BACK },
	set_cell
};

static void set_enter(void) { s_cur = &s_set; sub_paint(); }
void ui_page_set_bind(ui_page_vtbl_t *v) { sub_bind(v, set_enter); }

static void more_cell(int c)
{
	if (c == 0) ui_page_goto(UI_PAGE_PREHEAT);
	else if (c == 1) ui_page_goto(UI_PAGE_MOVE);
	else if (c == 2) ui_page_goto(UI_PAGE_HOME_AXES);
	else if (c == 7) ui_page_goto(UI_PAGE_HOME);
}

static sub_def_t s_more = {
	{ UISTR_PREHEAT, UISTR_MOVE, UISTR_HOME, "-", "-", "-", "-", UISTR_BACK },
	{ UI_ICO_PREHEAT, UI_ICO_MOVE, UI_ICO_HOME, UI_ICO_NONE,
	  UI_ICO_NONE, UI_ICO_NONE, UI_ICO_NONE, UI_ICO_BACK },
	more_cell
};

static void more_enter(void) { s_cur = &s_more; sub_paint(); }
void ui_page_more_bind(ui_page_vtbl_t *v) { sub_bind(v, more_enter); }

static ui_page_id_t s_page = UI_PAGE_HOME;
static ui_page_vtbl_t s_vtbl[8];
static int s_inited;

static void ensure_bind(void)
{
	if (s_inited) return;
	memset(s_vtbl, 0, sizeof(s_vtbl));
	ui_page_home_bind(&s_vtbl[UI_PAGE_HOME]);
	ui_page_tool_bind(&s_vtbl[UI_PAGE_TOOL]);
	ui_page_move_bind(&s_vtbl[UI_PAGE_MOVE]);
	ui_page_home_axes_bind(&s_vtbl[UI_PAGE_HOME_AXES]);
	ui_page_preheat_bind(&s_vtbl[UI_PAGE_PREHEAT]);
	ui_page_extrude_bind(&s_vtbl[UI_PAGE_EXTRUDE]);
	ui_page_set_bind(&s_vtbl[UI_PAGE_SET]);
	ui_page_more_bind(&s_vtbl[UI_PAGE_MORE]);
	s_inited = 1;
}

void ui_page_goto(ui_page_id_t id)
{
	ensure_bind();
	if ((int)id < 0 || (int)id >= 8)
		id = UI_PAGE_HOME;
	if (s_page == UI_PAGE_MOVE && id != UI_PAGE_MOVE)
		move_leave(); /* 离开前恢复 G90，并解除 M114 暂停 */
	s_press_tgt = PT_NONE;
	s_page = id;
	if (s_vtbl[id].on_enter)
		s_vtbl[id].on_enter();
}

ui_page_id_t ui_page_current(void)
{
	return s_page;
}

const ui_page_vtbl_t *ui_page_vtbl(void)
{
	ensure_bind();
	return &s_vtbl[s_page];
}
