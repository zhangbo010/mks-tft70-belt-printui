#ifndef UI_ICON_H
#define UI_ICON_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
	UI_ICO_NONE = 0,
	UI_ICO_UP,
	UI_ICO_DOWN,
	UI_ICO_REFRESH,
	UI_ICO_BACK,
	UI_ICO_EXTRUDE,
	UI_ICO_TOOL,
	UI_ICO_SET,
	UI_ICO_MORE,
	UI_ICO_PREHEAT,
	UI_ICO_MOVE,
	UI_ICO_HOME,
	UI_ICO_LEVEL,
	UI_ICO_FILAMENT,
	UI_ICO_LOAD,
	UI_ICO_UNLOAD,
	UI_ICO_HEAT,
	UI_ICO_STOP,
	UI_ICO_BED,
	UI_ICO_CLOSE,
	UI_ICO_ALL,
	UI_ICO_AXIS_X,
	UI_ICO_AXIS_Y,
	UI_ICO_AXIS_Z,
	UI_ICO_STEP,
	UI_ICO_T0,
	UI_ICO_T1,
	UI_ICO_FILE,
	UI_ICO_INFINITY
} ui_ico_t;

/* 在矩形内居中绘制；bg 用于圆环挖空（应与按钮底色一致） */
void ui_icon_draw_box(int lx, int ly, int lw, int lh, ui_ico_t id,
		      uint16_t ink, uint16_t bg);

#ifdef __cplusplus
}
#endif

#endif
