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
    delay(2000);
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
    uint16_t maxVal = dac.getMaxValue();
    Serial.print("Ramping CH_A up   0 -> "); Serial.println(maxVal);
    for (uint16_t val = 0; val <= maxVal; val++) {
        dac.writeAndUpdate(DAC_CH_A, val);
        delay(1);
    }
    Serial.println("  ramp up done.");

    Serial.print("Ramping CH_A down "); Serial.print(maxVal); Serial.println(" -> 0");
    for (int32_t val = maxVal; val >= 0; val--) {
        dac.writeAndUpdate(DAC_CH_A, (uint16_t)val);
        delay(1);
    }
    Serial.println("  ramp down done.");
}
