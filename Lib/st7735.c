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
//Fills the whole screen with one color (RGB565)
//0x2A / 0x2B set the drawing box (coordinates are 16-bit, high byte then low byte)
//0x2C starts the pixel write, the controller moves to the next pixel on its own
//each pixel is 2 bytes so the color is sent high byte first then low byte
void LCD_Fill(uint16_t color)
{
  LCD_Cmd(0x2A); LCD_Data(0); LCD_Data(0); LCD_Data(0); LCD_Data(LCD_WIDTH - 1);   // columns 0-127
  LCD_Cmd(0x2B); LCD_Data(0); LCD_Data(0); LCD_Data(0); LCD_Data(LCD_HEIGHT - 1);  // rows 0-159
  LCD_Cmd(0x2C);                                                                   // memory write

  _GPIO_PinSet(LCD_PORT, LCD_A0_PIN);     // everything after this is data
  _GPIO_PinClear(LCD_PORT, LCD_CS_PIN);   // CS low once for the whole screen, faster
  for (uint32_t i = 0; i < (uint32_t)LCD_WIDTH * LCD_HEIGHT; i++)
  {
    SPI_TxRxByte(SPI1, color >> 8);       // high byte first
    SPI_TxRxByte(SPI1, color & 0xFF);     // then low byte
  }
  _GPIO_PinSet(LCD_PORT, LCD_CS_PIN);     // CS high
}
