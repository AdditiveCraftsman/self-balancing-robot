// EN kill-switch test: verifies EN wiring (both EN pins joined to D7, 10k pull-up to 5V).
// STATUS: hardware-verified 2026-10-13 (phases A-D as expected; RESET-held test: shafts free).
// Re-run after moving to the perfboard. Serial Monitor 115200.
// No wheels on the shafts. Motors clamped. Use the tape flags to see motion.
//
// BEFORE flashing (pull-up check): power VMOT, hold the Nano RESET button down.
//   Shafts must turn FREELY by hand (drivers disabled while D7 is high-impedance).
//   If a shaft resists, the pull-up is missing or wrong: stop and recheck the wiring.
//
// Sequence (repeats). Gently try to turn each shaft by hand during A and B, then release:
//   A  4 s  EN HIGH (disabled), no steps    -> shafts FREE (no holding torque)
//   B  4 s  EN LOW  (enabled),  no steps    -> shafts HOLD (resist the hand)
//   C  4 s  EN LOW, steps at ~800 sps       -> both shafts turn slowly (about 15 RPM)
//   D  3 s  EN HIGH while steps continue    -> shafts stop turning and go FREE (the kill)
// Pass = A free, B hold, C turns, D stops and free. Report anything different.
#include <avr/interrupt.h>

const uint8_t STEP_L = _BV(3), DIR_L = _BV(4);
const uint8_t STEP_R = _BV(5), DIR_R = _BV(6);
const bool DIR_L_FWD = HIGH;
const bool DIR_R_FWD = LOW;                 // mirrored
const byte EN_PIN = 7;                      // active LOW enable, both drivers

const long TICK_HZ = 50000L;
volatile uint16_t ticksL = 0, ticksR = 0, cntL = 0, cntR = 0;

ISR(TIMER2_COMPA_vect) {
  PORTD &= ~(STEP_L | STEP_R);
  if (ticksL && ++cntL >= ticksL) { cntL = 0; PORTD |= STEP_L; }
  if (ticksR && ++cntR >= ticksR) { cntR = 0; PORTD |= STEP_R; }
}

void runBoth(int sps) {                     // forward for both wheels; 0 = stop
  uint16_t t = sps ? (uint16_t)(TICK_HZ / sps) : 0;
  noInterrupts();
  if (DIR_L_FWD) PORTD |= DIR_L; else PORTD &= ~DIR_L;
  if (DIR_R_FWD) PORTD |= DIR_R; else PORTD &= ~DIR_R;
  ticksL = t; ticksR = t;
  interrupts();
}

void setup() {
  Serial.begin(115200);
  DDRD  |= STEP_L | DIR_L | STEP_R | DIR_R;
  PORTD &= ~(STEP_L | DIR_L | STEP_R | DIR_R);
  pinMode(EN_PIN, OUTPUT);
  digitalWrite(EN_PIN, HIGH);               // start disabled
  noInterrupts();
  TCCR2A = _BV(WGM21); TCCR2B = _BV(CS21);
  OCR2A = 39; TCNT2 = 0; TIMSK2 = _BV(OCIE2A);
  interrupts();
  Serial.println(F("EN kill test. Watch the shafts."));
}

void loop() {
  Serial.println(F("A: EN HIGH, no steps -> shafts FREE"));
  runBoth(0);   digitalWrite(EN_PIN, HIGH); delay(4000);
  Serial.println(F("B: EN LOW, no steps -> shafts HOLD"));
  digitalWrite(EN_PIN, LOW);                delay(4000);
  Serial.println(F("C: EN LOW, 800 sps -> both turn"));
  runBoth(800);                             delay(4000);
  Serial.println(F("D: EN HIGH, steps continue -> stop and FREE (kill)"));
  digitalWrite(EN_PIN, HIGH);               delay(3000);
  runBoth(0);                               delay(500);
}
