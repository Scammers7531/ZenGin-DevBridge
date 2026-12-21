#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
cxx="${CXX:-c++}"
for component in ScriptTrace VisualFindings; do
  if [[ "$component" == ScriptTrace ]]; then dir=script; else dir=visual; fi
  "$cxx" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
    "$root/tests/cloud/${component}Tests.cpp" "$root/src/$dir/$component.cpp" -o "$out/$component"
  "$out/$component"
done
"$cxx" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
  "$root/tests/cloud/ResourceNameTests.cpp" -o "$out/ResourceNameTests"
"$out/ResourceNameTests"
