#ifndef UI_BEEP_H
#define UI_BEEP_H

#ifdef __cplusplus
extern "C" {
#endif

void ui_beep_init(void);
void ui_beep_poll(void);
void ui_beep_ms(unsigned ms);	/* 非阻塞短响 */
void ui_beep_ok(void);		/* 成功提示 */
void ui_beep_warn(void);	/* 警告双响（排队） */
void ui_beep_off(void);

#ifdef __cplusplus
}
#endif

#endif
