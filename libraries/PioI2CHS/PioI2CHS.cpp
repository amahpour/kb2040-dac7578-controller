/**
 * PioI2CHS - Arduino wrapper for pio-i2c-hs
 */
#include "PioI2CHS.h"
#include "pio_i2c.h"
#include "hardware/pio.h"

PioI2CHS::PioI2CHS() : _begun(false), _pio(pio0), _sm(0), _pin_sda(4), _pin_scl(5), _pin_hs(255) {}

bool PioI2CHS::begin(uint pin_sda, uint pin_scl, uint pin_hs) {
    if (pin_scl != pin_sda + 1) return false;
    _pin_sda = pin_sda;
    _pin_scl = pin_scl;
    _pin_hs = pin_hs;

    uint offset = pio_add_program(_pio, &i2c_program);
    i2c_program_init(_pio, _sm, offset, _pin_sda, _pin_scl, _pin_hs);
    _begun = true;
    return true;
}

int PioI2CHS::write(uint8_t addr, const uint8_t *data, size_t len) {
    if (!_begun) return -1;
    return pio_i2c_write_blocking(_pio, _sm, _pin_hs, addr, (uint8_t *)data, len);
}

int PioI2CHS::read(uint8_t addr, uint8_t *data, size_t len) {
    if (!_begun) return -1;
    return pio_i2c_read_blocking(_pio, _sm, _pin_hs, addr, data, len);
}
