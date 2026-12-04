#include "AcDimmer.h"
#include <util/atomic.h>
#include "Config.h"

namespace {

enum : uint8_t { IDLE, WAIT_FIRE, PULSE };

volatile uint8_t* gatePort;
uint8_t gateMask;
volatile uint16_t delayTicks;  // Timer1 ticks from Z-C to firing
volatile bool enabled = false;
volatile uint8_t state = IDLE;
volatile uint32_t lastZcMs = 0;
uint8_t percent_ = 0;

constexpr uint16_t usToTicks(uint16_t us) { return us * 2; }  // 16 MHz / 8

inline void gateLow() { *gatePort &= ~gateMask; }
inline void gateHigh() { *gatePort |= gateMask; }

// Called on every zero-crossing: schedule the triac firing on Timer1 compare A.
void onZeroCross() {
  lastZcMs = millis();
  gateLow();
  if (!enabled) {
    TIMSK1 &= ~_BV(OCIE1A);
    state = IDLE;
    return;
  }
  OCR1A = TCNT1 + delayTicks;
  TIFR1 = _BV(OCF1A);  // clear a stale compare flag
  state = WAIT_FIRE;
  TIMSK1 |= _BV(OCIE1A);
}

}  // namespace

ISR(TIMER1_COMPA_vect) {
  if (state == WAIT_FIRE) {
    gateHigh();  // trigger the triac
    OCR1A += usToTicks(Cfg::DIMMER_GATE_PULSE_US);
    state = PULSE;
  } else {
    gateLow();   // triac latches until the next zero-crossing
    TIMSK1 &= ~_BV(OCIE1A);
    state = IDLE;
  }
}

namespace AcDimmer {

void begin() {
  // Timer1: normal mode, free running, prescaler 8 -> 0.5 us per tick
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR1A = 0;
    TCCR1B = _BV(CS11);
    TCNT1 = 0;
    TIMSK1 = 0;
  }
  pinMode(Pins::DIMMER_GATE, OUTPUT);
  digitalWrite(Pins::DIMMER_GATE, LOW);
  gatePort = portOutputRegister(digitalPinToPort(Pins::DIMMER_GATE));
  gateMask = digitalPinToBitMask(Pins::DIMMER_GATE);
  delayTicks = usToTicks(Cfg::DIMMER_MAX_DELAY_US);
  enabled = false;
  state = IDLE;
  lastZcMs = 0;
  percent_ = 0;
  pinMode(Pins::DIMMER_ZC, INPUT);
  attachInterrupt(digitalPinToInterrupt(Pins::DIMMER_ZC), onZeroCross, RISING);
}

void setPower(uint8_t percent) {
  if (percent > 100) percent = 100;
  if (percent == percent_) return;
  percent_ = percent;

  // Linear map of power to firing delay (later firing = less power)
  uint16_t delayUs = Cfg::DIMMER_MAX_DELAY_US -
                     static_cast<uint32_t>(Cfg::DIMMER_MAX_DELAY_US - Cfg::DIMMER_MIN_DELAY_US) *
                         (percent > 0 ? percent - 1 : 0) / 99;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    delayTicks = usToTicks(delayUs);
    enabled = percent > 0;
    if (!enabled) gateLow();
  }
}

uint8_t power() { return percent_; }

bool mainsDetected() {
  uint32_t last;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { last = lastZcMs; }
  return last != 0 && millis() - last < 100;
}

}  // namespace AcDimmer
