/* Bosch BMP180 pressure/temperature sensor on I2C, address 0x77. */
#ifndef BMP180_H
#define BMP180_H

#include <stdint.h>
#include "i2c.h"

typedef struct {
    int32_t temperature_c10;   /* 0.1 degC */
    int32_t pressure_pa;       /* Pa       */
} bmp180_reading_t;

/* Checks the chip ID and reads the calibration EEPROM. */
i2c_status_t bmp180_init(void);

/* Temperature + pressure conversion, about 13 ms (the task sleeps meanwhile). */
i2c_status_t bmp180_read(bmp180_reading_t *out);

#endif /* BMP180_H */
