// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * timer3_ctc, timer4_ctc and timer5_ctc, Timer/Counter3 to 5 of the
 * ATmega2560 in CTC, at the Mega's 16 MHz: what their registers give the core,
 * the toggles of their three channels and their interrupts. One typed test for
 * the three, as Timer3To5Test is; what every 16-bit timer does alike in CTC,
 * Timer1CtcTest shows on Timer1.
 */

#include <Utl.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <gtest/gtest.h>
#include <stdint.h>
#include <utl/result.h>
#include <utl/status.h>

#include <string>

#include "Arduino.h"
#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/core.h"
#include "atmega_timer/Timer3/timer3_ctc.h"
#include "atmega_timer/Timer4/timer4_ctc.h"
#include "atmega_timer/Timer5/timer5_ctc.h"
#include "test/Timer3To5/timers3_to_5.h"
#include "test/printers.h"  // IWYU pragma: keep

namespace atmega_timer {
namespace {

int match_calls{0};
int compare_calls{0};

void CountMatch() { ++match_calls; }

void CountCompare() { ++compare_calls; }

struct Timer3CtcCase : Timer3Case {
  using Timer = Timer3Ctc;
  static Timer& Object() { return timer3_ctc; }
  static void Interrupt() { TIMER3_CAPT_vect(); }
  static void CompareA() { TIMER3_COMPA_vect(); }
  static void CompareB() { TIMER3_COMPB_vect(); }
  static void CompareC() { TIMER3_COMPC_vect(); }
};

struct Timer4CtcCase : Timer4Case {
  using Timer = Timer4Ctc;
  static Timer& Object() { return timer4_ctc; }
  static void Interrupt() { TIMER4_CAPT_vect(); }
  static void CompareA() { TIMER4_COMPA_vect(); }
  static void CompareB() { TIMER4_COMPB_vect(); }
  static void CompareC() { TIMER4_COMPC_vect(); }
};

struct Timer5CtcCase : Timer5Case {
  using Timer = Timer5Ctc;
  static Timer& Object() { return timer5_ctc; }
  static void Interrupt() { TIMER5_CAPT_vect(); }
  static void CompareA() { TIMER5_COMPA_vect(); }
  static void CompareB() { TIMER5_COMPB_vect(); }
  static void CompareC() { TIMER5_COMPC_vect(); }
};

class CaseNames {
 public:
  template <typename Case>
  static std::string GetName(int index) {
    return "Timer" + std::to_string(index + 3);
  }
};

template <typename Case>
class Timer3To5CtcTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // The callback of a compare is the channel's, not the object's: one test
    // must not leave it to the next.
    timer_.template DisableCompare<Channel::kA>();
    timer_.template DisableCompare<Channel::kB>();
    timer_.template DisableCompare<Channel::kC>();
    ResetRegisters<Case>();
    mock_pin_mode.fill(INPUT);
    match_calls = 0;
    compare_calls = 0;
  }

  typename Case::Timer& timer() { return timer_; }

 private:
  typename Case::Timer timer_;
};

using Cases = ::testing::Types<Timer3CtcCase, Timer4CtcCase, Timer5CtcCase>;
TYPED_TEST_SUITE(Timer3To5CtcTest, Cases, CaseNames);

TYPED_TEST(Timer3To5CtcTest, BeginSetsCtcWithICRnAsTheTop) {
  TypeParam::Tccra() = 0xFF;
  TypeParam::Tccrb() = 0xFF;

  EXPECT_EQ(this->timer().Begin(), utl::Status::Ok());

  // Mode 12 is WGMn3 and WGMn2; no output and no clock yet.
  EXPECT_EQ(TypeParam::Tccra(), 0x00);
  EXPECT_EQ(TypeParam::Tccrb(), 0x18);
}

// The counter counts from 0 to ICRn, one step more than the top.
TYPED_TEST(Timer3To5CtcTest, StartSetsTheTopAndThePrescaler) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());

  ASSERT_EQ(this->timer().Start(), utl::Status::Ok());

  EXPECT_EQ(TypeParam::Icr(), 15999);
  // CSn0 alone: the CPU's clock.
  EXPECT_EQ(TypeParam::Tccrb(), 0x19);
}

TYPED_TEST(Timer3To5CtcTest, EnableToggleOfChannelATogglesItsPinAtTheBottom) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  TypeParam::OcrA() = 20000;

  EXPECT_EQ(this->timer().template EnableToggle<Channel::kA>(),
            utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[TypeParam::kPinA], OUTPUT);
  // COMnA0, toggle on a match.
  EXPECT_EQ(TypeParam::Tccra(), 0x40);
  EXPECT_EQ(TypeParam::OcrA(), 0);
}

TYPED_TEST(Timer3To5CtcTest, EnableToggleOfChannelBTogglesItsPinAtTheBottom) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  TypeParam::OcrB() = 20000;

  EXPECT_EQ(this->timer().template EnableToggle<Channel::kB>(),
            utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[TypeParam::kPinB], OUTPUT);
  // COMnB0, toggle on a match.
  EXPECT_EQ(TypeParam::Tccra(), 0x10);
  EXPECT_EQ(TypeParam::OcrB(), 0);
}

TYPED_TEST(Timer3To5CtcTest, EnableToggleOfChannelCTogglesItsPinAtTheBottom) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  TypeParam::OcrC() = 20000;

  EXPECT_EQ(this->timer().template EnableToggle<Channel::kC>(),
            utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[TypeParam::kPinC], OUTPUT);
  // COMnC0, toggle on a match.
  EXPECT_EQ(TypeParam::Tccra(), 0x04);
  EXPECT_EQ(TypeParam::OcrC(), 0);
}

TYPED_TEST(Timer3To5CtcTest, DisableToggleOfChannelCDisconnectsIt) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(this->timer().template EnableToggle<Channel::kC>(),
            utl::Status::Ok());

  this->timer().template DisableToggle<Channel::kC>();

  EXPECT_EQ(TypeParam::Tccra(), 0x00);
}

// In mode 12 the input capture flag marks the match at ICRn.
TYPED_TEST(Timer3To5CtcTest, StartEnablesTheInputCaptureInterrupt) {
  ASSERT_EQ(this->timer().Begin(1000u, CountMatch), utl::Status::Ok());

  ASSERT_EQ(this->timer().Start(), utl::Status::Ok());

  // ICIEn, and ICFn written to clear the flag.
  EXPECT_EQ(TypeParam::Timsk(), 0x20);
  EXPECT_EQ(TypeParam::Tifr(), 0x20);
}

// At 100 ms the prescaler is 64: a step of the counter is 4 us.
TYPED_TEST(Timer3To5CtcTest, ReadCountsTheStepsOfItsCounter) {
  ASSERT_EQ(this->timer().Begin(100000u), utl::Status::Ok());
  ASSERT_EQ(this->timer().Start(), utl::Status::Ok());
  TypeParam::Tcnt().Set(10000, true);

  utl::Result<typename TypeParam::Timer::TimeType> const result{
      this->timer().Read()};

  ASSERT_TRUE(result.IsOk());
  EXPECT_EQ(result.ValueOr(0u), 40000u);
}

TYPED_TEST(Timer3To5CtcTest,
           TheInputCaptureInterruptCallsTheCallbackOfItsObject) {
  ASSERT_EQ(TypeParam::Object().Begin(1000u, CountMatch), utl::Status::Ok());
  ASSERT_EQ(TypeParam::Object().Start(), utl::Status::Ok());

  TypeParam::Interrupt();

  EXPECT_EQ(match_calls, 1);
}

// At 1 ms the prescaler is 1 and the top 15999; OCIEnA to OCIEnC are bits 1
// to 3 of TIMSKn, OCFnA to OCFnC the same of TIFRn.
TYPED_TEST(Timer3To5CtcTest, EnableCompareOfChannelAUsesOcrnaAndItsInterrupt) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(
      this->timer().template EnableCompare<Channel::kA>(500u, CountCompare),
      utl::Status::Ok());

  EXPECT_EQ(TypeParam::OcrA(), 8000);
  EXPECT_EQ(TypeParam::Timsk(), 0x02);
  EXPECT_EQ(TypeParam::Tifr(), 0x02);
}

TYPED_TEST(Timer3To5CtcTest, EnableCompareOfChannelBUsesOcrnbAndItsInterrupt) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(
      this->timer().template EnableCompare<Channel::kB>(500u, CountCompare),
      utl::Status::Ok());

  EXPECT_EQ(TypeParam::OcrB(), 8000);
  EXPECT_EQ(TypeParam::Timsk(), 0x04);
  EXPECT_EQ(TypeParam::Tifr(), 0x04);
}

TYPED_TEST(Timer3To5CtcTest, EnableCompareOfChannelCUsesOcrncAndItsInterrupt) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(
      this->timer().template EnableCompare<Channel::kC>(500u, CountCompare),
      utl::Status::Ok());

  EXPECT_EQ(TypeParam::OcrC(), 8000);
  EXPECT_EQ(TypeParam::Timsk(), 0x08);
  EXPECT_EQ(TypeParam::Tifr(), 0x08);
}

TYPED_TEST(Timer3To5CtcTest, EachCompareInterruptCallsItsChannelsCallback) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(this->timer().template EnableCompare<Channel::kA>(100u, CountMatch),
            utl::Status::Ok());
  ASSERT_EQ(
      this->timer().template EnableCompare<Channel::kC>(300u, CountCompare),
      utl::Status::Ok());

  TypeParam::CompareA();
  TypeParam::CompareB();
  TypeParam::CompareC();

  EXPECT_EQ(match_calls, 1);
  EXPECT_EQ(compare_calls, 1);
}

TYPED_TEST(Timer3To5CtcTest, EnableCompareOfChannelCIsRefusedWhileItToggles) {
  ASSERT_EQ(this->timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(this->timer().template EnableToggle<Channel::kC>(),
            utl::Status::Ok());

  EXPECT_EQ(
      this->timer().template EnableCompare<Channel::kC>(500u, CountCompare),
      Error::kChannelTaken);
}

}  // namespace
}  // namespace atmega_timer
