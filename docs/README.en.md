[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge documentation

The current stable release is v1.1.1 for Gothic II: Night of the Raven. It provides 97 API commands and uses protocol 1. The release fixes an interpreter-hook conflict with Ikarus and LeGo.

## Using DevBridge

- [Installation and quick start](../README.en.md#quick-start) and [installation diagnostics](API-ACCESSIBILITY.en.md#first-connection).
- [Guide for agents and integrators](API-ACCESSIBILITY.en.md). First connection, permissions, IPC errors and PowerShell, Python and JSON examples.
- [Automated testing](AUTOMATED-TESTING.en.md), [profiles and test state setup](TEST-SETUP.en.md), and [report comparisons, checkpoints and replay](ADVANCED-TESTING.en.md).

## Technical reference

- [API](API.en.md), [97-command catalog](api-commands.json), [request schema](schemas/request.schema.json) and [response schema](schemas/response.schema.json).
- [Navigation](NAVIGATION.en.md), [autonomous combat](AUTONOMOUS-COMBAT.en.md) and [human combat recording](HUMAN-COMBAT-RECORDER.en.md).
- [Script and quest diagnostics](SCRIPT-DIAGNOSTICS.en.md) and [visual and audio diagnostics](VISUAL-AUDIO-DIAGNOSTICS.en.md).
- [Development environment](DEVELOPMENT-ENVIRONMENT.en.md), [contributing and packaging](../CONTRIBUTING.en.md), and [reporting vulnerabilities](../SECURITY.en.md).

## v1.1.1 — compatibility with mods

- [v1.1.1: the crash with mods that use Ikarus and LeGo](V1.1.1-PARSER-COMPATIBILITY.en.md). Cause, fix and release tests; coverage is one mod with Ikarus and LeGo, not all mods.

## v1.1.0 validation

- [Implementation and test report](V1.1.0-IMPLEMENTATION-REPORT.en.md). Results, DLL revisions, accepted deviations and limitations.
- [Mechanics matrix](V1.1.0-FEATURE-MATRIX.en.md). Comparison of v1.0.0 and v1.1.0 and the scope of in-game evidence.
- [Completeness audit](V1.1.0-FUNCTIONAL-AUDIT.en.md). The v1.0.0 baseline and the rationale for the v1.1.0 scope.

## Releases and history

- [Changelog](../CHANGELOG.en.md), [release notes](../RELEASE-NOTES.en.md) and [maintenance status](ROADMAP.en.md).
- [Documentation archive](archive/README.en.md) by version.
