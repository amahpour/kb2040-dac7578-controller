#include "DAC5578HS.h"

static const uint8_t CMD_WRITE_UPDATE_CH = 0x03;

DAC5578HS::DAC5578HS(uint8_t address, DACx578_Resolution resolution)
    : _address(address), _resolution(resolution), _begun(false) {}

uint8_t DAC5578HS::buildCA(uint8_t command, uint8_t access) {
    return ((command & 0x0F) << 4) | (access & 0x0F);
}

uint16_t DAC5578HS::alignData(uint16_t value) {
    uint16_t maxVal = getMaxValue();
    if (value > maxVal) value = maxVal;
    return value << (16 - _resolution);
}

bool DAC5578HS::writeRegister(uint8_t ca, uint16_t data) {
    uint8_t buf[3] = { ca, (uint8_t)(data >> 8), (uint8_t)(data & 0xFF) };
    return _pio.write(_address, buf, 3) == 0;
}

bool DAC5578HS::begin(uint pin_sda, uint pin_scl, uint pin_hs) {
    Wire.begin();
    Wire.setClock(400000);

    // Probe and put DAC in high-speed mode (must use Wire at 400 kHz)
    Wire.beginTransmission(_address);
    if (Wire.endTransmission() != 0) return false;

    uint8_t resetBuf[3] = { 0x70, DAC_RESET_HS_ON, 0x00 };  // CMD_RESET, HS_ON
    Wire.beginTransmission(_address);
    Wire.write(resetBuf, 3);
    if (Wire.endTransmission() != 0) return false;

    Wire.end();  // Release I2C pins before PIO takes over
    delay(1);    // Let bus settle

    if (!_pio.begin(pin_sda, pin_scl, pin_hs)) return false;
    _begun = true;
    return true;
}

bool DAC5578HS::writeAndUpdate(DACx578_Channel channel, uint16_t value) {
    if (!_begun) return false;
    uint8_t ca = buildCA(CMD_WRITE_UPDATE_CH, channel & 0x0F);
    return writeRegister(ca, alignData(value));
}

bool DAC5578HS::writeStream(DACx578_Channel channel, const uint16_t *values, uint8_t count) {
    if (!_begun || count == 0 || count > 128) return false;

    uint8_t buf[1 + 128 * 2];
    buf[0] = buildCA(CMD_WRITE_UPDATE_CH, channel & 0x0F);
    for (uint8_t i = 0; i < count; i++) {
        uint16_t aligned = alignData(values[i]);
        buf[1 + i * 2]     = (uint8_t)(aligned >> 8);
        buf[1 + i * 2 + 1] = (uint8_t)(aligned & 0xFF);
    }
    return _pio.write(_address, buf, 1 + count * 2) == 0;
}

size_t DAC5578HS::buildStreamBuffer(uint8_t *buf, size_t bufSize,
                                     DACx578_Channel channel,
                                     const uint16_t *values, uint16_t count,
                                     uint16_t repeats) {
    size_t needed = 1 + (size_t)count * repeats * 2;
    if (!buf || bufSize < needed || count == 0 || repeats == 0) return 0;

    buf[0] = buildCA(CMD_WRITE_UPDATE_CH, channel & 0x0F);
    size_t pos = 1;
    for (uint16_t r = 0; r < repeats; r++) {
        for (uint16_t i = 0; i < count; i++) {
            uint16_t aligned = alignData(values[i]);
            buf[pos++] = (uint8_t)(aligned >> 8);
            buf[pos++] = (uint8_t)(aligned & 0xFF);
        }
    }
    return pos;
}

bool DAC5578HS::sendPrebuilt(const uint8_t *buf, size_t len) {
    if (!_begun || !buf || len == 0) return false;
    return _pio.write(_address, buf, len) == 0;
}
