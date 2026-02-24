/**
 * PioI2CHS - Arduino wrapper for pio-i2c-hs
 * I2C High-Speed (3.4 Mbps) on RP2040 using PIO
 *
 * Usage:
 *   PioI2CHS pioI2c;
 *   pioI2c.begin(4, 5, 255);  // SDA=GPIO4, SCL=GPIO5, pin_hs=255 (disabled)
 *   pioI2c.write(0x4C, buf, 3);
 */

#ifndef PIO_I2C_HS_ARDUINO_H
#define PIO_I2C_HS_ARDUINO_H

#include <Arduino.h>

class PioI2CHS {
public:
    PioI2CHS();
    bool begin(uint pin_sda, uint pin_scl, uint pin_hs = 255);
    int write(uint8_t addr, const uint8_t *data, size_t len);
    int read(uint8_t addr, uint8_t *data, size_t len);

private:
    bool _begun;
    PIO _pio;
    uint _sm;
    uint _pin_sda;
    uint _pin_scl;
    uint _pin_hs;
};

#endif
