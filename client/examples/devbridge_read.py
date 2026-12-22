"""Read-only DevBridge example using the bundled PowerShell IPC client."""
import argparse
import json
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--game-root", required=True, type=Path)
    parser.add_argument("command", choices=("ping", "player_state", "npc_search"))
    parser.add_argument("--name-contains")
    args = parser.parse_args()
    if args.name_contains and args.command != "npc_search":
        parser.error("--name-contains requires npc_search")
    payload = {"limit": 10} if args.command == "npc_search" else {}
    if args.name_contains:
        payload["name_contains"] = args.name_contains
    client = Path(__file__).resolve().parents[1] / "powershell" / "Query-DevBridge.ps1"
    try:
        result = subprocess.run(
            ["pwsh", "-NoProfile", "-File", str(client), "-GameRoot",
             str(args.game_root.resolve()), "-Command", args.command,
             "-PayloadJson", json.dumps(payload)],
            capture_output=True, text=True, encoding="utf-8", timeout=140, check=False,
        )
        response = json.loads(result.stdout)
        if not isinstance(response, dict) or not isinstance(response.get("ok"), bool):
            raise ValueError("Client returned an incomplete response envelope")
        if result.returncode and response["ok"]:
            raise ValueError("Client exit code conflicts with the response")
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"Client failure: {error}", file=sys.stderr)
        return 2
    print(json.dumps(response, ensure_ascii=False, indent=2))
    return 0 if response.get("ok") is True else 1


if __name__ == "__main__":
    sys.exit(main())
