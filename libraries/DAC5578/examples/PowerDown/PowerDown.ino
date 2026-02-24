// PowerDown.ino
// Demonstrate per-channel power-down modes on the DACx578.
//
// I2C address (Adafruit DAC7578 board): 0x4C default, 0x48 (AD0=GND), 0x4A (AD0=VCC)

#include <Wire.h>
#include <DAC5578.h>

DAC5578 dac(0x4C, DAC7578_RES);

void setup() {
    Serial.begin(115200);
    delay(2000);
    Wire.begin();

    if (!dac.begin()) {
        Serial.println("DAC5578 not found!");
        while (1);
    }

    // Set all channels to full scale first
    for (uint8_t ch = 0; ch < 8; ch++) {
        dac.writeAndUpdate((DACx578_Channel)ch, dac.getMaxValue());
    }
    Serial.println("All channels at full scale.");
    delay(2000);

    // Power down channels A-D with 1k to GND (output pulls to ~0V through 1k)
    // Channel mask: bits 0-3 = channels A-D = 0x0F
    dac.setPowerDown(DAC_PD_1K_GND, 0x0F);
    Serial.println("Channels A-D powered down (1k to GND).");
    delay(2000);

    // Power down channels E-H with high-impedance
    dac.setPowerDown(DAC_PD_HIZ, 0xF0);
    Serial.println("Channels E-H powered down (Hi-Z).");
    delay(2000);

    // Wake everything back up
    dac.setPowerDown(DAC_PD_NORMAL, 0xFF);
    Serial.println("All channels powered on.");
}

void loop() {}
