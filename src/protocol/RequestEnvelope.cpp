#include "protocol/RequestEnvelope.hpp"

#include "json.hpp"

namespace devbridge::protocol {

using json = nlohmann::json;

bool validRequestId(const std::string& id) {
    if (id.empty() || id.size() > 80 || id == "." || id == ".." || id.back() == '.') return false;
    for (const char ch : id) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
              c == '.'))
            return false;
    }
    return true;
}

bool validCommandName(const std::string& command) {
    return !command.empty() && command.size() <= 64 && command.find('\0') == std::string::npos;
}

namespace {
EnvelopeResult fail(EnvelopeStatus status, const char* diagnostic, const char* message) {
    EnvelopeResult result;
    result.status = status;
    result.diagnostic = diagnostic;
    result.message = message;
    return result;
}
}  // namespace

EnvelopeResult parseRequestEnvelope(std::string_view text, std::uint64_t nowMs, const EnvelopeLimits& limits) {
    if (text.size() > limits.maxBytes) return fail(EnvelopeStatus::TooLarge, "request_too_large", "request exceeds the size limit");
    json request = json::parse(text.begin(), text.end(), nullptr, /*allow_exceptions=*/false);
    if (request.is_discarded() || !request.is_object() || !request.contains("id") || !request["id"].is_string() ||
        !request.contains("command") || !request["command"].is_string())
        return fail(EnvelopeStatus::Malformed, "malformed_request", "request is not a JSON object with string id and command");

    EnvelopeResult result;
    result.envelope.id = request["id"].get<std::string>();
    result.envelope.command = request["command"].get<std::string>();
    if (!validRequestId(result.envelope.id) || !validCommandName(result.envelope.command))
        return fail(EnvelopeStatus::InvalidIdentity, "invalid_request_identity", "request id or command is outside the allowed rules");
    result.envelope.protocolVersion = limits.supportedProtocol;
    if (request.contains("protocol_version")) {
        const json& value = request["protocol_version"];
        if (!value.is_number_integer()) {
            result.status = EnvelopeStatus::InvalidProtocolField;
            result.diagnostic = "invalid_request";
            result.message = "protocol_version must be an integer";
            return result;
        }
        const std::int64_t version = value.get<std::int64_t>();
        result.envelope.protocolVersion = (version > 1000000 || version < -1000000) ? -1 : static_cast<int>(version);
        if (result.envelope.protocolVersion != limits.supportedProtocol) {
            result.status = EnvelopeStatus::UnsupportedProtocol;
            result.diagnostic = "protocol_version_unsupported";
            result.message = "unsupported protocol version";
            return result;
        }
    }
    if (request.contains("expires_at_unix_ms")) {
        const json& value = request["expires_at_unix_ms"];
        // number_integer is signed; unsigned values above INT64_MAX are number_unsigned and are far past the limit.
        if (value.is_number_unsigned()) {
            const std::uint64_t deadline = value.get<std::uint64_t>();
            if (deadline == 0) {
                result.status = EnvelopeStatus::InvalidDeadline;
                result.diagnostic = "invalid_request";
                result.message = "expires_at_unix_ms must be a positive integer";
                return result;
            }
            if (deadline > nowMs + limits.maxLifetimeMs) {
                result.status = EnvelopeStatus::DeadlineTooFar;
                result.diagnostic = "invalid_request";
                result.message = "request deadline exceeds the 180 second limit";
                return result;
            }
            result.envelope.hasDeadline = true;
            result.envelope.deadlineMs = deadline;
            if (deadline <= nowMs) {
                result.status = EnvelopeStatus::Expired;
                result.diagnostic = "timeout";
                result.message = "request deadline expired before it was processed";
                return result;
            }
        } else {
            result.status = EnvelopeStatus::InvalidDeadline;
            result.diagnostic = "invalid_request";
            result.message = "expires_at_unix_ms must be a positive integer";
            return result;
        }
    }
    result.status = EnvelopeStatus::Ok;
    return result;
}

}  // namespace devbridge::protocol
