// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
// How GoogleTest prints a Status, an Error and a State that an expectation
// did not meet: by name, rather than as the bytes of an object.

#ifndef ATMEGATIMER_TEST_PRINTERS_H_
#define ATMEGATIMER_TEST_PRINTERS_H_

#include <Arduino.h>
#include <Utl.h>
#include <stddef.h>
#include <stdint.h>
#include <utl/status.h>

#include <ostream>
#include <string>

#include "atmega_timer/Error.h"
#include "atmega_timer/Modes/core.h"

namespace atmega_timer {

// A Print that keeps what is printed.
class PrintToText : public Print {
 public:
  size_t write(uint8_t c) override {
    text_.push_back(static_cast<char>(c));
    return 1u;
  }

  [[nodiscard]] std::string const& text() const { return text_; }

 private:
  std::string text_;
};

// What a sketch prints of a status, or of a code, which converts to one.
inline std::string TextOf(utl::Status const& status) {
  PrintToText out;
  status.PrintTo(out);
  return out.text();
}

// GoogleTest finds these by their name, in the namespace of the type.
// NOLINTNEXTLINE(readability-identifier-naming)
inline void PrintTo(Error error, std::ostream* out) { *out << TextOf(error); }

// NOLINTNEXTLINE(readability-identifier-naming)
inline void PrintTo(State state, std::ostream* out) {
  switch (state) {
    case State::kNotBegun:
      *out << "not begun";
      break;
    case State::kIdle:
      *out << "idle";
      break;
    case State::kRunning:
      *out << "running";
      break;
    case State::kStopped:
      *out << "stopped";
      break;
  }
}

}  // namespace atmega_timer

namespace utl {

// NOLINTNEXTLINE(readability-identifier-naming)
inline void PrintTo(Status const& status, std::ostream* out) {
  *out << atmega_timer::TextOf(status);
}

}  // namespace utl

#endif  // ATMEGATIMER_TEST_PRINTERS_H_
