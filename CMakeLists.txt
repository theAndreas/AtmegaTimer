# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The tests on the host: the library against a mock of the Arduino core, on GoogleTest. The
# library is built as gnu++11, as avr-gcc builds it for Arduino; only the tests are C++17,
# which GoogleTest needs; the presets cxx20 and clang-cxx20 build all of it as C++20. The
# warnings and the presets' instrumentation come from cmake/checks.cmake.
#
#   cmake --workflow --preset default    # the tests
#   make cxx20                           # the tests as C++20, by GCC and by clang
#   cmake --workflow --preset sanitize   # under ASan and UBSan
#   tools/coverage.sh                    # the tests, and what they reach

cmake_minimum_required(VERSION 3.25)
project(AtmegaTimer LANGUAGES CXX)
enable_testing()
# For clangd, which reads it through .clangd.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/checks.cmake)
find_package(GTest REQUIRED)
include(GoogleTest)

# The standards of the build on the host: the library as gnu++11, the tests as C++17, and what
# must not compile or must warn in both; or, under the presets cxx20 and clang-cxx20, all of it
# as C++20, which removes and changes what C++17 still allows, as an increment of a volatile or a
# reversed operator==.
if(ATMEGATIMER_CXX20)
  set(library_standard gnu++20)
  set(test_standard cxx_std_20)
  set(check_standards c++20)
else()
  set(library_standard gnu++11)
  set(test_standard cxx_std_17)
  set(check_standards gnu++11 c++17)
endif()

# Utl, in the version library.properties pins for a sketch, so that the tests compile the
# library against the same. Its headers here, its sources below: its own CMakeLists.txt builds
# its tests, against a mock of its own, so SOURCE_SUBDIR names a folder it does not have, and
# FetchContent only fetches. SYSTEM, as its headers are not the project's to warn about.
file(STRINGS library.properties depends REGEX "^depends=")
string(REGEX MATCH "Utl \\(=([0-9.]+)\\)" utl_depends "${depends}")
if(NOT utl_depends)
  message(FATAL_ERROR "library.properties pins no version of Utl in its depends=.")
endif()
include(FetchContent)
FetchContent_Declare(utl GIT_REPOSITORY https://github.com/theAndreas/Utl.git
                         GIT_TAG v${CMAKE_MATCH_1} GIT_SHALLOW TRUE SOURCE_SUBDIR headers-only)
FetchContent_MakeAvailable(utl)

# The mock of the Arduino core, which the library and Utl share.
add_library(arduino_mock STATIC test/mock/Arduino.cpp)
target_include_directories(arduino_mock PUBLIC test/mock)
target_compile_options(arduino_mock PRIVATE -std=${library_standard} ${CHECK_WARNINGS}
                                            ${CHECK_INSTRUMENT})

# Utl's sources, which the library's errors take: built against the mock, without the project's
# warnings and not counted by --coverage, as they are not the project's code; under the
# sanitizers as the tests are.
file(GLOB_RECURSE utl_sources CONFIGURE_DEPENDS ${utl_SOURCE_DIR}/src/utl/*.cpp)
add_library(utl STATIC ${utl_sources})
target_include_directories(utl SYSTEM PUBLIC ${utl_SOURCE_DIR}/src)
target_link_libraries(utl PUBLIC arduino_mock)
set(utl_instrument ${CHECK_INSTRUMENT})
list(REMOVE_ITEM utl_instrument --coverage -fcondition-coverage)
target_compile_options(utl PRIVATE -std=${library_standard} ${utl_instrument})

# Recursive, as a module has a folder of its own (docs/coding-style.md F-12).
file(GLOB_RECURSE library_sources CONFIGURE_DEPENDS src/atmega_timer/*.cpp)
file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS test/*Test.cpp test/*_test.cpp)
list(FILTER test_sources EXCLUDE REGEX "/test/(mock|compile_fail)/")

# One library and one test program per variant: a switch that changes what is compiled makes
# a build of its own. A variant is added with its defines, as add_variant(checked DEFINES
# ATMEGATIMER_CHECK_ACCESS=1), and in tools/project.sh for the examples. CLOCK is F_CPU, the
# Uno's 16 MHz unless given; TESTS the tests it runs, all of test/ unless given.
function(add_variant name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "CLOCK" "DEFINES;TESTS")
  if(NOT arg_CLOCK)
    set(arg_CLOCK 16000000uL)
  endif()
  if(NOT arg_TESTS)
    set(arg_TESTS ${test_sources})
  endif()

  add_library(atmega_timer_${name} STATIC ${library_sources} test/mock/avr/io.cpp)
  target_include_directories(atmega_timer_${name} PUBLIC src)
  target_link_libraries(atmega_timer_${name} PUBLIC utl)
  # The CPU's clock, which the board's build defines.
  target_compile_definitions(atmega_timer_${name} PUBLIC F_CPU=${arg_CLOCK} ${arg_DEFINES})
  target_compile_options(atmega_timer_${name} PRIVATE -std=${library_standard} ${CHECK_WARNINGS}
                                                  ${CHECK_INSTRUMENT})
  target_link_options(atmega_timer_${name} PUBLIC ${CHECK_INSTRUMENT})

  add_executable(atmega_timer_test_${name} ${arg_TESTS})
  target_compile_features(atmega_timer_test_${name} PRIVATE ${test_standard})
  # The root, so that a test includes its helpers as "test/...", as Google wants an include
  # to name the directory.
  target_include_directories(atmega_timer_test_${name} PRIVATE ${CMAKE_SOURCE_DIR})
  target_compile_options(atmega_timer_test_${name} PRIVATE ${CHECK_WARNINGS}
                                                       ${CHECK_INSTRUMENT})
  target_link_libraries(atmega_timer_test_${name} PRIVATE atmega_timer_${name}
                                                      GTest::gtest_main)
  # A test that waits for a counter that stands would hang the run: it fails after 10 s.
  gtest_discover_tests(atmega_timer_test_${name} TEST_PREFIX ${name}/ PROPERTIES TIMEOUT 10)
endfunction()

# timer1 and timer1_ctc, timer2 and timer2_ctc do not link into one program, as in a sketch
# (docs/roadmap.md, Decisions): the tests of the objects in CTC are a program of their own.
set(ctc_object_tests ${CMAKE_SOURCE_DIR}/test/Timer1/Timer1CtcTest.cpp
                     ${CMAKE_SOURCE_DIR}/test/Timer2/Timer2CtcTest.cpp)
list(REMOVE_ITEM test_sources ${ctc_object_tests})
# Timer3 to Timer5, which the ATmega2560 alone has, in its builds alone; their objects in CTC apart
# from those in PWM, as for Timer1 and Timer2.
set(mega_object_tests ${CMAKE_SOURCE_DIR}/test/Timer3To5/Timer3To5Test.cpp)
set(mega_ctc_object_tests ${CMAKE_SOURCE_DIR}/test/Timer3To5/Timer3To5CtcTest.cpp)
list(REMOVE_ITEM test_sources ${mega_object_tests} ${mega_ctc_object_tests})

add_variant(default)
add_variant(ctc TESTS ${ctc_object_tests})
# The ATmega2560 of the Mega, whose compare outputs lie on other pins than the Uno's: every test
# again, as for the ATmega328P (docs/roadmap.md, A-4), and those of Timer3 to Timer5 (A-5).
add_variant(mega DEFINES __AVR_ATmega2560__ TESTS ${test_sources} ${mega_object_tests})
add_variant(mega_ctc DEFINES __AVR_ATmega2560__ TESTS ${ctc_object_tests}
                                                      ${mega_ctc_object_tests})
# The clocks where TimerTwo 1 computed with a quotient of F_CPU that was cut or 0 (its OIL 2): the
# tests that hold at any clock, as TimeType is 32 bits below 8 MHz.
add_variant(1mhz CLOCK 1000000uL TESTS test/Modes/ClockTest.cpp)
add_variant(20mhz CLOCK 20000000uL TESTS test/Modes/ClockTest.cpp)

# Both in gnu++11, as a sketch is built, and in C++17, as the tests are; or in C++20 alone.
add_compile_fail_tests(DIRECTORY ${CMAKE_SOURCE_DIR}/test/compile_fail STANDARDS ${check_standards}
                       INCLUDES ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/test/mock
                                ${utl_SOURCE_DIR}/src)
