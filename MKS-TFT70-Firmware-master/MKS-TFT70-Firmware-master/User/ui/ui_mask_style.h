#ifndef UI_MASK_STYLE_H
#define UI_MASK_STYLE_H

#include "dump_define.h"

#if UI_MASK_HOME

#include "WM.h"
#include "button.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Kill SPI-Flash button bitmaps — all screens use color tiles + text */
#define BUTTON_SetBmpFileName(...)       ((void)0)
#define BUTTON_SetBmpFileNamePath(...)   ((void)0)
#define BUTTON_SetBitmapEx(...)          ((void)0)

void UI_ApplyMaskTheme(void);
void UI_DrawPageChrome(void);
void UI_DrawFakePortraitChrome(void);
void UI_DrawFpXYZ(void);
void UI_MapRect90CCW(int lx, int ly, int lw, int lh, int *px, int *py, int *pw, int *ph);
void UI_LogicHomeCell(int idx, int *lx, int *ly, int *lw, int *lh);
void UI_StyleTile(BUTTON_Handle h, GUI_COLOR color, const char *text, void (*icon)(void));
void UI_StylePlain(BUTTON_Handle h, GUI_COLOR color, const char *text);
void UI_StyleBack(BUTTON_Handle h, const char *text);
void UI_StyleSelected(BUTTON_Handle h, int selected);
/* 假竖屏：更新宫格旋转标签（ASCII）；横屏时等同 BUTTON_SetText */
void UI_FpSetTileText(BUTTON_Handle h, const char *text);

#if UI_FAKE_PORTRAIT
/* 假竖屏：全屏页 + 逻辑宫格 idx→物理按钮；二级页顶栏右上角返回 */
void UI_FpSetBackAction(void (*fn)(void));
WM_HWIN UI_FpCreatePage(WM_CALLBACK *cb);
BUTTON_Handle UI_FpCreateBtn(WM_HWIN parent, int idx, int id);
void UI_FpPagePaint(void);
void UI_FpClearLabels(void);
void UI_FpSetLogicLabel(int slot, int lx, int ly, int scale, const char *text);
#define UI_PAGE_WIN(cb)			UI_FpCreatePage(cb)
#define UI_GRID_BTN(parent, idx, id)	UI_FpCreateBtn((parent), (idx), (id))
#else
#define UI_FpSetBackAction(fn)		((void)0)
#define UI_PAGE_WIN(cb)			WM_CreateWindow(0, titleHeight, LCD_WIDTH, imgHeight, WM_CF_SHOW, (cb), 0)
#define UI_GRID_BTN(parent, idx, id)	BUTTON_CreateEx(UI_BTN_X(idx), UI_BTN_Y(idx), BTN_X_PIXEL, BTN_Y_PIXEL, (parent), BUTTON_CF_SHOW, 0, (id))
#define UI_FpPagePaint()		((void)0)
#define UI_FpClearLabels()		((void)0)
#define UI_FpSetLogicLabel(s,x,y,sc,t)	((void)0)
#endif

/* Shared vector icons (72px design space, scaled by UI_LOGO_SIZE) */
void ui_icon_preheat(void);
void ui_icon_move(void);
void ui_icon_home(void);
void ui_icon_print(void);
void ui_icon_extrude(void);
void ui_icon_level(void);
void ui_icon_set(void);
void ui_icon_more(void);
void ui_icon_tool(void);
void ui_icon_back(void);
void ui_icon_plus(void);
void ui_icon_minus(void);

#ifdef __cplusplus
}
#endif

#else /* !UI_MASK_HOME */

#define UI_ApplyMaskTheme()              ((void)0)
#define UI_DrawPageChrome()              ((void)0)
#define UI_FpPagePaint()                 ((void)0)
#define UI_FpSetBackAction(fn)           ((void)0)
#define UI_FpSetTileText(h, t)           BUTTON_SetText((h), (t))
#define UI_FpClearLabels()               ((void)0)
#define UI_FpSetLogicLabel(s,x,y,sc,t)   ((void)0)
#define UI_PAGE_WIN(cb)                  WM_CreateWindow(0, titleHeight, LCD_WIDTH, imgHeight, WM_CF_SHOW, (cb), 0)
#define UI_GRID_BTN(parent, idx, id)     BUTTON_CreateEx(UI_BTN_X(idx), UI_BTN_Y(idx), BTN_X_PIXEL, BTN_Y_PIXEL, (parent), BUTTON_CF_SHOW, 0, (id))

#endif /* UI_MASK_HOME */

#endif /* UI_MASK_STYLE_H */
