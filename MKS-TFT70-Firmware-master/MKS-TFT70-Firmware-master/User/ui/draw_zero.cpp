#include "gui.h"
#include "button.h"
#include "PROGBAR.h"
#include "draw_zero.h"
#include "draw_ui.h"
#include "fontLib.h"
#include "LISTBOX.h"
#include "mks_tft_fifo.h"
#include "mks_tft_com.h"
#include "pic_manager.h"
#include "spi_flash.h"

#ifndef GUI_FLASH
#define GUI_FLASH
#endif

static GUI_HWIN hZeroWnd;
extern TFT_FIFO gcodeCmdTxFIFO;		//gcode ָͶ
extern TFT_FIFO gcodeCmdRxFIFO;		//gcode	ָն
extern int X_ADD,X_INTERVAL;   //**ͼƬ
extern volatile char *codebufpoint;
extern char cmd_code[201];



extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz18;

static BUTTON_STRUCT buttonAllZero, buttonXZero, buttonYZero, buttonZZero, buttonRet,buttonMotoOff,buttonQuickstop;

static void cbZeroWin(WM_MESSAGE * pMsg) {

	struct PressEvt *press_event;
	switch (pMsg->MsgId)
	{
		case WM_PAINT:
#if UI_FAKE_PORTRAIT
			UI_FpPagePaint();
#endif
			//GUI_SetBkColor(GUI_BLUE);
			//GUI_Clear();
			//GUI_DispString("window");
			break;
		case WM_TOUCH:
		 	press_event = (struct PressEvt *)pMsg->Data.p;
			
			break;
		case WM_TOUCH_CHILD:
			press_event = (struct PressEvt *)pMsg->Data.p;

			break;
			
		case WM_NOTIFY_PARENT:
			if(pMsg->Data.v == WM_NOTIFICATION_RELEASED)
			{
				if(pMsg->hWinSrc == buttonRet.btnHandle)
				{
					Clear_Zero();
					draw_return_ui();
				}
				else if(pMsg->hWinSrc == buttonAllZero.btnHandle)
				{
				//if(printer_state >= PRINTER_CONNECT_OK)
					{												
						//**push_cb_stack(UI_ACTION_HOME_ALL);
						pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)HOME_A_COMMAND);
						usart2Data.HasSendHomeG28 = 1;
					}					
				}
				else if(pMsg->hWinSrc == buttonXZero.btnHandle)
				{
				//if(printer_state >= PRINTER_CONNECT_OK)
					{											
						//**push_cb_stack(UI_ACTION_HOME_X);
						pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)HOME_X_COMMAND);
					}	
					usart2Data.HasSendHomeG28 = 1;
				}
				else if(pMsg->hWinSrc == buttonYZero.btnHandle)
				{
				//if(printer_state >= PRINTER_CONNECT_OK)
					{												
						//**push_cb_stack(UI_ACTION_HOME_Y);
						pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)HOME_Y_COMMAND);
					}		
					usart2Data.HasSendHomeG28 = 1;
				}
				else if(pMsg->hWinSrc == buttonZZero.btnHandle)
				{
				//if(printer_state >= PRINTER_CONNECT_OK)
					{												
						//**push_cb_stack(UI_ACTION_HOME_Z);
						pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)HOME_Z_COMMAND);
					}		
					usart2Data.HasSendHomeG28 = 1;
				}
				else if(pMsg->hWinSrc == buttonMotoOff.btnHandle)
				{
					SPI_FLASH_BufferRead((u8 *)cmd_code,BUTTON_FUNCTION1_ADDR,201);
					codebufpoint = cmd_code;				
				}
				else if(pMsg->hWinSrc == buttonQuickstop.btnHandle)
				{
				//if(printer_state >= PRINTER_CONNECT_OK)
					{												
						//**push_cb_stack(UI_ACTION_HOME_Z);
						initFIFO(&gcodeCmdTxFIFO);
						usart2Data.usart2Txbuf[0]='M';
						usart2Data.usart2Txbuf[1]='4';
						usart2Data.usart2Txbuf[2]='1';
						usart2Data.usart2Txbuf[3]='0';
						usart2Data.usart2Txbuf[4]='\n';
						usart2Data.prWaitStatus = pr_wait_cmd;
						usart2TxStart();						
						//pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)QUICKSTOP_COMMAND);
					}					
				}				
			}
			break;
			
		default:
			WM_DefaultProc(pMsg);
		}
	}



#if UI_FAKE_PORTRAIT
static void ui_fp_on_back(void)
{
	Clear_Zero();
	draw_return_ui();
}
#endif

void draw_Zero()
{	
	
	int i;

	if(disp_state_stack._disp_state[disp_state_stack._disp_index] != ZERO_UI)
	{
		disp_state_stack._disp_index++;
		disp_state_stack._disp_state[disp_state_stack._disp_index] = ZERO_UI;
	}
	disp_state = ZERO_UI;

#if UI_MASK_HOME
	UI_DrawPageChrome();
#else
	GUI_SetBkColor(gCfgItems.background_color);
	GUI_SetColor(gCfgItems.title_color);
	GUI_Clear();
	GUI_DispStringAt(creat_title_text(), TITLE_XPOS, TITLE_YPOS);
#endif

	#if UI_FAKE_PORTRAIT

	UI_FpSetBackAction(ui_fp_on_back);

	#endif

	hZeroWnd = UI_PAGE_WIN(cbZeroWin);

	buttonAllZero.btnHandle = UI_GRID_BTN(hZeroWnd, 0, 301);
	buttonXZero.btnHandle = UI_GRID_BTN(hZeroWnd, 1, 302);
	buttonYZero.btnHandle = UI_GRID_BTN(hZeroWnd, 2, 303);
	buttonZZero.btnHandle = UI_GRID_BTN(hZeroWnd, 3, 304);
	buttonRet.btnHandle = UI_GRID_BTN(hZeroWnd, 7, 308);


	if((gCfgItems.func_btn1_display_flag == 1)
		#if defined(TFT35)
		&&(gCfgItems.display_style == 0)
		#endif
		)
	{
		buttonMotoOff.btnHandle = UI_GRID_BTN(hZeroWnd, 4, 301);
		BUTTON_SetBmpFileName(buttonMotoOff.btnHandle, "bmp_function1.bin",1);
		BUTTON_SetBitmapEx(buttonMotoOff.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
		BUTTON_SetBkColor(buttonMotoOff.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
		BUTTON_SetBkColor(buttonMotoOff.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
		BUTTON_SetTextColor(buttonMotoOff.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
		BUTTON_SetTextColor(buttonMotoOff.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);

		if(gCfgItems.quickstop_display_flg == 1)
		{
			buttonQuickstop.btnHandle = UI_GRID_BTN(hZeroWnd, 5, 301);
			BUTTON_SetBmpFileName(buttonQuickstop.btnHandle, "bmp_quickstop.bin",1);
			BUTTON_SetBitmapEx(buttonQuickstop.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
			BUTTON_SetBkColor(buttonQuickstop.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonQuickstop.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetTextColor(buttonQuickstop.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonQuickstop.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
		}		
	}
	else
	{
		if(gCfgItems.quickstop_display_flg == 1)
		{
			buttonQuickstop.btnHandle = UI_GRID_BTN(hZeroWnd, 4, 301);
			BUTTON_SetBmpFileName(buttonQuickstop.btnHandle, "bmp_quickstop.bin",1);
			BUTTON_SetBitmapEx(buttonQuickstop.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
			BUTTON_SetBkColor(buttonQuickstop.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonQuickstop.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetTextColor(buttonQuickstop.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonQuickstop.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
		}
	}

	#if VERSION_WITH_PIC	
	BUTTON_SetBmpFileName(buttonAllZero.btnHandle, "bmp_zeroA.bin",1);
	BUTTON_SetBmpFileName(buttonXZero.btnHandle, "bmp_zeroX.bin",1);
	BUTTON_SetBmpFileName(buttonYZero.btnHandle, "bmp_zeroY.bin",1);
	BUTTON_SetBmpFileName(buttonZZero.btnHandle, "bmp_zeroZ.bin",1);
	BUTTON_SetBmpFileName(buttonRet.btnHandle, "bmp_return.bin",1);
	
	BUTTON_SetBitmapEx(buttonAllZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonXZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonYZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonZZero.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	

	BUTTON_SetBitmapEx(buttonRet.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);

	BUTTON_SetBkColor(buttonAllZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_color);
	BUTTON_SetBkColor(buttonAllZero.btnHandle,BUTTON_CI_UNPRESSED, gCfgItems.btn_color);
	BUTTON_SetTextColor(buttonAllZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_textcolor);
	BUTTON_SetTextColor(buttonAllZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_textcolor);

	BUTTON_SetBkColor(buttonXZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonXZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetTextColor(buttonXZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
	BUTTON_SetTextColor(buttonXZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);

	BUTTON_SetBkColor(buttonYZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonYZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetTextColor(buttonYZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
	BUTTON_SetTextColor(buttonYZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);

	BUTTON_SetBkColor(buttonZZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonZZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetTextColor(buttonZZero.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
	BUTTON_SetTextColor(buttonZZero.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);



	BUTTON_SetBkColor(buttonRet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.back_btn_color);
	BUTTON_SetBkColor(buttonRet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.back_btn_color);
	BUTTON_SetTextColor(buttonRet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.back_btn_textcolor);
	BUTTON_SetTextColor(buttonRet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.back_btn_textcolor);

	if(gCfgItems.multiple_language != 0)
	{
			BUTTON_SetText(buttonXZero.btnHandle,home_menu.home_x);
			BUTTON_SetText(buttonYZero.btnHandle,home_menu.home_y);
			BUTTON_SetText(buttonZZero.btnHandle,home_menu.home_z);
			BUTTON_SetText(buttonAllZero.btnHandle,home_menu.home_all);
			if((gCfgItems.func_btn1_display_flag == 1)
				#if defined(TFT35)
				&&(gCfgItems.display_style == 0)
				#endif
				)
				BUTTON_SetText(buttonMotoOff.btnHandle,set_menu.motoroff);			
			if(gCfgItems.quickstop_display_flg == 1)
				BUTTON_SetText(buttonQuickstop.btnHandle,home_menu.stopmove);
			BUTTON_SetText(buttonRet.btnHandle,common_menu.text_back);
	}


	#endif

#if UI_MASK_HOME
	UI_StylePlain(buttonAllZero.btnHandle, UI_TILE_HOME, home_menu.home_all);
	UI_StylePlain(buttonXZero.btnHandle, UI_TILE_LEVEL, home_menu.home_x);
	UI_StylePlain(buttonYZero.btnHandle, UI_TILE_LEVEL, home_menu.home_y);
	UI_StylePlain(buttonZZero.btnHandle, UI_TILE_LEVEL, home_menu.home_z);
	UI_StyleBack(buttonRet.btnHandle, common_menu.text_back);
	if ((gCfgItems.func_btn1_display_flag == 1)
		#if defined(TFT35)
		&& (gCfgItems.display_style == 0)
		#endif
		)
		UI_StylePlain(buttonMotoOff.btnHandle, UI_TILE_SET, set_menu.motoroff);
	if (gCfgItems.quickstop_display_flg == 1)
		UI_StylePlain(buttonQuickstop.btnHandle, UI_TILE_MOVE, home_menu.stopmove);
#endif

	//GUI_Exec();


	
}

void Clear_Zero()
{
	GUI_SetBkColor(gCfgItems.background_color);
	if(WM_IsWindow(hZeroWnd))
	{
		WM_DeleteWindow(hZeroWnd);
		//GUI_Exec();
	}
	GUI_Clear();
}


