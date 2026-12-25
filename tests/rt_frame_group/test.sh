#!/bin/bash
# The CV1000's drawing thread, told to join and leave a workgroup (src/burn/rt_frame_group.h): plain, and
# under the thread and address sanitizers. macOS alone.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
D=$(mktemp -d)
trap 'rm -rf "${D:?}"' EXIT
# threadystruct::exit spins on end_thread, which the ending thread marks with no lock.
echo "race:threadystruct::exit" > "$D/known"
export TSAN_OPTIONS="suppressions=$D/known halt_on_error=1"
for with in "" -fsanitize=thread -fsanitize=address; do
  xcrun clang++ -std=c++17 -O1 -g -Wno-deprecated-declarations $with -I"$HERE/../../src/burn" \
    "$HERE/test.cpp" -o "$D/t" -framework AudioToolbox
  echo "${with:-plain}:"
  "$D/t"
done
