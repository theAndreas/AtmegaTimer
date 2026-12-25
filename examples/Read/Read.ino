// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * Toggles the LED at the longest period of the timer, gives a PWM on pin 3 of
 * the Uno, pin 9 of the Mega, and prints how long ago the counter was last at
 * its bottom: 20 ms after the start, as the period is about 33 ms and has not
 * ended yet. Each call that can refuse is checked, and a refusal printed with
 * its reason.
 */

#include <AtmegaTimer.h>
#include <Utl.h>
#include <stdint.h>
#include <utl/result.h>
#include <utl/status.h>

namespace {

constexpr uint8_t kLedPin{LED_BUILTIN};
constexpr uint32_t kBaudRate{115200};

void OnTick() {
  digitalWrite(kLedPin, (digitalRead(kLedPin) == LOW) ? HIGH : LOW);
}

// Prints why a call was refused and stops there, as the rest would not work.
void Check(utl::Status status, __FlashStringHelper const* call) {
  if (!status.IsOk()) {
    Serial.print(call);
    Serial.print(F(": "));
    status.PrintTo(Serial);
    Serial.println();
    while (true) {
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(kBaudRate);
  atmega_timer::UseErrorMessages();
  pinMode(kLedPin, OUTPUT);
  auto& timer{atmega_timer::timer2};
  Check(timer.Begin(atmega_timer::Timer2::kPeriodMax, OnTick), F("Begin"));
  Check(timer.EnablePwm<atmega_timer::Channel::kB>(511), F("EnablePwm"));
  Check(timer.Start(), F("Start"));

  delay(20);
  utl::Result<atmega_timer::Timer2::TimeType> const elapsed{timer.Read()};
  Check(elapsed.status(), F("Read"));
  Serial.print(F("Since the bottom: "));
  Serial.print(elapsed.ValueOr(0u));
  Serial.println(F(" us"));
}

void loop() {}
