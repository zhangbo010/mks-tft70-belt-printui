#include "gui.h"
#include "button.h"
#include "PROGBAR.h"
#include "draw_language.h"
#include "draw_ui.h"
#include "fontLib.h"
#include "LISTBOX.h"

#ifndef GUI_FLASH
#define GUI_FLASH
#endif

static GUI_HWIN hLanguageWnd;

//extern GUI_CONST_STORAGE GUI_FONT GUI_FontFont24_MS;

extern GUI_FLASH const GUI_FONT GUI_FontHZ_fontHz18;

//static BUTTON_STRUCT buttonSingCh, buttonCompCh, buttonEng, buttonRet;
static BUTTON_STRUCT buttonUp,buttonNext,buttonRet;
static BUTTON_STRUCT buttonSimple_Ch,buttontraditional_Ch,buttonEng,buttonJapan,buttonGerman,buttonFrench,buttonRussian;
static BUTTON_STRUCT buttonTurkish,buttonSpanish,buttonPortuguese,buttonKorean,buttonItaly;

static uint8_t page_nub = 1;


static void cbLanguageWin(WM_MESSAGE * pMsg) {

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

		case WM_NOTIFY_PARENT:
			if(pMsg->Data.v == WM_NOTIFICATION_RELEASED)
			{
				if(pMsg->hWinSrc == buttonRet.btnHandle)
				{
					last_disp_state = LANGUAGE_UI;
					Clear_Language();
					draw_return_ui();
				}
				else if(pMsg->hWinSrc == buttonSimple_Ch.btnHandle)
				{
					
					gCfgItems.language = LANG_SIMPLE_CHINESE;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}
				else if(pMsg->hWinSrc == buttontraditional_Ch.btnHandle)
				{

					gCfgItems.language = LANG_COMPLEX_CHINESE;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}
				else if(pMsg->hWinSrc == buttonEng.btnHandle)
				{

					gCfgItems.language = LANG_ENGLISH;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}
#if 0
				else if(pMsg->hWinSrc == buttonJapan.btnHandle)
				{

					gCfgItems.language = LANG_JAPAN;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}				
				else if(pMsg->hWinSrc == buttonGerman.btnHandle)
				{

					gCfgItems.language = LANG_GERMAN;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}
				else if(pMsg->hWinSrc == buttonPortuguese.btnHandle)
				{

					gCfgItems.language = LANG_GREEK;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}	
				else if(pMsg->hWinSrc == buttonTurkish.btnHandle)
				{

					gCfgItems.language = LANG_TURKISH;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}		
				else if(pMsg->hWinSrc == buttonKorean.btnHandle)
				{

					gCfgItems.language = LANG_KOREAN;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}					
#endif
					
				else if(pMsg->hWinSrc == buttonRussian.btnHandle)
				{

					gCfgItems.language = LANG_RUSSIAN;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}	
				else if(pMsg->hWinSrc == buttonSpanish.btnHandle)
				{
		
					gCfgItems.language = LANG_SPANISH;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}	
				else if(pMsg->hWinSrc == buttonFrench.btnHandle)
				{

					gCfgItems.language = LANG_FRENCH;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}	

				else if(pMsg->hWinSrc == buttonItaly.btnHandle)
				{

					gCfgItems.language = LANG_ITALY;
					bakup_cfg_inf(BAK_LANG_ID,	gCfgItems.language);
					disp_language_init();
					disp_sel_item();
				}	
							
				else if(pMsg->hWinSrc == buttonNext.btnHandle)
				{
					buttonSimple_Ch.btnHandle = 0;
					buttontraditional_Ch.btnHandle = 0;
					buttonEng.btnHandle = 0;
					buttonRussian.btnHandle= 0;
					buttonSpanish.btnHandle= 0;
					buttonJapan.btnHandle = 0;
					
					buttonNext.btnHandle = 0;
					last_disp_state = LANGUAGE_UI;
					Clear_Language();
					page_nub=2; 			
					draw_Language();
				}
				else if(pMsg->hWinSrc == buttonUp.btnHandle)
				{
					buttonFrench.btnHandle= 0;
					buttonGerman.btnHandle= 0;
					buttonPortuguese.btnHandle= 0;
					buttonTurkish.btnHandle= 0;
					buttonKorean.btnHandle= 0;
					buttonItaly.btnHandle= 0;
					buttonUp.btnHandle = 0;

					last_disp_state = LANGUAGE_UI;
					Clear_Language();
					page_nub=1; 			
					draw_Language();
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
	Clear_Language();
	draw_return_ui();
}
#endif

void draw_Language()
{
		
//	int titleHeight = 30;

//	int imgHeight = LCD_HEIGHT - titleHeight;	
	
	int i;

	if(disp_state_stack._disp_state[disp_state_stack._disp_index] != LANGUAGE_UI)
	{
		disp_state_stack._disp_index++;
		disp_state_stack._disp_state[disp_state_stack._disp_index] = LANGUAGE_UI;
	}
	disp_state = LANGUAGE_UI;

#if UI_MASK_HOME
	UI_DrawPageChrome();
#else
	GUI_SetBkColor(gCfgItems.background_color);
	GUI_SetColor(gCfgItems.title_color);
	GUI_Clear();
	//GUI_DispStringAt("׼ӡ->->", 0, 0);
	GUI_DispStringAt(creat_title_text(), TITLE_XPOS, TITLE_YPOS);
#endif
	
	#if UI_FAKE_PORTRAIT

	UI_FpSetBackAction(ui_fp_on_back);

	#endif

	hLanguageWnd = UI_PAGE_WIN(cbLanguageWin);

	buttonSimple_Ch.btnHandle = UI_GRID_BTN(hLanguageWnd, 0, alloc_win_id());
	buttontraditional_Ch.btnHandle = UI_GRID_BTN(hLanguageWnd, 1, alloc_win_id());
	buttonEng.btnHandle = UI_GRID_BTN(hLanguageWnd, 2, alloc_win_id());
	buttonRussian.btnHandle = UI_GRID_BTN(hLanguageWnd, 3, alloc_win_id());
	buttonSpanish.btnHandle = UI_GRID_BTN(hLanguageWnd, 4, alloc_win_id());
	
	buttonFrench.btnHandle = UI_GRID_BTN(hLanguageWnd, 5, alloc_win_id());	
	buttonItaly.btnHandle = UI_GRID_BTN(hLanguageWnd, 6, alloc_win_id());

	
	buttonRet.btnHandle = UI_GRID_BTN(hLanguageWnd, 7, alloc_win_id());

	disp_sel_item();

	BUTTON_SetBitmapEx(buttonSimple_Ch.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttontraditional_Ch.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonEng.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonRussian.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonSpanish.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonFrench.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonItaly.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
	BUTTON_SetBitmapEx(buttonRet.btnHandle, 0, &bmp_struct,BMP_PIC_X, BMP_PIC_Y);
/*
	BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
	BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
*/	
	BUTTON_SetBkColor(buttonRet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.back_btn_color);
	BUTTON_SetBkColor(buttonRet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.back_btn_color);
	BUTTON_SetTextColor(buttonRet.btnHandle, BUTTON_CI_PRESSED, gCfgItems.back_btn_textcolor);
	BUTTON_SetTextColor(buttonRet.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.back_btn_textcolor);
	
	BUTTON_SetBmpFileName(buttonRet.btnHandle, "bmp_return.bin",1); 
	
	if(gCfgItems.multiple_language != 0)
	{
		BUTTON_SetText(buttonRet.btnHandle,common_menu.text_back);
	}

#if UI_MASK_HOME
	UI_StyleBack(buttonRet.btnHandle, common_menu.text_back);
#endif

	//GUI_Exec();


	
}
uint8_t last_time_languge;

void disp_sel_item()
	{
		if(page_nub == 1)
		{		
			switch(gCfgItems.language)
			{
			case LANG_SIMPLE_CHINESE:

			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);

			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn_sel.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);	
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			break;
			case LANG_COMPLEX_CHINESE:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);

			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			

			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn_sel.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			break;
			case LANG_ENGLISH:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);			
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);
			
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english_sel.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);
			break;
	
			case LANG_RUSSIAN:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);			
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);	
			
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);			

			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian_sel.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);	
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);	
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			break;
			case LANG_SPANISH:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);

			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);	
			
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);				
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish_sel.bin",1);	
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);	
			break;
			
			case LANG_ITALY:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);

			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			

			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);				
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);	
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy_sel.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);	
			break;	
			case LANG_FRENCH:
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_color);
			BUTTON_SetBkColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_color);

			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttontraditional_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonEng.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonRussian.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSpanish.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonItaly.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_textcolor);
			BUTTON_SetTextColor(buttonSimple_Ch.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_textcolor);


			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_PRESSED, gCfgItems.btn_state_sel_color);
			BUTTON_SetBkColor(buttonFrench.btnHandle, BUTTON_CI_UNPRESSED, gCfgItems.btn_state_sel_color);				
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);	
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french_sel.bin",1);	
			break;			
			default:
			BUTTON_SetBmpFileName(buttonSimple_Ch.btnHandle, "bmp_simplified_cn.bin",1);
			BUTTON_SetBmpFileName(buttontraditional_Ch.btnHandle, "bmp_traditional_cn.bin",1);
			BUTTON_SetBmpFileName(buttonEng.btnHandle, "bmp_english.bin",1);
			BUTTON_SetBmpFileName(buttonRussian.btnHandle, "bmp_russian.bin",1);
			BUTTON_SetBmpFileName(buttonSpanish.btnHandle, "bmp_spanish.bin",1);
			BUTTON_SetBmpFileName(buttonItaly.btnHandle, "bmp_italy.bin",1);
			BUTTON_SetBmpFileName(buttonFrench.btnHandle, "bmp_french.bin",1);	

			break;
			}
	
			if(gCfgItems.multiple_language != 0)
			{
				BUTTON_SetText(buttonSimple_Ch.btnHandle,language_menu.chinese_s);
				BUTTON_SetText(buttontraditional_Ch.btnHandle,language_menu.chinese_t);
				BUTTON_SetText(buttonEng.btnHandle,language_menu.english);
				BUTTON_SetText(buttonItaly.btnHandle,language_menu.italy);
				BUTTON_SetText(buttonRussian.btnHandle,language_menu.russian);	
				BUTTON_SetText(buttonFrench.btnHandle,language_menu.french);	
				BUTTON_SetText(buttonSpanish.btnHandle,language_menu.spanish);
			}
#if UI_MASK_HOME
			UI_StylePlain(buttonSimple_Ch.btnHandle, UI_TILE_LEVEL, language_menu.chinese_s);
			UI_StylePlain(buttontraditional_Ch.btnHandle, UI_TILE_LEVEL, language_menu.chinese_t);
			UI_StylePlain(buttonEng.btnHandle, UI_TILE_LEVEL, language_menu.english);
			UI_StylePlain(buttonRussian.btnHandle, UI_TILE_LEVEL, language_menu.russian);
			UI_StylePlain(buttonSpanish.btnHandle, UI_TILE_LEVEL, language_menu.spanish);
			UI_StylePlain(buttonFrench.btnHandle, UI_TILE_LEVEL, language_menu.french);
			UI_StylePlain(buttonItaly.btnHandle, UI_TILE_LEVEL, language_menu.italy);
			UI_StyleSelected(buttonSimple_Ch.btnHandle, gCfgItems.language == LANG_SIMPLE_CHINESE);
			UI_StyleSelected(buttontraditional_Ch.btnHandle, gCfgItems.language == LANG_COMPLEX_CHINESE);
			UI_StyleSelected(buttonEng.btnHandle, gCfgItems.language == LANG_ENGLISH);
			UI_StyleSelected(buttonRussian.btnHandle, gCfgItems.language == LANG_RUSSIAN);
			UI_StyleSelected(buttonSpanish.btnHandle, gCfgItems.language == LANG_SPANISH);
			UI_StyleSelected(buttonFrench.btnHandle, gCfgItems.language == LANG_FRENCH);
			UI_StyleSelected(buttonItaly.btnHandle, gCfgItems.language == LANG_ITALY);
#endif
		}
	#if 0
		
		else
		{
			switch(gCfgItems.language)
			{
			//ڶҳʾ
			case LANG_GERMAN:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german_sel.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);			
			break;
			case LANG_FRENCH:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french_sel.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);			
			break;
			case LANG_PORTUGUESE:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese_sel.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);			
			break;
			case LANG_TURKISH:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish_sel.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);
			break;
	
			case LANG_KOREAN:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean_sel.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);
			break;
	
			case LANG_ITALY:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy_sel.bin",0);
			break;
			default:
			BUTTON_SetBmpFileName(buttonGerman, "bmp_german.bin",0);
			BUTTON_SetBmpFileName(buttonFrench, "bmp_french.bin",0);
			BUTTON_SetBmpFileName(buttonPortuguese, "bmp_protuguese.bin",0);
			BUTTON_SetBmpFileName(buttonTurkish, "bmp_turkish.bin",0);
			//BUTTON_SetBmpFileName(buttonKorean, "bmp_korean.bin",0);
			BUTTON_SetBmpFileName(buttonItaly, "bmp_italy.bin",0);
			break;
			}
			if(gCfgItems.multiple_language != 0)
			{
				//BUTTON_SetText(buttonGerman.btnHandle,language_menu.german);
				//BUTTON_SetText(buttonFrench,language_menu.french);
				//BUTTON_SetText(buttonKorean.btnHandle,language_menu.korean);
				//BUTTON_SetText(buttonPortuguese.btnHandle,language_menu.portuguese);
				//BUTTON_SetText(buttonTurkish.btnHandle,language_menu.brazil); 
				//BUTTON_SetText(buttonItaly,language_menu.italy);	
			}		
		}
	#endif
	}



void Clear_Language()
{
	GUI_SetBkColor(gCfgItems.background_color);
	if(WM_IsWindow(hLanguageWnd))
	{
		WM_DeleteWindow(hLanguageWnd);
		//GUI_Exec();
	}
	
	//GUI_Clear();
}


