// Font bitmaps for the ST7735 library
//
// Small font : 8x14, all printable ASCII plus a degree sign
// Big font   : 24x32, digits and minus, used for the temperature
//
///////////////////////////////////////////////////////////////////////
#ifndef _FONT_H
#define _FONT_H
#include <stdint.h>

#define FONT_SMALL_W   8
#define FONT_SMALL_H   14
#define FONT_BIG_W     24
#define FONT_BIG_H     32

#define FONT_DEGREE    127    // character code of the degree sign in the small font
#define FONT_BIG_MINUS 10     // index of the minus sign in the big font

extern const uint8_t Font_Small[96][FONT_SMALL_H];
extern const uint8_t Font_Big[11][FONT_BIG_H * 3];

#endif
