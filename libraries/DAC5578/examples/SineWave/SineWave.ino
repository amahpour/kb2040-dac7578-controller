// SineWave.ino
// Output a sine wave on CH0 (CH_A) for scope viewing.
// Wiring: SDA -> KB2040 GPIO4, SCL -> KB2040 GPIO5
// I2C address: 0x4C (Adafruit DAC7578 default)

#include <Wire.h>
#include <DAC5578.h>

DAC5578 dac(0x4C, DAC7578_RES);

// 32 samples per cycle - smoother than 16, ~289 Hz
#define SINE_POINTS 32
static const uint16_t sineTable[SINE_POINTS] = {
    2048, 2447, 2831, 3185, 3495, 3750, 3939, 4056, 4095, 4056, 3939, 3750,
    3495, 3185, 2831, 2447, 2048, 1649, 1265,  911,  601,  346,  157,   40,
       1,   40,  157,  346,  601,  911, 1265, 1649
};

void setup() {
    Wire.begin();
    Wire.setClock(400000);  // 400 kHz Fast Mode

    if (!dac.begin()) {
        while (1);  // DAC not found - halt
    }
    dac.writeAndUpdate(DAC_CH_A, 2048);  // Start at midscale
}

void loop() {
    for (uint8_t i = 0; i < SINE_POINTS; i++) {
        dac.writeAndUpdate(DAC_CH_A, sineTable[i]);
        // No delay - run as fast as I2C allows (~50-100+ Hz)
    }
}
