// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Arduino.h"

#include <stddef.h>
#include <stdint.h>

#include <array>
#include <string>

std::array<uint8_t, 70> mock_pin_mode{};

void pinMode(uint8_t pin, uint8_t mode) {
  if (pin < mock_pin_mode.size()) {
    mock_pin_mode[pin] = mode;
  }
}

size_t Print::print(__FlashStringHelper const* text) {
  return print(reinterpret_cast<char const*>(text));
}

size_t Print::print(char const* text) {
  size_t count{0};
  while (*text != '\0') {
    count += write(static_cast<uint8_t>(*text++));
  }
  return count;
}

size_t Print::print(unsigned int number) {
  return print(std::to_string(number).c_str());
}

size_t Print::println() { return print("\r\n"); }
