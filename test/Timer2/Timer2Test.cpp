// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// timer2, the one object a sketch uses, and the overflow interrupt it is
// wired to. One test only: timer2 lives as long as the program.

#include "atmega_timer/Timer2/timer2.h"

#include <Utl.h>
#include <avr/interrupt.h>
#include <gtest/gtest.h>
#include <utl/status.h>

#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/core.h"
#include "test/printers.h"  // IWYU pragma: keep

namespace atmega_timer {
namespace {

int overflow_calls{0};

void CountOverflow() { ++overflow_calls; }

TEST(Timer2Test, TheOverflowInterruptCallsTheCallbackOfTimer2) {
  ASSERT_EQ(timer2.GetState(), State::kNotBegun);
  ASSERT_EQ(timer2.Begin(1000u, CountOverflow), utl::Status::Ok());
  ASSERT_EQ(timer2.Start(), utl::Status::Ok());

  TIMER2_OVF_vect();

  EXPECT_EQ(overflow_calls, 1);
}

}  // namespace
}  // namespace atmega_timer
