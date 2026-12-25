// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*!
 * \file
 * \brief The header a sketch includes, before any other of the library.
 *
 * It includes all of the library. arduino-cli finds a library only by a
 * header that lies directly in its `src/`, not by one in a folder below, and
 * it goes through a sketch's includes in order. Once this header has found
 * the library, `src/` is on the include path, and a header below it can be
 * included by its path in every file after it.
 *
 * \code{.cpp}
 * #include <AtmegaTimer.h>
 *
 * void OnTick() { ... }  // every millisecond
 *
 * void setup() {
 *   utl::Discard(atmega_timer::timer2.Begin(1000, OnTick));
 *   utl::Discard(atmega_timer::timer2.Start());
 * }
 * \endcode
 */

/*
 * The name is the library's, as Arduino expects, not lower case as Google's.
 * The export pragmas tell clang-tidy's include-cleaner that this header
 * provides what it includes.
 */

#ifndef ATMEGATIMER_SRC_ATMEGATIMER_H_
#define ATMEGATIMER_SRC_ATMEGATIMER_H_

#include <Utl.h>             // IWYU pragma: export
#include <utl/attributes.h>  // IWYU pragma: export

#include "atmega_timer/Error.h"                    // IWYU pragma: export
#include "atmega_timer/Modes/core.h"               // IWYU pragma: export
#include "atmega_timer/Modes/ctc.h"                // IWYU pragma: export
#include "atmega_timer/Modes/phase_correct_pwm.h"  // IWYU pragma: export
#include "atmega_timer/Timer1/timer1.h"            // IWYU pragma: export
#include "atmega_timer/Timer1/timer1_ctc.h"        // IWYU pragma: export
#include "atmega_timer/Timer1/timer1_traits.h"     // IWYU pragma: export
#include "atmega_timer/Timer16/timer16_traits.h"   // IWYU pragma: export
#include "atmega_timer/Timer2/timer2.h"            // IWYU pragma: export
#include "atmega_timer/Timer2/timer2_ctc.h"        // IWYU pragma: export
#include "atmega_timer/Timer2/timer2_traits.h"     // IWYU pragma: export
#include "atmega_timer/Timer3/timer3.h"            // IWYU pragma: export
#include "atmega_timer/Timer3/timer3_ctc.h"        // IWYU pragma: export
#include "atmega_timer/Timer3/timer3_traits.h"     // IWYU pragma: export
#include "atmega_timer/Timer4/timer4.h"            // IWYU pragma: export
#include "atmega_timer/Timer4/timer4_ctc.h"        // IWYU pragma: export
#include "atmega_timer/Timer4/timer4_traits.h"     // IWYU pragma: export
#include "atmega_timer/Timer5/timer5.h"            // IWYU pragma: export
#include "atmega_timer/Timer5/timer5_ctc.h"        // IWYU pragma: export
#include "atmega_timer/Timer5/timer5_traits.h"     // IWYU pragma: export

#endif  // ATMEGATIMER_SRC_ATMEGATIMER_H_
