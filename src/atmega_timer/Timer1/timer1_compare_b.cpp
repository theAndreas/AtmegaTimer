// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include <avr/interrupt.h>

#include "atmega_timer/Modes/core.h"
#include "atmega_timer/Timer1/timer1_traits.h"

namespace atmega_timer {
namespace {

// The callback of channel B of Timer1: here, beside its interrupt, rather
// than in the object, so that a sketch without it takes neither.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
Callback volatile callback{nullptr};

}  // namespace

Callback volatile&
Timer1Registers::CompareOutput<Channel::kB>::CompareCallback() {
  return callback;
}

}  // namespace atmega_timer

ISR(TIMER1_COMPB_vect) {
  atmega_timer::internal::CallIfSet(atmega_timer::callback);
}
