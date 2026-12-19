#ifndef UI_GFX_H
#define UI_GFX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 物理屏 800x480；逻辑竖屏 480x800（逆时针 90°） */
#define UI_PHYS_W		800
#define UI_PHYS_H		480
#define UI_LOG_W		480
#define UI_LOG_H		800

#define UI_COL_BG		0x10A2u	/* 深灰蓝底 */
#define UI_COL_TITLE	0x18C3u
#define UI_COL_TITLE2	0x2A49u	/* 顶栏高光条 */
#define UI_COL_BTN0		0x2B3Fu	/* 青蓝 */
#define UI_COL_BTN1		0x2BAAu	/* 青绿 */
#define UI_COL_BTN2		0xB2E5u	/* 琥珀 */
#define UI_COL_BTN3		0xC1E8u	/* 橙 */
#define UI_COL_BTN4		0x531Fu	/* 紫蓝 */
#define UI_COL_BTN5		0x9AC5u	/* 青绿 */
#define UI_COL_BTN6		0x6B4Du	/* 灰紫 */
#define UI_COL_BTN7		0x4A69u	/* 钢蓝 */
#define UI_COL_WHITE	0xFFFFu
#define UI_COL_DIM		0x8410u
#define UI_COL_BACK		0x39C7u
#define UI_COL_SHADOW	0x0841u
#define UI_COL_LINE		0xDEFBu
#define UI_COL_SEL		0xFD20u	/* 选中高亮橙 */
#define UI_COL_UNSEL	0x2945u	/* 未选中暗底 */
#define UI_COL_ON		0x07E0u	/* 激活绿 */

void ui_gfx_init(void);
void ui_gfx_clear(uint16_t color);
/* 只清顶栏以下内容区（切页用，避免整屏闪黑） */
void ui_gfx_clear_body(uint16_t color);
/* 恢复 LCD 全屏开窗，避免小窗残留导致花屏/偏色 */
void ui_gfx_restore_window(void);

/* 逻辑坐标绘制（内部映射到物理） */
void ui_gfx_fill(int lx, int ly, int lw, int lh, uint16_t color);
void ui_gfx_rect(int lx, int ly, int lw, int lh, uint16_t color);
void ui_gfx_round_fill(int lx, int ly, int lw, int lh, int r, uint16_t color);
/* 圆角描边（与 round_fill 同圆弧风格），thick 为边框厚度 */
void ui_gfx_round_rect(int lx, int ly, int lw, int lh, int r, int thick, uint16_t color);
void ui_gfx_text(int lx, int ly, const char *s, int scale, uint16_t color);
/* scale>=2 时用 16x32 平滑字；返回单字宽/字高便于居中 */
int  ui_gfx_text_cw(int scale);
int  ui_gfx_text_ch(int scale);
int  ui_gfx_text_w(const char *s, int scale);

/* 逻辑矩形 → 物理 */
void ui_gfx_map_rect(int lx, int ly, int lw, int lh, int *px, int *py, int *pw, int *ph);
/* 物理触点 → 逻辑 */
void ui_gfx_unmap_touch(int px, int py, int *lx, int *ly);

/* 2x4 宫格（含顶栏） */
#define UI_TITLE_H		100
void ui_gfx_cell(int idx, int *lx, int *ly, int *lw, int *lh);

#ifdef __cplusplus
}
#endif

#endif
