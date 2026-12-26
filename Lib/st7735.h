// ST7735 Display Library Header
//
// <1.8" 128x160 SPI TFT display, ST7735 controller>
//
// AUTHOR : Abdulhamid Siad
//
// Version History
// Created September 2026, basic init, command/data and full screen fill
// December 2026, added rectangles, text and big numbers
//
// Notes:
// - Uses SPI1 from the spi lib, SPI and its pins (PB3 SCK, PB5 MOSI) are set up in main
// - Control pins are plain GPIO outputs, set up in LCD_Init
//   A0 (DC) = PB9, RESET = PB2, CS = PB4
//
///////////////////////////////////////////////////////////////////////

#ifndef _ST7735_H
#define _ST7735_H

#include "stm32g031xx.h"
#include <stdint.h>

// display control pins
#define LCD_PORT     GPIOB
#define LCD_A0_PIN   9      // A0 (DC) low = command, high = data
#define LCD_RST_PIN  2      // reset, active low
#define LCD_CS_PIN   4      // chip select, active low

// screen size (native portrait)
#define LCD_WIDTH    128
#define LCD_HEIGHT   160

// ST7735 modules are not all wired the same, change these to match the panel
#define LCD_MADCTL   0x00   // 0x00 = normal, 0xC0 = upside down, add 0x08 if red and blue are swapped
#define LCD_X_OFFSET 0      // try 2 if there is a line of garbage on the side
#define LCD_Y_OFFSET 0      // try 1 if there is a line of garbage on the top or bottom

// some RGB565 colors
#define LCD_BLACK    0x0000
#define LCD_RED      0xF800
#define LCD_GREEN    0x07E0
#define LCD_BLUE     0x001F
#define LCD_WHITE    0xFFFF
#define LCD_YELLOW   0xFFE0
#define LCD_GRAY     0x8410
#define LCD_NAVY     0x0A2F

// set up the control pins, reset the display and wake it up
void LCD_Init(void);

// send one command byte (A0 low)
void LCD_Cmd(uint8_t c);

// send one data byte (A0 high)
void LCD_Data(uint8_t d);

// fill the whole screen with one RGB565 color
void LCD_Fill(uint16_t color);

// fill a rectangle, x and y are the top left corner
void LCD_FillRect(int x, int y, int w, int h, uint16_t color);

// draw text with the 8x14 font, the background is drawn too so old text is replaced
void LCD_DrawText(int x, int y, const char *pStr, uint16_t color, uint16_t back);

// draw one 24x32 number glyph, index 0-9 = digit, FONT_BIG_MINUS = minus
void LCD_DrawBigGlyph(int x, int y, int index, uint16_t color, uint16_t back);

#endif