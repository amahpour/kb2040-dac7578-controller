// DebugConnection.ino
// Continuously tests DAC7578 connection and reports over serial.
// Useful for diagnosing I2C issues.

#include <Wire.h>
#include <DAC5578.h>

DAC5578 dac(0x4C, DAC7578_RES);

void setup() {
    Serial.begin(115200);
    Wire.begin();
}

void loop() {
    Serial.println("--- DAC7578 Debug ---");

    // Raw I2C ping
    Wire.beginTransmission(0x4C);
    uint8_t err = Wire.endTransmission();
    Serial.print("I2C ping 0x4C: ");
    if (err == 0) Serial.println("ACK (device present)");
    else { Serial.print("err="); Serial.println(err); }

    // Library begin()
    bool ok = dac.begin();
    Serial.print("dac.begin(): ");
    Serial.println(ok ? "OK" : "FAIL");

    if (ok) {
        // Write midscale to channel A and read it back
        uint16_t mid = dac.getMaxValue() / 2;
        bool wr = dac.writeAndUpdate(DAC_CH_A, mid);
        Serial.print("writeAndUpdate CH_A midscale: ");
        Serial.println(wr ? "OK" : "FAIL");

        uint16_t readback = 0;
        bool rd = dac.readDACRegister(DAC_CH_A, readback);
        Serial.print("readDACRegister CH_A: ");
        if (rd) { Serial.print("0x"); Serial.println(readback, HEX); }
        else Serial.println("FAIL");
    }

    Serial.println();
    delay(3000);
}
