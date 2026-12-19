#ifndef UI_FONT_H
#define UI_FONT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 使用 GUI_FontHZ_fontHz18，字符串为 GBK（含 ASCII） */
int  ui_font_text_w(const char *s);
int  ui_font_text_h(void);
void ui_font_draw(int lx, int ly, const char *s, uint16_t color);
/* 在矩形内水平居中绘制 */
void ui_font_draw_center(int lx, int ly, int lw, int lh, const char *s, uint16_t color);

#ifdef __cplusplus
}
#endif

#endif
