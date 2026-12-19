#include "ui_font.h"
#include "ui_gfx.h"
#include "GUI.h"
#include "GUIType.h"

extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz18;

static const GUI_CHARINFO *ui_font_find(U16 code)
{
	const GUI_FONT_PROP *p = (const GUI_FONT_PROP *)GUI_FontHZ_fontHz18.p.pProp;
	while (p) {
		if (code >= p->First && code <= p->Last)
			return &p->paCharInfo[code - p->First];
		p = (const GUI_FONT_PROP *)p->pNext;
	}
	return 0;
}

static void ui_font_draw_glyph(int lx, int ly, const GUI_CHARINFO *ci, int ysize, uint16_t color)
{
	int x, y, bpl, run0;
	const U8 *row;

	if (!ci || !ci->pData)
		return;
	bpl = ci->BytesPerLine;
	/* 按行合并连续像素，减少 LCD 开窗次数，避免花屏/闪烁 */
	for (y = 0; y < ysize; y++) {
		row = ci->pData + y * bpl;
		x = 0;
		while (x < ci->XSize) {
			while (x < ci->XSize && !(row[x >> 3] & (0x80 >> (x & 7))))
				x++;
			if (x >= ci->XSize)
				break;
			run0 = x;
			while (x < ci->XSize && (row[x >> 3] & (0x80 >> (x & 7))))
				x++;
			ui_gfx_fill(lx + run0, ly + y, x - run0, 1, color);
		}
	}
}

/* 解析下一个字符：ASCII 或 GBK 双字节 → 返回码点，*advance 字节数 */
static U16 ui_font_next(const char *s, int *advance)
{
	U8 b0, b1;

	if (!s || !s[0]) {
		*advance = 0;
		return 0;
	}
	b0 = (U8)s[0];
	if (b0 < 0x80) {
		*advance = 1;
		return b0;
	}
	b1 = (U8)s[1];
	if (!b1) {
		*advance = 1;
		return b0;
	}
	*advance = 2;
	return (U16)((b0 << 8) | b1);
}

int ui_font_text_h(void)
{
	return (int)GUI_FontHZ_fontHz18.YSize;
}

int ui_font_text_w(const char *s)
{
	int w = 0, adv;
	U16 code;
	const GUI_CHARINFO *ci;

	if (!s)
		return 0;
	while (*s) {
		code = ui_font_next(s, &adv);
		if (!adv)
			break;
		ci = ui_font_find(code);
		w += ci ? ci->XDist : (code < 0x80 ? 10 : 19);
		s += adv;
	}
	return w;
}

void ui_font_draw(int lx, int ly, const char *s, uint16_t color)
{
	int adv, ysize;
	U16 code;
	const GUI_CHARINFO *ci;

	if (!s)
		return;
	ysize = (int)GUI_FontHZ_fontHz18.YSize;
	while (*s) {
		code = ui_font_next(s, &adv);
		if (!adv)
			break;
		ci = ui_font_find(code);
		if (ci)
			ui_font_draw_glyph(lx, ly, ci, ysize, color);
		lx += ci ? ci->XDist : (code < 0x80 ? 10 : 19);
		s += adv;
	}
}

void ui_font_draw_center(int lx, int ly, int lw, int lh, const char *s, uint16_t color)
{
	int tw, th, tx, ty;

	if (!s || !s[0])
		return;
	tw = ui_font_text_w(s);
	th = ui_font_text_h();
	tx = lx + (lw - tw) / 2;
	ty = ly + (lh - th) / 2;
	if (tx < lx) tx = lx;
	if (ty < ly) ty = ly;
	ui_font_draw(tx, ty, s, color);
}
