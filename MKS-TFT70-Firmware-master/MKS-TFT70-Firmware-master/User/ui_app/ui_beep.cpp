#include "ui_beep.h"
#include "ui_gfx.h"
#include "stm32f4xx_hal.h"
#include "time_tick.h"

/* TFT70 蜂鸣器 PA2（有源：高电平响） */
#define UI_BEEP_PIN	GPIO_PIN_2

void ui_beep_init(void)
{
	HAL_GPIO_WritePin(GPIOA, UI_BEEP_PIN, GPIO_PIN_RESET);
}

void ui_beep_off(void)
{
	HAL_GPIO_WritePin(GPIOA, UI_BEEP_PIN, GPIO_PIN_RESET);
}

void ui_beep_ms(unsigned ms)
{
	unsigned t0;

	if (ms < 30) ms = 30;
	if (ms > 500) ms = 500;

	HAL_GPIO_WritePin(GPIOA, UI_BEEP_PIN, GPIO_PIN_SET);
	t0 = getTick();
	while (getTickDiff(getTick(), t0) < ms)
		;
	HAL_GPIO_WritePin(GPIOA, UI_BEEP_PIN, GPIO_PIN_RESET);

	/* 忙等期间若有其它绘制，开窗可能异常，结束后强制恢复 */
	ui_gfx_restore_window();
}

void ui_beep_ok(void)
{
	ui_beep_ms(70);
}

void ui_beep_warn(void)
{
	ui_beep_ms(90);
	{
		unsigned t0 = getTick();
		while (getTickDiff(getTick(), t0) < 60)
			;
	}
	ui_beep_ms(90);
}

void ui_beep_poll(void)
{
}
