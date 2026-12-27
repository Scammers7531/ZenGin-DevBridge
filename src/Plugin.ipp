#ifdef null
#undef null
#endif
#include "json.hpp"
#include <windows.h>
#include "../third_party/gothic-api/ZenGin/Gothic_II_Addon/API/oLogManager.h"
#include "../third_party/gothic-api/ZenGin/Gothic_II_Addon/API/oGuilds.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cwchar>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#ifndef DEVBRIDGE_VERSION
#define DEVBRIDGE_VERSION "development"
#endif
#ifndef DEVBRIDGE_PROTOCOL_VERSION
#define DEVBRIDGE_PROTOCOL_VERSION 1
#endif

namespace GOTHIC_NAMESPACE {
namespace {
using json = nlohmann::json;

// Read-only, process-local health snapshot. It contains no engine pointers.
// The mapped view lives until process exit, including while IPC jobs finish.
struct RuntimeHealthSnapshot {
    volatile LONG magic, pid, renderTick, menuTick, pumpStart, pumpEnd;
    volatile LONG workerStart, workerEnd, activeWorkers, activePump;
};
static_assert(sizeof(RuntimeHealthSnapshot) == 10 * sizeof(LONG), "health layout");
std::atomic<RuntimeHealthSnapshot*> runtimeHealth{nullptr};
HANDLE runtimeHealthMapping = nullptr;

RuntimeHealthSnapshot* initializeRuntimeHealth() noexcept {
    auto* existing = runtimeHealth.load(std::memory_order_acquire);
    if (existing) return existing;
    static std::atomic_flag attempted = ATOMIC_FLAG_INIT;
    if (attempted.test_and_set()) return nullptr;
    wchar_t name[80]{};
    std::swprintf(name, sizeof(name) / sizeof(name[0]), L"Local\\ZenGinDevBridgeHealth-%lu", GetCurrentProcessId());
    HANDLE mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                                        sizeof(RuntimeHealthSnapshot), name);
    if (!mapping) return nullptr;
    if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(mapping); return nullptr; }
    auto* view = static_cast<RuntimeHealthSnapshot*>(MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, 0));
    if (!view) { CloseHandle(mapping); return nullptr; }
    // Keep the named section discoverable for read-only health clients.
    runtimeHealthMapping = mapping;
    InterlockedExchange(&view->pid, static_cast<LONG>(GetCurrentProcessId()));
    InterlockedExchange(&view->magic, 0x44424831);
    runtimeHealth.store(view, std::memory_order_release);
    return view;
}

void healthTick(volatile LONG* value) noexcept {
    InterlockedExchange(value, static_cast<LONG>(GetTickCount()));
}

struct RuntimeWorkerHealth {
    RuntimeHealthSnapshot* state = runtimeHealth.load(std::memory_order_acquire);
    RuntimeWorkerHealth() noexcept {
        if (state) { InterlockedIncrement(&state->activeWorkers); healthTick(&state->workerStart); }
    }
    ~RuntimeWorkerHealth() {
        if (state) { healthTick(&state->workerEnd); InterlockedDecrement(&state->activeWorkers); }
    }
};

enum class RuntimePerfMetric : std::size_t {
    RenderHookTotal,
    RenderPump,
    RenderEngine,
    MenuHookTotal,
    MenuPump,
    MenuEngine,
    ScreenshotCapture,
    CombatController,
    ConfigurationReadParse,
    IpcRequestReadParse,
    IpcCancelCheckQueue,
    IpcRequestDispatch,
    IpcResponseWrite,
    DiagnosticWrite,
    HeartbeatWrite,
    LifecycleDiagnostics,
    TargetAiObserver,
    VobHandleResolve,
    VobHandleWorldScan,
    PlayerAiHookTotal,
    PlayerAiEngine,
    NpcDamageHookTotal,
    NpcDamageEngine,
    ParadeHookTotal,
    ParadeEngine,
    NavigationTick,
    NavigationGeometry,
    ScriptTraceHook,
    ScriptTraceIndex,
    DiagnosticWatch,
    VisualDiagnostics,
    NavigationUpdate,
    NavigationGraph,
    NavigationLocal,
    NavigationObstacles,
    AutonomousCombatFrame,
    Count
};

constexpr std::size_t kRuntimePerfMetricCount = static_cast<std::size_t>(RuntimePerfMetric::Count);

struct RuntimePerfAggregate {
    std::uint64_t samples = 0;
    std::uint64_t totalTicks = 0;
    std::uint64_t maximumTicks = 0;
    std::uint64_t over1Ms = 0;
    std::uint64_t over5Ms = 0;
    std::uint64_t over16Ms = 0;
};

struct RuntimePerfAtomicAggregate {
    std::atomic<std::uint64_t> samples{0};
    std::atomic<std::uint64_t> totalTicks{0};
    std::atomic<std::uint64_t> maximumTicks{0};
    std::atomic<std::uint64_t> over1Ms{0};
    std::atomic<std::uint64_t> over5Ms{0};
    std::atomic<std::uint64_t> over16Ms{0};
    std::atomic<std::uint64_t> failures{0};
};

struct RuntimePerfDataset {
    std::array<RuntimePerfAggregate, kRuntimePerfMetricCount> hooks{};
    std::array<std::uint64_t, 8> navigationUpdateHistogram{};
    std::array<std::uint64_t, 8> frameHistogram{};
    std::uint64_t frameSamples = 0;
    std::uint64_t frameTotalTicks = 0;
    std::uint64_t frameMaximumTicks = 0;
    std::uint64_t framesOver33Ms = 0;
    std::uint64_t framesOver50Ms = 0;
    std::uint64_t framesOver100Ms = 0;
    std::uint64_t engineFrameSamples = 0;
    double engineFrameTotalMs = 0.0;
    double engineFrameMaximumMs = 0.0;
};

RuntimePerfDataset runtimePerfLifetime;
RuntimePerfDataset runtimePerfLastFight;
RuntimePerfAtomicAggregate runtimePerfBackgroundDiagnostics;
RuntimePerfAtomicAggregate runtimePerfBackgroundHeartbeats;
RuntimePerfAtomicAggregate runtimePerfBackgroundCancelChecks;
bool runtimePerfCombatActive = false;
std::uint64_t runtimePerfPreviousFrameCounter = 0;

std::uint64_t runtimePerfFrequency() noexcept {
    static const std::uint64_t frequency = []() noexcept {
        LARGE_INTEGER value{};
        return QueryPerformanceFrequency(&value) && value.QuadPart > 0 ?
            static_cast<std::uint64_t>(value.QuadPart) : std::uint64_t{0};
    }();
    return frequency;
}

std::uint64_t runtimePerfCounter() noexcept {
    LARGE_INTEGER value{};
    return QueryPerformanceCounter(&value) && value.QuadPart > 0 ?
        static_cast<std::uint64_t>(value.QuadPart) : std::uint64_t{0};
}

void addRuntimePerfSample(RuntimePerfAggregate& aggregate, std::uint64_t elapsedTicks) noexcept {
    if (elapsedTicks == 0) return;
    const std::uint64_t frequency = runtimePerfFrequency();
    if (frequency == 0) return;
    ++aggregate.samples;
    aggregate.totalTicks += elapsedTicks;
    aggregate.maximumTicks = std::max(aggregate.maximumTicks, elapsedTicks);
    if (elapsedTicks >= frequency / 1000) ++aggregate.over1Ms;
    if (elapsedTicks >= frequency / 200) ++aggregate.over5Ms;
    if (elapsedTicks >= frequency / 62) ++aggregate.over16Ms;
}

void addNavigationUpdateHistogram(RuntimePerfDataset& data, std::uint64_t ticks) noexcept {
    const auto frequency = runtimePerfFrequency();
    if (!frequency || !ticks) return;
    constexpr std::array<double, 7> limitsUs{10, 25, 50, 100, 250, 500, 1000};
    const double micros = static_cast<double>(ticks) * (1000000.0 / static_cast<double>(frequency));
    const auto bucket = std::lower_bound(limitsUs.begin(), limitsUs.end(), micros) - limitsUs.begin();
    ++data.navigationUpdateHistogram[static_cast<std::size_t>(bucket)];
}

void recordRuntimePerfSample(RuntimePerfMetric metric, std::uint64_t startCounter,
                             bool combatSample) noexcept {
    if (startCounter == 0) return;
    const std::uint64_t endCounter = runtimePerfCounter();
    if (endCounter <= startCounter) return;
    const std::size_t index = static_cast<std::size_t>(metric);
    if (index >= kRuntimePerfMetricCount) return;
    addRuntimePerfSample(runtimePerfLifetime.hooks[index], endCounter - startCounter);
    if (metric == RuntimePerfMetric::NavigationUpdate) addNavigationUpdateHistogram(runtimePerfLifetime, endCounter - startCounter);
    if (combatSample) addRuntimePerfSample(runtimePerfLastFight.hooks[index], endCounter - startCounter);
    if (combatSample && metric == RuntimePerfMetric::NavigationUpdate) addNavigationUpdateHistogram(runtimePerfLastFight, endCounter - startCounter);
}

void recordRuntimePerfDuration(RuntimePerfMetric metric, std::uint64_t elapsedTicks,
                               bool combatSample) noexcept {
    if (elapsedTicks == 0) return;
    const std::size_t index = static_cast<std::size_t>(metric);
    if (index >= kRuntimePerfMetricCount) return;
    addRuntimePerfSample(runtimePerfLifetime.hooks[index], elapsedTicks);
    if (metric == RuntimePerfMetric::NavigationUpdate) addNavigationUpdateHistogram(runtimePerfLifetime, elapsedTicks);
    if (combatSample) addRuntimePerfSample(runtimePerfLastFight.hooks[index], elapsedTicks);
    if (combatSample && metric == RuntimePerfMetric::NavigationUpdate) addNavigationUpdateHistogram(runtimePerfLastFight, elapsedTicks);
}

struct RuntimePerfScope {
    RuntimePerfMetric metric;
    std::uint64_t startCounter;
    bool combatSample;

    explicit RuntimePerfScope(RuntimePerfMetric value, bool enabled = true) noexcept
        : metric(value), startCounter(enabled ? runtimePerfCounter() : 0),
          combatSample(enabled && runtimePerfCombatActive) {}

    RuntimePerfScope(RuntimePerfMetric value, bool enabled, bool combatSampleOverride) noexcept
        : metric(value), startCounter(enabled ? runtimePerfCounter() : 0),
          combatSample(enabled && combatSampleOverride) {}

    RuntimePerfScope(const RuntimePerfScope&) = delete;
    RuntimePerfScope& operator=(const RuntimePerfScope&) = delete;

    ~RuntimePerfScope() noexcept { recordRuntimePerfSample(metric, startCounter, combatSample); }
};

void resetRuntimePerfFight() noexcept {
    runtimePerfLastFight = RuntimePerfDataset{};
    runtimePerfPreviousFrameCounter = 0;
}

void recordRuntimeFrameSample(std::uint64_t nowCounter, bool combatSample) noexcept {
    if (nowCounter == 0) return;
    const std::uint64_t frequency = runtimePerfFrequency();
    if (frequency == 0) return;
    if (runtimePerfPreviousFrameCounter != 0 && nowCounter > runtimePerfPreviousFrameCounter) {
        const std::uint64_t interval = nowCounter - runtimePerfPreviousFrameCounter;
        auto record = [interval, frequency](RuntimePerfDataset& dataset) noexcept {
            ++dataset.frameSamples;
            dataset.frameTotalTicks += interval;
            dataset.frameMaximumTicks = std::max(dataset.frameMaximumTicks, interval);
            if (interval > frequency / 30) ++dataset.framesOver33Ms;
            if (interval > frequency / 20) ++dataset.framesOver50Ms;
            if (interval > frequency / 10) ++dataset.framesOver100Ms;
            const double milliseconds = static_cast<double>(interval) * 1000.0 / static_cast<double>(frequency);
            const double limits[] = {8.0, 12.0, 16.7, 20.0, 33.3, 50.0, 100.0};
            std::size_t bucket = 0;
            while (bucket < 7 && milliseconds > limits[bucket]) ++bucket;
            ++dataset.frameHistogram[bucket];
        };
        record(runtimePerfLifetime);
        if (combatSample) record(runtimePerfLastFight);
    }
    runtimePerfPreviousFrameCounter = nowCounter;
    if (!ztimer || !std::isfinite(ztimer->frameTimeFloatSecs) || ztimer->frameTimeFloatSecs < 0.0f)
        return;
    const double engineMilliseconds = static_cast<double>(ztimer->frameTimeFloatSecs) * 1000.0;
    auto recordEngine = [engineMilliseconds](RuntimePerfDataset& dataset) noexcept {
        ++dataset.engineFrameSamples;
        dataset.engineFrameTotalMs += engineMilliseconds;
        dataset.engineFrameMaximumMs = std::max(dataset.engineFrameMaximumMs, engineMilliseconds);
    };
    recordEngine(runtimePerfLifetime);
    if (combatSample) recordEngine(runtimePerfLastFight);
}

json runtimePerfAggregateJson(const RuntimePerfAggregate& value) {
    const double frequency = static_cast<double>(runtimePerfFrequency());
    return {
        {"samples", value.samples},
        {"average_us", value.samples && frequency > 0.0 ?
            (static_cast<double>(value.totalTicks) * 1000000.0 / frequency) / value.samples : 0.0},
        {"maximum_us", frequency > 0.0 ? static_cast<double>(value.maximumTicks) * 1000000.0 / frequency : 0.0},
        {"over_1ms", value.over1Ms}, {"over_5ms", value.over5Ms}, {"over_16ms", value.over16Ms}};
}

void recordRuntimePerfAsync(RuntimePerfAtomicAggregate& aggregate, std::uint64_t elapsedTicks,
                            bool succeeded) noexcept {
    if (!succeeded) aggregate.failures.fetch_add(1, std::memory_order_relaxed);
    if (elapsedTicks == 0) return;
    const std::uint64_t frequency = runtimePerfFrequency();
    if (frequency == 0) return;
    aggregate.samples.fetch_add(1, std::memory_order_relaxed);
    aggregate.totalTicks.fetch_add(elapsedTicks, std::memory_order_relaxed);
    std::uint64_t maximum = aggregate.maximumTicks.load(std::memory_order_relaxed);
    while (maximum < elapsedTicks && !aggregate.maximumTicks.compare_exchange_weak(
        maximum, elapsedTicks, std::memory_order_relaxed, std::memory_order_relaxed)) {}
    if (elapsedTicks >= frequency / 1000) aggregate.over1Ms.fetch_add(1, std::memory_order_relaxed);
    if (elapsedTicks >= frequency / 200) aggregate.over5Ms.fetch_add(1, std::memory_order_relaxed);
    if (elapsedTicks >= frequency / 62) aggregate.over16Ms.fetch_add(1, std::memory_order_relaxed);
}

json runtimePerfAsyncAggregateJson(const RuntimePerfAtomicAggregate& value) {
    RuntimePerfAggregate aggregate;
    aggregate.samples = value.samples.load(std::memory_order_relaxed);
    aggregate.totalTicks = value.totalTicks.load(std::memory_order_relaxed);
    aggregate.maximumTicks = value.maximumTicks.load(std::memory_order_relaxed);
    aggregate.over1Ms = value.over1Ms.load(std::memory_order_relaxed);
    aggregate.over5Ms = value.over5Ms.load(std::memory_order_relaxed);
    aggregate.over16Ms = value.over16Ms.load(std::memory_order_relaxed);
    json result = runtimePerfAggregateJson(aggregate);
    result["failures"] = value.failures.load(std::memory_order_relaxed);
    return result;
}

json runtimePerfDatasetJson(const RuntimePerfDataset& value) {
    const double frequency = static_cast<double>(runtimePerfFrequency());
    const double averageFrameMs = value.frameSamples && frequency > 0.0 ?
        static_cast<double>(value.frameTotalTicks) * 1000.0 / frequency / value.frameSamples : 0.0;
    const double maximumFrameMs = frequency > 0.0 ?
        static_cast<double>(value.frameMaximumTicks) * 1000.0 / frequency : 0.0;
    const double averageEngineMs = value.engineFrameSamples ?
        value.engineFrameTotalMs / value.engineFrameSamples : 0.0;
    const double ratio = averageEngineMs > 0.0 ? averageFrameMs / averageEngineMs : 0.0;
    const double upperBounds[] = {8.0, 12.0, 16.7, 20.0, 33.3, 50.0, 100.0, maximumFrameMs};
    auto percentileUpperBound = [&value, &upperBounds](double percentile) {
        if (value.frameSamples == 0) return 0.0;
        const std::uint64_t target = static_cast<std::uint64_t>(std::ceil(value.frameSamples * percentile));
        std::uint64_t cumulative = 0;
        for (std::size_t index = 0; index < value.frameHistogram.size(); ++index) {
            cumulative += value.frameHistogram[index];
            if (cumulative >= target) return upperBounds[index];
        }
        return upperBounds[7];
    };
    json hooks = json::object();
    const char* names[] = {"render_hook_total", "render_runtime_pump", "render_engine_original",
        "menu_hook_total", "menu_runtime_pump", "menu_engine_original", "screenshot_capture",
        "combat_controller_tick", "configuration_read_parse", "ipc_request_read_parse",
        "ipc_cancel_check_queue",
        "ipc_request_dispatch", "ipc_response_write",
        "diagnostic_write", "heartbeat_write", "lifecycle_diagnostics", "target_ai_observer",
        "vob_handle_resolve", "vob_handle_world_scan",
        "player_ai_hook_total", "player_ai_engine_original", "npc_damage_hook_total",
        "npc_damage_engine_original", "parade_hook_total", "parade_engine_original",
        "navigation_tick", "navigation_geometry", "script_trace_hook", "script_trace_index",
        "diagnostic_watch", "visual_diagnostics", "navigation_update", "navigation_graph",
        "navigation_local", "navigation_obstacles", "autonomous_combat_frame"};
    for (std::size_t index = 0; index < kRuntimePerfMetricCount; ++index)
        hooks[names[index]] = runtimePerfAggregateJson(value.hooks[index]);
    constexpr const char* navigationBuckets[] = {"le_10us", "le_25us", "le_50us", "le_100us",
        "le_250us", "le_500us", "le_1000us", "gt_1000us"};
    json navigationHistogram = json::object();
    for (std::size_t index = 0; index < value.navigationUpdateHistogram.size(); ++index)
        navigationHistogram[navigationBuckets[index]] = value.navigationUpdateHistogram[index];
    hooks["navigation_update"]["histogram_us"] = std::move(navigationHistogram);
    json histogram = json::object();
    const char* histogramNames[] = {"le_8ms", "le_12ms", "le_16_7ms", "le_20ms",
        "le_33_3ms", "le_50ms", "le_100ms", "gt_100ms"};
    for (std::size_t index = 0; index < value.frameHistogram.size(); ++index)
        histogram[histogramNames[index]] = value.frameHistogram[index];
    return {
        {"frame_interval_source", "QPC intervals between oCGame::RenderBlit hook entries"},
        {"real_frame_interval", {{"samples", value.frameSamples}, {"average_ms", averageFrameMs},
            {"p50_upper_bound_ms", percentileUpperBound(0.50)}, {"p95_upper_bound_ms", percentileUpperBound(0.95)},
            {"maximum_ms", maximumFrameMs}, {"over_33ms", value.framesOver33Ms},
            {"over_50ms", value.framesOver50Ms}, {"over_100ms", value.framesOver100Ms}, {"histogram", histogram}}},
        {"engine_frame_time", {{"source", "ztimer->frameTimeFloatSecs"},
            {"samples", value.engineFrameSamples}, {"average_ms", averageEngineMs},
            {"maximum_ms", value.engineFrameMaximumMs}, {"real_interval_to_engine_time_ratio", ratio}}},
        {"hook_time", std::move(hooks)}};
}

json runtimePerformanceSnapshot() {
    return {{"clock", "QueryPerformanceCounter"}, {"combat_active", runtimePerfCombatActive},
        {"current_or_last_fight", runtimePerfDatasetJson(runtimePerfLastFight)},
        {"process_lifetime", runtimePerfDatasetJson(runtimePerfLifetime)},
        {"background_file_io", {{"diagnostic_write", runtimePerfAsyncAggregateJson(runtimePerfBackgroundDiagnostics)},
            {"heartbeat_write", runtimePerfAsyncAggregateJson(runtimePerfBackgroundHeartbeats)},
            {"cancel_marker_check", runtimePerfAsyncAggregateJson(runtimePerfBackgroundCancelChecks)}}}};
}

constexpr int kProtocolVersion = DEVBRIDGE_PROTOCOL_VERSION;
constexpr std::uint64_t kMaximumRequestLifetimeMs = 180000;
constexpr std::uint64_t kLegacyRequestLifetimeMs = 120000;
constexpr wchar_t kDefaultExchangeDirectory[] = L"ZenGinDevBridge";
constexpr wchar_t kConfigurationFile[] = L"ZenGinDevBridge.config.json";

struct BridgeSettings {
    bool loaded = false;
    bool configValid = true;
    bool allowCameraControl = false;
    bool allowScenarioStart = false;
    bool allowPlayerControl = false;
    bool allowMenuControl = false;
    bool allowSaveOperations = false;
    bool allowDialogueControl = false;
    bool allowWorldInteractions = false;
    bool allowCombatControl = false;
    bool allowTestSetup = false;
    bool allowScriptTracing = false;
    bool allowScriptConditions = false;
    std::vector<std::string> testSetupSymbols;
    std::filesystem::path gameRoot;
    std::filesystem::path exchangeDir;
    std::string configError;
    std::string scenarioRequestSymbol;
    json scenarios = json::object();
    json statusSymbols = json::object();
};

struct BridgeSettingsLoadJob {
    BridgeSettings settings;
    std::uint64_t elapsedTicks = 0;
    bool combatSample = false;
};

BridgeSettingsLoadJob* pendingBridgeSettingsLoad = nullptr;
std::atomic<bool> bridgeSettingsLoadFinished{false};

BridgeSettings& bridgeSettings() {
    static BridgeSettings value;
    return value;
}

bool classIsOrDerives(zCVob* vob, zCClassDef* expected);
zCVob* resolveVobHandle(const std::string& id, zCWorld* world);

bool validRequestId(const std::string& id);
void advanceVobHandleGeneration();
std::uint64_t currentWorldGeneration();

std::uint64_t unixTimeMs() {
    FILETIME fileTime{};
    GetSystemTimeAsFileTime(&fileTime);
    ULARGE_INTEGER ticks{};
    ticks.LowPart = fileTime.dwLowDateTime;
    ticks.HighPart = fileTime.dwHighDateTime;
    constexpr std::uint64_t kWindowsToUnixEpochMs = 11644473600000ULL;
    return ticks.QuadPart / 10000ULL - kWindowsToUnixEpochMs;
}

bool validSymbolName(const std::string& value) {
    if (value.empty() || value.size() > 128) return false;
    for (unsigned char c : value) {
        if (c < 0x20 || c > 0x7e) return false;
    }
    return true;
}

bool validDirectoryName(const std::string& value) {
    if (value.empty() || value.size() > 64 || value == "." || value == ".." ||
        value.back() == '.') return false;
    for (unsigned char c : value) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) return false;
    }
    return true;
}

BridgeSettings readBridgeSettingsFromDisk() {
    BridgeSettings settings;
    settings.loaded = true;

    wchar_t exe[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)));
    if (length == 0 || length >= std::size(exe)) {
        settings.configValid = false;
        settings.configError = "cannot_resolve_game_root";
        return settings;
    }

    settings.gameRoot = std::filesystem::path(exe).parent_path().parent_path();
    settings.exchangeDir = settings.gameRoot / kDefaultExchangeDirectory;
    const auto configPath = settings.gameRoot / kConfigurationFile;
    std::error_code ec;
    const auto configSize = std::filesystem::file_size(configPath, ec);
    if (ec == std::errc::no_such_file_or_directory) return settings;
    if (ec) {
        settings.configValid = false;
        settings.configError = "cannot_read_configuration";
        return settings;
    }
    if (configSize > 16384) {
        settings.configValid = false;
        settings.configError = "configuration_too_large";
        return settings;
    }

    try {
        std::ifstream input(configPath, std::ios::binary);
        if (!input) throw std::runtime_error("cannot_open_configuration");
        const json config = json::parse(input);
        if (!config.is_object() || config.value("config_version", 1) != 1)
            throw std::runtime_error("unsupported_configuration_version");

        if (config.contains("exchange_directory")) {
            if (!config["exchange_directory"].is_string())
                throw std::runtime_error("exchange_directory_must_be_a_name");
            const std::string name = config["exchange_directory"].get<std::string>();
            if (!validDirectoryName(name))
                throw std::runtime_error("exchange_directory_must_be_a_single_local_folder_name");
            settings.exchangeDir = settings.gameRoot / std::filesystem::path(name);
        }

        settings.allowCameraControl = config.value("allow_camera_control", false);
        settings.allowScenarioStart = config.value("allow_scenario_start", false);
        settings.allowPlayerControl = config.value("allow_player_control", false);
        settings.allowMenuControl = config.value("allow_menu_control", false);
        settings.allowSaveOperations = config.value("allow_save_operations", false);
        settings.allowDialogueControl = config.value("allow_dialogue_control", false);
        settings.allowWorldInteractions = config.value("allow_world_interactions", false);
        settings.allowCombatControl = config.value("allow_combat_control", false);
        settings.allowTestSetup = config.value("allow_test_setup", false);
        settings.allowScriptTracing = config.value("allow_script_tracing", false);
        settings.allowScriptConditions = config.value("allow_script_conditions", false);
        if (config.contains("test_setup_symbols")) {
            const auto& symbols = config["test_setup_symbols"];
            if (!symbols.is_array() || symbols.size() > 32)
                throw std::runtime_error("invalid_test_setup_symbols");
            for (const auto& entry : symbols) {
                if (!entry.is_string() || !validSymbolName(entry.get<std::string>()))
                    throw std::runtime_error("invalid_test_setup_symbol");
                settings.testSetupSymbols.push_back(entry.get<std::string>());
            }
        }
        if (config.contains("scenario_dispatch")) {
            const auto& dispatch = config["scenario_dispatch"];
            if (!dispatch.is_object())
                throw std::runtime_error("scenario_dispatch_must_be_an_object");
            settings.scenarioRequestSymbol = dispatch.value("request_symbol", std::string{});
            settings.scenarios = dispatch.value("scenarios", json::object());
            settings.statusSymbols = dispatch.value("status_symbols", json::object());
            if (!settings.scenarios.is_object() || !settings.statusSymbols.is_object())
                throw std::runtime_error("scenario_maps_must_be_objects");
            if (settings.scenarios.size() > 64 || settings.statusSymbols.size() > 64)
                throw std::runtime_error("scenario_maps_exceed_limit");
            if (!settings.scenarioRequestSymbol.empty() &&
                !validSymbolName(settings.scenarioRequestSymbol))
                throw std::runtime_error("invalid_scenario_request_symbol");
            for (auto it = settings.scenarios.begin(); it != settings.scenarios.end(); ++it) {
                if (it.key().empty() || it.key().size() > 64 || it.key().find('\0') != std::string::npos ||
                    !it.value().is_number_integer() || it.value().get<int>() < 1 ||
                    it.value().get<int>() > 32767)
                    throw std::runtime_error("invalid_scenario_mapping");
            }
            for (auto it = settings.statusSymbols.begin(); it != settings.statusSymbols.end(); ++it) {
                if (it.key().empty() || it.key().size() > 64 || it.key().find('\0') != std::string::npos || !it.value().is_string() ||
                    !validSymbolName(it.value().get<std::string>()))
                    throw std::runtime_error("invalid_status_symbol_mapping");
                if (it.key() == "id" || it.key() == "command" || it.key() == "ok" ||
                    it.key() == "error" || it.key() == "error_code" ||
                    it.key() == "protocol_version" || it.key() == "plugin_version" ||
                    it.key() == "scenario_status")
                    throw std::runtime_error("reserved_status_alias");
            }
        }
    } catch (const std::exception& error) {
        settings.configValid = false;
        settings.allowCameraControl = false;
        settings.allowScenarioStart = false;
        settings.allowPlayerControl = false;
        settings.allowMenuControl = false;
        settings.allowSaveOperations = false;
        settings.allowDialogueControl = false;
        settings.allowWorldInteractions = false;
        settings.allowCombatControl = false;
        settings.allowTestSetup = false;
        settings.allowScriptTracing = false;
        settings.allowScriptConditions = false;
        settings.configError = error.what();
    }
    return settings;
}

DWORD WINAPI bridgeSettingsLoadWorker(void* parameter) {
    RuntimeWorkerHealth health;
    auto* job = static_cast<BridgeSettingsLoadJob*>(parameter);
    if (!job) return 0;
    const std::uint64_t started = runtimePerfCounter();
    try {
        job->settings = readBridgeSettingsFromDisk();
    } catch (...) {
        job->settings.loaded = true;
        job->settings.configValid = false;
        job->settings.configError = "configuration_load_failed";
    }
    const std::uint64_t completed = runtimePerfCounter();
    if (started != 0 && completed > started) job->elapsedTicks = completed - started;
    bridgeSettingsLoadFinished.store(true, std::memory_order_release);
    return 0;
}

void loadBridgeSettings() {
    BridgeSettings& settings = bridgeSettings();
    if (settings.loaded) return;
    if (pendingBridgeSettingsLoad) {
        if (!bridgeSettingsLoadFinished.load(std::memory_order_acquire)) return;
        bridgeSettingsLoadFinished.store(false, std::memory_order_relaxed);
        BridgeSettingsLoadJob* completed = pendingBridgeSettingsLoad;
        pendingBridgeSettingsLoad = nullptr;
        recordRuntimePerfDuration(RuntimePerfMetric::ConfigurationReadParse,
                                  completed->elapsedTicks, completed->combatSample);
        settings = std::move(completed->settings);
        delete completed;
        return;
    }

    std::unique_ptr<BridgeSettingsLoadJob> job(new (std::nothrow) BridgeSettingsLoadJob());
    if (!job) {
        settings.loaded = true;
        settings.configValid = false;
        settings.configError = "configuration_reader_unavailable";
        return;
    }
    job->combatSample = runtimePerfCombatActive;
    pendingBridgeSettingsLoad = job.get();
    bridgeSettingsLoadFinished.store(false, std::memory_order_relaxed);
    if (!QueueUserWorkItem(&bridgeSettingsLoadWorker, job.get(), WT_EXECUTEDEFAULT)) {
        pendingBridgeSettingsLoad = nullptr;
        settings.loaded = true;
        settings.configValid = false;
        settings.configError = "configuration_reader_unavailable";
        return;
    }
    job.release();
}

std::filesystem::path exchangeDirectory() {
    loadBridgeSettings();
    return bridgeSettings().loaded ? bridgeSettings().exchangeDir : std::filesystem::path{};
}

std::string transcode(const std::string& text, UINT from, UINT to) {
    if (text.empty()) return {};
    const DWORD decodeFlags = from == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0;
    const int wideSize = MultiByteToWideChar(from, decodeFlags, text.data(),
                                              static_cast<int>(text.size()), nullptr, 0);
    if (!wideSize) throw std::runtime_error("invalid source encoding");
    std::wstring wide(static_cast<size_t>(wideSize), L'\0');
    if (!MultiByteToWideChar(from, decodeFlags, text.data(), static_cast<int>(text.size()),
                             wide.data(), wideSize))
        throw std::runtime_error("decode failed");

    BOOL usedDefault = FALSE;
    const DWORD encodeFlags = to == CP_UTF8 ? 0 : WC_NO_BEST_FIT_CHARS;
    const int resultSize = WideCharToMultiByte(to, encodeFlags, wide.data(), wideSize,
                                                nullptr, 0, nullptr,
                                                to == CP_UTF8 ? nullptr : &usedDefault);
    if (!resultSize || usedDefault)
        throw std::runtime_error("name is not representable in CP1250");
    std::string result(static_cast<size_t>(resultSize), '\0');
    usedDefault = FALSE;
    if (!WideCharToMultiByte(to, encodeFlags, wide.data(), wideSize, result.data(),
                             resultSize, nullptr, to == CP_UTF8 ? nullptr : &usedDefault)
        || usedDefault)
        throw std::runtime_error("encode failed");
    return result;
}

json vec(const zVEC3& value) {
    return json::array({value.n[0], value.n[1], value.n[2]});
}

zVEC3 readVec(const json& value) {
    if (!value.is_array() || value.size() != 3)
        throw std::runtime_error("expected three numbers");
    float components[3];
    for (int i = 0; i < 3; ++i) {
        components[i] = value.at(i).get<float>();
        if (!std::isfinite(components[i]) || std::abs(components[i]) > 10000000)
            throw std::runtime_error("invalid vector");
    }
    return zVEC3(components[0], components[1], components[2]);
}

constexpr int kBatchLimit = 256;
constexpr int kGridLimit = 121;
constexpr int kRequestLimit = 65536;
constexpr int kBatchPerFrame = 16;
constexpr int kGridPerFrame = 3;

struct RayProbe { zVEC3 start; zVEC3 direction; int flags; };
struct PendingScan {
    bool active = false;
    bool finished = false;
    bool grid = false;
    bool includeBBox = false;
    std::string id;
    std::uint64_t deadlineMs = 0;
    zCWorld* world = nullptr;
    std::uint64_t worldGeneration = 0;
    std::vector<RayProbe> probes;
    std::vector<json> rows;
    size_t next = 0;
    int countX = 0;
    int countZ = 0;
    float spacing = 0.0f;
    float radiusX = 0.0f;
    float radiusZ = 0.0f;
};
PendingScan pendingScan;

struct RequestState {
    bool active = false;
    std::string id;
    std::string command;
    std::uint64_t deadlineMs = 0;
    json response;
};
RequestState requestState;
// Owns the answered request until its file is gone. No new request is read before that.
devbridge::ipc::PublicationState publication;

enum class RequestReadResult : LONG {
    Ready = 0,
    Missing,
    Unavailable,
    TooLarge,
    Malformed,
    InvalidIdentity
};

struct RequestReadJob {
    std::filesystem::path path;
    json request;
    std::uint64_t elapsedTicks = 0;
    std::uint64_t legacyDeadlineMs = 0;
    bool combatSample = false;
    bool legacyTimestampValid = true;
    RequestReadResult result = RequestReadResult::Unavailable;
};

RequestReadJob* pendingRequestRead = nullptr;
std::atomic<bool> requestReadFinished{false};
DWORD requestReadRetryAt = 0;

struct CancelMarkerCheckJob {
    std::filesystem::path path;
    std::string id;
    std::uint64_t elapsedTicks = 0;
    bool combatSample = false;
    bool found = false;
};

CancelMarkerCheckJob* pendingCancelMarkerCheck = nullptr;
std::atomic<bool> cancelMarkerCheckFinished{false};
std::string cachedCancelMarkerId;
bool cachedCancelMarkerFound = false;
DWORD cancelMarkerCheckRetryAt = 0;
DWORD cancelMarkerCheckLastQueuedAt = 0;

struct ResponseWriteJob {
    std::filesystem::path directory;
    json response;
    std::string id;
    std::string command;
    std::uint64_t queuedCounter = 0;
    std::uint64_t elapsedTicks = 0;
    bool combatSample = false;
    bool cleanUp = false;  // the response is visible; only the request file is left
    devbridge::ipc::PublishResult published = devbridge::ipc::PublishResult::Retry;
    devbridge::ipc::CleanupResult cleaned = devbridge::ipc::CleanupResult::Pending;
};

enum class BackgroundFileWriteKind {
    Diagnostic,
    Heartbeat
};

struct BackgroundFileWriteJob {
    BackgroundFileWriteKind kind = BackgroundFileWriteKind::Diagnostic;
    std::filesystem::path directory;
    std::string payload;
    bool combatSample = false;
};

devbridge::ipc::ConfirmedOnce heartbeatSignal;
enum : LONG { kHeartbeatRunning = 0, kHeartbeatWritten, kHeartbeatFailed };
std::atomic<LONG> heartbeatWriteState{kHeartbeatRunning};

SRWLOCK diagnosticWriteLock = SRWLOCK_INIT;
DWORD WINAPI bridgeBackgroundFileWriteWorker(void* parameter);
DWORD WINAPI bridgeCancelMarkerCheckWorker(void* parameter);

ResponseWriteJob* pendingResponseWrite = nullptr;
std::atomic<bool> responseWriteFinished{false};

struct CameraControl {
    bool overrideActive = false;
    bool savedValid = false;
    bool savedAIValid = false;
    int lastScenarioDispatched = 0;
    int savedAITranslate = 0;
    int savedAIRotate = 0;
    zMAT4 savedTransform;
    zMAT4 savedCameraWorldTransform;
    zMAT4 overrideTransform;
    zCWorld* savedWorld = nullptr;
    zCCamera* savedCamera = nullptr;
    zCAICamera* savedAI = nullptr;
    zCCamera* activeCamera = nullptr;
    zCVob* activeCameraVob = nullptr;
    std::string lastScenarioName;
};
CameraControl cameraControl;

zCWorld* observedWorld = nullptr;
std::string observedWorldName;
bool observedWorldInitialized = false;

struct BridgeError : std::runtime_error {
    std::string code;
    BridgeError(std::string errorCode, std::string message)
        : std::runtime_error(std::move(message)), code(std::move(errorCode)) {}
};

[[noreturn]] void fail(const char* code, const char* message) {
    throw BridgeError(code, message);
}

[[noreturn]] void fail(const char* code, const std::string& message) {
    throw BridgeError(code, message);
}

bool isIntegerScalarSymbol(const zCPar_Symbol* symbol) {
    return symbol != nullptr && symbol->type == zPAR_TYPE_INT && symbol->ele == 1 &&
        (symbol->flags & zPAR_FLAG_CLASSVAR) == 0;
}

std::string safeErrorText(const std::string& text) {
    constexpr size_t kMaximumErrorLength = 256;
    std::string safe = devbridge::ipc::truncateUtf8(text, kMaximumErrorLength);
    for (char& c : safe) {
        if (static_cast<unsigned char>(c) < 0x20) c = ' ';
    }
    return safe;
}

json materialJson(zCMaterial* material) {
    if (!material) return nullptr;
    const zSTRING& name = material->GetName();
    const zSTRING group = material->GetMatGroupString();
    return json{
        {"name", transcode(name.ToChar(), 1250, CP_UTF8)},
        {"group", transcode(group.ToChar(), 1250, CP_UTF8)},
        {"group_id", static_cast<int>(material->matGroup)},
        {"no_coll_det", static_cast<bool>(material->noCollDet)}
    };
}

std::string className(zCVob* vob) {
    if (!vob) return {};
    zCClassDef* def = vob->_GetClassDef();
    return def ? transcode(def->className.ToChar(), 1250, CP_UTF8) : std::string{};
}

json rayResult(zCWorld* world, const zVEC3& start, const zVEC3& ray, int flags) {
    const int hit = world->TraceRayNearestHit(start, ray, static_cast<zCVob*>(nullptr), flags);
    const auto& report = world->traceRayReport;
    const bool found = hit != 0 && report.foundHit != 0;
    const float length = std::sqrt(ray.n[0]*ray.n[0] + ray.n[1]*ray.n[1] + ray.n[2]*ray.n[2]);
    json result = {{"ok",true},{"hit",found},{"flags",flags},{"ray_vector_length",length}};
    if (!found) return result;
    result["position"] = vec(report.foundIntersection);
    result["height"] = report.foundIntersection.n[1];
    result["normal"] = vec(report.foundPolyNormal);
    result["kind"] = report.foundVob ? "vob" : "world";
    result["geometry_type"] = (flags & zTRACERAY_VOB_BBOX) ? "vob_bbox" : "polygon";
    if (report.foundVob) {
        result["vob_name"] = transcode(report.foundVob->GetObjectName().ToChar(),1250,CP_UTF8);
        result["vob_class"] = className(report.foundVob);
        result["cd_static"] = static_cast<bool>(report.foundVob->collDetectionStatic);
        result["cd_dynamic"] = static_cast<bool>(report.foundVob->collDetectionDynamic);
    }
    result["material"] = report.foundPoly ? materialJson(report.foundPoly->material) : json(nullptr);
    return result;
}

json characterSupport(const zVEC3& position, oCNpc* playerNpc = nullptr) {
    if (!playerNpc) playerNpc = oCNpc::player;
    if (!playerNpc) return json{{"available",false},{"reason","player NPC unavailable"}};
    zCCollisionObject* collision = playerNpc->GetCollisionObject();
    if (!collision) return json{{"available",false},{"reason","player collision object unavailable"}};
    zCCollisionObjectDef* actual = collision->GetCollObjClass();
    if (!actual || actual != zCCollObjectCharacter::S_GetCollObjClass())
        return json{{"available",false},{"reason","player collision object is not zCCollObjectCharacter"},
                    {"collision_class_index",actual ? actual->m_iIndex : -1}};
    auto* character = static_cast<zCCollObjectCharacter*>(collision);
    zCCollObjectCharacter::zTSpatialState state;
    std::memset(&state,0,sizeof(state));
    character->FindFloorWaterCeiling(position,state);
    json result = {
        {"available",true},
        {"method","FindFloorWaterCeiling on live player collision object"},
        {"supported",state.m_poFloorPoly != nullptr && !state.m_bIsUninited},
        {"has_floor_polygon",state.m_poFloorPoly != nullptr},
        {"floor_y",std::isfinite(state.m_fFloorY) && std::abs(state.m_fFloorY)<10000000 ? json(state.m_fFloorY) : json(nullptr)},
        {"water_y",std::isfinite(state.m_fWaterY) && std::abs(state.m_fWaterY)<10000000 ? json(state.m_fWaterY) : json(nullptr)},
        {"ceiling_y",std::isfinite(state.m_fCeilingY) && std::abs(state.m_fCeilingY)<10000000 ? json(state.m_fCeilingY) : json(nullptr)},
        {"floor_is_stair",static_cast<bool>(state.m_bFloorIsStair)},
        {"floor_is_vob",static_cast<bool>(state.m_bFloorIsVob)},
        {"state_uninitialized",static_cast<bool>(state.m_bIsUninited)},
        {"character_collision_state",static_cast<int>(character->m_oConfig.m_eState)},
        {"step_height",character->m_oConfig.m_fStepHeight},
        {"max_ground_angle_walk",character->m_oConfig.m_fMaxGroundAngleWalk},
        {"treat_water_as_solid",static_cast<bool>(character->m_oConfig.m_bTreatWaterAsSolid)}
    };
    if (state.m_poFloorPoly) result["floor_material"] = materialJson(state.m_poFloorPoly->material);
    return result;
}

zVEC3 subVec(const zVEC3& a,const zVEC3& b) { return zVEC3(a.n[0]-b.n[0],a.n[1]-b.n[1],a.n[2]-b.n[2]); }
zVEC3 crossVec(const zVEC3& a,const zVEC3& b) {
    return zVEC3(a.n[1]*b.n[2]-a.n[2]*b.n[1],a.n[2]*b.n[0]-a.n[0]*b.n[2],a.n[0]*b.n[1]-a.n[1]*b.n[0]);
}
float dotVec(const zVEC3& a,const zVEC3& b) { return a.n[0]*b.n[0]+a.n[1]*b.n[1]+a.n[2]*b.n[2]; }
zVEC3 normVec(const zVEC3& v) {
    const float n=std::sqrt(dotVec(v,v));
    if(n<0.0001f) throw std::runtime_error("camera look direction is too short");
    return zVEC3(v.n[0]/n,v.n[1]/n,v.n[2]/n);
}
zMAT4 cameraLookAt(const zVEC3& position,const zVEC3& target) {
    const zVEC3 at=normVec(subVec(target,position));
    zVEC3 worldUp(0.0f,1.0f,0.0f);
    if(std::abs(dotVec(at,worldUp))>0.999f) worldUp=zVEC3(0.0f,0.0f,1.0f);
    const zVEC3 right=normVec(crossVec(worldUp,at));
    const zVEC3 up=normVec(crossVec(at,right));
    zMAT4 m; m.MakeIdentity(); m.SetRightVector(right); m.SetUpVector(up); m.SetAtVector(at); m.SetTranslation(position);
    return m;
}
json matrixJson(const zMAT4& m) {
    json result=json::array();
    for(int r=0;r<4;++r){json row=json::array();for(int c=0;c<4;++c)row.push_back(m.v[r].n[c]);result.push_back(row);}
    return result;
}
void writeDiagnostic(const std::string& code, const std::string& id = {},
                     const std::string& command = {}) noexcept {
    RuntimePerfScope timing(RuntimePerfMetric::DiagnosticWrite);
    try {
        static DWORD lastWriteTick = 0;
        static std::string lastWriteKey;
        const DWORD now = GetTickCount();
        const std::string key = code + "|" + id;
        if (key == lastWriteKey && static_cast<DWORD>(now - lastWriteTick) < 5000) return;
        lastWriteKey = key;
        lastWriteTick = now;
        const auto dir = exchangeDirectory();
        if (dir.empty()) return;
        json entry = {{"time_unix_ms", unixTimeMs()}, {"pid", GetCurrentProcessId()},
                      {"code", code}};
        if (!id.empty()) entry["id"] = id;
        if (!command.empty()) entry["command"] = command;
        std::unique_ptr<BackgroundFileWriteJob> job(new (std::nothrow) BackgroundFileWriteJob());
        if (!job) return;
        job->kind = BackgroundFileWriteKind::Diagnostic;
        job->directory = dir;
        job->payload = entry.dump();
        job->payload.push_back('\n');
        job->combatSample = runtimePerfCombatActive;
        if (QueueUserWorkItem(&bridgeBackgroundFileWriteWorker, job.get(), WT_EXECUTEDEFAULT)) {
            job.release();
        } else {
            runtimePerfBackgroundDiagnostics.failures.fetch_add(1, std::memory_order_relaxed);
        }
    } catch (...) {
    }
}

// This worker receives only immutable IPC data and filesystem paths. All
// engine pointers and ZenGin calls remain confined to the game thread.
DWORD WINAPI bridgeResponseWriteWorker(void* parameter) {
    using devbridge::ipc::PublishResult;
    RuntimeWorkerHealth health;
    auto* job = static_cast<ResponseWriteJob*>(parameter);
    if (!job) return 0;
    try {
        devbridge::ipc::WindowsFiles files;
        if (job->cleanUp) {
            job->cleaned = devbridge::ipc::removeAnsweredRequest(
                files, job->directory / L"request.json", kRequestLimit, job->id);
        } else {
            // Invalid characters are replaced: a response that cannot be written would keep
            // its request open for ever.
            job->published = devbridge::ipc::publishResponse(files, job->directory, kRequestLimit, job->id,
                job->response.dump(-1, ' ', false, json::error_handler_t::replace));
        }
        if (job->cleanUp ? job->cleaned == devbridge::ipc::CleanupResult::Gone :
                           job->published == PublishResult::Completed) {
            std::error_code ec;
            std::filesystem::remove(job->directory /
                (std::wstring(L"cancel.") + std::filesystem::path(job->id).wstring()), ec);
        }
    } catch (...) {
        // The results keep the values that decide nothing: Retry and Pending.
    }
    const std::uint64_t completedCounter = runtimePerfCounter();
    if (completedCounter > job->queuedCounter)
        job->elapsedTicks = completedCounter - job->queuedCounter;
    responseWriteFinished.store(true, std::memory_order_release);
    return 0;
}

void processPendingBridgeResponseWrite() noexcept {
    using devbridge::ipc::PublicationState;
    using devbridge::ipc::PublishResult;
    const std::uint64_t now = GetTickCount64();
    try {
        if (pendingResponseWrite) {
            if (!responseWriteFinished.load(std::memory_order_acquire)) return;
            responseWriteFinished.store(false, std::memory_order_relaxed);

            std::unique_ptr<ResponseWriteJob> completed(pendingResponseWrite);
            pendingResponseWrite = nullptr;
            recordRuntimePerfDuration(RuntimePerfMetric::IpcResponseWrite,
                                      completed->elapsedTicks, completed->combatSample);
            if (completed->cleanUp) {
                publication.cleaned(completed->cleaned, now);
                if (publication.cleaningUp())
                    writeDiagnostic("request_removal_retry_pending", completed->id, completed->command);
            } else {
                if (completed->published == PublishResult::Retry) {
                    requestState.response = std::move(completed->response);
                    writeDiagnostic("response_write_failed", completed->id, completed->command);
                } else if (completed->published == PublishResult::CleanupPending) {
                    requestState.response = nullptr;
                    writeDiagnostic("request_removal_pending", completed->id, completed->command);
                } else if (completed->published == PublishResult::Abandoned) {
                    writeDiagnostic("response_request_mismatch", completed->id, completed->command);
                }
                publication.published(completed->published, now);
            }
            if (publication.idle()) requestState = RequestState{};
            return;
        }

        const PublicationState::Work work = publication.next(now);
        if (work == PublicationState::Work::None) return;
        std::unique_ptr<ResponseWriteJob> job(new (std::nothrow) ResponseWriteJob());
        if (!job) {
            publication.workFailed(now);
            writeDiagnostic("response_writer_unavailable", requestState.id, requestState.command);
            return;
        }
        job->directory = exchangeDirectory();
        job->id = requestState.id;
        job->command = requestState.command;
        job->queuedCounter = runtimePerfCounter();
        job->combatSample = runtimePerfCombatActive;
        job->cleanUp = work == PublicationState::Work::CleanUp;
        if (!job->cleanUp) job->response = std::move(requestState.response);
        pendingResponseWrite = job.get();
        responseWriteFinished.store(false, std::memory_order_relaxed);
        if (!QueueUserWorkItem(&bridgeResponseWriteWorker, job.get(), WT_EXECUTEDEFAULT)) {
            pendingResponseWrite = nullptr;
            if (!job->cleanUp) requestState.response = std::move(job->response);
            publication.workFailed(now);
            writeDiagnostic("response_writer_queue_failed", requestState.id, requestState.command);
        } else {
            job.release();
        }
    } catch (...) {
        writeDiagnostic("response_writer_dispatch_error", requestState.id, requestState.command);
        publication.workFailed(now);
    }
}

void queueResponse(json response, const std::string& id, const std::string& command) {
    devbridge::ipc::completeFailure(response);
    response["id"] = id;
    response["command"] = command;
    response["protocol_version"] = kProtocolVersion;
    response["plugin_version"] = DEVBRIDGE_VERSION;
    requestState.active = true;
    requestState.id = id;
    requestState.command = command;
    requestState.response = std::move(response);
    publication.responseReady(id);
}

void queueError(const std::string& id, const std::string& command,
                const std::string& code, const std::string& message) {
    json response = {{"ok", false}, {"error_code", code}, {"error", safeErrorText(message)}};
    queueResponse(std::move(response), id, command);
    writeDiagnostic(code, id, command);
}

void processPendingCancelMarkerCheck() noexcept {
    if (!pendingCancelMarkerCheck ||
        !cancelMarkerCheckFinished.load(std::memory_order_acquire)) return;
    cancelMarkerCheckFinished.store(false, std::memory_order_relaxed);
    CancelMarkerCheckJob* completed = pendingCancelMarkerCheck;
    pendingCancelMarkerCheck = nullptr;
    if (completed->id == cachedCancelMarkerId && completed->found)
        cachedCancelMarkerFound = true;
    delete completed;
}

bool requestCancelled(const std::string& id) {
    RuntimePerfScope timing(RuntimePerfMetric::IpcCancelCheckQueue);
    if (id.empty()) return false;
    processPendingCancelMarkerCheck();
    if (cachedCancelMarkerId != id) {
        cachedCancelMarkerId = id;
        cachedCancelMarkerFound = false;
        cancelMarkerCheckLastQueuedAt = 0;
        cancelMarkerCheckRetryAt = 0;
    }
    if (cachedCancelMarkerFound) return true;
    if (pendingCancelMarkerCheck) return false;

    const DWORD now = GetTickCount();
    if (cancelMarkerCheckRetryAt != 0 && static_cast<LONG>(now - cancelMarkerCheckRetryAt) < 0)
        return false;
    if (cancelMarkerCheckLastQueuedAt != 0 &&
        static_cast<DWORD>(now - cancelMarkerCheckLastQueuedAt) < 100) return false;
    auto directory = exchangeDirectory();
    if (directory.empty()) return false;
    std::unique_ptr<CancelMarkerCheckJob> job(new (std::nothrow) CancelMarkerCheckJob());
    if (!job) {
        cancelMarkerCheckRetryAt = now + 1000;
        return false;
    }
    job->path = directory / (std::wstring(L"cancel.") + std::filesystem::path(id).wstring());
    job->id = id;
    job->combatSample = runtimePerfCombatActive;
    pendingCancelMarkerCheck = job.get();
    cancelMarkerCheckFinished.store(false, std::memory_order_relaxed);
    if (!QueueUserWorkItem(&bridgeCancelMarkerCheckWorker, job.get(), WT_EXECUTEDEFAULT)) {
        pendingCancelMarkerCheck = nullptr;
        cancelMarkerCheckRetryAt = now + 1000;
        runtimePerfBackgroundCancelChecks.failures.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    job.release();
    cancelMarkerCheckLastQueuedAt = now;
    cancelMarkerCheckRetryAt = 0;
    return false;
}

void checkRequestControl(const std::string& id, std::uint64_t deadlineMs) {
    if (requestCancelled(id)) fail("cancelled", "request cancelled by client");
    if (deadlineMs != 0 && unixTimeMs() >= deadlineMs)
        fail("timeout", "request deadline expired before completion");
}

std::uint64_t requestDeadline(const json& request, std::uint64_t legacyDeadlineMs,
                              bool legacyTimestampValid) {
    const std::uint64_t now = unixTimeMs();
    if (request.contains("expires_at_unix_ms")) {
        const json& value = request["expires_at_unix_ms"];
        if (!value.is_number_integer() || value.get<std::int64_t>() <= 0)
            fail("invalid_request", "expires_at_unix_ms must be a positive integer");
        const std::uint64_t deadline = value.get<std::uint64_t>();
        if (deadline > now + kMaximumRequestLifetimeMs)
            fail("invalid_request", "request deadline exceeds the 180 second limit");
        return deadline;
    }
    if (!legacyTimestampValid) fail("request_file_error", "cannot read request timestamp");
    return legacyDeadlineMs;
}
void startRayBatch(const json& request,const std::string& id) {
    const auto& list=request.at("probes");
    if(!list.is_array()||list.empty()||list.size()>kBatchLimit)throw std::runtime_error("probes must contain 1..256 items");
    const int defaults=request.value("default_flags",1058);
    if(defaults<0||defaults>32767)throw std::runtime_error("invalid default_flags");
    PendingScan job;job.active=true;job.id=id;job.deadlineMs=requestState.deadlineMs;
    job.world=(ogame!=nullptr)?ogame->GetGameWorld():nullptr;job.worldGeneration=currentWorldGeneration();
    job.probes.reserve(list.size());job.rows.resize(list.size());
    for(size_t i=0;i<list.size();++i){const auto& p=list.at(i);const int flags=p.value("flags",defaults);
        if(flags<0||flags>32767)throw std::runtime_error("invalid probe flags");
        job.probes.push_back(RayProbe{readVec(p.at("start")),readVec(p.at("direction")),flags});
        job.rows[i]=json{{"index",i}};
    }
    pendingScan=std::move(job);
}
void startSurfaceGrid(const json& request,const std::string& id) {
    const zVEC3 center=readVec(request.at("center"));
    const float rx=request.at("radius_x").get<float>(),rz=request.at("radius_z").get<float>();
    const float spacing=request.at("spacing").get<float>(),down=request.at("down_range").get<float>();
    if(!std::isfinite(rx)||!std::isfinite(rz)||!std::isfinite(spacing)||!std::isfinite(down)||
       rx<0||rz<0||rx>5000||rz>5000||spacing<10||spacing>5000||down<10||down>100000)
        throw std::runtime_error("invalid grid range; radii 0..5000, spacing 10..5000, down_range 10..100000");
    const int nx=static_cast<int>(std::floor((2*rx)/spacing))+1,nz=static_cast<int>(std::floor((2*rz)/spacing))+1;
    if(nx<=0||nz<=0||nx*nz>kGridLimit)throw std::runtime_error("grid exceeds 121 samples");
    PendingScan job;job.active=true;job.grid=true;job.includeBBox=request.value("include_bbox",false);job.id=id;
    job.deadlineMs=requestState.deadlineMs;job.world=(ogame!=nullptr)?ogame->GetGameWorld():nullptr;
    job.worldGeneration=currentWorldGeneration();
    job.countX=nx;job.countZ=nz;job.spacing=spacing;job.radiusX=rx;job.radiusZ=rz;job.probes.reserve(nx*nz);job.rows.resize(nx*nz);
    const float x0=center.n[0]-rx,z0=center.n[2]-rz;const zVEC3 direction(0,-down,0);
    for(int rzidx=0;rzidx<nz;++rzidx)for(int cx=0;cx<nx;++cx){
        const int i=rzidx*nx+cx;const float x=x0+cx*spacing,z=z0+rzidx*spacing;const zVEC3 start(x,center.n[1],z);
        job.probes.push_back(RayProbe{start,direction,0});
        job.rows[i]=json{{"index",i},{"x",x},{"z",z},{"ray_start_y",center.n[1]}};
    }
    pendingScan=std::move(job);
}
void processPendingScan() {
    if (!pendingScan.active) return;
    const std::string id = pendingScan.id;
    const std::string command = pendingScan.grid ? "surface_grid" : "raycast_batch";
    auto failScan = [&](const char* code, const char* message) {
        pendingScan = PendingScan{};
        queueError(id, command, code, message);
    };
    try {
        checkRequestControl(id, pendingScan.deadlineMs);
        zCWorld* world = (ogame != nullptr) ? ogame->GetGameWorld() : nullptr;
        if (!world) {
            failScan("world_not_ready", "no world is currently loaded");
            return;
        }
        // A load can put a new world at the same address; the generation tells them apart.
        if (world != pendingScan.world || pendingScan.worldGeneration != currentWorldGeneration()) {
            failScan("world_changed", "loaded world changed while the scan was running");
            return;
        }
        if (pendingScan.finished) {
            json response = {{"ok", true}, {"count", pendingScan.rows.size()},
                             {"results", pendingScan.rows}};
            if (pendingScan.grid) {
                response["grid"] = json{{"count_x", pendingScan.countX}, {"count_z", pendingScan.countZ},
                    {"spacing", pendingScan.spacing}, {"radius_x", pendingScan.radiusX},
                    {"radius_z", pendingScan.radiusZ}, {"horizontal_axes", "world X/Z"},
                    {"vertical_axis", "world Y"}};
                response["comparison"] = json{{"visual", "static world and VOb model polygons"},
                    {"static_world", "static world polygons only"},
                    {"vob_cd_dynamic", "VOb model polygons filtered to cdDyn"},
                    {"character_support", "player collision object's floor/water/ceiling query"},
                    {"bbox", pendingScan.includeBBox ? "VOb bounding box" : "not requested"}};
            }
            const size_t count = pendingScan.rows.size();
            pendingScan = PendingScan{};
            response["count"] = count;
            queueResponse(std::move(response), id, command);
            return;
        }

        const size_t cap = pendingScan.grid ? kGridPerFrame : kBatchPerFrame;
        size_t done = 0;
        while (pendingScan.next < pendingScan.probes.size() && done < cap) {
            checkRequestControl(id, pendingScan.deadlineMs);
            const size_t i = pendingScan.next++;
            const auto& probe = pendingScan.probes[i];
            if (!pendingScan.grid) {
                json row = rayResult(world, probe.start, probe.direction, probe.flags);
                row["index"] = i;
                pendingScan.rows[i] = std::move(row);
            } else {
                auto& row = pendingScan.rows[i];
                row["visual"] = rayResult(world, probe.start, probe.direction,
                    zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED | zTRACERAY_POLY_NORMAL);
                row["static_world"] = rayResult(world, probe.start, probe.direction,
                    zTRACERAY_VOB_IGNORE | zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED | zTRACERAY_POLY_NORMAL);
                row["vob_cd_dynamic"] = rayResult(world, probe.start, probe.direction,
                    zTRACERAY_STAT_IGNORE | zTRACERAY_VOB_IGNORE_NO_CD_DYN | zTRACERAY_POLY_2SIDED | zTRACERAY_POLY_NORMAL);
                if (pendingScan.includeBBox)
                    row["vob_bbox"] = rayResult(world, probe.start, probe.direction,
                        zTRACERAY_STAT_IGNORE | zTRACERAY_VOB_BBOX | zTRACERAY_POLY_2SIDED);
                row["character_support"] = characterSupport(probe.start);
            }
            ++done;
        }
        if (pendingScan.next >= pendingScan.probes.size()) pendingScan.finished = true;
    } catch (const BridgeError& error) {
        failScan(error.code.c_str(), error.what());
    } catch (const std::exception& error) {
        failScan("scan_failed", safeErrorText(error.what()).c_str());
    } catch (...) {
        failScan("internal_error", "unexpected error during scan");
    }
}
zCWorld* currentWorld() { return ogame != nullptr ? ogame->GetGameWorld() : nullptr; }

std::string worldIdentityName(zCWorld* world) {
    const char* name = world ? world->m_strlevelName.ToChar() : nullptr;
    return name ? std::string(name) : std::string{};
}

struct CameraRestoreResult {
    bool worldMatched = false;
    bool transformRestored = false;
    bool aiRestored = false;
};

enum class CameraRelease {
    Discard,      // the world is gone: the saved pointers must not be used
    KeepNewView,  // the same world shows another camera: only the camera AI gets its flags back
    Restore       // the saved view and the camera AI flags
};

CameraRestoreResult releaseCameraOverride(CameraRelease mode) {
    CameraRestoreResult result;
    if (cameraControl.savedValid && mode != CameraRelease::Discard && ogame != nullptr) {
        zCWorld* world = currentWorld();
        result.worldMatched = world != nullptr && world == cameraControl.savedWorld;
        if (result.worldMatched) {
            zCCamera* camera = ogame->GetCamera();
            zCVob* cameraVob = ogame->GetCameraVob();
            zCAICamera* ai = ogame->GetCameraAI();
            if (mode == CameraRelease::Restore && camera == cameraControl.savedCamera &&
                cameraVob == cameraControl.activeCameraVob) {
                cameraVob->SetTrafoObjToWorld(cameraControl.savedTransform);
                camera->SetTransform(zCAM_TRAFO_WORLD, cameraControl.savedCameraWorldTransform);
                result.transformRestored = true;
            }
            if (cameraControl.savedAIValid && ai == cameraControl.savedAI) {
                ai->translate = cameraControl.savedAITranslate;
                ai->rotate = cameraControl.savedAIRotate;
                result.aiRestored = true;
            }
        }
    }
    cameraControl.overrideActive = false;
    cameraControl.savedValid = false;
    cameraControl.savedAIValid = false;
    cameraControl.savedWorld = nullptr;
    cameraControl.savedCamera = nullptr;
    cameraControl.savedAI = nullptr;
    cameraControl.activeCamera = nullptr;
    cameraControl.activeCameraVob = nullptr;
    return result;
}

void observeWorldChange() {
    zCWorld* world = currentWorld();
    const std::string name = worldIdentityName(world);
    if (!observedWorldInitialized) {
        observedWorld = world;
        observedWorldName = name;
        observedWorldInitialized = true;
        advanceVobHandleGeneration();
        return;
    }
    if (world != observedWorld || name != observedWorldName) {
        releaseCameraOverride(CameraRelease::Discard);
        advanceVobHandleGeneration();
        cameraControl.lastScenarioDispatched = 0;
        cameraControl.lastScenarioName.clear();
        observedWorld = world;
        observedWorldName = name;
    }
}

json bridgeCapabilities() {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    json readOnly = {
        {"ping", true}, {"vob", true}, {"raycast", true}, {"raycast_batch", true},
        {"surface_grid", true}, {"camera_get", true}, {"game_state", true},
        {"menu_state", true}, {"menu_list", true}, {"save_list", true},
        {"save_inspect", true}, {"save_status", true}, {"dialogue_state", true},
        {"dialogue_choices", true}, {"dialogue_history", true}, {"inventory_list", true},
        {"journal_read", true}, {"events_read", true},
        {"vob_search", true},
        {"vob_hierarchy", true}, {"npc_search", true}, {"npc_inspect", true},
        {"player_state", true}, {"player_collision", true}, {"waypoint_search", true},
        {"waypoint_inspect", true}, {"waynet_local_graph", true}, {"waynet_nearest", true},
        {"waynet_check", true}, {"waynet_route", true}, {"daedalus_search", true},
        {"daedalus_read", true}, {"mover_inspect", true}, {"monitor", true}, {"screenshot", true},
        {"scenario_status", settings.configValid && !settings.statusSymbols.empty()},
        {"combat_state", true}, {"damage_history", true}, {"combat_status", true},
        {"trade_state", true}, {"trade_items", true}, {"mob_inspect", true}, {"lock_state", true},
        {"trigger_search", true}, {"trigger_inspect", true}, {"visual_diagnostics", true}, {"audio_diagnostics", true}, {"resource_diagnostics", true},
        {"item_inspect", true}, {"container_state", true}, {"document_state", true}, {"game_options", true}
    };
    json mutating = {
        {"camera_set", settings.configValid && settings.allowCameraControl},
        {"scenario_start", settings.configValid && settings.allowScenarioStart &&
            !settings.scenarioRequestSymbol.empty() && !settings.scenarios.empty()},
        {"player_teleport", settings.configValid && settings.allowPlayerControl},
        {"player_turn", settings.configValid && settings.allowPlayerControl},
        {"player_move", settings.configValid && settings.allowPlayerControl},
        {"player_walk_to", settings.configValid && settings.allowPlayerControl},
        {"player_navigate", settings.configValid && settings.allowPlayerControl},
        {"player_control", settings.configValid && settings.allowPlayerControl},
        {"camera_restore", true}, {"events_start", true}, {"events_stop", true},
        {"menu_select", settings.configValid && settings.allowMenuControl},
        {"menu_open", settings.configValid && settings.allowMenuControl},
        {"menu_back", settings.configValid && settings.allowMenuControl},
        {"save_create", settings.configValid && settings.allowSaveOperations},
        {"save_load", settings.configValid && settings.allowSaveOperations},
        {"dialogue_select", settings.configValid && settings.allowDialogueControl},
        {"dialogue_advance", settings.configValid && settings.allowDialogueControl},
        {"npc_interact", settings.configValid && settings.allowDialogueControl &&
            settings.allowWorldInteractions},
        {"vob_focus", settings.configValid && settings.allowWorldInteractions},
        {"vob_interact", settings.configValid && settings.allowWorldInteractions},
        {"item_pickup", settings.configValid && settings.allowWorldInteractions},
        {"npc_loot", settings.configValid && settings.allowWorldInteractions},
        {"container_transfer", settings.configValid && settings.allowWorldInteractions},
        {"container_close", settings.configValid && settings.allowWorldInteractions},
        {"document_close", settings.configValid && settings.allowWorldInteractions},
        {"transform_end", settings.configValid && settings.allowWorldInteractions},
        {"lock_pick", settings.configValid && settings.allowWorldInteractions},
        {"player_sneak", settings.configValid && settings.allowPlayerControl},
        {"combat_finish", settings.configValid && settings.allowCombatControl},
        {"inventory_use", settings.configValid && settings.allowWorldInteractions},
        {"inventory_equip", settings.configValid && settings.allowWorldInteractions},
        {"inventory_unequip", settings.configValid && settings.allowWorldInteractions},
        {"item_drop", settings.configValid && settings.allowWorldInteractions},
        {"trade_transfer", settings.configValid && settings.allowDialogueControl && settings.allowWorldInteractions},
        {"trade_commit", settings.configValid && settings.allowDialogueControl && settings.allowWorldInteractions},
        {"trade_cancel", settings.configValid && settings.allowDialogueControl && settings.allowWorldInteractions},
        {"weapon_draw", settings.configValid && settings.allowCombatControl},
        {"weapon_sheath", settings.configValid && settings.allowCombatControl},
        {"combat_attack", settings.configValid && settings.allowCombatControl},
        {"combat_block", settings.configValid && settings.allowCombatControl},
        {"combat_dodge", settings.configValid && settings.allowCombatControl},
        {"combat_engage", settings.configValid && settings.allowCombatControl},
        {"test_setup", settings.configValid && settings.allowTestSetup},
        {"script_trace", settings.configValid && settings.allowScriptTracing},
        {"combat_cancel", true}
    };
    json result = {{"read_only", readOnly}, {"mutating", mutating},
                   {"config_valid", settings.configValid},
                   {"camera_control_enabled", settings.configValid && settings.allowCameraControl},
                   {"player_control_enabled", settings.configValid && settings.allowPlayerControl},
                   {"menu_control_enabled", settings.configValid && settings.allowMenuControl},
                   {"save_operations_enabled", settings.configValid && settings.allowSaveOperations},
                   {"dialogue_control_enabled", settings.configValid && settings.allowDialogueControl},
                   {"world_interactions_enabled", settings.configValid && settings.allowWorldInteractions},
                   {"combat_control_enabled", settings.configValid && settings.allowCombatControl},
                   {"script_tracing_enabled", settings.configValid && settings.allowScriptTracing},
                   {"script_conditions_enabled", settings.configValid && settings.allowScriptConditions},
                   {"scenario_dispatch_enabled", settings.configValid && settings.allowScenarioStart &&
                       !settings.scenarioRequestSymbol.empty() && !settings.scenarios.empty()}};
    if (!settings.configValid) result["config_error"] = settings.configError;
    return result;
}

json npcDialogueStatus(oCNpc* npc);
bool isIncomingAttackFightMove(int fightMove);
bool combatActionPlayerDamagedSinceSubmission(oCNpc* playerNpc, std::uint64_t damageEventIdBefore);
bool combatActionPlayerDamagedByTargetSinceSubmission(oCNpc* playerNpc,
    const std::string& targetVobId, std::uint64_t damageEventIdBefore);
#include "Diagnostics.ipp"
#include "VisualDiagnostics.ipp"
#include "AudiovisualDiagnostics.ipp"
#include "NavigationRuntime.ipp"
void stopScriptTrace(const char* reason);
// Menu opening is deferred until the request pump has returned.
zCWorld* pendingMainMenuWorld = nullptr;
#include "Lifecycle.ipp"
#include "PlayerInterfaces.ipp"
#include "ModdingDiagnostics.ipp"
#include "AutonomousCombatRuntime.ipp"

// Called whenever handles of the old world become invalid. A new world can reuse the address of
// the old one, so a remembered pointer proves nothing. After this no pending operation matches
// the current world, and each one ends through its ordinary "world changed" path, which does not
// touch objects of the old world.
void detachOperationsFromWorld() {
    zCWorld* const replaced = reinterpret_cast<zCWorld*>(static_cast<std::uintptr_t>(1));
    if (pendingScan.active) pendingScan.world = replaced;
    if (pendingPlayerControl.active) pendingPlayerControl.world = replaced;
    if (pendingDialogueAdvance.active) pendingDialogueAdvance.world = replaced;
    if (pendingNpcInteraction.active) pendingNpcInteraction.world = replaced;
    if (pendingVobInteraction.active) pendingVobInteraction.world = replaced;
    if (pendingCombatAction.active) pendingCombatAction.world = replaced;
    if (pendingCombatDodgeObservation.active) pendingCombatDodgeObservation.world = replaced;
    if (pendingCombatController.active) pendingCombatController.world = replaced;
    if (pendingMonitor.active) pendingMonitor.world = replaced;
    if (pendingConfirmation.active) pendingConfirmation.world = replaced;
    pendingTradeTransfer = PendingTradeTransfer{};
    pendingMainMenuWorld = nullptr;
    humanCombatTraceBaseline = HumanCombatTraceBaseline{};
}
#include "ScriptDiagnostics.ipp"

bool validRequestId(const std::string& id) {
    if (id.empty() || id.size() > 80 || id == "." || id == "..") return false;
    for (unsigned char c : id) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.')) return false;
    }
    return true;
}

DWORD WINAPI bridgeRequestReadWorker(void* parameter) {
    RuntimeWorkerHealth health;
    // This worker receives only a local IPC path. It must never inspect or call
    // ZenGin objects; parsed request data is handed back to the game thread.
    auto* job = static_cast<RequestReadJob*>(parameter);
    if (!job) return 0;
    const std::uint64_t started = runtimePerfCounter();
    try {
        std::error_code ec;
        devbridge::ipc::WindowsFiles files;
        std::string content;
        const auto status = files.read(job->path, kRequestLimit, content);
        if (status == devbridge::ipc::ReadStatus::Missing) {
            job->result = RequestReadResult::Missing;
        } else if (status == devbridge::ipc::ReadStatus::Unavailable) {
            // A busy file or a read error says nothing about the content.
            job->result = RequestReadResult::Unavailable;
        } else if (status == devbridge::ipc::ReadStatus::TooLarge) {
            job->result = RequestReadResult::TooLarge;
            files.removeIfUnchanged(job->path, kRequestLimit, content);
        } else {
            try {
                job->request = json::parse(content);
                if (!job->request.is_object() || !job->request.contains("id") ||
                    !job->request["id"].is_string() || !job->request.contains("command") ||
                    !job->request["command"].is_string()) {
                    job->result = RequestReadResult::Malformed;
                } else {
                    const std::string id = job->request.at("id").get<std::string>();
                    const std::string command = job->request.at("command").get<std::string>();
                    if (!validRequestId(id) || command.empty() || command.size() > 64 ||
                        command.find('\0') != std::string::npos) {
                        job->result = RequestReadResult::InvalidIdentity;
                    } else {
                        job->result = RequestReadResult::Ready;
                        if (!job->request.contains("expires_at_unix_ms")) {
                            const auto modified = std::filesystem::last_write_time(job->path, ec);
                            if (ec) {
                                job->legacyTimestampValid = false;
                            } else {
                                const auto age = std::filesystem::file_time_type::clock::now() - modified;
                                const auto ageMs = std::chrono::duration_cast<std::chrono::milliseconds>(age).count();
                                const std::uint64_t now = unixTimeMs();
                                job->legacyDeadlineMs = ageMs < 0 ||
                                    static_cast<std::uint64_t>(ageMs) >= kLegacyRequestLifetimeMs ? now :
                                    now + kLegacyRequestLifetimeMs - static_cast<std::uint64_t>(ageMs);
                            }
                        }
                    }
                }
            } catch (...) {
                job->result = RequestReadResult::Malformed;
            }
            if (job->result == RequestReadResult::Malformed ||
                job->result == RequestReadResult::InvalidIdentity)
                files.removeIfUnchanged(job->path, kRequestLimit, content);
        }
    } catch (...) {
        job->result = RequestReadResult::Unavailable;
    }
    const std::uint64_t completed = runtimePerfCounter();
    if (started != 0 && completed > started) job->elapsedTicks = completed - started;
    requestReadFinished.store(true, std::memory_order_release);
    return 0;
}

DWORD WINAPI bridgeCancelMarkerCheckWorker(void* parameter) {
    RuntimeWorkerHealth health;
    // Cancellation polling is filesystem-only and deliberately runs outside
    // the render hook. It may add up to 100 ms of cancellation observation.
    auto* job = static_cast<CancelMarkerCheckJob*>(parameter);
    if (!job) return 0;
    const std::uint64_t started = runtimePerfCounter();
    try {
        std::error_code ec;
        job->found = std::filesystem::exists(job->path, ec) && !ec;
        if (job->found) std::filesystem::remove(job->path, ec);
    } catch (...) {
        job->found = false;
    }
    const std::uint64_t completed = runtimePerfCounter();
    if (started != 0 && completed > started) job->elapsedTicks = completed - started;
    recordRuntimePerfAsync(runtimePerfBackgroundCancelChecks, job->elapsedTicks, true);
    cancelMarkerCheckFinished.store(true, std::memory_order_release);
    return 0;
}

DWORD WINAPI bridgeBackgroundFileWriteWorker(void* parameter) {
    RuntimeWorkerHealth health;
    // Diagnostic/heartbeat jobs contain serialized text and a local path only.
    // They never dereference game state or call ZenGin from this worker.
    std::unique_ptr<BackgroundFileWriteJob> job(
        static_cast<BackgroundFileWriteJob*>(parameter));
    if (!job) return 0;
    const std::uint64_t started = runtimePerfCounter();
    bool succeeded = false;
    try {
        std::error_code ec;
        std::filesystem::create_directories(job->directory, ec);
        if (!ec && job->kind == BackgroundFileWriteKind::Diagnostic) {
            AcquireSRWLockExclusive(&diagnosticWriteLock);
            struct LockRelease {
                SRWLOCK* lock;
                ~LockRelease() { ReleaseSRWLockExclusive(lock); }
            } lockRelease{&diagnosticWriteLock};

            const auto logPath = job->directory / L"diagnostics.jsonl";
            const auto oldPath = job->directory / L"diagnostics.previous.jsonl";
            const auto logSize = std::filesystem::file_size(logPath, ec);
            if (!ec && logSize > 1024 * 1024) {
                std::filesystem::remove(oldPath, ec);
                ec.clear();
                std::filesystem::rename(logPath, oldPath, ec);
                if (ec) ec.clear();
            }
            ec.clear();
            std::ofstream out(logPath, std::ios::binary | std::ios::app);
            out.write(job->payload.data(), static_cast<std::streamsize>(job->payload.size()));
            out.close();
            succeeded = static_cast<bool>(out);
        } else if (!ec && job->kind == BackgroundFileWriteKind::Heartbeat) {
            const auto tmp = job->directory / L"plugin-heartbeat.tmp";
            const auto target = job->directory / L"plugin-heartbeat.json";
            {
                std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
                out.write(job->payload.data(), static_cast<std::streamsize>(job->payload.size()));
                out.close();
                succeeded = static_cast<bool>(out);
            }
            if (succeeded)
                succeeded = MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
        }
    } catch (...) {
        succeeded = false;
    }
    const std::uint64_t completed = runtimePerfCounter();
    const std::uint64_t elapsed = started != 0 && completed > started ? completed - started : 0;
    if (job->kind == BackgroundFileWriteKind::Diagnostic)
        recordRuntimePerfAsync(runtimePerfBackgroundDiagnostics, elapsed, succeeded);
    else {
        recordRuntimePerfAsync(runtimePerfBackgroundHeartbeats, elapsed, succeeded);
        heartbeatWriteState.store(succeeded ? kHeartbeatWritten : kHeartbeatFailed, std::memory_order_release);
    }
    return 0;
}

void writeHookHeartbeat() {
    RuntimePerfScope timing(RuntimePerfMetric::HeartbeatWrite);
    if (heartbeatSignal.done()) return;
    const std::uint64_t now = GetTickCount64();
    if (heartbeatSignal.running()) {
        const LONG state = heartbeatWriteState.load(std::memory_order_acquire);
        if (state != kHeartbeatRunning) heartbeatSignal.finished(state == kHeartbeatWritten, now);
        return;
    }
    if (!heartbeatSignal.shouldStart(now)) return;
    try {
        loadBridgeSettings();
        if (!bridgeSettings().loaded) return;
        const auto dir = exchangeDirectory();
        if (dir.empty()) return;
        json status = {{"event", "hook_ready"}, {"pid", GetCurrentProcessId()},
                       {"plugin", "ZenGinDevBridge"}, {"plugin_version", DEVBRIDGE_VERSION},
                       {"protocol_version", kProtocolVersion}, {"world_ready", currentWorld() != nullptr}};
        const BridgeSettings& settings = bridgeSettings();
        status["config_valid"] = settings.configValid;
        if (!settings.configValid) status["config_error"] = settings.configError;
        std::unique_ptr<BackgroundFileWriteJob> job(new (std::nothrow) BackgroundFileWriteJob());
        if (!job) return;
        job->kind = BackgroundFileWriteKind::Heartbeat;
        job->directory = dir;
        job->payload = status.dump();
        job->combatSample = runtimePerfCombatActive;
        heartbeatWriteState.store(kHeartbeatRunning, std::memory_order_relaxed);
        if (QueueUserWorkItem(&bridgeBackgroundFileWriteWorker, job.get(), WT_EXECUTEDEFAULT)) {
            job.release();
            heartbeatSignal.started();
        } else {
            runtimePerfBackgroundHeartbeats.failures.fetch_add(1, std::memory_order_relaxed);
            heartbeatSignal.finished(false, now);
        }
    } catch (...) {
        runtimePerfBackgroundHeartbeats.failures.fetch_add(1, std::memory_order_relaxed);
        heartbeatSignal.finished(false, now);
    }
}

void processRequest() {
    if (!publication.idle()) {
        processPendingBridgeResponseWrite();
        return;
    }
    loadBridgeSettings();
    if (!bridgeSettings().loaded) return;
    if (!pendingRequestRead) {
        const DWORD now = GetTickCount();
        if (requestReadRetryAt != 0 && static_cast<LONG>(now - requestReadRetryAt) < 0) return;
        std::unique_ptr<RequestReadJob> job(new (std::nothrow) RequestReadJob());
        if (!job) {
            requestReadRetryAt = now + 200;
            writeDiagnostic("request_reader_unavailable");
            return;
        }
        job->path = exchangeDirectory() / L"request.json";
        job->combatSample = runtimePerfCombatActive;
        pendingRequestRead = job.get();
        requestReadFinished.store(false, std::memory_order_relaxed);
        if (!QueueUserWorkItem(&bridgeRequestReadWorker, job.get(), WT_EXECUTEDEFAULT)) {
            pendingRequestRead = nullptr;
            requestReadRetryAt = now + 200;
            writeDiagnostic("request_reader_queue_failed");
            return;
        }
        job.release();
        requestReadRetryAt = 0;
        return;
    }
    if (!requestReadFinished.load(std::memory_order_acquire)) return;
    requestReadFinished.store(false, std::memory_order_relaxed);

    RequestReadJob* completed = pendingRequestRead;
    pendingRequestRead = nullptr;
    recordRuntimePerfDuration(RuntimePerfMetric::IpcRequestReadParse,
                              completed->elapsedTicks, completed->combatSample);
    const RequestReadResult readResult = completed->result;
    if (readResult != RequestReadResult::Ready) {
        delete completed;
        switch (readResult) {
        case RequestReadResult::Missing: return;
        case RequestReadResult::TooLarge: writeDiagnostic("request_too_large"); return;
        case RequestReadResult::Malformed: writeDiagnostic("malformed_request"); return;
        case RequestReadResult::InvalidIdentity: writeDiagnostic("invalid_request_identity"); return;
        default: writeDiagnostic("request_file_unavailable"); return;
        }
    }

    json request = std::move(completed->request);
    const std::uint64_t legacyDeadlineMs = completed->legacyDeadlineMs;
    const bool legacyTimestampValid = completed->legacyTimestampValid;
    delete completed;
    RuntimePerfScope timing(RuntimePerfMetric::IpcRequestDispatch);

    const std::string id = request.at("id").get<std::string>();
    const std::string command = request.at("command").get<std::string>();

    requestState = RequestState{};
    requestState.active = true;
    requestState.id = id;
    requestState.command = command;
    try {
        if (pendingCombatController.active || pendingCombatAction.active) {
            static const std::unordered_set<std::string> combatSafeCommands = {
                "ping", "combat_state", "damage_history", "combat_status", "combat_cancel",
                "game_state", "menu_state", "menu_list", "save_list", "save_inspect", "save_status",
                "dialogue_state", "dialogue_choices", "dialogue_history", "inventory_list", "journal_read",
                "events_read",
                "vob", "vob_search", "vob_hierarchy", "npc_search", "npc_inspect", "player_state",
                "player_collision", "waypoint_search", "waypoint_inspect", "waynet_nearest",
                "waynet_local_graph", "waynet_check", "waynet_route", "daedalus_search", "daedalus_read",
                "mover_inspect", "trigger_search", "trigger_inspect", "mob_inspect", "lock_state", "trade_state", "trade_items",
                "raycast", "raycast_batch", "surface_grid", "camera_get", "monitor", "screenshot",
                "visual_diagnostics", "audio_diagnostics", "resource_diagnostics",
                "item_inspect", "container_state", "document_state", "game_options"
            };
            if (!combatSafeCommands.contains(command))
                fail("operation_busy", "combat action or controller is active; only read-only diagnostics and combat_cancel are accepted");
        }
        int protocolVersion = kProtocolVersion;
        if (request.contains("protocol_version")) {
            if (!request["protocol_version"].is_number_integer())
                fail("invalid_request", "protocol_version must be an integer");
            protocolVersion = request["protocol_version"].get<int>();
        }
        if (protocolVersion != kProtocolVersion) {
            json response = {{"ok", false}, {"error_code", "protocol_version_unsupported"},
                {"error", "unsupported protocol version"}, {"supported_protocol_versions", json::array({kProtocolVersion})}};
            queueResponse(std::move(response), id, command);
            writeDiagnostic("protocol_version_unsupported", id, command);
        } else {
            requestState.deadlineMs = requestDeadline(request, legacyDeadlineMs, legacyTimestampValid);
            if (requestState.deadlineMs <= unixTimeMs())
                fail("timeout", "request deadline expired before it was processed");
            if (command != "camera_restore") checkRequestControl(id, requestState.deadlineMs);

            zCWorld* world = currentWorld();
            json result = {{"ok", true}};
            if (command == "combat_state") {
                result = combatStateResponse(request, world);
            } else if (command == "damage_history") {
                result = damageHistoryResponse(request);
            } else if (command == "weapon_draw" || command == "weapon_sheath" ||
                       command == "combat_attack" || command == "combat_block" || command == "combat_dodge") {
                result = combatActionResponse(request, command, world);
            } else if (command == "combat_engage") {
                result = combatEngageResponse(request, world);
            } else if (command == "combat_status") {
                result = combatStatusResponse(request);
            } else if (command == "combat_cancel") {
                result = combatCancelResponse(request);
            } else if (command == "ping") {
                result["plugin"] = "ZenGinDevBridge";
                result["plugin_version"] = DEVBRIDGE_VERSION;
                result["protocol_version"] = kProtocolVersion;
                result["world_ready"] = world != nullptr;
                result["stage"] = 2;
                result["capabilities"] = bridgeCapabilities();
            } else if (command == "game_state") {
                result = gameStateResponse(world);
            } else if (command == "menu_state") {
                result = menuStateResponse();
            } else if (command == "menu_list") {
                result = menuListResponse(request);
            } else if (command == "menu_select") {
                result = menuSelectResponse(request);
            } else if (command == "menu_open") {
                result = menuOpenResponse(request);
            } else if (command == "menu_back") {
                result = menuBackResponse();
            } else if (command == "save_list") {
                result = saveListResponse(request);
            } else if (command == "save_inspect") {
                result = saveInspectResponse(request);
            } else if (command == "save_create") {
                result = saveCreateResponse(request);
            } else if (command == "save_load") {
                result = saveLoadResponse(request);
            } else if (command == "save_status") {
                result = saveStatusResponse();
            } else if (command == "dialogue_state") {
                result = dialogueStateResponse();
            } else if (command == "dialogue_choices") {
                result = dialogueChoicesResponse();
            } else if (command == "dialogue_select") {
                result = dialogueSelectResponse(request);
            } else if (command == "dialogue_advance") {
                result = dialogueAdvanceResponse();
            } else if (command == "dialogue_history") {
                result = dialogueHistoryResponse(request);
            } else if (command == "npc_interact") {
                result = npcInteractResponse(request, world);
            } else if (isPlayerInterfaceCommand(command)) {
                if (!playerInterfaceCommand(command, request, world, result)) return;
            } else if (command == "vob_interact") {
                result = vobInteractResponse(request, world);
            } else if (command == "item_pickup") {
                result = itemPickupResponse(request, world);
            } else if (command == "inventory_list") {
                result = inventoryListResponse(request);
            } else if (command == "inventory_use") {
                result = inventoryUseResponse(request);
            } else if (command == "inventory_equip" || command == "inventory_unequip" || command == "item_drop") {
                result = inventoryActionResponse(request, command);
            } else if (command == "trade_state") {
                result = tradeStateResponse();
            } else if (command == "trade_items") {
                result = tradeItemsResponse(request);
            } else if (command == "trade_transfer") {
                result = tradeTransferResponse(request);
            } else if (command == "trade_commit") {
                result = tradeCommitResponse();
            } else if (command == "trade_cancel") {
                result = tradeCancelResponse();
            } else if (command == "mob_inspect" || command == "lock_state") {
                result = mobInspect(request, world, command == "lock_state");
                if (result.value("ok", false)) appendRuntimeEvent("world.mob_observed", result);
            } else if (command == "journal_read") {
                result = journalReadResponse(request);
                recordJournalReadEvents(result);
            } else if (command == "events_start") {
                result = eventsStartResponse(request);
            } else if (command == "events_read") {
                result = eventsReadResponse(request);
            } else if (command == "events_stop") {
                result = eventsStopResponse();
            } else if (command == "vob_search") {
                result = vobSearch(request, world);
            } else if (command == "vob_hierarchy") {
                result = vobHierarchy(request, world);
            } else if (command == "npc_search") {
                result = npcSearch(request, world);
            } else if (command == "npc_inspect") {
                result = npcInspect(request, world);
                recordNpcInspectionEvents(result);
            } else if (command == "player_state") {
                result = playerState(request, world);
            } else if (command == "player_collision") {
                result = playerCollision(world);
            } else if (command == "waypoint_search") {
                result = waypointSearch(request, world);
            } else if (command == "waypoint_inspect") {
                result = waypointInspect(request, world);
            } else if (command == "waynet_local_graph") {
                result = waynetLocalGraph(request, world);
            } else if (command == "waynet_nearest") {
                result = waynetNearest(request, world);
            } else if (command == "waynet_check") {
                result = waynetCheck(request, world);
            } else if (command == "waynet_route") {
                result = waynetRoute(request, world);
            } else if (command == "daedalus_search") {
                result = daedalusSearch(request);
            } else if (command == "daedalus_read") {
                result = daedalusRead(request);
            } else if (command == "script_trace") {
                result = scriptTraceResponse(request);
            } else if (command == "visual_diagnostics") {
                result = visualDiagnostics(request, world);
            } else if (command == "game_options") {
                result = gameOptionsResponse(request);
            } else if (command == "audio_diagnostics") {
                if (!world) fail("world_not_ready", "no world is currently loaded");
                result = audioDiagnostics(request);
            } else if (command == "resource_diagnostics") {
                result = resourceDiagnostics(request);
            } else if (command == "mover_inspect") {
                result = moverInspect(request, world);
                if (result.value("ok", false)) appendRuntimeEvent("world.mover_observed", result);
            } else if (command == "trigger_search") {
                result = triggerSearch(request, world);
            } else if (command == "trigger_inspect") {
                result = triggerInspect(request, world);
                if (result.value("ok", false)) appendRuntimeEvent("world.trigger_observed", result);
            } else if (command == "player_teleport") {
                result = playerTeleport(request, world);
            } else if (command == "player_turn") {
                result = playerTurn(request, world);
            } else if (command == "player_move") {
                beginPlayerControl(request, id, "player_move", world, false);
                return;
            } else if (command == "player_walk_to") {
                beginPlayerControl(request, id, "player_walk_to", world, true);
                return;
            } else if (command == "player_navigate") {
                beginNavigationControl(request, id, world);
                return;
            } else if (command == "screenshot") {
                beginScreenshot(id);
                return;
            } else if (command == "monitor") {
                if (request.contains("action")) {
                    result = diagnosticWatchResponse(request);
                } else {
                beginMonitor(request, id, world);
                return;
                }
            } else if (command == "vob") {
                if (!world) fail("world_not_ready", "no world is currently loaded");
                const auto name = request.at("name").get<std::string>();
                if (name.empty() || name.size() > 128 || name.find('\0') != std::string::npos)
                    fail("invalid_request", "invalid VOb name");
                const auto cp = transcode(name, CP_UTF8, 1250);
                zCVob* vob = world->SearchVobByName(zSTRING(cp.c_str()));
                result["found"] = vob != nullptr;
                if (vob) {
                    result["name"] = transcode(vob->GetObjectName().ToChar(), 1250, CP_UTF8);
                    result["class"] = className(vob);
                    result["matrix"] = matrixJson(vob->trafoObjToWorld);
                    result["bbox3d_min"] = vec(vob->bbox3D.mins);
                    result["bbox3d_max"] = vec(vob->bbox3D.maxs);
                    result["cd_static"] = static_cast<bool>(vob->collDetectionStatic);
                    result["cd_dynamic"] = static_cast<bool>(vob->collDetectionDynamic);
                    result["collision_object_present"] = vob->GetCollisionObject() != nullptr;
                }
            } else if (command == "raycast") {
                if (!world) fail("world_not_ready", "no world is currently loaded");
                const auto start = readVec(request.at("start"));
                const auto ray = readVec(request.at("direction"));
                const int flags = request.at("flags").get<int>();
                if (flags < 0 || flags > 32767) fail("invalid_request", "invalid ray flags");
                result = rayResult(world, start, ray, flags);
            } else if (command == "raycast_batch" || command == "surface_grid") {
                if (!world) fail("world_not_ready", "no world is currently loaded");
                if (command == "raycast_batch") startRayBatch(request, id);
                else startSurfaceGrid(request, id);
                return;
            } else if (command == "test_setup") {
                result = testSetupResponse(request, world);
            } else if (command == "scenario_start") {
                const BridgeSettings& settings = bridgeSettings();
                if (!settings.configValid || !settings.allowScenarioStart ||
                    settings.scenarioRequestSymbol.empty() || settings.scenarios.empty())
                    fail("capability_disabled", "scenario dispatch is disabled or not configured");
                if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
                if (!request.contains("scenario") || !request["scenario"].is_string())
                    fail("invalid_request", "scenario_start requires a configured scenario name");
                const std::string scenarioName = request.at("scenario").get<std::string>();
                if (!settings.scenarios.contains(scenarioName))
                    fail("unsupported_scenario", "scenario name is not present in local configuration");
                const int scenarioId = settings.scenarios.at(scenarioName).get<int>();
                if (cameraControl.lastScenarioDispatched == scenarioId &&
                    cameraControl.lastScenarioName == scenarioName) {
                    result["already_dispatched"] = true;
                    result["scenario"] = scenarioName;
                    result["scenario_id"] = scenarioId;
                } else {
                    checkRequestControl(id, requestState.deadlineMs);
                    if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
                    zSTRING requestName(settings.scenarioRequestSymbol.c_str());
                    const int requestIndex = parser->GetIndex(requestName);
                    if (requestIndex < 0) fail("configured_symbol_missing", "scenario queue symbol was not found");
                    zCPar_Symbol* requestSymbol = parser->GetSymbol(requestIndex);
                    if (!requestSymbol) fail("configured_symbol_unavailable", "scenario queue symbol is unavailable");
                    if (!isIntegerScalarSymbol(requestSymbol))
                        fail("configured_symbol_type_mismatch", "scenario queue symbol must be a scalar global integer symbol");
                    if ((requestSymbol->flags & zPAR_FLAG_CONST) != 0)
                        fail("configured_symbol_not_writable", "scenario queue symbol must be writable");
                    int pendingRequest = 0;
                    requestSymbol->GetValue(pendingRequest, 0);
                    if (pendingRequest != 0)
                        fail("scenario_queue_busy", "another scenario request is still pending");
                    checkRequestControl(id, requestState.deadlineMs);
                    requestSymbol->SetValue(scenarioId, 0);
                    cameraControl.lastScenarioDispatched = scenarioId;
                    cameraControl.lastScenarioName = scenarioName;
                    result["scenario"] = scenarioName;
                    result["scenario_id"] = scenarioId;
                    result["request_symbol"] = settings.scenarioRequestSymbol;
                    result["request_symbol_index"] = requestIndex;
                    result["queued_via"] = "configured integer symbol";
                }
            } else if (command == "scenario_status") {
                const BridgeSettings& settings = bridgeSettings();
                if (!settings.configValid || settings.statusSymbols.empty())
                    fail("capability_disabled", "scenario status symbols are not configured");
                if (!world || !parser) fail("world_not_ready", "world or Daedalus parser is unavailable");
                json values = json::object();
                for (auto it = settings.statusSymbols.begin(); it != settings.statusSymbols.end(); ++it) {
                    const std::string symbolNameText = it.value().get<std::string>();
                    zSTRING symbolName(symbolNameText.c_str());
                    const int index = parser->GetIndex(symbolName);
                    if (index < 0) fail("configured_symbol_missing", "a configured status symbol was not found");
                    zCPar_Symbol* symbol = parser->GetSymbol(index);
                    if (!symbol) fail("configured_symbol_unavailable", "a configured status symbol is unavailable");
                    if (!isIntegerScalarSymbol(symbol))
                        fail("configured_symbol_type_mismatch", "configured status symbol must be a scalar global integer symbol");
                    int value = 0;
                    symbol->GetValue(value, 0);
                    values[it.key()] = value;
                    result[it.key()] = value;
                }
                result["scenario_status"] = std::move(values);
                result["last_dispatched_scenario_id"] = cameraControl.lastScenarioDispatched;
                if (!cameraControl.lastScenarioName.empty())
                    result["last_dispatched_scenario"] = cameraControl.lastScenarioName;
            } else if (command == "camera_get") {
                if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
                zCCamera* camera = ogame->GetCamera();
                if (!camera) fail("camera_unavailable", "camera is unavailable");
                zCVob* camVob = ogame->GetCameraVob();
                zCAICamera* ai = ogame->GetCameraAI();
                if (!camVob) fail("camera_unavailable", "camera VOb is unavailable");
                const zMAT4 worldMatrix = camera->GetTransform(zCAM_TRAFO_VIEW_INV);
                const zMAT4 viewMatrix = camera->GetTransform(zCAM_TRAFO_VIEW);
                result["position"] = vec(worldMatrix.GetTranslation());
                result["right"] = vec(worldMatrix.GetRightVector());
                result["up"] = vec(worldMatrix.GetUpVector());
                result["at"] = vec(worldMatrix.GetAtVector());
                result["world_matrix"] = matrixJson(worldMatrix);
                result["view_matrix"] = matrixJson(viewMatrix);
                result["camera_matrix_source"] = "zCCamera::GetTransform(zCAM_TRAFO_VIEW_INV)";
                result["camera_vob_world_matrix"] = matrixJson(camVob->trafoObjToWorld);
                result["override_active"] = cameraControl.overrideActive;
                result["camera_vob_name"] = transcode(camVob->GetObjectName().ToChar(), 1250, CP_UTF8);
                result["camera_vob_class"] = className(camVob);
                result["camera_ai_present"] = ai != nullptr;
                if (ai) {
                    const zSTRING mode = ai->GetMode();
                    result["camera_ai_mode"] = transcode(mode.ToChar(), 1250, CP_UTF8);
                    result["camera_ai_translate"] = static_cast<bool>(ai->translate);
                    result["camera_ai_rotate"] = static_cast<bool>(ai->rotate);
                }
            } else if (command == "camera_set") {
                const BridgeSettings& settings = bridgeSettings();
                if (!settings.configValid || !settings.allowCameraControl)
                    fail("capability_disabled", "camera control is disabled in local configuration");
                if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
                zCCamera* camera = ogame->GetCamera();
                zCVob* camVob = ogame->GetCameraVob();
                zCAICamera* ai = ogame->GetCameraAI();
                if (!camera || !camVob) fail("camera_unavailable", "camera or camera VOb is unavailable");
                const zVEC3 position = readVec(request.at("position"));
                zVEC3 target(0, 0, 0);
                if (request.contains("look_at")) {
                    target = readVec(request.at("look_at"));
                } else if (request.contains("target_vob")) {
                    const auto name = request.at("target_vob").get<std::string>();
                    if (name.empty() || name.size() > 128 || name.find('\0') != std::string::npos)
                        fail("invalid_request", "invalid target VOb name");
                    const auto cp = transcode(name, CP_UTF8, 1250);
                    zCVob* vob = world->SearchVobByName(zSTRING(cp.c_str()));
                    if (!vob) fail("target_vob_not_found", "target VOb was not found");
                    target = zVEC3((vob->bbox3D.mins.n[0] + vob->bbox3D.maxs.n[0]) * 0.5f,
                                   (vob->bbox3D.mins.n[1] + vob->bbox3D.maxs.n[1]) * 0.5f,
                                   (vob->bbox3D.mins.n[2] + vob->bbox3D.maxs.n[2]) * 0.5f);
                    result["target_vob"] = transcode(vob->GetObjectName().ToChar(), 1250, CP_UTF8);
                    result["target_vob_class"] = className(vob);
                } else {
                    fail("invalid_request", "camera_set requires look_at or target_vob");
                }
                const zMAT4 pose = cameraLookAt(position, target);
                if (cameraControl.savedValid &&
                    (cameraControl.savedWorld != world || cameraControl.savedCamera != camera ||
                     cameraControl.activeCameraVob != camVob))
                    releaseCameraOverride(cameraControl.savedWorld == world ? CameraRelease::Restore : CameraRelease::Discard);
                if (!cameraControl.savedValid) {
                    cameraControl.savedWorld = world;
                    cameraControl.savedCamera = camera;
                    cameraControl.savedTransform = camVob->trafoObjToWorld;
                    cameraControl.savedCameraWorldTransform = camera->GetTransform(zCAM_TRAFO_WORLD);
                    cameraControl.savedValid = true;
                    cameraControl.savedAI = ai;
                    cameraControl.savedAIValid = ai != nullptr;
                    if (ai) {
                        cameraControl.savedAITranslate = ai->translate;
                        cameraControl.savedAIRotate = ai->rotate;
                    }
                } else if (ai != cameraControl.savedAI) {
                    cameraControl.savedAI = ai;
                    cameraControl.savedAIValid = ai != nullptr;
                    if (ai) {
                        cameraControl.savedAITranslate = ai->translate;
                        cameraControl.savedAIRotate = ai->rotate;
                    }
                }
                checkRequestControl(id, requestState.deadlineMs);
                if (ai) {
                    ai->translate = 0;
                    ai->rotate = 0;
                }
                cameraControl.activeCamera = camera;
                cameraControl.activeCameraVob = camVob;
                cameraControl.overrideTransform = pose;
                camVob->SetTrafoObjToWorld(pose);
                camera->SetTransform(zCAM_TRAFO_WORLD, pose);
                cameraControl.overrideActive = true;
                result["override_active"] = true;
                result["position"] = vec(position);
                result["look_at"] = vec(target);
                result["world_matrix"] = matrixJson(pose);
            } else if (command == "camera_restore") {
                const CameraRestoreResult restored = releaseCameraOverride(CameraRelease::Restore);
                result["override_active"] = false;
                result["restored"] = restored.transformRestored;
                result["camera_ai_restored"] = restored.aiRestored;
                result["world_matched"] = restored.worldMatched;
                if (!restored.transformRestored)
                    result["message"] = "camera restore skipped because the saved camera or world is unavailable or changed";
                else
                    result["message"] = "saved camera transform restored";
            } else {
                fail("unknown_command", "unknown command");
            }
            queueResponse(std::move(result), id, command);
        }
    } catch (const BridgeError& error) {
        queueError(id, command, error.code, error.what());
    } catch (const std::exception& error) {
        queueError(id, command, "invalid_request", safeErrorText(error.what()));
    } catch (...) {
        queueError(id, command, "internal_error", "unexpected plugin error");
    }

    processPendingBridgeResponseWrite();
}

void pumpBridgeRuntime() {
    static thread_local bool inBridgeRuntimePump = false;
    static DWORD lastRequestPoll = 0;
    if (inBridgeRuntimePump) return;
    inBridgeRuntimePump = true;
    RuntimeHealthSnapshot* health = runtimeHealth.load(std::memory_order_acquire);
    if (health) { InterlockedIncrement(&health->activePump); healthTick(&health->pumpStart); }
    struct PumpExitGuard {
        bool& active;
        RuntimeHealthSnapshot* health;
        ~PumpExitGuard() {
            if (health) { healthTick(&health->pumpEnd); InterlockedDecrement(&health->activePump); }
            active = false;
        }
    } pumpExitGuard{inBridgeRuntimePump, health};

    const auto runStage = [](const char* name, auto&& stage) noexcept {
        try {
            stage();
            return true;
        } catch (...) {
            writeDiagnostic(name);
            return false;
        }
    };
    if (hookFaultPending) {
        hookFaultPending = false;
        runStage("control_release_error", [] { finishPlayerControl(false, "controller_error"); });
        runStage("control_release_error", [] { finishCombatController(false, "controller_error"); });
        runStage("control_release_error", [] {
            pendingCombatAction.inputFramesRemaining = 0;
            recordPendingCombatActionCompletion();
        });
    }
    runStage("cancel_marker_processing_error", [] { processPendingCancelMarkerCheck(); });
    runStage("heartbeat_processing_error", [] { writeHookHeartbeat(); });
    runStage("world_change_processing_error", [] { observeWorldChange(); });
    runStage("script_trace_processing_error", [] { pumpScriptTrace(); });
    runStage("diagnostic_watch_processing_error", [] { pumpDiagnosticWatch(); });
    runStage("lifecycle_sampling_error", [] {
        RuntimePerfScope timing(RuntimePerfMetric::LifecycleDiagnostics);
        sampleLifecycleEvents();
    });
    runStage("dialogue_advance_processing_error", [] { processPendingDialogueAdvance(); });
    runStage("npc_interaction_processing_error", [] { processPendingNpcInteraction(); });
    runStage("vob_interaction_processing_error", [] { processPendingVobInteraction(); });
    if (!runStage("combat_action_processing_error", [] { processPendingCombatAction(); })) hookFaultPending = true;
    runStage("combat_dodge_observation_error", [] { processPendingCombatDodgeObservation(); });
    // A controller that fails here would otherwise hold the hero for ever.
    if (!runStage("combat_controller_processing_error", [] { processPendingCombatController(); }))
        runStage("control_release_error", [] { finishCombatController(false, "controller_error"); });
    if (pendingScan.active) {
        runStage("scan_processing_error", [] { processPendingScan(); });
    } else if (pendingPlayerControl.active) {
        runStage("player_control_processing_error", [] { processPendingPlayerControl(); });
    } else if (pendingConfirmation.active) {
        if (!runStage("confirmation_processing_error", [] { processPendingConfirmation(); }))
            runStage("confirmation_processing_error", [] {
                finishConfirmation({{"ok", false}, {"error_code", "internal_error"}, {"result_confirmed", false},
                    {"action_submitted", true}, {"error", "the effect could not be read"}});
            });
    } else if (pendingMonitor.active) {
        runStage("monitor_processing_error", [] { processPendingMonitor(); });
    } else {
        const DWORD now = GetTickCount();
        if (!pendingScreenshot.active &&
            (pendingRequestRead || static_cast<DWORD>(now - lastRequestPoll) >= 200)) {
            if (!pendingRequestRead) lastRequestPoll = now;
            runStage("request_processing_error", [] { processRequest(); });
        }
    }
    runStage("screenshot_processing_error", [] { processPendingScreenshotWrite(); });
    runStage("response_processing_error", [] { processPendingBridgeResponseWrite(); });
}

// The old world still exists here, so the camera can be restored safely. Everything else that
// remembers the world is detached by the new generation.
void endWorldGeneration() {
    releaseCameraOverride(CameraRelease::Restore);
    advanceVobHandleGeneration();
    // The scenario state is replaced together with the world.
    cameraControl.lastScenarioDispatched = 0;
    cameraControl.lastScenarioName.clear();
}

// Every change of the world content disposes the old one first, also a level change that puts
// the next world at the same address.
void __fastcall BridgeWorldDispose(oCWorld* self, void* edx);
auto WorldDisposeHook = Union::CreateHook(
    SIGNATURE_OF(&oCWorld::DisposeWorld), &BridgeWorldDispose, Union::HookType::Hook_Detours);

void __fastcall BridgeWorldDispose(oCWorld* self, void* edx) {
    if (engineLoadDepth == 0 && self && static_cast<zCWorld*>(self) == currentWorld()) endWorldGeneration();
    WorldDisposeHook(self, edx);
}

// Loads can reuse world and player addresses between observed frames.
void __fastcall BridgeLoadGame(oCGame* self, void* edx, int mode, const zSTRING& name);
auto LoadGameHook = Union::CreateHook(
    SIGNATURE_OF(&oCGame::LoadGame), &BridgeLoadGame, Union::HookType::Hook_Detours);
void __fastcall BridgeLoadSavegame(oCGame* self, void* edx, int first, int second);
auto LoadSavegameHook = Union::CreateHook(
    SIGNATURE_OF(&oCGame::LoadSavegame), &BridgeLoadSavegame, Union::HookType::Hook_Detours);

struct EngineLoadObservation {
    const char* method;
    explicit EngineLoadObservation(const char* name) : method(name) {
        if (engineLoadDepth++ == 0) endWorldGeneration();
    }
    ~EngineLoadObservation() {
        if (--engineLoadDepth == 0 && std::uncaught_exceptions() == 0) {
            lastEngineLoadMethod = method;
            ++engineLoadCompletedSerial;
        }
    }
};
void __fastcall BridgeLoadGame(oCGame* self, void* edx, int mode, const zSTRING& name) {
    EngineLoadObservation observation("LoadGame");
    LoadGameHook(self, edx, mode, name);
}
void __fastcall BridgeLoadSavegame(oCGame* self, void* edx, int first, int second) {
    EngineLoadObservation observation("LoadSavegame");
    LoadSavegameHook(self, edx, first, second);
}

void __fastcall BridgeRenderBlit(oCGame* self, void* vtable);
auto RenderBlitHook = Union::CreateHook(
    SIGNATURE_OF(&oCGame::RenderBlit), &BridgeRenderBlit, Union::HookType::Hook_Detours);

void __fastcall BridgeMenuHandleFrame(zCMenu* self, void* edx, int frameTime);
auto MenuHandleFrameHook = Union::CreateHook(
    SIGNATURE_OF(&zCMenu::HandleFrame), &BridgeMenuHandleFrame, Union::HookType::Hook_Detours);

void __fastcall BridgeMenuRender(zCMenu* self, void* edx);
auto MenuRenderHook = Union::CreateHook(
    SIGNATURE_OF(&zCMenu::Render), &BridgeMenuRender, Union::HookType::Hook_Detours);

void __fastcall BridgeCameraActivate(zCCamera* self, void* edx);
auto CameraActivateHook = Union::CreateHook(
    SIGNATURE_OF(&zCCamera::Activate), &BridgeCameraActivate, Union::HookType::Hook_Detours);

void __fastcall BridgeCameraActivate(zCCamera* self, void* edx) {
    if (cameraControl.overrideActive) {
        const bool sameWorld = currentWorld() != nullptr && currentWorld() == cameraControl.savedWorld;
        const bool sameCamera = sameWorld && ogame != nullptr && self != nullptr &&
            self == cameraControl.activeCamera && ogame->GetCamera() == cameraControl.activeCamera;
        const bool sameCameraVob = sameCamera && ogame->GetCameraVob() == cameraControl.activeCameraVob;
        if (!sameCameraVob) {
            // camera_set stopped the camera AI. Its flags must not stay changed in a world
            // that goes on with another camera.
            releaseCameraOverride(sameWorld ? CameraRelease::KeepNewView : CameraRelease::Discard);
        } else {
            cameraControl.activeCameraVob->SetTrafoObjToWorld(cameraControl.overrideTransform);
            self->SetTransform(zCAM_TRAFO_WORLD, cameraControl.overrideTransform);
        }
    }
    CameraActivateHook(self,edx);
}

void __fastcall BridgeRenderBlit(oCGame* self, void* vtable) {
    static thread_local bool inBridgeRenderBlit = false;
    if (inBridgeRenderBlit) {
        RenderBlitHook(self, vtable);
        return;
    }
    inBridgeRenderBlit = true;
    if (auto* health = initializeRuntimeHealth()) healthTick(&health->renderTick);
    struct HookExitGuard {
        bool& active;
        ~HookExitGuard() { active = false; }
    } hookExitGuard{inBridgeRenderBlit};
    const bool combatFrame = runtimePerfCombatActive;
    recordRuntimeFrameSample(runtimePerfCounter(), combatFrame);
    RuntimePerfScope totalTiming(RuntimePerfMetric::RenderHookTotal, true, combatFrame);
    {
        RuntimePerfScope pumpTiming(RuntimePerfMetric::RenderPump, true, combatFrame);
        pumpBridgeRuntime();
    }
    {
        RuntimePerfScope engineTiming(RuntimePerfMetric::RenderEngine, true, combatFrame);
        RenderBlitHook(self, vtable);
    }
    try {
        RuntimePerfScope screenshotTiming(RuntimePerfMetric::ScreenshotCapture, true, combatFrame);
        capturePendingScreenshot();
    } catch (...) {
        writeDiagnostic("screenshot_hook_error");
    }
    if (pendingMainMenuWorld) {
        zCWorld* expectedWorld = pendingMainMenuWorld;
        pendingMainMenuWorld = nullptr;
        if (gameMan && gameMan->IsGameRunning() && currentWorld() == expectedWorld &&
            oCNpc::player && !oCNpc::player->IsUnconscious() &&
            !activeMenu() && ogame && !ogame->inLoadSaveGame) {
            int mode = 1;
            if (gameMan->MenuEnabled(mode)) gameMan->Menu(mode);
        }
    }
}

void __fastcall BridgeMenuHandleFrame(zCMenu* self, void* edx, int frameTime) {
    static thread_local bool inBridgeMenuHandleFrame = false;
    if (inBridgeMenuHandleFrame) {
        MenuHandleFrameHook(self, edx, frameTime);
        return;
    }
    inBridgeMenuHandleFrame = true;
    if (auto* health = initializeRuntimeHealth()) healthTick(&health->menuTick);
    struct MenuFrameExitGuard {
        bool& active;
        ~MenuFrameExitGuard() { active = false; }
    } menuFrameExitGuard{inBridgeMenuHandleFrame};

    const bool combatFrame = runtimePerfCombatActive;
    RuntimePerfScope totalTiming(RuntimePerfMetric::MenuHookTotal, true, combatFrame);
    {
        RuntimePerfScope engineTiming(RuntimePerfMetric::MenuEngine, true, combatFrame);
        MenuHandleFrameHook(self, edx, frameTime);
    }
    {
        RuntimePerfScope pumpTiming(RuntimePerfMetric::MenuPump, true, combatFrame);
        pumpBridgeRuntime();
    }
}

void __fastcall BridgeMenuRender(zCMenu* self, void* edx) {
    static thread_local bool inBridgeMenuRender = false;
    if (inBridgeMenuRender) {
        MenuRenderHook(self, edx);
        return;
    }
    inBridgeMenuRender = true;
    struct MenuRenderExitGuard {
        bool& active;
        ~MenuRenderExitGuard() { active = false; }
    } menuRenderExitGuard{inBridgeMenuRender};

    MenuRenderHook(self, edx);
    try {
        capturePendingScreenshot();
    } catch (...) {
        writeDiagnostic("menu_screenshot_hook_error");
    }
}
}
}
