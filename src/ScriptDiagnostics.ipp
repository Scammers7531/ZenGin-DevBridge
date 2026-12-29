// Engine adapter for bounded, explicitly enabled Daedalus tracing.
constexpr std::uintptr_t kParserDoStack = 0x00791960;
devbridge::script::ScriptTrace scriptTraceData;
devbridge::script::ParserFrames scriptTraceFrames;
std::map<int, std::string> scriptTraceNames;
std::set<int> scriptTraceFilter;
std::vector<std::string> scriptTracePrefixes;
zCWorld* scriptTraceWorld = nullptr;
zCParser* scriptTraceParser = nullptr;
bool scriptTraceActive = false, scriptTracePreparing = false;
int scriptTraceIndex = 0, scriptTraceSymbolCount = 0;
std::uint64_t scriptTraceDeadline = 0;
std::uint64_t scriptTraceWorldGeneration = 0;
std::uint64_t scriptTraceMaxCalls = 10000;
std::uint64_t scriptTraceMaxDuration = 60000;
std::string scriptTraceStopReason;

std::uint64_t scriptTraceMicros() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

void stopScriptTrace(const char* reason) {
    scriptTraceActive = false;
    scriptTracePreparing = false;
    scriptTraceStopReason = reason;
    scriptTraceWorld = nullptr;
    scriptTraceParser = nullptr;
    // Without a trace the interpreter runs its original machine code.
    if (!devbridge::script::removeParserHook()) writeDiagnostic("script_trace_unhook_error");
}

bool scriptFunctionPosition(zCPar_Symbol* symbol, int& position) {
    position = 0;
    if (!symbol || symbol->type != zPAR_TYPE_FUNC || (symbol->flags & zPAR_FLAG_EXTERNAL)) return false;
    symbol->GetStackPos(position, 0);
    return position > 0;
}

void onScriptFunctionEnter(void* self, int position, std::uintptr_t frame) noexcept {
    if (!scriptTraceActive || self != scriptTraceParser) return;
    try {
        if (GetTickCount64() >= scriptTraceDeadline || scriptTraceData.totalCalls() >= scriptTraceMaxCalls ||
            currentWorld() != scriptTraceWorld || scriptTraceWorldGeneration != vobHandleRegistry.worldGeneration) {
            stopScriptTrace("limit_or_world_changed");
            return;
        }
        RuntimePerfScope timing(RuntimePerfMetric::ScriptTraceHook);
        scriptTraceFrames.enter(frame, position);
        scriptTraceData.enter(position, unixTimeMs(), scriptTraceMicros());
    } catch (...) {
        stopScriptTrace("trace_error");
    }
}

void onScriptFunctionLeave(std::uintptr_t frame) noexcept {
    if (!scriptTraceActive) return;
    try {
        RuntimePerfScope timing(RuntimePerfMetric::ScriptTraceHook);
        int position = 0;
        if (scriptTraceFrames.leave(frame, position)) scriptTraceData.exit(position, scriptTraceMicros());
    } catch (...) {
        stopScriptTrace("trace_error");
    }
}
// Resolve names in small batches outside the interpreter hook. The parser is never
// retained across a world change, and no script condition is executed here.
void pumpScriptTrace() {
    if (!scriptTraceActive && !scriptTracePreparing) return;
    if (!currentWorld() || currentWorld() != scriptTraceWorld ||
        scriptTraceWorldGeneration != vobHandleRegistry.worldGeneration || parser != scriptTraceParser ||
        !gameMan || !gameMan->IsGameRunning()) {
        stopScriptTrace("world_changed");
        return;
    }
    if (scriptTraceActive) {
        if (GetTickCount64() >= scriptTraceDeadline) stopScriptTrace("duration_limit");
        return;
    }
    RuntimePerfScope timing(RuntimePerfMetric::ScriptTraceIndex);
    const auto started = std::chrono::steady_clock::now();
    int batch = 0;
    while (scriptTraceIndex < scriptTraceSymbolCount && batch < 512) {
        if ((batch & 15) == 0 && std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(1)) break;
        zCPar_Symbol* symbol = parser->GetSymbol(scriptTraceIndex++);
        ++batch;
        int position = 0;
        if (!scriptFunctionPosition(symbol, position)) continue;
        const std::string name = transcode(symbol->name.ToChar(), 1250, CP_UTF8);
        if (scriptTraceNames.size() < 60000) scriptTraceNames.emplace(position, name);
        for (const auto& prefix : scriptTracePrefixes) {
            if (name.rfind(prefix, 0) == 0) {
                if (scriptTraceFilter.size() >= 4096) { stopScriptTrace("filter_limit"); return; }
                scriptTraceFilter.insert(position);
                break;
            }
        }
    }
    if (scriptTraceIndex < scriptTraceSymbolCount) return;
    if (!scriptTracePrefixes.empty() && scriptTraceFilter.empty()) { stopScriptTrace("filter_empty"); return; }
    scriptTraceData.setFilter(scriptTraceFilter);
    scriptTracePreparing = false;
    scriptTraceActive = true;
    scriptTraceDeadline = GetTickCount64() + scriptTraceMaxDuration;
}

json scriptTraceResponse(const json& request) {
    const std::string action = request.value("action", std::string("status"));
    const BridgeSettings& settings = bridgeSettings();
    if (action == "stop") stopScriptTrace("client_stop");
    else if (action == "start") {
        if (!settings.configValid || !settings.allowScriptTracing)
            fail("capability_disabled", "script tracing is disabled in local configuration");
        if (scriptTraceActive || scriptTracePreparing) fail("operation_busy", "script trace is already running");
        if (!parser || !currentWorld() || !gameMan || !gameMan->IsGameRunning())
            fail("parser_unavailable", "active world and parser are required");
        const int duration = boundedRequestInt(request, "max_duration_ms", 60000, 1000, 600000);
        const int maxCalls = boundedRequestInt(request, "max_calls", 10000, 1, 100000);
        std::set<int> filters, tracepoints;
        std::vector<std::string> prefixes;
        for (const char* key : {"functions", "prefixes", "tracepoints"}) {
            if (!request.contains(key)) continue;
            const auto& list = request[key];
            if (!list.is_array() || list.size() > 8) fail("invalid_request", "trace filters must be arrays of at most 8 names");
            for (const auto& value : list) {
                if (!value.is_string() || !validSymbolName(value.get<std::string>()))
                    fail("invalid_request", "trace names must be printable ASCII");
                const std::string name = value.get<std::string>();
                if (std::string(key) == "prefixes") { prefixes.push_back(name); continue; }
                const zSTRING symbolName(name.c_str());
                const int index = parser->GetIndex(symbolName);
                int position = 0;
                if (index < 0 || !scriptFunctionPosition(parser->GetSymbol(index), position))
                    fail("configured_symbol_missing", "script function not found or external: " + name);
                (std::string(key) == "tracepoints" ? tracepoints : filters).insert(position);
            }
        }
        const int count = parser->symtab.GetNumInList();
        if (count < 0 || count > 200000) fail("symbol_table_limit", "symbol table exceeds trace indexing limit");
        if (request.contains("record_recent") && !request["record_recent"].is_boolean())
            fail("invalid_request", "record_recent must be a boolean");
        if (!devbridge::script::installParserHook(kParserDoStack, {&onScriptFunctionEnter, &onScriptFunctionLeave}))
            fail("parser_unavailable", "the script interpreter code differs from the supported game version");
        scriptTraceFrames.clear();
        scriptTraceData.reset();
        scriptTraceData.setTracepoints(tracepoints);
        scriptTraceData.setRecordRecent(request.value("record_recent", false));
        scriptTraceNames.clear();
        scriptTraceFilter = std::move(filters);
        scriptTracePrefixes = std::move(prefixes);
        scriptTraceIndex = 0; scriptTraceSymbolCount = count;
        scriptTraceWorld = currentWorld(); scriptTraceParser = parser;
        scriptTraceWorldGeneration = vobHandleRegistry.worldGeneration;
        scriptTraceMaxCalls = static_cast<std::uint64_t>(maxCalls);
        scriptTraceMaxDuration = static_cast<std::uint64_t>(duration);
        scriptTraceStopReason.clear();
        scriptTracePreparing = true;
    } else if (action != "status" && action != "read") {
        fail("invalid_request", "script_trace action must be status, start, stop, or read");
    }
    json result = {{"ok", true}, {"enabled", settings.configValid && settings.allowScriptTracing},
        {"active", scriptTraceActive}, {"preparing", scriptTracePreparing},
        {"indexed_symbols", scriptTraceIndex}, {"symbol_count", scriptTraceSymbolCount},
        {"stop_reason", scriptTraceStopReason}, {"source", "zCParser::DoStack"},
        {"total_calls", scriptTraceData.totalCalls()}, {"functions_seen", scriptTraceData.functions().size()},
        {"max_depth", scriptTraceData.maxDepth()}, {"dropped_functions", scriptTraceData.droppedFunctions()},
        {"dropped_hits", scriptTraceData.droppedHits()}, {"unbalanced_exits", scriptTraceData.unbalancedExits()}};
    if (action != "read") return result;
    const int limit = boundedRequestInt(request, "limit", 32, 1, 64);
    const auto nameOf = [](int pos) -> json {
        const auto it = scriptTraceNames.find(pos);
        return it == scriptTraceNames.end() ? json(nullptr) : json(it->second);
    };
    json top = json::array(), hits = json::array(), recent = json::array();
    for (const auto& row : scriptTraceData.top(static_cast<std::size_t>(limit), devbridge::script::SortBy::Calls)) {
        const auto& s = row.second;
        top.push_back({{"position", row.first}, {"function", nameOf(row.first)}, {"calls", s.calls},
            {"inclusive_us", s.inclusiveUs}, {"max_us", s.maxUs}, {"max_depth", s.maxDepth}});
    }
    for (const auto& hit : scriptTraceData.hits()) {
        json stack = json::array();
        for (int position : hit.stack) stack.push_back({{"position", position}, {"function", nameOf(position)}});
        hits.push_back({{"position", hit.position}, {"function", nameOf(hit.position)}, {"at_unix_ms", hit.atMs}, {"stack", stack}});
    }
    for (const auto& row : scriptTraceData.recent())
        recent.push_back({{"position", row.position}, {"function", nameOf(row.position)},
            {"depth", row.depth}, {"at_unix_ms", row.atMs}, {"duration_us", row.durationUs}});
    result["top"] = std::move(top); result["tracepoint_hits"] = std::move(hits); result["recent_calls"] = std::move(recent);
    return result;
}
