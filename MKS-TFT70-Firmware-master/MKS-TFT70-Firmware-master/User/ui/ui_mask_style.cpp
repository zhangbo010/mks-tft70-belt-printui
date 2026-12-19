#include "draw_ui.h"
#include "ui_mask_style.h"
#include "ili9320.h"
#include <stdio.h>
#include <string.h>

#if UI_MASK_HOME

extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz18;

#define UI_LOGO_XY	((BTN_X_PIXEL - UI_LOGO_SIZE) / 2)
#define UI_LOGO_YY	((BTN_Y_PIXEL - UI_LOGO_SIZE) / 2)
/* 0..255 设计单位 → 像素，铺满图标区便于几何居中 */
#define UI_P(n)		(((n) * (UI_LOGO_SIZE - 1)) / 255)

static GUI_COLOR ui_dim_color(GUI_COLOR c)
{
	U32 r = (c & 0xFFu) >> 1;
	U32 g = ((c >> 8) & 0xFFu) >> 1;
	U32 b = ((c >> 16) & 0xFFu) >> 1;
	return (GUI_COLOR)((b << 16) | (g << 8) | r);
}

void UI_ApplyMaskTheme(void)
{
	gCfgItems.background_color = UI_TILE_BG;
	gCfgItems.title_color = GUI_WHITE;
	gCfgItems.state_background_color = UI_TILE_TITLE_BG;
	gCfgItems.state_text_color = GUI_WHITE;
	gCfgItems.btn_color = UI_TILE_PREHEAT;
	gCfgItems.btn_textcolor = GUI_WHITE;
	gCfgItems.btn_state_color = UI_TILE_MOVE;
	gCfgItems.btn_state_textcolor = GUI_WHITE;
	gCfgItems.btn_state_sel_color = UI_TILE_PRINT;
	gCfgItems.btn_state_sel_textcolor = GUI_WHITE;
	gCfgItems.back_btn_color = UI_TILE_SET;
	gCfgItems.back_btn_textcolor = GUI_WHITE;
	gCfgItems.dialog_btn_color = UI_TILE_LEVEL;
	gCfgItems.dialog_btn_textcolor = GUI_WHITE;
	gCfgItems.printfile_color = UI_TILE_HOME;
	gCfgItems.printfile_textcolor = GUI_WHITE;
	gCfgItems.filename_color = GUI_WHITE;
	gCfgItems.filename_background_color = UI_TILE_TITLE_BG;
	gCfgItems.printingstate_word_background_color = UI_TILE_TITLE_BG;
	gCfgItems.printingstate_word_color = GUI_WHITE;
	gCfgItems.button_3d_effect_flag = 0;
	gCfgItems.multiple_language = 1;
}

void UI_DrawPageChrome(void)
{
#if UI_FAKE_PORTRAIT
	UI_DrawFakePortraitChrome();
#else
	GUI_SetBkColor(UI_TILE_BG);
	GUI_Clear();
	GUI_SetBkColor(UI_TILE_TITLE_BG);
	GUI_ClearRect(0, 0, LCD_WIDTH - 1, titleHeight - 1);
	GUI_SetFont(&GUI_FontHZ_fontHz18);
	GUI_SetColor(GUI_WHITE);
	GUI_SetBkColor(UI_TILE_TITLE_BG);
	GUI_DispStringAt(creat_title_text(), TITLE_XPOS + 8, TITLE_YPOS + 8);
#endif
}

#if UI_FAKE_PORTRAIT
/* 逻辑竖屏 (lx,ly) → 物理横屏：逆时针 90°；竖持屏幕时正向 */
void UI_MapRect90CCW(int lx, int ly, int lw, int lh, int *px, int *py, int *pw, int *ph)
{
	*px = ly;
	*py = LCD_HEIGHT - lx - lw;
	*pw = lh;
	*ph = lw;
}

void UI_LogicHomeCell(int idx, int *lx, int *ly, int *lw, int *lh)
{
	int grid_top = UI_STATUS_H + INTERVAL_H;
	int grid_h = UI_LOG_H - grid_top - INTERVAL_H;
	int cell_h = (grid_h - INTERVAL_H * 3) / 4;
	int cell_w = (UI_LOG_W - INTERVAL_V * 3) / 2;
	int used_h = cell_h * 4 + INTERVAL_H * 3;
	int used_w = cell_w * 2 + INTERVAL_V;
	int ox = (UI_LOG_W - used_w) / 2;
	int oy = grid_top + (grid_h - used_h) / 2;

	*lw = cell_w;
	*lh = cell_h;
	*lx = ox + (idx % 2) * (cell_w + INTERVAL_V);
	*ly = oy + (idx / 2) * (cell_h + INTERVAL_H);
}

/*
 * 8x16 清晰点阵（非 3x5 放大），竖持正向；经 90°CCW 画到物理顶栏。
 * 每行 1 字节，bit7 = 最左像素。
 */
static const U8 ui_fp_font8x16[][16] = {
	{0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*0*/
	{0x00,0x18,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00}, /*1*/
	{0x00,0x3C,0x66,0x06,0x06,0x0C,0x18,0x30,0x60,0x60,0x60,0x66,0x7E,0x00,0x00,0x00}, /*2*/
	{0x00,0x3C,0x66,0x06,0x06,0x06,0x1C,0x06,0x06,0x06,0x06,0x66,0x3C,0x00,0x00,0x00}, /*3*/
	{0x00,0x0C,0x1C,0x1C,0x2C,0x2C,0x4C,0x4C,0x8C,0xFE,0x0C,0x0C,0x1E,0x00,0x00,0x00}, /*4*/
	{0x00,0x7E,0x60,0x60,0x60,0x7C,0x66,0x06,0x06,0x06,0x06,0x66,0x3C,0x00,0x00,0x00}, /*5*/
	{0x00,0x1C,0x30,0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*6*/
	{0x00,0x7E,0x66,0x06,0x06,0x0C,0x0C,0x18,0x18,0x30,0x30,0x30,0x30,0x00,0x00,0x00}, /*7*/
	{0x00,0x3C,0x66,0x66,0x66,0x66,0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*8*/
	{0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x3E,0x06,0x06,0x06,0x0C,0x38,0x00,0x00,0x00}, /*9*/
	{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00}, /*.*/
	{0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00}, /*:*/
	{0x00,0x00,0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /*-*/
	{0x00,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x3C,0x3C,0x66,0x66,0x66,0x00,0x00,0x00}, /*X=13*/
	{0x00,0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x00}, /*Y=14*/
	{0x00,0x7E,0x66,0x06,0x0C,0x0C,0x18,0x18,0x30,0x30,0x60,0x66,0x7E,0x00,0x00,0x00}, /*Z=15*/
	{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /*sp=16*/
	{0x00,0x18,0x3C,0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00}, /*A*/
	{0x00,0x7C,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0x66,0x66,0x7C,0x00,0x00,0x00}, /*B*/
	{0x00,0x3C,0x66,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x66,0x3C,0x00,0x00,0x00}, /*C*/
	{0x00,0x78,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x6C,0x78,0x00,0x00,0x00}, /*D*/
	{0x00,0x7E,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00,0x00,0x00}, /*E*/
	{0x00,0x7E,0x60,0x60,0x60,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x00,0x00,0x00}, /*F*/
	{0x00,0x3C,0x66,0x60,0x60,0x60,0x6E,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*G*/
	{0x00,0x66,0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00}, /*H*/
	{0x00,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00}, /*I*/
	{0x00,0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00,0x00,0x00}, /*J*/
	{0x00,0x66,0x6C,0x78,0x70,0x70,0x78,0x6C,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00}, /*K*/
	{0x00,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00,0x00,0x00}, /*L*/
	{0x00,0x63,0x77,0x7F,0x6B,0x6B,0x63,0x63,0x63,0x63,0x63,0x63,0x63,0x00,0x00,0x00}, /*M*/
	{0x00,0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00}, /*N*/
	{0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*O*/
	{0x00,0x7C,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x00,0x00,0x00}, /*P*/
	{0x00,0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x76,0x6C,0x66,0x3A,0x00,0x00,0x00}, /*Q*/
	{0x00,0x7C,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00}, /*R*/
	{0x00,0x3C,0x66,0x60,0x60,0x3C,0x06,0x06,0x06,0x06,0x66,0x66,0x3C,0x00,0x00,0x00}, /*S*/
	{0x00,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x00}, /*T*/
	{0x00,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00,0x00,0x00}, /*U*/
	{0x00,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x18,0x00,0x00,0x00}, /*V*/
	{0x00,0x63,0x63,0x63,0x63,0x63,0x6B,0x6B,0x6B,0x7F,0x77,0x63,0x63,0x00,0x00,0x00}, /*W=39*/
	{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30,0x00,0x00,0x00}, /*/=40*/
	{0x00,0x00,0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /*_=41*/
};

static int ui_fp_glyph_index(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c == '.') return 10;
	if (c == ':') return 11;
	if (c == '-') return 12;
	if (c == 'X' || c == 'x') return 13;
	if (c == 'Y' || c == 'y') return 14;
	if (c == 'Z' || c == 'z') return 15;
	if (c == ' ' || c == '\t') return 16;
	if (c >= 'A' && c <= 'W') return 17 + (c - 'A'); /* A..W = 17..39 */
	if (c >= 'a' && c <= 'w') return 17 + (c - 'a');
	if (c == '/' || c == '\\') return 40;
	if (c == '_') return 41;
	return 16;
}

#define UI_FP_XYZ_SCALE		2	/* 坐标字体放大 2 倍 */
#define UI_FP_TITLE_BACK_ID	398
#define UI_FP_BACK_W		88
#define UI_FP_BACK_PAD		8

static WM_CALLBACK *s_fp_user_cb;
static void (*s_fp_back_fn)(void);
static BUTTON_Handle s_fp_title_back;

/* 逻辑像素 → 物理（逆时针 90°）；scale>1 时画方块 */
static void ui_fp_plot_scaled(int lx, int ly, int scale, GUI_COLOR col)
{
	int px = ly;
	int py = LCD_HEIGHT - lx - scale;
	if (px < 0) px = 0;
	if (py < 0) py = 0;
	if (px >= LCD_WIDTH || py >= LCD_HEIGHT)
		return;
	GUI_SetColor(col);
	GUI_FillRect(px, py, px + scale - 1, py + scale - 1);
}

static void ui_fp_draw_char(int *lx, int ly, char c, int scale, GUI_COLOR col)
{
	const U8 *g = ui_fp_font8x16[ui_fp_glyph_index(c)];
	int row, colb;

	for (row = 0; row < 16; row++) {
		for (colb = 0; colb < 8; colb++) {
			if (g[row] & (0x80 >> colb))
				ui_fp_plot_scaled(*lx + colb * scale, ly + row * scale, scale, col);
		}
	}
	*lx += 8 * scale + 2 * scale; /* 字宽 + 字距 */
}

static void ui_fp_draw_str(int lx, int ly, const char *s, int scale, GUI_COLOR col)
{
	while (s && *s) {
		ui_fp_draw_char(&lx, ly, *s, scale, col);
		s++;
	}
}

void UI_DrawFpXYZ(void)
{
	char line[48];
	const char *z = (const char *)gCfgItems.z_display_pos;
	int len, lx, ly, text_w, text_h, scale = UI_FP_XYZ_SCALE;
	int right_reserve = s_fp_back_fn ? (UI_FP_BACK_W + UI_FP_BACK_PAD * 2) : 0;

	if (!z || !z[0])
		z = "0.00";

	sprintf(line, "X:0.00  Y:0.00  Z:%s", z);
	len = (int)strlen(line);
	text_w = len * (8 * scale + 2 * scale);
	text_h = 16 * scale;
	ly = (UI_STATUS_H - text_h) / 2;
	if (ly < 4) ly = 4;

	/* 有返回键时靠左，避免与右上角返回重叠；首页居中 */
	if (s_fp_back_fn)
		lx = 12;
	else
		lx = (UI_LOG_W - right_reserve - text_w) / 2;
	if (lx < 8) lx = 8;
	ui_fp_draw_str(lx, ly, line, scale, GUI_WHITE);
}

void UI_FpSetBackAction(void (*fn)(void))
{
	s_fp_back_fn = fn;
}

static void UI_FpPageCb(WM_MESSAGE *pMsg)
{
	if (pMsg->MsgId == WM_NOTIFY_PARENT &&
	    pMsg->Data.v == WM_NOTIFICATION_RELEASED &&
	    s_fp_title_back && pMsg->hWinSrc == s_fp_title_back &&
	    s_fp_back_fn) {
		s_fp_back_fn();
		return;
	}
	if (s_fp_user_cb)
		s_fp_user_cb(pMsg);
}

void UI_DrawFakePortraitChrome(void)
{
	int px, py, pw, ph;

	LCD_setWindowArea(0, 0, LCD_WIDTH, LCD_HEIGHT);
	GUI_SetBkColor(UI_TILE_BG);
	GUI_Clear();

	/* 逻辑顶栏 → 物理左侧条 */
	UI_MapRect90CCW(0, 0, UI_LOG_W, UI_STATUS_H, &px, &py, &pw, &ph);
	GUI_SetColor(UI_TILE_TITLE_BG);
	GUI_FillRect(px, py, px + pw - 1, py + ph - 1);
	UI_DrawFpXYZ();
}

WM_HWIN UI_FpCreatePage(WM_CALLBACK *cb)
{
	WM_HWIN page;
	int lx, ly, lw, lh, px, py, pw, ph;

	s_fp_user_cb = cb;
	s_fp_title_back = 0;
	UI_FpClearLabels();

	LCD_setWindowArea(0, 0, LCD_WIDTH, LCD_HEIGHT);
	UI_DrawFakePortraitChrome();
	page = WM_CreateWindow(0, 0, LCD_WIDTH, LCD_HEIGHT, WM_CF_SHOW, UI_FpPageCb, 0);

	/* 二级页：逻辑顶栏右上角返回（竖持时屏幕右上） */
	if (s_fp_back_fn) {
		lw = UI_FP_BACK_W;
		lh = UI_STATUS_H - UI_FP_BACK_PAD * 2;
		if (lh < 40) lh = 40;
		lx = UI_LOG_W - lw - UI_FP_BACK_PAD;
		ly = (UI_STATUS_H - lh) / 2;
		UI_MapRect90CCW(lx, ly, lw, lh, &px, &py, &pw, &ph);
		s_fp_title_back = BUTTON_CreateEx(px, py, pw, ph, page, BUTTON_CF_SHOW, 0, UI_FP_TITLE_BACK_ID);
		UI_StyleBack(s_fp_title_back, common_menu.text_back);
	}

	return page;
}

BUTTON_Handle UI_FpCreateBtn(WM_HWIN parent, int idx, int id)
{
	int lx, ly, lw, lh, px, py, pw, ph;

	UI_LogicHomeCell(idx, &lx, &ly, &lw, &lh);
	UI_MapRect90CCW(lx, ly, lw, lh, &px, &py, &pw, &ph);
	return BUTTON_CreateEx(px, py, pw, ph, parent, BUTTON_CF_SHOW, 0, id);
}

#define UI_FP_LABEL_MAX	6
typedef struct {
	int used;
	int lx, ly, scale;
	char text[40];
} UI_FP_LABEL;
static UI_FP_LABEL s_fp_labels[UI_FP_LABEL_MAX];

void UI_FpClearLabels(void)
{
	memset(s_fp_labels, 0, sizeof(s_fp_labels));
}

void UI_FpSetLogicLabel(int slot, int lx, int ly, int scale, const char *text)
{
	if (slot < 0 || slot >= UI_FP_LABEL_MAX)
		return;
	s_fp_labels[slot].used = 1;
	s_fp_labels[slot].lx = lx;
	s_fp_labels[slot].ly = ly;
	s_fp_labels[slot].scale = scale > 0 ? scale : 1;
	if (text)
		strncpy(s_fp_labels[slot].text, text, sizeof(s_fp_labels[slot].text) - 1);
	else
		s_fp_labels[slot].text[0] = 0;
	s_fp_labels[slot].text[sizeof(s_fp_labels[slot].text) - 1] = 0;
}

static void ui_fp_draw_labels(void)
{
	int i;
	for (i = 0; i < UI_FP_LABEL_MAX; i++) {
		if (!s_fp_labels[i].used || !s_fp_labels[i].text[0])
			continue;
		ui_fp_draw_str(s_fp_labels[i].lx, s_fp_labels[i].ly,
			s_fp_labels[i].text, s_fp_labels[i].scale, GUI_WHITE);
	}
}

void UI_FpPagePaint(void)
{
	UI_DrawFakePortraitChrome();
	ui_fp_draw_labels();
}
#else
void UI_MapRect90CCW(int lx, int ly, int lw, int lh, int *px, int *py, int *pw, int *ph)
{
	*px = lx; *py = ly; *pw = lw; *ph = lh;
}
void UI_LogicHomeCell(int idx, int *lx, int *ly, int *lw, int *lh)
{
	*lw = BTN_X_PIXEL;
	*lh = BTN_Y_PIXEL;
	*lx = UI_BTN_X(idx);
	*ly = UI_BTN_Y(idx);
}
void UI_DrawFakePortraitChrome(void)
{
	UI_DrawPageChrome();
}
#endif

#if UI_FAKE_PORTRAIT
typedef struct {
	BUTTON_Handle h;
	GUI_COLOR color;
	void (*icon)(void);
	char label[16];
} UI_FP_TILE;

/* 勿对 BUTTON 用 WM_SetUserData；按句柄表绑定（ID 常为 GUI_ID_USER=0x800，不能当数组下标） */
#define UI_FP_TILE_SLOT_MAX	24
static UI_FP_TILE s_fp_tiles[UI_FP_TILE_SLOT_MAX];
static int g_icon_base_x;
static int g_icon_base_y;

static UI_FP_TILE *ui_fp_tile_find(BUTTON_Handle h, int create)
{
	int i, free_i = -1;

	if (!h)
		return 0;
	for (i = 0; i < UI_FP_TILE_SLOT_MAX; i++) {
		if (s_fp_tiles[i].h == h)
			return &s_fp_tiles[i];
		if (free_i < 0 && s_fp_tiles[i].h == 0)
			free_i = i;
	}
	if (!create)
		return 0;
	if (free_i < 0) {
		/* 覆盖最旧槽：简单轮转 */
		static int s_rot;
		free_i = s_rot++ % UI_FP_TILE_SLOT_MAX;
	}
	memset(&s_fp_tiles[free_i], 0, sizeof(s_fp_tiles[0]));
	s_fp_tiles[free_i].h = h;
	return &s_fp_tiles[free_i];
}

/* 仅保留 ASCII，供旋转点阵；中文标签留空（靠图标） */
static void ui_fp_store_ascii_label(char *dst, int dst_len, const char *text)
{
	int i = 0, j = 0;

	dst[0] = 0;
	if (!text || dst_len < 2)
		return;
	while (text[i] && j < dst_len - 1) {
		unsigned char c = (unsigned char)text[i];
		if (c >= 0x80)
			return; /* 含中文则不用点阵标签 */
		if (c >= 32 && c < 127)
			dst[j++] = (char)c;
		i++;
	}
	dst[j] = 0;
}

/* 按钮客户区内：逻辑(lx,ly)→本地物理，与顶栏同一 90°CCW */
static void ui_fp_btn_plot(int lx, int ly, int scale, int bw, int bh, GUI_COLOR col)
{
	int px = ly;
	int py = bh - lx - scale;
	if (scale < 1)
		scale = 1;
	if (px < 0 || py < 0 || px >= bw || py >= bh)
		return;
	GUI_SetColor(col);
	GUI_FillRect(px, py, px + scale - 1, py + scale - 1);
}

static void ui_fp_btn_draw_str(int bw, int bh, const char *s, int scale, GUI_COLOR col)
{
	int n, text_w, text_h, lx, ly, row, colb;
	const U8 *g;
	char c;

	if (!s || !s[0])
		return;
	if (scale < 1)
		scale = 1;
	n = (int)strlen(s);
	text_w = n * (8 * scale + 2 * scale);
	text_h = 16 * scale;
	/* 逻辑尺寸：lw=bh, lh=bw */
	lx = (bh - text_w) / 2;
	ly = (bw - text_h) / 2;
	if (lx < 2)
		lx = 2;
	if (ly < 2)
		ly = 2;

	while (*s) {
		c = *s++;
		g = ui_fp_font8x16[ui_fp_glyph_index(c)];
		for (row = 0; row < 16; row++) {
			for (colb = 0; colb < 8; colb++) {
				if (g[row] & (0x80 >> colb))
					ui_fp_btn_plot(lx + colb * scale, ly + row * scale, scale, bw, bh, col);
			}
		}
		lx += 8 * scale + 2 * scale;
	}
}

/* SelfDraw(0,0)：先铺满宫格底色，再按客户区把图标/标签居中 */
static void ui_fp_tile_selfdraw(void)
{
	WM_HWIN hWin;
	UI_FP_TILE *tile;
	GUI_RECT rc;
	int bw, bh, ix, iy, logo;
	GUI_COLOR bg;

	hWin = WM_GetActiveWindow();
	tile = ui_fp_tile_find((BUTTON_Handle)hWin, 0);

	WM_GetClientRect(&rc);
	bw = rc.x1 - rc.x0 + 1;
	bh = rc.y1 - rc.y0 + 1;
	if (bw < 8) bw = BTN_X_PIXEL;
	if (bh < 8) bh = BTN_Y_PIXEL;

	bg = (tile && tile->color) ? tile->color : UI_TILE_PREHEAT;
	if (hWin && BUTTON_IsPressed(hWin))
		bg = ui_dim_color(bg);

	GUI_SetColor(bg);
	GUI_FillRect(0, 0, bw - 1, bh - 1);
	GUI_SetColor(GUI_WHITE);
	GUI_DrawRect(2, 2, bw - 3, bh - 3);

	if (tile && tile->icon) {
		logo = UI_LOGO_SIZE;
		if (logo > bw - 8) logo = bw - 8;
		if (logo > bh - 8) logo = bh - 8;
		if (logo < 24) logo = 24;
		ix = (bw - UI_LOGO_SIZE) / 2;
		iy = (bh - UI_LOGO_SIZE) / 2;
		if (ix < 0) ix = 0;
		if (iy < 0) iy = 0;
		g_icon_base_x = ix;
		g_icon_base_y = iy;
		tile->icon();
	} else if (tile && tile->label[0]) {
		ui_fp_btn_draw_str(bw, bh, tile->label, 1, GUI_WHITE);
	}
}
#endif

void UI_StyleTile(BUTTON_Handle h, GUI_COLOR color, const char *text, void (*icon)(void))
{
#if UI_FAKE_PORTRAIT
	UI_FP_TILE *tile;
#endif

	if (!h)
		return;
	BUTTON_SetBkColor(h, BUTTON_CI_UNPRESSED, color);
	BUTTON_SetBkColor(h, BUTTON_CI_PRESSED, ui_dim_color(color));
	BUTTON_SetTextColor(h, BUTTON_CI_UNPRESSED, GUI_WHITE);
	BUTTON_SetTextColor(h, BUTTON_CI_PRESSED, GUI_WHITE);
	BUTTON_SetFont(h, &GUI_FontHZ_fontHz18);
#if UI_FAKE_PORTRAIT
	tile = ui_fp_tile_find(h, 1);
	if (tile) {
		tile->color = color;
		tile->icon = icon;
		ui_fp_store_ascii_label(tile->label, (int)sizeof(tile->label), text);
	}
	BUTTON_SetText(h, "");
	BUTTON_SetTextAlign(h, GUI_TA_HCENTER | GUI_TA_VCENTER);
	BUTTON_SetSelfDrawEx(h, 0, ui_fp_tile_selfdraw, 0, 0);
	BUTTON_SetSelfDrawEx(h, 1, ui_fp_tile_selfdraw, 0, 0);
#else
	if (icon) {
		BUTTON_SetTextAlign(h, GUI_TA_HCENTER | GUI_TA_BOTTOM);
		BUTTON_SetSelfDrawEx(h, 0, icon, UI_LOGO_XY, 6);
		BUTTON_SetSelfDrawEx(h, 1, icon, UI_LOGO_XY, 6);
	} else {
		BUTTON_SetTextAlign(h, GUI_TA_HCENTER | GUI_TA_VCENTER);
	}
	if (text)
		BUTTON_SetText(h, text);
#endif
	(void)text;
	(void)UI_LOGO_YY;
}

void UI_StylePlain(BUTTON_Handle h, GUI_COLOR color, const char *text)
{
	UI_StyleTile(h, color, text, 0);
}

void UI_StyleBack(BUTTON_Handle h, const char *text)
{
	UI_StyleTile(h, UI_TILE_SET, text ? text : common_menu.text_back, ui_icon_back);
}

void UI_StyleSelected(BUTTON_Handle h, int selected)
{
#if UI_FAKE_PORTRAIT
	UI_FP_TILE *tile;
	GUI_COLOR c = selected ? UI_TILE_PRINT : UI_TILE_LEVEL;
#endif
	if (!h)
		return;
#if UI_FAKE_PORTRAIT
	tile = ui_fp_tile_find(h, 0);
	if (tile)
		tile->color = c;
	BUTTON_SetBkColor(h, BUTTON_CI_UNPRESSED, c);
	BUTTON_SetBkColor(h, BUTTON_CI_PRESSED, ui_dim_color(c));
	BUTTON_SetText(h, "");
	WM_InvalidateWindow(h);
#else
	if (selected) {
		BUTTON_SetBkColor(h, BUTTON_CI_UNPRESSED, UI_TILE_PRINT);
		BUTTON_SetBkColor(h, BUTTON_CI_PRESSED, ui_dim_color(UI_TILE_PRINT));
	} else {
		BUTTON_SetBkColor(h, BUTTON_CI_UNPRESSED, UI_TILE_LEVEL);
		BUTTON_SetBkColor(h, BUTTON_CI_PRESSED, ui_dim_color(UI_TILE_LEVEL));
	}
#endif
	BUTTON_SetTextColor(h, BUTTON_CI_UNPRESSED, GUI_WHITE);
	BUTTON_SetTextColor(h, BUTTON_CI_PRESSED, GUI_WHITE);
}

void UI_FpSetTileText(BUTTON_Handle h, const char *text)
{
#if UI_FAKE_PORTRAIT
	UI_FP_TILE *tile;
	if (!h)
		return;
	tile = ui_fp_tile_find(h, 1);
	if (tile)
		ui_fp_store_ascii_label(tile->label, (int)sizeof(tile->label), text);
	BUTTON_SetText(h, "");
	BUTTON_SetSelfDrawEx(h, 0, ui_fp_tile_selfdraw, 0, 0);
	BUTTON_SetSelfDrawEx(h, 1, ui_fp_tile_selfdraw, 0, 0);
	WM_InvalidateWindow(h);
#else
	if (h && text)
		BUTTON_SetText(h, text);
#endif
}

/*
 * 矢量图标：256 设计坐标；假竖屏 (ox,oy)→(oy,S-1-ox)。
 * 绘制原点 = g_icon_base_x/y（由 SelfDraw 按客户区居中写入）。
 */
#if UI_FAKE_PORTRAIT
static int ui_rx(int ox, int oy) { (void)ox; return g_icon_base_x + UI_P(oy); }
static int ui_ry(int ox, int oy) { (void)oy; return g_icon_base_y + UI_LOGO_SIZE - 1 - UI_P(ox); }
#else
static int g_icon_base_x;
static int g_icon_base_y;
static int ui_rx(int ox, int oy) { (void)oy; return g_icon_base_x + UI_P(ox); }
static int ui_ry(int ox, int oy) { (void)ox; return g_icon_base_y + UI_P(oy); }
#endif

static void ui_fill(int x1, int y1, int x2, int y2)
{
	int xa = ui_rx(x1, y1), ya = ui_ry(x1, y1);
	int xb = ui_rx(x2, y2), yb = ui_ry(x2, y2);
	int t;
	if (xa > xb) { t = xa; xa = xb; xb = t; }
	if (ya > yb) { t = ya; ya = yb; yb = t; }
	GUI_FillRect(xa, ya, xb, yb);
}

static void ui_line(int x1, int y1, int x2, int y2)
{
	U8 old = GUI_SetPenSize(2);
	GUI_DrawLine(ui_rx(x1, y1), ui_ry(x1, y1), ui_rx(x2, y2), ui_ry(x2, y2));
	GUI_SetPenSize(old);
}

static void ui_circle(int x, int y, int r)
{
	int pr = UI_P(r);
	if (pr < 2) pr = 2;
	GUI_FillCircle(ui_rx(x, y), ui_ry(x, y), pr);
}

static void ui_ring(int x, int y, int r_out, int r_in, GUI_COLOR ink, GUI_COLOR hole)
{
	GUI_SetColor(ink);
	ui_circle(x, y, r_out);
	GUI_SetColor(hole);
	ui_circle(x, y, r_in);
}

static void ui_logo_plate(GUI_COLOR ink)
{
	int cx = g_icon_base_x + UI_LOGO_SIZE / 2;
	int cy = g_icon_base_y + UI_LOGO_SIZE / 2;
	int r = UI_LOGO_SIZE / 2 - 2;
	GUI_SetColor(GUI_WHITE);
	GUI_FillCircle(cx, cy, r);
	GUI_SetColor(ink);
	GUI_DrawCircle(cx, cy, r);
}

/* 设计坐标：竖持正向，中心约 (128,128) */
void ui_icon_preheat(void)
{
	ui_logo_plate(UI_TILE_PREHEAT);
	GUI_SetColor(UI_TILE_PREHEAT);
	ui_fill(110, 48, 146, 150);		/* 喷头柱 */
	ui_fill(88, 150, 168, 178);		/* 加热块 */
	ui_line(100, 190, 156, 190);
	ui_line(112, 206, 144, 206);
}

void ui_icon_move(void)
{
	ui_logo_plate(UI_TILE_MOVE);
	GUI_SetColor(UI_TILE_MOVE);
	ui_line(128, 40, 128, 216);
	ui_line(40, 128, 216, 128);
	/* 箭头三角（细） */
	ui_fill(118, 40, 138, 68);
	ui_fill(118, 188, 138, 216);
	ui_fill(40, 118, 68, 138);
	ui_fill(188, 118, 216, 138);
}

void ui_icon_home(void)
{
	ui_logo_plate(UI_TILE_HOME);
	GUI_SetColor(UI_TILE_HOME);
	ui_line(56, 132, 128, 56);
	ui_line(128, 56, 200, 132);
	ui_line(56, 132, 200, 132);
	ui_fill(80, 132, 176, 208);
	GUI_SetColor(GUI_WHITE);
	ui_fill(112, 156, 144, 208);
}

void ui_icon_print(void)
{
	ui_logo_plate(UI_TILE_PRINT);
	GUI_SetColor(UI_TILE_PRINT);
	ui_fill(72, 56, 184, 208);
	GUI_SetColor(GUI_WHITE);
	ui_fill(92, 84, 164, 100);
	ui_fill(92, 116, 164, 128);
	ui_fill(92, 144, 148, 156);
}

void ui_icon_extrude(void)
{
	ui_logo_plate(UI_TILE_EXTRUDE);
	GUI_SetColor(UI_TILE_EXTRUDE);
	ui_fill(108, 44, 148, 160);
	ui_fill(88, 160, 168, 188);
	ui_line(128, 188, 128, 220);
	ui_circle(128, 228, 10);
}

void ui_icon_level(void)
{
	ui_logo_plate(UI_TILE_LEVEL);
	GUI_SetColor(UI_TILE_LEVEL);
	ui_line(48, 184, 208, 184);
	ui_circle(72, 140, 14);
	ui_circle(128, 100, 14);
	ui_circle(184, 132, 14);
}

void ui_icon_set(void)
{
	ui_logo_plate(UI_TILE_SET);
	ui_ring(128, 128, 48, 22, UI_TILE_SET, GUI_WHITE);
	GUI_SetColor(UI_TILE_SET);
	ui_fill(118, 40, 138, 72);
	ui_fill(118, 184, 138, 216);
	ui_fill(40, 118, 72, 138);
	ui_fill(184, 118, 216, 138);
}

void ui_icon_more(void)
{
	ui_logo_plate(UI_TILE_MORE);
	GUI_SetColor(UI_TILE_MORE);
	ui_circle(72, 128, 16);
	ui_circle(128, 128, 16);
	ui_circle(184, 128, 16);
}

void ui_icon_tool(void)
{
	ui_logo_plate(UI_TILE_LEVEL);
	GUI_SetColor(UI_TILE_LEVEL);
	ui_line(72, 192, 184, 72);
	ui_fill(168, 56, 208, 96);
	ui_fill(48, 168, 88, 208);
}

void ui_icon_back(void)
{
	ui_logo_plate(UI_TILE_SET);
	GUI_SetColor(UI_TILE_SET);
	ui_line(160, 64, 72, 128);
	ui_line(72, 128, 160, 192);
	ui_fill(72, 116, 196, 140);
}

void ui_icon_plus(void)
{
	ui_logo_plate(UI_TILE_PREHEAT);
	GUI_SetColor(UI_TILE_PREHEAT);
	ui_fill(116, 56, 140, 200);
	ui_fill(56, 116, 200, 140);
}

void ui_icon_minus(void)
{
	ui_logo_plate(UI_TILE_MOVE);
	GUI_SetColor(UI_TILE_MOVE);
	ui_fill(56, 116, 200, 140);
}

#endif /* UI_MASK_HOME */
