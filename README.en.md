[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge — Gothic II AI game control and automated mod testing

[![Release](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=release)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![CI](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml/badge.svg?branch=main)](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml) [![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![Platform](https://img.shields.io/badge/Windows-x86-lightgrey)

ZenGin DevBridge is an open-source Union plugin for **Gothic II: Night of the Raven** (Gothic 2). It exposes game state and controls through a local JSON API. Scripts, modding tools and AI agents can observe gameplay, control the hero and test mods.

**v1.1.1 — current stable release:** 97 API commands, protocol 1, native DLL v1.1.1 for Windows x86.

[Download ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/ZenGinDevBridge-1.1.1-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/SHA256SUMS-v1.1.1.txt) · [Release notes](RELEASE-NOTES.en.md#english-v111)

## What DevBridge can do

| Area | Capabilities |
| --- | --- |
| Movement and combat | WayNet navigation with local obstacle avoidance, following, sneaking and the legacy, adaptive and autonomous combat modes. |
| Interactions | Dialogue, trade, looting bodies and unconscious characters, transferring chest contents, lockpicking and documents. |
| Player and saves | Inventory, item properties and use, ending transformations, and loading a save after death. |
| Diagnostics | NPC data and daily routines, dialogue conditions, Daedalus scripts, events, geometry, camera, resources, sound, time and weather. |
| Mod testing | State setup, assertions, scenarios and regression suites, controlled save restoration, and JSON and Markdown reports. |

For example, check that a dialogue exposes the right option and updates the journal, that a key opens a chest and lets the player take an item, or that an NPC follows the correct route. Use an independent state read to verify effects.

## How it works

```text
AI agent / script / application
            ↕  local JSON requests and responses
       ZenGin DevBridge
            ↕  Union API
    Gothic II: Night of the Raven
```

The plugin runs inside the game process. The client sends one request at a time through the local exchange directory. An agent or scenario chooses actions. The local connection works without an MCP server, an open network port or cloud services.

## Quick start

**Requirements:** Windows 10 or later, Gothic II: Night of the Raven x86 and Union. The verified configuration is Gothic II 2.6 (fix) with Union 1.0M. The basic client works in PowerShell 5.1 or 7. Use PowerShell 7 for scenarios and advanced tools.

1. Download and extract the ZIP. Compare its SHA-256 with the checksum file above.
2. Close the game. When updating, back up the previous DLL and local configuration.
3. Place `ZenGinDevBridge.dll` in the game's `System\Autorun\` directory.
4. Start the game and load a world. Open PowerShell in the extracted package and specify the game path.

```powershell
$gameRoot = 'C:\Games\Gothic II'
$client = '.\client\powershell\Query-DevBridge.ps1'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

Check `ok`, `plugin_version`, `protocol_version`, `world_ready` and `capabilities` in the `ping` response. If connection fails, use the installation diagnostics. [First connection guide](docs/API-ACCESSIBILITY.en.md#first-connection)

## Using AI

Give Codex, Claude Code or your own agent the paths to the extracted package and the local game. Ask for initial reads such as “Check the DevBridge connection and describe the hero's state and nearby NPCs. Use read-only commands.”

An agent can select a command from the catalog, check its parameters and permissions, then invoke the PowerShell client. A custom client can use the same JSON protocol. After a lost response to a mutation, read the game state before taking another action. After loading a save or changing worlds, look up objects again. [Agent and integration guide](docs/API-ACCESSIBILITY.en.md) · [API catalog](docs/api-commands.json)

## Automated mod testing

A scenario can set up an initial state, perform an action and verify its effect. The runner supports conditions, assertions, bounded waits and test suites. Scenarios run independently after launch. Start with the included read-only example.

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -GameRoot $gameRoot -SequencePath .\tests\sequences\automated-readonly.json
```

State-changing commands require explicit permissions that are off by default. Enable them in an isolated installation with a dedicated baseline save. [Automation and save restoration](docs/AUTOMATED-TESTING.en.md) · [Test setup](docs/TEST-SETUP.en.md)

## Known limitations

Navigation can fail to reach targets in difficult terrain, and combat defense cannot guarantee avoiding damage. A resident's dialogue can interrupt chest use. Underwater breath depletion, item search by the will-o'-the-wisp, and video playback remain unconfirmed. The test results identify the DLL builds and document accepted deviations. [v1.1.1 parser compatibility fix](docs/V1.1.1-PARSER-COMPATIBILITY.en.md) · [v1.1.0 report](docs/V1.1.0-IMPLEMENTATION-REPORT.en.md) · [Mechanics matrix](docs/V1.1.0-FEATURE-MATRIX.en.md)

## Documentation, ZenBridge and contributing

- [Documentation index](docs/README.en.md) · [API and configuration](docs/API.en.md) · [Maintenance status](docs/ROADMAP.en.md)
- [Changelog](CHANGELOG.en.md) · [Release notes](RELEASE-NOTES.en.md) · [Archive](docs/archive/README.en.md)
- ZenBridge is a separate Gothic II world editor that also supports AI agents. DevBridge complements it with access to the running game. Each tool works independently. [ZenGin ZenBridge](https://github.com/Scammers7531/ZenGin-ZenBridge)
- The project is available under the MIT license. [Contributing](CONTRIBUTING.en.md) · [Reporting vulnerabilities](SECURITY.en.md) · [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.en.md)

To build the stable version, select the revision with `git checkout v1.1.1`. The [development environment guide](docs/DEVELOPMENT-ENVIRONMENT.en.md) lists the requirements and commands.
