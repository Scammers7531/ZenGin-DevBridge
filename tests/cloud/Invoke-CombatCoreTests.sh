#!/usr/bin/env bash
# Kompiluje i uruchamia testy przenośnej logiki walki (bez Gothica i Union API).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
CXX_BIN="${CXX:-g++}"
FLAGS=(-std=c++20 -Wall -Wextra -Wpedantic -Werror -I"$ROOT/src")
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
rm -rf "$OUT"
