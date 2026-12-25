// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief Error, why a call of a timer was refused: the codes of the library's
 *        group of Utl's errors.
 */

#ifndef ATMEGATIMER_SRC_ATMEGA_TIMER_ERROR_H_
#define ATMEGATIMER_SRC_ATMEGA_TIMER_ERROR_H_

#include <Utl.h>
#include <avr/pgmspace.h>
#include <stdint.h>
#include <utl/error_group.h>

namespace atmega_timer {

/*!
 * \brief Why a call did not do what it was asked: the codes of the library's
 *        group, `atmega_timer`.
 *
 * A call that can refuse returns a `utl::Status`, or a `utl::Result` where it
 * has a value to give, which holds one of these when it refuses. A code
 * converts to each of them by itself, so a sketch compares with it as it is:
 *
 * \code{.cpp}
 * if (atmega_timer::timer2.SetPeriod(50000) ==
 *     atmega_timer::Error::kPeriodOutOfRange) {
 *   ...
 * }
 * \endcode
 *
 * An error prints as its code, `atmega_timer: 5`, and in words once the sketch
 * has called UseErrorMessages().
 */
enum class Error : uint8_t {
  kNotBegun,         /*!< Begin() has not been called. */
  kBegunAlready,     /*!< Begin() has been called already. */
  kRunning,          /*!< The timer runs already. */
  kNotRunning,       /*!< The timer does not run. */
  kNotStopped,       /*!< The timer was not stopped by Stop(). */
  kPeriodOutOfRange, /*!< The period is not in range, see SetPeriod(). */
  kNoCallback,       /*!< The callback is nullptr. */
  kDutyOutOfRange,   /*!< The duty is above kDutyMax. */
  kPointOutOfRange,  /*!< The point lies at or beyond the period. */
  kChannelTaken,     /*!< The channel toggles or has a compare already. */
  kCount             /*!< No code: the number of codes, for utl::ErrorTable. */
};

/*!
 * \brief The name of the group, `"atmega_timer"`, in flash; its address is the
 *        group.
 */
// A declaration of a text in a C array, as coding-style.md T-20 keeps one,
// defined once in Error.cpp, as utl::ErrorGroup asks; there it is constexpr, so
// it is initialized at compile time (M-4).
// NOLINTNEXTLINE(modernize-avoid-c-arrays,bugprone-dynamic-static-initializers)
extern char const kErrorGroup[] PROGMEM;

/*!
 * \brief The entries of the codes, in flash: 3 bytes each, and one for kCount.
 */
// Initialized at compile time, as kErrorGroup is (M-4).
// NOLINTNEXTLINE(bugprone-dynamic-static-initializers)
extern utl::ErrorTable<Error> const kErrors PROGMEM;

/*!
 * \brief Returns the table of the codes, for the argument-dependent lookup by
 *        which a code converts to a `utl::Error`.
 */
constexpr utl::ErrorTable<Error> const& GetErrorTable(Error /*code*/) {
  return kErrors;
}

/*!
 * \brief Turns on the texts of the errors: from then on an error prints as
 *        `atmega_timer: period out of range`, not as `atmega_timer: 5`.
 *
 * \code{.cpp}
 * void setup() {
 *   Serial.begin(115200);
 *   atmega_timer::UseErrorMessages();
 *   utl::Status const status{atmega_timer::timer2.Begin(50000)};
 *   status.PrintTo(Serial);  // atmega_timer: period out of range
 * }
 * \endcode
 *
 * Once is enough. A sketch that never calls it pays nothing for the texts.
 */
void UseErrorMessages();

}  // namespace atmega_timer

#endif  // ATMEGATIMER_SRC_ATMEGA_TIMER_ERROR_H_
