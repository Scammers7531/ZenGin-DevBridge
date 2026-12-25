#!/usr/bin/env bash
# Kompiluje i uruchamia testy przenośnej logiki walki (bez Gothica i Union API).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
MIN_FREE_KIB="${DEVBRIDGE_MIN_FREE_KIB:-2097152}"
AVAILABLE_FREE_KIB="$(df -Pk "${TMPDIR:-.}" | awk 'NR==2 {print $4}')"
if [[ ! "$MIN_FREE_KIB" =~ ^[0-9]+$ || ! "$AVAILABLE_FREE_KIB" =~ ^[0-9]+$ || "$AVAILABLE_FREE_KIB" -lt "$MIN_FREE_KIB" ]]; then
    echo "DevBridge tests stopped: ${TMPDIR:-.} has ${AVAILABLE_FREE_KIB:-unknown} KiB free; minimum is ${MIN_FREE_KIB} KiB." >&2
    exit 2
fi
OUT="$(mktemp -d)"
CXX_BIN="${CXX:-g++}"
FLAGS=(-std=c++20 -Wall -Wextra -Wpedantic -Werror -I"$ROOT/src")
for name in AutonomousCombat CombatControllerCore CombatTactics; do
    "$CXX_BIN" "${FLAGS[@]}" "$ROOT/src/combat/$name.cpp" "$ROOT/tests/cloud/${name}Tests.cpp" -o "$OUT/$name"
    "$OUT/$name"
done
"$CXX_BIN" "${FLAGS[@]}" "$ROOT/src/combat/CombatTactics.cpp" \
    "$ROOT/tests/cloud/CombatTargetRetargetRegressionTests.cpp" \
    -o "$OUT/CombatTargetRetargetRegressionTests"
"$OUT/CombatTargetRetargetRegressionTests"
"$CXX_BIN" "${FLAGS[@]}" "$ROOT/src/gameplay/BodyState.cpp" "$ROOT/tests/cloud/BodyStateTests.cpp" -o "$OUT/BodyState"
"$OUT/BodyState"
rm -rf "$OUT"
