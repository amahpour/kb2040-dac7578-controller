// SineWaveHSValidate.ino
// Validates high-speed mode step-by-step, then runs sine wave if OK.
// Open Serial at 115200 to see diagnostics.

#include <Wire.h>
#include <DAC5578HS.h>

DAC5578HS dac(0x4C, DAC7578_RES);

#define SINE_POINTS 32
static const uint16_t sineTable[SINE_POINTS] = {
    2048, 2447, 2831, 3185, 3495, 3750, 3939, 4056, 4095, 4056, 3939, 3750,
    3495, 3185, 2831, 2447, 2048, 1649, 1265,  911,  601,  346,  157,   40,
       1,   40,  157,  346,  601,  911, 1265, 1649
};

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }  // Wait for USB CDC connection
    delay(1000);
    Serial.println("=== DAC7578 HS Mode Validation ===");
    Serial.println("PIO I2C on GPIO12 (SDA) / GPIO13 (SCL) = STEMMA QT");

    Serial.println("Calling dac.begin(12, 13, 255)...");
    if (!dac.begin(12, 13, 255)) {  // STEMMA QT pins
        Serial.println("FAIL: dac.begin()");
        while (1) { delay(1000); }
    }
    Serial.println("OK: begin()");

    delay(50);  // Let DAC settle after HS-mode reset before first transaction

    // Test first write
    if (!dac.writeAndUpdate(DAC_CH_A, 2048)) {
        Serial.println("FAIL: first writeAndUpdate (midscale)");
        while (1) { delay(1000); }
    }
    Serial.println("OK: first write (midscale)");

    // Test a few more writes
    if (!dac.writeAndUpdate(DAC_CH_A, 4095)) {
        Serial.println("FAIL: write full scale");
        while (1) { delay(1000); }
    }
    if (!dac.writeAndUpdate(DAC_CH_A, 2048)) {
        Serial.println("FAIL: write midscale again");
        while (1) { delay(1000); }
    }
    Serial.println("OK: HS mode validated. Running sine wave.");
}

void loop() {
    for (uint8_t i = 0; i < SINE_POINTS; i++) {
        dac.writeAndUpdate(DAC_CH_A, sineTable[i]);
    }
}
