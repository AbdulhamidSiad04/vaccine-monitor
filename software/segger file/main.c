//Name : Abdulhamid Siad
//Course : CMPE2750
//Date : 9/27/26
//main.c
#include "stdint.h"
#include <stdio.h>
#include "stm32g031xx.h"
#include "gpio.h"
#include "usart.h"
#include "i2c.h"
#include "spi.h"

#define TMP117_ADDR  0x48
#define TMP117_TEMP  0x00
#define TMP117_ID    0x0F

void LCD_Cmd(uint8_t c);
void LCD_Data(uint8_t d);
void LCD_Fill(uint16_t color);
int main(void) {
  //One time init
  char buf[64];
  uint8_t rx[2];
  uint16_t colors[3] = {0xF800, 0x07E0, 0x001F};    // red, green, blue
  int c = 0;

  //Blink leds
  //Enable power interface clock (RM 5.4.15)
  _GPIO_ClockEnable(GPIOC);
  //Code to configure GPIOC pin 6 = PC6
  _GPIO_SetPinMode(GPIOC,6,_GPIO_PinMode_Output);

  //Usart displays on tera term will later use to display the temp of the tmp117
  _USART_Init_USART2(SystemCoreClock,38400);
  _USART_ClearScreen(USART2);
  _USART_TxStringXY(USART2, 15, 1, "Portable Vaccine Temperature Monitor CMPE2750 Project");

  //TMP117 I2C config
  // PB6 = AF6 -> I2C1_SCL
  // PB7 = AF6 -> I2C1_SDA
  // 4.7k pull-ups to 3.3V on both lines
  _GPIO_ClockEnable(GPIOB);
  GPIO_InitAlternateF(GPIOB, 6, 6);
  GPIO_InitAlternateF(GPIOB, 7, 6);

  GPIO_SetOpenDrain(GPIOB, 6);  // SCL open-drain
  GPIO_SetOpenDrain(GPIOB, 7);  // SDA open-drain

  // 100 kHz, assumes I2C1 clocked at 16 MHz
  I2C_Init(I2C1, I2C_Standard);

  //ST7735 SPI config
  // PB3 = AF0 -> SPI1_SCK
  // PB5 = AF0 -> SPI1_MOSI
  GPIO_InitAlternateF(GPIOB, 3, 0);
  GPIO_InitAlternateF(GPIOB, 5, 0);
  SPI_Init(SPI1, SPI_Div4);   // 16MHz / 4 = 4MHz

  // display control pins are outputs
  _GPIO_ClockEnable(GPIOA);
  _GPIO_SetPinMode(GPIOA, 0, _GPIO_PinMode_Output); // A0
  _GPIO_SetPinMode(GPIOA, 1, _GPIO_PinMode_Output); // RESET
  _GPIO_SetPinMode(GPIOA, 4, _GPIO_PinMode_Output); // CS
  _GPIO_PinSet(GPIOA, 4);                           // CS idle high

  // wake up the display
  _GPIO_PinClear(GPIOA, 1);
  utiDelay(10);                                     // reset low
  _GPIO_PinSet(GPIOA, 1);
  utiDelay(120);                                    // reset high, let it settle
  LCD_Cmd(0x11);
  utiDelay(120);                                    // sleep out
  LCD_Cmd(0x3A);
  LCD_Data(0x05);                                   // 16-bit color
  LCD_Cmd(0x29);                                    // display on

  //Infinite loop
  while (1)
   {
    // Device ID check (should be 0x0117)
    if (I2C_Readreg(I2C1, TMP117_ADDR, TMP117_ID, rx, 2))
    {
      uint16_t id = (rx[0] << 8) | rx[1];
      if ((id & 0x0FFF) == 0x0117)
      {
        sprintf(buf, "TMP117 ID: 0x%04X OK     ", id);
      }
      else
      {
        sprintf(buf, "TMP117 ID: 0x%04X WRONG  ", id);
      }
      _USART_TxStringXY(USART2, 15, 3, buf);
    }
    else
    {
      _USART_TxStringXY(USART2, 15, 3, "TMP117 ID: NACK         ");
    }

    // Temperature read (1 LSB = 1/128 C, TMP117 datasheet temp result reg 00h)
    if (I2C_Readreg(I2C1, TMP117_ADDR, TMP117_TEMP, rx, 2))
    {
      int16_t raw = (int16_t)((rx[0] << 8) | rx[1]);
      long milli = ((long)raw * 1000) / 128;
      if (milli < 0)
      {
        milli = -milli;
        sprintf(buf, "Temp: -%ld.%02ld C   ", milli / 1000, (milli % 1000) / 10);
      }
      else
      {
        sprintf(buf, "Temp: %ld.%02ld C   ", milli / 1000, (milli % 1000) / 10);
      }
      _USART_TxStringXY(USART2, 15, 4, buf);
    }

    // cycle the display red -> green -> blue to show SPI and the display are alive
    LCD_Fill(colors[c]);
    c++;
    if (c > 2)
    {
      c = 0;
    }

    utiDelay(500);
    _GPIO_PinToggle(GPIOC,6);
   }
}
/*************************** End of file ****************************/