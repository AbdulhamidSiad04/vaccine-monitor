// SPI Library Header
//
// <Serial Peripheral Interface Lib>
//
// AUTHOR : Abdulhamid Siad
//
// Version History
// Created September 2026, master mode, 8-bit, blocking transfers
//
// Notes:
// - Master mode only, CPOL = 0, CPHA = 0 (SPI mode 0), MSB first
// - Chip select is handled in software (GPIO), not by the SPI hardware
// - Pins are not set up here, set them to alternate function in main
//   ex: SPI1 on the G031: PB3 = SCK (AF0), PB5 = MOSI (AF0), PB4 = MISO (AF0)
//
///////////////////////////////////////////////////////////////////////

#ifndef _SPI_H
#define _SPI_H

#include "stm32g031xx.h"
#include <stdint.h>

// SPI clock = peripheral clock / divider (BR bits in SPI_CR1)
// ex: at 16MHz, SPI_Div2 = 8MHz, SPI_Div4 = 4MHz
typedef enum SPI_BaudDiv_Typedef__
{
  SPI_Div2   = 0x0 << SPI_CR1_BR_Pos,
  SPI_Div4   = 0x1 << SPI_CR1_BR_Pos,
  SPI_Div8   = 0x2 << SPI_CR1_BR_Pos,
  SPI_Div16  = 0x3 << SPI_CR1_BR_Pos,
  SPI_Div32  = 0x4 << SPI_CR1_BR_Pos,
  SPI_Div64  = 0x5 << SPI_CR1_BR_Pos,
  SPI_Div128 = 0x6 << SPI_CR1_BR_Pos,
  SPI_Div256 = 0x7 << SPI_CR1_BR_Pos
} SPI_BaudDiv;

// turn on the peripheral clock and set up the SPI as master, mode 0, 8-bit
void SPI_Init(SPI_TypeDef* spi, SPI_BaudDiv div);

// send one byte and return the byte that came back at the same time (blocking)
uint8_t SPI_TxRxByte(SPI_TypeDef* spi, uint8_t data);

// send a whole buffer, len bytes
// txBuf can be NULL : sends 0xFF dummy bytes (used for reading)
// rxBuf can be NULL : received bytes are thrown away (used for write only devices)
void SPI_TransmitReceive(SPI_TypeDef* spi, uint8_t* txBuf, uint8_t* rxBuf, uint32_t len);

// returns non zero while the SPI is still shifting data out
int SPI_IsBusy(SPI_TypeDef* spi);

#endif
