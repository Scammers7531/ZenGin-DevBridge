#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
for test in Publication OperationResults; do
  "${CXX:-c++}" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
    "$root/tests/ipc/${test}Tests.cpp" "$root/src/ipc/$test.cpp" -o "$out/$test"
  "$out/$test"
done
"${CXX:-c++}" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
  "$root/tests/gameplay/EngineHookGuardTests.cpp" -o "$out/EngineHookGuard"
"$out/EngineHookGuard"