/*
 * Override emWin LCD_L0_GetRect from GUI.a.
 * TFT70 GUI.a bakes landscape 800x480; portrait needs 480x800.
 * Linked before GUI.a + allow-multiple-definition so this wins.
 */
#include "GUI.h"
#include "LCD.h"
#include "LCDConf.h"

void LCD_L0_GetRect(LCD_RECT *pRect)
{
	pRect->x0 = 0;
	pRect->y0 = 0;
	pRect->x1 = (I16)(LCD_XSIZE - 1);
	pRect->y1 = (I16)(LCD_YSIZE - 1);
}
