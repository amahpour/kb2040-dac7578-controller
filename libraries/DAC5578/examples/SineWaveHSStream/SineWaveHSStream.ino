// SineWaveHSStream.ino
// Maximum-speed sine wave: pre-built buffer, multiple cycles per I2C transaction.
// The entire waveform is built once in setup(), then blasted out with zero
// per-sample overhead in loop(). Only one HS master-code preamble per N cycles.
// KB2040 STEMMA QT = GPIO12 (SDA) / GPIO13 (SCL)
//
// Adjust SINE_POINTS to trade quality for speed:
//   32 samples → ~4.7 kHz, smooth sine
//   16 samples → ~9+ kHz, decent sine
//    8 samples → ~17+ kHz, coarse sine

#include <DAC5578HS.h>

DAC5578HS dac(0x4C, DAC7578_RES);

// --- 16-sample sine table ---
// #define SINE_POINTS 16
// static const uint16_t sineTable[SINE_POINTS] = {
//     2048, 2831, 3495, 3939, 4095, 3939, 3495, 2831,
//     2048, 1265,  601,  157,    1,  157,  601, 1265
// };

// --- 8-sample sine table ---
// #define SINE_POINTS 8
// static const uint16_t sineTable[SINE_POINTS] = {
//     2048, 3495, 4095, 3495, 2048, 601, 1, 601
// };

// --- 32-sample sine table (default: smooth, ~4.7 kHz) ---
#define SINE_POINTS 32
static const uint16_t sineTable[SINE_POINTS] = {
    2048, 2447, 2831, 3185, 3495, 3750, 3939, 4056,
    4095, 4056, 3939, 3750, 3495, 3185, 2831, 2447,
    2048, 1649, 1265,  911,  601,  346,  157,   40,
       1,   40,  157,  346,  601,  911, 1265, 1649
};

#define REPEATS 64
static uint8_t streamBuf[1 + SINE_POINTS * REPEATS * 2];
static size_t streamLen;

void setup() {
    if (!dac.begin(12, 13, 255)) {
        while (1);
    }
    dac.writeAndUpdate(DAC_CH_A, 2048);

    streamLen = dac.buildStreamBuffer(
        streamBuf, sizeof(streamBuf),
        DAC_CH_A, sineTable, SINE_POINTS, REPEATS);
}

void loop() {
    dac.sendPrebuilt(streamBuf, streamLen);
}
