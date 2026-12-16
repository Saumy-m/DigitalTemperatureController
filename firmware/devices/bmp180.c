/* BMP180 driver. Register map and compensation from BST-BMP180-DS000. */
#include "bmp180.h"

#include "FreeRTOS.h"
#include "task.h"

#define BMP180_ADDR          0x77
#define REG_CALIB_START      0xAA
#define REG_CHIP_ID          0xD0
#define REG_CTRL_MEAS        0xF4
#define REG_OUT_MSB          0xF6
#define CHIP_ID_VALUE        0x55
#define CMD_TEMPERATURE      0x2E
#define CMD_PRESSURE         0x34

#define OSS                  1      /* oversampling: 2 samples, max 7.5 ms */
#define PRESSURE_WAIT_MS     8
#define TEMPERATURE_WAIT_MS  5

static struct {
    int16_t  ac1, ac2, ac3;
    uint16_t ac4, ac5, ac6;
    int16_t  b1, b2, mb, mc, md;
} cal;

static int16_t  be_s16(const uint8_t *p) { return (int16_t)((p[0] << 8) | p[1]); }
static uint16_t be_u16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

i2c_status_t bmp180_init(void)
{
    uint8_t id = 0;
    i2c_status_t st = i2c_reg_read(BMP180_ADDR, REG_CHIP_ID, &id, 1);
    if (st != I2C_OK) {
        return st;
    }
    if (id != CHIP_ID_VALUE) {
        return I2C_ERR_NACK;
    }

    uint8_t raw[22];
    st = i2c_reg_read(BMP180_ADDR, REG_CALIB_START, raw, sizeof raw);
    if (st != I2C_OK) {
        return st;
    }
    cal.ac1 = be_s16(&raw[0]);
    cal.ac2 = be_s16(&raw[2]);
    cal.ac3 = be_s16(&raw[4]);
    cal.ac4 = be_u16(&raw[6]);
    cal.ac5 = be_u16(&raw[8]);
    cal.ac6 = be_u16(&raw[10]);
    cal.b1  = be_s16(&raw[12]);
    cal.b2  = be_s16(&raw[14]);
    cal.mb  = be_s16(&raw[16]);
    cal.mc  = be_s16(&raw[18]);
    cal.md  = be_s16(&raw[20]);
    return I2C_OK;
}

i2c_status_t bmp180_read(bmp180_reading_t *out)
{
    uint8_t buf[3];
    i2c_status_t st;

    /* Uncompensated temperature (UT) */
    st = i2c_reg_write(BMP180_ADDR, REG_CTRL_MEAS, CMD_TEMPERATURE);
    if (st != I2C_OK) return st;
    vTaskDelay(pdMS_TO_TICKS(TEMPERATURE_WAIT_MS));
    st = i2c_reg_read(BMP180_ADDR, REG_OUT_MSB, buf, 2);
    if (st != I2C_OK) return st;
    int32_t ut = (buf[0] << 8) | buf[1];

    /* Uncompensated pressure (UP) */
    st = i2c_reg_write(BMP180_ADDR, REG_CTRL_MEAS, CMD_PRESSURE | (OSS << 6));
    if (st != I2C_OK) return st;
    vTaskDelay(pdMS_TO_TICKS(PRESSURE_WAIT_MS));
    st = i2c_reg_read(BMP180_ADDR, REG_OUT_MSB, buf, 3);
    if (st != I2C_OK) return st;
    int32_t up = ((buf[0] << 16) | (buf[1] << 8) | buf[2]) >> (8 - OSS);

    /* Datasheet section 3.5: integer compensation */
    int32_t x1 = ((ut - cal.ac6) * cal.ac5) >> 15;
    int32_t x2 = ((int32_t)cal.mc * 2048) / (x1 + cal.md);
    int32_t b5 = x1 + x2;
    out->temperature_c10 = (b5 + 8) >> 4;

    int32_t  b6 = b5 - 4000;
    x1 = (cal.b2 * ((b6 * b6) >> 12)) >> 11;
    x2 = (cal.ac2 * b6) >> 11;
    int32_t  x3 = x1 + x2;
    int32_t  b3 = ((((int32_t)cal.ac1 * 4 + x3) << OSS) + 2) >> 2;
    x1 = (cal.ac3 * b6) >> 13;
    x2 = (cal.b1 * ((b6 * b6) >> 12)) >> 16;
    x3 = ((x1 + x2) + 2) >> 2;
    uint32_t b4 = (cal.ac4 * (uint32_t)(x3 + 32768)) >> 15;
    uint32_t b7 = ((uint32_t)up - (uint32_t)b3) * (uint32_t)(50000 >> OSS);
    int32_t  p  = (b7 < 0x80000000UL) ? (int32_t)((b7 * 2) / b4)
                                      : (int32_t)((b7 / b4) * 2);
    x1 = (p >> 8) * (p >> 8);
    x1 = (x1 * 3038) >> 16;
    x2 = (-7357 * p) >> 16;
    out->pressure_pa = p + ((x1 + x2 + 3791) >> 4);

    return I2C_OK;
}
