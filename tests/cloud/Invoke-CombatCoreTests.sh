#!/usr/bin/env bash
# Kompiluje i uruchamia testy przenośnej logiki walki (bez Gothica i Union API).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
CXX_BIN="${CXX:-g++}"
"$CXX_BIN" -std=c++20 -Wall -Wextra -Wpedantic -Werror \
    -I"$ROOT/src" \
    "$ROOT/src/combat/CombatControllerCore.cpp" \
    "$ROOT/tests/cloud/CombatControllerCoreTests.cpp" \
    -o "$OUT/combat_core_tests"
"$OUT/combat_core_tests"
rm -rf "$OUT"
