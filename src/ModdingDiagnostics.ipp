// v1.1.0: reads that mod authors need and the matching test preparation for other characters.
// Reads never unpack an inventory and never run a script. The only exception is the evaluation of
// dialogue conditions, which has a permission of its own (allow_script_conditions).

json gameTimeJson() {
    oCWorldTimer* timer = ogame ? ogame->GetWorldTimer() : nullptr;
    if (!timer) return nullptr;
    int hour = 0, minute = 0;
    timer->GetTime(hour, minute);
    return {{"day", timer->GetDay()}, {"hour", hour}, {"minute", minute}, {"night", timer->IsNight() != 0}};
}

zCSkyControler_Outdoor* outdoorSky(zCWorld* world) {
    zCSkyControler* sky = world ? world->GetActiveSkyControler() : nullptr;
    if (!sky) return nullptr;
    for (zCClassDef* definition = sky->_GetClassDef(); definition; definition = definition->baseClassDef)
        if (definition == zCSkyControler_Outdoor::classDef) return static_cast<zCSkyControler_Outdoor*>(sky);
    return nullptr;
}

json weatherJson(zCWorld* world) {
    zCSkyControler_Outdoor* sky = outdoorSky(world);
    if (!sky) return {{"available", false}, {"reason", "the world has no outdoor sky"}};
    const float weight = sky->rainFX.outdoorRainFXWeight;
    const bool wet = std::isfinite(weight) && weight > 0.0f;
    const bool snow = sky->GetWeatherType() == zTWEATHER_SNOW;
    return {{"available", true}, {"state", !wet ? "clear" : snow ? "snow" : "rain"}, {"intensity", wet ? weight : 0.0f},
        {"precipitation_type", snow ? "snow" : "rain"}, {"precipitation_blocked", sky->m_bDontRain != 0},
        {"effects_enabled", zCSkyControler::s_skyEffectsEnabled != 0}};
}

const char* attitudeName(int attitude) {
    static const char* names[] = {"hostile", "angry", "neutral", "friendly"};
    return attitude >= 0 && attitude < 4 ? names[attitude] : "unknown";
}

int attitudeFromName(const std::string& name) {
    for (int i = 0; i < 4; ++i) if (name == attitudeName(i)) return i;
    return -1;
}

json npcAttitudeJson(oCNpc* npc, oCNpc* player) {
    if (!player || npc == player) return nullptr;
    oCGuilds* guilds = ogame ? ogame->GetGuilds() : nullptr;
    const int own = npc->GetTrueGuild(), other = player->GetTrueGuild();
    json guildAttitude = nullptr;
    if (guilds && own >= 0 && other >= 0 && own < guilds->size && other < guilds->size)
        guildAttitude = attitudeName(guilds->GetAttitude(own, other));
    return {{"towards_player", attitudeName(npc->GetAttitude(player))},
        {"permanent", attitudeName(npc->GetPermAttitude(player))},
        {"temporary", attitudeName(npc->tmp_attitude)}, {"guild_towards_player", guildAttitude},
        {"knows_player", npc->KnowsPlayer(player) != 0}};
}

// Names of the script constants AIV_*, so that a value can be read without the mod's sources.
const std::array<std::string, 100>& aivarNames() {
    static std::array<std::string, 100> names;
    static int cachedSymbols = -1;
    const int total = parser ? parser->symtab.GetNumInList() : 0;
    if (total == cachedSymbols) return names;
    names = {};
    cachedSymbols = total;
    for (int i = 0; i < total; ++i) {
        zCPar_Symbol* symbol = parser->GetSymbol(i);
        if (!symbol || symbol->type != zPAR_TYPE_INT || !(symbol->flags & zPAR_FLAG_CONST) || symbol->ele != 1) continue;
        const char* name = symbol->name.ToChar();
        if (!name || _strnicmp(name, "AIV_", 4) != 0) continue;
        int value = -1;
        symbol->GetValue(value, 0);
        if (value >= 0 && value < 100 && names[static_cast<std::size_t>(value)].empty())
            names[static_cast<std::size_t>(value)] = transcode(name, 1250, CP_UTF8);
    }
    return names;
}

json npcDetailsJson(oCNpc* npc, oCNpc* player) {
    json attributes = json::object();
    for (int id = 0; id < NPC_ATR_MAX; ++id) attributes[attributeName(id)] = npc->GetAttribute(id);
    json aivars = json::array();
    const auto& names = aivarNames();
    for (int i = 0; i < 100; ++i) {
        const std::string& name = names[static_cast<std::size_t>(i)];
        if (npc->aiscriptvars[i] == 0 && name.empty()) continue;
        aivars.push_back({{"index", i}, {"name", name.empty() ? json(nullptr) : json(name)}, {"value", npc->aiscriptvars[i]}});
    }
    return {{"attributes", std::move(attributes)}, {"protection", damageTable(npc->protection)},
        {"natural_damage", damageTable(npc->damage)}, {"level", npc->level},
        {"experience_points", npc->experience_points}, {"learn_points", npc->learn_points},
        {"talents", talentsJson(npc)}, {"aivars", std::move(aivars)}, {"attitude", npcAttitudeJson(npc, player)},
        {"voice", npc->voice}, {"npc_type", npc->npcType}, {"no_focus", npc->noFocus != 0},
        {"senses", npc->senses}, {"senses_range", npc->senses_range},
        {"spawn_point", transcode(npc->spawnPoint.ToChar(), 1250, CP_UTF8)}};
}

// Both representations of an inventory: objects, and the text a save stores for the rest.
json npcFullInventoryJson(oCNpc* npc, int limit) {
    json rows = json::array();
    int total = 0;
    zCListSort<oCItem>* node = &npc->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        if (!node->data) continue;
        if (++total > limit) continue;
        json row = itemRow(node->data, npc);
        row["packed"] = false;
        rows.push_back(std::move(row));
    }
    const int packed = std::max(0, npc->inventory2.GetNumItemsInPackString());
    for (int slot = 0; slot < std::min(packed, 1024); ++slot) {
        if (++total > limit) continue;
        zSTRING name;
        const int amount = npc->inventory2.GetPackedItemBySlot(slot, name);
        rows.push_back({{"instance", transcode(name.ToChar(), 1250, CP_UTF8)}, {"amount", amount}, {"packed", true}, {"equipped", false}});
    }
    return {{"items", std::move(rows)}, {"total", total}, {"truncated", total > limit}};
}

json npcRoutineJson(oCNpc* npc) {
    json rows = json::array();
    bool truncated = false;
    int scanned = 0;
    for (zCListSort<oCRtnEntry>* node = rtnMan ? rtnMan->rtnList.next : nullptr; node; node = node->next) {
        if (++scanned > 50000 || rows.size() >= 64) { truncated = true; break; }
        oCRtnEntry* entry = node->data;
        if (!entry || entry->npc != npc) continue;
        rows.push_back({{"from", {{"hour", entry->hour1}, {"minute", entry->min1}}},
            {"to", {{"hour", entry->hour2}, {"minute", entry->min2}}},
            {"function", daedalusSymbolName(entry->f_script)}, {"waypoint", transcode(entry->wpname.ToChar(), 1250, CP_UTF8)},
            {"overlay", entry->overlay != 0}, {"current", entry == npc->state.rtnNow}});
    }
    return {{"name", transcode(npc->state.GetRoutineName().ToChar(), 1250, CP_UTF8)}, {"function", daedalusSymbolName(npc->daily_routine)},
        {"entries", std::move(rows)}, {"truncated", truncated}};
}

void requireScriptConditions() {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowScriptConditions)
        fail("capability_disabled", "evaluating dialogue conditions runs scripts of the mod and needs allow_script_conditions");
}

// Runs the condition functions the way the engine does before it shows the choices of a talk.
// A condition may have side effects, which is why the permission is separate.
void evaluateDialogueConditions(oCNpc* npc, oCNpc* player, json& infos) {
    requireScriptConditions();
    if (!parser || !player || npc == player) fail("player_unavailable", "dialogue conditions need a character other than the player");
    if (dialogueIsActive(activeInformationManager())) fail("operation_busy", "a dialogue is active");
    oCInfoManager* manager = ogame ? ogame->GetInfoManager() : nullptr;
    if (!manager || !infos.value("available", false)) return;
    const zSTRING selfName("SELF"), otherName("OTHER");
    zCPar_Symbol* self = parser->GetSymbol(selfName);
    zCPar_Symbol* other = parser->GetSymbol(otherName);
    if (!self || !other) fail("configured_symbol_missing", "the scripts define neither SELF nor OTHER");
    void* const oldSelf = self->GetInstanceAdr();
    void* const oldOther = other->GetInstanceAdr();
    parser->SetInstance(selfName, npc);
    parser->SetInstance(otherName, player);
    int offered = 0;
    std::unordered_map<int, oCInfo*> known;
    int scanned = 0;
    for (zCListSort<oCInfo>* node = manager->infoList.next; node && scanned < 20000; node = node->next, ++scanned)
        if (node->data) known.emplace(node->data->instance, node->data);
    for (json& row : infos["infos"]) {
        const auto entry = known.find(row.value("instance_id", -1));
        oCInfo* info = entry == known.end() ? nullptr : entry->second;
        if (!info) { row["condition_result"] = nullptr; continue; }
        const bool condition = info->pd.conditions <= 0 || info->InfoConditions() != 0;
        const bool available = condition && (!info->told || info->pd.permanent);
        row["condition_result"] = condition;
        row["offered_now"] = available;
        if (available) ++offered;
    }
    parser->SetInstance(selfName, oldSelf);
    parser->SetInstance(otherName, oldOther);
    infos["conditions_evaluated"] = true;
    infos["offered_now"] = offered;
    appendRuntimeEvent("script.dialogue_conditions_evaluated", {{"npc", vobNameUtf8(npc)}, {"infos", infos["infos"].size()}, {"offered_now", offered}});
}

// ---------------------------------------------------------------------------------------------
// Game options, read from the values the engine holds in memory

json gameOptionsResponse(const json& request) {
    const std::string file = request.value("file", std::string("gothic"));
    if (file != "gothic" && file != "mod") fail("invalid_request", "file must be gothic or mod");
    zCOption* options = file == "gothic" ? zoptions : zgameoptions;
    if (!options) return {{"ok", true}, {"available", false}, {"file", file}, {"reason", "the option table is unavailable"}};
    if (!request.contains("section")) {
        json sections = json::array();
        for (int i = 0; i < std::clamp(options->sectionList.numInArray, 0, 256); ++i)
            if (options->sectionList.parray[i]) sections.push_back(transcode(options->sectionList.parray[i]->secName.ToChar(), 1250, CP_UTF8));
        return {{"ok", true}, {"available", true}, {"file", file}, {"sections", std::move(sections)}};
    }
    if (!request["section"].is_string()) fail("invalid_request", "section must be a string");
    const std::string wanted = request["section"].get<std::string>();
    if (wanted.empty() || wanted.size() > 64) fail("invalid_request", "section must contain 1..64 characters");
    std::vector<std::string> keys;
    if (request.contains("keys")) {
        if (!request["keys"].is_array() || request["keys"].empty() || request["keys"].size() > 64)
            fail("invalid_request", "keys must contain 1..64 names");
        for (const auto& key : request["keys"]) {
            if (!key.is_string() || key.get<std::string>().empty() || key.get<std::string>().size() > 64)
                fail("invalid_request", "every key must be a name of at most 64 characters");
            keys.push_back(key.get<std::string>());
        }
    }
    zCOptionSection* section = nullptr;
    for (int i = 0; i < std::clamp(options->sectionList.numInArray, 0, 256) && !section; ++i)
        if (options->sectionList.parray[i] && _stricmp(options->sectionList.parray[i]->secName.ToChar(), wanted.c_str()) == 0)
            section = options->sectionList.parray[i];
    if (!section) fail("option_section_not_found", "the option file has no such section");
    json values = json::object();
    json missing = json::array();
    const auto read = [&](const std::string* filter) {
        bool found = false;
        for (int i = 0; i < std::clamp(section->entryList.numInArray, 0, 512); ++i) {
            zCOptionEntry* entry = section->entryList.parray[i];
            // Blank lines and comments are kept as entries without a name; PowerShell cannot read an empty JSON key.
            if (!entry || !*entry->varName.ToChar() || (filter && _stricmp(entry->varName.ToChar(), filter->c_str()) != 0)) continue;
            found = true;
            // The first entry counts; PowerShell cannot read two keys that differ only in case either.
            const std::string name = transcode(entry->varName.ToChar(), 1250, CP_UTF8);
            bool repeated = false;
            for (const auto& item : values.items()) if (_stricmp(item.key().c_str(), name.c_str()) == 0) repeated = true;
            if (!repeated) values[name] = transcode(entry->varValue.ToChar(), 1250, CP_UTF8);
        }
        return found;
    };
    if (keys.empty()) read(nullptr);
    else for (const std::string& key : keys) if (!read(&key)) missing.push_back(key);
    return {{"ok", true}, {"available", true}, {"file", file}, {"section", transcode(section->secName.ToChar(), 1250, CP_UTF8)},
        {"values", std::move(values)}, {"missing_keys", std::move(missing)}};
}

// ---------------------------------------------------------------------------------------------
// Hero details

json playerInterfaceState(oCNpc* player) {
    oCSpell* transformation = activeTransformation(player);
    float swim = 0.0f, dive = 0.0f, left = 0.0f;
    player->GetSwimDiveTime(swim, dive, left);
    const auto milliseconds = [](float value) { return std::isfinite(value) && value >= 0.0f ? json(value) : json(nullptr); };
    const ContainerView window = activeContainer(player);
    return {{"transformation", {{"active", transformation != nullptr},
                {"spell_id", transformation ? json(transformation->GetSpellID()) : json(nullptr)}}},
        {"walk_mode", walkModeName(player->human_ai ? player->human_ai->walkmode : -1)},
        {"sneaking", heroIsSneaking(player)},
        {"breath", {{"maximum_ms", milliseconds(dive)}, {"left_ms", milliseconds(left)}, {"unlimited", dive < 0.0f}}},
        {"open_window", window.container ? json(window.kind) : json(nullptr)},
        {"document_open", !openDocuments().empty()}, {"control_available", playerControlAvailable(player)}};
}

// ---------------------------------------------------------------------------------------------
// Test preparation for another character

oCNpc* testSetupSubject(const json& request, zCWorld* world, oCNpc* player) {
    if (!request.contains("vob_id")) return player;
    zCVob* vob = requireVobHandle(request, world);
    if (!classIsOrDerives(vob, oCNpc::classDef)) fail("invalid_target", "vob_id does not identify a character");
    return static_cast<oCNpc*>(vob);
}

oCNpc* testSetupUndoSubject(const json& undo, oCNpc* player) {
    if (!undo.contains("vob_id")) return player;
    zCVob* vob = resolveTrackedVobHandle(undo["vob_id"].get<std::string>(), currentWorld());
    return vob && classIsOrDerives(vob, oCNpc::classDef) ? static_cast<oCNpc*>(vob) : nullptr;
}

int chestItemAmount(oCMobContainer* chest, const std::string& instance) {
    int amount = 0;
    zCListSort<oCItem>* node = &chest->containList;
    for (int count = 0; node && count < 4096; ++count, node = node->next)
        if (node->data && _stricmp(node->data->GetInstanceName().ToChar(), instance.c_str()) == 0)
            amount += std::max(1, node->data->amount);
    return amount;
}

oCMobContainer* testSetupChest(const json& holder) {
    if (!holder.contains("vob_id") || !holder["vob_id"].is_string()) return nullptr;
    zCVob* vob = resolveTrackedVobHandle(holder["vob_id"].get<std::string>(), currentWorld());
    return vob && classIsOrDerives(vob, oCMobContainer::classDef) ? static_cast<oCMobContainer*>(vob) : nullptr;
}

// Prepares a chest without opening it: the engine creates the contents as it does when it loads a world.
void testSetupFillChest(const json& request, oCMobContainer* chest, json& record) {
    if (chest->items && chest->items->IsOpen()) fail("operation_busy", "close the chest before changing its contents");
    const std::string instance = request.value("instance", std::string{});
    testSetupItemSymbol(instance);
    const int amount = boundedRequestInt(request, "amount", 1, 1, 1000);
    const int before = chestItemAmount(chest, instance);
    const std::string contents = instance + ":" + std::to_string(amount);
    chest->CreateContents(zSTRING(contents.c_str()));
    const int after = chestItemAmount(chest, instance);
    record["vob_id"] = request["vob_id"];
    record["instance"] = instance;
    record["target"] = "chest";
    record["amount_requested"] = amount;
    record["amount_before"] = before;
    record["amount_after"] = after;
    record["confirmed"] = after - before == amount;
    if (after > before) record["undo"] = {{"kind", "chest_item"}, {"instance", instance}, {"amount", after - before},
        {"expected_current", after}, {"vob_id", request["vob_id"]}};
}

bool testSetupEmptyChest(const json& undo) {
    oCMobContainer* chest = testSetupChest(undo);
    if (!chest || (chest->items && chest->items->IsOpen())) return false;
    const std::string instance = undo.at("instance").get<std::string>();
    int left = undo.at("amount").get<int>();
    if (chestItemAmount(chest, instance) != undo.at("expected_current").get<int>()) return false;
    for (int guard = 0; left > 0 && guard < 1000; ++guard) {
        oCItem* item = nullptr;
        zCListSort<oCItem>* node = &chest->containList;
        for (int count = 0; node && count < 4096 && !item; ++count, node = node->next)
            if (node->data && _stricmp(node->data->GetInstanceName().ToChar(), instance.c_str()) == 0) item = node->data;
        if (!item) break;
        const int part = std::min(left, std::max(1, item->amount));
        oCItem* taken = chest->Remove(item, part);
        if (!taken) break;
        taken->Release();
        left -= part;
    }
    return chestItemAmount(chest, instance) == undo.at("expected_current").get<int>() - undo.at("amount").get<int>();
}

void testSetupAttitude(const json& request, oCNpc* npc, oCNpc* player, json& record) {
    if (npc == player) fail("invalid_target", "set_attitude requires the vob_id of another character");
    const int attitude = attitudeFromName(request.value("attitude", std::string{}));
    if (attitude < 0) fail("invalid_request", "attitude must be hostile, angry, neutral, or friendly");
    const int before = npc->attitude, temporaryBefore = npc->tmp_attitude;
    npc->SetAttitude(attitude);
    npc->SetTmpAttitude(attitude);
    record["attitude"] = attitudeName(attitude);
    record["before"] = {{"permanent", attitudeName(before)}, {"temporary", attitudeName(temporaryBefore)}};
    record["after"] = npcAttitudeJson(npc, player);
    record["confirmed"] = npc->GetAttitude(player) == attitude;
    record["note"] = "scripts of the character may change its attitude again";
    record["undo"] = {{"kind", "attitude"}, {"attitude", before}, {"temporary", temporaryBefore}};
}

void testSetupRemoveNpc(const json& request, oCNpc* npc, oCNpc* player, json& record) {
    if (npc == player) fail("invalid_target", "the hero cannot be removed");
    if (!request.value("confirm_remove", false))
        fail("confirmation_required", "remove_npc requires confirm_remove:true; reload the test world to undo");
    if (dialogueIsActive(activeInformationManager())) fail("operation_busy", "end the dialogue before removing a character");
    if (activeContainer(player).container) fail("operation_busy", "close the open window before removing a character");
    oCSpawnManager* manager = ogame->GetSpawnManager();
    if (!manager) fail("spawn_unavailable", "spawn manager is unavailable");
    record["instance"] = transcode(npc->GetInstanceName().ToChar(), 1250, CP_UTF8);
    // The hero must not keep a pointer to an object the engine is about to free.
    if (player->GetFocusVob() == npc) player->SetFocusVob(nullptr);
    if (player->enemy == npc) player->SetEnemy(nullptr);
    const std::string handle = request["vob_id"].get<std::string>();
    manager->DeleteNpc(npc);
    record["confirmed"] = resolveTrackedVobHandle(handle, currentWorld()) == nullptr;
    record["note"] = "reload the test world to undo";
}

void testSetupWeather(const json& request, zCWorld* world, json& record) {
    zCSkyControler_Outdoor* sky = outdoorSky(world);
    if (!sky) fail("weather_unavailable", "the world has no outdoor sky");
    const std::string wanted = request.value("weather", std::string{});
    if (wanted != "rain" && wanted != "clear") fail("invalid_request", "weather must be rain or clear");
    if (wanted == "rain" && sky->m_bDontRain) fail("weather_unavailable", "the scripts of this world forbid rain");
    if (!zCSkyControler::s_skyEffectsEnabled)
        fail("weather_unavailable", "weather effects are off in the game options (skyEffects=0 in Gothic.ini)");
    record["before"] = weatherJson(world);
    record["undo"] = {{"kind", "weather"}, {"start", sky->rainFX.timeStartRain}, {"stop", sky->rainFX.timeStopRain}};
    // The engine computes the intensity from this part of the day: full after a fifth of the interval.
    if (wanted == "rain") {
        sky->rainFX.timeStartRain = sky->masterTime - 0.05f;
        sky->rainFX.timeStopRain = sky->masterTime + 0.15f;
    } else {
        sky->rainFX.timeStartRain = -1.0f;
        sky->rainFX.timeStopRain = -1.0f;
    }
    record["weather"] = wanted;
    record["confirmed"] = false;
    record["note"] = "the sky changes over the next frames; confirm with game_state.weather";
}
