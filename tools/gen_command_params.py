#!/usr/bin/env python3
"""Generates docs/api-command-params.json: per-command request parameters, permissions and error
codes, extracted by a static scan of the plugin sources (best effort, no Gothic needed).

What is exact: dispatch -> handler mapping, bounded_int min/max/default (boundedRequestInt calls),
the config permission flags from the `ping` capability block, error codes passed to fail()/queueError().
What is heuristic: parameter *types* (taken from `.value()` defaults and `.is_*()` checks near the
name) and parameters read only inside deeper helper functions (scan depth 2, see `scan_depth`).

Usage: tools/gen_command_params.py [--check]   (--check exits 1 when the committed file is stale)
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "api-command-params.json"
SOURCES = ["src/Plugin.ipp", "src/Diagnostics.ipp", "src/Lifecycle.ipp"]
text = {p: (ROOT / p).read_text(encoding="utf-8") for p in SOURCES}
alltext = "\n".join(text.values())

# ---- function bodies (column-0 definitions, closing brace at column 0) ----
FUNC_RE = re.compile(r"^(?:[A-Za-z_][\w:<>,\s\*&]*?)\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const\s*)?\{\s*$", re.M)
bodies = {}
for src in text.values():
    for m in FUNC_RE.finditer(src):
        name = m.group(1)
        if name in ("if", "for", "while", "switch", "catch"):
            continue
        end = src.find("\n}\n", m.end())
        if end < 0:
            continue
        bodies.setdefault(name, src[m.start():end + 2])

# ---- dispatch: command -> handler functions ----
plugin = text["src/Plugin.ipp"]
dispatch_start = plugin.index('} else if (command == "vob_focus")') if False else 0
branch_re = re.compile(r'(?:if|else if) \(((?:command == "[a-z_]+"(?:\s*\|\|\s*)?)+)\) \{(.*?)(?=\n\s*\} else if \(command ==|\n\s*\} else \{)', re.S)
handlers = {}
inline = {}
for m in branch_re.finditer(plugin):
    cmds = re.findall(r'command == "([a-z_]+)"', m.group(1))
    called = re.findall(r'\b([A-Za-z_]\w*)\((?:[^()]*,\s*)?request\b', m.group(2))
    for c in cmds:
        handlers.setdefault(c, [])
        inline.setdefault(c, "")
        if len(cmds) == 1:
            inline[c] = m.group(2)
        for f in called:
            if f in bodies and f not in handlers[c]:
                handlers[c].append(f)

# ---- permissions from the ping capability block ----
mut_start = plugin.index("json mutating = {")
mut_block = plugin[mut_start:plugin.index("};", mut_start)]
FLAGS = {
    "allowCameraControl": "allow_camera_control", "allowPlayerControl": "allow_player_control",
    "allowMenuControl": "allow_menu_control", "allowSaveOperations": "allow_save_operations",
    "allowDialogueControl": "allow_dialogue_control", "allowWorldInteractions": "allow_world_interactions",
    "allowCombatControl": "allow_combat_control", "allowTestSetup": "allow_test_setup",
    "allowScriptTracing": "allow_script_tracing", "allowScenarioStart": "allow_scenario_start",
}
perm = {}
for m in re.finditer(r'\{"([a-z_]+)", (.*?)\}(?:,|\s*$)', mut_block, re.S):
    perm[m.group(1)] = sorted({FLAGS[f] for f in re.findall(r"settings\.(\w+)", m.group(2)) if f in FLAGS})

def scan(fn, depth, seen, body=None):
    """Returns (params, errors) for function fn (or an inline body) and helpers receiving `request`."""
    if body is None:
        if fn in seen or fn not in bodies:
            return {}, set()
        seen.add(fn)
        body = bodies[fn]
    params = {}
    errors = set(re.findall(r'(?:fail|queueError\([^,]+,[^,]+,)\s*\(?"([a-z_]+)"', body))
    errors |= set(re.findall(r'\bfail\("([a-z_]+)"', body))
    def add(name, **kw):
        p = params.setdefault(name, {})
        for k, v in kw.items():
            p.setdefault(k, v)
    for m in re.finditer(r'boundedRequestInt\(\s*request,\s*"(\w+)",\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\)', body):
        add(m.group(1), type="integer", default=int(m.group(2)), minimum=int(m.group(3)), maximum=int(m.group(4)))
    for m in re.finditer(r'request\.value\(\s*"(\w+)",\s*([^)]*?)\)', body):
        d = m.group(2).strip()
        t = "string" if d.startswith("std::string") or d.startswith('"') else \
            "boolean" if d in ("true", "false") else \
            "number" if re.fullmatch(r"-?\d+\.\d*f?", d) else \
            "integer" if re.fullmatch(r"-?\d+", d) else None
        add(m.group(1), **({"type": t} if t else {}))
    for m in re.finditer(r'request(?:\.contains\(|\.at\(|\[)"(\w+)"', body):
        add(m.group(1))
    for name in list(params):
        for t, probe in (("string", "is_string"), ("boolean", "is_boolean"), ("array", "is_array"),
                         ("object", "is_object"), ("number", "is_number"), ("integer", "is_number_integer")):
            if re.search(r'request\["' + name + r'"\]\.' + probe + r"\(", body) or \
               re.search(r'request\.at\("' + name + r'"\)\.' + probe + r"\(", body):
                params[name].setdefault("type", t)
    if depth > 0:
        for callee in set(re.findall(r'\b([A-Za-z_]\w*)\((?:[^()]*,\s*)?request\b', body)):
            if callee != fn:
                p2, e2 = scan(callee, depth - 1, seen)
                for k, v in p2.items():
                    params.setdefault(k, v)
                errors |= e2
    return params, errors

catalog = json.loads((ROOT / "docs" / "api-commands.json").read_text(encoding="utf-8"))
COMMON_ERRORS = ["invalid_request", "unknown_command", "timeout", "protocol_version_unsupported",
                 "request_cancelled", "operation_busy"]
out = {
    "schema_version": 1,
    "generated_by": "tools/gen_command_params.py",
    "description": "Per-command request parameters extracted by static scan of the plugin sources. "
                   "bounded_int bounds are exact; types of other parameters are heuristic; "
                   "parameters read only in deeper helpers may be missing (scan_depth 2). "
                   "The request envelope itself is described by docs/schemas/request-envelope.schema.json.",
    "common_error_codes": COMMON_ERRORS,
    "commands": [],
}
for entry in catalog["commands"]:
    name = entry["name"]
    fns = handlers.get(name, [])
    params, errors = {}, set()
    if inline.get(name):
        p, e = scan(name, 2, set(), body=inline[name])
        params.update(p)
        errors |= e
    for fn in fns:
        p, e = scan(fn, 2, set())
        for k, v in p.items():
            params.setdefault(k, v)
        errors |= e
    for reserved in ("id", "command", "protocol_version", "expires_at_unix_ms"):
        params.pop(reserved, None)
    out["commands"].append({
        "name": name,
        "access": entry["access"],
        "category": entry["category"],
        "handlers": fns,
        "requires_config": perm.get(name, []) if entry["access"] == "mutating" else [],
        "parameters": {k: params[k] for k in sorted(params)},
        "error_codes": sorted(errors),
        "scan_depth": 2,
    })
rendered = json.dumps(out, indent=1, ensure_ascii=False) + "\n"
if "--check" in sys.argv:
    current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
    if current != rendered:
        print("docs/api-command-params.json is stale: run tools/gen_command_params.py", file=sys.stderr)
        sys.exit(1)
    print("api-command-params.json up to date")
else:
    OUT.write_text(rendered, encoding="utf-8")
    print(f"wrote {OUT.relative_to(ROOT)}: {len(out['commands'])} commands")
