#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++}"
for test in RoutePlanner RouteSupervisor Follow LocalPlanner LocalAvoidance; do
  sources=("$root/src/navigation/RoutePlanner.cpp")
  if [[ "$test" != RoutePlanner ]]; then sources+=("$root/src/navigation/$test.cpp"); fi
  "$cxx" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
    "$root/tests/navigation/${test}Tests.cpp" "${sources[@]}" -o "$out/$test"
  "$out/$test"
done
