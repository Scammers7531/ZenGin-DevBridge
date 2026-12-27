[🇵🇱 Polski](README.md) · [🇬🇧 English](README.en.md)

# ZenGin DevBridge — Gothic 2 AI game control and automated mod testing

## v1.0.0 — stable release

The first full stable ZenGin DevBridge release includes 85 API commands, protocol 1, advanced navigation, autonomous combat and automated Gothic II testing.

[Download v1.0.0 — Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/ZenGinDevBridge-1.0.0-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/SHA256SUMS-v1.0.0.txt) · [Validation](docs/V1.0.0-VALIDATION.en.md) · [Independent audit](docs/V1.0.0-FINAL-AUDIT.en.md)

Validation records 174/187 first navigation attempts, 200/200 basic fights in the alternating series and 59/59 fights in the stability session. The first frame-time series exceeded the threshold (+4.6%); the repeat measured +1.3%. Final GO explicitly accepts documented deviations. H04 and measurement limitations are covered in the audit.

The [catalog, schemas, diagnostics and agent guide](docs/API-ACCESSIBILITY.en.md) simplify client-side API access.

## v1.1.0 — candidate, not released yet

The development branch closes the gaps for which an agent needed a keyboard. The hero searches bodies and chests, reads and closes letters, uses lockpicks, returns from a transformation, finishes off unconscious characters, sneaks, and loads a save after death. Mod authors read the time, weather, daily routine, full inventory and attitude of NPCs, and dialogue conditions. The API has 97 commands, and protocol 1 stays compatible. [Commands](docs/API.en.md#commands-added-in-v110) · [Mechanics matrix](docs/V1.1.0-FEATURE-MATRIX.en.md)

**Control the Gothic II hero with an AI agent, automate gameplay and test mods.**

Version v0.8.0 extended automated testing with report comparison, statistics, checkpoints and replay. The [guide](docs/ADVANCED-TESTING.en.md) describes requirements and limitations.

[![Release](https://img.shields.io/github/v/release/Scammers7531/ZenGin-DevBridge?label=release)](https://github.com/Scammers7531/ZenGin-DevBridge/releases/latest) [![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![Platform](https://img.shields.io/badge/Windows-x86-lightgrey) [![CI](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml/badge.svg?branch=main)](https://github.com/Scammers7531/ZenGin-DevBridge/actions/workflows/dev-build.yml)

ZenGin DevBridge is an open-source plugin for **Gothic II: Night of the Raven** that lets external programs read data directly from the running game and perform specific actions in it.

Modders can automatically check whether an NPC reaches its destination, a switch works, or a script changes the world state correctly. An AI agent can read the player's state, find an opponent, move, talk to NPCs and fight.

**[Download v1.0.0 — Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/ZenGinDevBridge-1.0.0-win32.zip)** · [All releases](https://github.com/Scammers7531/ZenGin-DevBridge/releases) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/SHA256SUMS-v1.0.0.txt)

[Quick start](#quick-start) · [AI integration](#using-ai) · [API](docs/API.en.md) · [Source and contribution](CONTRIBUTING.en.md)

## v0.9.5 — previous stable release

The hero fights alone with melee weapons, fists, a bow, a crossbow and spells: `combat_engage` with `tactics:"autonomous"`. It won 100 of 100 basic fights, compared with 67 for v0.9.0, and 18 of 20 difficult trials. [Guide](docs/AUTONOMOUS-COMBAT.en.md) · [Validation and limitations](docs/V0.9.5-COMBAT-VALIDATION.en.md)

## v0.9.0 — stable release

Navigation combines the WayNet with local search, goes around moving characters, follows NPCs and opens doors for which the hero has a key. It passed 178 of 187 cases in the frozen matrix, and v0.8.5 passed 138. The release keeps 85 commands and protocol 1. Trade was not tested, and a frame-time impact below 2% has no formal confirmation. Climbing is experimental, and navigation does not support ladders. [Guide](docs/NAVIGATION.en.md) · [Validation and known problems](docs/V0.9.0-NAVIGATION-VALIDATION.en.md)

## v0.8.5 — stable release

The 85-command catalog, JSON schemas, CI contract checks and installation diagnostics simplify integration. An agent guide and Python, PowerShell and JSON examples are included. The native DLL remains v0.8.0, protocol 1. [Validation](docs/V0.8.5-EXTENDED-VALIDATION.en.md) distinguishes responses, rejections and confirmed effects. 118 field occurrences remain open; the MCP adapter is outside scope.

## v0.8.0 — stable release

Report comparison and aggregation, checkpoints and replay help repeat tests. Resumption covers verified reads and replay requires a verified baseline. Identical AI behavior is not guaranteed. The release preserves 85 API commands and protocol 1. Validation recorded 30 PASS and one intentional FAIL in each of two long sessions. The report describes remaining P2/P3 limitations.

## v0.7.0 — stable release

Extended model, animation, material, camera, audio and resource diagnostics help inspect the running engine. The new `resource_diagnostics` and `audio_diagnostics` commands and extensions to `visual_diagnostics` and `monitor` are described in the [guide](docs/VISUAL-AUDIO-DIAGNOSTICS.en.md). The release exposes 85 commands and protocol 1, retaining the previous 83 commands. Sampling may miss brief events. Full visibility and audibility remain unconfirmed.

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
| 🧭 Movement and navigation | Movement, turning, walking, WayNet, swimming, diving, surfacing, ledges and ladders. |
| 💬 Dialogue and gameplay | NPC conversations, dialogue choices, menus and save management. |
| 🎒 Inventory and trade | Inventory inspection, item use and equipment, pickup, drop, buying and selling. |
| 🔍 World diagnostics | Objects, NPCs, geometry, collisions, routines, triggers, movers and Daedalus script variables. |
| 📷 Camera | Camera inspection and optional control, frame capture. |
| 🧙 Training and crafting | Teacher dialogue, skills, smithing, alchemy, locks, bows, crossbows, runes and scrolls. |
| 🧪 Automation | Test sequences, monitoring, events and test_setup with six character profiles. |

Navigation uses WayNet planning and local obstacle avoidance; see the [navigation guide](docs/NAVIGATION.en.md). Historical validation and release changes are recorded in [release notes](RELEASE-NOTES.en.md).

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

1. Download and extract the [stable v1.0.0 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/ZenGinDevBridge-1.0.0-win32.zip).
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

For updates, close the game, back up the previous DLL and configuration, extract the new package to a separate directory and replace the DLL in System\Autorun. Verify SHA-256 and the version using ping. The allow_test_setup permission remains disabled by default. See the [test setup guide](docs/TEST-SETUP.en.md).

## Using AI

Codex, Claude Code or another agent with local terminal access can use the bundled client. Start with an instruction such as:

> Connect to DevBridge, check ping, and read the player state and nearby NPCs. Describe the situation without changing the game state.

To enable control, grant the corresponding permissions in the local `ZenGinDevBridge.config.json` and restart the game. State-changing operations are disabled by default. Use them in a separate test installation with save backups.

See the [API and configuration](docs/API.en.md#local-configuration) and [full command documentation](docs/API.en.md). Requests are handled one at a time; direct JSON clients must follow the protocol, request IDs and deadlines.

## Project status

**v1.0.0 — current stable release:** 85 API commands, protocol 1, native DLL v1.0.0. Results and limitations are documented in the [validation](docs/V1.0.0-VALIDATION.en.md) and [independent audit](docs/V1.0.0-FINAL-AUDIT.en.md).

Existing sequences and test suites automate scenarios without an active AI model. They include assertions, bounded waiting, supported state preparation and save restoration, plus JSON and Markdown reports. `test_setup` supports guilds and global int, float and string values, including array elements and Windows-1250 text. See the [automation guide](docs/AUTOMATED-TESTING.en.md). Earlier combat and navigation features remain; defense is experimental.

DevBridge does not guarantee victory in every fight, effective defense or automatic obstacle avoidance. Fully autonomous gameplay requires an external agent and further development. See the [release notes](RELEASE-NOTES.en.md) and [roadmap](docs/ROADMAP.en.md).

## Frequently asked questions (FAQ)

### Can AI play Gothic II?

Yes. An external AI agent can use DevBridge to read the state of Gothic II: Night of the Raven and control the hero. The plugin exposes movement, combat, dialogue and inventory through a local JSON API. It is not, however, a ready-made bot that can finish the entire game autonomously.

### How can I control Gothic 2 with AI?

Install DevBridge using the quick-start instructions and give an agent such as Claude Code or Codex access to the PowerShell client. Start with `ping` and `player_state`, and deliberately enable control in the configuration of a separate test installation. No particular language model is required.

### How can I automate Gothic mod testing?

DevBridge enables repeatable gameplay tests, inspection of NPCs, dialogue, waypoints, triggers, collisions and Daedalus variables, and comparison of results. Combat control and navigation have limitations described in the test report; this does not replace all human playtesting.

### Is DevBridge a map editor, mod compiler or keyboard-based bot?

No. DevBridge is a native Union plugin for the ZenGin engine that exposes running game data and commands. It is not a ZEN file editor or a mod compilation or packaging tool. It does not have to rely solely on keyboard simulation or screen analysis.

## Related project

[ZenGin ZenBridge](https://github.com/Scammers7531/ZenGin-ZenBridge) is a separate Gothic II world editor for AI agents, with a ZEN editing API and a preview in the original engine. ZenBridge is for world creation and editing; DevBridge is for gameplay control and mod testing. Both projects can be used independently.

CI builds the x86 DLL and runs portable and client regression tests; it does not run Gothic II or certify gameplay. Runtime results are documented separately in the [validation report](docs/V0.6.0-EXTENDED-VALIDATION.en.md). To contribute, see [CONTRIBUTING.en.md](CONTRIBUTING.en.md); to report a vulnerability, see [SECURITY.en.md](SECURITY.en.md).

## Documentation

| Document | Contents |
| --- | --- |
| [API](docs/API.en.md) | Commands, JSON format, configuration and permissions |
| [Release notes](RELEASE-NOTES.en.md) | Features and limitations of each release |
| [Changelog](CHANGELOG.en.md) | Change history |
| [v0.5.0 validation](docs/V0.5.0-TEST-COVERAGE.en.md) | Matrix and evidence limitations |
| [Test setup](docs/TEST-SETUP.en.md) | Profiles and safeguards |
| [Tests](docs/TESTBED-STATUS.en.md) | In-engine test results and build details |
| [Roadmap](docs/ROADMAP.en.md) | Future development and open issues |

<details>
<summary>Build from source</summary>

Requires Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja and Git. These commands build the published release; adjust the tool paths.

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v1.0.0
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
pwsh -NoProfile -File .\tests\Invoke-ClientRecoveryTests.ps1
```

The mock checks protocol routing; it does not replace in-engine tests. Run runtime tests only in an isolated installation. Additional examples and historical results are available in the [archived README](https://github.com/Scammers7531/ZenGin-DevBridge/blob/ebe4f30bccc3e290a4b9bfb4101dae0d762a4fff/README.en.md).

</details>

## License

The project's code is open source under the permissive [MIT license](LICENSE).

Anyone may use the code free of charge, copy, modify and extend it, create forks, completely repurpose the project, combine it with other software, and publish, redistribute or sell their own versions — including for commercial and closed-source use. No additional permission from the author or publication of your own modifications is required. When distributing the code or substantial portions of it, retain the copyright notice and the full MIT license text.

You are not limited to the project's original vision. We encourage experimentation and using this technology for your own purposes.

The MIT license does not cover third-party components, logos or Gothic II assets; their own terms apply. See [THIRD_PARTY_NOTICES.en.md](THIRD_PARTY_NOTICES.en.md).
