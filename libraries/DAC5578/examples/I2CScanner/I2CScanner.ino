// I2CScanner.ino
// Scan for DAC7578 at 0x48, 0x4A, 0x4C (Adafruit board addresses)
// Wiring: SDA -> KB2040 GPIO4, SCL -> KB2040 GPIO5 (default Wire)

#include <Wire.h>

const uint8_t ADDRS[] = {0x48, 0x4A, 0x4C};
const char* ADDR_NAMES[] = {"0x48 (AD0=GND)", "0x4A (AD0=VCC)", "0x4C (AD0=FLOAT, default)"};

void setup() {
  Serial.begin(115200);
  delay(2000);  // Allow serial monitor to connect
  Wire.begin();

  Serial.println("=== DAC7578 I2C Scanner ===");
  bool found = false;
  for (size_t i = 0; i < sizeof(ADDRS) / sizeof(ADDRS[0]); i++) {
    Wire.beginTransmission(ADDRS[i]);
    uint8_t err = Wire.endTransmission();
    if (err == 0) {
      Serial.print("FOUND at ");
      Serial.print(ADDR_NAMES[i]);
      Serial.print(" (0x");
      Serial.print(ADDRS[i], HEX);
      Serial.println(")");
      found = true;
    } else {
      Serial.print("  0x");
      Serial.print(ADDRS[i], HEX);
      Serial.print(": ");
      Serial.println(err == 2 ? "NACK" : err == 4 ? "other" : "no ack");
    }
  }
  Serial.println(found ? "Done. Use that address in examples." : "Done. No DAC found - check wiring (STEMMA QT) and power.");
}

void loop() {
  delay(5000);
  Serial.println("Rescan...");
  for (size_t i = 0; i < sizeof(ADDRS) / sizeof(ADDRS[0]); i++) {
    Wire.beginTransmission(ADDRS[i]);
    if (Wire.endTransmission() == 0) {
      Serial.print("  ");
      Serial.println(ADDR_NAMES[i]);
    }
  }
}
