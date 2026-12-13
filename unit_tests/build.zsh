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
build_directory=${KCT_TEST_BUILD_DIR:-"${script_directory}/.build"}

cmake -S "${script_directory}" -B "${build_directory}" -DCMAKE_BUILD_TYPE=Debug
cmake --build "${build_directory}" --parallel

# An optional CTest regular expression selects a component or individual test.
cd -- "${build_directory}"

if [ "$#" -gt 0 ]
then
    ctest --output-on-failure -R "$1"
else
    ctest --output-on-failure
fi

# End of file.
