#!/usr/bin/env bash
# Static checks of the portable layers (never of the Union x86 plugin TU, which needs MSVC and the game headers).
#  1. strict compiler diagnostics (-fsyntax-only) over every portable .cpp; only float->double promotion is tolerated
#     in the planner (positions are floats by design)
#  2. clang-tidy bugprone-* and clang-analyzer-* when clang-tidy is installed
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CXX_BIN="${CXX:-g++}"
fail=0
mapfile -t files < <(find "$ROOT/src" -name '*.cpp' ! -name 'Plugin_g2a.cpp' | sort)
echo "== strict warnings on ${#files[@]} portable translation units"
for f in "${files[@]}"; do
    out="$("$CXX_BIN" -std=c++20 -fsyntax-only -I"$ROOT/src" -Wall -Wextra -Wshadow -Wconversion -Wsign-conversion \
        -Wold-style-cast -Wnull-dereference "$f" 2>&1 || true)"
    if [[ -n "$out" ]]; then echo "$out"; fail=1; fi
done
if command -v clang-tidy >/dev/null 2>&1; then
    echo "== clang-tidy (bugprone, analyzer)"
    out="$(clang-tidy -quiet -checks='-*,bugprone-*,clang-analyzer-*,-bugprone-easily-swappable-parameters,-bugprone-narrowing-conversions,-bugprone-exception-escape' \
        "${files[@]}" -- -std=c++20 -I"$ROOT/src" 2>&1 | grep -E 'warning:|error:' || true)"
    if [[ -n "$out" ]]; then echo "$out"; fail=1; fi
else
    echo "== clang-tidy not installed: skipped"
fi
[[ $fail -eq 0 ]] && echo "Static checks: OK" || { echo "Static checks: FINDINGS"; exit 1; }
