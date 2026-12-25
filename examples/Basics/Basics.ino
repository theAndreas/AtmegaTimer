// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * Toggles the LED every millisecond from the overflow interrupt, and gives a
 * PWM of half the period on pin 3 of the Uno, pin 9 of the Mega, whose
 * frequency follows the period.
 */

#include <AtmegaTimer.h>
#include <Utl.h>
#include <stdint.h>
#include <utl/attributes.h>

namespace {

constexpr uint8_t kLedPin{LED_BUILTIN};

void OnTick() {
  digitalWrite(kLedPin, (digitalRead(kLedPin) == LOW) ? HIGH : LOW);
}

}  // namespace

void setup() {
  pinMode(kLedPin, OUTPUT);
  // 1000 microseconds, and the callback. Nothing to do on a refusal here: the
  // period is in range, and the timer is begun once.
  utl::Discard(atmega_timer::timer2.Begin(1000, OnTick));
  // Half of the period high: 512 of atmega_timer::kDutyMax, 1023.
  utl::Discard(atmega_timer::timer2.EnablePwm<atmega_timer::Channel::kB>(512));
  utl::Discard(atmega_timer::timer2.Start());
}

void loop() {}
