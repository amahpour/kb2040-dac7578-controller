// SineWaveHS.ino
// Sine wave on CH0 using PIO I2C at 3.4 MHz (high-speed mode).
// Wiring: KB2040 STEMMA QT → DAC7578 STEMMA QT
// STEMMA QT on KB2040 = GPIO12 (SDA) / GPIO13 (SCL)
// Expect ~2-3x faster than Wire (400 kHz).

#include <DAC5578HS.h>

DAC5578HS dac(0x4C, DAC7578_RES);

#define SINE_POINTS 32
static const uint16_t sineTable[SINE_POINTS] = {
    2048, 2447, 2831, 3185, 3495, 3750, 3939, 4056, 4095, 4056, 3939, 3750,
    3495, 3185, 2831, 2447, 2048, 1649, 1265,  911,  601,  346,  157,   40,
       1,   40,  157,  346,  601,  911, 1265, 1649
};

void setup() {
    if (!dac.begin(12, 13, 255)) {  // SDA=GPIO12, SCL=GPIO13 (STEMMA QT)
        while (1);
    }
    dac.writeAndUpdate(DAC_CH_A, 2048);
}

void loop() {
    for (uint8_t i = 0; i < SINE_POINTS; i++) {
        dac.writeAndUpdate(DAC_CH_A, sineTable[i]);
    }
}
