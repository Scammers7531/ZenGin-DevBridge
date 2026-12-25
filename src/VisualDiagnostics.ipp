// Projection and static-geometry rays describe candidates for visibility only.
// They cannot establish that the renderer actually displayed the object.
json visualCameraObservation(zCVob* vob, zCWorld* world, bool traceOcclusion, bool projectBounds = false) {
    zCCamera* camera = ogame ? ogame->GetCamera() : nullptr;
    if (!camera || !vob || !world) return {{"available", false}, {"reason", "camera_or_world_unavailable"}};
    const zVEC3 position = vobPosition(vob);
    const zVEC3 view = camera->camMatrix * position;
    const bool finite = std::isfinite(view.n[0]) && std::isfinite(view.n[1]) && std::isfinite(view.n[2]);
    const zMAT4 inverse = camera->GetTransform(zCAM_TRAFO_VIEW_INV);
    const zVEC3 origin = inverse.GetTranslation();
    json result = {{"available", finite}, {"camera_position", vec(origin)},
        {"camera_forward", vec(inverse.GetAtVector())}, {"distance", distanceBetween(origin, position)},
        {"view_position", finite ? vec(view) : json(nullptr)},
        {"in_front", finite ? json(view.n[2] > 0.0f) : json(nullptr)},
        {"center_in_viewport", nullptr}, {"screen", nullptr}, {"bounds_projection", nullptr}, {"static_occlusion", nullptr},
        {"actually_visible", nullptr}, {"last_time_drawn_raw", vob->lastTimeDrawn}};
    if (!finite) return result;
    if (view.n[2] > 0.0f && camera->vpData.xdim > 0 && camera->vpData.ydim > 0) {
        float x = 0.0f, y = 0.0f;
        camera->Project(&view, x, y);
        if (std::isfinite(x) && std::isfinite(y)) {
            const auto& vp = camera->vpData;
            result["screen"] = {x, y};
            result["center_in_viewport"] = x >= vp.xminFloat && x <= vp.xmaxFloat &&
                y >= vp.yminFloat && y <= vp.ymaxFloat;
        }
    } else if (view.n[2] <= 0.0f) result["center_in_viewport"] = false;
    if (projectBounds && camera->vpData.xdim > 0 && camera->vpData.ydim > 0) {
        int front = 0, inside = 0, projected = 0;
        const auto& vp = camera->vpData;
        for (int i = 0; i < 8; ++i) {
            const zVEC3 corner((i & 1) ? vob->bbox3D.maxs.n[0] : vob->bbox3D.mins.n[0],
                (i & 2) ? vob->bbox3D.maxs.n[1] : vob->bbox3D.mins.n[1],
                (i & 4) ? vob->bbox3D.maxs.n[2] : vob->bbox3D.mins.n[2]);
            const zVEC3 cv = camera->camMatrix * corner;
            if (!std::isfinite(cv.n[0]) || !std::isfinite(cv.n[1]) || !std::isfinite(cv.n[2]) || cv.n[2] <= 0.0f) continue;
            ++front;
            float x = 0.0f, y = 0.0f;
            camera->Project(&cv, x, y);
            if (!std::isfinite(x) || !std::isfinite(y)) continue;
            ++projected;
            if (x >= vp.xminFloat && x <= vp.xmaxFloat && y >= vp.yminFloat && y <= vp.ymaxFloat) ++inside;
        }
        result["bounds_projection"] = {{"corners_in_front", front}, {"corners_projected", projected},
            {"corners_in_viewport", inside}, {"scope", "corner_samples_only"}};
    }
    if (traceOcclusion) {
        const zVEC3 direction = position - origin;
        if (distanceBetween(origin, position) > 1.0f) {
            const int flags = zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED | zTRACERAY_VOB_IGNORE;
            result["static_occlusion"] = world->TraceRayNearestHit(origin, direction, vob, flags) != 0;
        }
    }
    return result;
}

void appendVisualMaterials(zCProgMeshProto* mesh, json& items, int& count, int& withoutTexture, int& budget) {
    if (!mesh || !mesh->subMeshList) return;
    const int subMeshes = std::clamp(mesh->numSubMeshes, 0, budget);
    budget -= subMeshes;
    for (int i = 0; i < subMeshes; ++i) {
        zCMaterial* material = mesh->subMeshList[i].material;
        if (!material) continue;
        ++count;
        zCTexture* texture = material->texture;
        if (!texture) ++withoutTexture;
        if (items.size() < 16)
            items.push_back({{"name", transcode(material->GetObjectName().ToChar(), 1250, CP_UTF8)},
                {"texture", texture ? json(transcode(texture->GetObjectName().ToChar(), 1250, CP_UTF8)) : json(nullptr)},
                {"alpha_blend_raw", static_cast<int>(material->rndAlphaBlendFunc)},
                {"animated_texture", material->texAniMap != 0}, {"color_raw", material->color.dword}});
    }
}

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
    if (facts.visualClass == "zCParticleFX" && details) {
        const auto* pfx = static_cast<zCParticleFX*>(visual);
        facts.effectKind = "particle";
        facts.effectName = facts.visualName;
        (*details)["effect"] = {{"kind", "particle"}, {"name", facts.visualName}, {"dead", pfx->dead != 0},
            {"one_shot", pfx->isOneShotFX != 0}, {"time_scale", pfx->timeScale},
            {"connected_vob_present", pfx->connectedVob != nullptr}};
    }
    if ((vobClass == "oCVisualFX" || vobClass == "oCVisFX_MultiTarget") && details) {
        const auto* fx = static_cast<oCVisualFX*>(vob);
        (*details)["effect"] = {{"kind", "visual_fx"}, {"name", transcode(fx->fxName.ToChar(), 1250, CP_UTF8)},
            {"state_raw", static_cast<int>(fx->fxState)}, {"deleted", fx->isDeleted != 0},
            {"origin_present", fx->origin != nullptr}, {"target_present", fx->target != nullptr}};
    }
    if (facts.visualClass == "zCModel") {
        zCModel* model = static_cast<zCModel*>(visual);
        facts.isModel = true;
        facts.activeAnimations = std::clamp(model->numActiveAnis, 0, static_cast<int>(zMDL_MAX_ANIS_PARALLEL));
        facts.meshLibraries = std::max(0, model->meshLibList.numInArray);
        facts.modelPrototypes = std::max(0, model->modelProtoList.numInArray);
        if (details) {
            json animations = json::array(), animationDetails = json::array(), prototypes = json::array();
            json nodes = json::array(), libraries = json::array();
            for (int i = 0; i < facts.activeAnimations && animations.size() < 8; ++i) {
                zCModelAniActive* active = model->aniChannels[i];
                if (active && active->protoAni) {
                    animations.push_back(transcode(active->protoAni->aniName.ToChar(), 1250, CP_UTF8));
                    const zCModelAni* ani = active->protoAni;
                    animationDetails.push_back({{"name", animations.back()}, {"id", ani->aniID},
                        {"layer", ani->layer}, {"frame", active->actFrame}, {"frame_count", ani->numFrames},
                        {"fps", ani->fpsRate}, {"direction_raw", active->advanceDir},
                        {"fading_out", active->isFadingOut != 0},
                        {"static_cycle_flag", ani->aniFlags.flagStaticCycle != 0}});
                }
            }
            for (int i = 0; i < std::min(facts.modelPrototypes, 64) && prototypes.size() < 8; ++i) {
                zCModelPrototype* proto = model->modelProtoList[i];
                if (proto) prototypes.push_back(transcode(proto->modelProtoName.ToChar(), 1250, CP_UTF8));
            }
            for (int i = 0; i < std::min(model->nodeList.numInArray, 16); ++i) {
                zCModelNodeInst* node = model->nodeList[i];
                if (node && node->protoNode)
                    nodes.push_back(transcode(node->protoNode->nodeName.ToChar(), 1250, CP_UTF8));
            }
            for (int i = 0; i < std::min(model->meshLibList.numInArray, 8); ++i) {
                const auto* entry = model->meshLibList[i];
                if (entry && entry->meshLib)
                    libraries.push_back(transcode(entry->meshLib->GetObjectName().ToChar(), 1250, CP_UTF8));
            }
            (*details)["model"] = json{{"active_animation_count", facts.activeAnimations},
                                        {"active_animations", animations}, {"animation_details", animationDetails},
                                        {"node_count", model->nodeList.numInArray},
                                        {"attachment_count", model->attachedVobList.numInArray},
                                        {"nodes", nodes}, {"mesh_libraries", libraries},
                                        {"mesh_library_count", facts.meshLibraries},
                                        {"prototype_count", facts.modelPrototypes},
                                        {"prototypes", prototypes}};
        }
    }
    if (details && (facts.visualClass == "zCProgMeshProto" || facts.visualClass == "zCMeshSoftSkin" || facts.isModel)) {
        int count = 0, withoutTexture = 0, budget = 256;
        json items = json::array();
        if (facts.isModel) {
            auto* model = static_cast<zCModel*>(visual);
            for (int i = 0; i < std::min(model->meshSoftSkinList.numInArray, 8) && budget > 0; ++i)
                appendVisualMaterials(model->meshSoftSkinList[i], items, count, withoutTexture, budget);
        } else appendVisualMaterials(static_cast<zCProgMeshProto*>(visual), items, count, withoutTexture, budget);
        if (budget < 256) facts.materialCount = count;
        facts.materialsWithoutTexture = withoutTexture;
        (*details)["materials"] = {{"count", count}, {"without_texture", withoutTexture}, {"items", items},
            {"items_truncated", count > static_cast<int>(items.size())}, {"submesh_budget_exhausted", budget == 0}};
    }
    return facts;
}

json visualMonitorSignature(zCVob* vob, zCWorld* world) {
    RuntimePerfScope timing(RuntimePerfMetric::VisualDiagnostics);
    json details = json::object();
    const auto facts = collectVisualFacts(vob, &details);
    json names = json::array();
    if (details["model"].is_object() && details["model"].contains("active_animations"))
        names = details["model"]["active_animations"];
    const json camera = visualCameraObservation(vob, world, false);
    return {{"visual_name", facts.visualName}, {"visual_class", facts.visualClass},
        {"animations", names}, {"effect", details["effect"]},
        {"center_in_viewport", camera.value("center_in_viewport", json(nullptr))},
        {"actually_visible", nullptr}};
}

json visualFindingsJson(const std::vector<devbridge::visual::Finding>& findings) {
    json rows = json::array();
    for (const auto& finding : findings)
        rows.push_back(json{{"code", finding.code}, {"severity", devbridge::visual::toString(finding.severity)},
                             {"message", finding.message}});
    return rows;
}

json visualAnimationLookup(zCVob* vob, const json& request) {
    if (!request.contains("animation_name")) return nullptr;
    if (!request["animation_name"].is_string()) fail("invalid_request", "animation_name must be a string");
    const std::string name = request["animation_name"].get<std::string>();
    if (name.empty() || name.size() > 96) fail("invalid_request", "animation_name must contain 1..96 bytes");
    if (!vob->visual || !vob->visual->_GetClassDef() ||
        transcode(vob->visual->_GetClassDef()->className.ToChar(), 1250, CP_UTF8) != "zCModel")
        return {{"available", nullptr}, {"reason", "not_model"}};
    auto* model = static_cast<zCModel*>(vob->visual);
    int examined = 0;
    bool complete = model->modelProtoList.numInArray <= 64;
    for (int i = 0; i < std::min(model->modelProtoList.numInArray, 64); ++i) {
        zCModelPrototype* proto = model->modelProtoList[i];
        if (!proto) { complete = false; continue; }
        const int count = proto->protoAnis.numInArray;
        if (count < 0 || count > 4096 - examined) complete = false;
        for (int j = 0; j < count && examined < 4096; ++j, ++examined) {
            zCModelAni* ani = proto->protoAnis[j];
            if (ani && _stricmp(transcode(ani->aniName.ToChar(), 1250, CP_UTF8).c_str(), name.c_str()) == 0)
                return {{"available", true}, {"examined", examined + 1}, {"scope", "loaded_prototypes"}};
        }
    }
    return {{"available", complete ? json(false) : json(nullptr)}, {"examined", examined},
            {"scope", "loaded_prototypes"}, {"complete", complete}};
}

json visualExpectation(const json& request, const devbridge::visual::VisualFacts& facts,
                       const json& details, const json& camera) {
    json results = json::array();
    for (const char* key : {"expected_visual", "expected_animation", "expected_effect"}) {
        if (!request.contains(key)) continue;
        if (!request[key].is_string()) fail("invalid_request", "expected names must be strings");
        const std::string expected = request[key].get<std::string>();
        if (expected.empty() || expected.size() > 96) fail("invalid_request", "expected name must contain 1..96 bytes");
        bool available = true, match = false;
        if (std::string(key) == "expected_visual") {
            available = facts.hasVisual;
            match = _stricmp(facts.visualName.c_str(), expected.c_str()) == 0;
        } else if (std::string(key) == "expected_animation") {
            available = facts.isModel && details["model"].is_object();
            if (available)
                for (const auto& name : details["model"]["active_animations"])
                    if (_stricmp(name.get_ref<const std::string&>().c_str(), expected.c_str()) == 0) match = true;
        } else {
            available = details["effect"].is_object() && details["effect"].contains("name");
            if (available) match = _stricmp(details["effect"]["name"].get<std::string>().c_str(), expected.c_str()) == 0;
        }
        results.push_back({{"expectation", key}, {"expected", expected},
            {"status", !available ? "insufficient_data" : match ? "confirmed_match" : "potential_issue"},
            {"evidence", "current_engine_snapshot"}});
    }
    if (request.contains("expected_center_in_viewport")) {
        if (!request["expected_center_in_viewport"].is_boolean())
            fail("invalid_request", "expected_center_in_viewport must be a boolean");
        const json actual = camera.value("center_in_viewport", json(nullptr));
        results.push_back({{"expectation", "expected_center_in_viewport"}, {"actual", actual},
            {"status", actual.is_null() ? "insufficient_data" :
                actual == request["expected_center_in_viewport"] ? "confirmed_match" : "potential_issue"},
            {"evidence", "projected_center_only"}});
    }
    return results;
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
        if (request.contains("trace_occlusion") && !request["trace_occlusion"].is_boolean())
            fail("invalid_request", "trace_occlusion must be a boolean");
        json details = json::object();
        const auto facts = collectVisualFacts(target, &details);
        const json camera = visualCameraObservation(target, world, request.value("trace_occlusion", false), true);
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
                    {"animation_lookup", visualAnimationLookup(target, request)},
                    {"camera_observation", camera},
                    {"expectations", visualExpectation(request, facts, details, camera)},
                    {"world_matrix", matrixJson(target->trafoObjToWorld)},
                    {"bounds", {{"min", vec(target->bbox3D.mins)}, {"max", vec(target->bbox3D.maxs)}}},
                    {"camera_distance", camera.value("distance", json(nullptr))},
                    {"findings", visualFindingsJson(devbridge::visual::analyzeVisual(facts))},
                    {"verified_in_game", false}};
    }
    const int limit = boundedRequestInt(request, "limit", 50, 1, 200);
    const int scanLimit = boundedRequestInt(request, "max_scanned", 5000, 1, 20000);
    const int budgetMs = boundedRequestInt(request, "budget_ms", 10, 1, 50);
    const std::string classContains = request.value("class_contains", std::string{});
    const std::string findingCode = request.value("finding_code", std::string{});
    const bool onlyWarnings = request.value("only_warnings", true);
    const bool hasCenter = request.contains("center");
    const zVEC3 center = hasCenter ? readVec(request.at("center")) : zVEC3(0, 0, 0);
    const float radius = request.value("radius", 2000.0f);
    if (!std::isfinite(radius) || radius <= 0.0f || radius > 50000.0f)
        fail("invalid_request", "radius must be finite and in (0, 50000]");
    if (classContains.size() > 64 || findingCode.size() > 64) fail("invalid_request", "filter text is too long");
    zCArray<zCVob*> vobs;
    if (!zCVob::classDef) fail("world_not_ready", "VOb class is unavailable");
    // The engine lists all objects in one call that cannot be interrupted. budget_ms covers the
    // examination below; the time of the call is reported separately.
    const auto enumerationStarted = std::chrono::steady_clock::now();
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
    const double enumerationMs = std::chrono::duration<double, std::milli>(started - enumerationStarted).count();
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
        if (hasCenter && distanceBetween(center, vobPosition(vob)) > radius) continue;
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
                {"enumeration_ms", enumerationMs},
                {"elapsed_ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count()},
                {"verified_in_game", false}};
}
