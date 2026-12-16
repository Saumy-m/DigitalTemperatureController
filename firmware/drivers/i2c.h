/*
 * I2C1 master driver: PB6 = SCL, PB9 = SDA (AF4, open-drain), 100 kHz.
 * Polling, mutex-protected, with a timeout on every hardware wait.
 */
#ifndef I2C_H
#define I2C_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    I2C_OK = 0,
    I2C_ERR_TIMEOUT,
    I2C_ERR_NACK,
    I2C_ERR_BUS,
} i2c_status_t;

void i2c_init(void);

/* START, addr+W, data..., STOP */
i2c_status_t i2c_write(uint8_t addr7, const uint8_t *data, size_t len);

/* START, addr+W, wdata..., repeated START, addr+R, rdata..., STOP */
i2c_status_t i2c_write_read(uint8_t addr7, const uint8_t *wdata, size_t wlen,
                            uint8_t *rdata, size_t rlen);

i2c_status_t i2c_reg_write(uint8_t addr7, uint8_t reg, uint8_t value);
i2c_status_t i2c_reg_read(uint8_t addr7, uint8_t reg, uint8_t *data, size_t len);

const char *i2c_status_str(i2c_status_t s);
uint32_t    i2c_error_count(void);

#endif /* I2C_H */
