// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later
//
/*
 * avr-libc's ATOMIC_BLOCK(), for the tests on the host: no interrupt runs
 * between two statements there, so the block runs once, as it stands; a test
 * may let an interrupt come before it.
 */

#ifndef ATMEGATIMER_TEST_MOCK_UTIL_ATOMIC_H_
#define ATMEGATIMER_TEST_MOCK_UTIL_ATOMIC_H_

// avr-libc's names, which are macros there; for ATOMIC_RESTORESTATE a
// constant by the same name is all the library needs.
// NOLINTNEXTLINE(readability-identifier-naming)
constexpr int ATOMIC_RESTORESTATE{0};

// A function a test calls in place of an interrupt.
using MockInterrupt = void (*)();

/*
 * An interrupt that comes once, before the next ATOMIC_BLOCK, for a test of
 * what an interrupt does between a read and the block that writes; nullptr for
 * none. A function's static, which C++11 shares between the sources as C++17
 * shares an inline variable.
 */
inline MockInterrupt& MockInterruptBeforeAtomicBlock() {
  static MockInterrupt interrupt{nullptr};
  return interrupt;
}

// Calls the interrupt that waits, if one does, and forgets it first, so that
// a block within it does not call it again.
inline bool MockEnterAtomicBlock() {
  MockInterrupt const interrupt{MockInterruptBeforeAtomicBlock()};
  MockInterruptBeforeAtomicBlock() = nullptr;
  if (interrupt != nullptr) {
    interrupt();
  }
  return true;
}

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define ATOMIC_BLOCK(type)                                     \
  for (bool atomic_block_once{                                 \
           (static_cast<void>(type), MockEnterAtomicBlock())}; \
       atomic_block_once; atomic_block_once = false)
// NOLINTEND(cppcoreguidelines-macro-usage)

#endif  // ATMEGATIMER_TEST_MOCK_UTIL_ATOMIC_H_
