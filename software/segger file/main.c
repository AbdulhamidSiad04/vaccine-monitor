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
  

  
  //Infinite loop
  while (1)
   {
    utiDelay(200);
    _GPIO_PinToggle(GPIOC,6);
   }
}

/*************************** End of file ****************************/
