#ifndef _DRAW_UI_
#define _DRAW_UI_
#include "stdint.h"

#include "main.h"

#include "gui.h"
#include "button.h"
#include "PROGBAR.h"
#include "fontLib.h"
#include "LISTBOX.h"
#include "text.h"

#include "mks_cfg.h"

#include "id_manage.h"
#include "draw_dialog.h"
#include "id_manage.h"
//#include "configuration.h"
//#include "repetier.h"
#include "ff.h"
//#include "hal.h"
#include "ui.h"

#include "string_deal.h"
#include "pic.h"
#include "Multi_language.h"

#if defined(TFT35)
#define SAVE_FROM_SD				//??????????SD????
#endif

#define VERSION_WITH_PIC	1
extern uint32_t To_pre_view;

extern uint8_t flash_preview_begin;
extern uint8_t default_preview_flg;

//**#define LCD_WIDTH	320
//**#define LCD_HEIGHT	240

#define PREVIEW_LITTLE_PIC_SIZE		40910//400*100+9*101+1
#define PREVIEW_SIZE			202720//(PREVIEW_LITTLE_PIC_SIZE+800*200+201*9+1)

#if defined(TFT70)
#if UI_PORTRAIT
#define LCD_WIDTH			480
#define LCD_HEIGHT			800
#define GRID_COLS			2
#define titleHeight			56
#define INTERVAL_H			10
#define INTERVAL_V			10
#define BTN_X_PIXEL			225
#define BTN_Y_PIXEL			168
#define BTN_PIC_X_OFFSET	67
#define BTN_PIC_Y_OFFSET	22
#define BTN_TEXT_OFFSET		18
/* Portrait home tiles: GUI_COLOR = 0xBBGGRR */
#define UI_TILE_BG			0x00F0ECE8
#define UI_TILE_TITLE_BG	0x00784628
#define UI_TILE_PREHEAT		0x004C5DE8
#define UI_TILE_MOVE		0x008F9D2A
#define UI_TILE_HOME		0x00FF7E3D
#define UI_TILE_PRINT		0x0071CC2E
#define UI_TILE_EXTRUDE		0x0061A2F4
#define UI_TILE_LEVEL		0x00EE687B
#define UI_TILE_SET			0x007A6B5C
#define UI_TILE_MORE		0x00A56F4A
#define UI_LOGO_SIZE		72
#else
/* 横屏硬件 800x480 */
#define LCD_WIDTH			800
#define LCD_HEIGHT			480
#if UI_MASK_HOME
/* 假竖屏宫格：逻辑竖屏 2x4，映射后物理按钮宽=逻辑高、高=逻辑宽 */
#define GRID_COLS			2
#if UI_FAKE_PORTRAIT
#define UI_LOG_W			480
#define UI_LOG_H			800
#define UI_STATUS_H			120		/* 顶部 XYZ（2x字）+ 右上角返回 */
#define INTERVAL_H			8
#define INTERVAL_V			8
#define titleHeight			UI_STATUS_H
/* 剩余区域均匀 2x4 */
#define UI_CELL_W			((UI_LOG_W - INTERVAL_V * 3) / 2)
#define UI_CELL_H			((UI_LOG_H - UI_STATUS_H - INTERVAL_H * 5) / 4)
#define BTN_X_PIXEL			UI_CELL_H	/* 物理宽 = 逻辑高 */
#define BTN_Y_PIXEL			UI_CELL_W	/* 物理高 = 逻辑宽 */
/* 图标约占短边 48%，四周露出宫格底色 */
#define UI_LOGO_SIZE		((UI_CELL_H < UI_CELL_W ? UI_CELL_H : UI_CELL_W) * 12 / 25)
#else
#define titleHeight			40
#define INTERVAL_H			6
#define INTERVAL_V			8
#define BTN_X_PIXEL			388
#define BTN_Y_PIXEL			104
#define UI_LOGO_SIZE		48
#endif
#define BTN_PIC_X_OFFSET	45
#define BTN_PIC_Y_OFFSET	12
#define BTN_TEXT_OFFSET		8
#define UI_TILE_BG			0x00F0ECE8
#define UI_TILE_TITLE_BG	0x00784628
#define UI_TILE_PREHEAT		0x004C5DE8
#define UI_TILE_MOVE		0x008F9D2A
#define UI_TILE_HOME		0x00FF7E3D
#define UI_TILE_PRINT		0x0071CC2E
#define UI_TILE_EXTRUDE		0x0061A2F4
#define UI_TILE_LEVEL		0x00EE687B
#define UI_TILE_SET			0x007A6B5C
#define UI_TILE_MORE		0x00A56F4A
#else
#define GRID_COLS			4
#define titleHeight			40
#define INTERVAL_H			4
#define INTERVAL_V			3
#define BTN_X_PIXEL			196
#define BTN_Y_PIXEL			216
#define BTN_PIC_X_OFFSET	45
#define BTN_PIC_Y_OFFSET	30
#define BTN_TEXT_OFFSET		25
#endif
#endif

#define imgHeight		(LCD_HEIGHT - titleHeight)	

#define TITLE_XPOS		3
#define TITLE_YPOS		5

#define MARGIN_PIXEL 3

#define BTN_PIC_X_PIXEL	100
#define BTN_PIC_Y_PIXEL	100

#define STATE_PIC_X_PIXEL	50
#define STATE_PIC_Y_PIXEL	50

/* idx: ??????????????? GRID_COLS=2 ?????? 2x4 */
#define UI_BTN_X(idx)	(INTERVAL_V + ((idx) % GRID_COLS) * (BTN_X_PIXEL + INTERVAL_V))
#define UI_BTN_Y(idx)	(((idx) / GRID_COLS) * (BTN_Y_PIXEL + INTERVAL_H))

#elif defined(TFT35)
#define LCD_WIDTH			480
#define LCD_HEIGHT		320

#define titleHeight	36


#define imgHeight		(LCD_HEIGHT - titleHeight)	

#define TITLE_XPOS		3
#define TITLE_YPOS		5

#define MAINPAGE_GRAP	32
#define MARGIN_PIXEL 3


#define INTERVAL_H	2
#define INTERVAL_V	2

#define BTN_X_PIXEL	117
#define BTN_Y_PIXEL	140

#define BTN_PIC_X_PIXEL	117
#define BTN_PIC_Y_PIXEL	140

#define BTN_PIC_X_OFFSET		0
#define BTN_PIC_Y_OFFSET		0

#define BTN_TEXT_OFFSET		8

#define OTHER_BTN_XPIEL		117
#define OTHER_BTN_YPIEL		92

#define PRINTING_BTN_XPIEL		150
#define PRINTING_BTN_YPIEL		80


#define STATE_PIC_X_PIXEL	45
#define STATE_PIC_Y_PIXEL	45

#define FILE_PRE_PIC_X_OFFSET	8
#define FILE_PRE_PIC_Y_OFFSET	5

#ifndef GRID_COLS
#define GRID_COLS			4
#endif
#ifndef UI_BTN_X
#define UI_BTN_X(idx)	(INTERVAL_V + ((idx) % GRID_COLS) * (BTN_X_PIXEL + INTERVAL_V))
#define UI_BTN_Y(idx)	(((idx) / GRID_COLS) * (BTN_Y_PIXEL + INTERVAL_H))
#endif
#endif

#define GUI_PURPLE			0x300018

//#define GUI_STATE_COLOR         0x646400 
//#define GUI_STATE_COLOR         0x806480 
#define GUI_RET_BUTTON_COLOR			GUI_BLACK//GUI_DARKGREEN//0x00a800
#define GUI_STATE_COLOR        			GUI_BLACK//GUI_DARKBLUE
#define GUI_BK_CLOLOR					GUI_BLACK
#define GUI_TITLE_TEXT_COLOR			GUI_WHITE
#define GUI_STATE_TEXT_COLOR			GUI_WHITE
#define GUI_FILE_NAME_TEXT_COLOR		GUI_WHITE
#define GUI_FILE_NAME_BK_COLOR			GUI_BLACK//GUI_BLUE
#define GUI_PRINTING_STATE_BK_COLOR		GUI_BLACK//GUI_DARKBLUE
#define GUI_PRINTING_STATE_TEXT_COLOR		GUI_WHITE


#define GUI_BUTTON_COLOR		GUI_BLACK // GUI_BLUE
#define GUI_FOCUS_CLOLOR		GUI_RET_BUTTON_COLOR


#define GUI_DARKGREEN2         GUI_DARKGREEN



extern char BMP_PIC_X ;
extern char BMP_PIC_Y;  // 0// 17

#define BMP_PIC_X_H		0
#define BMP_PIC_Y_H    0

#if 0
//????
#define LANG_SIMPLE_CHINESE		1
#define LANG_COMPLEX_CHINESE	2
#define LANG_ENGLISH			3
#endif
#define FONT_BUTTON	GUI_FontHZ_fontHz14
#define FONT_STATE_INF	GUI_FontHZ_fontHz14
#define FONT_TITLE		GUI_FontHZ_fontHz14

#define FILE_SYS_USB	0
#define FILE_SYS_SD	1


struct PressEvt
{
 int x;
 int y;
 unsigned char pressed;
};

typedef struct
{
	
	int16_t  days;    //**
	uint16_t    hours;
	uint8_t    minutes;
	volatile int8_t    seconds;
	int8_t    ms_10;
	int8_t	start;
	
} PRINT_TIME;




typedef enum
{
	MAIN_UI,
	PRINT_READY_UI,
	PRINT_FILE_UI,
	PRINTING_UI,
	MOVE_MOTOR_UI,
	OPERATE_UI,
	PAUSE_UI,
	EXTRUSION_UI,
	FAN_UI,
	PRE_HEAT_UI,
	CHANGE_SPEED_UI,
	TEMP_UI,
	SET_UI,
	ZERO_UI,
	SPRAYER_UI,
	MACHINE_UI,
	LANGUAGE_UI,
	ABOUT_UI,
	LOG_UI,
	DISK_UI,
	CALIBRATE_UI,
	DIALOG_UI,
	WIFI_UI,
	MORE_UI,
	FILETRANSFER_UI,
	FILETRANSFERSTATE_UI,
	PRINT_MORE_UI,
	FILAMENTCHANGE_UI,
	LEVELING_UI,
	BIND_UI,
	ZOFFSET_UI,
	TOOL_UI,
	BABY_STEP_UI
} DISP_STATE;

typedef struct
{
	DISP_STATE _disp_state[100];
	char       _disp_index;
	
} DISP_STATE_STACK;

#define  CB_EVENT_DEPTH	20
typedef struct
{	
	int16_t event[CB_EVENT_DEPTH];
	int8_t  r_idx;
	int8_t  w_idx;
	
} CB_EVENT_STACK;


typedef enum
{
	SD_NOT_INIT = 1,
	SD_INIT_OK,
	SD_FILE_RET_BEGIN,
	SD_FILE_RET_END,
	SD_SEL_FILE
	
} SD_STATE;





typedef struct
{
	BUTTON_Handle btnHandle;
	GUI_BITMAP btnPic;
	
} BUTTON_STRUCT;


#if defined(__cplusplus)
extern "C" {     /* Make sure we have C-declarations in C++ programs */
#endif

extern CFG_ITMES gCfgItems;

extern uint8_t temperature_change_frequency;

//extern fileNameList gcodeFileList;

//extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz14;

extern DISP_STATE disp_state;
extern DISP_STATE last_disp_state;
extern DISP_STATE_STACK disp_state_stack;

#if _LFN_UNICODE
extern TCHAR curFileName[150];
#else
extern char curFileName[150];
#endif


//extern PR_STATUS printerStaus;
extern void DRAW_LOGO();
extern int8_t get_printing_rate(FIL *fileHandle);
extern void disp_sel_lang(void);
extern void draw_return_ui();

extern void clear_cur_ui(void);
extern char *creat_title_text(void);
extern void gui_view_init(void);
extern void push_cb_stack(int16_t event_id);
extern void GUI_callback(void);
//extern void BUTTON_SetBmpFileName(BUTTON_STRUCT *btnStruct, const uint8_t *picName);
extern void GUI_RefreshPage(void);
extern void save_preview_to_flash(char *path,int xpos_pixel,int ypos_pixel);
extern void disp_pre_gcode(int xpos_pixel,int ypos_pixel);
extern void preview_gcode_prehandle(char *path);
extern uint8_t have_pre_pic(char *path);

//extern uint8_t drawicon_preview(char *path,int xsize_small,int ysize_small,int xsize_big,int ysize_big,char sel);

// HC-chen 2017.7.27
//????????
#define PreHeat_bk_color 0x008bff
#define Move_bk_color 0x2311e8
#define Zero_bk_color 0x8c00ed
#define Print_bk_color 0x7a2167
#define Extrude_bk_color 0xf0bd20
#define Leveling_bk_color 0x94b200
#define Set_bk_color 0x499e00
#define More_bk_color 0x0ad8bb
#define PreHeat_add_bk_color 0xcb7e43
#define PreHeat_Dec_bk_color 0xcb7e43
#define PreHeat_E_bk_color 0x505050
#define PreHeat_step_bk_color 0x505050
#define PreHeat_close_bk_color 0x505050
#define Move_X_add_bk_color 0x505050
#define Move_Y_add_bk_color 0x505050
#define Move_Z_add_bk_color 0x505050
#define Move_X_dec_bk_color 0x505050
#define Move_Y_dec_bk_color 0x505050
#define Move_Z_dec_bk_color 0x505050
#define Move_step_bk_color 0xcb7e43
#define Home_all_bk_color 0xca7e43
#define Home_X_bk_color 0x505050
#define Home_Y_bk_color 0x505050
#define Home_Z_bk_color 0x505050
#define Printing_file_bk_color
#define Printing_pageUp_bk_color 0x290c14
#define Printing_pageDown_bk_color 0x290c14
#define Extrude_in_bk_color 0xcb7e43
#define Extrude_out_bk_color 0xcb7e43
#define Extrude_E_bk_color 0x505050
#define Extrude_step_bk_color 0x505050
#define Extrude_speed_bk_color 0x505050
#define Leveling_first_bk_color 0x505050
#define Leveling_second_bk_color 0x505050
#define Leveling_third_bk_color 0x505050
#define Leveling_fourth_bk_color 0x505050
#define Set_M_off_bk_color 0xcb7e43
#define Set_wifi_bk_color 0xcb7e43
#define Set_fan_bk_color 0xcb7e43
#define Set_about_bk_color 0xcb7e43
#define Set_continue_bk_color 0xcb7e43
#define Set_change_bk_color 0xcb7e43
#define Set_disk_bk_color 0xcb7e43
#define Fan_add_bk_color 0xcb7e43
#define Fan_dec_bk_color 0xcb7e43
#define Fan_full_bk_color 0x505050
#define Fan_half_bk_color 0x505050
#define Fan_close_bk_color 0x505050
#define Change_in_bk_color 0xcb7e43
#define Change_out_bk_color 0xcb7e43
#define Change_E_bk_color 0x505050
#define Change_PreHeat_bk_color 0x008bff
#define Change_stop_bk_color 0xcb7e43
#define More_more_bk_color 0x505050
#define Oprate_bk_color 0xcb7e43
#define Oprate_Pause_bk_color 0xcb7e43
#define Oprate_Stop_bk_color 0xcb7e43
#define Oprate_temerature_bk_color 0x505050
#define Oprate_more_bk_color 0x505050
#define Oprate_speed_bk_color 0x505050
#define Oprate_speed_add_bk_color 0xcb7e43
#define Oprate_speed_dec_bk_color 0xcb7e43
#define Oprate_speed_move_bk_color 0x505050
#define Oprate_speed_move_sel_bk_color 0x9dfcff
#define Oprate_speed_extrude_bk_color 0x505050
#define Oprate_speed_extrude_sel_bk_color 0x9dfcff
#define Oprate_speed_step_bk_color 0x505050
#define Oprate_more_bk_color 0x505050
#define Pause_resume_bk_color 0xcb7e43
#define Pause_stop_bk_color 0xcb7e43
#define Pause_extrude_bk_color 0xf0bd20
#define Pause_move_bk_color 0x2311e8
#define Pause_temperature_bk_color 0xffd200
#define Pause_more_bk_color 0x0ad8bb
#define Back_bk_color 0x4dcb32
#define Off_machine_sel_bk_color 0x9efcff
#define Off_machine_bk_color 0x505050
#define Print_file_name_bk_color 0x290c14
//??????????
#define Simple_PreHeat "???"
#define Complex_PreHeat "?A??"
#define English_PreHeat "PreHeat"
#define Simple_Move "???"
#define Complex_Move "???"
#define English_Move "Move"
#define Simple_Home "????"
#define Complex_Home "?w??"
#define English_Home "Home"
#define Simple_Printing "???"
#define Complex_Printing "???"
#define English_Printing "Printing"
#define Simple_Extrude "????"
#define Complex_Extrude "?D??"
#define English_Extrude "Extrude"
#define Simple_Leveling "???"
#define Complex_Leveling "?{?"
#define English_Leveling "Leveling"
#define Simple_AutoLeveling "??????"
#define Complex_AutoLeveling "????{?"
#define English_AutoLeveling "Auto Leveling"
#define Simple_Set "????"
#define Complex_Set "?O??"
#define English_Set "Set"
#define Simple_More "????"
#define Complex_More "????"
#define English_More "More"
#define Simple_Add "????"
#define Complex_Add "????"
#define English_Add "Add"
#define Simple_Dec"????"
#define Complex_Dec "?p??"
#define English_Dec "Dec"
#define Simple_E1 "???1"
#define Complex_E1 "???^1"
#define English_E1 "E1"
#define Simple_E2 "???2"
#define Complex_E2 "???^2"
#define English_E2 "E2"
#define temperature1 "1??"
#define temperature5 "5??"
#define temperature10 "10??"
#define Simple_Close "???"
#define Complex_Close "?P?]"
#define English_Close "Close"
#define Simple_Back "????"
#define Complex_Back "????"
#define English_Back "Back"
#define Move_X_Add "X+"
#define Move_X_Dec "X-"
#define Move_Y_Add "Y+"
#define Move_Y_Dec "Y-"
#define Move_Z_Add "Z+"
#define Move_Z_Dec "Z-"
#define Step_01mm "0.1mm"
#define Step_1mm "1mm"
#define Step_5mm "5mm"
#define Step_10mm "10mm"
#define Home_X "X"
#define Home_Y "Y"
#define Home_Z "Z"
#define Simple_PageUp "????"
#define Complex_PageUp "????"
#define English_PageUp "Page Up"
#define Simple_PageDown "????"
#define Complex_PageDown "????"
#define English_PageDown "Page Down"
#define Simple_Operate "????"
#define Complex_Operate "????"
#define English_Operate "Option"
#define Simple_Operate "????"
#define Complex_Operate "????"
#define English_Operate "Option"
#define Simple_Pause "???"
#define Complex_Pause "???"
#define English_Pause "Pause"
#define Simple_Stop "??"
#define Complex_Stop "??"
#define English_Stop "Stop"
#define Simple_Temperature "???"
#define Complex_Temperature "???"
#define English_Temperature "Temperature"
#define Simple_Speed "????"
#define Complex_Speed "???"
#define English_Speed "Speed"
#define Simple_Speed "???"
#define Complex_Speed "???"
#define English_Speed "Speed"
#define Simple_Resume "???"
#define Complex_Resume "???"
#define English_Resume "Resume"
#define Simple_In "????"
#define Complex_In "?M??"
#define English_In "In"
#define Simple_Out "????"
#define Complex_Out "????"
#define English_Out "Out"
#define Simple_Slow "????"
#define Complex_Slow "????"
#define English_Slow "Slow"
#define Simple_Normal "????"
#define Complex_Normal "????"
#define English_Normal "Normal"
#define Simple_High "????"
#define Complex_High "????"
#define English_High "High"
#define Simple_First "?????"
#define Complex_First "????c"
#define English_First "First"
#define Simple_Second "?????"
#define Complex_Second "????c"
#define English_Second "Second"
#define Simple_Third "??????"
#define Complex_Third "?????c"
#define English_Third "Third"
#define Simple_Fourth "?????"
#define Complex_Fourth "?????c"
#define English_Fourth "Fourth"
#define Simple_Five "?????"
#define Complex_Five "?????c"
#define English_Five "Fifth"
#define Simple_Full "???"
#define Complex_Full "???"
#define English_Full "Full"
#define Simple_Half "????"
#define Complex_Half "????"
#define English_Half "Half"
#define Simple_ManualOff_machine "??????"
#define Complex_ManualOff_machine "????P?C"
#define English_ManualOff_machine "Manual off"
#define Simple_AutoOff_machine "??????"
#define Complex_AutoOff_machine "????P?C"
#define English_AutoOff_machine "Auto off"
#define English_Wifi "WIFI"
#define Simple_Fan "????"
#define Complex_Fan "?L??"
#define English_Fan "Fan"
#define Simple_About "????"
#define Complex_About "?P?"
#define English_About "About"
#define Simple_Continue "???????"
#define Complex_Continue "???c?m??"
#define English_Continue "Continue"
#define Simple_Change "????"
#define Complex_Change "?Q??"
#define English_Change "Change"
#define Simple_M_off "?????"
#define Complex_M_off "?P?]?C"
#define English_M_off "M-off"
#define Simple_Bed "???"
#define Complex_Bed "??"
#define English_Bed "Bed"
#define Simple_Filament "????"
#define Complex_Filament "?Q??"
#define English_Filament "Filament"

#if defined(__cplusplus)
}     /* Make sure we have C-declarations in C++ programs */
#endif

#include "ui_mask_style.h"

#endif
