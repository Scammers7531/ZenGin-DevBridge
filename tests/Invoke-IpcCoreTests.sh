#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -Wall -Wextra -pedantic -I "$root/src" \
  "$root/tests/ipc/PublicationTests.cpp" "$root/src/ipc/Publication.cpp" -o "$out/Publication"
"$out/Publication"