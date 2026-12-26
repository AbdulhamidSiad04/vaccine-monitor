// ST7735 Display Library Implementation
//
// AUTHOR : Abdulhamid Siad
//
// The display has its own controller with its own pixel memory
// SPI just carries the bytes, A0 tells the controller what the byte means:
//   A0 low  = command (instruction)
//   A0 high = data (parameters for the command or pixel colors)
// CS low means the display is listening, CS high it ignores the SPI lines
//
// < other details (history) are maintained in the header >
//
///////////////////////////////////////////////////////////////////////

#include "st7735.h"
#include "spi.h"
#include "gpio.h"
#include "font.h"

//------------------------------------------------------------------------------
//Sets up the control pins, resets the display and wakes it up
//SPI1 and its pins need to be set up before calling this
void LCD_Init(void)
{
  // control pins are outputs
  _GPIO_ClockEnable(LCD_PORT);
  _GPIO_SetPinMode(LCD_PORT, LCD_A0_PIN, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(LCD_PORT, LCD_RST_PIN, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(LCD_PORT, LCD_CS_PIN, _GPIO_PinMode_Output);
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);               // CS idle high

  // hardware reset
  _GPIO_PinClear(LCD_PORT, LCD_RST_PIN);
  utiDelay(10);                                     // reset low
  _GPIO_PinSet(LCD_PORT, LCD_RST_PIN);
  utiDelay(120);                                    // reset high, let it settle

  // wake up
  LCD_Cmd(0x11);
  utiDelay(120);                                    // sleep out
  LCD_Cmd(0x3A);
  LCD_Data(0x05);                                   // 16-bit color (RGB565)
  LCD_Cmd(0x36);
  LCD_Data(LCD_MADCTL);                             // orientation and color order
  LCD_Fill(LCD_BLACK);                              // clear the random power up pixels first
  LCD_Cmd(0x29);                                    // display on
}

//------------------------------------------------------------------------------
//Sends one command byte to the display
//A0 low tells the display this byte is a command
void LCD_Cmd(uint8_t c)
{
  _GPIO_PinClear(LCD_PORT, LCD_A0_PIN);   // A0 low = command
  _GPIO_PinClear(LCD_PORT, LCD_CS_PIN);   // CS low = display listens
  SPI_TxRxByte(SPI1, c);
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);     // CS high = done
}

//------------------------------------------------------------------------------
//Sends one data byte to the display
//A0 high tells the display this byte is data (parameters or pixel colors)
void LCD_Data(uint8_t d)
{
  _GPIO_PinSet(LCD_PORT, LCD_A0_PIN);     // A0 high = data
  _GPIO_PinClear(LCD_PORT, LCD_CS_PIN);   // CS low
  SPI_TxRxByte(SPI1, d);
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);     // CS high
}

//------------------------------------------------------------------------------
//Picks the box that the next pixels go into, then gets ready for pixel data
//0x2A / 0x2B set the drawing box (coordinates are 16-bit, high byte then low byte)
//0x2C starts the pixel write, the controller moves to the next pixel on its own
//leaves CS low so the pixels can be streamed, the caller raises it when done
static void LCD_StartPixels(int x, int y, int w, int h)
{
  x += LCD_X_OFFSET;
  y += LCD_Y_OFFSET;
  LCD_Cmd(0x2A); LCD_Data(0); LCD_Data(x); LCD_Data(0); LCD_Data(x + w - 1);   // columns
  LCD_Cmd(0x2B); LCD_Data(0); LCD_Data(y); LCD_Data(0); LCD_Data(y + h - 1);   // rows
  LCD_Cmd(0x2C);                                                               // memory write

  _GPIO_PinSet(LCD_PORT, LCD_A0_PIN);     // everything after this is data
  _GPIO_PinClear(LCD_PORT, LCD_CS_PIN);   // CS low once for the whole box, faster
}

//------------------------------------------------------------------------------
//Sends one RGB565 pixel, high byte first then low byte
static void LCD_Pixel(uint16_t color)
{
  SPI_TxRxByte(SPI1, color >> 8);
  SPI_TxRxByte(SPI1, color & 0xFF);
}

//------------------------------------------------------------------------------
//Fills a rectangle with one color, ignored if it does not fit on the screen
void LCD_FillRect(int x, int y, int w, int h, uint16_t color)
{
  if (x < 0 || y < 0 || w < 1 || h < 1 || x + w > LCD_WIDTH || y + h > LCD_HEIGHT)
  {
    return;
  }

  LCD_StartPixels(x, y, w, h);
  for (int i = 0; i < w * h; i++)
  {
    LCD_Pixel(color);
  }
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);     // CS high
}

//------------------------------------------------------------------------------
//Fills the whole screen with one color
void LCD_Fill(uint16_t color)
{
  LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

//------------------------------------------------------------------------------
//Draws a 1 bit per pixel bitmap, a 1 bit is the text color and a 0 bit the background
//w has to be a multiple of 8
static void LCD_DrawBitmap(int x, int y, int w, int h, const uint8_t *pBits, uint16_t color, uint16_t back)
{
  if (x < 0 || y < 0 || x + w > LCD_WIDTH || y + h > LCD_HEIGHT)
  {
    return;
  }

  LCD_StartPixels(x, y, w, h);
  for (int i = 0; i < w * h / 8; i++)
  {
    for (uint8_t mask = 0x80; mask; mask >>= 1)
    {
      LCD_Pixel((pBits[i] & mask) ? color : back);
    }
  }
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);     // CS high
}

//------------------------------------------------------------------------------
void LCD_DrawText(int x, int y, const char *pStr, uint16_t color, uint16_t back)
{
  while (*pStr)
  {
    uint8_t c = (uint8_t)*pStr++;
    if (c < 32 || c > FONT_DEGREE)
    {
      c = '?';
    }
    LCD_DrawBitmap(x, y, FONT_SMALL_W, FONT_SMALL_H, Font_Small[c - 32], color, back);
    x += FONT_SMALL_W;
  }
}

//------------------------------------------------------------------------------
void LCD_DrawBigGlyph(int x, int y, int index, uint16_t color, uint16_t back)
{
  if (index < 0 || index > FONT_BIG_MINUS)
  {
    return;
  }
  LCD_DrawBitmap(x, y, FONT_BIG_W, FONT_BIG_H, Font_Big[index], color, back);
}
