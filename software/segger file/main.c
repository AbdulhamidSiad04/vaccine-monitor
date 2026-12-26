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
#include "st7735.h"
#include "systick.h"
#include "ui.h"

#define TMP117_ADDR  0x48
#define TMP117_TEMP  0x00
#define TMP117_ID    0x0F
//The temperature register holds this until the first conversion after power up is done
#define TMP117_NOT_READY  0x8000

//Vaccine safe range in milli degrees C (2.00 C to 8.00 C)
#define TEMP_LOW_MC   2000
#define TEMP_HIGH_MC  8000
//Yellow warning band, 1 C outside the safe range on either side
#define TEMP_WARN_MC  1000

//The TMP117 finishes a new conversion about once a second by default, no point reading faster
#define READ_MS       1000
//Bad reads in a row before calling it a sensor fault, one glitch is not a fault
#define FAULT_LIMIT   3
//Alarm sound: 200 ms beep every second
#define BEEP_ON_MS    200
#define BEEP_PERIOD_MS 1000
//Button has to be stable this long to count
#define DEBOUNCE_MS   30

//Status LEDs (green through a 330 ohm resistor, yellow and red through 1k, to GND)
// GREEN = PA0, YELLOW = PA1, RED = PA2
#define LED_GREEN   0
#define LED_YELLOW  1
#define LED_RED     2

//Active buzzer driven through an NPN transistor (Q1), base resistor 1k
// BUZZER = PB8
#define BUZZER_PIN  8

//Mute button (SW3) connects PB0 to GND, internal pull-up so pressed = 0
#define MUTE_PIN    0

//Turns on one status LED and turns the other two off
//pin = LED_GREEN, LED_YELLOW or LED_RED
void LED_Show(int pin)
{
  _GPIO_PinClear(GPIOA, LED_GREEN);
  _GPIO_PinClear(GPIOA, LED_YELLOW);
  _GPIO_PinClear(GPIOA, LED_RED);
  _GPIO_PinSet(GPIOA, pin);
}

//Turns the buzzer on for 'ms' milliseconds then off
//active buzzer makes its own tone so the pin just stays high
void Buzzer_Beep(int ms)
{
  _GPIO_PinSet(GPIOB, BUZZER_PIN);     // transistor on, buzzer on
  SysTick_DelayMs(ms);
  _GPIO_PinClear(GPIOB, BUZZER_PIN);   // buzzer off
}

//Reads the temperature in milli degrees C
//returns 1 = good reading, 0 = sensor missing, wrong device or not ready yet
int TMP117_ReadMilli(long *pMilli)
{
  uint8_t rx[2];

  // Device ID check (should be 0x0117, top 4 bits are the revision)
  if (!I2C_Readreg(I2C2, TMP117_ADDR, TMP117_ID, rx, 2))
  {
    return 0;
  }
  if ((((rx[0] << 8) | rx[1]) & 0x0FFF) != 0x0117)
  {
    return 0;
  }

  // Temperature read (1 LSB = 1/128 C, TMP117 datasheet temp result reg 00h)
  if (!I2C_Readreg(I2C2, TMP117_ADDR, TMP117_TEMP, rx, 2))
  {
    return 0;
  }
  uint16_t raw = (rx[0] << 8) | rx[1];
  if (raw == TMP117_NOT_READY)
  {
    return 0;
  }
  *pMilli = ((long)(int16_t)raw * 1000) / 128;
  return 1;
}

//Decides the state for a good reading
MonitorState GetState(long milli)
{
  if (milli >= TEMP_LOW_MC && milli <= TEMP_HIGH_MC)
  {
    return STATE_SAFE;
  }
  if (milli >= TEMP_LOW_MC - TEMP_WARN_MC && milli <= TEMP_HIGH_MC + TEMP_WARN_MC)
  {
    return STATE_WARNING;
  }
  return STATE_ALARM;
}

//Returns 1 once per press of the mute button, never blocks
int Mute_Pressed(uint32_t now)
{
  static int lastRaw = 1;
  static int stable = 1;
  static uint32_t changed = 0;

  int raw = _GPIO_GetPinIState(GPIOB, MUTE_PIN);
  if (raw != lastRaw)
  {
    lastRaw = raw;
    changed = now;            // still bouncing, start the wait again
  }
  if (raw != stable && now - changed >= DEBOUNCE_MS)
  {
    stable = raw;
    return stable == 0;       // only the press counts, not the release
  }
  return 0;
}

//Prints the reading and state on the serial terminal
//every line is padded so a shorter one covers the old one completely
void Terminal_Update(MonitorState state, long milli)
{
  static char *names[] = {"Status: SAFE        ", "Status: WARNING     ",
                          "Status: ALARM       ", "Status: SENSOR FAULT"};
  char buf[32];

  if (state == STATE_FAULT)
  {
    _USART_TxStringXY(USART1, 15, 3, "TMP117: NOT RESPONDING");
    _USART_TxStringXY(USART1, 15, 4, "Temp: --            ");
  }
  else
  {
    long a = (milli < 0) ? -milli : milli;
    _USART_TxStringXY(USART1, 15, 3, "TMP117: OK            ");
    snprintf(buf, sizeof(buf), "Temp: %s%ld.%02ld C      ", (milli < 0) ? "-" : "", a / 1000, (a % 1000) / 10);
    _USART_TxStringXY(USART1, 15, 4, buf);
  }
  _USART_TxStringXY(USART1, 15, 5, names[state]);
}

int main(void) {
  MonitorState state = STATE_SAFE;
  int lastState = -1;               // never matches, so the first reading sets the LED
  long milli = 0;
  long minMilli = 999999;           // first good reading replaces both
  long maxMilli = -999999;
  int running = 0;                  // becomes 1 once the state is known
  int badReads = FAULT_LIMIT - 1;   // at power up one bad read is enough to show the fault
  int muted = 0;
  uint32_t lastRead = 0;

  //1 ms time base, everything below runs off this instead of blocking delays
  SysTick_Init(SystemCoreClock);

  //Port clocks for everything on the board
  _GPIO_ClockEnable(GPIOA);
  _GPIO_ClockEnable(GPIOB);

  //Usart displays on tera term through the USB to UART adapter on J3
  // PB6 = AF0 -> USART1_TX
  // PB7 = AF0 -> USART1_RX
  _USART_Init_USART1(SystemCoreClock,38400);
  GPIO_InitAlternateF(GPIOB, 6, 0);
  GPIO_InitAlternateF(GPIOB, 7, 0);
  _USART_ClearScreen(USART1);
  _USART_TxStringXY(USART1, 15, 1, "Portable Vaccine Temperature Monitor CMPE2750 Project");

  //TMP117 I2C config
  // PA11 = AF6 -> I2C2_SCL
  // PA12 = AF6 -> I2C2_SDA
  // 4.7k pull-ups to 3.3V on both lines
  GPIO_InitAlternateF(GPIOA, 11, 6);
  GPIO_InitAlternateF(GPIOA, 12, 6);

  GPIO_SetOpenDrain(GPIOA, 11);  // SCL open-drain
  GPIO_SetOpenDrain(GPIOA, 12);  // SDA open-drain

  // 100 kHz, assumes I2C2 clocked at 16 MHz (I2C2 runs off PCLK)
  I2C_Init(I2C2, I2C_Standard);

  //Status LEDs are outputs
  _GPIO_SetPinMode(GPIOA, LED_GREEN, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(GPIOA, LED_YELLOW, _GPIO_PinMode_Output);
  _GPIO_SetPinMode(GPIOA, LED_RED, _GPIO_PinMode_Output);

  //Buzzer pin is an output, start with it off
  _GPIO_PinClear(GPIOB, BUZZER_PIN);
  _GPIO_SetPinMode(GPIOB, BUZZER_PIN, _GPIO_PinMode_Output);

  //Mute button is an input with a pull-up
  _GPIO_SetPinMode(GPIOB, MUTE_PIN, _GPIO_PinMode_Input);
  GPIO_SetPull(GPIOB, MUTE_PIN, 1);

  //ST7735 SPI config
  // PB3 = AF0 -> SPI1_SCK
  // PB5 = AF0 -> SPI1_MOSI
  GPIO_InitAlternateF(GPIOB, 3, 0);
  GPIO_InitAlternateF(GPIOB, 5, 0);
  SPI_Init(SPI1, SPI_Div4);   // 16MHz / 4 = 4MHz
  LCD_Init();
  UI_Init();

  // display backlight, PA6 goes straight to the LED pin of the display (high = on)
  // turned on last so the screen appears already drawn
  _GPIO_SetPinMode(GPIOA, 6, _GPIO_PinMode_Output);
  _GPIO_PinSet(GPIOA, 6);

  //Startup test: each LED on in turn, then one beep
  LED_Show(LED_GREEN);  SysTick_DelayMs(300);
  LED_Show(LED_YELLOW); SysTick_DelayMs(300);
  LED_Show(LED_RED);    SysTick_DelayMs(300);
  Buzzer_Beep(200);

  lastRead = SysTick_Millis() - READ_MS;   // first reading right away

  //Infinite loop, nothing in here waits
  while (1)
  {
    uint32_t now = SysTick_Millis();

    //Read the sensor once a second
    if (now - lastRead >= READ_MS)
    {
      lastRead = now;
      if (TMP117_ReadMilli(&milli))
      {
        badReads = 0;
        state = GetState(milli);
        running = 1;
        if (milli < minMilli) minMilli = milli;
        if (milli > maxMilli) maxMilli = milli;
      }
      else if (badReads < FAULT_LIMIT && ++badReads == FAULT_LIMIT)
      {
        // never leave the green LED on when the temperature is unknown
        state = STATE_FAULT;
        running = 1;
      }

      if (running)
      {
        if ((int)state != lastState)
        {
          // green  = inside 2-8 C (safe)
          // yellow = within 1 C outside the range (warning)
          // red    = further out (alarm), or the sensor is not answering
          LED_Show((state == STATE_SAFE) ? LED_GREEN : (state == STATE_WARNING) ? LED_YELLOW : LED_RED);
          muted = 0;            // muting only lasts for the problem it was pressed for
          lastState = state;
        }
        Terminal_Update(state, milli);
        UI_Update(state, milli, minMilli, maxMilli, muted);
      }
    }

    //Mute button, only does something while the alarm is on
    int alarmOn = running && (state == STATE_ALARM || state == STATE_FAULT);
    if (Mute_Pressed(now) && alarmOn)
    {
      muted = !muted;
      UI_Update(state, milli, minMilli, maxMilli, muted);
    }

    //Alarm beeps, the pin follows the clock so nothing has to wait
    int beepNow = (now % BEEP_PERIOD_MS) < BEEP_ON_MS;
    _GPIO_SetPinOState(GPIOB, BUZZER_PIN, alarmOn && !muted && beepNow);
  }
}
/*************************** End of file ****************************/
