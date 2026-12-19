#ifndef UI_MARLIN_SD_H
#define UI_MARLIN_SD_H

#include "dump_define.h"

#if UI_MASK_HOME

#ifdef __cplusplus
extern "C" {
#endif

#define UI_MARLIN_SD_MAX		16
#define UI_MARLIN_SD_NAME_LEN	48

/* 向马林发 M21/M20，异步收列表 */
void UI_MarlinSd_RequestList(void);
/* 主循环/串口收包：解析一行；返回 1 表示已消费（IRQ 可跳过 FIFO） */
int UI_MarlinSd_OnRxLine(const char *line);
/* 列表是否更新完，供首页刷新 */
int UI_MarlinSd_TakeDirty(void);
int UI_MarlinSd_IsBusy(void);
int UI_MarlinSd_Count(void);
const char *UI_MarlinSd_Name(int idx);		/* 显示名（截断） */
const char *UI_MarlinSd_Path(int idx);		/* M23 用完整路径 */
int UI_MarlinSd_IsDir(int idx);
void UI_MarlinSd_Print(int idx);			/* M23 + M24 */

#ifdef __cplusplus
}
#endif

#endif /* UI_MASK_HOME */

#endif /* UI_MARLIN_SD_H */
