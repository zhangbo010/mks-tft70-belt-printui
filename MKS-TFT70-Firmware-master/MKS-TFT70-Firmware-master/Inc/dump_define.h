#ifndef _DUMP_DEFINE_H_
#define _DUMP_DEFINE_H_

#include "type_define.h"

/* 硬件：固定横屏 800x480，不做 MADCTL 旋转 */
#ifndef UI_PORTRAIT
#define UI_PORTRAIT 0
#endif

/* 0=正常控制 UI；1=仅全屏测试图 */
#ifndef LCD_FULLSCREEN_TEST
#define LCD_FULLSCREEN_TEST 0
#endif

/* 1=色块控制首页（基于横屏硬件） */
#ifndef UI_MASK_HOME
#define UI_MASK_HOME 1
#endif

/* 1=假竖屏：逻辑 480x800 宫格，逆时针 90° 映射到 800x480；屏竖持时正向 */
#ifndef UI_FAKE_PORTRAIT
#define UI_FAKE_PORTRAIT 1
#endif

/* 1=全新 UI 框架（User/ui_app），旁路旧 draw 与 emWin 页面 */
#ifndef UI_APP_NEW
#define UI_APP_NEW 1
#endif

/* 1=触屏相对当前画面翻转 180°。开机两点校准会吸收 180°，保持 0 */
#ifndef UI_TOUCH_FLIP_180
#define UI_TOUCH_FLIP_180 0
#endif



#ifdef __cplusplus
extern "C"{
 #endif
  /*    skyblue mask
extern unsigned long millis(void);

extern void pinMode( uint32_t ulPin, uint32_t ulMode );

extern void digitalWrite(uint8_t pin, uint8_t val);

extern void delay(unsigned long ms);
*/
extern void delay(unsigned long ms);

//extern uint32_t millis( void );
extern unsigned long millis();
/*--------------------dump def----------------------*/  //skyblue modidy 2016-11-29
typedef struct
{
  uint16_t TIM_Prescaler;         /*!< Specifies the prescaler value used to divide the TIM clock.
                                       This parameter can be a number between 0x0000 and 0xFFFF */

  uint16_t TIM_CounterMode;       /*!< Specifies the counter mode.
                                       This parameter can be a value of @ref TIM_Counter_Mode */

  uint32_t TIM_Period;            /*!< Specifies the period value to be loaded into the active
                                       Auto-Reload Register at the next update event.
                                       This parameter must be a number between 0x0000 and 0xFFFF.  */ 

  uint16_t TIM_ClockDivision;     /*!< Specifies the clock division.
                                      This parameter can be a value of @ref TIM_Clock_Division_CKD */

  uint8_t TIM_RepetitionCounter;  /*!< Specifies the repetition counter value. Each time the RCR downcounter
                                       reaches zero, an update event is generated and counting restarts
                                       from the RCR value (N).
                                       This means in PWM mode that (N+1) corresponds to:
                                          - the number of PWM periods in edge-aligned mode
                                          - the number of half PWM period in center-aligned mode
                                       This parameter must be a number between 0x00 and 0xFF. 
                                       @note This parameter is valid only for TIM1 and TIM8. */
} TIM_TimeBaseInitTypeDef; 

typedef struct
{
  uint16_t TIM_OCMode;        /*!< Specifies the TIM mode.
                                   This parameter can be a value of @ref TIM_Output_Compare_and_PWM_modes */

  uint16_t TIM_OutputState;   /*!< Specifies the TIM Output Compare state.
                                   This parameter can be a value of @ref TIM_Output_Compare_State */

  uint16_t TIM_OutputNState;  /*!< Specifies the TIM complementary Output Compare state.
                                   This parameter can be a value of @ref TIM_Output_Compare_N_State
                                   @note This parameter is valid only for TIM1 and TIM8. */

  uint32_t TIM_Pulse;         /*!< Specifies the pulse value to be loaded into the Capture Compare Register. 
                                   This parameter can be a number between 0x0000 and 0xFFFF */

  uint16_t TIM_OCPolarity;    /*!< Specifies the output polarity.
                                   This parameter can be a value of @ref TIM_Output_Compare_Polarity */

  uint16_t TIM_OCNPolarity;   /*!< Specifies the complementary output polarity.
                                   This parameter can be a value of @ref TIM_Output_Compare_N_Polarity
                                   @note This parameter is valid only for TIM1 and TIM8. */

  uint16_t TIM_OCIdleState;   /*!< Specifies the TIM Output Compare pin state during Idle state.
                                   This parameter can be a value of @ref TIM_Output_Compare_Idle_State
                                   @note This parameter is valid only for TIM1 and TIM8. */

  uint16_t TIM_OCNIdleState;  /*!< Specifies the TIM Output Compare pin state during Idle state.
                                   This parameter can be a value of @ref TIM_Output_Compare_N_Idle_State
                                   @note This parameter is valid only for TIM1 and TIM8. */
} TIM_OCInitTypeDef;


/*--------------------dump def----------------------*///skyblue modidy 2016-11-29

#ifdef __cplusplus
}
#endif

#endif