// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The compare value of channel A of Timer2 is the top, OCR2A, in CTC: a point
// of its own within the period does not compile.
// Expected: the channel's compare value is the top

// The clock a board's build defines, which this call of the compiler does not.
#define F_CPU 16000000uL

#include <Utl.h>
#include <utl/attributes.h>

#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/ctc.h"
#include "atmega_timer/Timer2/timer2_ctc.h"

void OnPoint() {}

void EnableCompareOnChannelA() {
  utl::Discard(
      atmega_timer::timer2_ctc.EnableCompare<atmega_timer::Channel::kA>(
          500u, OnPoint));
}
