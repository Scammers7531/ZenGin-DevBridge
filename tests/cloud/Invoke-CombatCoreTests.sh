#!/usr/bin/env bash
# Kompiluje i uruchamia testy przenośnej logiki walki (bez Gothica i Union API).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
CXX_BIN="${CXX:-g++}"
FLAGS=(-std=c++20 -Wall -Wextra -Wpedantic -Werror -I"$ROOT/src")
# SANITIZE=1: AddressSanitizer + UndefinedBehaviorSanitizer (portable logic only, not the Union x86 build).
[[ "${SANITIZE:-0}" == "1" ]] && FLAGS+=(-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
# EXTRA_WARNINGS=1: stricter diagnostics (advisory, run in CI as a separate step).
[[ "${EXTRA_WARNINGS:-0}" == "1" ]] && FLAGS+=(-Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wnull-dereference -Wdouble-promotion)
for entry in combat/CombatControllerCore combat/CombatTactics combat/CombatTelemetry gameplay/BodyState gameplay/NpcBehavior navigation/RoutePlanner navigation/RouteSupervisor navigation/Follow diagnostics/SampleStats visual/VisualFindings protocol/RequestEnvelope protocol/ConfigCheck script/ScriptTrace; do
    name="${entry##*/}"
    extra=()
    # CombatTelemetry builds on the tactics layer (FightMoveKind, Action).
    [[ "$name" == "CombatTelemetry" ]] && extra=("$ROOT/src/combat/CombatTactics.cpp")
    # RouteSupervisor builds on the planner.
    [[ "$name" == "RouteSupervisor" ]] && extra=("$ROOT/src/navigation/RoutePlanner.cpp")
    "$CXX_BIN" "${FLAGS[@]}" "$ROOT/src/$entry.cpp" "${extra[@]}" "$ROOT/tests/cloud/${name}Tests.cpp" -o "$OUT/$name"
    "$OUT/$name"
done
# Deterministic property / mutation tests across several portable layers.
"$CXX_BIN" "${FLAGS[@]}" "$ROOT/tests/cloud/PropertyFuzzTests.cpp" "$ROOT/src/protocol/RequestEnvelope.cpp" \
    "$ROOT/src/protocol/ConfigCheck.cpp" "$ROOT/src/navigation/RoutePlanner.cpp" "$ROOT/src/script/ScriptTrace.cpp" \
    "$ROOT/src/diagnostics/SampleStats.cpp" -o "$OUT/PropertyFuzz"
"$OUT/PropertyFuzz"
rm -rf "$OUT"
