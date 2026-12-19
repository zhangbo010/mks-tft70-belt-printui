#ifndef SIM_ILI9320_H
#define SIM_ILI9320_H
#include <stdint.h>
typedef uint16_t u16; typedef uint32_t u32; typedef uint8_t u8;
#ifdef __cplusplus
extern "C" {
#endif
void LCD_setWindowArea(uint16_t StartX, uint16_t StartY, uint16_t Width, uint16_t Height);
void LCD_FillRect565(u16 x, u16 y, u16 w, u16 h, u16 color);
#ifdef __cplusplus
}
#endif
#endif
