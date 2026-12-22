#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds simavr from its sources at one commit and installs it under a prefix: the simulator that
# tools/self_check.sh runs examples/SelfCheck in. The Dockerfile runs this, and the action simavr
# in CI, so that both have the same.
#
# Usage:
#   simavr.sh REPOSITORY COMMIT PREFIX
#
# Not from apt: Ubuntu's simavr 1.6, and upstream's master until buserror/simavr#620, run a
# 16-bit timer in CTC with ICRn as TOP (WGM 12) with the period of OCRnA and raise no input
# capture at TOP, so a SelfCheck on that mode counts nothing. The commit is checked out by its
# full hash, which names its content as a checksum names a download's. The build needs make, a C
# compiler, pkg-config and libelf's headers, not avr-gcc: only the simulator is built, not its
# examples or tests. PREFIX/bin/simavr is the simulator, PREFIX/lib its library, which a prefix
# outside the linker's paths needs on LD_LIBRARY_PATH or in ld.so.conf.

set -euo pipefail

# The checkout, a global for the trap that removes it when the script exits.
checkout=""

main() {
  if [[ $# -ne 3 ]]; then
    echo "Usage: $0 REPOSITORY COMMIT PREFIX" >&2
    exit 2
  fi
  local repository="$1"
  local commit="$2"
  local prefix="$3"
  checkout="$(mktemp -d)"
  trap 'rm -rf "${checkout}"' EXIT

  git -C "${checkout}" init --quiet
  git -C "${checkout}" fetch --quiet --depth 1 "${repository}" "${commit}"
  git -C "${checkout}" -c advice.detachedHead=false checkout --quiet FETCH_HEAD
  local fetched
  fetched="$(git -C "${checkout}" rev-parse HEAD)"
  if [[ "${fetched}" != "${commit}" ]]; then
    echo "simavr.sh: ${repository} gave another commit than ${commit}" >&2
    exit 1
  fi
  # The version is the commit's: simavr's Makefile asks git describe for a tag, which a checkout
  # of one commit has not, and says so on every call.
  git -C "${checkout}" tag "${commit:0:12}"
  local jobs
  jobs="$(nproc)"
  make -C "${checkout}/simavr" --quiet RELEASE=1 -j"${jobs}" install DESTDIR="${prefix}" >/dev/null
}

main "$@"
