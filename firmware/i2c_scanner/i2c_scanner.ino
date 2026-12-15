// I2C scanner for Arduino Nano (AVR-safe: no Serial.printf). Serial 115200.
// Expected: "I2C device found at address 0x68" for the GY-521 (MPU-6050).
// STATUS: hardware-verified.
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Serial.println(F("Scanning for I2C devices ..."));
  byte found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("I2C device found at address 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      found++;
    }
  }
  if (!found) Serial.println(F("No I2C devices found"));
  Serial.println(F("Done."));
}

void loop() {}
