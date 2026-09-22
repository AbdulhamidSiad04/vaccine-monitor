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
  
  //TMP117 I2C config
  // set PA10 as SDA and PA9 as SCL for I2C1 via datasheet
  // alternate function 6 is I2C1 on these pins accoring to the datasheet
  // PA10= AF6 -> I2C1_SDA
  // PB6 = AF6-> I2C1_SCL
  GPIO_InitAlternateF(GPIOA, 10, 6);
  GPIO_InitAlternateF(GPIOB, 6, 6);

  GPIO_SetOpenDrain(GPIOA, 10); // SCL open-drain
  GPIO_SetOpenDrain(GPIOB, 6); // SDA open-drain

  _GPIO_SetPinMode(GPIOA, 10, _GPIO_PinMode_Output);  // SCL
  _GPIO_SetPinMode(GPIOB, 6, _GPIO_PinMode_Output);   // SDA
  //Infinite loop
  while (1)
   {
    utiDelay(200);
    _GPIO_PinToggle(GPIOC,6);
   }
}

/*************************** End of file ****************************/
