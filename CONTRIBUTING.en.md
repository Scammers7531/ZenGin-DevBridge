# Contributing

[Wersja polska](CONTRIBUTING.md)

DevBridge welcomes documentation, testing and implementation contributions. Read [README.en.md](README.en.md), [agent guidance](AGENTS.md) and the [API](docs/API.en.md). For a bug, open an [issue](https://github.com/Scammers7531/ZenGin-DevBridge/issues) with version/commit, environment, minimal steps, expected and actual result, and sanitized logs. For security reports use [SECURITY.en.md](SECURITY.en.md).

Work in your own fork/branch; propose focused changes via pull requests. Preserve PL/EN docs (Polish authoritative), existing API compatibility and isolated test copies. Do not include game files, private mods, saves, secrets, logs with personal data or generated binaries. Report tests actually run and distinguish synthetic tests from game tests. Keep dependency revisions pinned and preserve their license notices. Upstream publishing, releases and merges require maintainer approval; independent forks and commercial/repurposed use remain permitted by [MIT](LICENSE).

## Packages

To verify packaging, run [Package-Navigation.ps1](tools/Package-Navigation.ps1) from the current revision with a base ZIP, an existing DLL and its build record. The parameters require explicit versions and checksums. Earlier scripts are available in the [packaging archive](tools/archive/packaging/README.en.md).

For future release ZIPs, verify every relative Markdown link against the archive inventory. Include the linked file or change the packaged copy to a GitHub URL pinned to the corresponding source revision; verify the manifest and ZIP checksums after that. Do not change already published archives.
