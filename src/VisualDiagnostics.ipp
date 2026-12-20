devbridge::visual::VisualFacts collectVisualFacts(zCVob* vob, json* details) {
    devbridge::visual::VisualFacts facts;
    facts.showVisual = vob->showVisual != 0;
    facts.alphaEnabled = vob->visualAlphaEnabled != 0;
    facts.alpha = vob->visualAlpha;
    facts.bboxSize[0] = vob->bbox3D.maxs.n[0] - vob->bbox3D.mins.n[0];
    facts.bboxSize[1] = vob->bbox3D.maxs.n[1] - vob->bbox3D.mins.n[1];
    facts.bboxSize[2] = vob->bbox3D.maxs.n[2] - vob->bbox3D.mins.n[2];
    facts.collisionStatic = vob->collDetectionStatic != 0;
    facts.collisionDynamic = vob->collDetectionDynamic != 0;
    const std::string vobClass = className(vob);
    if (details) (*details)["effect"] = nullptr;
    if (vobClass == "zCVobLight") {
        zCVobLight* light = static_cast<zCVobLight*>(vob);
        facts.effectKind = "light";
        facts.lightRange = light->lightData.range;
        facts.lightOn = light->lightData.isTurnedOn != 0;
        if (details)
            (*details)["effect"] = json{{"kind", "light"}, {"range", light->lightData.range},
                                         {"turned_on", facts.lightOn}, {"static", light->lightData.isStatic != 0},
                                         {"type", static_cast<int>(light->lightData.lightType)},
                                         {"preset", transcode(light->lightPresetInUse.ToChar(), 1250, CP_UTF8)}};
    } else if (vobClass == "zCVobSound" || vobClass == "zCVobSoundDaytime") {
        zCVobSound* sound = static_cast<zCVobSound*>(vob);
        facts.effectKind = "sound";
        facts.effectName = transcode(sound->soundName.ToChar(), 1250, CP_UTF8);
        facts.effectRadius = sound->soundRadius;
        facts.effectVolume = sound->soundVolume;
        if (details)
            (*details)["effect"] = json{{"kind", "sound"}, {"name", facts.effectName}, {"radius", sound->soundRadius},
                                         {"volume", sound->soundVolume}, {"mode", static_cast<int>(sound->soundMode)},
                                         {"is_running", sound->soundIsRunning != 0},
                                         {"allowed_to_run", sound->soundAllowedToRun != 0}};
    } else if (vobClass == "zCPFXControler") {
        zCPFXControler* pfx = static_cast<zCPFXControler*>(vob);
        facts.effectKind = "particle";
        facts.effectName = transcode(pfx->pfxName.ToChar(), 1250, CP_UTF8);
        if (details)
            (*details)["effect"] = json{{"kind", "particle"}, {"name", facts.effectName},
                                         {"start_on", pfx->pfxStartOn != 0}};
    }
    if (ogame) {
        zCVob* cameraVob = ogame->GetCameraVob();
        if (cameraVob) {
            const zVEC3 a = vobPosition(vob), b = vobPosition(cameraVob);
            const float dx = a.n[0] - b.n[0], dy = a.n[1] - b.n[1], dz = a.n[2] - b.n[2];
            facts.cameraDistance = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    zCVisual* visual = vob->visual;
    facts.hasVisual = visual != nullptr;
    if (details) { (*details)["model"] = nullptr; (*details)["materials"] = nullptr; }
    if (!visual) return facts;
    facts.visualName = transcode(visual->GetVisualName().ToChar(), 1250, CP_UTF8);
    zCClassDef* def = visual->_GetClassDef();
    facts.visualClass = def ? transcode(def->className.ToChar(), 1250, CP_UTF8) : std::string{};
    if (facts.visualClass == "zCModel") {
        zCModel* model = static_cast<zCModel*>(visual);
        facts.isModel = true;
        facts.activeAnimations = std::clamp(model->numActiveAnis, 0, static_cast<int>(zMDL_MAX_ANIS_PARALLEL));
        facts.meshLibraries = std::max(0, model->meshLibList.numInArray);
        facts.modelPrototypes = std::max(0, model->modelProtoList.numInArray);
        if (details) {
            json animations = json::array(), prototypes = json::array();
            for (int i = 0; i < facts.activeAnimations && animations.size() < 8; ++i) {
                zCModelAniActive* active = model->aniChannels[i];
                if (active && active->protoAni)
                    animations.push_back(transcode(active->protoAni->aniName.ToChar(), 1250, CP_UTF8));
            }
            for (int i = 0; i < facts.modelPrototypes && prototypes.size() < 8; ++i) {
                zCModelPrototype* proto = model->modelProtoList[i];
                if (proto) prototypes.push_back(transcode(proto->modelProtoName.ToChar(), 1250, CP_UTF8));
            }
            (*details)["model"] = json{{"active_animation_count", facts.activeAnimations},
                                        {"active_animations", animations},
                                        {"mesh_library_count", facts.meshLibraries},
                                        {"prototype_count", facts.modelPrototypes},
                                        {"prototypes", prototypes}};
        }
    }
    if (facts.visualClass == "zCProgMeshProto") {
        // Materials and texture names of a static mesh (read-only; never loads or touches resources).
        zCProgMeshProto* mesh = static_cast<zCProgMeshProto*>(visual);
        const int subMeshes = std::clamp(mesh->numSubMeshes, 0, 256);
        facts.materialCount = 0;
        json materials = json::array();
        for (int i = 0; i < subMeshes && mesh->subMeshList; ++i) {
            zCMaterial* material = mesh->subMeshList[i].material;
            if (!material) continue;
            ++facts.materialCount;
            zCTexture* texture = material->texture;
            if (!texture) ++facts.materialsWithoutTexture;
            if (materials.size() < 16)
                materials.push_back({{"name", transcode(material->GetObjectName().ToChar(), 1250, CP_UTF8)},
                    {"texture", texture ? json(transcode(texture->GetObjectName().ToChar(), 1250, CP_UTF8)) : json(nullptr)}});
        }
        if (details) (*details)["materials"] = json{{"count", facts.materialCount},
            {"without_texture", facts.materialsWithoutTexture}, {"items", materials},
            {"items_truncated", facts.materialCount > static_cast<int>(materials.size())}};
    }
    return facts;
}

json visualFindingsJson(const std::vector<devbridge::visual::Finding>& findings) {
    json rows = json::array();
    for (const auto& finding : findings)
        rows.push_back(json{{"code", finding.code}, {"severity", devbridge::visual::toString(finding.severity)},
                             {"message", finding.message}});
    return rows;
}

json visualDiagnostics(const json& request, zCWorld* world) {
    RuntimePerfScope timing(RuntimePerfMetric::VisualDiagnostics);
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const std::string mode = request.value("mode", std::string("inspect"));
    if (mode != "inspect" && mode != "scan")
        fail("invalid_request", "mode must be inspect or scan");
    if (mode == "inspect") {
        zCVob* target = nullptr;
        if (request.contains("vob_id")) {
            if (!request["vob_id"].is_string()) fail("invalid_request", "vob_id must be a string");
            target = resolveVobHandle(request["vob_id"].get<std::string>(), world);
        } else if (request.contains("name") && request["name"].is_string()) {
            target = findVobByName(world, request["name"].get<std::string>());
        } else {
            fail("invalid_request", "visual_diagnostics inspect requires vob_id or name");
        }
        if (!target) fail("vob_not_found", "VOb was not found");
        json details = json::object();
        const auto facts = collectVisualFacts(target, &details);
        return json{{"ok", true}, {"mode", "inspect"}, {"vob", vobSummary(target)},
                    {"visual", json{{"present", facts.hasVisual}, {"name", facts.visualName},
                                    {"class", facts.visualClass},
                                    {"kind", devbridge::visual::visualKind(facts.visualName)},
                                    {"extension", devbridge::visual::visualExtension(facts.visualName)},
                                    {"show_visual", facts.showVisual},
                                    {"alpha_enabled", facts.alphaEnabled}, {"alpha", facts.alpha},
                                    {"last_time_drawn_raw", target->lastTimeDrawn}}},
                    {"model", details["model"]},
                    {"materials", details["materials"]},
                    {"effect", details["effect"]},
                    {"camera_distance", facts.cameraDistance >= 0.0f ? json(facts.cameraDistance) : json(nullptr)},
                    {"findings", visualFindingsJson(devbridge::visual::analyzeVisual(facts))},
                    {"verified_in_game", false}};
    }
    const int limit = boundedRequestInt(request, "limit", 50, 1, 200);
    const int scanLimit = boundedRequestInt(request, "max_scanned", 5000, 1, 20000);
    const int budgetMs = boundedRequestInt(request, "budget_ms", 10, 1, 50);
    const std::string classContains = request.value("class_contains", std::string{});
    const std::string findingCode = request.value("finding_code", std::string{});
    const bool onlyWarnings = request.value("only_warnings", true);
    if (classContains.size() > 64 || findingCode.size() > 64) fail("invalid_request", "filter text is too long");
    zCArray<zCVob*> vobs;
    if (!zCVob::classDef) fail("world_not_ready", "VOb class is unavailable");
    world->SearchVobListByBaseClass(zCVob::classDef, vobs, &world->globalVobTree);
    const int total = std::max(0, vobs.numInArray);
    const int cursor = boundedRequestInt(request, "cursor", 0, 0, 1000000);
    json rows = json::array();
    std::map<std::string, int> codeCounts;
    int scanned = 0;
    int iterated = 0;   // every examined vob, including those rejected by class_contains (audit A1/A4)
    int next = std::min(cursor, total);
    bool budgetExhausted = false;
    const auto started = std::chrono::steady_clock::now();
    for (; next < total && iterated < scanLimit && static_cast<int>(rows.size()) < limit; ++next) {
        // Budżet czasowy chroni główny wątek gry; wynik częściowy wznawia się przez next_cursor.
        if (iterated > 0 && (scanned > 0 || (iterated & 63) == 0) &&
            std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(budgetMs)) {
            budgetExhausted = true;
            break;
        }
        ++iterated;
        zCVob* vob = vobs[next];
        if (!vob) continue;
        if (!classContains.empty() && className(vob).find(classContains) == std::string::npos) continue;
        ++scanned;
        const auto facts = collectVisualFacts(vob, nullptr);
        const auto findings = devbridge::visual::analyzeVisual(facts);
        bool warning = false, codeMatch = findingCode.empty();
        for (const auto& finding : findings) {
            if (finding.severity == devbridge::visual::Severity::Warning) warning = true;
            if (finding.code == findingCode) codeMatch = true;
            ++codeCounts[finding.code];
        }
        if (!codeMatch || (findingCode.empty() && onlyWarnings && !warning)) continue;
        if (static_cast<int>(rows.size()) < limit)
            rows.push_back(json{{"vob_id", vobHandle(vob)}, {"name", vobNameUtf8(vob)}, {"class", className(vob)},
                                 {"visual_name", facts.visualName}, {"findings", visualFindingsJson(findings)}});
    }
    json counts = json::object();
    for (const auto& entry : codeCounts) counts[entry.first] = entry.second;
    const bool partial = next < total;
    return json{{"ok", true}, {"mode", "scan"}, {"vobs_total", total}, {"scanned", scanned},
                {"finding_counts", counts}, {"returned", rows.size()}, {"vobs", rows},
                {"partial", partial}, {"budget_exhausted", budgetExhausted},
                {"next_cursor", partial ? json(next) : json(nullptr)},
                {"elapsed_ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count()},
                {"verified_in_game", false}};
}
