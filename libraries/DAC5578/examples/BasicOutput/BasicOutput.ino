// BasicOutput.ino
// Ramp all 8 DAC channels from 0V to VREF on a DACx578.
// Wiring: SDA -> KB2040 GPIO4 (default), SCL -> KB2040 GPIO5 (default)
//
// I2C address (Adafruit DAC7578 board, AD0 jumper on back):
//   0x4C = default (AD0 floating, no pads soldered)
//   0x48 = AD0 tied to GND (center pad to left)
//   0x4A = AD0 tied to VCC (center pad to right)

#include <Wire.h>
#include <DAC5578.h>

DAC5578 dac(0x4C, DAC7578_RES);  // Address 0x4C (Adafruit default), 12-bit

void setup() {
    Serial.begin(115200);
    Wire.begin();

    if (!dac.begin()) {
        Serial.println("DAC5578 not found on I2C bus!");
        while (1);
    }
    Serial.println("DAC5578 connected.");

    // Set all channels to midscale
    for (uint8_t ch = 0; ch < 8; ch++) {
        dac.writeAndUpdate((DACx578_Channel)ch, dac.getMaxValue() / 2);
    }
    Serial.println("All channels set to midscale.");
}

void loop() {
    // Ramp channel A from 0 to full scale
    for (uint16_t val = 0; val <= dac.getMaxValue(); val++) {
        dac.writeAndUpdate(DAC_CH_A, val);
        delay(10);
    }

    // Ramp channel A back down
    for (int32_t val = dac.getMaxValue(); val >= 0; val--) {
        dac.writeAndUpdate(DAC_CH_A, (uint16_t)val);
        delay(10);
    }
}
