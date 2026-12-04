#pragma once
#include <Arduino.h>

// Phase-angle control for the AC dimmer module (zero-cross + gate pin).
// Uses Timer1 (0.5 us ticks) and the external interrupt of the Z-C pin.
// Single dimmer: gate D8, Z-C D18.
namespace AcDimmer {
void begin();
void setPower(uint8_t percent);  // 0 = off, 100 = full
uint8_t power();
bool mainsDetected();            // Z-C seen in the last 100 ms
}  // namespace AcDimmer
