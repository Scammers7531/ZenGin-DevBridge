#!/usr/bin/env python3
"""Checks that docs/api-commands.json, the plugin dispatch, the capability lists, the docs and the
PowerShell client agree (v0.9.0). Needs only the Python standard library; no Gothic."""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
AGGREGATE_FLAGS = {"player_control"}  # capability flag, not a command
errors = []


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8")


def fail(message):
    errors.append(message)


plugin = read("src/Plugin.ipp")
dispatch = set(re.findall(r'command == "([a-z_]+)"', plugin))
ro_block = plugin[plugin.index("json readOnly = {"):plugin.index("json mutating = {")]
mut_start = plugin.index("json mutating = {")
mut_block = plugin[mut_start:plugin.index("};", mut_start)]
read_only = set(re.findall(r'\{"([a-z_]+)", ', ro_block))
mutating = set(re.findall(r'\{"([a-z_]+)", ', mut_block)) - AGGREGATE_FLAGS

catalog = json.loads(read("docs/api-commands.json"))
if catalog.get("protocol_version") != 1:
    fail("catalog protocol_version must stay 1")
names = [c["name"] for c in catalog["commands"]]
if len(names) != len(set(names)):
    fail("catalog has duplicate command names")
if names != sorted(names):
    fail("catalog commands must be sorted by name")
cat_set = set(names)
for n in sorted(dispatch - cat_set):
    fail(f"dispatched command missing from catalog: {n}")
for n in sorted(cat_set - dispatch):
    fail(f"catalog command is not dispatched by the plugin: {n}")
for n in sorted(dispatch - read_only - mutating):
    fail(f"command has no read_only/mutating capability entry: {n}")
for n in sorted((read_only | mutating) - dispatch):
    fail(f"capability entry has no dispatch: {n}")
for entry in catalog["commands"]:
    expected = "read_only" if entry["name"] in read_only else "mutating"
    if entry.get("access") != expected:
        fail(f"{entry['name']}: catalog access {entry.get('access')} != capability {expected}")
    if not re.fullmatch(r"[a-z_]+", entry.get("category", "")):
        fail(f"{entry['name']}: invalid category")

docs = {"docs/API.md": read("docs/API.md"), "docs/API.en.md": read("docs/API.en.md")}
for rel, text in docs.items():
    for n in sorted(cat_set):
        if not re.search(r"(?<![a-z_])" + re.escape(n) + r"(?![a-z_])", text):
            fail(f"{rel} does not mention command {n}")

client = read("client/powershell/Query-DevBridge.ps1")
validate_set = re.search(r"ValidateSet\(([^)]*)\)", client)
client_names = set(re.findall(r"'([a-z_]+)'", validate_set.group(1))) if validate_set else set()
for n in sorted(cat_set - client_names):
    fail(f"Query-DevBridge.ps1 ValidateSet is missing {n}")
for n in sorted(client_names - cat_set):
    fail(f"Query-DevBridge.ps1 lists unknown command {n}")

if errors:
    print("\n".join("FAIL: " + e for e in errors))
    sys.exit(1)
print(f"Command catalog OK: {len(names)} commands, {len(read_only & cat_set)} read-only, {len(mutating & cat_set)} mutating")
