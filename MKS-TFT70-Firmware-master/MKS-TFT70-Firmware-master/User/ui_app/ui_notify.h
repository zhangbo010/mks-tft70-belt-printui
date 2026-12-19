#ifndef UI_NOTIFY_H
#define UI_NOTIFY_H

#ifdef __cplusplus
extern "C" {
#endif

/* kind: 0=信息 1=成功 2=警告 — 可在任意上下文调用（仅置位，不画屏） */
void ui_notify_push(const char *msg, int kind);
void ui_notify_poll(void); /* 主循环调用：真正画/消横幅 */
int ui_notify_active(void); /* 横幅或阻塞弹窗显示中：顶栏勿刷坐标 */
void ui_notify_redraw(void); /* 顶栏被整刷后叠回横幅/阻塞窗 */

/* 仅保留给必须确认的场景；串口断开改用 ui_notify_push 横幅，避免锁死触摸 */
void ui_notify_block(const char *title, const char *sub);
void ui_notify_unblock(void);
int ui_notify_blocking(void);

#ifdef __cplusplus
}
#endif

#endif
