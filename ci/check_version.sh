#!/bin/bash

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Checks the versions defined in configure.ac (Autotools) and CMakeLists.txt
# (CMake):
#  - both build systems have to define the same versions;
#  - on branch master, the version has to have the '-dev' suffix;
#  - on release-* branches, the version must not have the '-dev' suffix.
#
# Usage: check_version.sh

set -euo pipefail

cd "$(dirname "$0")/.."

fail() { echo "ERROR: $*" >&2; exit 1; }

# Prints the first group of the first match of the sed regex $2 in file $1
extract() {
  local value
  value=$(sed -n "s/$2/=\1/p" "$1" | head -n 1)
  test -n "${value}" || fail "no match for '$2' in $1"
  echo "${value#=}"
}

# Autotools: m4_define([yac_version], [<major>, <minor>, <patch>[, <tweak>]])
m4_version() {
  extract configure.ac "^m4_define(\[$1\], \[\(.*\)\])\$" |
    awk -F', *' '{ print $1 "." $2 "." $3 $4 }'
}
ac_suffix=$(extract configure.ac '^m4_define(\[yac_version_suffix\], \[\(.*\)\])$')
ac_version=$(m4_version yac_version)${ac_suffix}
ac_core_version=$(m4_version yac_core_version)${ac_suffix}

# CMake: project(VERSION "<major>.<minor>.<patch>.<tweak>") and
# set(YAC_CORE_VERSION_<MAJOR|MINOR|PATCH|TWEAK> <number>)
cmake_version_string() {
  awk -F. '{ print $1 "." $2 "." $3 ($4 > 0 ? "p" $4 : "") }'
}
cmake_suffix=$(extract CMakeLists.txt '^set(YAC_VERSION_SUFFIX "\(.*\)")$')
cmake_version=$(extract CMakeLists.txt '^ *VERSION "\([0-9.]*\)"$' |
  cmake_version_string)${cmake_suffix}
cmake_core_version=
for part in MAJOR MINOR PATCH TWEAK; do
  value=$(extract CMakeLists.txt "^set(YAC_CORE_VERSION_${part} \([0-9]*\))\$")
  cmake_core_version=${cmake_core_version:+${cmake_core_version}.}${value}
done
cmake_core_version=$(echo "${cmake_core_version}" | cmake_version_string)${cmake_suffix}

echo "YAC version:      ${ac_version} (Autotools), ${cmake_version} (CMake)"
echo "YAC core version: ${ac_core_version} (Autotools), ${cmake_core_version} (CMake)"

test "${ac_version}" = "${cmake_version}" ||
  fail "YAC version differs between Autotools and CMake"
test "${ac_core_version}" = "${cmake_core_version}" ||
  fail "YAC core version differs between Autotools and CMake"

case ${CI_COMMIT_BRANCH-} in
  master)
    case ${ac_version} in
      *-dev) ;;
      *) fail "version '${ac_version}' on branch master lacks the '-dev' suffix" ;;
    esac ;;
  release-*)
    case ${ac_version} in
      *-dev) fail "version '${ac_version}' on branch ${CI_COMMIT_BRANCH} must not have the '-dev' suffix" ;;
    esac ;;
esac
