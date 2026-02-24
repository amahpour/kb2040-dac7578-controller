/**
 * DAC5578HS - High-speed (3.4 MHz PIO I2C) variant for DAC7578
 * Use for maximum update rate. Requires DAC in HS mode via reset(DAC_RESET_HS_ON).
 */
#ifndef DAC5578_HS_H
#define DAC5578_HS_H

#include <Arduino.h>
#include <Wire.h>
#include "DAC5578.h"
#include "PioI2CHS.h"

class DAC5578HS {
public:
    DAC5578HS(uint8_t address = DAC5578_ADDR_DEFAULT,
              DACx578_Resolution resolution = DAC7578_RES);

    bool begin(uint pin_sda = 12, uint pin_scl = 13, uint pin_hs = 255);
    bool writeAndUpdate(DACx578_Channel channel, uint16_t value);

    // Stream N values to one channel in a single I2C transaction.
    // The DAC updates its output after each value pair, so this is
    // much faster than N individual writeAndUpdate calls.
    bool writeStream(DACx578_Channel channel, const uint16_t *values, uint8_t count);

    // Pre-build an I2C payload for a waveform table. Call once in setup(),
    // then use sendPrebuilt() in loop() for zero-copy streaming.
    // Returns the number of bytes written to buf, or 0 on error.
    // buf must be at least (1 + count * repeats * 2) bytes.
    size_t buildStreamBuffer(uint8_t *buf, size_t bufSize,
                             DACx578_Channel channel,
                             const uint16_t *values, uint16_t count,
                             uint16_t repeats);

    // Send a pre-built buffer (from buildStreamBuffer) in one I2C transaction.
    bool sendPrebuilt(const uint8_t *buf, size_t len);

    uint16_t getMaxValue() const { return (1 << _resolution) - 1; }
    uint8_t getResolution() const { return _resolution; }

private:
    uint8_t _address;
    uint8_t _resolution;
    PioI2CHS _pio;
    bool _begun;

    uint8_t buildCA(uint8_t command, uint8_t access);
    uint16_t alignData(uint16_t value);
    bool writeRegister(uint8_t ca, uint16_t data);
};

#endif
