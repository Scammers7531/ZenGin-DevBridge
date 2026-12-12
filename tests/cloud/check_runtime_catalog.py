#!/usr/bin/env python3
"""Consistency checks of the local validation catalog (tests/runtime/catalog.json). No game needed.

Checks: 20 groups with at least one scenario each; unique ids; PL+EN texts; every referenced sequence/script exists;
sequence commands exist in docs/api-commands.json; risk labels match the commands (a read_only scenario has no
mutating command, a mutating one has at least one); step ids unique and 'pre_' steps come first; required_parameters
are real parameters; every runtime-matrix id (RT-*) in the docs is covered by a scenario or listed as uncovered."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
errors = []

def err(message):
    errors.append(message)

catalog = json.loads((ROOT / "tests/runtime/catalog.json").read_text(encoding="utf-8"))
commands = {c["name"]: c["access"] for c in json.loads((ROOT / "docs/api-commands.json").read_text(encoding="utf-8"))["commands"]}

if sorted(g["id"] for g in catalog["groups"]) != list(range(1, 21)):
    err("groups must be exactly 1..20")
ids = set()
covered = set()
per_group = {g["id"]: 0 for g in catalog["groups"]}
for entry in catalog["scenarios"]:
    sid = entry["id"]
    if not re.fullmatch(r"RTL-\d\d-\d\d", sid):
        err(f"{sid}: bad id")
    if sid in ids:
        err(f"{sid}: duplicate id")
    ids.add(sid)
    if int(sid[4:6]) != entry["group"]:
        err(f"{sid}: id group does not match group {entry['group']}")
    per_group[entry["group"]] = per_group.get(entry["group"], 0) + 1
    for lang in ("pl", "en"):
        for field in ("title", "goal", "prerequisites"):
            if not entry.get(field, {}).get(lang):
                err(f"{sid}: missing {field}.{lang}")
    if len(entry["prerequisites"]["pl"]) != len(entry["prerequisites"]["en"]):
        err(f"{sid}: PL and EN prerequisites differ in length")
    if entry["risk"] not in ("read_only", "mutating"):
        err(f"{sid}: bad risk")
    covered |= set(entry.get("covers", []))
    kind = entry["kind"]
    if kind == "script":
        if not (ROOT / entry["script"]).is_file():
            err(f"{sid}: script missing {entry['script']}")
    elif kind == "sequence":
        path = ROOT / entry["sequence"]
        if not path.is_file():
            err(f"{sid}: sequence missing {entry['sequence']}")
            continue
        seq = json.loads(path.read_text(encoding="utf-8"))
        steps = seq.get("steps", []) + seq.get("cleanup_steps", [])
        step_ids = [s["id"] for s in steps]
        if len(step_ids) != len(set(step_ids)):
            err(f"{sid}: duplicate step ids")
        used = {s["command"] for s in steps}
        for command in used:
            if command not in commands:
                err(f"{sid}: unknown command {command}")
        mutating = {c for c in used if commands.get(c) == "mutating"}
        if entry["risk"] == "read_only" and mutating:
            err(f"{sid}: read_only scenario uses mutating commands {sorted(mutating)}")
        if entry["risk"] == "mutating" and not mutating:
            err(f"{sid}: mutating scenario has no mutating command")
        if bool(seq.get("requires_mutations")) != bool(mutating):
            err(f"{sid}: requires_mutations does not match the commands")
        seen_non_pre = False
        for step in seq.get("steps", []):
            if step["id"].startswith("pre_"):
                if seen_non_pre:
                    err(f"{sid}: pre_ step '{step['id']}' after a non-pre step")
            else:
                seen_non_pre = True
        params = seq.get("parameters", {})
        for name in entry.get("required_parameters", []):
            if name not in params:
                err(f"{sid}: required parameter {name} is not defined by the sequence")
        for name, value in params.items():
            if value == "@CONFIGURE" and name not in entry.get("required_parameters", []):
                err(f"{sid}: parameter {name} defaults to @CONFIGURE but is not listed in required_parameters")
        for command in entry.get("requires_disabled", []):
            if command not in used:
                err(f"{sid}: requires_disabled lists {command} which the sequence does not use")
    elif kind != "manual":
        err(f"{sid}: unknown kind {kind}")

for group, count in per_group.items():
    if count == 0:
        err(f"group {group} has no scenario")

matrix_ids = set()
for name in ("docs/RUNTIME-MATRIX-COMPLETION.en.md", "docs/V1.0.0-CLOUD-READINESS.en.md"):
    matrix_ids |= set(re.findall(r"^\| (RT-[A-Z0-9-]+) \|", (ROOT / name).read_text(encoding="utf-8"), re.M))
uncovered = matrix_ids - covered
if uncovered:
    err(f"runtime matrix ids without a scenario: {sorted(uncovered)}")
unknown = covered - matrix_ids
if unknown:
    err(f"scenarios cover unknown matrix ids: {sorted(unknown)}")

if errors:
    print("Runtime catalog check FAILED:")
    for message in errors:
        print(" -", message)
    sys.exit(1)
print(f"Runtime catalog OK: {len(catalog['scenarios'])} scenarios, 20 groups, {len(matrix_ids)} matrix ids covered")
