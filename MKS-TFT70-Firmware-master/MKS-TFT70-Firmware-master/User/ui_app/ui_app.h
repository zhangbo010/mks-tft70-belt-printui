#ifndef UI_APP_H
#define UI_APP_H

#include "dump_define.h"

#if UI_APP_NEW

#ifdef __cplusplus
extern "C" {
#endif

void ui_app_init(void);
void ui_app_poll(void);
void ui_touch_calibrate(void); /* 对角两点：吸收 180° / 镜像 / 量程 */

#ifdef __cplusplus
}
#endif

#else
#define ui_app_init()	((void)0)
#define ui_app_poll()	((void)0)
#endif

#endif
