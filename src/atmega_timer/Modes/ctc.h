// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Ctc, a periodic interrupt, a toggle on each channel and a time readout
 *        on a Timer/Counter of the AVR in CTC.
 *
 * The counter runs from 0 up to the top and starts at 0 again: the period sets
 * the top and the prescaler; the match at the top calls the callback; and each
 * channel toggles its pin once a period, or calls a function of its own at a
 * point of the period.
 */

#ifndef ATMEGATIMER_SRC_ATMEGA_TIMER_MODES_CTC_H_
#define ATMEGATIMER_SRC_ATMEGA_TIMER_MODES_CTC_H_

#include <Arduino.h>
#include <stdint.h>
#include <util/atomic.h>

#include "atmega_timer/Bit.h"
#include "atmega_timer/Modes/core.h"
#include "atmega_timer/attributes.h"
#include "atmega_timer/status.h"

namespace atmega_timer {

namespace internal {

/*! \cond */
/*
 * The clocks of the longest period in CTC: every value of the counter once,
 * at the largest prescaler. In 64 bits, as a 16-bit counter at 1024 times
 * 1000 does not fit 32; only the compiler computes it.
 */
template <typename Counter>
constexpr uint64_t LongestCtcPeriodInClocks(uint8_t shift_largest) {
  return Bit<uint64_t>::ShiftUp(CounterValues<Counter>(), shift_largest);
}
/*! \endcond */

}  // namespace internal

/*!
 * \brief A periodic interrupt, a toggle on each channel and a time readout on a
 *        Timer/Counter in CTC: mode 12 on Timer1, mode 2 on Timer2.
 *
 * The counter counts the period once, rather than up and down as in
 * PhaseCorrectPwm: twice the resolution, half the longest period, and Read()
 * without a wait; but no PWM. What it shares with every mode, Begin(), Start()
 * and the rest, comes from internal::Core. A sketch uses the one that
 * timer1_ctc.h or timer2_ctc.h gives, timer1_ctc or timer2_ctc, and not timer1
 * or timer2 beside it: a sketch with both objects of one timer fails to link.
 *
 * \tparam Traits The Timer/Counter, as Timer2Traits gives it, with `CtcMode`,
 *                as internal::Core takes it as `Mode`, and its
 *                `kFirstOwnCompare`, the first channel whose compare value is
 *                not the top
 */
template <typename Traits>
class Ctc
    : public internal::Core<Ctc<Traits>, Traits, typename Traits::CtcMode> {
  using Base = internal::Core<Ctc<Traits>, Traits, typename Traits::CtcMode>;
  // Base takes kPeriodMax, kStepsMax, TopOf() and ApplyChannels() from here.
  friend Base;

 public:
  /*! \brief A time in microseconds, long enough for kPeriodMax. */
  using TimeType = typename Base::TimeType;

  /*! \brief A step of the counter: 8 bits on Timer2, 16 on the others. */
  using Counter = typename Traits::Counter;

  /*!
   * \brief The longest period, in microseconds: every step of the counter once
   *        at the largest prescaler, rounded down. At 16 MHz 16384 on Timer2,
   *        4194304 on Timer1.
   */
  static constexpr TimeType kPeriodMax{static_cast<TimeType>(
      (internal::LongestCtcPeriodInClocks<typename Traits::Counter>(
           Traits::kShiftLargest) *
       internal::kMicrosecondsPerMillisecond) /
      internal::kClocksPerMillisecond)};

  /*!
   * \brief Toggles the pin of a channel once a period: channel B of Timer2 on
   *        pin 3 of the Uno, pin 9 of the Mega.
   *
   * A square wave at half the frequency of the period, high for one period and
   * low for the next, made by the timer without the CPU. It breaks
   * analogWrite() on that pin. Channel A of Timer2 toggles at the top, as
   * OCR2A is the top; every other channel at 0, which the counter passes in
   * every period, whatever the period.
   *
   * \code{.cpp}
   * atmega_timer::Discard(
   *     atmega_timer::timer2_ctc.EnableToggle<atmega_timer::Channel::kB>());
   * \endcode
   *
   * \tparam Which The channel; one the timer does not have does not compile
   * \return Error::kNotBegun, or Error::kChannelTaken where the channel has a
   *         compare of EnableCompare()
   */
  template <Channel Which>
  ATMEGATIMER_NODISCARD Status EnableToggle() {
    static_assert(Base::HasChannel(Which), "the timer has no such channel");
    if (this->GetState() == State::kNotBegun) {
      return Error::kNotBegun;
    }
    if (CompareIsOn<Which>(OwnCompare<HasACompareOfItsOwn(Which)>{})) {
      return Error::kChannelTaken;
    }
    MatchAtTheBottom<Which>(OwnCompare<HasACompareOfItsOwn(Which)>{});
    pinMode(CompareOutputOf<Which>::kPin, OUTPUT);
    Base::SetBit(Traits::Tccra(), CompareOutputOf<Which>::kToggleBit);
    return Error::kOk;
  }

  /*!
   * \brief Stops the toggle of a channel; the pin is a plain output again, at
   *        the level of its bit in its PORT register.
   * \tparam Which The channel; one the timer does not have does not compile
   */
  template <Channel Which>
  void DisableToggle() {
    static_assert(Base::HasChannel(Which), "the timer has no such channel");
    Base::ClearBit(Traits::Tccra(), CompareOutputOf<Which>::kToggleBit);
  }

  /*!
   * \brief Calls a function at a point of the period, by the compare match
   *        interrupt of a channel: a second event within the period, as a
   *        software PWM on any pin.
   *
   * The point is rounded down to a step of the counter. A channel either
   * toggles or has a compare. Called again, it moves the point and takes the
   * function; a match flagged and not yet served is dropped. SetPeriod() keeps
   * the share of the period the point is at, rounded down; the point moves at
   * once, while the new period comes at the top, so in that one period it may
   * come twice or not at all. An interrupt that moves the point every period
   * takes EnableCompareAt(), which does not divide.
   *
   * \code{.cpp}
   * void OnHalf() {
   *   // in the interrupt, half a period after the callback of Begin()
   * }
   *
   * atmega_timer::Discard(
   *     atmega_timer::timer1_ctc.EnableCompare<atmega_timer::Channel::kB>(
   *         500, OnHalf));
   * \endcode
   *
   * \tparam Which The channel; one the timer does not have, or whose compare
   *               value is the top, as channel A of Timer2, does not compile
   * \param point The point in microseconds from the start of the period
   * \param callback What the interrupt calls at the point
   * \return Error::kNotBegun, Error::kNoCallback for nullptr,
   *         Error::kChannelTaken where the channel toggles, or
   *         Error::kPointOutOfRange for a point at or beyond the period
   */
  template <Channel Which>
  ATMEGATIMER_NODISCARD Status EnableCompare(TimeType point,
                                             Callback callback) {
    static_assert(Base::HasChannel(Which), "the timer has no such channel");
    static_assert(HasACompareOfItsOwn(Which),
                  "the channel's compare value is the top");
    // A point beyond the longest period is beyond every step, and its clocks
    // would not fit 32 bits.
    uint32_t step{kStepsMax};
    if (point <= kPeriodMax) {
      step = Bit<uint32_t>::ShiftDown(
          internal::PeriodInClocks(point),
          Traits::ShiftOf(this->period_clock_select()));
    }
    return ArmCompare<Which>(step, callback);
  }

  /*!
   * \brief Calls a function at a step of the counter, by the compare match
   *        interrupt of a channel, as EnableCompare() does at a point in
   *        microseconds; without a division, for an interrupt that moves the
   *        point within the period.
   *
   * \tparam Which The channel, as for EnableCompare()
   * \param step The step of the counter, from 0 to GetTop()
   * \param callback What the interrupt calls at the step
   * \return Error::kNotBegun, Error::kNoCallback for nullptr,
   *         Error::kChannelTaken where the channel toggles, or
   *         Error::kPointOutOfRange for a step beyond GetTop()
   */
  template <Channel Which>
  ATMEGATIMER_NODISCARD Status EnableCompareAt(Counter step,
                                               Callback callback) {
    static_assert(Base::HasChannel(Which), "the timer has no such channel");
    static_assert(HasACompareOfItsOwn(Which),
                  "the channel's compare value is the top");
    return ArmCompare<Which>(step, callback);
  }

  /*!
   * \brief Turns the compare of a channel off and forgets its function, so that
   *        the channel may toggle.
   * \tparam Which The channel, as for EnableCompare()
   */
  template <Channel Which>
  void DisableCompare() {
    static_assert(Base::HasChannel(Which), "the timer has no such channel");
    static_assert(HasACompareOfItsOwn(Which),
                  "the channel's compare value is the top");
    // In one block, as ArmCompare() writes them.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      Base::ClearBit(Traits::Timsk(),
                     CompareOutputOf<Which>::kCompareInterruptBit);
      CompareOutputOf<Which>::CompareCallback() = nullptr;
    }
  }

  /*!
   * \brief The last step of the period, at which the counter starts at 0 again;
   *        where a new period waits for it, the new one's.
   */
  Counter GetTop() const { return this->top(); }

  /*!
   * \brief The step the counter is at, from 0 to GetTop().
   * \details In steps, as EnableCompareAt() takes them, so that an interrupt
   *          compares it with a point without a division, as Read() makes.
   */
  Counter GetCount() const { return Base::Load(Traits::Tcnt()); }

  /*!
   * \brief The time since the counter was last at 0, in steps of the prescaled
   *        clock.
   * \return The time in microseconds, or Error::kNotRunning
   */
  ATMEGATIMER_NODISCARD Result<TimeType> Read() {
    if (this->GetState() != State::kRunning) {
      return Error::kNotRunning;
    }
    uint32_t const steps{Base::Load(Traits::Tcnt())};
    // The time is below kPeriodMax, which TimeType holds.
    uint32_t const clocks{
        Bit<uint32_t>::ShiftUp(steps, Traits::ShiftOf(this->clock_select()))};
    return static_cast<TimeType>(internal::MicrosecondsOf(clocks));
  }

 private:
  using ClockSelect = typename Base::ClockSelect;
  using Mode = typename Traits::CtcMode;

  template <Channel Which>
  using CompareOutputOf = typename Base::template CompareOutputOf<Which>;

  template <uint8_t Index>
  using ChannelIndex = typename Base::template ChannelIndex<Index>;

  // The most steps of a period, for Base: every value of the counter once.
  static constexpr uint32_t kStepsMax{internal::CounterValues<Counter>()};

  // Whether the compare value of a channel is its own, rather than the top.
  static constexpr bool HasACompareOfItsOwn(Channel which) {
    return static_cast<uint8_t>(which) >=
           static_cast<uint8_t>(Mode::kFirstOwnCompare);
  }

  // HasACompareOfItsOwn() as a type, to choose an overload when compiling: a
  // channel whose compare value is the top has no Compare() of its own.
  template <bool Own>
  struct OwnCompare {};

  // A channel's own compare value at 0, which the counter passes in every
  // period, whatever the period.
  template <Channel Which>
  static void MatchAtTheBottom(OwnCompare<true> /*own*/) {
    Base::Store(CompareOutputOf<Which>::Compare(), 0u);
  }

  // A channel whose compare value is the top matches there.
  template <Channel Which>
  static void MatchAtTheBottom(OwnCompare<false> /*own*/) {}

  // Whether the compare match interrupt of a channel is on.
  template <Channel Which>
  static bool CompareIsOn(OwnCompare<true> /*own*/) {
    return Bit<uint8_t>::ReadBit(Traits::Timsk(),
                                 CompareOutputOf<Which>::kCompareInterruptBit);
  }

  // A channel whose compare value is the top has no compare of its own.
  template <Channel Which>
  static bool CompareIsOn(OwnCompare<false> /*own*/) {
    return false;
  }

  /*
   * The step and the callback of a channel's compare, and its interrupt on;
   * the step in 32 bits, so that one beyond the counter is refused rather than
   * cut.
   */
  template <Channel Which>
  Status ArmCompare(uint32_t step, Callback callback) {
    if (this->GetState() == State::kNotBegun) {
      return Error::kNotBegun;
    }
    if (callback == nullptr) {
      return Error::kNoCallback;
    }
    if (Bit<uint8_t>::ReadBit(Traits::Tccra(),
                              CompareOutputOf<Which>::kToggleBit)) {
      return Error::kChannelTaken;
    }
    if (step > this->top()) {
      return Error::kPointOutOfRange;
    }
    /*
     * In one block: no interrupt between the bytes of the pointer, nor between
     * the read and the write of TIMSKn, whose bits an interrupt that moves
     * another channel's compare writes as well.
     */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      CompareOutputOf<Which>::CompareCallback() = callback;
      CompareOutputOf<Which>::Compare() = static_cast<Counter>(step);
      // A flag is cleared by writing 1 to it: a match flagged before would
      // call the callback at once.
      Traits::Tifr() =
          Bit<uint8_t>::ToMask(CompareOutputOf<Which>::kCompareFlagBit);
      Base::SetBit(Traits::Timsk(),
                   CompareOutputOf<Which>::kCompareInterruptBit);
    }
    return Error::kOk;
  }

  /*
   * The top for a period, and in clock_select the smallest prescaler that lets
   * it fit the counter; 0 for a period too short for two steps, or too long.
   * The counter counts from 0 to the top, one step more than the top.
   */
  static Counter TopOf(TimeType period, ClockSelect& clock_select) {
    uint32_t const clocks{internal::PeriodInClocks(period)};
    clock_select = Base::SmallestClockSelectFor(clocks);
    if (clock_select == ClockSelect::kNoClock) {
      return 0u;
    }
    uint32_t const steps{
        Bit<uint32_t>::ShiftDown(clocks, Traits::ShiftOf(clock_select))};
    // No step at all: a period of 0, or of 1 us below 1 MHz.
    if (steps == 0u) {
      return 0u;
    }
    return static_cast<Counter>(steps - 1u);
  }

  /*
   * For Base when the period changes: a compare keeps its share of the period.
   * A toggle matches at 0 or at the top, which follow the period by
   * themselves.
   */
  void ApplyChannels(Counter old_top) {
    KeepTheShares(old_top, ChannelIndex<0u>{});
  }

  // The share of each channel's compare, from the one at Index on.
  template <uint8_t Index>
  void KeepTheShares(Counter old_top, ChannelIndex<Index> /*index*/) {
    constexpr Channel kWhich{static_cast<Channel>(
        static_cast<uint8_t>(Mode::kFirstChannel) + Index)};
    KeepTheShare<kWhich>(old_top, OwnCompare<HasACompareOfItsOwn(kWhich)>{});
    KeepTheShares(old_top, ChannelIndex<static_cast<uint8_t>(Index + 1u)>{});
  }

  // Past the last channel: chosen over the template, as it is no template.
  void KeepTheShares(Counter /*old_top*/,
                     ChannelIndex<Mode::kChannelCount> /*end*/) {}

  /*
   * The step of a compare at the same share of the new period, rounded down,
   * so below its steps. The steps of a period are one more than its top, in 32
   * bits: 65536 does not fit 16, and 65535 times 65536 does fit 32.
   */
  template <Channel Which>
  void KeepTheShare(Counter old_top, OwnCompare<true> own) {
    if (!CompareIsOn<Which>(own)) {
      return;
    }
    uint32_t const old_steps{static_cast<uint32_t>(old_top) + 1u};
    uint32_t const new_steps{static_cast<uint32_t>(this->top()) + 1u};
    Counter const step{Base::Load(CompareOutputOf<Which>::Compare())};
    Counter const kept{static_cast<Counter>((step * new_steps) / old_steps)};
    /*
     * The division with the interrupts on, some 600 clocks on the AVR; written
     * only where no interrupt moved the point meanwhile, whose step is of the
     * new top already.
     */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      if (CompareOutputOf<Which>::Compare() == step) {
        CompareOutputOf<Which>::Compare() = kept;
      }
    }
  }

  // A channel whose compare value is the top has no share to keep.
  template <Channel Which>
  void KeepTheShare(Counter /*old_top*/, OwnCompare<false> /*own*/) {}
};

/*! \cond */
// The definition C++11 needs for a static constexpr member that is used by
// reference.
template <typename Traits>
constexpr typename Ctc<Traits>::TimeType Ctc<Traits>::kPeriodMax;
/*! \endcond */

}  // namespace atmega_timer

#endif  // ATMEGATIMER_SRC_ATMEGA_TIMER_MODES_CTC_H_
