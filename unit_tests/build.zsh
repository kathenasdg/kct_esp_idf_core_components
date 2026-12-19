#!/bin/zsh
#
# File: build.zsh
#
# Project developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
#
# License: GPL-3.0-or-later
#

set -eu

# Build the native tests independently of ESP-IDF and the current working directory.
script_directory=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_profile=debug
coverage=OFF
sanitizers=OFF
while [ "$#" -gt 0 ]
do
    case "$1" in
        --debug) build_profile=debug ;;
        --balanced-release) build_profile=balanced_release ;;
        --coverage) coverage=ON ;;
        --sanitizers) sanitizers=ON ;;
        --help|-h)
            printf '%s\n' 'Usage: build.zsh [--debug|--balanced-release] [--coverage] [--sanitizers] [CTEST_REGEX]'
            exit 0 ;;
        --) shift; break ;;
        --*) printf 'Unknown option: %s\n' "$1" >&2; exit 2 ;;
        *) break ;;
    esac
    shift
done
if [ "$#" -gt 1 ]
then
    printf '%s\n' 'Expected at most one CTest regular expression.' >&2
    exit 2
fi
if [ "${build_profile}" = balanced_release ]
then
    default_build_directory="${script_directory}/.build/balanced_release"
else
    default_build_directory="${script_directory}/.build"
fi
# Keep instrumented binaries and gcov counters separate from ordinary builds.
if [ "${coverage}" = ON ]
then
    default_build_directory="${default_build_directory}/coverage"
fi
if [ "${sanitizers}" = ON ]
then
    default_build_directory="${default_build_directory}/sanitizers"
fi
build_directory=${KCT_TEST_BUILD_DIR:-"${default_build_directory}"}

# Keep native assertions/debug symbols active in both profiles; the shared KCT
# configuration supplies the final optimisation flag.
cmake -S "${script_directory}" -B "${build_directory}" -DCMAKE_BUILD_TYPE=Debug \
    -D "KCT_BUILD_PROFILE=${build_profile}" \
    -D "KCT_TEST_COVERAGE=${coverage}" -D "KCT_TEST_SANITIZERS=${sanitizers}"
cmake --build "${build_directory}" --parallel

# An optional CTest regular expression selects a component or individual test.
cd -- "${build_directory}"

if [ "$#" -gt 0 ]
then
    ctest --output-on-failure --timeout 120 -R "$1"
else
    ctest --output-on-failure --timeout 120
fi

# End of file.
