#ifndef DAC5578_H
#define DAC5578_H

#include <Arduino.h>
#include <Wire.h>

// DAC resolution variants
enum DACx578_Resolution {
    DAC5578_RES = 8,
    DAC6578_RES = 10,
    DAC7578_RES = 12
};

// DAC channels (A3:A0 access codes)
enum DACx578_Channel : uint8_t {
    DAC_CH_A = 0x00,
    DAC_CH_B = 0x01,
    DAC_CH_C = 0x02,
    DAC_CH_D = 0x03,
    DAC_CH_E = 0x04,
    DAC_CH_F = 0x05,
    DAC_CH_G = 0x06,
    DAC_CH_H = 0x07,
    DAC_CH_ALL = 0x0F
};

// Power-down modes (PD1:PD0)
enum DACx578_PowerDown : uint8_t {
    DAC_PD_NORMAL   = 0x00,  // Power on (normal operation)
    DAC_PD_1K_GND   = 0x01,  // Power down, VOUT through 1k to GND
    DAC_PD_100K_GND = 0x02,  // Power down, VOUT through 100k to GND
    DAC_PD_HIZ      = 0x03   // Power down, VOUT high-impedance
};

// Clear code modes (CL1:CL0)
enum DACx578_ClearMode : uint8_t {
    DAC_CLR_ZERO     = 0x00,  // CLR pin clears to zero scale
    DAC_CLR_MID      = 0x01,  // CLR pin clears to midscale
    DAC_CLR_FULL     = 0x02,  // CLR pin clears to full scale
    DAC_CLR_DISABLED = 0x03   // CLR pin disabled
};

// Software reset modes (DB15:DB14)
enum DACx578_ResetMode : uint8_t {
    DAC_RESET_DEFAULT  = 0x00,  // POR-equivalent reset
    DAC_RESET_HS_ON    = 0x40,  // Reset + enter high-speed mode
    DAC_RESET_HS_KEEP  = 0x80   // Reset + maintain high-speed mode state
};

// Default I2C address for Adafruit DAC7578 board (AD0 floating = no jumper soldered)
#define DAC5578_ADDR_DEFAULT 0x4C

class DAC5578 {
public:
    DAC5578(uint8_t address = DAC5578_ADDR_DEFAULT,
            DACx578_Resolution resolution = DAC5578_RES);

    bool begin(TwoWire &wirePort = Wire);

    // --- Output control ---

    // Write value to input register only (no output update)
    bool writeInputRegister(DACx578_Channel channel, uint16_t value);

    // Write value to input register and update that channel's output immediately
    bool writeAndUpdate(DACx578_Channel channel, uint16_t value);

    // Write value to input register and update ALL channel outputs (global LDAC)
    bool writeAndUpdateAll(DACx578_Channel channel, uint16_t value);

    // Trigger update of a channel's DAC register from its input register
    bool updateChannel(DACx578_Channel channel);

    // Convenience: set a channel output voltage as a fraction of VREF (0.0 - 1.0)
    bool setVoltage(DACx578_Channel channel, float fraction);

    // --- Power management ---

    // Power down selected channels with the given mode
    // channelMask: bit 0 = CH_A, bit 1 = CH_B, ... bit 7 = CH_H
    bool setPowerDown(DACx578_PowerDown mode, uint8_t channelMask);

    // Read current power-down state (returns raw 16-bit register)
    bool readPowerDown(uint16_t &value);

    // --- Clear code ---

    bool setClearMode(DACx578_ClearMode mode);
    bool readClearMode(DACx578_ClearMode &mode);

    // --- LDAC register ---

    // Set which channels ignore the hardware LDAC pin (update immediately on write)
    // channelMask: bit 0 = CH_A ... bit 7 = CH_H; 1 = ignore LDAC, 0 = obey LDAC
    bool setLDACMode(uint8_t channelMask);
    bool readLDACMode(uint8_t &channelMask);

    // --- Software reset ---

    bool reset(DACx578_ResetMode mode = DAC_RESET_DEFAULT);

    // --- Read-back ---

    bool readInputRegister(DACx578_Channel channel, uint16_t &value);
    bool readDACRegister(DACx578_Channel channel, uint16_t &value);

    // --- Utility ---

    uint8_t getResolution() const { return _resolution; }
    uint16_t getMaxValue() const { return (1 << _resolution) - 1; }

private:
    TwoWire *_wire;
    uint8_t  _address;
    uint8_t  _resolution;

    // Command codes (C3:C0)
    static const uint8_t CMD_WRITE_INPUT     = 0x00;
    static const uint8_t CMD_UPDATE_DAC      = 0x01;
    static const uint8_t CMD_WRITE_UPDATE_ALL = 0x02;
    static const uint8_t CMD_WRITE_UPDATE_CH = 0x03;
    static const uint8_t CMD_POWER_DOWN      = 0x04;
    static const uint8_t CMD_CLEAR_CODE      = 0x05;
    static const uint8_t CMD_LDAC            = 0x06;
    static const uint8_t CMD_RESET           = 0x07;

    uint8_t buildCA(uint8_t command, uint8_t access);
    uint16_t alignData(uint16_t value);
    bool writeRegister(uint8_t ca, uint16_t data);
    bool readRegister(uint8_t ca, uint16_t &data);
};

#endif
