// MPU6050 pitch via complementary filter. Motors idle. Serial 115200.
// STATUS: **UNTESTED**. Step 1 of docs/03-next-phase-plan.md. Written, not yet run on hardware.
// ASSUMED mounting: board upright, board Y axis pointing UP, board Z axis pointing FORWARD.
// Pitch is rotation about the board X axis. If rest values are near +/-90 or badly offset,
// the axes differ from this assumption: change the axes in atan2() and the gyro channel read.
#include <Wire.h>

const uint8_t MPU = 0x68;
const float   ALPHA = 0.98f;       // gyro weight
const float   GYRO_SIGN = 1.0f;    // flip to -1.0 if filtered angle moves opposite to accel angle
const float   ACC_SIGN  = 1.0f;    // flip to -1.0 if tilting forward should read positive
const unsigned long LOOP_US = 4000;  // 250 Hz

float gyroBias = 0, angle = 0;
unsigned long lastUs;

void wr(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

// Read one big-endian 16-bit value. Explicit byte order: C++ does not define which operand
// of | is evaluated first, so (Wire.read() << 8) | Wire.read() can swap the bytes.
int16_t rd16() {
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  return (int16_t)(((uint16_t)hi << 8) | lo);
}

void readIMU(float &accAngle, float &gxDps) {
  Wire.beginTransmission(MPU); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)14);
  int16_t ax = rd16();
  int16_t ay = rd16();
  int16_t az = rd16();
  rd16();                                          // temperature, ignored
  int16_t gx = rd16();
  rd16(); rd16();                                  // gy, gz ignored
  (void)ax;
  accAngle = ACC_SIGN * atan2((float)az, (float)ay) * 57.29578f;  // 0 deg when Y is straight up
  gxDps    = gx / 65.5f;                                          // +/-500 dps range
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  wr(0x6B, 0x00);   // wake
  wr(0x1A, 0x03);   // DLPF ~42 Hz
  wr(0x1B, 0x08);   // gyro +/-500 dps
  wr(0x1C, 0x00);   // accel +/-2 g
  delay(100);

  Serial.println(F("Hold still for gyro calibration (~2 s)..."));
  float sum = 0, a, g;
  for (int i = 0; i < 500; i++) { readIMU(a, g); sum += g; delay(4); }
  gyroBias = sum / 500.0f;
  readIMU(a, g);
  angle = a;
  lastUs = micros();
  Serial.print(F("Gyro bias (dps): ")); Serial.println(gyroBias, 3);
  Serial.println(F("accAngle, filtered"));
}

void loop() {
  static uint16_t n = 0;
  while (micros() - lastUs < LOOP_US) {}
  unsigned long now = micros();
  float dt = (now - lastUs) * 1e-6f;
  lastUs = now;

  float a, g;
  readIMU(a, g);
  angle = ALPHA * (angle + GYRO_SIGN * (g - gyroBias) * dt) + (1.0f - ALPHA) * a;

  if (++n >= 25) {                 // 10 Hz print
    n = 0;
    Serial.print(a, 1); Serial.print(", "); Serial.println(angle, 1);
  }
}
