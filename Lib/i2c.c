//******************
// I2C Library
// Name : Abdulhamid Siad
// FILE: i2c.c
//
// - peripheral hard reset on init, so a wedged I2C from a previous run or a
//   debugger halt mid-transfer can't survive into the new run
// - I2C1 kernel clock actually set to HSI16, so
//   the I2C_Speed timing values stay correct after switching to the 64 MHz PLL
// - own address disabled
// - every wait has a timeout, no more infinite loops on a bad bus
// - every failure path cleans up (STOP, clear flags, flush TXDR, soft reset
//   if still wedged) so one bad transfer doesn't poison the next one
// - scan skips reserved addresses 0x00-0x07 and 0x78-0x7F
//
//  API : returns 1 = OK, 0 = failed
//

#include "i2c.h"
#include <stdio.h>

#define I2C_TIMEOUT 100000UL

//------------------------------------------------------------------------------
// local helpers
//------------------------------------------------------------------------------

// get the peripheral back to idle after any failure
static void I2C_Recover(I2C_TypeDef *i2c)
{
  uint32_t t = I2C_TIMEOUT;

  if (i2c->ISR & I2C_ISR_BUSY)
    i2c->CR2 |= I2C_CR2_STOP;                 // release a stretched SCL
  while ((i2c->ISR & I2C_ISR_BUSY) && --t)
    ;

  i2c->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF |
             I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  i2c->ISR |= I2C_ISR_TXE;                    // flush TXDR

  if (i2c->ISR & I2C_ISR_BUSY)                // still wedged: soft reset
  {
    i2c->CR1 &= ~I2C_CR1_PE;
    while (i2c->CR1 & I2C_CR1_PE)
      ;
    i2c->CR1 |= I2C_CR1_PE;
  }
}

// 1 = flag set, 0 = NACK / bus error / arbitration lost / timeout
static int I2C_WaitFlag(I2C_TypeDef *i2c, uint32_t flag)
{
  uint32_t t = I2C_TIMEOUT;
  while (!(i2c->ISR & flag))
  {
    if (i2c->ISR & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO))
      return 0;
    if (--t == 0)
      return 0;
  }
  return 1;
}

// wait for the bus to be free before starting, recover if it never frees
static int I2C_WaitIdle(I2C_TypeDef *i2c)
{
  uint32_t t = I2C_TIMEOUT;
  while (i2c->ISR & I2C_ISR_BUSY)
  {
    if (--t == 0)
    {
      I2C_Recover(i2c);
      return 0;
    }
  }
  i2c->ICR = I2C_ICR_STOPCF | I2C_ICR_NACKCF; // drop any stale flags
  return 1;
}

//------------------------------------------------------------------------------
void I2C_Init(I2C_TypeDef *i2c, I2C_Speed speed)
{
  if (i2c == I2C1)
  {
    RCC->APBENR1 |= RCC_APBENR1_I2C1EN;

    // hard reset so nothing from a previous run survives
    RCC->APBRSTR1 |= RCC_APBRSTR1_I2C1RST;
    RCC->APBRSTR1 &= ~RCC_APBRSTR1_I2C1RST;

    // I2C1 kernel clock = HSI16 (RM0444 5.4.21 RCC_CCIPR, I2C1SEL)
    // 00 = PCLK, 01 = SYSCLK, 10 = HSI16. The old code wrote 01 (SYSCLK).
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY))
      ;
    RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_I2C1SEL) | RCC_CCIPR_I2C1SEL_1;
  }
  else if (i2c == I2C2)
  {
    RCC->APBENR1 |= RCC_APBENR1_I2C2EN;
    RCC->APBRSTR1 |= RCC_APBRSTR1_I2C2RST;
    RCC->APBRSTR1 &= ~RCC_APBRSTR1_I2C2RST;
    // NOTE: I2C2 on the G031 has no clock mux, it always runs from PCLK.
    // The I2C_Speed values are only correct when PCLK = 16 MHz.
  }

  i2c->CR1 &= ~I2C_CR1_PE;     // disable to configure
  i2c->TIMINGR = speed;
  i2c->OAR1 = 0;               // master only, no own address
  i2c->CR2 = 0;                // 7-bit addressing, rest set per transfer
  i2c->CR1 |= I2C_CR1_PE;
}

//------------------------------------------------------------------------------
void I2C_Reset(I2C_TypeDef *i2c)
{
  i2c->CR1 &= ~I2C_CR1_PE;
}

//------------------------------------------------------------------------------
int I2C_IsBusy(I2C_TypeDef *i2c)
{
  return (i2c->ISR & I2C_ISR_BUSY);
}

//------------------------------------------------------------------------------
// probes 0x08 - 0x77 (0x00-0x07 and 0x78-0x7F are reserved addresses)
void I2C_ScanFirstAddr(I2C_TypeDef *i2c)
{
  for (uint8_t address = 0x08; address <= 0x77; address++)
  {
    if (!I2C_WaitIdle(i2c))
      continue;

    // address only, 0 bytes, AUTOEND sends STOP right after the ACK/NACK
    i2c->CR2 = ((uint32_t)address << 1) | I2C_CR2_AUTOEND | I2C_CR2_START;

    uint32_t t = I2C_TIMEOUT;
    while (!(i2c->ISR & I2C_ISR_STOPF) && --t)
      ;

    if (t && !(i2c->ISR & I2C_ISR_NACKF))
      printf("I2C Device found at address: 0x%02X\r\n", address);

    if (!t)
      I2C_Recover(i2c);
    else
      i2c->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;
  }
}

//------------------------------------------------------------------------------
int I2C_Transmit(I2C_TypeDef *i2c, uint8_t addr, uint8_t *pData, uint8_t size)
{
  if (!I2C_WaitIdle(i2c))
    return 0;

  i2c->CR2 = ((uint32_t)(addr & 0x7F) << 1) |
             ((uint32_t)size << I2C_CR2_NBYTES_Pos) |
             I2C_CR2_AUTOEND | I2C_CR2_START;

  for (int i = 0; i < size; i++)
  {
    if (!I2C_WaitFlag(i2c, I2C_ISR_TXIS))
      goto fail;
    i2c->TXDR = *pData++;
  }

  if (!I2C_WaitFlag(i2c, I2C_ISR_STOPF))
    goto fail;
  i2c->ICR = I2C_ICR_STOPCF;
  return 1;

fail:
  I2C_Recover(i2c);
  return 0;
}

//------------------------------------------------------------------------------
int I2C_Writereg(I2C_TypeDef *i2c, uint8_t addr, uint8_t reg, uint8_t *pData, uint8_t size)
{
  if (size > 254)              // NBYTES is 8 bits and we need size + 1
    return 0;
  if (!I2C_WaitIdle(i2c))
    return 0;

  i2c->CR2 = ((uint32_t)(addr & 0x7F) << 1) |
             ((uint32_t)(size + 1) << I2C_CR2_NBYTES_Pos) |
             I2C_CR2_AUTOEND | I2C_CR2_START;

  // register address first
  if (!I2C_WaitFlag(i2c, I2C_ISR_TXIS))
    goto fail;
  i2c->TXDR = reg;

  // then the data
  for (int i = 0; i < size; i++)
  {
    if (!I2C_WaitFlag(i2c, I2C_ISR_TXIS))
      goto fail;
    i2c->TXDR = *pData++;
  }

  if (!I2C_WaitFlag(i2c, I2C_ISR_STOPF))
    goto fail;
  i2c->ICR = I2C_ICR_STOPCF;
  return 1;

fail:
  I2C_Recover(i2c);
  return 0;
}

//------------------------------------------------------------------------------
int I2C_Readreg(I2C_TypeDef *i2c, uint8_t addr, uint8_t reg, uint8_t *pData, uint8_t size)
{
  if (size == 0)
    return 0;
  if (!I2C_WaitIdle(i2c))
    return 0;

  // --- PHASE 1: write register pointer, NO AUTOEND ---
  // after TC the master holds SCL LOW on purpose until phase 2 starts
  i2c->CR2 = ((uint32_t)(addr & 0x7F) << 1) |
             (1U << I2C_CR2_NBYTES_Pos) | I2C_CR2_START;

  if (!I2C_WaitFlag(i2c, I2C_ISR_TXIS))
    goto fail;
  i2c->TXDR = reg;

  if (!I2C_WaitFlag(i2c, I2C_ISR_TC))
    goto fail;

  // --- PHASE 2: repeated START, read, AUTOEND sends STOP ---
  i2c->CR2 = ((uint32_t)(addr & 0x7F) << 1) | I2C_CR2_RD_WRN |
             ((uint32_t)size << I2C_CR2_NBYTES_Pos) |
             I2C_CR2_AUTOEND | I2C_CR2_START;

  for (int i = 0; i < size; i++)
  {
    if (!I2C_WaitFlag(i2c, I2C_ISR_RXNE))
      goto fail;
    *pData++ = (uint8_t)i2c->RXDR;
  }

  if (!I2C_WaitFlag(i2c, I2C_ISR_STOPF))
    goto fail;
  i2c->ICR = I2C_ICR_STOPCF;
  return 1;

fail:
  I2C_Recover(i2c);
  return 0;
}