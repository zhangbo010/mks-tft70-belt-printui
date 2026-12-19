#ifndef SIM_GUITYPE_H
#define SIM_GUITYPE_H
#include <stdint.h>
typedef uint8_t U8; typedef uint16_t U16; typedef int16_t I16; typedef uint32_t U32;
#define GUI_FLASH
#define GUI_UNI_PTR
#define GUI_CONST_STORAGE const
typedef struct { U8 XSize; U8 XDist; U8 BytesPerLine; const unsigned char * pData; } GUI_CHARINFO;
typedef struct GUI_FONT_PROP { U16 First; U16 Last; const GUI_CHARINFO * paCharInfo; const struct GUI_FONT_PROP * pNext; } GUI_FONT_PROP;
typedef struct GUI_FONT { void * pfDispChar; void * pfGetCharDistX; void * pfGetFontInfo; void * pfIsInFont; void * pafEncode; U8 YSize; U8 YDist; char XMag; char YMag; union { const void * pFontData; const GUI_FONT_PROP * pProp; } p; U8 Baseline; U8 LHeight; U8 CHeight; } GUI_FONT;
#endif
#define GUI_FONTTYPE_PROP_SJIS 0,0,0,0,0
