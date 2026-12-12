#!/usr/bin/env bash
# Kompiluje i uruchamia testy przenośnej logiki walki (bez Gothica i Union API).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mktemp -d)"
CXX_BIN="${CXX:-g++}"
FLAGS=(-std=c++20 -Wall -Wextra -Wpedantic -Werror -I"$ROOT/src")
for entry in combat/CombatControllerCore combat/CombatTactics gameplay/BodyState navigation/RoutePlanner visual/VisualFindings; do
    name="${entry##*/}"
    "$CXX_BIN" "${FLAGS[@]}" "$ROOT/src/$entry.cpp" "$ROOT/tests/cloud/${name}Tests.cpp" -o "$OUT/$name"
    "$OUT/$name"
done
rm -rf "$OUT"
