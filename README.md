# KB2040 DAC7578 Controller

Arduino driver library and design documentation for the TI DAC5578/DAC6578/DAC7578 (8-channel I2C DAC) on the Adafruit DACx578 breakout board, running on the Adafruit KB2040 (RP2040-based microcontroller).

## Directory Structure

### `libraries/`

- **`DAC5578/`** — Custom driver library (8/10/12-bit support)
  - Supports all three variants (DAC5578, DAC6578, DAC7578)
  - I2C interface with proper register/command mapping per TI datasheet
  - Features: per-channel output control, power-down modes, LDAC synchronization, clear code, software reset, read-back
  - **DAC5578HS** — High-speed variant using PIO I2C at 3.4 MHz (requires DAC in HS mode)
  - Examples: `BasicOutput`, `PowerDown`, `SyncUpdate`, `SineWave`, `SineWaveHS`, `SineWaveHSStream`, `SineWaveHSValidate`, `I2CScanner`, `DebugConnection`

- **`PioI2CHS/`** — PIO-based I2C at 3.4 MHz (I2C High-Speed mode)
  - RP2040 PIO state machine for bit-banged I2C
  - Required by DAC5578HS for maximum update rate

### `datasheets/`

- **`ti-dac5578-ic/`** — TI IC datasheet (SBAS496B)
- **`adafruit-dac7578-board/`** — Adafruit PCB design documentation

### `scripts/`

- **`scope_debug.py`** — Rigol MSO5074 measurement script (CH1=DAC out, CH2=SDA, CH3=SCL)
- **`requirements-scope.txt`** — Python deps for scope script

## Quick Start

### Install the libraries

1. Copy `libraries/DAC5578/` and `libraries/PioI2CHS/` to your Arduino `~/Arduino/libraries/` folder
2. Or add both via **Sketch > Include Library > Add .ZIP Library**

### Basic usage (Wire @ 400 kHz)

```cpp
#include <DAC5578.h>

DAC5578 dac(0x4C, DAC7578_RES);  // Address 0x4C, 12-bit

void setup() {
  Wire.begin();
  dac.begin(Wire);
  dac.writeAndUpdate(DAC_CH_A, 2048);  // Set channel A to midscale
}

void loop() {}
```

### High-speed usage (PIO I2C @ 3.4 MHz)

```cpp
#include <DAC5578HS.h>

DAC5578HS dac(0x4C, DAC7578_RES);

void setup() {
  if (!dac.begin(12, 13, 255)) {  // SDA=GPIO12, SCL=GPIO13 (KB2040 STEMMA QT)
    while (1);
  }
  dac.writeAndUpdate(DAC_CH_A, 2048);
}

void loop() {
  // Use writeStream() for multi-sample updates in one I2C transaction
  dac.writeStream(DAC_CH_A, myTable, 32);
}
```

## Performance Summary

| Approach | Samples/cycle | Sine frequency | Update rate |
|----------|---------------|----------------|-------------|
| Wire @ 400 kHz | 32 | ~323 Hz | ~10.3k/s |
| Wire @ 1 MHz | 32 | ~599 Hz | ~19.2k/s |
| PIO HS individual writes | 32 | ~758 Hz | ~24.3k/s |
| **PIO HS streaming** | 32 | **~4.7 kHz** | **~151k/s** |
| PIO HS streaming | 16 | ~9.5 kHz | ~152k/s |
| PIO HS streaming | 8 | ~18.9 kHz | ~151k/s |

Streaming (`writeStream`, `buildStreamBuffer` + `sendPrebuilt`) sends multiple DAC values in a single I2C transaction, amortizing the ~30 µs master-code preamble over many samples. Pre-built buffers and fewer samples per cycle yield higher sine frequencies.

## Hardware Notes

- **KB2040 STEMMA QT**: GPIO12 (SDA), GPIO13 (SCL) — use these pins for DAC connection
- **Default I2C address**: 0x4C (three addresses possible: 0x48, 0x4A, 0x4C)
- **Operating voltage**: 3.3V or 5V (logic and analog)
- **I2C speed**: Wire up to 1 MHz; PIO HS up to 3.4 MHz (DAC spec limit)
- **LDAC pin**: Known silicon bug — synchronous updates via hardware LDAC pin unreliable
- **CLR pin**: Works as documented (clears outputs to configured value)
- **VRef**: Tied to VCC by default; can be customized by cutting jumper

## Scope Integration

Connect Rigol MSO5074 at 192.168.68.131:5555. Configure:

- CH1: DAC CH0 analog output
- CH2: SDA (I2C data)
- CH3: SCL (I2C clock)

```bash
pip install -r scripts/requirements-scope.txt
python scripts/scope_debug.py
```

## Documentation

- **`datasheets/ti-dac5578-ic/document.json`** — Full technical reference
- **`datasheets/adafruit-dac7578-board/document.json`** — Board design details
- **Library source** — See `libraries/DAC5578/DAC5578.h` and `DAC5578HS.h` for API reference
