// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Timer2 has channel B only, as OCR2A is its top: a PWM on channel A does not
// compile.
// Expected: the timer has no such channel

// The clock a board's build defines, which this call of the compiler does not.
#define F_CPU 16000000uL

#include <Utl.h>
#include <utl/attributes.h>

#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/phase_correct_pwm.h"
#include "atmega_timer/Timer2/timer2.h"

void EnablePwmOnChannelA() {
  utl::Discard(atmega_timer::timer2.EnablePwm<atmega_timer::Channel::kA>(512));
}
