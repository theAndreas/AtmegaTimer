// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * timer1_ctc, Timer/Counter1 of the ATmega328P in CTC, at the Uno's 16 MHz:
 * what its traits give Ctc, its 16-bit counter, its two channels and its
 * interrupt. What CTC does on every timer alike CtcTest shows on Timer2. A
 * program of its own, as timer1_ctc does not link beside timer1.
 */

#include <Utl.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <gtest/gtest.h>
#include <stdint.h>
#include <utl/bit.h>
#include <utl/result.h>
#include <utl/status.h>

#include <string>

#include "Arduino.h"
#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/core.h"
#include "atmega_timer/Timer1/timer1_ctc.h"
#include "test/pins.h"
#include "test/printers.h"  // IWYU pragma: keep

namespace atmega_timer {
namespace {

using TimeType = Timer1Ctc::TimeType;

// The bits of TCCR1B that select the clock.
constexpr uint8_t kClockSelectMask{0x07};

int match_calls{0};
int compare_calls{0};

void CountMatch() { ++match_calls; }

void CountCompare() { ++compare_calls; }

bool BitIsSet(uint8_t reg, unsigned bit) {
  return utl::Bit<uint8_t>::ReadBit(reg, static_cast<uint8_t>(bit));
}

uint8_t ClockSelect() {
  return utl::Bit<uint8_t>::ReadBitGroup(TCCR1B, kClockSelectMask);
}

void ResetTimer1() {
  TCCR1A = 0;
  TCCR1B = 0;
  ICR1 = 0;
  OCR1A = 0;
  OCR1B = 0;
  TIMSK1 = 0;
  TIFR1 = 0;
  TCNT1.Set(0, true);
  mock_pin_mode.fill(INPUT);
  match_calls = 0;
  compare_calls = 0;
}

class Timer1CtcTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // The callback of a compare is the channel's, not the object's: one test
    // must not leave it to the next.
    timer().DisableCompare<Channel::kA>();
    timer().DisableCompare<Channel::kB>();
    ResetTimer1();
  }

  Timer1Ctc& timer() { return timer_; }

 private:
  Timer1Ctc timer_;
};

TEST_F(Timer1CtcTest, BeginSetsCtcWithICR1AsTheTop) {
  TCCR1A = 0xFF;
  TCCR1B = 0xFF;

  EXPECT_EQ(timer().Begin(), utl::Status::Ok());

  // Mode 12 is WGM13 and WGM12; no output and no clock yet.
  EXPECT_EQ(TCCR1A, 0x00);
  EXPECT_EQ(TCCR1B, 0x18);
}

TEST_F(Timer1CtcTest, TheLongestPeriodIsAbout4Seconds) {
  // 65536 steps once at 16 MHz / 1024, half of phase correct PWM.
  EXPECT_EQ(Timer1Ctc::kPeriodMax, 4194304u);
}

TEST_F(Timer1CtcTest, APeriodBeyondTheLongestIsRefused) {
  EXPECT_EQ(timer().Begin(Timer1Ctc::kPeriodMax + 1u),
            Error::kPeriodOutOfRange);

  EXPECT_EQ(timer().GetState(), State::kNotBegun);
}

struct PeriodCase {
  char const* name;
  TimeType period;
  uint16_t top;
  uint8_t clock_select;
};

class Timer1CtcPeriodTest : public ::testing::TestWithParam<PeriodCase> {
 protected:
  void SetUp() override { ResetTimer1(); }

  Timer1Ctc& timer() { return timer_; }

 private:
  Timer1Ctc timer_;
};

// The period is (ICR1 + 1) * prescaler / 16 MHz: from 0 up to ICR1.
TEST_P(Timer1CtcPeriodTest, SetsTheTopAndTheSmallestPrescaler) {
  ASSERT_EQ(timer().Begin(GetParam().period), utl::Status::Ok());

  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_EQ(ICR1, GetParam().top);
  EXPECT_EQ(ClockSelect(), GetParam().clock_select);
}

INSTANTIATE_TEST_SUITE_P(
    EachPrescaler, Timer1CtcPeriodTest,
    ::testing::Values(PeriodCase{"By1", 1000u, 15999u, 1},
                      PeriodCase{"By8", 10000u, 19999u, 2},
                      PeriodCase{"By64", 100000u, 24999u, 3},
                      PeriodCase{"By256", 1000000u, 62499u, 4},
                      PeriodCase{"By1024", 4194304u, 65535u, 5}),
    [](::testing::TestParamInfo<PeriodCase> const& period_case) {
      return std::string{period_case.param.name};
    });

TEST_F(Timer1CtcTest, EnableToggleOfChannelATogglesOc1aAtTheBottom) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR1A = 20000;

  EXPECT_EQ(timer().EnableToggle<Channel::kA>(), utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[kOc1aPin], OUTPUT);
  EXPECT_TRUE(BitIsSet(TCCR1A, COM1A0));
  EXPECT_FALSE(BitIsSet(TCCR1A, COM1A1));
  EXPECT_EQ(OCR1A, 0);
}

TEST_F(Timer1CtcTest, EnableToggleOfChannelBTogglesOc1bAtTheBottom) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR1B = 20000;

  EXPECT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[kOc1bPin], OUTPUT);
  EXPECT_TRUE(BitIsSet(TCCR1A, COM1B0));
  EXPECT_FALSE(BitIsSet(TCCR1A, COM1B1));
  EXPECT_EQ(OCR1B, 0);
}

// In mode 12 the input capture flag marks the match at ICR1.
TEST_F(Timer1CtcTest, StartEnablesTheInputCaptureInterrupt) {
  ASSERT_EQ(timer().Begin(1000u, CountMatch), utl::Status::Ok());

  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_TRUE(BitIsSet(TIMSK1, ICIE1));
  EXPECT_FALSE(BitIsSet(TIMSK1, TOIE1));
  EXPECT_TRUE(BitIsSet(TIFR1, ICF1));
}

// ICR1 is not buffered: while the counter runs, a new period waits for the
// match.
TEST_F(Timer1CtcTest, SetPeriodWhileRunningKeepsThePeriodUntilTheMatch) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(10000u), utl::Status::Ok());

  EXPECT_EQ(ICR1, 15999);
  EXPECT_EQ(ClockSelect(), 1);
  EXPECT_TRUE(BitIsSet(TIMSK1, ICIE1));
}

TEST_F(Timer1CtcTest, TheMatchTakesTheNewPeriod) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  ASSERT_EQ(timer().SetPeriod(10000u), utl::Status::Ok());

  timer().OnInterrupt();

  EXPECT_EQ(ICR1, 19999);
  EXPECT_EQ(ClockSelect(), 2);
  EXPECT_FALSE(BitIsSet(TIMSK1, ICIE1));
}

// At 100 ms the prescaler is 64: a step of the counter is 4 us.
TEST_F(Timer1CtcTest, ReadCountsTheStepsSinceZero) {
  ASSERT_EQ(timer().Begin(100000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  TCNT1.Set(10000, true);

  utl::Result<TimeType> const result{timer().Read()};

  ASSERT_TRUE(result.IsOk());
  EXPECT_EQ(result.ValueOr(0u), 40000u);
}

TEST_F(Timer1CtcTest, TheInputCaptureInterruptCallsTheCallbackOfTimer1Ctc) {
  ASSERT_EQ(timer1_ctc.Begin(1000u, CountMatch), utl::Status::Ok());
  ASSERT_EQ(timer1_ctc.Start(), utl::Status::Ok());

  TIMER1_CAPT_vect();

  EXPECT_EQ(match_calls, 1);
}

// At 1250 us the prescaler is 1, the top 19999: LedCube's 800 layers a second.
TEST_F(Timer1CtcTest, EnableCompareOfChannelAUsesOcr1aAndItsInterrupt) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kA>(1000u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR1A, 16000);
  EXPECT_TRUE(BitIsSet(TIMSK1, OCIE1A));
  EXPECT_TRUE(BitIsSet(TIFR1, OCF1A));
  EXPECT_FALSE(BitIsSet(TIMSK1, OCIE1B));
}

TEST_F(Timer1CtcTest, EnableCompareOfChannelBUsesOcr1bAndItsInterrupt) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(1000u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR1B, 16000);
  EXPECT_TRUE(BitIsSet(TIMSK1, OCIE1B));
  EXPECT_TRUE(BitIsSet(TIFR1, OCF1B));
  EXPECT_FALSE(BitIsSet(TIMSK1, OCIE1A));
}

TEST_F(Timer1CtcTest, APointAtThePeriodIsRefused) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kA>(1250u, CountCompare),
            Error::kPointOutOfRange);
}

// 268436 ms are 4294976000 clocks at 16 MHz, 8704 beyond 32 bits: cut to
// them, the point would fall within the period.
TEST_F(Timer1CtcTest, APointWhoseClocksExceed32BitsIsRefused) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kA>(268436000u, CountCompare),
            Error::kPointOutOfRange);
}

TEST_F(Timer1CtcTest, EachChannelCallsItsOwnCallback) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kA>(100u, CountMatch),
            utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(200u, CountCompare),
            utl::Status::Ok());

  TIMER1_COMPA_vect();
  TIMER1_COMPB_vect();
  TIMER1_COMPB_vect();

  EXPECT_EQ(match_calls, 1);
  EXPECT_EQ(compare_calls, 2);
}

TEST_F(Timer1CtcTest, GetCountReadsBothBytesOfTheCounter) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  TCNT1.Set(19000, true);

  EXPECT_EQ(timer().GetCount(), 19000);
}

TEST_F(Timer1CtcTest, EnableCompareAtTakesAStepOfTheSixteenBitCounter) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());

  EXPECT_EQ(timer().GetTop(), 19999);
  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(19999u, CountCompare),
            utl::Status::Ok());
  EXPECT_EQ(OCR1B, 19999);
  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(20000u, CountCompare),
            Error::kPointOutOfRange);
}

// While it runs, the period waits for the top; the point keeps its share at
// once, as the compare values are not buffered in CTC either.
TEST_F(Timer1CtcTest, SetPeriodWhileRunningKeepsTheShareOfThePoint) {
  ASSERT_EQ(timer().Begin(1250u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompareAt<Channel::kB>(10000u, CountCompare),
            utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(2500u), utl::Status::Ok());

  EXPECT_EQ(OCR1B, 20000);
  EXPECT_EQ(timer().GetTop(), 39999);
}

// The longest period has 65536 steps, one more than 16 bits hold; 64 us less
// is a step less at the prescaler of 1024.
TEST_F(Timer1CtcTest, SetPeriodKeepsTheShareOfAPointAtTheLongestPeriod) {
  ASSERT_EQ(timer().Begin(Timer1Ctc::kPeriodMax), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompareAt<Channel::kA>(65535u, CountCompare),
            utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(Timer1Ctc::kPeriodMax - 64u), utl::Status::Ok());

  EXPECT_EQ(timer().GetTop(), 65534);
  EXPECT_EQ(OCR1A, 65534);
}

// While a new period waits for the top, a point is of the new one: at 10 ms
// the prescaler is 8, so 5 ms are 10000 steps, beyond the 1 ms of before.
TEST_F(Timer1CtcTest, EnableCompareTakesThePeriodThatWaits) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  ASSERT_EQ(timer().SetPeriod(10000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(5000u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR1B, 10000);
}

}  // namespace
}  // namespace atmega_timer
