#include "DAC5578.h"

DAC5578::DAC5578(uint8_t address, DACx578_Resolution resolution)
    : _wire(nullptr), _address(address), _resolution(resolution) {}

bool DAC5578::begin(TwoWire &wirePort) {
    _wire = &wirePort;
    _wire->beginTransmission(_address);
    return (_wire->endTransmission() == 0);
}

// --- Output control ---

bool DAC5578::writeInputRegister(DACx578_Channel channel, uint16_t value) {
    uint8_t ca = buildCA(CMD_WRITE_INPUT, channel);
    return writeRegister(ca, alignData(value));
}

bool DAC5578::updateChannel(DACx578_Channel channel) {
    // CMD_UPDATE_DAC copies input register -> DAC register for the given channel.
    // Data bytes are don't-care for this command.
    uint8_t ca = buildCA(CMD_UPDATE_DAC, channel);
    return writeRegister(ca, 0x0000);
}

bool DAC5578::writeAndUpdateAll(DACx578_Channel channel, uint16_t value) {
    uint8_t ca = buildCA(CMD_WRITE_UPDATE_ALL, channel);
    return writeRegister(ca, alignData(value));
}

bool DAC5578::writeAndUpdate(DACx578_Channel channel, uint16_t value) {
    uint8_t ca = buildCA(CMD_WRITE_UPDATE_CH, channel);
    return writeRegister(ca, alignData(value));
}

bool DAC5578::setVoltage(DACx578_Channel channel, float fraction) {
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    uint16_t maxVal = getMaxValue();
    uint16_t raw = (uint16_t)(fraction * maxVal + 0.5f);
    return writeAndUpdate(channel, raw);
}

// --- Power management ---

bool DAC5578::setPowerDown(DACx578_PowerDown mode, uint8_t channelMask) {
    // MSDB layout: X | PD1 | PD0 | H | G | F | E | D
    // LSDB layout: C | B | A | X | X | X | X | X
    uint8_t msdb = ((uint8_t)mode << 5) & 0x60;  // PD1:PD0 at bits 6:5
    msdb |= (channelMask >> 3) & 0x1F;            // channels H(bit7)..D(bit3) -> bits 4:0
    uint8_t lsdb = (channelMask << 5) & 0xE0;     // channels C(bit2), B(bit1), A(bit0) -> bits 7:5

    uint16_t data = ((uint16_t)msdb << 8) | lsdb;
    uint8_t ca = buildCA(CMD_POWER_DOWN, 0x00);
    return writeRegister(ca, data);
}

bool DAC5578::readPowerDown(uint16_t &value) {
    uint8_t ca = buildCA(CMD_POWER_DOWN, 0x00);
    return readRegister(ca, value);
}

// --- Clear code ---

bool DAC5578::setClearMode(DACx578_ClearMode mode) {
    // CL1:CL0 at LSDB bits 1:0. All other bits don't care.
    uint16_t data = (uint8_t)mode & 0x03;
    uint8_t ca = buildCA(CMD_CLEAR_CODE, 0x00);
    return writeRegister(ca, data);
}

bool DAC5578::readClearMode(DACx578_ClearMode &mode) {
    uint16_t raw;
    uint8_t ca = buildCA(CMD_CLEAR_CODE, 0x00);
    if (!readRegister(ca, raw)) return false;
    mode = (DACx578_ClearMode)(raw & 0x03);
    return true;
}

// --- LDAC register ---

bool DAC5578::setLDACMode(uint8_t channelMask) {
    // MSDB: H | G | F | E | D | C | B | A  (bits 15:8)
    // LSDB: don't care
    uint16_t data = (uint16_t)channelMask << 8;
    uint8_t ca = buildCA(CMD_LDAC, 0x00);
    return writeRegister(ca, data);
}

bool DAC5578::readLDACMode(uint8_t &channelMask) {
    uint16_t raw;
    uint8_t ca = buildCA(CMD_LDAC, 0x00);
    if (!readRegister(ca, raw)) return false;
    channelMask = (uint8_t)(raw >> 8);
    return true;
}

// --- Software reset ---

bool DAC5578::reset(DACx578_ResetMode mode) {
    // Reset mode in DB15:DB14 (MSDB bits 7:6)
    uint16_t data = (uint16_t)mode << 8;
    uint8_t ca = buildCA(CMD_RESET, 0x00);
    return writeRegister(ca, data);
}

// --- Read-back ---

bool DAC5578::readInputRegister(DACx578_Channel channel, uint16_t &value) {
    uint8_t ca = buildCA(CMD_WRITE_INPUT, channel);
    if (!readRegister(ca, value)) return false;
    // Right-shift to undo left-alignment
    value >>= (16 - _resolution);
    return true;
}

bool DAC5578::readDACRegister(DACx578_Channel channel, uint16_t &value) {
    uint8_t ca = buildCA(CMD_UPDATE_DAC, channel);
    if (!readRegister(ca, value)) return false;
    value >>= (16 - _resolution);
    return true;
}

// --- Private helpers ---

uint8_t DAC5578::buildCA(uint8_t command, uint8_t access) {
    return ((command & 0x0F) << 4) | (access & 0x0F);
}

uint16_t DAC5578::alignData(uint16_t value) {
    // Clamp to max resolution
    uint16_t maxVal = getMaxValue();
    if (value > maxVal) value = maxVal;
    // Left-align into 16-bit frame
    return value << (16 - _resolution);
}

bool DAC5578::writeRegister(uint8_t ca, uint16_t data) {
    uint8_t msdb = (uint8_t)(data >> 8);
    uint8_t lsdb = (uint8_t)(data & 0xFF);

    _wire->beginTransmission(_address);
    _wire->write(ca);
    _wire->write(msdb);
    _wire->write(lsdb);
    return (_wire->endTransmission() == 0);
}

bool DAC5578::readRegister(uint8_t ca, uint16_t &data) {
    // Phase 1: Write the CA byte to set the register pointer
    _wire->beginTransmission(_address);
    _wire->write(ca);
    if (_wire->endTransmission(false) != 0) return false;  // Repeated START

    // Phase 2: Read 2 bytes back
    if (_wire->requestFrom(_address, (uint8_t)2) != 2) return false;

    uint8_t msdb = _wire->read();
    uint8_t lsdb = _wire->read();
    data = ((uint16_t)msdb << 8) | lsdb;
    return true;
}
