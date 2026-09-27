// ST7735 Display Library Header
//
// <1.8" 128x160 SPI TFT display, ST7735 controller>
//
// AUTHOR : Abdulhamid Siad
//
// Version History
// Created September 2026, basic init, command/data and full screen fill
//
// Notes:
// - Uses SPI1 from the spi lib, SPI and its pins (PB3 SCK, PB5 MOSI) are set up in main
// - Control pins are plain GPIO outputs, set up in LCD_Init
//   A0 (DC) = PA0, RESET = PA1, CS = PA4
//
///////////////////////////////////////////////////////////////////////

#ifndef _ST7735_H
#define _ST7735_H

#include "stm32g031xx.h"
#include <stdint.h>

// display control pins
#define LCD_PORT     GPIOA
#define LCD_A0_PIN   0      // A0 (DC) low = command, high = data
#define LCD_RST_PIN  1      // reset, active low
#define LCD_CS_PIN   4      // chip select, active low

// screen size (native portrait)
#define LCD_WIDTH    128
#define LCD_HEIGHT   160

// some RGB565 colors
#define LCD_BLACK    0x0000
#define LCD_RED      0xF800
#define LCD_GREEN    0x07E0
#define LCD_BLUE     0x001F
#define LCD_WHITE    0xFFFF

// set up the control pins, reset the display and wake it up
void LCD_Init(void);

// send one command byte (A0 low)
void LCD_Cmd(uint8_t c);

// send one data byte (A0 high)
void LCD_Data(uint8_t d);

// fill the whole screen with one RGB565 color
void LCD_Fill(uint16_t color);

#endif
