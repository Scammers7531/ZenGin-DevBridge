[🇵🇱 Polski](DEVELOPMENT-ENVIRONMENT.md) | [🇬🇧 English](DEVELOPMENT-ENVIRONMENT.en.md)

# Local development environment

## Working rule

Use one active repository copy and build and test from its own `build` directory. Store computer-specific toolchain paths in the Git-ignored `build/toolchain/local-toolchain.json` file.

## Build and runtime tests

You need Git, Visual Studio 2022 C++ Build Tools x86, a Windows SDK, CMake 3.24 or later, Ninja and PowerShell 7. After cloning, run `git submodule update --init --recursive`. Select `git checkout v1.1.0` to build the stable release sources.

The build script reads the local toolchain, CMake and Ninja paths. It checks free space before building or testing. Runtime tests that write saves or change the hero's state create a verified checkpoint of the save directory before starting. The first checkpoint is the baseline; identical sets are skipped, and changed sets are preserved as unique checkpoints. Unique checkpoints are never removed automatically.

```powershell
pwsh -NoProfile -File .\scripts\build.ps1
pwsh -NoProfile -File .\tests\Invoke-RuntimeSmokeTests.ps1 -GameRoot .\build\testbed -ExpectedPluginVersion 1.1.0
pwsh -NoProfile -File .\tests\Invoke-PlayerControlTests.ps1 -GameRoot .\build\testbed -ExpectedPluginVersion 1.1.0
```

Checkpoints are stored in `build/testbed/_devbridge_backups/rotation`. The default free-space threshold is 2 GiB and can be changed through `DEVBRIDGE_MIN_FREE_GIB`. Private toolchain paths, build outputs, the testbed and local results are not committed.

## Moving the project

Do not move a Git working directory by itself when it has linked worktrees. First save working-tree changes and new files, check `git worktree list` and the submodules, then move or recreate worktrees through Git. CMake configuration contains absolute paths; after changing the project location, configure a separate build directory instead of treating the old cache as proof of a valid migration.

```powershell
git status --short --branch
git worktree list
git submodule status --recursive
pwsh -NoProfile -File .\scripts\build.ps1 -BuildDirectoryOverride build\g2a-release-relocated
pwsh -NoProfile -File .\client\powershell\Query-DevBridge.ps1 -GameRoot .\build\testbed -Command ping
```

`build.ps1` writes the build record `ZenGinDevBridge.build.json` with the revision and source identifiers next to the DLL. `tools/Package-Navigation.ps1` packages only a DLL with a matching record of committed sources.

Keep the source copy, toolchain and testbed until the local commit, DLL hashes, `ping` response and process state have been checked. Move only files whose replacements have been verified into a quarantine folder. Do not move resources used by other tools.
