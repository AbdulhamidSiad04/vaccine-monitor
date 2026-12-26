//Name : Abdulhamid Siad
//ui.h
//What the monitor shows on the ST7735 display
#ifndef _UI_H
#define _UI_H

typedef enum
{
  STATE_SAFE,       // 2 to 8 C
  STATE_WARNING,    // within 1 C outside the range
  STATE_ALARM,      // further out
  STATE_FAULT       // sensor not answering, the temperature is unknown
} MonitorState;

// draw the parts that never change, call once after LCD_Init
void UI_Init(void);

// update the screen, only redraws what changed so there is no flicker
// temperatures are in milli degrees C
void UI_Update(MonitorState state, long milli, long minMilli, long maxMilli, int muted);

#endif
