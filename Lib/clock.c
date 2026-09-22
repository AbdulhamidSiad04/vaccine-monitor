#include "gpio.h"
#include "usart.h"
#include "clock.h"
#include "stm32g031xx.h"
#include <stdio.h>
//change latency range and m n r nums to change to diffrnet clock
void _CLOCK_PLL_To_64(void)
{
  GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  /*Adjust flash latency*/
  FLASH->ACR &= ~FLASH_ACR_LATENCY;  // Clear flash latency bits
  FLASH->ACR |= FLASH_ACR_LATENCY_2; /*Add 2 wait state depending on the MHZ amount */
  /*Enable instruction prefetch*/
  FLASH->ACR |= FLASH_ACR_PRFTEN; // Enable prefetch

  // Disable PLL (PLLON in RCC->CR)
  RCC->CR &= ~RCC_CR_PLLON;
  // Wait until Pll is fully stopped (PLLRDY in RCC->CR)
  while (RCC->CR & RCC_CR_PLLRDY);
  // Write pllRange (N, M, R) and select HSI in RCC->PLLCFGR
  // Wil first clear old PLL settings
  // First clear is Rbit,then Nbits,Then Mbits
  // Then we set the new values for 64 R = 2 N = 8 M and pll source bits
  RCC->PLLCFGR = (2-1)<<RCC_PLLCFGR_PLLR_Pos | 16<<RCC_PLLCFGR_PLLN_Pos | (2-1)<<RCC_PLLCFGR_PLLM_Pos |  RCC_PLLCFGR_PLLSRC_HSI | RCC_PLLCFGR_PLLREN; //Set to 64MHZ
  RCC->CR |= RCC_CR_PLLON;
  // Wait until PLL is locked (PLLRDY in RCC->CR)
  while (!(RCC->CR & RCC_CR_PLLRDY));
  // Enable PLL peripheral and PLLR outputs (PLLPEN and PLLREN in RCC->PLLCFGR)
  RCC->PLLCFGR |= RCC_PLLCFGR_PLLPEN | RCC_PLLCFGR_PLLREN;
  // Set Pll as System Clock (SW_PLL in RCC->CFGR)
  RCC->CFGR |= RCC_CFGR_SW_1;

  // Enable MCO line as discussed in class to verify clock speed
  RCC->CFGR &= ~RCC_CFGR_MCOSEL; // Clear MCO source
  RCC->CFGR |= 1 << 24;          // Select SYSCLK as MCO source
  // RCC->CFGR |= RCC_CFGR_MCOSEL_0; //this will also work as previous line
  RCC->CFGR &= ~RCC_CFGR_MCOPRE;  // clear mco prescale
  RCC->CFGR |= RCC_CFGR_MCOPRE_1; // divide by 4
  // Remember to add these to lines to slow down the flash access and enable intruction prefetch:
}

void _CLOCK_PLL_To_42(void)
{
  GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;  /*Clear speed settings*/
  GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1; /*Set to high speed*/
  /*Adjust flash latency*/
  FLASH->ACR &= ~FLASH_ACR_LATENCY;  // Clear flash latency bits
  FLASH->ACR |= FLASH_ACR_LATENCY_1; /*Add 2 wait state depending on the MHZ amount */
  FLASH->ACR |= FLASH_ACR_PRFTEN; 
  RCC->CR &= ~RCC_CR_PLLON;
  while (RCC->CR & RCC_CR_PLLRDY);
  RCC->PLLCFGR = (4-1)<<RCC_PLLCFGR_PLLR_Pos | 21<<RCC_PLLCFGR_PLLN_Pos | (2-1)<<RCC_PLLCFGR_PLLM_Pos |  RCC_PLLCFGR_PLLSRC_HSI | RCC_PLLCFGR_PLLREN; //Set to 64MHZ
  RCC->CR |= RCC_CR_PLLON;
  // Wait until PLL is locked (PLLRDY in RCC->CR)
  while (!(RCC->CR & RCC_CR_PLLRDY));
  // Enable PLL peripheral and PLLR outputs (PLLPEN and PLLREN in RCC->PLLCFGR)
  RCC->PLLCFGR |= RCC_PLLCFGR_PLLPEN | RCC_PLLCFGR_PLLREN;
  // Set Pll as System Clock (SW_PLL in RCC->CFGR)
RCC->CFGR &= ~RCC_CFGR_SW;
RCC->CFGR |= RCC_CFGR_SW_1;
  // Enable MCO line as discussed in class to verify clock speed
  RCC->CFGR &= ~RCC_CFGR_MCOSEL; // Clear MCO source
  RCC->CFGR |= 1 << 24;          // Select SYSCLK as MCO source
  // RCC->CFGR |= RCC_CFGR_MCOSEL_0; //this will also work as previous line
  RCC->CFGR &= ~RCC_CFGR_MCOPRE;  // clear mco prescale
  RCC->CFGR |= RCC_CFGR_MCOPRE_1; // divide by 4
}
void Clock_MCO_LSI_div64(void){
  //  Turn on LSI
    RCC->CSR |= RCC_CSR_LSION;
    while (!(RCC->CSR & RCC_CSR_LSIRDY)) { }   // wait for LSI ready
    // Configure MCO: source = LSI, prescale = /64
    RCC->CFGR &= ~(RCC_CFGR_MCOSEL | RCC_CFGR_MCOPRE);  // clear source + prescaler
    // MCO source = LSI  
    RCC->CFGR |= (RCC_CFGR_MCOSEL_2 | RCC_CFGR_MCOSEL_0);
    // MCO prescaler = /64 
    RCC->CFGR |= (RCC_CFGR_MCOPRE_2 | RCC_CFGR_MCOPRE_1);
}