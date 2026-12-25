// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "atmega_timer/Error.h"

#include <Utl.h>
#include <gtest/gtest.h>
#include <stddef.h>
#include <stdint.h>
#include <utl/error.h>
#include <utl/error_group.h>
#include <utl/result.h>
#include <utl/status.h>

#include <array>
#include <string>

#include "test/printers.h"  // IWYU pragma: keep

namespace atmega_timer {
namespace {

TEST(ErrorTest, NamesItsGroupAtmegaTimer) {
  EXPECT_STREQ(kErrorGroup, "atmega_timer");
}

TEST(ErrorTest, PutsACodeIntoItsGroup) {
  utl::Error const error{Error::kPeriodOutOfRange};

  EXPECT_EQ(error.group(), utl::ErrorGroup{kErrorGroup});
  EXPECT_EQ(error.code(), 5u);
}

TEST(ErrorTest, MakesAStatusThatIsNotOk) {
  utl::Status const status{Error::kNotRunning};

  EXPECT_FALSE(status.IsOk());
  EXPECT_EQ(status, Error::kNotRunning);
  EXPECT_NE(status, Error::kRunning);
}

TEST(ErrorTest, MakesAResultWithoutAValue) {
  utl::Result<uint16_t> const result{Error::kNotRunning};

  EXPECT_FALSE(result.IsOk());
  EXPECT_EQ(result.status(), Error::kNotRunning);
}

TEST(ErrorTest, HasATextForEachCodeOnceTheTextsAreOn) {
  // In the order of the codes.
  std::array<std::string, 10> const texts{
      "not begun",    "begun already",     "running",
      "not running",  "not stopped",       "period out of range",
      "no callback",  "duty out of range", "point out of range",
      "channel taken"};
  ASSERT_EQ(texts.size(), static_cast<size_t>(Error::kCount));

  UseErrorMessages();

  for (size_t code{0u}; code < texts.size(); code++) {
    EXPECT_EQ(TextOf(static_cast<Error>(code)), "atmega_timer: " + texts[code]);
  }
}

}  // namespace
}  // namespace atmega_timer
