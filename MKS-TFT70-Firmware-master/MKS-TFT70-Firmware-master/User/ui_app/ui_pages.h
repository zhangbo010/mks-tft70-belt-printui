#ifndef UI_PAGES_H
#define UI_PAGES_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
	UI_PAGE_HOME = 0,
	UI_PAGE_TOOL,
	UI_PAGE_MOVE,
	UI_PAGE_HOME_AXES,
	UI_PAGE_PREHEAT,
	UI_PAGE_EXTRUDE,
	UI_PAGE_SET,
	UI_PAGE_MORE
} ui_page_id_t;

typedef struct {
	void (*on_enter)(void);
	void (*on_paint)(void);
	void (*on_press)(int lx, int ly);	/* 按下反馈，可为 NULL */
	void (*on_drag)(int lx, int ly);	/* 按住拖动，可为 NULL */
	void (*on_release)(int lx, int ly);	/* 抬起恢复，可为 NULL */
	void (*on_tap)(int lx, int ly);
	void (*on_poll)(void);
} ui_page_vtbl_t;

void ui_page_goto(ui_page_id_t id);
ui_page_id_t ui_page_current(void);
const ui_page_vtbl_t *ui_page_vtbl(void);

void ui_page_home_bind(ui_page_vtbl_t *v);
void ui_page_home_show_filament(void); /* 打印中无料弹窗（确定继续 / 停止） */
void ui_page_tool_bind(ui_page_vtbl_t *v);
void ui_page_move_bind(ui_page_vtbl_t *v);
void ui_page_home_axes_bind(ui_page_vtbl_t *v);
void ui_page_preheat_bind(ui_page_vtbl_t *v);
void ui_page_extrude_bind(ui_page_vtbl_t *v);
void ui_page_set_bind(ui_page_vtbl_t *v);
void ui_page_more_bind(ui_page_vtbl_t *v);

void ui_chrome_title(const char *title, int show_back);
int ui_chrome_hit_back(int lx, int ly);
/* 触屏按下/抬起时调用：暂停顶栏坐标自动刷新，避免点击时顶栏闪 */
void ui_chrome_touch_busy(void);
/* 顶栏被横幅/弹窗盖过后，下次切页强制重画顶栏 */
void ui_chrome_invalidate(void);

#ifdef __cplusplus
}
#endif

#endif
