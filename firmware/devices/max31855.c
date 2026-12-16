#include "max31855.h"
#include "spi.h"
#include "app_config.h"

static const spi_device_t s_dev = {
    .cs_port = MAX31855_CS_PORT,
    .cs_pin  = MAX31855_CS_PIN,
};

void max31855_init(void)
{
    spi_device_init(&s_dev);
}

static int32_t sign_extend(uint32_t v, unsigned bits)
{
    uint32_t m = 1UL << (bits - 1U);
    v &= (1UL << bits) - 1UL;
    return (int32_t)((v ^ m) - m);
}

max31855_status_t max31855_read(max31855_reading_t *out)
{
    uint8_t rx[4];
    spi_transfer(&s_dev, NULL, rx, sizeof rx);

    uint32_t raw = ((uint32_t)rx[0] << 24) | ((uint32_t)rx[1] << 16)
                 | ((uint32_t)rx[2] << 8)  |  (uint32_t)rx[3];
    out->raw = raw;

    /* Reserved bits D17 and D3 always read 0 on a real chip. */
    if (raw == 0xFFFFFFFFUL || raw == 0UL || (raw & ((1UL << 17) | (1UL << 3)))) {
        return MAX31855_FAULT_BUS;
    }

    out->internal_c100 = sign_extend(raw >> 4, 12) * 625 / 100;

    if (raw & (1UL << 16)) {
        if (raw & (1UL << 0)) return MAX31855_FAULT_OPEN;
        if (raw & (1UL << 1)) return MAX31855_FAULT_SHORT_GND;
        return MAX31855_FAULT_SHORT_VCC;
    }

    out->thermocouple_c100 = sign_extend(raw >> 18, 14) * 25;
    return MAX31855_OK;
}

const char *max31855_status_str(max31855_status_t s)
{
    switch (s) {
    case MAX31855_OK:              return "ok";
    case MAX31855_FAULT_OPEN:      return "thermocouple open";
    case MAX31855_FAULT_SHORT_GND: return "short to GND";
    case MAX31855_FAULT_SHORT_VCC: return "short to VCC";
    case MAX31855_FAULT_BUS:       return "no response";
    default:                       return "?";
    }
}
