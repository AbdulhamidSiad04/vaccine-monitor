// SPI Library Implementation
//
// AUTHOR : Abdulhamid Siad
//
// Master mode, 8-bit frames, SPI mode 0 (CPOL = 0, CPHA = 0), MSB first
// Chip select is software controlled (SSM = 1, SSI = 1) so the device
// driver (ex: ST7735) toggles its own CS pin with GPIO
//
// < other details (history) are maintained in the header >
//
///////////////////////////////////////////////////////////////////////

#include "spi.h"

//------------------------------------------------------------------------------
void SPI_Init(SPI_TypeDef* spi, SPI_BaudDiv div)
{
  // Turn on the peripheral clock for the SPI being used (RM 5.4.15 / 5.4.16)
  // SPI1 is on APB2 enable register, SPI2 is on APB1 enable register
  if (spi == SPI1)
  {
    RCC->APBENR2 |= RCC_APBENR2_SPI1EN;
  }
  else if (spi == SPI2)
  {
    RCC->APBENR1 |= RCC_APBENR1_SPI2EN;
  }

  // SPI has to be disabled while changing the settings
  spi->CR1 &= ~SPI_CR1_SPE;

  // CR1:
  // MSTR     : master mode
  // SSM, SSI : software slave management, SSI held high so the SPI
  //            doesn't think another master pulled NSS low (mode fault)
  // BR       : clock divider from the enum
  // CPOL = 0, CPHA = 0, MSB first, full duplex are all 0 so just leave them cleared
  spi->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | div;

  // CR2:
  // DS    : data size 8-bit (0111)
  // FRXTH : RXNE sets when 8 bits are in the RX FIFO instead of 16,
  //         needed for 8-bit frames or RXNE never shows up after one byte
  spi->CR2 = (0x7 << SPI_CR2_DS_Pos) | SPI_CR2_FRXTH;

  // Turn on the SPI (must be done after the settings)
  spi->CR1 |= SPI_CR1_SPE;
}

//------------------------------------------------------------------------------
uint8_t SPI_TxRxByte(SPI_TypeDef* spi, uint8_t data)
{
  // Wait for room in the TX FIFO
  while (!(spi->SR & SPI_SR_TXE));

  // Write only 8 bits to DR
  // if DR is written as 16-bit the SPI sends 2 bytes out because of the FIFO
  *(volatile uint8_t*)&spi->DR = data;

  // SPI is full duplex, every byte out clocks a byte in
  // waiting for RXNE also means the byte is fully sent
  while (!(spi->SR & SPI_SR_RXNE));

  // Read 8 bits back, this also keeps the RX FIFO from overflowing
  return *(volatile uint8_t*)&spi->DR;
}

//------------------------------------------------------------------------------
void SPI_TransmitReceive(SPI_TypeDef* spi, uint8_t* txBuf, uint8_t* rxBuf, uint32_t len)
{
  uint8_t out;
  uint8_t in;

  for (uint32_t i = 0; i < len; i++)
  {
    // nothing to send means we are only reading, clock out dummy bytes
    if (txBuf)
    {
      out = txBuf[i];
    }
    else
    {
      out = 0xFF;
    }

    in = SPI_TxRxByte(spi, out);

    // only save what came back if there is somewhere to put it
    if (rxBuf)
    {
      rxBuf[i] = in;
    }
  }

  // make sure the last byte is completely out before the caller raises CS
  while (SPI_IsBusy(spi));
}

//------------------------------------------------------------------------------
int SPI_IsBusy(SPI_TypeDef* spi)
{
  return (spi->SR & SPI_SR_BSY);
}
