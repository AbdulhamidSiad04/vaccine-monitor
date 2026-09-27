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

#define TMP117_ADDR  0x48
#define TMP117_TEMP  0x00
#define TMP117_ID    0x0F

int main(void) {
  //One time init
  char buf[64];
  uint8_t rx[2];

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

  //Infinite loop
  while (1)
   {
    // Device ID check which should be 0x0117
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

    utiDelay(500);
    _GPIO_PinToggle(GPIOC,6);
   }
}

/*************************** End of file ****************************/