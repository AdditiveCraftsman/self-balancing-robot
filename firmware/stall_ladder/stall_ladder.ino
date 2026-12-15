// Stall-speed ladder, 1/16 microstep, UNLOADED (no wheels, motors clamped, flag tape on shafts).
// STATUS: hardware-verified. Run in two passes: first 400..7000 requested (top actual 7142 sps),
// then rungs 8333, 10000, 12500. All completed with no stalls or skips. Edge never found.
// Serial Monitor 115200. Send any character to run the next rung.
// Each rung: ramp up, hold 3 s, ramp down, then the same in reverse. Flags should return to marks.
// Same wiring and ISR as stepper_isr_ramp.ino (M2 = 5V). EN on D7 (LOW = enabled).
// NOTE: the D7 EN init was added after the hardware-verified run (EN was tied to GND then). Re-verify.
#include <avr/interrupt.h>

const uint8_t STEP_L = _BV(3), DIR_L = _BV(4);
const uint8_t STEP_R = _BV(5), DIR_R = _BV(6);
const bool DIR_L_FWD = HIGH;
const bool DIR_R_FWD = LOW;                 // mirrored
const byte EN_PIN = 7;                      // active LOW enable, both drivers

const long TICK_HZ = 50000L;
const int  MAX_SPS = 13000;

volatile uint16_t ticksL = 0, ticksR = 0;
volatile uint16_t cntL = 0, cntR = 0;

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

int cur = 0;
void rampTo(int to) {                       // 20 sps per 5 ms = 4000 sps/s^2
  while (cur != to) {
    cur += constrain(to - cur, -20, 20);
    setSpeeds(cur, cur);
    delay(5);
  }
}

// Steps/s requested. 3200 sps = 60 RPM at 1/16. Actual rate is quantized to 50000/ticks.
const int LADDER[] = {400, 800, 1200, 1600, 2000, 2400, 2800, 3200,
                      3600, 4000, 4500, 5000, 5500, 6000, 6500, 7000,
                      8333, 10000, 12500};
const byte N = sizeof(LADDER) / sizeof(LADDER[0]);

void rung(int sps) {
  int actual = TICK_HZ / (TICK_HZ / sps);
  Serial.print(F("Rung: ")); Serial.print(actual);
  Serial.print(F(" sps = ")); Serial.print(actual * 60L / 3200); Serial.println(F(" RPM  (fwd)"));
  rampTo(actual);  delay(3000);  rampTo(0);  delay(500);
  Serial.println(F("  (rev)"));
  rampTo(-actual); delay(3000);  rampTo(0);
  Serial.println(F("Done. Check flags. Send any char for next rung."));
}

void setup() {
  Serial.begin(115200);
  DDRD  |= STEP_L | DIR_L | STEP_R | DIR_R;
  PORTD &= ~(STEP_L | DIR_L | STEP_R | DIR_R);
  pinMode(EN_PIN, OUTPUT);
  digitalWrite(EN_PIN, LOW);                // enable drivers
  noInterrupts();
  TCCR2A = _BV(WGM21); TCCR2B = _BV(CS21);
  OCR2A = 39; TCNT2 = 0; TIMSK2 = _BV(OCIE2A);
  interrupts();
  Serial.println(F("Stall ladder ready. Align flags, then send a char."));
}

void loop() {
  static byte i = 0;
  while (!Serial.available()) {}
  while (Serial.available()) Serial.read();
  if (i < N) rung(LADDER[i++]);
  else Serial.println(F("Ladder finished."));
}
