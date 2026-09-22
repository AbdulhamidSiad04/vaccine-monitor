#include "stdint.h"
#include <stdio.h>
#include "stm32g031xx.h"
#include "gpio.h"
#include "usart.h"


/*********************************************************************
*
*       main()
*
*  Function description
*   Application entry point.
*/
int main(void) {
  //One time init
  
  //Blink leds
  //Enable power interface clock (RM 5.4.15)
  _GPIO_ClockEnable(GPIOC);
  //Code to configure GPIOC pin 6 = PC6
  _GPIO_SetPinMode(GPIOC,6,_GPIO_PinMode_Output);
  
  //Usart displays on tera term will later use to display the temp of the tmp117
  _USART_Init_USART2(SystemCoreClock,38400);
  _USART_ClearScreen(USART2);
  _USART_TxStringXY(USART2, 15, 1, "Portable Vaccine Temperature Monitor CMPE2750 Project");
  
  //Infinite loop
  while (1)
   {
    utiDelay(200);
    _GPIO_PinToggle(GPIOC,6);
   }
}

/*************************** End of file ****************************/
