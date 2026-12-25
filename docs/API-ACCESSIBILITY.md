[🇵🇱 Polski](API-ACCESSIBILITY.md) | [🇬🇧 English](API-ACCESSIBILITY.en.md)

# Dostęp do API — przewodnik dla agentów i integratorów

Dystrybucja v0.9.5 zawiera natywny plugin v0.9.5, protokół 1 i 85 komend. Narzędzia dostępu do API, dodane w v0.8.5, działają po stronie klienta. Wersję pluginu odczytuje się z odpowiedzi, niezależnie od wersji dystrybucji.

## Pierwsze połączenie

Uruchom Gothic II: Noc Kruka z pluginem w System/Autorun. W PowerShell 7 podaj katalog właściwej instalacji. Diagnostyka domyślnie odczytuje pliki i procesy. -Probe wysyła dodatkowo ping, jeżeli nie ma konfliktu IPC.

Dystrybucja 0.9.5 zawiera DLL 0.9.5. Diagnostyka domyślnie oczekuje wersji pluginu 0.9.5, a inną podaje się w -ExpectedPluginVersion. Parametr -ExpectedDllSha256 pozwala sprawdzić tożsamość pliku, a -RequiredPermission wskazuje uprawnienia potrzebne do planowanej operacji. Ostrzeżenie o blokadzie może wskazywać aktywnego lub nieczynnego właściciela. Narzędzie niczego nie usuwa.

~~~powershell
$game = 'D:\GothicII'
& .\client\powershell\Test-DevBridgeInstallation.ps1 -GameRoot $game -Probe
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command ping
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command player_state
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command npc_search -PayloadJson '{"limit":10}'
~~~

W ping sprawdź protocol_version, plugin_version, world_ready oraz capabilities.read_only i capabilities.mutating. Flaga opisuje skonfigurowaną dostępność operacji i nie gwarantuje gotowości świata. player_control jest zbiorczą flagą. Operacje zmieniające stan wymagają odpowiednich lokalnych ustawień. Włączaj je wyłącznie w izolowanym testbedzie.

## Odkrywanie i żądania

[Katalog JSON](api-commands.json) zawiera nazwy, kategorie, parametry, uprawnienia, przykłady i ograniczenia. [Schemat żądań](schemas/request.schema.json) i [schemat odpowiedzi](schemas/response.schema.json) używają JSON Schema 2020-12. Parametry warunkowe zależą od akcji; nieznane pola pozostają dozwolone. Schemat odpowiedzi zawiera pola i typy wywnioskowane statycznie. Złożone odpowiedzi pozostają otwarte. Katalog i schematy pomagają przy integracji, a ostateczna walidacja odbywa się w pluginie. Przykłady odpowiedzi w katalogu pokazują fragment koperty.

~~~json
{"id":"agent-0001","command":"ping","protocol_version":1}
~~~

Przykład [ping-request.json](../client/examples/ping-request.json) pokazuje kopertę. Przy bezpośrednim IPC zastąp id unikalnym identyfikatorem i przestrzegaj zasad blokady opisanych w [API](API.md). Do zwykłej integracji użyj klienta PowerShell, który obsługuje blokadę i limit czasu.

Wysyłaj jedno żądanie naraz. Preferuj Query-DevBridge.ps1, który obsługuje blokadę, identyfikatory, limit czasu i anulowanie. Po odpowiedzi sprawdź ok, a przy błędzie error_code i error. Przy operacji asynchronicznej sprawdź stan kontrolera lub niezależny skutek. Po utracie odpowiedzi mutacji nie ponawiaj automatycznie. Sprawdź stan gry i zaległe żądanie. Po zmianie świata odrzuć stare uchwyty i wyszukaj obiekty ponownie.

## Integracja i testy

~~~powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -GameRoot $game
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -ValidateOnly
~~~

~~~text
python client/examples/devbridge_read.py --game-root D:\GothicII ping
python client/examples/devbridge_read.py --game-root D:\GothicII npc_search --name-contains Guard
~~~

Przykład Python korzysta z istniejącego klienta PowerShell 7 i udostępnia wyłącznie odczyty. Uruchamiaj scenariusze mutujące tylko z jawnie zatwierdzonymi uprawnieniami i właściwym zapisem bazowym. Szczegóły opisuje [przewodnik testowania](ADVANCED-TESTING.md).

## Utrzymanie kontraktów

Poniższe polecenia wymagają repozytorium źródłowego. Narzędzia analizy kodu i testy kontraktów nie są częścią paczki instalacyjnej.

Zaktualizuj katalog, dokumentację API PL/EN i listy klientów po zmianie kontraktu. Wygeneruj schematy i uruchom kontrolę z katalogu głównego.

~~~text
node tools/generate-api-schemas.mjs
node tools/check-api-contract.mjs --self-test
node tools/generate-api-schemas.mjs --check
pwsh -NoProfile -File tests/Invoke-ApiAccessibilityTests.ps1
pwsh -NoProfile -File tests/Invoke-InstallationDiagnosticsTests.ps1
~~~

Kontrola porównuje trasy, capabilities, uprawnienia, obserwowane parametry i pola odpowiedzi, klientów oraz obecność nazw w obu wersjach API. Skan statyczny nie dowodzi zachowania silnika ani pełnej zgodności typów. Testy przykładowych schematów i testy runtime stanowią osobne dowody.

## MCP i rozwiązania historyczne

Opcjonalny adapter MCP mógłby pomóc klientom obsługującym wyłącznie narzędzia MCP. W tej wersji pozostaje poza zakresem. Klienci terminalowi mogą korzystać z istniejącego klienta, a dodatkowy serwer stdio wymagałby utrzymania mapowania uprawnień, czasu życia i niejednoznacznych mutacji. Nie dodano zależności MCP do DLL ani dystrybucji. [Specyfikacja MCP](https://modelcontextprotocol.io/specification/) i [licencje projektu MCP](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/LICENSE) pozostają źródłami dla ewentualnego przyszłego adaptera.

Z gałęzi development/v0.9.0-cloud wykorzystano pomysł porównywania rejestrów, a z development/v1.0.0-completion-cloud podejście do statycznej analizy parametrów. Historyczny katalog 81 komend, założenia planu docs/V0.9.0-CLOUD-PLAN.md i heurystyczne schematy nie odpowiadają aktualnemu API wprost. Kontrolę dostosowano do 85 tras, aktualnych zabezpieczeń i klientów. Nie scalono gałęzi historycznych.
