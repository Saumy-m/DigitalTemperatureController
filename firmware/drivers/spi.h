/*
 * SPI2 master driver: PB13 = SCK, PB14 = MISO, PB15 = MOSI (AF5).
 * Mode 0, MSB first, 8-bit frames, 4 MHz. Chip select is a GPIO per device.
 */
#ifndef SPI_H
#define SPI_H

#include <stddef.h>
#include <stdint.h>
#include "stm32f407_regs.h"

typedef struct {
    GPIO_TypeDef *cs_port;
    uint8_t       cs_pin;
} spi_device_t;

void spi_init(void);
void spi_device_init(const spi_device_t *dev);

/* Full-duplex transfer with CS held low. tx may be NULL (sends 0x00),
 * rx may be NULL (discards). */
void spi_transfer(const spi_device_t *dev, const uint8_t *tx, uint8_t *rx, size_t len);

#endif /* SPI_H */
