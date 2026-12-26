//Name : Abdulhamid Siad
//ui.c
//What the monitor shows on the ST7735 display (128x160)
//
//  y 0    title bar
//  y 30   temperature, big
//  y 76   scale from -2 to 12 C with a pointer at the current temperature
//  y 114  state banner (SAFE / WARNING / ALARM / SENSOR FAULT)
//  y 143  lowest and highest temperature since power on
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "st7735.h"
#include "font.h"

#define TEMP_Y       30
#define DOT_W        10     // the decimal point gets a narrow cell
#define POINTER_Y    72
#define SCALE_Y      80
#define SCALE_X      8
#define SCALE_LOW    -2     // C at the left end of the scale
#define SCALE_HIGH   12     // C at the right end
#define SCALE_PX     8      // pixels per degree
#define BANNER_Y     114
#define BANNER_H     22
#define MINMAX_Y     143

//Rounds milli degrees to tenths of a degree
static long ToTenths(long milli)
{
  return (milli >= 0) ? (milli + 50) / 100 : (milli - 50) / 100;
}

//x position on the scale for a whole degree
static int ScaleX(int degrees)
{
  return SCALE_X + (degrees - SCALE_LOW) * SCALE_PX;
}

//Writes tenths as text, ex: 45 -> "4.5", -3 -> "-0.3"
static void FormatTenths(char *buf, size_t size, long tenths)
{
  long a = (tenths < 0) ? -tenths : tenths;
  if (a >= 1000)
  {
    snprintf(buf, size, "%s%ld", (tenths < 0) ? "-" : "", a / 10);   // 100 C and up, no room for a decimal
  }
  else
  {
    snprintf(buf, size, "%s%ld.%ld", (tenths < 0) ? "-" : "", a / 10, a % 10);
  }
}

//Big temperature, centered. Pass NULL to show dashes
//clears only the space left and right of the number so it does not blink
static void DrawTemp(const char *pStr, uint16_t color)
{
  int w = 2 * FONT_SMALL_W;                 // room for the degree sign and C

  if (!pStr)
  {
    pStr = "--";
  }
  for (const char *p = pStr; *p; p++)
  {
    w += (*p == '.') ? DOT_W : FONT_BIG_W;
  }

  int x = (LCD_WIDTH - w) / 2;
  int right = x + w;
  LCD_FillRect(0, TEMP_Y, x, FONT_BIG_H, LCD_BLACK);

  for (const char *p = pStr; *p; p++)
  {
    if (*p == '.')
    {
      LCD_FillRect(x, TEMP_Y, DOT_W, 22, LCD_BLACK);
      LCD_FillRect(x, TEMP_Y + 22, 2, 6, LCD_BLACK);
      LCD_FillRect(x + 2, TEMP_Y + 22, 6, 6, color);
      LCD_FillRect(x + 8, TEMP_Y + 22, 2, 6, LCD_BLACK);
      LCD_FillRect(x, TEMP_Y + 28, DOT_W, 4, LCD_BLACK);
      x += DOT_W;
    }
    else
    {
      LCD_DrawBigGlyph(x, TEMP_Y, (*p == '-') ? FONT_BIG_MINUS : *p - '0', color, LCD_BLACK);
      x += FONT_BIG_W;
    }
  }

  LCD_DrawText(x, TEMP_Y, "\x7F" "C", LCD_WHITE, LCD_BLACK);          // \x7F = degree sign
  LCD_FillRect(x, TEMP_Y + FONT_SMALL_H, 2 * FONT_SMALL_W, FONT_BIG_H - FONT_SMALL_H, LCD_BLACK);
  LCD_FillRect(right, TEMP_Y, LCD_WIDTH - right, FONT_BIG_H, LCD_BLACK);
}

//Small triangle above the scale, stops at the ends when the temperature is off the scale
static void DrawPointer(int x)
{
  LCD_FillRect(0, POINTER_Y, LCD_WIDTH, 6, LCD_BLACK);
  if (x >= 0)
  {
    LCD_FillRect(x - 5, POINTER_Y, 11, 2, LCD_WHITE);
    LCD_FillRect(x - 3, POINTER_Y + 2, 7, 2, LCD_WHITE);
    LCD_FillRect(x - 1, POINTER_Y + 4, 3, 2, LCD_WHITE);
  }
}

static void DrawBanner(MonitorState state, int muted)
{
  const char *text = "SAFE";
  uint16_t back = LCD_GREEN;
  uint16_t color = LCD_BLACK;

  if (state == STATE_WARNING)
  {
    text = "WARNING";
    back = LCD_YELLOW;
  }
  else if (state == STATE_ALARM)
  {
    text = muted ? "ALARM (MUTED)" : "ALARM";
    back = LCD_RED;
    color = LCD_WHITE;
  }
  else if (state == STATE_FAULT)
  {
    text = muted ? "FAULT (MUTED)" : "SENSOR FAULT";
    back = LCD_RED;
    color = LCD_WHITE;
  }

  LCD_FillRect(4, BANNER_Y, LCD_WIDTH - 8, BANNER_H, back);
  LCD_DrawText((LCD_WIDTH - (int)strlen(text) * FONT_SMALL_W) / 2, BANNER_Y + 4, text, color, back);
}

void UI_Init(void)
{
  LCD_Fill(LCD_BLACK);

  LCD_FillRect(0, 0, LCD_WIDTH, 20, LCD_NAVY);
  LCD_DrawText(4, 3, "VACCINE MONITOR", LCD_WHITE, LCD_NAVY);

  // scale: red, yellow, green (2 to 8), yellow, red
  LCD_FillRect(ScaleX(SCALE_LOW), SCALE_Y, ScaleX(1) - ScaleX(SCALE_LOW), 10, LCD_RED);
  LCD_FillRect(ScaleX(1), SCALE_Y, SCALE_PX, 10, LCD_YELLOW);
  LCD_FillRect(ScaleX(2), SCALE_Y, ScaleX(8) - ScaleX(2), 10, LCD_GREEN);
  LCD_FillRect(ScaleX(8), SCALE_Y, SCALE_PX, 10, LCD_YELLOW);
  LCD_FillRect(ScaleX(9), SCALE_Y, ScaleX(SCALE_HIGH) - ScaleX(9), 10, LCD_RED);
  LCD_DrawText(ScaleX(2) - FONT_SMALL_W / 2, SCALE_Y + 12, "2", LCD_GRAY, LCD_BLACK);
  LCD_DrawText(ScaleX(8) - FONT_SMALL_W / 2, SCALE_Y + 12, "8", LCD_GRAY, LCD_BLACK);
}

void UI_Update(MonitorState state, long milli, long minMilli, long maxMilli, int muted)
{
  // what is on the screen right now, starts at values that never match
  static int  lastState = -1;
  static int  lastMuted = -1;
  static long lastTemp  = 999999;
  static long lastMin   = 999999;
  static long lastMax   = 999999;
  static int  lastX     = -2;

  static const uint16_t stateColor[] = {LCD_GREEN, LCD_YELLOW, LCD_RED, LCD_GRAY};
  char buf[12];
  char line[16];
  long tenths = ToTenths(milli);

  // temperature, its color follows the state
  if (tenths != lastTemp || (int)state != lastState)
  {
    FormatTenths(buf, sizeof(buf), tenths);
    DrawTemp((state == STATE_FAULT) ? NULL : buf, stateColor[state]);
    lastTemp = tenths;
  }

  // pointer
  int x = -1;                                // -1 = hidden
  if (state != STATE_FAULT)
  {
    long m = milli;
    if (m < SCALE_LOW * 1000L)  m = SCALE_LOW * 1000L;
    if (m > SCALE_HIGH * 1000L) m = SCALE_HIGH * 1000L;
    x = SCALE_X + (int)((m - SCALE_LOW * 1000L) * SCALE_PX / 1000);
  }
  if (x != lastX)
  {
    DrawPointer(x);
    lastX = x;
  }

  // banner
  if ((int)state != lastState || muted != lastMuted)
  {
    DrawBanner(state, muted);
    lastState = state;
    lastMuted = muted;
  }

  // lowest and highest, skipped until there has been a good reading
  if (minMilli <= maxMilli)
  {
    long lo = ToTenths(minMilli);
    long hi = ToTenths(maxMilli);
    if (lo != lastMin)
    {
      FormatTenths(buf, sizeof(buf), lo);
      snprintf(line, sizeof(line), "Lo%5s", buf);
      LCD_DrawText(4, MINMAX_Y, line, LCD_WHITE, LCD_BLACK);
      lastMin = lo;
    }
    if (hi != lastMax)
    {
      FormatTenths(buf, sizeof(buf), hi);
      snprintf(line, sizeof(line), "Hi%5s", buf);
      LCD_DrawText(LCD_WIDTH - 4 - 7 * FONT_SMALL_W, MINMAX_Y, line, LCD_WHITE, LCD_BLACK);
      lastMax = hi;
    }
  }
}
