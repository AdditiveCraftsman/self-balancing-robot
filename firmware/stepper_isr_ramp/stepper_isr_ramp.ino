// Nonblocking dual-stepper generator, 1/16 microstep. Bench test, not balancing firmware.
// STATUS: hardware-verified (ramp smooth, opposite shaft rotation with DIR_R_FWD = LOW).
// Wiring: STEP_L=D3, DIR_L=D4, STEP_R=D5, DIR_R=D6 (all PORTD).
// Both drivers: EN=Nano D7 (joined, 10k pull-up to 5V; LOW = enabled), RST/SLP=5V, M0=M1=GND, M2=5V.
// NOTE: the D7 EN init was added after the hardware-verified run (EN was tied to GND then). Re-verify.
// Timer2 CTC @ 50 kHz (20 us tick). Do not use analogWrite()/tone() here: Timer2 is taken.
#include <avr/interrupt.h>

const uint8_t STEP_L = _BV(3), DIR_L = _BV(4);
const uint8_t STEP_R = _BV(5), DIR_R = _BV(6);

// Level on each DIR pin that means "forward" for that wheel.
// Wheels are mirrored, so the right one is inverted relative to the left.
const bool DIR_L_FWD = HIGH;
const bool DIR_R_FWD = LOW;
const byte EN_PIN = 7;                      // active LOW enable, both drivers

const long TICK_HZ = 50000L;
const int  MAX_SPS = 3200;           // steps/s (3200 = 1 rev/s at 1/16)

volatile uint16_t ticksL = 0, ticksR = 0;   // ticks between steps; 0 = stopped
volatile uint16_t cntL = 0, cntR = 0;

ISR(TIMER2_COMPA_vect) {
  PORTD &= ~(STEP_L | STEP_R);              // end pulses started on the previous tick (~20 us wide)
  if (ticksL && ++cntL >= ticksL) { cntL = 0; PORTD |= STEP_L; }
  if (ticksR && ++cntR >= ticksR) { cntR = 0; PORTD |= STEP_R; }
}

// Positive = forward, negative = reverse, 0 = stop. Units: microsteps/s.
void setSpeeds(int sL, int sR) {
  sL = constrain(sL, -MAX_SPS, MAX_SPS);
  sR = constrain(sR, -MAX_SPS, MAX_SPS);
  uint16_t tL = sL ? (uint16_t)(TICK_HZ / abs(sL)) : 0;
  uint16_t tR = sR ? (uint16_t)(TICK_HZ / abs(sR)) : 0;
  if (tL == 1) tL = 2;                      // keep >= 2 ticks so DIR settles before STEP
  if (tR == 1) tR = 2;
  bool levL = (sL >= 0) ? DIR_L_FWD : !DIR_L_FWD;
  bool levR = (sR >= 0) ? DIR_R_FWD : !DIR_R_FWD;
  noInterrupts();
  if (levL) PORTD |= DIR_L; else PORTD &= ~DIR_L;
  if (levR) PORTD |= DIR_R; else PORTD &= ~DIR_R;
  ticksL = tL; ticksR = tR;
  interrupts();
}

void setup() {
  DDRD |= STEP_L | DIR_L | STEP_R | DIR_R;
  PORTD &= ~(STEP_L | DIR_L | STEP_R | DIR_R);
  pinMode(EN_PIN, OUTPUT);
  digitalWrite(EN_PIN, LOW);                // enable drivers
  noInterrupts();
  TCCR2A = _BV(WGM21);                      // CTC
  TCCR2B = _BV(CS21);                       // prescaler 8 -> 2 MHz
  OCR2A  = 39;                              // 2 MHz / 40 = 50 kHz
  TCNT2  = 0;
  TIMSK2 = _BV(OCIE2A);
  interrupts();
}

void ramp(int from, int to) {               // linear speed ramp, 8 sps every 10 ms
  int dir = (to >= from) ? 8 : -8;
  for (int s = from; (dir > 0) ? s <= to : s >= to; s += dir) {
    setSpeeds(s, s);                        // same "forward" for both wheels
    delay(10);
  }
}

void loop() {
  ramp(0, 1600);   delay(2000);   // forward, ~30 RPM
  ramp(1600, 0);   delay(500);
  ramp(0, -1600);  delay(2000);   // reverse
  ramp(-1600, 0);  delay(1000);
}
