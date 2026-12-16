/*
 * MAX31855K thermocouple-to-digital converter on SPI (read-only).
 * 32-bit frame: D31..D18 thermocouple (0.25 degC), D16 fault,
 * D15..D4 internal temperature (0.0625 degC), D2 SCV, D1 SCG, D0 OC.
 */
#ifndef MAX31855_H
#define MAX31855_H

#include <stdint.h>

typedef enum {
    MAX31855_OK = 0,
    MAX31855_FAULT_OPEN,
    MAX31855_FAULT_SHORT_GND,
    MAX31855_FAULT_SHORT_VCC,
    MAX31855_FAULT_BUS,          /* all-0 / all-1 frame: chip not responding */
} max31855_status_t;

typedef struct {
    int32_t  thermocouple_c100;  /* 0.01 degC */
    int32_t  internal_c100;      /* 0.01 degC */
    uint32_t raw;
} max31855_reading_t;

void              max31855_init(void);
max31855_status_t max31855_read(max31855_reading_t *out);
const char       *max31855_status_str(max31855_status_t s);

#endif /* MAX31855_H */
