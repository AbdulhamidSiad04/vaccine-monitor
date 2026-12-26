// SysTick Library Header
//
// <1 ms time base>
//
// AUTHOR : Abdulhamid Siad
//
// Version History
// Created December 2026
//
// Notes:
// - utiDelay counts loops, so its length changes with the clock and compiler settings
//   SysTick counts real clock cycles, so this is accurate
// - Lets main check "has enough time passed?" instead of blocking in a delay
//
///////////////////////////////////////////////////////////////////////
#ifndef _SYSTICK_H
#define _SYSTICK_H
#include <stdint.h>

// start the 1 ms interrupt, clockHz = CPU clock (ex: SystemCoreClock)
void SysTick_Init(uint32_t clockHz);

// milliseconds since SysTick_Init
uint32_t SysTick_Millis(void);

// blocking delay in real milliseconds
void SysTick_DelayMs(uint32_t ms);

#endif
