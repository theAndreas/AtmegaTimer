// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * The part of the Arduino core that AtmegaTimer uses, for the tests on the
 * host: pinMode(), which records the mode of each pin for the tests to read;
 * and __FlashStringHelper, F(), Print and Stream, which Utl takes. The host
 * has no separate flash, so a text "in flash" is a text in RAM here. The
 * core's constants are macros; here they are constants by the same names,
 * which is all the library needs. Extend it as the library comes to use more
 * of the core.
 */

#ifndef ATMEGATIMER_TEST_MOCK_ARDUINO_H_
#define ATMEGATIMER_TEST_MOCK_ARDUINO_H_

#include <stddef.h>
#include <stdint.h>
#include <string.h>  // The core includes it, for memset() and memcpy()

#include <array>

// The core's names.
// NOLINTBEGIN(readability-identifier-naming)
constexpr uint8_t INPUT{0x0};
constexpr uint8_t OUTPUT{0x1};

// The core's function, which records the mode.
void pinMode(uint8_t pin, uint8_t mode);
// NOLINTEND(readability-identifier-naming)

// The mode pinMode() last set for each of the Mega's 70 pins, of which the
// Uno has the first 20, INPUT after a reset.
extern std::array<uint8_t, 70> mock_pin_mode;

// The core's name, reserved as it is: the library takes this very type.
class __FlashStringHelper;  // NOLINT(bugprone-reserved-identifier)

// The core's macros, as it defines them.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define PSTR(text) (text)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(text) (reinterpret_cast<__FlashStringHelper const*>(PSTR(text)))

// As the core's Print: write() is what a derived class provides, print()
// what the library calls. Copied and moved as the core's is, by the compiler.
class Print {  // NOLINT(cppcoreguidelines-special-member-functions)
 public:
  virtual ~Print() = default;

  virtual size_t write(uint8_t c) = 0;

  size_t print(__FlashStringHelper const* text);
  size_t print(char const* text);
  size_t print(char c) { return write(static_cast<uint8_t>(c)); }
  size_t print(unsigned int number);
  size_t println();
};

// As the core's Stream, which Utl's reader of commands takes, so that
// <Utl.h> compiles: what a derived class provides.
class Stream : public Print {
 public:
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() = 0;
};

#endif  // ATMEGATIMER_TEST_MOCK_ARDUINO_H_
