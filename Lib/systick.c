// SysTick Library Implementation
//
// AUTHOR : Abdulhamid Siad
//
// < other details (history) are maintained in the header >
//
///////////////////////////////////////////////////////////////////////

#include "systick.h"
#include "stm32g031xx.h"

// volatile because the interrupt changes it behind main's back
static volatile uint32_t _millis = 0;

//------------------------------------------------------------------------------
//Runs every 1 ms, the name has to match the vector table
void SysTick_Handler(void)
{
  _millis++;
}

//------------------------------------------------------------------------------
void SysTick_Init(uint32_t clockHz)
{
  // ex: 16 MHz / 1000 = 16000 clock cycles per interrupt
  SysTick_Config(clockHz / 1000);
}

//------------------------------------------------------------------------------
uint32_t SysTick_Millis(void)
{
  return _millis;     // 32-bit read is a single instruction, no need to block interrupts
}

//------------------------------------------------------------------------------
void SysTick_DelayMs(uint32_t ms)
{
  uint32_t start = _millis;
  while (_millis - start < ms);   // unsigned subtraction still works when the counter wraps
}
