// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * Ctc on the registers of Timer2 in test/mock/avr/io.h, at the Uno's 16 MHz:
 * each test makes a timer of its own, on registers set back to those after a
 * reset. What every mode does alike, its states and its errors,
 * PhaseCorrectPwmTest shows; here what CTC does otherwise.
 */

#include "atmega_timer/Modes/ctc.h"

#include <Utl.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <gtest/gtest.h>
#include <stdint.h>
#include <util/atomic.h>
#include <utl/attributes.h>
#include <utl/bit.h>
#include <utl/result.h>
#include <utl/status.h>

#include <string>

#include "Arduino.h"
#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/core.h"
#include "atmega_timer/Timer2/timer2_traits.h"
#include "test/pins.h"
#include "test/printers.h"  // IWYU pragma: keep

namespace atmega_timer {
namespace {

using Timer = Ctc<Timer2Traits>;
using TimeType = Timer::TimeType;

// The bits of TCCR2B that select the clock.
constexpr uint8_t kClockSelectMask{0x07};

int match_calls{0};
int compare_calls{0};

void CountMatch() { ++match_calls; }

void CountCompare() { ++compare_calls; }

// The timer of a test whose interrupt moves the point, for MovePoint().
Timer* moving_timer{nullptr};

// An interrupt that moves the point of channel B to step 50.
void MovePoint() {
  utl::Discard(moving_timer->EnableCompareAt<Channel::kB>(50u, CountCompare));
}

bool BitIsSet(uint8_t reg, unsigned bit) {
  return utl::Bit<uint8_t>::ReadBit(reg, static_cast<uint8_t>(bit));
}

uint8_t ClockSelect() {
  return utl::Bit<uint8_t>::ReadBitGroup(TCCR2B, kClockSelectMask);
}

void ResetTimer2() {
  TCCR2A = 0;
  TCCR2B = 0;
  OCR2A = 0;
  OCR2B = 0;
  TIMSK2 = 0;
  TIFR2 = 0;
  TCNT2.Set(0, true);
  mock_pin_mode.fill(INPUT);
  match_calls = 0;
  compare_calls = 0;
}

class CtcTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // The callback of a compare is the channel's, not the object's: one test
    // must not leave it to the next.
    timer().DisableCompare<Channel::kB>();
    ResetTimer2();
  }

  Timer& timer() { return timer_; }

 private:
  Timer timer_;
};

TEST_F(CtcTest, BeginSetsCtcWithoutAClock) {
  TCCR2A = 0xFF;
  TCCR2B = 0xFF;

  EXPECT_EQ(timer().Begin(), utl::Status::Ok());

  // Mode 2 is WGM21 alone, with OCR2A as the top; no output yet.
  EXPECT_EQ(TCCR2A, 0x02);
  EXPECT_EQ(TCCR2B, 0x00);
}

TEST_F(CtcTest, TheLongestPeriodIsAbout16Milliseconds) {
  // 256 steps once at 16 MHz / 1024, half of phase correct PWM.
  EXPECT_EQ(Timer::kPeriodMax, 16384u);
}

TEST_F(CtcTest, TheLongestPeriodCountsEveryValueOfTheCounter) {
  ASSERT_EQ(timer().Begin(Timer::kPeriodMax), utl::Status::Ok());

  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_EQ(OCR2A, 255);
  EXPECT_EQ(ClockSelect(), 7);
}

TEST_F(CtcTest, APeriodBeyondTheLongestIsRefused) {
  EXPECT_EQ(timer().Begin(static_cast<TimeType>(Timer::kPeriodMax + 1u)),
            Error::kPeriodOutOfRange);

  EXPECT_EQ(timer().GetState(), State::kNotBegun);
}

// Far beyond, no prescaler lets the period fit the counter.
TEST_F(CtcTest, APeriodBeyondEveryPrescalerIsRefused) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().SetPeriod(65535u), Error::kPeriodOutOfRange);

  EXPECT_EQ(OCR2A, 249);
}

TEST_F(CtcTest, APeriodOfZeroIsRefused) {
  EXPECT_EQ(timer().Begin(0u), Error::kPeriodOutOfRange);

  EXPECT_EQ(timer().GetState(), State::kNotBegun);
}

struct PeriodCase {
  char const* name;
  TimeType period;
  uint8_t top;
  uint8_t clock_select;
};

class CtcPeriodTest : public ::testing::TestWithParam<PeriodCase> {
 protected:
  void SetUp() override { ResetTimer2(); }

  Timer& timer() { return timer_; }

 private:
  Timer timer_;
};

// The period is (OCR2A + 1) * prescaler / 16 MHz: from 0 up to OCR2A.
TEST_P(CtcPeriodTest, SetsTheTopAndTheSmallestPrescaler) {
  ASSERT_EQ(timer().Begin(GetParam().period), utl::Status::Ok());

  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_EQ(OCR2A, GetParam().top);
  EXPECT_EQ(ClockSelect(), GetParam().clock_select);
}

INSTANTIATE_TEST_SUITE_P(
    EachPrescaler, CtcPeriodTest,
    ::testing::Values(PeriodCase{"By1", 10u, 159, 1},
                      PeriodCase{"By1AtItsLongest", 16u, 255, 1},
                      PeriodCase{"By8", 17u, 33, 2},
                      PeriodCase{"By32", 500u, 249, 3},
                      PeriodCase{"By64", 1000u, 249, 4},
                      PeriodCase{"By128", 2000u, 249, 5},
                      PeriodCase{"By256", 4000u, 249, 6},
                      PeriodCase{"By1024", 10000u, 155, 7}),
    [](::testing::TestParamInfo<PeriodCase> const& period_case) {
      return std::string{period_case.param.name};
    });

TEST_F(CtcTest, EnableToggleOfChannelBTogglesOc2bAtTheBottom) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR2B = 200;

  EXPECT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[kOc2bPin], OUTPUT);
  EXPECT_TRUE(BitIsSet(TCCR2A, COM2B0));
  EXPECT_FALSE(BitIsSet(TCCR2A, COM2B1));
  // At 0 the counter is in every period, whatever its top.
  EXPECT_EQ(OCR2B, 0);
}

TEST_F(CtcTest, EnableToggleOfChannelATogglesOc2aAtTheTop) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableToggle<Channel::kA>(), utl::Status::Ok());

  EXPECT_EQ(mock_pin_mode[kOc2aPin], OUTPUT);
  EXPECT_TRUE(BitIsSet(TCCR2A, COM2A0));
  EXPECT_FALSE(BitIsSet(TCCR2A, COM2A1));
  // OCR2A is the top, which the toggle leaves as it is.
  EXPECT_EQ(OCR2A, 249);
}

TEST_F(CtcTest, EnableToggleIsRefusedBeforeBegin) {
  OCR2B = 7;

  EXPECT_EQ(timer().EnableToggle<Channel::kB>(), Error::kNotBegun);

  EXPECT_EQ(TCCR2A, 0);
  EXPECT_EQ(mock_pin_mode[kOc2bPin], INPUT);
  EXPECT_EQ(OCR2B, 7);
}

TEST_F(CtcTest, SetPeriodLeavesTheToggleAtTheBottom) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2A, 199);
  EXPECT_EQ(OCR2B, 0);
}

TEST_F(CtcTest, DisableToggleLeavesTheOtherChannel) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableToggle<Channel::kA>(), utl::Status::Ok());
  ASSERT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());

  timer().DisableToggle<Channel::kB>();

  EXPECT_FALSE(BitIsSet(TCCR2A, COM2B0));
  EXPECT_TRUE(BitIsSet(TCCR2A, COM2A0));
}

TEST_F(CtcTest, StartEnablesTheInterruptOfTheMatch) {
  ASSERT_EQ(timer().Begin(1000u, CountMatch), utl::Status::Ok());

  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_TRUE(BitIsSet(TIMSK2, OCIE2A));
  EXPECT_FALSE(BitIsSet(TIMSK2, TOIE2));
  // Written with a 1, which clears it.
  EXPECT_TRUE(BitIsSet(TIFR2, OCF2A));
}

TEST_F(CtcTest, TheMatchCallsTheCallback) {
  ASSERT_EQ(timer().Begin(1000u, CountMatch), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  timer().OnInterrupt();

  EXPECT_EQ(match_calls, 1);
}

// OCR2A is not buffered in CTC: a top written below the counter would let it
// run on to 255. While it counts, a new period waits for the match.
TEST_F(CtcTest, SetPeriodWhileRunningKeepsThePeriodUntilTheMatch) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  EXPECT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2A, 249);
  EXPECT_EQ(ClockSelect(), 4);
  EXPECT_TRUE(BitIsSet(TIMSK2, OCIE2A));
}

TEST_F(CtcTest, TheMatchTakesTheNewPeriod) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  timer().OnInterrupt();

  EXPECT_EQ(OCR2A, 199);
  EXPECT_EQ(ClockSelect(), 2);
  // No callback: the interrupt was for the period alone.
  EXPECT_FALSE(BitIsSet(TIMSK2, OCIE2A));
}

TEST_F(CtcTest, ReadIsRefusedUnlessRunning) {
  ASSERT_EQ(timer().Begin(100u), utl::Status::Ok());

  utl::Result<TimeType> const result{timer().Read()};

  EXPECT_EQ(result.status(), Error::kNotRunning);
}

// At 100 us the prescaler is 8: a step of the counter is 0.5 us.
TEST_F(CtcTest, ReadCountsTheStepsSinceZero) {
  ASSERT_EQ(timer().Begin(100u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  TCNT2.Set(50, true);

  utl::Result<TimeType> const result{timer().Read()};

  ASSERT_TRUE(result.IsOk());
  EXPECT_EQ(result.ValueOr(0u), 25u);
}

// The counter only counts up: one read, without waiting for a step to see
// which way it goes.
TEST_F(CtcTest, ReadTakesTheCounterAsItStands) {
  ASSERT_EQ(timer().Begin(100u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  TCNT2.Set(50, false);
  TCNT2.SetReadsPerStep(4);

  utl::Result<TimeType> const result{timer().Read()};

  ASSERT_TRUE(result.IsOk());
  EXPECT_EQ(result.ValueOr(0u), 25u);
}

// At 1 ms the prescaler is 64, a step of the counter 4 us, and the top 249.
TEST_F(CtcTest, EnableCompareSetsThePointAndEnablesItsInterrupt) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR2B, 125);
  EXPECT_TRUE(BitIsSet(TIMSK2, OCIE2B));
  // Written with a 1, which clears a match flagged before.
  EXPECT_TRUE(BitIsSet(TIFR2, OCF2B));
  // No pin: the channel gives an interrupt, not an output.
  EXPECT_EQ(TCCR2A, 0x02);
  EXPECT_EQ(mock_pin_mode[kOc2bPin], INPUT);
}

TEST_F(CtcTest, TheCompareMatchCallsItsCallback) {
  ASSERT_EQ(timer().Begin(1000u, CountMatch), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());

  TIMER2_COMPB_vect();

  EXPECT_EQ(compare_calls, 1);
  EXPECT_EQ(match_calls, 0);
}

TEST_F(CtcTest, APointAtTheBottomIsTaken) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR2B = 7;

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(0u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR2B, 0);
}

// 996 us are 249 steps, the top: the last step of the period.
TEST_F(CtcTest, APointAtTheLastStepIsTaken) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(996u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR2B, 249);
}

TEST_F(CtcTest, APointAtThePeriodIsRefused) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR2B = 7;

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(1000u, CountCompare),
            Error::kPointOutOfRange);

  EXPECT_EQ(OCR2B, 7);
  EXPECT_FALSE(BitIsSet(TIMSK2, OCIE2B));
}

TEST_F(CtcTest, EnableCompareIsRefusedBeforeBegin) {
  EXPECT_EQ(timer().EnableCompare<Channel::kB>(0u, CountCompare),
            Error::kNotBegun);

  EXPECT_EQ(TIMSK2, 0);
}

TEST_F(CtcTest, EnableCompareIsRefusedWithoutACallback) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(500u, nullptr),
            Error::kNoCallback);

  EXPECT_EQ(TIMSK2, 0);
}

TEST_F(CtcTest, EnableCompareIsRefusedOnAChannelThatToggles) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            Error::kChannelTaken);

  EXPECT_EQ(OCR2B, 0);
  EXPECT_FALSE(BitIsSet(TIMSK2, OCIE2B));
}

TEST_F(CtcTest, EnableToggleIsRefusedOnAChannelWithACompare) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(timer().EnableToggle<Channel::kB>(), Error::kChannelTaken);

  EXPECT_EQ(OCR2B, 125);
  EXPECT_FALSE(BitIsSet(TCCR2A, COM2B0));
  EXPECT_EQ(mock_pin_mode[kOc2bPin], INPUT);
}

TEST_F(CtcTest, EnableCompareMovesThePointOfACompare) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountMatch),
            utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompare<Channel::kB>(100u, CountCompare),
            utl::Status::Ok());
  TIMER2_COMPB_vect();

  EXPECT_EQ(OCR2B, 25);
  EXPECT_EQ(compare_calls, 1);
  EXPECT_EQ(match_calls, 0);
}

TEST_F(CtcTest, DisableCompareTurnsItsInterruptOffAndForgetsItsCallback) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());

  timer().DisableCompare<Channel::kB>();
  // A match flagged before the interrupt went off.
  TIMER2_COMPB_vect();

  EXPECT_FALSE(BitIsSet(TIMSK2, OCIE2B));
  EXPECT_EQ(compare_calls, 0);
}

TEST_F(CtcTest, AChannelWhoseCompareIsDisabledToggles) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());
  timer().DisableCompare<Channel::kB>();

  EXPECT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());
}

TEST_F(CtcTest, GetTopIsTheLastStepOfThePeriod) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().GetTop(), 249);
}

// In steps of the counter, as GetTop() and EnableCompareAt() take them: no
// division, for an interrupt to compare with a point it set.
TEST_F(CtcTest, GetCountIsTheStepOfTheCounter) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().Start(), utl::Status::Ok());
  TCNT2.Set(200, true);

  EXPECT_EQ(timer().GetCount(), 200);
}

TEST_F(CtcTest, EnableCompareAtTakesAStepOfTheCounter) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(200u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR2B, 200);
  EXPECT_TRUE(BitIsSet(TIMSK2, OCIE2B));
  EXPECT_TRUE(BitIsSet(TIFR2, OCF2B));
}

TEST_F(CtcTest, EnableCompareAtTakesTheTop) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(249u, CountCompare),
            utl::Status::Ok());

  EXPECT_EQ(OCR2B, 249);
}

TEST_F(CtcTest, EnableCompareAtRefusesAStepBeyondTheTop) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());

  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(250u, CountCompare),
            Error::kPointOutOfRange);

  EXPECT_FALSE(BitIsSet(TIMSK2, OCIE2B));
}

TEST_F(CtcTest, EnableCompareAtIsRefusedAsEnableCompareIs) {
  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(0u, CountCompare),
            Error::kNotBegun);
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(0u, nullptr),
            Error::kNoCallback);
  ASSERT_EQ(timer().EnableToggle<Channel::kB>(), utl::Status::Ok());
  EXPECT_EQ(timer().EnableCompareAt<Channel::kB>(0u, CountCompare),
            Error::kChannelTaken);
}

// 125 of the 250 steps at 1 ms are 100 of the 200 at 100 us.
TEST_F(CtcTest, SetPeriodKeepsTheShareOfThePoint) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2B, 100);
}

// The last step of the old period is the last of the new one.
TEST_F(CtcTest, SetPeriodKeepsAPointAtTheTopAtTheTop) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompareAt<Channel::kB>(249u, CountCompare),
            utl::Status::Ok());

  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2B, 199);
}

// A channel without a compare has no point to keep: its compare value stays.
TEST_F(CtcTest, SetPeriodLeavesAChannelWithoutACompare) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  OCR2B = 125;

  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2B, 125);
}

// An interrupt that moves the point while SetPeriod() divides keeps its step,
// which is of the new top already.
TEST_F(CtcTest, SetPeriodKeepsAPointThatAnInterruptMovedMeanwhile) {
  ASSERT_EQ(timer().Begin(1000u), utl::Status::Ok());
  ASSERT_EQ(timer().EnableCompare<Channel::kB>(500u, CountCompare),
            utl::Status::Ok());
  moving_timer = &timer();
  MockInterruptBeforeAtomicBlock() = MovePoint;

  ASSERT_EQ(timer().SetPeriod(100u), utl::Status::Ok());

  EXPECT_EQ(OCR2B, 50);
}

}  // namespace
}  // namespace atmega_timer
