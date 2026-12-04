#pragma once
#include <Arduino.h>

// Phase-angle control for two AC dimmer modules (zero-cross + gate pin).
// Uses Timer1 (0.5 us ticks) and the external interrupts of the Z-C pins.
// Channel 0 = Dimmer 1 (gate D8, Z-C D18), channel 1 = Dimmer 2 (D9, D19).
namespace AcDimmer {
void begin();
void setPower(uint8_t channel, uint8_t percent);  // 0 = off, 100 = full
uint8_t power(uint8_t channel);
bool mainsDetected(uint8_t channel);              // Z-C seen in the last 100 ms
}  // namespace AcDimmer
