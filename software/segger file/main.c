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

//Vaccine safe range in milli degrees C (2.00 C to 8.00 C)
#define TEMP_LOW_MC   2000
#define TEMP_HIGH_MC  8000
//Yellow warning band, 1 C outside the safe range on either side
#define TEMP_WARN_MC  1000

//Status LEDs (each through a 330 ohm resistor to GND)
// GREEN = PB0 (D6), YELLOW = PB1 (D3), RED = PB2 (D7)
#define LED_GREEN   0
#define LED_YELLOW  1
#define LED_RED     2

//Active buzzer driven through an NPN transistor, base resistor 1k
// BUZZER = PA8 (D9)
#define BUZZER_PIN  8

void LCD_Cmd(uint8_t c);
void LCD_Data(uint8_t d);
void LCD_Fill(uint16_t color);

//Turns on one status LED and turns the other two off
//pin = LED_GREEN, LED_YELLOW or LED_RED
void LED_Show(int pin)
{
  _GPIO_PinClear(GPIOB, LED_GREEN);
  _GPIO_PinClear(GPIOB, LED_YELLOW);
  _GPIO_PinClear(GPIOB, LED_RED);
  _GPIO_PinSet(GPIOB, pin);
}

//Turns the buzzer on for 'ms' milliseconds then off
//active buzzer makes its own tone so the pin just stays high
void Buzzer_Beep(int ms)
{
  _GPIO_PinSet(GPIOA, BUZZER_PIN);     // transistor on, buzzer on
  utiDelay(ms);
  _GPIO_PinClear(GPIOA, BUZZER_PIN);   // buzzer off
}

int main(void) {
  //One time init
  char buf[64];
  uint8_t rx[2];
  uint16_t colors[3] = {0xF800, 0x07E0, 0x001F};    // red, green, blue
  int c = 0;
  long milli = 0;
  int tempValid = 0;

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

  //Status LEDs are outputs
  _GPIO_SetPinMode(GPIOB, LED_GREEN, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(GPIOB, LED_YELLOW, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(GPIOB, LED_RED, _GPIO_PinMode_Output);

  //Buzzer pin is an output, start with it off
  _GPIO_SetPinMode(GPIOA, BUZZER_PIN, _GPIO_PinMode_Output);
  _GPIO_PinClear(GPIOA, BUZZER_PIN);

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

  //Startup test: each LED on in turn, then one beep
  LED_Show(LED_GREEN);  utiDelay(300);
  LED_Show(LED_YELLOW); utiDelay(300);
  LED_Show(LED_RED);    utiDelay(300);
  Buzzer_Beep(500);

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
    // milli is kept for the LED check below
    tempValid = 0;
    if (I2C_Readreg(I2C1, TMP117_ADDR, TMP117_TEMP, rx, 2))
    {
      int16_t raw = (int16_t)((rx[0] << 8) | rx[1]);
      milli = ((long)raw * 1000) / 128;
      tempValid = 1;
      if (milli < 0)
      {
        long a = -milli;
        sprintf(buf, "Temp: -%ld.%02ld C   ", a / 1000, (a % 1000) / 10);
      }
      else
      {
        sprintf(buf, "Temp: %ld.%02ld C   ", milli / 1000, (milli % 1000) / 10);
      }
      _USART_TxStringXY(USART2, 15, 4, buf);
    }

    // Status LEDs follow the temperature
    // green  = inside 2-8 C (safe)
    // yellow = within 1 C outside the range (warning)
    // red    = further out (alarm), buzzer beeps
    if (tempValid)
    {
      if (milli >= TEMP_LOW_MC && milli <= TEMP_HIGH_MC)
      {
        LED_Show(LED_GREEN);
        _USART_TxStringXY(USART2, 15, 5, "Status: SAFE");
      }
      else if (milli >= TEMP_LOW_MC - TEMP_WARN_MC && milli <= TEMP_HIGH_MC + TEMP_WARN_MC)
      {
        LED_Show(LED_YELLOW);
        _USART_TxStringXY(USART2, 15, 5, "Status: WARNING");
      }
      else
      {
        LED_Show(LED_RED);
        _USART_TxStringXY(USART2, 15, 5, "Status: ALARM");
        Buzzer_Beep(300);
      }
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