// ZenGin DevBridge — przenośna walidacja koperty żądania (etap H: odporność IPC).
//
// Czysta logika bez nagłówków silnika i bez dostępu do plików: Plugin.ipp czyta plik żądania
// do łańcucha, a ta warstwa rozstrzyga, czy jest to poprawna koperta (JSON, rozmiar, tożsamość,
// wersja protokołu, termin). Dzięki temu uszkodzone, ucięte, zbyt duże lub fałszywe pliki da się
// testować na Linuksie bez Gothica. Termin zapisany jako czas pliku (starsi klienci) nadal
// wylicza adapter, bo wymaga systemu plików.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace devbridge::protocol {

enum class EnvelopeStatus {
    Ok,
    TooLarge,             // diagnostyka: request_too_large, plik jest usuwany
    Malformed,            // diagnostyka: malformed_request (nie-JSON, ucięty, zły typ korzenia, brak id/command)
    InvalidIdentity,      // diagnostyka: invalid_request_identity (id lub command poza regułami)
    InvalidProtocolField, // błąd żądania: protocol_version nie jest liczbą całkowitą
    UnsupportedProtocol,  // odpowiedź protocol_version_unsupported
    InvalidDeadline,      // błąd żądania: expires_at_unix_ms nie jest dodatnią liczbą całkowitą
    DeadlineTooFar,       // błąd żądania: termin dalszy niż limit
    Expired,              // błąd timeout: termin minął przed przetworzeniem
};

struct Envelope {
    std::string id;
    std::string command;
    int protocolVersion = 1;
    bool hasDeadline = false;
    std::uint64_t deadlineMs = 0;
};

struct EnvelopeResult {
    EnvelopeStatus status = EnvelopeStatus::Malformed;
    Envelope envelope;
    const char* diagnostic = "";   // kod do diagnostics.jsonl
    const char* message = "";      // czytelny opis
};

struct EnvelopeLimits {
    std::size_t maxBytes = 1u << 20;
    int supportedProtocol = 1;
    std::uint64_t maxLifetimeMs = 180000;
};

bool validRequestId(const std::string& id);
bool validCommandName(const std::string& command);

// Parsuje i waliduje treść pliku request.json. `nowMs` służy do oceny terminu.
EnvelopeResult parseRequestEnvelope(std::string_view text, std::uint64_t nowMs, const EnvelopeLimits& limits = {});

}  // namespace devbridge::protocol
