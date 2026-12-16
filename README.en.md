[🇵🇱 Polski](README.md) · [🇬🇧 English](README.en.md)

# ZenGin DevBridge

**Connect Gothic II with automation, modding tools and artificial intelligence.**

[![Release](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=release)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![Platform](https://img.shields.io/badge/Windows-x86-lightgrey)

ZenGin DevBridge is an open-source plugin for **Gothic II: Night of the Raven** that lets external programs read data directly from the running game and perform specific actions in it.

Modders can automatically check whether an NPC reaches its destination, a switch works, or a script changes the world state correctly. An AI agent can read the player's state, find an opponent, move, talk to NPCs and fight.

**[Download v0.4.5 — Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip)** · [All releases](https://github.com/Scammers7531/ZenGin-DevBridge/releases) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/SHA256SUMS-v0.4.5.txt)

## Who is it for?

| Audience | Example use |
| --- | --- |
| Gothic II modders | Test dialogue, NPC behavior, passages, collisions and interactive objects. |
| AI agent developers | Build an agent that observes the game, makes decisions and controls the player. |
| Developers and testers | Create custom tools, diagnostic scripts and repeatable gameplay tests. |

## What can DevBridge do?

| Area | Capabilities |
| --- | --- |
| ⚔️ Combat | Attacking, target selection and switching, group combat and damage diagnostics. Defense and dodges are experimental. |
| 🧭 Movement and navigation | Player movement, turning, walking toward a target, waypoint search and WayNet route planning. |
| 💬 Dialogue and gameplay | NPC conversations, dialogue choices, menus and save management. |
| 🎒 Inventory and trade | Inventory inspection, item use and equipment, pickup, drop, buying and selling. |
| 🔍 World diagnostics | Objects, NPCs, geometry, collisions, routines, triggers, movers and Daedalus script variables. |
| 📷 Camera | Camera inspection and optional control, frame capture. |
| 🧪 Automation | Test sequences, game-state monitoring, selected runtime events and result comparison. |

Many of these features have been exercised in the actual game. See the [test report](docs/TESTBED-STATUS.en.md) for verified scenarios and limitations.

## How does it work?

```text
AI agent / script / application
            ↕  local JSON requests and responses
       ZenGin DevBridge
            ↕  Union API
    Gothic II: Night of the Raven
```

The plugin runs inside the game. External programs communicate with it through local JSON files rather than relying solely on screen images. No MCP server, cloud connection or open network port is required. DevBridge sends no telemetry.

DevBridge is not an AI model or a ready-made autonomous player. It provides the game-access layer; decisions are made by an external agent or script.

## Quick start

**Requirements:** Windows 10 or later, Gothic II: Night of the Raven (x86), compatible Union. Verified setup: Gothic II 2.6 (fix) + Union 1.0M. The client requires PowerShell 5.1 or 7; route, sequence and monitoring helpers require PowerShell 7.

1. Download and extract [v0.4.5](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip).
2. Close the game and back up your Union configuration and any existing DLL.
3. Copy `ZenGinDevBridge.dll` to `System\Autorun\` in the Gothic installation.
4. Start the game and load a world. The plugin will create the `ZenGinDevBridge\` exchange directory.
5. Open PowerShell in the extracted package. Set your own game path and run the first read-only commands:

```powershell
$client = '.\client\powershell\Query-DevBridge.ps1'
$gameRoot = 'C:\Games\Gothic II'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

Check `ok`, `plugin_version`, `protocol_version`, `world_ready` and `capabilities` in the ping response. The prebuilt DLL requires neither a compiler nor Git.

## Using AI

Codex, Claude Code or another agent with local terminal access can use the bundled client. Start with an instruction such as:

> Connect to DevBridge, check ping, and read the player state and nearby NPCs. Describe the situation without changing the game state.

To enable control, grant the corresponding permissions in the local `ZenGinDevBridge.config.json` and restart the game. State-changing operations are disabled by default. Use them in a separate test installation with save backups.

See the [API and configuration](docs/API.en.md#local-configuration) and [full command documentation](docs/API.en.md). Requests are handled one at a time; direct JSON clients must follow the protocol, request IDs and deadlines.

## Project status

**v0.4.5 — current public release:** 79 API commands, protocol 1, expanded combat control and performance improvements. Tests confirmed victories against individual and grouped weaker opponents. Adaptive mode is experimental.

**In development:** v0.5.0 — expanded basic gameplay mechanics and test tools.

DevBridge does not guarantee victory in every fight, effective defense or automatic obstacle avoidance. Fully autonomous gameplay requires an external agent and further development. See the [release notes](RELEASE-NOTES.en.md) and [roadmap](docs/ROADMAP.en.md).

## Documentation

| Document | Contents |
| --- | --- |
| [API](docs/API.en.md) | Commands, JSON format, configuration and permissions |
| [Release notes](RELEASE-NOTES.en.md) | Features and limitations of each release |
| [Changelog](CHANGELOG.en.md) | Change history |
| [Tests](docs/TESTBED-STATUS.en.md) | In-engine test results and build details |
| [Roadmap](docs/ROADMAP.en.md) | Future development and open issues |

<details>
<summary>Build from source</summary>

Requires Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja and Git. These commands build the published release; adjust the tool paths.

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v0.4.5
git submodule update --init --recursive
.\scripts\build.ps1 `
  -ToolchainRoot 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools' `
  -WindowsSdkRoot 'C:\Program Files (x86)\Windows Kits\10' `
  -CMakePath 'C:\Program Files\CMake\bin\cmake.exe' `
  -NinjaPath 'C:\Program Files\CMake\bin\ninja.exe'
```

Output: `build\g2a-release\ZenGinDevBridge.dll`. The script does not install the plugin. The default free-space threshold is 2 GiB (`DEVBRIDGE_MIN_FREE_GIB`).

```powershell
pwsh -NoProfile -File .\tests\Invoke-MockProtocolTests.ps1
pwsh -NoProfile -File .\tests\Invoke-ClientLockTests.ps1
```

The mock checks protocol routing; it does not replace in-engine tests. Run runtime tests only in an isolated installation. Additional examples and historical results are available in the [archived README](https://github.com/Scammers7531/ZenGin-DevBridge/blob/ebe4f30bccc3e290a4b9bfb4101dae0d762a4fff/README.en.md).

</details>

## License

This project is released under the [MIT license](LICENSE). See [THIRD_PARTY_NOTICES.en.md](THIRD_PARTY_NOTICES.en.md) for dependency information. Gothic II and its assets are not part of this project.
