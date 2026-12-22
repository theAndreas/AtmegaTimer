// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#ifdef __AVR_ATmega2560__

#include <avr/interrupt.h>

#include "atmega_timer/Modes/core.h"
#include "atmega_timer/Timer4/timer4_traits.h"

namespace atmega_timer {
namespace {

// The callback of channel C of Timer4: here, beside its interrupt, rather
// than in the object, so that a sketch without it takes neither.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
Callback volatile callback{nullptr};

}  // namespace

Callback volatile&
Timer4Registers::CompareOutput<Channel::kC>::CompareCallback() {
  return callback;
}

}  // namespace atmega_timer

ISR(TIMER4_COMPC_vect) {
  atmega_timer::internal::CallIfSet(atmega_timer::callback);
}

#endif  // __AVR_ATmega2560__
