// Read-only snapshots on the game thread. No resource is loaded or played.
json resourceDiagnostics(const json& request) {
    RuntimePerfScope timing(RuntimePerfMetric::VisualDiagnostics);
    if (!request.contains("names") || !request["names"].is_array() ||
        request["names"].empty() || request["names"].size() > 16)
        fail("invalid_request", "names must contain 1..16 resource basenames");
    for (const auto& name : request["names"])
        if (!name.is_string() || !devbridge::visual::validResourceName(name.get<std::string>()))
            fail("invalid_resource_name", "only supported logical asset basenames are accepted");
    if (!zFILE_VDFS::s_vdfsInitialized)
        return {{"ok", true}, {"available", false}, {"reason", "vdfs_not_initialized"}, {"resources", json::array()}};
    // Use the already loaded VDFS module. Never load a DLL or open an asset for inspection.
    using FileExists = int (__cdecl*)(const char*, int);
    const HMODULE module = GetModuleHandleW(L"vdfs32g.dll");
    const auto existsInVdfs = module ? reinterpret_cast<FileExists>(GetProcAddress(module, "vdf_fexists")) : nullptr;
    if (!existsInVdfs)
        return {{"ok", true}, {"available", false}, {"reason", "vdfs_lookup_unavailable"}, {"resources", json::array()}};
    constexpr int virtualFile = 1, physicalFile = 2;
    json rows = json::array();
    for (const auto& name : request["names"]) {
        const std::string value = name.get<std::string>();
        const bool virtualExists = existsInVdfs(value.c_str(), virtualFile) > 0;
        const bool physicalExists = existsInVdfs(value.c_str(), physicalFile) > 0;
        rows.push_back({{"name", value}, {"exists", virtualExists || physicalExists},
            {"exists_virtual", virtualExists}, {"exists_physical", physicalExists},
            {"loaded", nullptr}, {"in_use", nullptr}, {"source", nullptr}});
    }
    return {{"ok", true}, {"available", true}, {"lookup", "vdfs_fexists"},
            {"resources", rows}, {"content_validated", false}};
}

json audioDiagnosticSnapshot(int limit) {
    RuntimePerfScope timing(RuntimePerfMetric::VisualDiagnostics);
    json sounds = json::array();
    // The Miles backend exposes this list. Other backends may not populate it.
    const auto& active = zCActiveSnd::activeSndList;
    const int count = std::clamp(active.numInArray, 0, 256);
    int observed = 0;
    for (int i = 0; i < count; ++i) {
        const zCActiveSnd* sound = active[i];
        if (!sound || !sound->active) continue;
        ++observed;
        if (static_cast<int>(sounds.size()) >= limit) continue;
        json filename = sound->sourceFrm
            ? json(transcode(sound->sourceFrm->fileName.ToChar(), 1250, CP_UTF8)) : json(nullptr);
        const auto owner = vobHandleRegistry.byPointer.find(sound->sourceVob);
        const json ownerId = owner == vobHandleRegistry.byPointer.end() ? json(nullptr) : json(owner->second);
        sounds.push_back({{"handle", sound->handle}, {"file", filename}, {"looping", sound->looping != 0},
            {"spatial", sound->is3D != 0}, {"ambient", sound->isAmbient != 0},
            {"volume_raw", sound->volume}, {"radius", sound->radius},
            {"source_vob_present", sound->sourceVob != nullptr},
            {"source_vob_id", ownerId},
            {"position", sound->is3D && std::isfinite(sound->lastPos.n[0]) && std::isfinite(sound->lastPos.n[1]) &&
                std::isfinite(sound->lastPos.n[2]) ? vec(sound->lastPos) : json(nullptr)}});
    }
    json music = {{"system_available", zmusic != nullptr}, {"theme", nullptr}, {"file", nullptr},
                  {"playing", nullptr}, {"zone", nullptr}};
    if (oCZoneMusic::s_musiczone) {
        const auto* zone = oCZoneMusic::s_musiczone;
        music["zone"] = {{"name", transcode(zone->GetObjectName().ToChar(), 1250, CP_UTF8)},
                         {"enabled", zone->enabled != 0}, {"priority", zone->priority}};
    }
    if (zmusic) {
        zCMusicTheme* theme = zmusic->GetActiveTheme();
        if (theme) {
            music["theme"] = transcode(theme->name.ToChar(), 1250, CP_UTF8);
            music["file"] = transcode(theme->fileName.ToChar(), 1250, CP_UTF8);
            music["playing"] = theme->IsActive() != 0;
        }
    }
    return {{"sound_system_available", zsound != nullptr}, {"sound_backend_observation", "miles_active_list"},
            {"active_count_observed", observed}, {"list_truncated", active.numInArray > count || observed > limit},
            {"sounds", sounds}, {"music", music}, {"audibility_verified", nullptr}};
}

json audioDiagnostics(const json& request) {
    const int limit = boundedRequestInt(request, "limit", 16, 1, 32);
    json result = audioDiagnosticSnapshot(limit);
    result["ok"] = true;
    if (request.contains("expected_sound")) {
        if (!request["expected_sound"].is_string()) fail("invalid_request", "expected_sound must be a string");
        const std::string expected = request["expected_sound"].get<std::string>();
        if (expected.empty() || expected.size() > 96) fail("invalid_request", "expected_sound must contain 1..96 bytes");
        bool found = false;
        for (const auto& sound : result["sounds"])
            if (sound["file"].is_string() &&
                _stricmp(sound["file"].get_ref<const std::string&>().c_str(), expected.c_str()) == 0) found = true;
        result["sound_expectation"] = {{"expected", expected}, {"status", found ? "confirmed_match" : "insufficient_data"},
            {"evidence", "sampled_miles_active_list"}, {"audibility_verified", nullptr}};
    }
    return result;
}
