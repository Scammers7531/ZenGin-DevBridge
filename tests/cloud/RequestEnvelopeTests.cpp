#include "protocol/RequestEnvelope.hpp"

#include <cstdio>
#include <string>

using namespace devbridge::protocol;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
EnvelopeStatus status(const std::string& text, std::uint64_t now = 1000000) {
    return parseRequestEnvelope(text, now).status;
}
}  // namespace

int main() {
    const std::string good = R"({"id":"req-1","command":"ping"})";
    check(status(good) == EnvelopeStatus::Ok, "minimal request is accepted");
    EnvelopeResult r = parseRequestEnvelope(R"({"id":"a.b_c-9","command":"player_state","protocol_version":1,"extra":{"x":[1,2]}})", 5);
    check(r.status == EnvelopeStatus::Ok && r.envelope.id == "a.b_c-9" && r.envelope.command == "player_state", "unknown fields are ignored");

    // Uszkodzone i ucięte pliki.
    check(status("") == EnvelopeStatus::Malformed, "empty file");
    check(status("   \n\t") == EnvelopeStatus::Malformed, "whitespace only");
    check(status(R"({"id":"req-1","command":"pi)") == EnvelopeStatus::Malformed, "truncated write is malformed");
    check(status(R"({"id":"req-1","command":"ping"})" "}") == EnvelopeStatus::Malformed, "trailing garbage is malformed");
    check(status(R"({"id":"req-1","command":"ping"} {"id":"x"})") == EnvelopeStatus::Malformed, "two documents are malformed");
    check(status(std::string("{\"id\":\"req-1\",\"com\0mand\":\"ping\"}", 30)) == EnvelopeStatus::Malformed, "raw NUL inside the document is malformed");
    check(status(std::string("{\"id\":\"req-1\",\"command\":\"ping\"}\0\0", 33)) == EnvelopeStatus::Ok, "trailing NUL bytes (zero-filled file tail) end the input and are accepted");
    check(status("\xff\xfe{\"id\":\"a\"}") == EnvelopeStatus::Malformed, "invalid leading bytes");
    check(status("[1,2,3]") == EnvelopeStatus::Malformed, "array root");
    check(status("\"ping\"") == EnvelopeStatus::Malformed, "string root");
    check(status("42") == EnvelopeStatus::Malformed, "number root");
    check(status("null") == EnvelopeStatus::Malformed, "null root");
    check(status(R"({"command":"ping"})") == EnvelopeStatus::Malformed, "missing id");
    check(status(R"({"id":"req-1"})") == EnvelopeStatus::Malformed, "missing command");
    check(status(R"({"id":7,"command":"ping"})") == EnvelopeStatus::Malformed, "numeric id");
    check(status(R"({"id":"req-1","command":["ping"]})") == EnvelopeStatus::Malformed, "array command");
    check(status(R"({"id":"req-1","command":"ping","id":"req-2"})") == EnvelopeStatus::Ok, "duplicate keys: the last one wins and the request is valid");

    // Rozmiar.
    EnvelopeLimits small; small.maxBytes = 40;
    check(parseRequestEnvelope(good, 1, small).status == EnvelopeStatus::Ok, "request at the limit is accepted");
    check(parseRequestEnvelope(std::string(41, ' '), 1, small).status == EnvelopeStatus::TooLarge, "request above the limit is too large");
    check(parseRequestEnvelope(std::string(41, ' '), 1, small).diagnostic == std::string("request_too_large"), "too large reports its diagnostic");
    std::string big = R"({"id":"req-1","command":"ping","pad":")" + std::string(70000, 'a') + "\"}";
    EnvelopeLimits plugin; plugin.maxBytes = 65536;
    check(parseRequestEnvelope(big, 1, plugin).status == EnvelopeStatus::TooLarge, "plugin-sized limit rejects a 70 KB request");

    // Tożsamość.
    check(status(R"({"id":"../x","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "path traversal in id");
    check(status(R"({"id":"a/b","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "slash in id");
    check(status(R"({"id":"a\\b","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "backslash in id");
    check(status(R"({"id":"..","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "dot-dot id");
    check(status(R"({"id":".","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "dot id");
    check(status(R"({"id":"abc.","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "trailing dot id (cancel marker collision on Windows)");
    check(status(R"({"id":"a.b","command":"ping"})") == EnvelopeStatus::Ok, "inner dot id is valid");
    check(status(R"({"id":"","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "empty id");
    check(status("{\"id\":\"" + std::string(81, 'a') + "\",\"command\":\"ping\"}") == EnvelopeStatus::InvalidIdentity, "81-character id");
    check(status("{\"id\":\"" + std::string(80, 'a') + "\",\"command\":\"ping\"}") == EnvelopeStatus::Ok, "80-character id");
    check(status(R"({"id":"réq","command":"ping"})") == EnvelopeStatus::InvalidIdentity, "non-ASCII id");
    check(status(R"({"id":"con","command":""})") == EnvelopeStatus::InvalidIdentity, "empty command");
    check(status("{\"id\":\"a\",\"command\":\"" + std::string(65, 'c') + "\"}") == EnvelopeStatus::InvalidIdentity, "65-character command");
    check(status(R"({"id":"a","command":"p\u0000ing"})") == EnvelopeStatus::InvalidIdentity, "NUL inside command");

    // Wersja protokołu.
    check(status(R"({"id":"a","command":"ping","protocol_version":2})") == EnvelopeStatus::UnsupportedProtocol, "protocol 2 is unsupported");
    check(status(R"({"id":"a","command":"ping","protocol_version":0})") == EnvelopeStatus::UnsupportedProtocol, "protocol 0 is unsupported");
    check(status(R"({"id":"a","command":"ping","protocol_version":99999999999})") == EnvelopeStatus::UnsupportedProtocol, "huge protocol is unsupported without overflow");
    check(status(R"({"id":"a","command":"ping","protocol_version":"1"})") == EnvelopeStatus::InvalidProtocolField, "string protocol_version");
    check(status(R"({"id":"a","command":"ping","protocol_version":1.0})") == EnvelopeStatus::InvalidProtocolField, "float protocol_version");
    check(status(R"({"id":"a","command":"ping","protocol_version":1})") == EnvelopeStatus::Ok, "protocol 1 is supported");

    // Termin.
    const std::uint64_t now = 1000000;
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":1060000})", now) == EnvelopeStatus::Ok, "deadline 60 s ahead");
    r = parseRequestEnvelope(R"({"id":"a","command":"ping","expires_at_unix_ms":1060000})", now);
    check(r.envelope.hasDeadline && r.envelope.deadlineMs == 1060000, "deadline is reported");
    check(parseRequestEnvelope(good, now).envelope.hasDeadline == false, "no deadline means the adapter uses the file time");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":1180000})", now) == EnvelopeStatus::Ok, "deadline exactly at the limit");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":1180001})", now) == EnvelopeStatus::DeadlineTooFar, "deadline past the limit");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":18446744073709551615})", now) == EnvelopeStatus::DeadlineTooFar, "uint64 max deadline");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":999999})", now) == EnvelopeStatus::Expired, "expired deadline");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":1000000})", now) == EnvelopeStatus::Expired, "deadline equal to now is expired");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":0})", now) == EnvelopeStatus::InvalidDeadline, "zero deadline");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":-5})", now) == EnvelopeStatus::InvalidDeadline, "negative deadline");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":"soon"})", now) == EnvelopeStatus::InvalidDeadline, "string deadline");
    check(status(R"({"id":"a","command":"ping","expires_at_unix_ms":1060000.5})", now) == EnvelopeStatus::InvalidDeadline, "float deadline");

    // Odporność na głębokie zagnieżdżenie.
    std::string deep = R"({"id":"a","command":"ping","x":)" + std::string(5000, '[') + std::string(5000, ']') + "}";
    check(status(deep) == EnvelopeStatus::Ok || status(deep) == EnvelopeStatus::Malformed, "deep nesting does not crash");
    check(validRequestId("abc-DEF_1.2") && !validRequestId("a b") && !validRequestId(""), "validRequestId rules");
    check(validCommandName("ping") && !validCommandName(""), "validCommandName rules");
    std::printf("RequestEnvelope tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
