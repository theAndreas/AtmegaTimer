#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# What the scripts in tools/ need to know of this project. tools/common.sh sources it after
# its own defaults, so what is defined here wins. The template wrote this file once; it is the
# project's, and `copier update` leaves it alone. What it may define:
#
#   NAMESPACE            the library's namespace; tools/docs.sh lets gaps in
#                        NAMESPACE::internal pass
#   FQBN                 the board the examples are compiled for
#   ARDUINO_CORE         the core, pinned, as arduino-cli installs it
#   ARDUINO_BOARD_URLS   the index of a third-party core, for arduino-cli core update-index
#   SIMAVR_MCU           what simavr runs examples/SelfCheck as; empty: no run in simavr
#   SIMAVR_FREQUENCY     its clock, in Hz
#   DATABASE_EXAMPLE     the example whose compiler flags tools/tidy.sh takes for the rest
#   SELF_CHECK_EXAMPLE   the example tools/self_check.sh runs
#   VARIANTS             the builds every example is compiled in, see variant_flags()
#   TIDY_VARIANTS        the variants clang-tidy and cppcheck read: those whose defines change
#                        the code. The first is named default: clangd reads its database
#   DOCS_INTERNAL_API    a regex of the files in NAMESPACE::internal that are API after all,
#                        such as a base a public class takes members from
#   CPPCHECK             0 if cppcheck cannot parse the library, with the reason; else 1
#   COVERAGE_MINIMUM     the percentages of lines, branches and conditions of src/ the tests
#                        have to reach, in that order; 100 100 100 if not set. Lower only for
#                        a project brought in below them, at what it reaches, and raised as
#                        it reaches more (testing.md TS-4)
#   HOST_CODE            folders of code that runs on the host beside the library, as a
#                        simulator, built by CMakeLists.txt: tools/lint.sh formats and checks
#                        them as src/, tools/tidy.sh reads them with the tests
#
#   variant_flags VARIANT   prints the compiler flags of a variant, one per line
#   prepare                 builds what compiling needs beyond the core, such as a plugin
#   check_elf VARIANT ELF   fails if a compiled example is wrong in a way no warning says

# shellcheck disable=SC2034  # read by the scripts that source this file

NAMESPACE="atmega_timer"
FQBN="arduino:avr:uno"
ARDUINO_CORE="arduino:avr@1.8.8"
ARDUINO_BOARD_URLS=""
# simavr counts Timer2 in CTC as the AVR does, but no other timer and mode (docs/roadmap.md, A-7):
# examples/SelfCheck checks timer2_ctc alone here, the rest on a board, make board-check.
SIMAVR_MCU="atmega328p"
SIMAVR_FREQUENCY="16000000"

# The Mega beside the Uno (docs/roadmap.md, A-4): its ATmega2560 has the same Timer1 and Timer2,
# whose compare outputs lie on other pins, and Timer3 to Timer5, which examples/MegaTimers shows
# and the Uno leaves out.
TARGETS=(uno mega)
target_settings() {
  case "$1" in
    uno)
      EXAMPLES=(Basics Read SelfCheck Toggle TwoChannels)
      ;;
    mega)
      FQBN="arduino:avr:mega"
      SIMAVR_MCU="atmega2560"
      ;;
  esac
}

# One build of each example, as avr-gcc builds it by default. A variant whose defines take
# other branches of #if, a switch for checks the library makes only on request, is added here
# and in TIDY_VARIANTS, its flags in variant_flags():
#
#   VARIANTS=(default checked)
#   TIDY_VARIANTS=(default checked)
#   variant_flags() {
#     case "$1" in
#       checked) echo "-DATMEGATIMER_CHECK_ACCESS=1" ;;
#     esac
#   }
VARIANTS=(default)
TIDY_VARIANTS=(default)
# internal::Core is the base each mode takes Begin(), Start() and the rest from.
DOCS_INTERNAL_API='core\.h'

# The library the library depends on, as library.properties pins it, for arduino-cli; the tests on
# the host fetch the same version through CMakeLists.txt. One that the Library Manager does not
# list yet is installed from its repository, at the tag v<version>; arduino-cli takes a repository
# only where unsafe installs are on, for this one call.
declare -A GIT_LIBRARIES=([Utl]=https://github.com/theAndreas/Utl.git)

prepare() {
  local depends
  local library
  local name
  local version
  depends="$(sed -n 's/^depends=//p' "${ROOT_DIR}/library.properties")"
  local IFS=','
  for library in ${depends}; do
    name="$(sed -E 's/^ *(.*[^ ]) *\(=([^)]+)\) *$/\1/' <<<"${library}")"
    version="$(sed -E 's/^ *(.*[^ ]) *\(=([^)]+)\) *$/\2/' <<<"${library}")"
    if [[ -n "${GIT_LIBRARIES[${name}]:-}" ]]; then
      ARDUINO_LIBRARY_ENABLE_UNSAFE_INSTALL=true download arduino-cli lib install \
        --git-url "${GIT_LIBRARIES[${name}]}#v${version}"
    else
      download arduino-cli lib install "${name}@${version}"
    fi
  done
}
