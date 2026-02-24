# KB2040 DAC7578 Controller

Arduino driver library and design documentation for the TI DAC5578/DAC6578/DAC7578 (8-channel I2C DAC) on the Adafruit DACx578 breakout board, running on the Adafruit KB2040 (RP2040-based microcontroller).

## Directory Structure

### `libraries/`
Arduino-compatible driver libraries:

- **`DAC5578/`** — Custom driver library (8/10/12-bit support)
  - Supports all three variants (DAC5578, DAC6578, DAC7578)
  - I2C interface with proper register/command mapping per TI datasheet
  - Features: per-channel output control, power-down modes, LDAC synchronization, clear code, software reset, read-back
  - Ready for Arduino IDE installation
  - Examples: `BasicOutput`, `PowerDown`, `SyncUpdate`

- **`Adafruit_DACX578/`** — Reference implementation (official library)
  - For comparison and understanding differences
  - Note: Contains known bugs (see assessment document)

### `datasheets/`
Extracted and parsed datasheet documents:

- **`ti-dac5578-ic/`** — TI IC datasheet (SBAS496B)
  - Complete register maps, command tables, electrical specs
  - Extracted text (`document.json`), structured tables, figures, processing metadata
  - 215 schematics/timing diagrams with LLM analysis

- **`adafruit-dac7578-board/`** — Adafruit PCB design documentation
  - Board-level schematic, pinout, address configuration
  - Default address: **0x4C** (ADDR0 floating)
  - Broadcast address: **0x47** (write-only)
  - Known silicon bug in LDAC pin (documented)
  - 23 product photos and wiring diagrams

## Quick Start

### Install the library
1. Copy `libraries/DAC5578/` to your Arduino `~/Arduino/libraries/` folder
2. Or use **Sketch > Include Library > Add .ZIP Library**

### Basic usage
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

## Documentation

- **`datasheets/ti-dac5578-ic/document.json`** — Full technical reference (register definitions, timing, examples)
- **`datasheets/adafruit-dac7578-board/document.json`** — Board design details and usage notes
- **Library source** — See `libraries/DAC5578/DAC5578.h` for complete API reference

## Hardware Notes

- **Default I2C address**: 0x4C (three addresses possible: 0x48, 0x4A, 0x4C)
- **Operating voltage**: 3.3V or 5V (logic and analog)
- **I2C speed**: Up to 1 MHz (KB2040 limitation; DAC supports up to 3.4 MHz)
- **LDAC pin**: Known silicon bug — synchronous updates via hardware LDAC pin unreliable
- **CLR pin**: Works as documented (clears outputs to configured value)
- **VRef**: Tied to VCC by default; can be customized by cutting jumper
