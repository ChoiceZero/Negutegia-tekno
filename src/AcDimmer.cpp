#include "AcDimmer.h"
#include <util/atomic.h>
#include "Config.h"

namespace {

enum : uint8_t { IDLE, WAIT_FIRE, PULSE };

struct Channel {
  volatile uint8_t* gatePort;
  uint8_t gateMask;
  volatile uint16_t delayTicks;  // Timer1 ticks from Z-C to firing
  volatile bool enabled;
  volatile uint8_t state;
  volatile uint32_t lastZcMs;
  uint8_t percent;
};

Channel ch[2];

constexpr uint16_t usToTicks(uint16_t us) { return us * 2; }  // 16 MHz / 8

inline void gateLow(Channel& c) { *c.gatePort &= ~c.gateMask; }
inline void gateHigh(Channel& c) { *c.gatePort |= c.gateMask; }

// Called on every zero-crossing of channel i. ocr/ocie/ocf select the
// Timer1 compare unit (A for channel 0, B for channel 1).
inline void onZeroCross(Channel& c, volatile uint16_t& ocr, uint8_t ocieBit, uint8_t ocfBit) {
  c.lastZcMs = millis();
  gateLow(c);
  if (!c.enabled) {
    TIMSK1 &= ~_BV(ocieBit);
    c.state = IDLE;
    return;
  }
  ocr = TCNT1 + c.delayTicks;
  TIFR1 = _BV(ocfBit);  // clear a stale compare flag
  c.state = WAIT_FIRE;
  TIMSK1 |= _BV(ocieBit);
}

inline void onCompare(Channel& c, volatile uint16_t& ocr, uint8_t ocieBit) {
  if (c.state == WAIT_FIRE) {
    gateHigh(c);  // trigger the triac
    ocr += usToTicks(Cfg::DIMMER_GATE_PULSE_US);
    c.state = PULSE;
  } else {
    gateLow(c);   // triac latches until the next zero-crossing
    TIMSK1 &= ~_BV(ocieBit);
    c.state = IDLE;
  }
}

void zc0() { onZeroCross(ch[0], OCR1A, OCIE1A, OCF1A); }
void zc1() { onZeroCross(ch[1], OCR1B, OCIE1B, OCF1B); }

void initChannel(uint8_t i, uint8_t gatePin, uint8_t zcPin, void (*isr)()) {
  pinMode(gatePin, OUTPUT);
  digitalWrite(gatePin, LOW);
  ch[i].gatePort = portOutputRegister(digitalPinToPort(gatePin));
  ch[i].gateMask = digitalPinToBitMask(gatePin);
  ch[i].delayTicks = usToTicks(Cfg::DIMMER_MAX_DELAY_US);
  ch[i].enabled = false;
  ch[i].state = IDLE;
  ch[i].lastZcMs = 0;
  ch[i].percent = 0;
  pinMode(zcPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(zcPin), isr, RISING);
}

}  // namespace

ISR(TIMER1_COMPA_vect) { onCompare(ch[0], OCR1A, OCIE1A); }
ISR(TIMER1_COMPB_vect) { onCompare(ch[1], OCR1B, OCIE1B); }

namespace AcDimmer {

void begin() {
  // Timer1: normal mode, free running, prescaler 8 -> 0.5 us per tick
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR1A = 0;
    TCCR1B = _BV(CS11);
    TCNT1 = 0;
    TIMSK1 = 0;
  }
  initChannel(0, Pins::DIMMER1_GATE, Pins::DIMMER1_ZC, zc0);
  initChannel(1, Pins::DIMMER2_GATE, Pins::DIMMER2_ZC, zc1);
}

void setPower(uint8_t channel, uint8_t percent) {
  if (channel > 1) return;
  if (percent > 100) percent = 100;
  Channel& c = ch[channel];
  if (percent == c.percent) return;
  c.percent = percent;

  // Linear map of power to firing delay (later firing = less power)
  uint16_t delayUs = Cfg::DIMMER_MAX_DELAY_US -
                     static_cast<uint32_t>(Cfg::DIMMER_MAX_DELAY_US - Cfg::DIMMER_MIN_DELAY_US) *
                         (percent > 0 ? percent - 1 : 0) / 99;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    c.delayTicks = usToTicks(delayUs);
    c.enabled = percent > 0;
    if (!c.enabled) gateLow(c);
  }
}

uint8_t power(uint8_t channel) { return channel > 1 ? 0 : ch[channel].percent; }

bool mainsDetected(uint8_t channel) {
  if (channel > 1) return false;
  uint32_t last;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { last = ch[channel].lastZcMs; }
  return last != 0 && millis() - last < 100;
}

}  // namespace AcDimmer
