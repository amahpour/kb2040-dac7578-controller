// SyncUpdate.ino
// Load multiple channels with different values, then update them simultaneously.
// This uses the LDAC mechanism: write to input registers first, then trigger
// a global update so all channels change at the same instant.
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

    // Ensure all channels obey the software LDAC (no channels bypass it)
    dac.setLDACMode(0x00);

    // Stage values into input registers WITHOUT updating outputs
    dac.writeInputRegister(DAC_CH_A, 0);                        // 0V
    dac.writeInputRegister(DAC_CH_B, dac.getMaxValue() / 4);    // 25% VREF
    dac.writeInputRegister(DAC_CH_C, dac.getMaxValue() / 2);    // 50% VREF
    dac.writeInputRegister(DAC_CH_D, dac.getMaxValue() * 3 / 4);// 75% VREF
    dac.writeInputRegister(DAC_CH_E, dac.getMaxValue());         // 100% VREF
    Serial.println("Input registers loaded. Outputs not yet changed.");

    delay(2000);

    // Now update all DAC outputs simultaneously using writeAndUpdateAll.
    // Writing to any one channel with CMD 0x02 triggers a global LDAC.
    // The value written here goes to channel F; all OTHER channels also latch
    // from their input registers to their DAC registers at the same time.
    dac.writeAndUpdateAll(DAC_CH_F, dac.getMaxValue() / 2);
    Serial.println("All channels updated simultaneously!");
}

void loop() {}
