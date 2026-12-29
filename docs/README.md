[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# Dokumentacja ZenGin DevBridge

Aktualne wydanie stabilne to v1.1.1 dla Gothic II: Noc Kruka. Udostępnia 97 komend API i używa protokołu 1. Wydanie naprawia konflikt hooka interpretera z Ikarusem i LeGo.

## Użytkowanie

- [Instalacja i szybki start](../README.md#szybki-start) oraz [diagnostyka instalacji](API-ACCESSIBILITY.md#pierwsze-połączenie).
- [Przewodnik dla agentów i integratorów](API-ACCESSIBILITY.md). Pierwsze połączenie, uprawnienia, błędy IPC i przykłady PowerShell, Python oraz JSON.
- [Automatyczne testowanie](AUTOMATED-TESTING.md), [profile i przygotowanie stanu](TEST-SETUP.md) oraz [porównywanie raportów, checkpointy i replay](ADVANCED-TESTING.md).

## Dokumentacja techniczna

- [API](API.md), [katalog 97 komend](api-commands.json), [schemat żądań](schemas/request.schema.json) i [schemat odpowiedzi](schemas/response.schema.json).
- [Nawigacja](NAVIGATION.md), [walka autonomiczna](AUTONOMOUS-COMBAT.md) i [rejestrowanie walki człowieka](HUMAN-COMBAT-RECORDER.md).
- [Diagnostyka skryptów i zadań](SCRIPT-DIAGNOSTICS.md) oraz [diagnostyka obrazu i dźwięku](VISUAL-AUDIO-DIAGNOSTICS.md).
- [Środowisko programistyczne](DEVELOPMENT-ENVIRONMENT.md), [współtworzenie i pakowanie](../CONTRIBUTING.md) oraz [zgłaszanie luk](../SECURITY.md).

## v1.1.1 — zgodność z modami

- [v1.1.1: awaria z modami używającymi Ikarusa i LeGo](V1.1.1-PARSER-COMPATIBILITY.md). Przyczyna, poprawka i testy wydania; zakres obejmuje jedną modyfikację z Ikarusem i LeGo, nie wszystkie mody.

## Walidacja v1.1.0

- [Raport implementacji i testów](V1.1.0-IMPLEMENTATION-REPORT.md). Wyniki, rewizje DLL, zaakceptowane odstępstwa i ograniczenia.
- [Macierz mechanik](V1.1.0-FEATURE-MATRIX.md). Porównanie v1.0.0 i v1.1.0 oraz zakres dowodów z gry.
- [Audyt kompletności](V1.1.0-FUNCTIONAL-AUDIT.md). Stan wyjściowy v1.0.0 i uzasadnienie zakresu v1.1.0.

## Wydania i historia

- [Zmiany](../CHANGELOG.md), [informacje o wydaniach](../RELEASE-NOTES.md) i [status utrzymania](ROADMAP.md).
- [Archiwum dokumentacji](archive/README.md) według wersji.
