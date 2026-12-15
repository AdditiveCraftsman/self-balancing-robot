// Balance firmware SKELETON: structure only. **UNTESTED. NOT FOR FIRST POWER-UP ON A CHASSIS.**
// Combines: Timer2 step ISR (hardware-verified) + MPU6050 complementary filter (untested)
// + PID stub + safety cutoff. Gains are 0 and ENABLE_MOTORS is 0, so nothing moves as shipped.
// Do not set ENABLE_MOTORS to 1 until: (1) pitch test passed, (2) EN kill test passed (done 2026-10-13;
// re-run on the perfboard), (3) wheels-off-ground sign test done. Compare against Brokking's YABR first.
#include <Wire.h>
#include <avr/interrupt.h>

#define ENABLE_MOTORS 0

// ---- pins / drivers ----
const uint8_t STEP_L = _BV(3), DIR_L = _BV(4);
const uint8_t STEP_R = _BV(5), DIR_R = _BV(6);
const bool DIR_L_FWD = HIGH;
const bool DIR_R_FWD = LOW;                 // mirrored
const byte  EN_PIN = 7;                     // both driver EN pins joined + 10k pull-up to 5V. HIGH = disabled.

// ---- step ISR (see stepper_isr_ramp.ino) ----
const long TICK_HZ = 50000L;
const int  MAX_SPS = 6000;                  // well inside the verified 12500 sps unloaded range
volatile uint16_t ticksL = 0, ticksR = 0, cntL = 0, cntR = 0;

ISR(TIMER2_COMPA_vect) {
  PORTD &= ~(STEP_L | STEP_R);
  if (ticksL && ++cntL >= ticksL) { cntL = 0; PORTD |= STEP_L; }
  if (ticksR && ++cntR >= ticksR) { cntR = 0; PORTD |= STEP_R; }
}

void setSpeeds(int sL, int sR) {
  sL = constrain(sL, -MAX_SPS, MAX_SPS);
  sR = constrain(sR, -MAX_SPS, MAX_SPS);
  uint16_t tL = sL ? (uint16_t)(TICK_HZ / abs(sL)) : 0;
  uint16_t tR = sR ? (uint16_t)(TICK_HZ / abs(sR)) : 0;
  if (tL == 1) tL = 2;
  if (tR == 1) tR = 2;
  bool levL = (sL >= 0) ? DIR_L_FWD : !DIR_L_FWD;
  bool levR = (sR >= 0) ? DIR_R_FWD : !DIR_R_FWD;
  noInterrupts();
  if (levL) PORTD |= DIR_L; else PORTD &= ~DIR_L;
  if (levR) PORTD |= DIR_R; else PORTD &= ~DIR_R;
  ticksL = tL; ticksR = tR;
  interrupts();
}

// ---- IMU (see mpu6050_pitch_test.ino; signs/axes TBD from that test) ----
const uint8_t MPU = 0x68;
const float ALPHA = 0.98f, GYRO_SIGN = 1.0f, ACC_SIGN = 1.0f;
float gyroBias = 0, angle = 0;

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
  rd16();                                                    // ax unused
  int16_t ay = rd16();
  int16_t az = rd16();
  rd16();                                                    // temperature
  int16_t gx = rd16();
  rd16(); rd16();                                            // gy, gz unused
  accAngle = ACC_SIGN * atan2((float)az, (float)ay) * 57.29578f;
  gxDps = gx / 65.5f;
}

// ---- PID (TODO tune; zero gains = no output) ----
float Kp = 0, Ki = 0, Kd = 0;
float setpoint = 0;                         // degrees; trim to the robot's balance point
float iTerm = 0, lastErr = 0;
const float TILT_CUTOFF_DEG = 30.0f;        // beyond this: kill motors and latch fault
const float ARM_WINDOW_DEG  = 1.0f;         // must be near upright to arm
const unsigned long LOOP_US = 4000;         // 250 Hz
bool armed = false, fault = false;
unsigned long lastUs, armStartMs = 0;

void motorsOff() {
  setSpeeds(0, 0);
  digitalWrite(EN_PIN, HIGH);               // disables both drivers (EN verified on D7, 2026-10-13)
}

void setup() {
  Serial.begin(115200);
  pinMode(EN_PIN, OUTPUT);
  digitalWrite(EN_PIN, HIGH);               // start disabled
  DDRD  |= STEP_L | DIR_L | STEP_R | DIR_R;
  PORTD &= ~(STEP_L | DIR_L | STEP_R | DIR_R);
  noInterrupts();
  TCCR2A = _BV(WGM21); TCCR2B = _BV(CS21);
  OCR2A = 39; TCNT2 = 0; TIMSK2 = _BV(OCIE2A);
  interrupts();

  Wire.begin(); Wire.setClock(400000);
  wr(0x6B, 0x00); wr(0x1A, 0x03); wr(0x1B, 0x08); wr(0x1C, 0x00);
  delay(100);
  Serial.println(F("Gyro cal: hold still..."));
  float sum = 0, a, g;
  for (int i = 0; i < 500; i++) { readIMU(a, g); sum += g; delay(4); }
  gyroBias = sum / 500.0f;
  readIMU(a, g); angle = a;
  lastUs = micros();
  Serial.println(F("Skeleton ready. Motors disabled unless ENABLE_MOTORS=1."));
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
  float err = angle - setpoint;
  int out = 0;

  if (fabs(angle) > TILT_CUTOFF_DEG) { fault = true; armed = false; }
  if (fault) {
    motorsOff();
  } else if (!armed) {
    // arm only after 1 s near upright
    if (fabs(err) < ARM_WINDOW_DEG) {
      if (armStartMs == 0) armStartMs = millis();
      if (millis() - armStartMs > 1000) { armed = true; iTerm = 0; lastErr = err; }
    } else armStartMs = 0;
    motorsOff();
  } else {
    iTerm = constrain(iTerm + Ki * err * dt, -MAX_SPS, MAX_SPS);
    float d = (err - lastErr) / dt;
    lastErr = err;
    out = (int)(Kp * err + iTerm + Kd * d);   // steps/s; sign verified in the wheels-off-ground test
#if ENABLE_MOTORS
    digitalWrite(EN_PIN, LOW);
    setSpeeds(out, out);
#else
    motorsOff();
#endif
  }

  if (++n >= 25) {                            // 10 Hz status
    n = 0;
    Serial.print(angle, 1); Serial.print(F(" deg, out ")); Serial.print(out);
    Serial.print(F(", armed ")); Serial.print(armed); Serial.print(F(", fault ")); Serial.println(fault);
  }
}
