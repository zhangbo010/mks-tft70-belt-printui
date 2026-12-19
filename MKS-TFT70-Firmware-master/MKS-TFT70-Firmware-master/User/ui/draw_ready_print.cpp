#include "gui.h"
#include "button.h"
#include "PROGBAR.h"
#include "draw_ready_print.h"
#include "draw_ui.h"
#include "draw_print_file.h"
#include "fontLib.h"
#include "draw_move_motor.h"
#include "text.h"
//#include "printer.h"
#include "draw_pre_heat.h"
#include "draw_extrusion.h"
#include "draw_zero.h"
#include "draw_set.h"
#include "draw_more.h"
#include "draw_fan.h"
#include "draw_more.h"
#include "draw_log_ui.h"
#include "draw_language.h"
#include "pic_manager.h"
#include "spi_flash.h"
#include "draw_manual_leveling.h"
#include "sd_usr.h"
#include "draw_tool.h"
#include "ili9320.h"
#include "ui_marlin_sd.h"
#include "ui_mask_style.h"

#ifndef GUI_FLASH
#define GUI_FLASH
#endif

static BUTTON_STRUCT  buttonPreHeat, buttonPrint, buttonExtruder, buttonMove, buttonFan, buttonMore, buttonZero, buttonSet,buttonLeveling;
static BUTTON_STRUCT  buttonTool;

static GUI_HWIN hReadyPrintWnd;
static TEXT_Handle textPrintTemp;
static TEXT_Handle textPrintTemp_CHIN;

int X_ADD=5,X_INTERVAL=10;   //**??
extern char cmd_code[201];
extern char x[1];
extern volatile char *codebufpoint;
extern volatile uint8_t  get_temp_flag;
extern uint8_t  Get_Temperature_Flg;
extern uint8_t leveling_first_time;

extern uint8_t disp_in_file_dir;


extern int8_t curSprayerTemp[10];
extern int8_t curBedTemp[10];
	

extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz18;

GUI_BITMAP bmp_test_struct = {
  78,//80, /* XSize */
  104,//50, /* YSize */
  160, /* BytesPerLine */
  16, /* BitsPerPixel */
  NULL,  /* Pointer to picture data */
  NULL  /* Pointer to palette */
 ,GUI_DRAW_BMPM565
};



#if UI_MASK_HOME
static void ui_home_apply_sd_files(void)
{
	BUTTON_Handle slots[4];
	int i, n;
	const char *name;
	GUI_COLOR colors[4] = { UI_TILE_PRINT, UI_TILE_HOME, UI_TILE_MOVE, UI_TILE_PREHEAT };

	slots[0] = buttonPreHeat.btnHandle;
	slots[1] = buttonMove.btnHandle;
	slots[2] = buttonZero.btnHandle;
	slots[3] = buttonPrint.btnHandle;
	n = UI_MarlinSd_Count();
	for (i = 0; i < 4; i++) {
		if (!slots[i])
			continue;
		name = (i < n) ? UI_MarlinSd_Name(i) : 0;
		if (name && name[0])
			UI_StylePlain(slots[i], colors[i], name);
		else if (UI_MarlinSd_IsBusy())
			UI_StylePlain(slots[i], UI_TILE_LEVEL, (i == 0) ? "SD..." : "-");
		else
			UI_StylePlain(slots[i], UI_TILE_LEVEL, (i == 0) ? "NO SD" : "-");
	}
}

static int ui_home_sd_slot_index(WM_HWIN src)
{
	if (src == buttonPreHeat.btnHandle) return 0;
	if (src == buttonMove.btnHandle) return 1;
	if (src == buttonZero.btnHandle) return 2;
	if (src == buttonPrint.btnHandle) return 3;
	return -1;
}

void UI_HomeSd_Poll(void)
{
	if (disp_state != PRINT_READY_UI)
		return;
	if (!UI_MarlinSd_TakeDirty())
		return;
	if (!hReadyPrintWnd || !WM_IsWindow(hReadyPrintWnd))
		return;
	ui_home_apply_sd_files();
}
#else
void UI_HomeSd_Poll(void) {}
#endif

static void cbReadPrintWin(WM_MESSAGE * pMsg) {
	
	switch (pMsg->MsgId) {
		case WM_PAINT:
#if UI_FAKE_PORTRAIT
			UI_FpPagePaint();
#endif
#if UI_MASK_HOME
			if (UI_MarlinSd_TakeDirty())
				ui_home_apply_sd_files();
#endif
			break;
		
		  
		case WM_NOTIFY_PARENT:
			if(pMsg->Data.v == WM_NOTIFICATION_RELEASED)
			{
#if UI_MASK_HOME
				{
					int sd_i = ui_home_sd_slot_index(pMsg->hWinSrc);
					if (sd_i >= 0) {
						if (UI_MarlinSd_IsDir(sd_i)) {
							/* 目录：暂重新拉列表（根目录） */
							UI_MarlinSd_RequestList();
							ui_home_apply_sd_files();
						} else if (UI_MarlinSd_Path(sd_i)) {
							UI_MarlinSd_Print(sd_i);
						} else {
							UI_MarlinSd_RequestList();
							ui_home_apply_sd_files();
						}
						break;
					}
				}
#endif
				if(pMsg->hWinSrc == buttonPrint.btnHandle)
				{
					disp_in_file_dir = 1;
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_print_file();      //printing  
				}
				else if(pMsg->hWinSrc == buttonMove.btnHandle)
				{
					gCfgItems.getzpos_flg = 1;
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_move_motor();			
				}
				else if(pMsg->hWinSrc == buttonPreHeat.btnHandle)
				{
					get_temp_flag=1;
					Get_Temperature_Flg = 1;
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_preHeat();
				}
				else if(pMsg->hWinSrc == buttonExtruder.btnHandle)
				{
					
					Get_Temperature_Flg = 1;
					get_temp_flag = 1;
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_extrusion();
				}
				else if(pMsg->hWinSrc == buttonZero.btnHandle)
				{
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_Zero();
				}
				else if(pMsg->hWinSrc == buttonSet.btnHandle)
				{
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_Set();
				}
				else if(pMsg->hWinSrc == buttonMore.btnHandle)
				{
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_More();
				}
				else if(pMsg->hWinSrc == buttonTool.btnHandle)
				{
					last_disp_state = PRINT_READY_UI;
					Clear_ready_print();
					draw_tool();
				}
				else if(pMsg->hWinSrc == buttonLeveling.btnHandle)
				{
					
					if(gCfgItems.leveling_mode == 1)
					{
						SPI_FLASH_BufferRead((u8 *)cmd_code,BUTTON_AUTOLEVELING_ADDR,201);
						codebufpoint = cmd_code;								
					}
					else
					{
						leveling_first_time = 1;
						last_disp_state = PRINT_READY_UI;
						Clear_ready_print();
						draw_leveling();
					}
					
					
				}
			}
			break;
		default:
			WM_DefaultProc(pMsg);
	}
}




#if defined(TFT70)

#if UI_MASK_HOME
#if UI_FAKE_PORTRAIT
static BUTTON_Handle ui_create_fp_btn(int idx, int id)
{
	int lx, ly, lw, lh, px, py, pw, ph;

	UI_LogicHomeCell(idx, &lx, &ly, &lw, &lh);
	UI_MapRect90CCW(lx, ly, lw, lh, &px, &py, &pw, &ph);
	/* 全屏窗口坐标 = 物理坐标 */
	return BUTTON_CreateEx(px, py, pw, ph, hReadyPrintWnd, BUTTON_CF_SHOW, 0, id);
}
#endif

static void draw_ready_print_mask_home(void)
{
	const char *level_txt;
	void (*level_icon)(void);

	disp_state_stack._disp_index = 0;
	memset(disp_state_stack._disp_state, 0, sizeof(disp_state_stack._disp_state));
	disp_state_stack._disp_state[disp_state_stack._disp_index] = PRINT_READY_UI;
	disp_state = PRINT_READY_UI;

	LCD_setWindowArea(0, 0, LCD_WIDTH, LCD_HEIGHT);
#if UI_FAKE_PORTRAIT
	UI_FpSetBackAction(0); /* 首页无顶栏返回 */
#endif
	UI_DrawPageChrome();

#if UI_FAKE_PORTRAIT
	/* 全屏窗口：按钮已按 90°CCW 映射到物理坐标 */
	hReadyPrintWnd = WM_CreateWindow(0, 0, LCD_WIDTH, LCD_HEIGHT, WM_CF_SHOW, cbReadPrintWin, 0);

	buttonPreHeat.btnHandle  = ui_create_fp_btn(0, 22);
	buttonMove.btnHandle     = ui_create_fp_btn(1, 23);
	buttonZero.btnHandle     = ui_create_fp_btn(2, 24);
	buttonPrint.btnHandle    = ui_create_fp_btn(3, 25);
	buttonExtruder.btnHandle = ui_create_fp_btn(4, 26);
	buttonSet.btnHandle      = ui_create_fp_btn(6, 29);
	buttonMore.btnHandle     = ui_create_fp_btn(7, 28);

	if (gCfgItems.leveling_mode != 2) {
		buttonLeveling.btnHandle = ui_create_fp_btn(5, 27);
		level_icon = ui_icon_level;
		level_txt = (gCfgItems.leveling_mode == 1) ? main_menu.autoleveling : main_menu.leveling;
	} else {
		buttonTool.btnHandle = ui_create_fp_btn(5, 27);
		level_icon = ui_icon_tool;
		level_txt = main_menu.tool;
	}
#else
	hReadyPrintWnd = UI_PAGE_WIN(cbReadPrintWin);

	buttonPreHeat.btnHandle   = UI_GRID_BTN(hReadyPrintWnd, 0, 22);
	buttonMove.btnHandle      = UI_GRID_BTN(hReadyPrintWnd, 1, 23);
	buttonZero.btnHandle      = UI_GRID_BTN(hReadyPrintWnd, 2, 24);
	buttonPrint.btnHandle     = UI_GRID_BTN(hReadyPrintWnd, 3, 25);
	buttonExtruder.btnHandle  = UI_GRID_BTN(hReadyPrintWnd, 4, 26);
	buttonSet.btnHandle       = UI_GRID_BTN(hReadyPrintWnd, 6, 29);
	buttonMore.btnHandle      = UI_GRID_BTN(hReadyPrintWnd, 7, 28);

	if (gCfgItems.leveling_mode != 2) {
		buttonLeveling.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
		level_icon = ui_icon_level;
		level_txt = (gCfgItems.leveling_mode == 1) ? main_menu.autoleveling : main_menu.leveling;
	} else {
		buttonTool.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
		level_icon = ui_icon_tool;
		level_txt = main_menu.tool;
	}
#endif

	/* 前 4 格：马林板载 SD 文件名；后 4 格：挤出/调平/设置/更多 */
	UI_MarlinSd_RequestList();
	ui_home_apply_sd_files();
	UI_StyleTile(buttonExtruder.btnHandle, UI_TILE_EXTRUDE, main_menu.extrude, ui_icon_extrude);
	if (gCfgItems.leveling_mode != 2)
		UI_StyleTile(buttonLeveling.btnHandle, UI_TILE_LEVEL, level_txt, level_icon);
	else
		UI_StyleTile(buttonTool.btnHandle, UI_TILE_LEVEL, level_txt, level_icon);
	UI_StyleTile(buttonSet.btnHandle,  UI_TILE_SET,  main_menu.set,  ui_icon_set);
	UI_StyleTile(buttonMore.btnHandle, UI_TILE_MORE, main_menu.more, ui_icon_more);
}
#endif /* UI_MASK_HOME */

void draw_ready_print()
{
#if LCD_FULLSCREEN_TEST
	/* Image already drawn in DRAW_LOGO; do not redraw / do not use emWin text */
	disp_state_stack._disp_index = 0;
	memset(disp_state_stack._disp_state, 0, sizeof(disp_state_stack._disp_state));
	disp_state_stack._disp_state[disp_state_stack._disp_index] = PRINT_READY_UI;
	disp_state = PRINT_READY_UI;
	return;
#endif
#if UI_MASK_HOME
	draw_ready_print_mask_home();
	return;
#else
	int i;

	disp_state_stack._disp_index = 0;
	memset(disp_state_stack._disp_state, 0, sizeof(disp_state_stack._disp_state));
	disp_state_stack._disp_state[disp_state_stack._disp_index] = PRINT_READY_UI;
	
	disp_state = PRINT_READY_UI;
	
	//GUI_SetFont(&GUI_Font8x18);
	GUI_SetBkColor(gCfgItems.background_color);
	GUI_SetColor(gCfgItems.title_color);
	GUI_Clear();

	GUI_DispStringAt(creat_title_text(), TITLE_XPOS, TITLE_YPOS);


	hReadyPrintWnd = UI_PAGE_WIN(cbReadPrintWin);
	buttonPreHeat.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 0, 22);//alloc_win_id());
	buttonMove.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 1, 23);//alloc_win_id());
	buttonZero.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 2, 24);//alloc_win_id());
	buttonPrint.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 3, 25);//alloc_win_id());
	buttonExtruder.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 4, 26);//alloc_win_id());
	if(gCfgItems.leveling_mode != 2)
	{
		buttonLeveling.btnHandle  = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
		buttonSet.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 6, 29);//alloc_win_id());
		buttonMore.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 7, 28);//alloc_win_id());
	}
	else
	{
		buttonSet.btnHandle  = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
		buttonMore.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 6, 29);//alloc_win_id());
	}
	BUTTON_SetBmpFileName(buttonPreHeat.btnHandle, "bmp_preHeat.bin",1);	
	BUTTON_SetBmpFileName(buttonPrint.btnHandle, "bmp_printing.bin",1);
	BUTTON_SetBmpFileName(buttonMove.btnHandle, "bmp_mov.bin",1);
	BUTTON_SetBmpFileName(buttonMore.btnHandle, "bmp_more.bin",1);
	BUTTON_SetBmpFileName(buttonZero.btnHandle, "bmp_zero.bin",1);
	//BUTTON_SetBmpFileName(buttonFan.btnHandle, "bmp_fan.bin",1);
	if(gCfgItems.leveling_mode != 2)
	{
		if(gCfgItems.leveling_mode == 1)
		{
			BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_autoleveling.bin",1);
		}
		else
		{
			BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_leveling.bin",1);
		}
	}
	else
	{
		//BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_fan.bin",1);
	}
	
	BUTTON_SetBmpFileName(buttonExtruder.btnHandle, "bmp_extruct.bin",1);
	BUTTON_SetBmpFileName(buttonSet.btnHandle, "bmp_set.bin",1);
	
	BUTTON_SetBitmapEx(buttonPreHeat.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonMove.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
	BUTTON_SetBitmapEx(buttonZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonPrint.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
	BUTTON_SetBitmapEx(buttonLeveling.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonExtruder.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
	BUTTON_SetBitmapEx(buttonSet.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
	BUTTON_SetBitmapEx(buttonMore.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
	
	BUTTON_SetBkColor(buttonPreHeat.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonPreHeat.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonPreHeat.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonPreHeat.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);
	
	BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonMove.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonMove.btnHandle,BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonMove.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonMove.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonMore.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonMore.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonMore.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonMore.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonLeveling.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonLeveling.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonLeveling.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonLeveling.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonExtruder.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonExtruder.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonExtruder.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonExtruder.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	if(gCfgItems.multiple_language !=0)
	{   
		BUTTON_SetText(buttonPreHeat.btnHandle, main_menu.preheat);
		BUTTON_SetText(buttonMove.btnHandle, main_menu.move);
		BUTTON_SetText(buttonZero.btnHandle, main_menu.home);
		BUTTON_SetText(buttonPrint.btnHandle, main_menu.print);
		BUTTON_SetText(buttonExtruder.btnHandle, main_menu.extrude);
		if(gCfgItems.leveling_mode !=2)
		{
			if(gCfgItems.leveling_mode == 1)
			{	
				BUTTON_SetText(buttonLeveling.btnHandle, main_menu.autoleveling);
			}
			else
			{
				BUTTON_SetText(buttonLeveling.btnHandle, main_menu.leveling);
			}
		}
		else
		{
			//BUTTON_SetText(buttonLeveling.btnHandle, main_menu.fan);
		}
		BUTTON_SetText(buttonSet.btnHandle, main_menu.set);
		BUTTON_SetText(buttonMore.btnHandle, main_menu.more);
	}
#endif /* !UI_PORTRAIT */
}
#elif defined(TFT35)
void draw_ready_print()
{
	int i;

	disp_state_stack._disp_index = 0;
	memset(disp_state_stack._disp_state, 0, sizeof(disp_state_stack._disp_state));
	disp_state_stack._disp_state[disp_state_stack._disp_index] = PRINT_READY_UI;
	
	disp_state = PRINT_READY_UI;
	
	//GUI_SetFont(&GUI_Font8x18);
	GUI_SetBkColor(gCfgItems.background_color);
	GUI_SetColor(gCfgItems.title_color);
	GUI_Clear();

	if(gCfgItems.display_style == 0)
	{
		GUI_DispStringAt(creat_title_text(), TITLE_XPOS, TITLE_YPOS);


		hReadyPrintWnd = UI_PAGE_WIN(cbReadPrintWin);
		buttonPreHeat.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 0, 22);//alloc_win_id());
		buttonMove.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 1, 23);//alloc_win_id());
		buttonZero.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 2, 24);//alloc_win_id());
		buttonPrint.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 3, 25);//alloc_win_id());
		buttonExtruder.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 4, 26);//alloc_win_id());
		if(gCfgItems.leveling_mode != 2)
		{
			buttonLeveling.btnHandle  = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
			buttonSet.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 6, 29);//alloc_win_id());
			buttonMore.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 7, 28);//alloc_win_id());
		}
		else
		{
			buttonSet.btnHandle  = UI_GRID_BTN(hReadyPrintWnd, 5, 27);
			buttonMore.btnHandle = UI_GRID_BTN(hReadyPrintWnd, 6, 29);//alloc_win_id());
		}
		BUTTON_SetBmpFileName(buttonPreHeat.btnHandle, "bmp_preHeat.bin",1);	
		BUTTON_SetBmpFileName(buttonPrint.btnHandle, "bmp_printing.bin",1);
		BUTTON_SetBmpFileName(buttonMove.btnHandle, "bmp_mov.bin",1);
		BUTTON_SetBmpFileName(buttonMore.btnHandle, "bmp_more.bin",1);
		BUTTON_SetBmpFileName(buttonZero.btnHandle, "bmp_zero.bin",1);
		//BUTTON_SetBmpFileName(buttonFan.btnHandle, "bmp_fan.bin",1);
		if(gCfgItems.leveling_mode != 2)
		{
			if(gCfgItems.leveling_mode == 1)
			{
				BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_autoleveling.bin",1);
			}
			else
			{
				BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_leveling.bin",1);
			}
		}
		else
		{
			//BUTTON_SetBmpFileName(buttonLeveling.btnHandle, "bmp_fan.bin",1);
		}
		
		BUTTON_SetBmpFileName(buttonExtruder.btnHandle, "bmp_extruct.bin",1);
		BUTTON_SetBmpFileName(buttonSet.btnHandle, "bmp_set.bin",1);
		
		BUTTON_SetBitmapEx(buttonPreHeat.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
		BUTTON_SetBitmapEx(buttonMove.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
		BUTTON_SetBitmapEx(buttonPrint.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonLeveling.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
		BUTTON_SetBitmapEx(buttonExtruder.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonSet.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonMore.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		
		BUTTON_SetBkColor(buttonPreHeat.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonPreHeat.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonPreHeat.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonPreHeat.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);
		
		BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonMove.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonMove.btnHandle,BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonMove.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonMove.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonMore.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonMore.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonMore.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonMore.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonLeveling.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonLeveling.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonLeveling.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonLeveling.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonExtruder.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonExtruder.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonExtruder.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonExtruder.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		if(gCfgItems.multiple_language !=0)
		{   
			BUTTON_SetText(buttonPreHeat.btnHandle, main_menu.preheat);
			BUTTON_SetText(buttonMove.btnHandle, main_menu.move);
			BUTTON_SetText(buttonZero.btnHandle, main_menu.home);
			BUTTON_SetText(buttonPrint.btnHandle, main_menu.print);
			BUTTON_SetText(buttonExtruder.btnHandle, main_menu.extrude);
			if(gCfgItems.leveling_mode !=2)
			{
				if(gCfgItems.leveling_mode == 1)
				{	
					BUTTON_SetText(buttonLeveling.btnHandle, main_menu.autoleveling);
				}
				else
				{
					BUTTON_SetText(buttonLeveling.btnHandle, main_menu.leveling);
				}
			}
			else
			{
				//BUTTON_SetText(buttonLeveling.btnHandle, main_menu.fan);
			}
			BUTTON_SetText(buttonSet.btnHandle, main_menu.set);
			BUTTON_SetText(buttonMore.btnHandle, main_menu.more);
		}
	}
	else
	{
		hReadyPrintWnd = WM_CreateWindow(0, 0, LCD_WIDTH, LCD_HEIGHT, WM_CF_SHOW, cbReadPrintWin, 0);
		buttonTool.btnHandle = BUTTON_CreateEx(MAINPAGE_GRAP,(LCD_HEIGHT-BTN_Y_PIXEL)/2,BTN_X_PIXEL,BTN_Y_PIXEL,hReadyPrintWnd, BUTTON_CF_SHOW, 0, 22);//alloc_win_id());
		buttonSet.btnHandle = BUTTON_CreateEx(BTN_X_PIXEL+MAINPAGE_GRAP*2,(LCD_HEIGHT-BTN_Y_PIXEL)/2,BTN_X_PIXEL,BTN_Y_PIXEL,hReadyPrintWnd, BUTTON_CF_SHOW, 0, 23);//alloc_win_id());
		buttonPrint.btnHandle = BUTTON_CreateEx(BTN_X_PIXEL*2+MAINPAGE_GRAP*3,(LCD_HEIGHT-BTN_Y_PIXEL)/2,BTN_X_PIXEL,BTN_Y_PIXEL,hReadyPrintWnd, BUTTON_CF_SHOW, 0, 24);//alloc_win_id());		

		BUTTON_SetBmpFileName(buttonTool.btnHandle,"bmp_tool.bin",1);
		BUTTON_SetBmpFileName(buttonSet.btnHandle,"bmp_set.bin",1);
		BUTTON_SetBmpFileName(buttonPrint.btnHandle,"bmp_printing.bin",1);

		BUTTON_SetBitmapEx(buttonTool.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonSet.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	
		BUTTON_SetBitmapEx(buttonPrint.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);	

		BUTTON_SetBkColor(buttonTool.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonTool.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonTool.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonTool.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonSet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
		BUTTON_SetBkColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
		BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
		BUTTON_SetTextColor(buttonPrint.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

		if(gCfgItems.multiple_language !=0)
		{
			BUTTON_SetText(buttonTool.btnHandle, main_menu.tool);
			BUTTON_SetText(buttonSet.btnHandle, main_menu.set);
			BUTTON_SetText(buttonPrint.btnHandle, main_menu.print);
		}
		
	}
}
#endif
void Clear_ready_print()
{
	GUI_SetBkColor(gCfgItems.background_color);
	if(WM_IsWindow(hReadyPrintWnd))
	{
		WM_DeleteWindow(hReadyPrintWnd);
		//GUI_Exec();
	}
	
	//GUI_Clear();
}

