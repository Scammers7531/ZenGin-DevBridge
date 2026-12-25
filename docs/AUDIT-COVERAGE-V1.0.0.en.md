[🇵🇱 Polski](AUDIT-COVERAGE-V1.0.0.md) | [🇬🇧 English](AUDIT-COVERAGE-V1.0.0.en.md)

# Audit coverage v1.0.0

Base `323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2`. Inventory of all 257 Git paths. The mechanical index locates recognized definitions. Macros, methods and overloads may be missing. It does not imply line coverage or execution. Dependency internals are excluded.

## How to read the 85 entries

L gives the dispatch line in src/Plugin.ipp. Parameters come from api-commands.json. A trailing * marks unconditional catalog requirements only. See A04 for omissions. Access and settings come from capabilities. + means allowed by the active combat filter at L1758, − means operation_busy. Other preconditions still apply. Errors are up to two literal codes extracted from handler paths by native-contract.mjs, including shared branches. No code found does not imply no errors.

H gives v0.8.5 reported OK / effect / rejection from V0.8.5-API-MATRIX.en.md. C2 gives actual v0.9.5 catalog results from regress-c2.log L4–88 with restricted permissions, all 85 schema checks true. Additional observations marked C2 come from L90–120 or the combat and navigation runs. T counts test files mentioning the exact identifier, including lists. The first matching file is shown when present. Handler labels are inferred from the dispatch block, types from the catalog. A question mark denotes unspecified type. It is a search aid only. The last column also specifies an independent acceptance check still needed or worth retaining. A dash means no evidence in that source.

Every row passed the static name, capability and recognized field checks including both API guides. The checks are partial for validation, defaults, result semantics and actual permission enforcement. Only the displayed historical and C2 outcomes have runtime support here. Other positive, negative, boundary, concurrent, state, side effect and permission variants remain unverified without corresponding independent observations. No simulation is counted as a game observation.

| Route | Catalog inputs | Access / flag / combat | Error samples | H | C2 | T | Evidence and boundary check |
|---|---|---|---|---|---|---:|---|
| `audio_diagnostics` L1913 / audioDiagnostics | expected_sound (string), limit (integer) | read / — / + | invalid_request, world_not_ready | OK / — / — | OK | 2 Invoke-DiagnosticsContractTests.ps1 | Active source vs audibility, short sound |
| `camera_get` L2048 / processRequest | — | read / — / + | camera_unavailable, world_not_ready | OK / — / — | OK | 2 Invoke-BackwardCompatibilityTests.ps1 | Matrix during camera switch |
| `camera_restore` L2143 / processRequest | — | control / — / − | — | OK / Restoration reported after camera change / — | OK | 2 Invoke-BackwardCompatibilityTests.ps1 | C2 restore reported, check AI after world change |
| `camera_set` L2075 / processRequest | look_at (array), position* (array), target_vob (string) | control / allow_camera_control / − | camera_unavailable, capability_disabled | OK / Override active flag / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | C2 override, check transform and undo |
| `combat_attack` L1797 / combatActionResponse | target_vob_id (string) | control / allow_combat_control / − | capability_disabled, combat_target_not_focused | — / — / capability_disabled | capability_disabled | 2 Invoke-MockProtocolTests.ps1 | Require contact and HP change beyond controller attack |
| `combat_block` L1797 / combatActionResponse | target_vob_id (string), wait_for_attack (boolean), wait_for_attack_timeout_ms (integer) | control / allow_combat_control / − | capability_disabled, combat_target_not_focused | — / — / capability_disabled | capability_disabled | 3 CombatLifecycleRegressionTests.ps1 | Separate manual block from autonomous parry |
| `combat_cancel` L1803 / combatCancelResponse | combat_id (string) | control / — / + | combat_not_found | OK / — / — | OK | 5 Invoke-ClientRecoveryTests.ps1 | C2 cancellation, check simultaneous completion and keys A08 |
| `combat_dodge` L1797 / combatActionResponse | direction (string/enum), target_vob_id (string), wait_for_attack (boolean), wait_for_attack_timeout_ms (integer) | control / allow_combat_control / − | capability_disabled, combat_target_not_focused | — / — / capability_disabled | capability_disabled | 3 CombatLifecycleRegressionTests.ps1 | Displacement beside wall and key recovery |
| `combat_engage` L1799 / combatEngageResponse | attack_style (string), combo_max_steps (integer), max_attack_attempts (integer), max_duration_seconds (integer), minimum_player_health (integer), no_progress_seconds (integer), required_hits (integer), stop_condition (string/enum), tactics (string/enum), target_vob_id (string), target_vob_ids (array), weapon (string/enum) | control / allow_combat_control / − | capability_disabled, combat_target_unavailable | — / — / capability_disabled | capability_disabled | 8 Invoke-MockProtocolTests.ps1 | C2 target lost 10 HP and 120 fights, interruption separately |
| `combat_state` L1792 / combatStateResponse | target_vob_id (string) | read / — / + | combat_target_unavailable, invalid_request | OK / — / — | OK | 9 Invoke-MockProtocolTests.ps1 | Compare with HP including lost target |
| `combat_status` L1801 / combatStatusResponse | combat_id (string) | read / — / + | combat_not_found, invalid_request | OK / — / — | OK | 5 Invoke-MockProtocolTests.ps1 | Completion and stale operation ID |
| `daedalus_read` L1907 / daedalusRead | count (integer), start_index (integer), symbol* (string) | read / — / + | configured_symbol_missing, configured_symbol_unavailable | — / — / configured_symbol_missing | configured_symbol_missing | 4 Invoke-MockProtocolTests.ps1 | C2 read, check type and array end |
| `daedalus_search` L1905 / daedalusSearch | limit (integer), name_contains (string), offset (integer), scan_limit (integer), start_index (integer) | read / — / + | invalid_request, parser_unavailable | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | Missing symbol vs empty result, limit |
| `damage_history` L1794 / damageHistoryResponse | limit (integer), after_event_id (integer) | read / — / + | — | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | C2 read, check attribution and overflow |
| `dialogue_advance` L1840 / dialogueAdvanceResponse | — | mutation / allow_dialogue_control / − | dialogue_choice_required, dialogue_not_active | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | Line change after skip, end of conversation |
| `dialogue_choices` L1836 / dialogueChoicesResponse | — | read / — / + | — | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | C2 list, repeat after speaker change |
| `dialogue_history` L1842 / dialogueHistoryResponse | after_id (integer), limit (integer), type (string) | read / — / + | — | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | Ordering and truncation |
| `dialogue_select` L1838 / dialogueSelectResponse | choice_id* (string), topic (string) | mutation / allow_dialogue_control / − | dialogue_not_active, dialogue_not_waiting_for_choice | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | List changed before selection and script effect |
| `dialogue_state` L1834 / dialogueStateResponse | — | read / — / + | — | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | C2 conversation opening does not establish trade A10 |
| `events_read` L1876 / eventsReadResponse | after_id (integer), limit (integer), type (string) | read / — / + | invalid_request | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | Sequence numbers and overflow gap |
| `events_start` L1874 / eventsStartResponse | capacity (integer), combat_trace (boolean) | mutation / — / − | invalid_request | OK / Response recording=true / — | OK | 3 Invoke-MockProtocolTests.ps1 | First filtered event |
| `events_stop` L1878 / eventsStopResponse | — | mutation / — / − | — | OK / Response recording=false / — | OK | 1 Invoke-MockProtocolTests.ps1 | No new entries after stop |
| `game_state` L1812 / gameStateResponse | — | read / — / + | — | OK / — / — | OK | 14 Invoke-AdvancedAutomationTests.ps1 | Menu or transition without player |
| `inventory_equip` L1856 / inventoryActionResponse | instance_id (integer), name_id (string) | mutation / allow_world_interactions / − | ambiguous_inventory_item, event_manager_unavailable | — / — / capability_disabled | capability_disabled | 7 Invoke-MockProtocolTests.ps1 | C2 weapon cycle, verify exact instance A04 |
| `inventory_list` L1852 / inventoryListResponse | limit (integer), offset (integer) | read / — / + | invalid_request | OK / — / — | OK | 13 Invoke-AdvancedAutomationTests.ps1 | Compare stacks before and after, empty list |
| `inventory_unequip` L1856 / inventoryActionResponse | instance_id (integer), name_id (string) | mutation / allow_world_interactions / − | ambiguous_inventory_item, event_manager_unavailable | — / — / capability_disabled | capability_disabled | 5 Invoke-MockProtocolTests.ps1 | C2 weapon cycle, slot empty A04 |
| `inventory_use` L1854 / inventoryUseResponse | instance_id (integer), name_id (string), ready_spell (boolean) | mutation / allow_world_interactions / − | ambiguous_spell, invalid_request | — / — / capability_disabled | capability_disabled | 2 Invoke-ClientRecoveryTests.ps1 | C2 food yes, healing FAIL A04/A05/A09 |
| `item_drop` L1856 / inventoryActionResponse | instance_id (integer), name_id (string) | mutation / allow_world_interactions / − | ambiguous_inventory_item, event_manager_unavailable | — / — / capability_disabled | capability_disabled | 5 Invoke-ItemDropSafetyTests.ps1 | C2 apple count returned to initial level A04 |
| `item_pickup` L1850 / itemPickupResponse | vob_id* (string) | mutation / allow_world_interactions / − | event_manager_unavailable, interaction_unavailable | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | C2 apple count increased again, check object identity |
| `journal_read` L1871 / journalReadResponse | limit (integer), offset (integer), section (string) | read / — / + | invalid_request | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | C2 read, compare new entry after dialogue |
| `lock_state` L1868 / mobInspect | include_interaction_position (boolean), name (string), vob_id (string) | read / — / + | invalid_request, object_not_lockable | — / — / vob_not_found | vob_not_found | 2 Invoke-MockProtocolTests.ps1 | Lock vs missing key |
| `menu_back` L1822 / menuBackResponse | — | mutation / allow_menu_control / − | menu_unavailable | — / — / menu_unavailable | menu_unavailable | 1 Invoke-MockProtocolTests.ps1 | One level back without duplicate input |
| `menu_list` L1816 / menuListResponse | limit (integer), offset (integer) | read / — / + | invalid_request | OK / — / — | OK | 1 Invoke-MockProtocolTests.ps1 | Visible and disabled entries |
| `menu_open` L1820 / menuOpenResponse | confirm_destructive (boolean), confirm_item_id (string), confirm_open_main_menu (boolean), open_main_menu (boolean) | mutation / allow_menu_control / − | destructive_confirmation_required, menu_action_confirmation_required | OK / Opened menu during startup / menu_unavailable | menu_unavailable | 1 Invoke-MockProtocolTests.ps1 | Open only with confirmation, pause |
| `menu_select` L1818 / menuSelectResponse | item_id* (string), menu_id (string) | mutation / allow_menu_control / − | invalid_request, menu_item_not_found | OK / Selected item during startup / menu_unavailable | menu_unavailable | 1 Invoke-MockProtocolTests.ps1 | Stale position after menu transition |
| `menu_state` L1814 / menuStateResponse | — | read / — / + | — | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | Menu disappears during read |
| `mob_inspect` L1868 / mobInspect | include_interaction_position (boolean), name (string), vob_id (string) | read / — / + | invalid_request, object_not_lockable | — / — / vob_not_found | vob_not_found | 2 Invoke-MockProtocolTests.ps1 | Busy and idle object |
| `monitor` L1942 / diagnosticWatchResponse | action (string/enum), duration_ms (integer), include_ai_changes (boolean), interval_ms (integer), max_changes (integer), max_samples (integer), names (array), reference_vob (string), stagnation_ms (integer), stop_on_change (boolean), symbols (array), target (string), target_type (string/enum), target_vob_id (string) | control / — / + | invalid_request, object_not_mover | OK / Audio watch started and stopped / invalid_request | invalid_request | 5 Invoke-ApiAccessibilityTests.ps1 | C2 start and stop, track dropped samples |
| `mover_inspect` L1918 / moverInspect | name* (string) | read / — / + | invalid_request, object_not_mover | — / — / invalid_request, vob_not_found | vob_not_found | 3 Invoke-MockProtocolTests.ps1 | Position before and after signal |
| `npc_inspect` L1886 / npcInspect | dialogue_info_limit (integer), include_dialogue_infos (boolean), inventory_limit (integer), name (string), vob_id (string) | read / — / + | invalid_request, object_not_npc | OK / — / — | OK | 4 Invoke-MockProtocolTests.ps1 | Missing target, after removal and reload |
| `npc_interact` L1844 / npcInteractResponse | vob_id* (string) | mutation / allow_dialogue_control, allow_world_interactions / − | input_unavailable, interaction_unavailable | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | C2 conversation and rejections, no trade A10 |
| `npc_search` L1884 / npcSearch | center (array), center_vob (string), guild_contains (string), instance_contains (string), limit (integer), name_contains (string), offset (integer), radius (number), scan_limit (integer) | read / — / + | invalid_request, npc_search_unavailable | OK / — / — | OK | 11 Invoke-MockProtocolTests.ps1 | Two invalid requests, check radius |
| `ping` L1805 / processRequest | — | read / — / + | — | OK / — / — | OK | 21 Invoke-AdvancedAutomationTests.ps1 | C2 after error, check generation too |
| `player_collision` L1891 / playerCollision | — | read / — / + | player_unavailable, world_not_ready | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | C2 read, compare against physical obstacle |
| `player_move` L1930 / beginPlayerControl | direction* (string/enum), duration_ms (integer), expect_body_state (string), expect_mana_decrease (boolean), include_ledge_animation (boolean), keys (array), ladder_pause_after_ms (integer), ladder_pause_ms (integer), ladder_reverse_after_ms (integer), ladder_vob_id (string), native_jump (string), stagnation_ms (integer) | control / allow_player_control / − | capability_disabled, combat_started | OK / Engine reported movement and input release / capability_disabled | capability_disabled | 8 Invoke-AutomatedTestingContractTests.ps1 | C2 movement 276, check zero motion and release |
| `player_navigate` L1936 / beginNavigationControl | duration_ms (integer), follow (boolean), mode (string/enum), target (array), vob_id (string), waypoint (string), tolerance (number), follow_start_distance (number) | control / allow_player_control / − | capability_disabled, invalid_request | — / — / capability_disabled | capability_disabled | 1 Invoke-ApiAccessibilityTests.ps1 | C2 matrix 187, separate follow and position A07/A14 |
| `player_state` L1889 / playerState | include_ledge_probe (boolean) | read / — / + | invalid_request, player_unavailable | OK / — / — | OK | 20 Invoke-AdvancedAutomationTests.ps1 | Before and after, absent player |
| `player_teleport` L1926 / playerTeleport | look_at (array), position (array), waypoint (string) | control / allow_player_control / − | capability_disabled, invalid_request | — / — / capability_disabled | capability_disabled | 3 Invoke-MockProtocolTests.ps1 | Floor and destination tolerance |
| `player_turn` L1928 / playerTurn | look_at* (array) | control / allow_player_control / − | capability_disabled, invalid_request | — / — / capability_disabled | capability_disabled | 2 Invoke-MockProtocolTests.ps1 | C2 grouped with movement, angle independently of distance |
| `player_walk_to` L1933 / beginPlayerControl | duration_ms (integer), include_ledge_animation (boolean), stagnation_ms (integer), target (array), waypoint (string), tolerance (number) | control / allow_player_control / − | capability_disabled, combat_started | — / — / capability_disabled | capability_disabled | 4 Invoke-MockProtocolTests.ps1 | Unreachable destination and cancellation |
| `raycast` L1967 / rayResult | direction* (array), flags* (integer), start* (array) | read / — / + | invalid_request, world_not_ready | OK / — / — | OK | 2 Invoke-BackwardCompatibilityTests.ps1 | Miss, origin and normal |
| `raycast_batch` L1974 / processRequest | default_flags (integer), probes* (array) | read / — / + | world_not_ready | OK / — / — | OK | 2 Invoke-BackwardCompatibilityTests.ps1 | C2 response, hit order and batch limit |
| `resource_diagnostics` L1916 / resourceDiagnostics | names* (array) | read / — / + | invalid_request, invalid_resource_name | OK / — / invalid_resource_name | OK | 3 Invoke-ApiAccessibilityTests.ps1 | C2 read, missing resource vs unavailable data |
| `save_create` L1828 / saveCreateResponse | confirm_overwrite_slot (integer), name (string), operation_id (string), overwrite (boolean), slot* (integer) | mutation / allow_save_operations / − | game_state_blocked, invalid_request | — / — / invalid_request | invalid_request | 3 Invoke-MockProtocolTests.ps1 | Duplicate ID, overwrite confirmation and name A03/A13 |
| `save_inspect` L1826 / saveInspectResponse | slot* (integer) | read / — / + | invalid_request | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | C2 metadata, damaged or empty slot |
| `save_list` L1824 / saveListResponse | offset (integer), limit (integer) | read / — / + | invalid_request | OK / — / — | OK | 1 Invoke-MockProtocolTests.ps1 | C2 list, correct mod profile |
| `save_load` L1830 / saveLoadResponse | confirm_load_slot* (integer), operation_id (string), slot* (integer) | mutation / allow_save_operations / − | ambiguous_menu_item, game_state_blocked | OK / Baseline loaded during startup and world readiness observed / invalid_request | invalid_request | 4 Invoke-AutomatedTestingContractTests.ps1 | Generation, slot and independent fingerprint A02/A03 |
| `save_status` L1832 / saveStatusResponse | — | read / — / + | — | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | Evicted ID result and type match A03 |
| `scenario_start` L1981 / processRequest | scenario* (string) | mutation / allow_scenario_start / − | capability_disabled, configured_symbol_missing | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | Explicit mapping and script effect |
| `scenario_status` L2024 / processRequest | — | read / — / − | capability_disabled, configured_symbol_missing | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | Separate submission from completion |
| `screenshot` L1939 / beginScreenshot | — | mutation / — / + | — | OK / Image file created in testbed / — | OK | 2 Invoke-MockProtocolTests.ps1 | C2 response, verify fresh image and size |
| `script_trace` L1909 / scriptTraceResponse | action (string/enum), limit (integer), max_calls (integer), max_duration_ms (integer), record_recent (boolean), functions (array), prefixes (array), tracepoints (array) | mutation / allow_script_tracing / − | capability_disabled, configured_symbol_missing | OK / — / — | OK | 1 Invoke-DiagnosticsContractTests.ps1 | Authorized start, stop and nesting |
| `surface_grid` L1974 / processRequest | center* (array), radius_x* (number), radius_z* (number), spacing* (number), down_range* (number), include_bbox (boolean) | read / — / + | world_not_ready | OK / — / — | OK | 2 Invoke-BackwardCompatibilityTests.ps1 | C2 read, holes and maximum grid |
| `test_setup` L1979 / testSetupResponse | action* (string/enum), amount (integer), attribute (string/enum), confirm_move (boolean), confirm_spawn (boolean), vob_id (string), day (integer), element_index (integer), experience_points (integer), experience_points_next_level (integer), guild (integer), hit_chance (integer), hour (integer), instance (string), learn_points (integer), level (integer), minute (integer), skill (integer), symbol (string), talent (string/enum), value (integer/number/string), waypoint (string) | mutation / allow_test_setup / − | capability_disabled, confirmation_required | OK / Strength change and restoration independently read / invalid_request | OK | 10 Invoke-AdvancedAutomationTests.ps1 | C2 change and undo, separate irreversible operations |
| `trade_cancel` L1866 / tradeCancelResponse | — | mutation / allow_dialogue_control, allow_world_interactions / − | trade_participants_changed, trade_pending_context_changed | — / — / capability_disabled | capability_disabled | 2 Invoke-MockProtocolTests.ps1 | C2 no session A10, balance after rollback |
| `trade_commit` L1864 / tradeCommitResponse | — | mutation / allow_dialogue_control, allow_world_interactions / − | trade_participants_changed, trade_pending_transfer_required | — / — / capability_disabled | capability_disabled | 2 Invoke-MockProtocolTests.ps1 | C2 no session A10, balance after purchase |
| `trade_items` L1860 / tradeItemsResponse | limit (integer), offset (integer), side (string) | read / — / + | invalid_request | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | Inactive list vs contents on both sides A10 |
| `trade_state` L1858 / tradeStateResponse | — | read / — / + | — | OK / — / — | OK | 5 Invoke-MockProtocolTests.ps1 | State before and after closing trade A10 |
| `trade_transfer` L1862 / tradeTransferResponse | amount (integer), instance_id (integer), name_id (string), row_index (integer), side (string) | mutation / allow_dialogue_control, allow_world_interactions / − | invalid_request, stale_trade_item | — / — / capability_disabled | capability_disabled | 3 Invoke-MockProtocolTests.ps1 | C2 no trade, stale row A04/A10 |
| `trigger_inspect` L1923 / triggerInspect | name (string), vob_id (string) | read / — / + | invalid_request, vob_not_found | — / — / vob_not_found | vob_not_found | 2 Invoke-MockProtocolTests.ps1 | Delivery to receiver and CodeMaster effect |
| `trigger_search` L1921 / triggerSearch | class_contains (string), limit (integer), name_contains (string), offset (integer), scan_limit (integer) | read / — / + | invalid_request, trigger_search_unavailable | OK / — / — | OK | 3 Invoke-MockProtocolTests.ps1 | C2 read, missed classes and limit |
| `visual_diagnostics` L1911 / visualDiagnostics | animation_name (string), budget_ms (integer), center (array), class_contains (string), cursor (integer), expected_center_in_viewport (boolean), finding_code (string), limit (integer), max_scanned (integer), mode (string/enum), name (string), only_warnings (boolean), radius (number), trace_occlusion (boolean), vob_id (string) | read / — / + | invalid_request, vob_not_found | OK / — / invalid_request | OK | 4 Invoke-ApiAccessibilityTests.ps1 | C2 read, projection vs occlusion |
| `vob` L1949 / processRequest | name* (string) | read / — / + | invalid_request, world_not_ready | OK / — / — | OK | 5 CombatLifecycleRegressionTests.ps1 | Stale handle across sessions A06 |
| `vob_focus` L1846 / vobFocusResponse | vob_id* (string) | mutation / allow_world_interactions / − | interaction_unavailable, target_too_far | — / — / capability_disabled | capability_disabled | 1 Invoke-MockProtocolTests.ps1 | Focus change across frames |
| `vob_hierarchy` L1882 / vobHierarchy | children_depth (integer), max_nodes (integer), name* (string) | read / — / + | invalid_request, vob_hierarchy_unavailable | OK / — / invalid_request | OK | 1 Invoke-MockProtocolTests.ps1 | C2 result, depth limit and missing parent |
| `vob_interact` L1848 / vobInteractResponse | vob_id* (string) | mutation / allow_world_interactions / − | input_unavailable, interaction_unavailable | — / — / capability_disabled | capability_disabled | 4 Invoke-MockProtocolTests.ps1 | Busy MOB, state after activation |
| `vob_search` L1880 / vobSearch | center (array), center_vob (string), class_contains (string), limit (integer), name_contains (string), name_exact (string), offset (integer), radius (number), scan_limit (integer), sort_by (string), visual_contains (string) | read / — / + | invalid_request, vob_not_found | OK / — / — | OK | 4 Invoke-MockProtocolTests.ps1 | Two objects with identical names |
| `waynet_check` L1901 / waynetCheck | component_scan_limit (integer) | read / — / + | waynet_unavailable | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | C2 response, physically blocked edge |
| `waynet_local_graph` L1897 / waynetLocalGraph | center* (string), depth (integer), max_nodes (integer) | read / — / + | invalid_request, waynet_unavailable | OK / — / invalid_request | OK | 2 Invoke-MockProtocolTests.ps1 | C2 result, graph clipped by limit |
| `waynet_nearest` L1899 / waynetNearest | position (array), vob (string) | read / — / + | invalid_request, vob_not_found | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | Different floor at same XZ |
| `waynet_route` L1903 / waynetRoute | start* (string), target* (string), max_nodes (integer) | read / — / + | invalid_request, waynet_unavailable | OK / — / waypoint_not_found | OK | 3 Invoke-MockProtocolTests.ps1 | C2 result, traversal unproven |
| `waypoint_inspect` L1895 / waypointInspect | name* (string) | read / — / + | invalid_request, waynet_unavailable | OK / — / waypoint_not_found | OK | 4 Invoke-MockProtocolTests.ps1 | C2 read, missing waypoint |
| `waypoint_search` L1893 / waypointSearch | limit (integer), name (string), name_contains (string), offset (integer) | read / — / + | invalid_request, waynet_unavailable | OK / — / — | OK | 2 Invoke-MockProtocolTests.ps1 | Empty result, duplicates |
| `weapon_draw` L1796 / combatActionResponse | target_vob_id (string), weapon_type (string/enum) | control / allow_combat_control / − | capability_disabled, combat_target_not_focused | — / — / capability_disabled | capability_disabled | 6 Invoke-MockProtocolTests.ps1 | C2 weapon cycle, check mode after animation |
| `weapon_sheath` L1796 / combatActionResponse | — | control / allow_combat_control / − | capability_disabled, combat_target_not_focused | — / — / capability_disabled | capability_disabled | 4 Invoke-MockProtocolTests.ps1 | C2 weapon cycle, interrupted animation |

## Review depth

See [module analysis](AUDIT-V1.0.0.en.md) and [findings](AUDIT-FINDINGS-V1.0.0.en.md) for traced paths. All files and functions below without explicit evidence there or above have inventory coverage only. No individual assurance is inferred for those bodies, test assertions, historical guide paragraphs or dependency implementations. This was a targeted cross-module review with no fresh game run.

## Files

| Path | Lines excluding trailing blanks | Indexed definitions | Format |
|---|---:|---:|---|
| `.github/ISSUE_TEMPLATE/bug_report.md` | 19 | 0 | MD |
| `.github/workflows/dev-build.yml` | 95 | 0 | yml |
| `.gitignore` | 29 | 0 | gitignore |
| `.gitmodules` | 6 | 0 | gitmodules |
| `AGENTS.md` | 97 | 0 | MD |
| `CHANGELOG.en.md` | 578 | 0 | MD |
| `CHANGELOG.md` | 578 | 0 | MD |
| `CMakeLists.txt` | 88 | 0 | txt |
| `CMakePresets.json` | 27 | 0 | JSON |
| `CONTRIBUTING.en.md` | 11 | 0 | MD |
| `CONTRIBUTING.md` | 11 | 0 | MD |
| `LICENSE` | 21 | 0 | LICENSE |
| `LICENSES/Detours-MIT.txt` | 23 | 0 | txt |
| `LICENSES/Gothic-API-BSD-3-Clause.txt` | 11 | 0 | txt |
| `LICENSES/Union-API-BSD-3-Clause.txt` | 11 | 0 | txt |
| `LICENSES/libogg-BSD-3-Clause.txt` | 28 | 0 | txt |
| `LICENSES/libvorbis-BSD-3-Clause.txt` | 28 | 0 | txt |
| `LICENSES/nlohmann-json-MIT.txt` | 21 | 0 | txt |
| `LICENSES/zlib.txt` | 22 | 0 | txt |
| `README.en.md` | 192 | 0 | MD |
| `README.md` | 194 | 0 | MD |
| `RELEASE-NOTES.en.md` | 288 | 0 | MD |
| `RELEASE-NOTES.md` | 400 | 0 | MD |
| `SECURITY.en.md` | 7 | 0 | MD |
| `SECURITY.md` | 7 | 0 | MD |
| `THIRD_PARTY_NOTICES.en.md` | 23 | 0 | MD |
| `THIRD_PARTY_NOTICES.md` | 23 | 0 | MD |
| `client/examples/devbridge_read.py` | 41 | 1 | py |
| `client/examples/ping-request.json` | 1 | 0 | JSON |
| `client/powershell/Analyze-HumanCombatTrace.ps1` | 353 | 4 | ps1 |
| `client/powershell/Compare-DevBridgeSequenceResults.ps1` | 198 | 2 | ps1 |
| `client/powershell/DevBridge.IpcPolicy.ps1` | 53 | 4 | ps1 |
| `client/powershell/DevBridge.TestArtifacts.psm1` | 142 | 9 | psm1 |
| `client/powershell/Export-DevBridgeReplay.ps1` | 48 | 0 | ps1 |
| `client/powershell/Get-DevBridgeRuntimeHealth.ps1` | 155 | 2 | ps1 |
| `client/powershell/Invoke-DevBridgeReplay.ps1` | 55 | 0 | ps1 |
| `client/powershell/Invoke-DevBridgeRoute.ps1` | 249 | 2 | ps1 |
| `client/powershell/Invoke-DevBridgeStoryDiagnostics.ps1` | 74 | 2 | ps1 |
| `client/powershell/Invoke-DevBridgeTestProfile.ps1` | 61 | 1 | ps1 |
| `client/powershell/Invoke-DevBridgeTestSequence.ps1` | 1207 | 28 | ps1 |
| `client/powershell/Invoke-DevBridgeTestSuite.ps1` | 358 | 6 | ps1 |
| `client/powershell/Query-DevBridge.ps1` | 301 | 5 | ps1 |
| `client/powershell/Record-HumanCombat.ps1` | 117 | 1 | ps1 |
| `client/powershell/Test-DevBridgeInstallation.ps1` | 134 | 1 | ps1 |
| `client/powershell/Watch-DevBridgeSession.ps1` | 461 | 6 | ps1 |
| `config/ZenGinDevBridge.config.example.json` | 15 | 0 | JSON |
| `docs/ADVANCED-TESTING.en.md` | 41 | 0 | MD |
| `docs/ADVANCED-TESTING.md` | 41 | 0 | MD |
| `docs/API-ACCESSIBILITY.en.md` | 69 | 0 | MD |
| `docs/API-ACCESSIBILITY.md` | 69 | 0 | MD |
| `docs/API.en.md` | 894 | 0 | MD |
| `docs/API.md` | 894 | 0 | MD |
| `docs/AUTOMATED-TESTING.en.md` | 91 | 0 | MD |
| `docs/AUTOMATED-TESTING.md` | 91 | 0 | MD |
| `docs/AUTONOMOUS-COMBAT.en.md` | 73 | 0 | MD |
| `docs/AUTONOMOUS-COMBAT.md` | 73 | 0 | MD |
| `docs/DEVELOPMENT-ENVIRONMENT.en.md` | 33 | 0 | MD |
| `docs/DEVELOPMENT-ENVIRONMENT.md` | 33 | 0 | MD |
| `docs/HUMAN-COMBAT-RECORDER.en.md` | 47 | 0 | MD |
| `docs/HUMAN-COMBAT-RECORDER.md` | 47 | 0 | MD |
| `docs/NAVIGATION.en.md` | 173 | 0 | MD |
| `docs/NAVIGATION.md` | 172 | 0 | MD |
| `docs/ROADMAP.en.md` | 103 | 0 | MD |
| `docs/ROADMAP.md` | 103 | 0 | MD |
| `docs/SCRIPT-DIAGNOSTICS.en.md` | 88 | 0 | MD |
| `docs/SCRIPT-DIAGNOSTICS.md` | 88 | 0 | MD |
| `docs/TEST-SETUP.en.md` | 62 | 0 | MD |
| `docs/TEST-SETUP.md` | 62 | 0 | MD |
| `docs/TESTBED-STATUS.en.md` | 592 | 0 | MD |
| `docs/TESTBED-STATUS.md` | 592 | 0 | MD |
| `docs/V0.4.5-CLOUD-PLAN.en.md` | 366 | 0 | MD |
| `docs/V0.4.5-CLOUD-PLAN.md` | 366 | 0 | MD |
| `docs/V0.4.5-RELEASE-CANDIDATE.en.md` | 46 | 0 | MD |
| `docs/V0.4.5-RELEASE-CANDIDATE.md` | 46 | 0 | MD |
| `docs/V0.5.0-INTEGRATION.en.md` | 40 | 0 | MD |
| `docs/V0.5.0-INTEGRATION.md` | 40 | 0 | MD |
| `docs/V0.5.0-RELEASE-READINESS.en.md` | 19 | 0 | MD |
| `docs/V0.5.0-RELEASE-READINESS.md` | 19 | 0 | MD |
| `docs/V0.5.0-RUNTIME-VALIDATION.en.md` | 197 | 0 | MD |
| `docs/V0.5.0-RUNTIME-VALIDATION.md` | 197 | 0 | MD |
| `docs/V0.5.0-TEST-COVERAGE.en.md` | 234 | 0 | MD |
| `docs/V0.5.0-TEST-COVERAGE.md` | 234 | 0 | MD |
| `docs/V0.5.5-NAVIGATION-VALIDATION.en.md` | 54 | 0 | MD |
| `docs/V0.5.5-NAVIGATION-VALIDATION.md` | 54 | 0 | MD |
| `docs/V0.6.0-DIAGNOSTICS-PLAN.en.md` | 23 | 0 | MD |
| `docs/V0.6.0-DIAGNOSTICS-PLAN.md` | 23 | 0 | MD |
| `docs/V0.6.0-EXTENDED-VALIDATION.en.md` | 272 | 0 | MD |
| `docs/V0.6.0-EXTENDED-VALIDATION.md` | 272 | 0 | MD |
| `docs/V0.6.0-VALIDATION.en.md` | 61 | 0 | MD |
| `docs/V0.6.0-VALIDATION.md` | 61 | 0 | MD |
| `docs/V0.6.5-EXTENDED-VALIDATION.en.md` | 149 | 0 | MD |
| `docs/V0.6.5-EXTENDED-VALIDATION.md` | 149 | 0 | MD |
| `docs/V0.6.5-VALIDATION.en.md` | 39 | 0 | MD |
| `docs/V0.6.5-VALIDATION.md` | 39 | 0 | MD |
| `docs/V0.7.0-EXTENDED-VALIDATION.en.md` | 101 | 0 | MD |
| `docs/V0.7.0-EXTENDED-VALIDATION.md` | 101 | 0 | MD |
| `docs/V0.7.0-VALIDATION.en.md` | 75 | 0 | MD |
| `docs/V0.7.0-VALIDATION.md` | 75 | 0 | MD |
| `docs/V0.8.0-EXTENDED-VALIDATION.en.md` | 111 | 0 | MD |
| `docs/V0.8.0-EXTENDED-VALIDATION.md` | 111 | 0 | MD |
| `docs/V0.8.0-VALIDATION.en.md` | 54 | 0 | MD |
| `docs/V0.8.0-VALIDATION.md` | 54 | 0 | MD |
| `docs/V0.8.5-API-MATRIX.en.md` | 93 | 0 | MD |
| `docs/V0.8.5-API-MATRIX.md` | 93 | 0 | MD |
| `docs/V0.8.5-EXTENDED-VALIDATION.en.md` | 21 | 0 | MD |
| `docs/V0.8.5-EXTENDED-VALIDATION.md` | 21 | 0 | MD |
| `docs/V0.8.5-VALIDATION.en.md` | 28 | 0 | MD |
| `docs/V0.8.5-VALIDATION.md` | 28 | 0 | MD |
| `docs/V0.9.0-AUDIT.en.md` | 99 | 0 | MD |
| `docs/V0.9.0-AUDIT.md` | 99 | 0 | MD |
| `docs/V0.9.0-C11-RESULTS.en.md` | 170 | 0 | MD |
| `docs/V0.9.0-C11-RESULTS.md` | 170 | 0 | MD |
| `docs/V0.9.0-C5-RESULTS.en.md` | 74 | 0 | MD |
| `docs/V0.9.0-C5-RESULTS.md` | 75 | 0 | MD |
| `docs/V0.9.0-GOAL.en.md` | 281 | 0 | MD |
| `docs/V0.9.0-GOAL.md` | 918 | 0 | MD |
| `docs/V0.9.0-HANDOFF.en.md` | 251 | 0 | MD |
| `docs/V0.9.0-HANDOFF.md` | 251 | 0 | MD |
| `docs/V0.9.0-NAVIGATION-RESEARCH.en.md` | 64 | 0 | MD |
| `docs/V0.9.0-NAVIGATION-RESEARCH.md` | 66 | 0 | MD |
| `docs/V0.9.0-NAVIGATION-VALIDATION.en.md` | 176 | 0 | MD |
| `docs/V0.9.0-NAVIGATION-VALIDATION.md` | 174 | 0 | MD |
| `docs/V0.9.5-COMBAT-VALIDATION.en.md` | 194 | 0 | MD |
| `docs/V0.9.5-COMBAT-VALIDATION.md` | 194 | 0 | MD |
| `docs/VISUAL-AUDIO-DIAGNOSTICS.en.md` | 46 | 0 | MD |
| `docs/VISUAL-AUDIO-DIAGNOSTICS.md` | 47 | 0 | MD |
| `docs/api-commands.json` | 8800 | 0 | JSON |
| `docs/schemas/request.schema.json` | 4757 | 0 | JSON |
| `docs/schemas/response.schema.json` | 6477 | 0 | JSON |
| `scripts/Assert-DevBridgeDiskSpace.ps1` | 44 | 0 | ps1 |
| `scripts/Backup-DevBridgeTestState.ps1` | 31 | 0 | ps1 |
| `scripts/Rotate-DevBridgeBackups.ps1` | 134 | 2 | ps1 |
| `scripts/build.ps1` | 131 | 0 | ps1 |
| `scripts/package-v0.4.5.ps1` | 108 | 0 | ps1 |
| `scripts/package-v0.5.0-candidate.ps1` | 81 | 0 | ps1 |
| `scripts/package-v0.5.0.ps1` | 81 | 0 | ps1 |
| `scripts/package-v0.5.5.ps1` | 83 | 0 | ps1 |
| `scripts/package-v0.6.0-candidate.ps1` | 94 | 0 | ps1 |
| `scripts/package-v0.6.5-candidate.ps1` | 102 | 0 | ps1 |
| `scripts/package-v0.7.0-candidate.ps1` | 108 | 0 | ps1 |
| `scripts/package-v0.8.0-candidate.ps1` | 114 | 0 | ps1 |
| `scripts/package.ps1` | 108 | 0 | ps1 |
| `src/AudiovisualDiagnostics.ipp` | 92 | 3 | ipp |
| `src/AutonomousCombatRuntime.ipp` | 767 | 27 | ipp |
| `src/Diagnostics.ipp` | 4628 | 96 | ipp |
| `src/Lifecycle.ipp` | 6786 | 153 | ipp |
| `src/NavigationRuntime.ipp` | 1351 | 36 | ipp |
| `src/Plugin.ipp` | 2371 | 69 | ipp |
| `src/Plugin_g2a.cpp` | 30 | 0 | cpp |
| `src/ScriptDiagnostics.ipp` | 193 | 6 | ipp |
| `src/VisualDiagnostics.ipp` | 392 | 8 | ipp |
| `src/combat/AutonomousCombat.cpp` | 378 | 3 | cpp |
| `src/combat/AutonomousCombat.hpp` | 160 | 0 | hpp |
| `src/combat/CombatControllerCore.cpp` | 81 | 7 | cpp |
| `src/combat/CombatControllerCore.hpp` | 95 | 0 | hpp |
| `src/combat/CombatTactics.cpp` | 291 | 15 | cpp |
| `src/combat/CombatTactics.hpp` | 192 | 0 | hpp |
| `src/gameplay/BodyState.cpp` | 53 | 2 | cpp |
| `src/gameplay/BodyState.hpp` | 40 | 0 | hpp |
| `src/json.hpp` | 24765 | 0 | hpp |
| `src/navigation/Follow.cpp` | 69 | 2 | cpp |
| `src/navigation/Follow.hpp` | 69 | 0 | hpp |
| `src/navigation/Ledge.hpp` | 86 | 0 | hpp |
| `src/navigation/LocalAvoidance.cpp` | 77 | 2 | cpp |
| `src/navigation/LocalAvoidance.hpp` | 27 | 0 | hpp |
| `src/navigation/LocalPlanner.cpp` | 88 | 1 | cpp |
| `src/navigation/LocalPlanner.hpp` | 47 | 0 | hpp |
| `src/navigation/NavigationCoordinates.hpp` | 66 | 4 | hpp |
| `src/navigation/RoutePlanner.cpp` | 233 | 8 | cpp |
| `src/navigation/RoutePlanner.hpp` | 117 | 0 | hpp |
| `src/navigation/RouteSupervisor.cpp` | 110 | 3 | cpp |
| `src/navigation/RouteSupervisor.hpp` | 96 | 0 | hpp |
| `src/script/ScriptTrace.cpp` | 109 | 0 | cpp |
| `src/script/ScriptTrace.hpp` | 94 | 0 | hpp |
| `src/visual/ResourceName.hpp` | 32 | 1 | hpp |
| `src/visual/VisualFindings.cpp` | 88 | 4 | cpp |
| `src/visual/VisualFindings.hpp` | 58 | 0 | hpp |
| `tests/CombatLifecycleRegressionTests.ps1` | 424 | 0 | ps1 |
| `tests/Compare-DevBridgeSequenceResults.ps1` | 5 | 0 | ps1 |
| `tests/Compare-DevBridgeSnapshots.ps1` | 174 | 6 | ps1 |
| `tests/Invoke-AdvancedAutomationTests.ps1` | 209 | 2 | ps1 |
| `tests/Invoke-ApiAccessibilityTests.ps1` | 71 | 0 | ps1 |
| `tests/Invoke-ApiRoutingContractTests.ps1` | 16 | 0 | ps1 |
| `tests/Invoke-AssertionTypeTests.ps1` | 43 | 0 | ps1 |
| `tests/Invoke-AutomatedTestingContractTests.ps1` | 104 | 2 | ps1 |
| `tests/Invoke-BackwardCompatibilityTests.ps1` | 123 | 3 | ps1 |
| `tests/Invoke-ClientLockTests.ps1` | 192 | 2 | ps1 |
| `tests/Invoke-ClientRecoveryTests.ps1` | 239 | 17 | ps1 |
| `tests/Invoke-DiagnosticsContractTests.ps1` | 21 | 0 | ps1 |
| `tests/Invoke-DiagnosticsCoreTests.sh` | 15 | 0 | sh |
| `tests/Invoke-ExpectedErrorTests.ps1` | 49 | 0 | ps1 |
| `tests/Invoke-InstallationDiagnosticsTests.ps1` | 46 | 0 | ps1 |
| `tests/Invoke-ItemDropSafetyTests.ps1` | 14 | 0 | ps1 |
| `tests/Invoke-LadderControlValidationTests.ps1` | 48 | 0 | ps1 |
| `tests/Invoke-MenuSafetyContractTests.ps1` | 13 | 0 | ps1 |
| `tests/Invoke-MockProtocolTests.ps1` | 406 | 3 | ps1 |
| `tests/Invoke-MultiSlotBaselineTests.ps1` | 149 | 2 | ps1 |
| `tests/Invoke-NavigationCoreTests.sh` | 13 | 0 | sh |
| `tests/Invoke-NpcInspectCompatibilityRuntimeTests.ps1` | 21 | 1 | ps1 |
| `tests/Invoke-PlayerControlTests.ps1` | 449 | 4 | ps1 |
| `tests/Invoke-RouteRunnerValidationTests.ps1` | 161 | 0 | ps1 |
| `tests/Invoke-RuntimeHealthTests.ps1` | 57 | 0 | ps1 |
| `tests/Invoke-RuntimeSmokeTests.ps1` | 201 | 3 | ps1 |
| `tests/Invoke-SequenceRunnerValidationTests.ps1` | 367 | 2 | ps1 |
| `tests/Invoke-SequenceV2Tests.ps1` | 215 | 7 | ps1 |
| `tests/Invoke-SessionWatcherTests.ps1` | 347 | 1 | ps1 |
| `tests/Invoke-SnapshotComparisonTests.ps1` | 117 | 2 | ps1 |
| `tests/Invoke-TestSetupInventoryRuntimeTests.ps1` | 56 | 2 | ps1 |
| `tests/Invoke-TestSetupValidationTests.ps1` | 49 | 0 | ps1 |
| `tests/Invoke-TradeRuntimeTests.ps1` | 44 | 1 | ps1 |
| `tests/Invoke-VisualAudioExampleTests.ps1` | 14 | 0 | ps1 |
| `tests/New-DevBridgeStateSnapshot.ps1` | 117 | 2 | ps1 |
| `tests/cloud/AutonomousCombatTests.cpp` | 312 | 20 | cpp |
| `tests/cloud/BodyStateTests.cpp` | 38 | 2 | cpp |
| `tests/cloud/CombatControllerCoreTests.cpp` | 159 | 12 | cpp |
| `tests/cloud/CombatTacticsTests.cpp` | 269 | 13 | cpp |
| `tests/cloud/CombatTargetRetargetRegressionTests.cpp` | 41 | 1 | cpp |
| `tests/cloud/Invoke-CombatCoreTests.sh` | 24 | 0 | sh |
| `tests/cloud/ResourceNameTests.cpp` | 12 | 1 | cpp |
| `tests/cloud/ScriptTraceTests.cpp` | 122 | 2 | cpp |
| `tests/cloud/VisualFindingsTests.cpp` | 105 | 4 | cpp |
| `tests/navigation/FollowTests.cpp` | 83 | 2 | cpp |
| `tests/navigation/LocalAvoidanceTests.cpp` | 74 | 3 | cpp |
| `tests/navigation/LocalPlannerTests.cpp` | 100 | 3 | cpp |
| `tests/navigation/RoutePlannerTests.cpp` | 156 | 9 | cpp |
| `tests/navigation/RouteSupervisorTests.cpp` | 184 | 5 | cpp |
| `tests/profiles/test-setup-profiles.json` | 35 | 0 | JSON |
| `tests/sequences/advanced-observe.json` | 11 | 0 | JSON |
| `tests/sequences/advanced-prepare-objects.json` | 33 | 0 | JSON |
| `tests/sequences/advanced-suite.json` | 9 | 0 | JSON |
| `tests/sequences/automated-player-setup.json` | 16 | 0 | JSON |
| `tests/sequences/automated-readonly.json` | 11 | 0 | JSON |
| `tests/sequences/automated-story-observe.json` | 17 | 0 | JSON |
| `tests/sequences/automated-suite.json` | 9 | 0 | JSON |
| `tests/sequences/combat-cancel.en.json` | 82 | 0 | JSON |
| `tests/sequences/combat-cancel.pl.json` | 82 | 0 | JSON |
| `tests/sequences/combat-smoke-template.json` | 56 | 0 | JSON |
| `tests/sequences/combat-smoke.en.json` | 125 | 0 | JSON |
| `tests/sequences/combat-smoke.pl.json` | 125 | 0 | JSON |
| `tests/sequences/diagnostic-smoke.json` | 76 | 0 | JSON |
| `tests/sequences/dialogue-inspection.json` | 36 | 0 | JSON |
| `tests/sequences/equipment-change.en.json` | 144 | 0 | JSON |
| `tests/sequences/equipment-change.pl.json` | 144 | 0 | JSON |
| `tests/sequences/visual-audio-negative.json` | 16 | 0 | JSON |
| `tests/sequences/visual-audio-observe-suite.json` | 11 | 0 | JSON |
| `tests/sequences/visual-audio-observe.json` | 139 | 0 | JSON |
| `tests/sequences/visual-audio-readonly.json` | 22 | 0 | JSON |
| `tests/sequences/visual-audio-suite.json` | 9 | 0 | JSON |
| `tests/sequences/world-interaction-and-save.json` | 51 | 0 | JSON |
| `tests/test_devbridge_read_example.py` | 41 | 4 | py |
| `third_party/gothic-api` | — | 0 | gitlink |
| `third_party/union-api` | — | 0 | gitlink |
| `tools/Package-ApiAccessibility.ps1` | 105 | 3 | ps1 |
| `tools/Package-Navigation.ps1` | 91 | 4 | ps1 |
| `tools/check-api-contract.mjs` | 98 | 1 | mjs |
| `tools/generate-api-schemas.mjs` | 83 | 1 | mjs |
| `tools/native-contract.mjs` | 180 | 1 | mjs |

## Function and entry point index

### client/examples/devbridge_read.py

`main:9`

### client/powershell/Analyze-HumanCombatTrace.ps1

`VectorPart:29` · `AnimationNames:34` · `AnimationChannelsJson:40` · `Export-InvariantCsv:44`

### client/powershell/Compare-DevBridgeSequenceResults.ps1

`Read-ComparisonInput:11` · `Add-Case:17`

### client/powershell/DevBridge.IpcPolicy.ps1

`Get-DevBridgeClientExitLimit:27` · `Test-DevBridgeResponseGraceExpired:32` · `Test-DevBridgeAllowedWhileUnconfirmed:38` · `Get-DevBridgeUnconfirmedIds:49`

### client/powershell/DevBridge.TestArtifacts.psm1

`ConvertTo-DevBridgeCanonical:1` · `Get-DevBridgeObjectHash:24` · `Read-DevBridgeArtifact:31` · `ConvertFrom-DevBridgeArtifactJson:38` · `Assert-UniqueArtifactProperties:41` · `Convert-ArtifactElement:61` · `Write-DevBridgeArtifact:87` · `Get-DevBridgeDurationStats:95` · `Get-DevBridgeRunStats:109`

### client/powershell/Get-DevBridgeRuntimeHealth.ps1

`Read-BoundedJson:67` · `Read-RuntimeHealthSnapshot:74`

### client/powershell/Invoke-DevBridgeRoute.ps1

`Invoke-DevBridgeClient:46` · `Test-HostilePlayerEnemy:82`

### client/powershell/Invoke-DevBridgeStoryDiagnostics.ps1

`Invoke-StoryQuery:14` · `Read-StoryState:18`

### client/powershell/Invoke-DevBridgeTestProfile.ps1

`Invoke-ProfileRequest:16`

### client/powershell/Invoke-DevBridgeTestSequence.ps1

`Test-StepMutates:37` · `ConvertTo-ParameterValue:53` · `Expand-ParameterValue:77` · `Resolve-SequenceParameters:108` · `Test-RunIfDefinition:145` · `Test-AssertionDefinition:167` · `Test-ResponseReference:188` · `Test-PayloadReferences:199` · `Test-PayloadEnvelope:213` · `Read-Sequence:223` · `Get-JsonPathValue:355` · `Test-JsonNumber:385` · `Test-JsonEqual:390` · `Get-JsonTruth:423` · `Resolve-PayloadValue:432` · `Test-Assertion:456` · `Test-RunCondition:520` · `Invoke-SequenceStep:548` · `Test-WorldGuard:604` · `Invoke-WaitForCondition:630` · `Get-FailureKind:708` · `Write-SequenceCheckpoint:723` · `Write-NewReport:736` · `Get-CheckpointState:745` · `Read-Probe:747` · `Save-CheckpointDocument:777` · `Invoke-StepList:783` · `New-SequenceSummary:903`

### client/powershell/Invoke-DevBridgeTestSuite.ps1

`Test-BaselineChecks:60` · `Invoke-Api:114` · `Get-WorldGeneration:123` · `Confirm-BaselineState:127` · `Get-UnconfirmedRequests:170` · `Restore-Baseline:180`

### client/powershell/Query-DevBridge.ps1

`Write-IpcRecord:67` · `Read-IpcRecord:70` · `Resolve-UnconfirmedRequest:75` · `Repair-AbandonedClientLock:82` · `Add-HitColumns:133`

### client/powershell/Record-HumanCombat.ps1

`Request:20`

### client/powershell/Test-DevBridgeInstallation.ps1

`Add-Check:14`

### client/powershell/Watch-DevBridgeSession.ps1

`Convert-CimCreationDate:20` · `Get-ApiObservation:25` · `Invoke-ApiProbe:93` · `Clear-OwnedProbeAfterProcessExit:216` · `Add-ApiProbeFields:304` · `Get-ExternalLogFindings:310`

### scripts/Rotate-DevBridgeBackups.ps1

`Get-TreeManifest:28` · `Get-BackupDirectories:57`

### src/AudiovisualDiagnostics.ipp

`resourceDiagnostics:2` · `audioDiagnosticSnapshot:32` · `audioDiagnostics:76`

### src/AutonomousCombatRuntime.ipp

`toText:9` · `autonomousNpc:90` · `readAutonomousSwing:103` · `activeParadeName:125` · `readHeroPhase:130` · `findAutonomousFoe:143` · `autonomousCombatActive:151` · `resolveFoeBlow:153` · `trackFoeBlow:179` · `trackOwnBlow:225` · `autonomousOnDamage:281` · `autonomousOnParry:311` · `addAutonomousFoe:326` · `scanAutonomousThreats:338` · `sampleAutonomousSurroundings:360` · `autonomousApproachPoint:377` · `turnAutonomousHero:421` · `autonomousBearing:438` · `autonomousWeaponReady:447` · `requestAutonomousWeapon:455` · `updateAutonomousMode:488` · `prepareAutonomousFrame:508` · `setAutonomousKeys:647` · `runAutonomousCombatFrame:655` · `autonomousCombatSummary:671` · `startAutonomousCombat:690` · `processAutonomousCombat:728`

### src/Diagnostics.ipp

`bodyStateJson:32` · `alignPlayerForTargetNpc:421` · `alignPlayerForCombatGuard:434` · `holdCombatGuardInput:468` · `holdCombatActionBlockInput:478` · `releaseCombatActionBlockInput:488` · `submitCombatActionParadeIfOpen:499` · `submitCombatActionDefendOnce:539` · `restoreCombatGuardInput:574` · `BridgePlayerHumanDoAI:592` · `BridgeNpcOnDamage:1037` · `BridgeStartParadeEffects:1059` · `vobNameUtf8:1119` · `advanceVobHandleGeneration:1133` · `vobHandle:1142` · `invalidateLiveVobSnapshot:1174` · `liveVobPointers:1178` · `resolveVobHandle:1203` · `resolveVobHandleFresh:1216` · `resolveTrackedVobHandle:1223` · `BridgeWorldRemoveVob:1235` · `vobPosition:1247` · `distanceBetween:1251` · `BridgeTriggerOnTrigger:1262` · `BridgeMoverOnTrigger:1325` · `BridgeMobInterOnTrigger:1387` · `BridgeMobInterOnUntrigger:1457` · `codeMasterTriggeredSlaves:1523` · `BridgeCodeMasterOnTrigger:1541` · `BridgeCodeMasterOnUntrigger:1589` · `BridgeTriggerOnMessage:1637` · `BridgeMoverOnMessage:1696` · `unitHorizontalDirection:1767` · `vobSummary:1777` · `findVobByName:1807` · `boundedRequestInt:1814` · `boundedRequestFloat:1826` · `vobSearch:1837` · `vobHierarchy:1948` · `vobReference:1991` · `vobHandReference:1996` · `npcWeaponModeIsMelee:2009` · `npcWeaponModeIsDrawn:2013` · `npcHeldWeapon:2017` · `npcReportedWeapon:2030` · `npcHeldMeleeWeapon:2048` · `npcHasHostileCombatTarget:2060` · `inspectNpc:2064` · `dialogueInfosJson:2160` · `npcInspect:2188` · `npcSearch:2210` · `talentHitChanceIndex:2297` · `playerProgressionJson:2308` · `sampleLedgeAnimations:2377` · `samplePlayerControlFrame:2395` · `playerState:2424` · `playerCollision:2482` · `restorePlayerInput:2522` · `inputDiagnostics:2538` · `completePlayerControl:2553` · `finishPlayerControl:2678` · `processPlayerControlSettlement:2709` · `beginPlayerControl:2808` · `processPendingPlayerControl:3036` · `playerTeleport:3161` · `playerTurn:3213` · `beginScreenshot:3233` · `capturePendingScreenshot:3240` · `readMonitorSymbols:3334` · `beginMonitor:3347` · `processPendingMonitor:3446` · `stopDiagnosticWatch:3669` · `npcWatchSignature:3677` · `journalWatchSignature:3696` · `audioWatchSignature:3732` · `pumpDiagnosticWatch:3741` · `diagnosticWatchResponse:3816` · `waypointsInWorld:3905` · `waynetPathBetween:3923` · `waypointSummary:4006` · `waypointDetail:4014` · `waypointSearch:4035` · `waypointInspect:4061` · `waynetLocalGraph:4076` · `waynetNearest:4118` · `waynetCheck:4136` · `waynetRoute:4200` · `daedalusTypeName:4265` · `daedalusSymbolInfo:4279` · `daedalusSearch:4296` · `daedalusRead:4343` · `moverInspect:4393` · `triggerInformation:4431` · `triggerSearch:4495` · `triggerInspect:4545` · `mobInspect:4562`

### src/Lifecycle.ipp

`combatDodgeMovementMethod:21` · `combatActionInputMethod:25` · `combatActionPlayerDamagedSinceSubmission:127` · `combatActionPlayerDamagedByTargetSinceSubmission:137` · `activeMenu:160` · `activeMenuName:164` · `activeInformationManager:170` · `dialogueManagerInfoActive:175` · `dialogueManagerSessionActive:179` · `dialogueStatusViewActive:186` · `dialogueChoiceViewActive:191` · `dialogueEngineSessionActive:197` · `dialogueIsActive:202` · `conversationViewVisible:217` · `npcDialogueStatus:223` · `observeDialogueSession:246` · `dialogueTopicName:269` · `dialogueDescription:274` · `dialogueChoiceRows:279` · `dialogueViewLines:326` · `dialogueScreenTextLines:345` · `dialogueGameConversationTextLines:367` · `dialogueGameConversationSpeaker:393` · `dialogueGameConversationText:410` · `dialogueScreenText:428` · `dialogueViewText:444` · `dialogueViewTextSource:456` · `playerInventorySnapshot:466` · `runtimeEventCaptureMode:506` · `appendRuntimeEvent:540` · `resetHumanCombatTraceBaseline:576` · `humanCombatAnimations:580` · `recordPendingBlockAnimationPhase:597` · `recordHumanCombatTrace:627` · `recordNpcInspectionEvents:767` · `recordJournalReadEvents:825` · `recordCombatParadeEffect:881` · `recordResolvedNpcDamage:921` · `recordPendingCombatActionCompletion:1010` · `updatePendingCombatDodgeObservation:1125` · `processPendingCombatDodgeObservation:1187` · `damageHistoryResponse:1191` · `combatControlsBlocked:1208` · `combatNpcSummary:1217` · `combatStateResponse:1254` · `combatTacticsSummary:1322` · `combatControllerSnapshot:1337` · `combatBlockTriggerPhase:1387` · `finishCombatController:1394` · `planAdaptiveApproachRoute:1501` · `adaptivePlayerRouteRemainingDistance:1639` · `adaptiveRouteRemainingDistance:1651` · `adaptiveRouteWaypointTolerance:1664` · `combatEngageResponse:1680` · `controlKeysDown:1835` · `combatStatusResponse:1842` · `combatCancelResponse:1876` · `combatActionResponse:1890` · `processPendingCombatAction:2096` · `isIncomingAttackFightMove:2273` · `isAdaptiveThreatToPlayer:2286` · `pruneAdaptiveThreatPool:2291` · `adaptiveThreatPriority:2308` · `registerAdaptiveThreatTarget:2318` · `countNearbyHostileAttackers:2375` · `calculateGroupRetreatHeading:2395` · `eventManagerOwnsCombatBlockMessage:2423` · `submitCombatBlockMessage:2440` · `combatGuardMessageSubtype:2504` · `combatGuardMessageSource:2514` · `observeCombatBlockMessage:2519` · `cancelQueuedCombatMessage:2539` · `startAdaptiveDodge:2573` · `observeCombatTargetAiFrame:2606` · `isPlayerCombatActionInProgress:3128` · `combatFightMoveKind:3149` · `combatPlayerWeaponClass:3180` · `combatEnemyClass:3191` · `combatAdaptiveAttackKey:3198` · `adaptiveRetarget:3207` · `submitAdaptiveAttack:3332` · `dispatchRecoveryCounterAtTargetAiFrame:3351` · `runAdaptiveCombatTick:3415` · `processPendingCombatController:3721` · `captureLifecycleSample:4186` · `sampleLifecycleEvents:4225` · `processPendingNpcInteraction:4331` · `processPendingDialogueAdvance:4383` · `processPendingVobInteraction:4465` · `gameWindowActive:4538` · `gameHasKeyboardFocus:4547` · `restoreKeyboardFocus:4554` · `gameStateResponse:4560` · `menuStateResponse:4638` · `menuListResponse:4664` · `findMenuItemById:4695` · `requireMenuControl:4713` · `menuSelectResponse:4720` · `menuOpenResponse:4742` · `menuBackResponse:4794` · `saveInfoJson:4806` · `activeSavegameManager:4819` · `storeSaveOperation:4823` · `operationId:4837` · `requireSaveOperations:4849` · `updatePendingSaveLoad:4856` · `saveCreateResponse:4895` · `saveLoadResponse:4959` · `saveListResponse:5064` · `saveInspectResponse:5084` · `saveStatusResponse:5101` · `dialogueStateResponse:5118` · `dialogueChoicesResponse:5175` · `classIsOrDerives:5183` · `requireDialogueControl:5190` · `requireWorldInteractions:5197` · `requireInteractivePlayer:5204` · `requireActiveTrade:5217` · `requireVobHandle:5235` · `dialogueSelectResponse:5243` · `dialogueAdvanceResponse:5305` · `npcInteractResponse:5352` · `vobFocusResponse:5393` · `vobInteractResponse:5411` · `itemPickupResponse:5458` · `inventoryListResponse:5487` · `inventoryUseResponse:5516` · `inventoryActionResponse:5570` · `tradeStateResponse:5650` · `inventoryItemAmount:5695` · `tradeContainerItemAmount:5708` · `tradeSourceContainer:5721` · `tradeSourceView:5727` · `unpackTradePlayerInventory:5733` · `tradeItemsResponse:5740` · `tradeTransferResponse:5793` · `tradeCommitResponse:5911` · `tradeCancelResponse:5961` · `journalReadResponse:6125` · `eventsReadResponse:6167` · `dialogueHistoryResponse:6202` · `eventsStartResponse:6206` · `eventsStopResponse:6239` · `testSetupLedgerJson:6255` · `testSetupInvItem:6263` · `testSetupInvAmount:6267` · `testSetupRemoveItems:6284` · `testSetupInsertItem:6324` · `testSetupItemSymbol:6337` · `testSetupAllowedSymbol:6354` · `testSetupAllowedIntSymbol:6377` · `testSetupRestore:6381` · `testSetupResponse:6497`

### src/NavigationRuntime.ipp

`navigationVec:92` · `navigationHorizontal:93` · `navigationGround:97` · `navigationDoorUsable:110` · `navigationClosedDoor:119` · `navigationSegment:131` · `navigationPointOccupied:188` · `navigationToward:199` · `clearNavigationState:207` · `sampleNavigationObstacles:217` · `beginInteractionApproach:266` · `stepInteractionApproach:285` · `retryInteractionApproach:322` · `reportNavigationGoal:338` · `retryNavigationArrival:345` · `confirmNavigationInteraction:357` · `appendNavigationResult:373` · `buildNavigationGraphSlice:410` · `prepareNavigationGraph:432` · `navigationConnectors:443` · `navigationWaypointPosition:461` · `checkNavigationLinks:476` · `scheduleNavigationReplan:540` · `excludeFailedNavigationLink:549` · `planNavigation:562` · `navigationBlockedReason:619` · `stepNavigationDoor:627` · `abandonNavigationPath:706` · `navigationFloorBelow:725` · `nextNavigationLedge:736` · `continueNavigationLedge:755` · `faceNavigationLedge:769` · `beginNavigationLedge:786` · `stepNavigationLedge:810` · `beginNavigationControl:901` · `processNavigationControl:1005`

### src/Plugin.ipp

`initializeRuntimeHealth:58` · `healthTick:79` · `runtimePerfFrequency:177` · `runtimePerfCounter:186` · `addRuntimePerfSample:192` · `addNavigationUpdateHistogram:204` · `recordRuntimePerfSample:213` · `recordRuntimePerfDuration:226` · `resetRuntimePerfFight:256` · `recordRuntimeFrameSample:261` · `runtimePerfAggregateJson:296` · `recordRuntimePerfAsync:306` · `runtimePerfAsyncAggregateJson:322` · `runtimePerfDatasetJson:335` · `runtimePerformanceSnapshot:393` · `bridgeSettings:439` · `unixTimeMs:450` · `validSymbolName:460` · `validDirectoryName:468` · `readBridgeSettingsFromDisk:478` · `bridgeSettingsLoadWorker:590` · `loadBridgeSettings:608` · `exchangeDirectory:643` · `transcode:648` · `vec:675` · `readVec:679` · `isIntegerScalarSymbol:842` · `safeErrorText:847` · `materialJson:856` · `className:868` · `rayResult:874` · `characterSupport:896` · `subVec:929` · `crossVec:930` · `dotVec:933` · `normVec:934` · `cameraLookAt:939` · `matrixJson:948` · `requestFileMatches:986` · `publishBridgeResponse:1001` · `bridgeResponseWriteWorker:1035` · `processPendingBridgeResponseWrite:1053` · `queueResponse:1125` · `queueError:1137` · `processPendingCancelMarkerCheck:1144` · `requestCancelled:1155` · `checkRequestControl:1197` · `requestDeadline:1203` · `startRayBatch:1218` · `startSurfaceGrid:1233` · `processPendingScan:1253` · `currentWorld:1327` · `worldIdentityName:1329` · `releaseCameraOverride:1340` · `observeWorldChange:1372` · `bridgeCapabilities:1392` · `validRequestId:1485` · `bridgeRequestReadWorker:1494` · `bridgeCancelMarkerCheckWorker:1565` · `bridgeBackgroundFileWriteWorker:1586` · `writeHookHeartbeat:1643` · `processRequest:1680` · `pumpBridgeRuntime:2169` · `BridgeLoadGame:2244` · `BridgeLoadSavegame:2248` · `BridgeCameraActivate:2269` · `BridgeRenderBlit:2285` · `BridgeMenuHandleFrame:2326` · `BridgeMenuRender:2351`

### src/ScriptDiagnostics.ipp

`scriptTraceMicros:16` · `stopScriptTrace:21` · `scriptFunctionPosition:30` · `BridgeParserDoStack:41` · `pumpScriptTrace:73` · `scriptTraceResponse:112`

### src/VisualDiagnostics.ipp

`visualCameraObservation:3` · `appendVisualMaterials:57` · `collectVisualFacts:75` · `visualMonitorSignature:206` · `visualFindingsJson:220` · `visualAnimationLookup:228` · `visualExpectation:254` · `visualDiagnostics:291`

### src/combat/AutonomousCombat.cpp

`toString:8` · `toString:22` · `toString:39`

### src/combat/CombatControllerCore.cpp

`evaluateTerminal:7` · `toReasonString:20` · `isSuccessfulTerminal:34` · `isNoProgress:46` · `registerDistanceProgress:52` · `isTargetHealthProgress:61` · `scanPlayerHits:65`

### src/combat/CombatTactics.cpp

`attackPhaseOf:10` · `isThreatening:20` · `isBusyMove:24` · `toString:44` · `classifyDistance:61` · `profileFor:69` · `toString:90` · `decide:106` · `targetScore:176` · `selectTarget:186` · `shouldKeepAdaptiveGuard:233` · `shouldPromoteAdaptiveDefendToParade:237` · `shouldDodgeOutsideGuardRange:243` · `isPlayerParadeEffectAttributableToDefense:248` · `isAdaptiveThreatToPlayer:256`

### src/gameplay/BodyState.cpp

`describeBodyState:24` · `bodyStateMatchesExpectation:49`

### src/navigation/Follow.cpp

`toString:7` · `analyzeEscort:35`

### src/navigation/LocalAvoidance.cpp

`finite:10` · `avoidMovingObstacles:15`

### src/navigation/LocalPlanner.cpp

`horizontal:8`

### src/navigation/NavigationCoordinates.hpp

`waypointOriginHeight:10` · `bodyProfile:37` · `onAuthoredEdge:51` · `clearsObstacle:59`

### src/navigation/RoutePlanner.cpp

`distance:11` · `distanceToSegment:17` · `planRoute:48` · `planAlternatives:110` · `routeOverlap:133` · `slopeDegrees:204` · `classifyTerrain:209` · `toString:222`

### src/navigation/RouteSupervisor.cpp

`undirectedKey:42` · `toString:45` · `toString:54`

### src/visual/ResourceName.hpp

`validResourceName:9`

### src/visual/VisualFindings.cpp

`visualExtension:10` · `visualKind:18` · `analyzeVisual:28` · `toString:86`

### tests/Compare-DevBridgeSnapshots.ps1

`Read-JsonHashtable:10` · `Add-FlatValue:16` · `Convert-PathPattern:40` · `Test-PathRule:45` · `Test-NumericValue:52` · `Get-PathTolerance:62`

### tests/Invoke-AdvancedAutomationTests.ps1

`Save:10` · `Check:15`

### tests/Invoke-AutomatedTestingContractTests.ps1

`Write-Json:7` · `Check-Exit:12`

### tests/Invoke-BackwardCompatibilityTests.ps1

`Invoke-Bridge:17` · `Assert-True:66` · `ConvertTo-PsLiteral:70`

### tests/Invoke-ClientLockTests.ps1

`Start-Client:17` · `Read-TestRequest:34`

### tests/Invoke-ClientRecoveryTests.ps1

`Assert:17` · `Get-NowMs:19` · `Wait-Until:20` · `Start-Script:27` · `Start-Client:38` · `Wait-Client:42` · `Path:48` · `Exists:49` · `Read-Json:50` · `Write-Json:51` · `Receive-Request:53` · `Publish-Response:60` · `Complete-Request:65` · `Assert-Refused:73` · `Assert-ExecutedOnce:77` · `New-Exchange:78` · `New-AbandonedLock:84`

### tests/Invoke-MockProtocolTests.ps1

`Start-MockBridge:16` · `ConvertTo-PsLiteral:81` · `Invoke-Client:85`

### tests/Invoke-MultiSlotBaselineTests.ps1

`Write-JsonFile:10` · `Run-Suite:13`

### tests/Invoke-NpcInspectCompatibilityRuntimeTests.ps1

`Invoke-NpcQuery:6`

### tests/Invoke-PlayerControlTests.ps1

`Invoke-Bridge:27` · `Assert-True:62` · `Invoke-CancelledMovement:66` · `Invoke-DeadlineDuringSettlement:172`

### tests/Invoke-RuntimeSmokeTests.ps1

`Invoke-Bridge:26` · `Assert-True:64` · `Record-Pass:68`

### tests/Invoke-SequenceRunnerValidationTests.ps1

`Invoke-Validation:16` · `Invoke-Runner:28`

### tests/Invoke-SequenceV2Tests.ps1

`Check:13` · `Write-Text:16` · `Invoke-Runner:17` · `Reset-Mock:61` · `Seq:62` · `Run:63` · `Validate:69`

### tests/Invoke-SessionWatcherTests.ps1

`Stop-OwnedFakeGameProcess:15`

### tests/Invoke-SnapshotComparisonTests.ps1

`Write-TestJson:8` · `Invoke-Comparison:14`

### tests/Invoke-TestSetupInventoryRuntimeTests.ps1

`Invoke-SetupTestRequest:11` · `Get-TestItemCount:17`

### tests/Invoke-TradeRuntimeTests.ps1

`Invoke-TradeRequest:16`

### tests/New-DevBridgeStateSnapshot.ps1

`Invoke-Bridge:18` · `Read-Paged:47`

### tests/cloud/AutonomousCombatTests.cpp

`check:15` · `foeInReach:23` · `viewWith:35` · `swing:43` · `testNoFoe:48` · `testApproachAndTurn:56` · `testSideBlowKeepsAction:71` · `testForwardChainNeedsSkill:90` · `testCommitDistance:104` · `testStyleFollowsResults:113` · `testLostPress:136` · `testChain:145` · `testDefence:169` · `testDefenceOptions:202` · `testNeverInterruptsOwnBlow:217` · `testCounterattack:232` · `testGroup:239` · `testRanged:259` · `testMagicReleasesAction:277` · `main:294`

### tests/cloud/BodyStateTests.cpp

`check:9` · `main:15`

### tests/cloud/CombatControllerCoreTests.cpp

`check:18` · `baseInputs:26` · `testNoTerminalWhenHealthy:39` · `testTerminalOrder:43` · `testUnconsciousOnlyForTargetNeutralized:65` · `testHitConditions:74` · `testNoProgressBoundary:89` · `testDistanceProgress:96` · `testHealthProgress:107` · `testHitScan:113` · `testReasonStrings:136` · `main:147`

### tests/cloud/CombatTacticsTests.cpp

`check:14` · `baseInput:19` · `testPhases:29` · `testDistanceBands:40` · `testBasicDecisions:49` · `testDefence:62` · `testComboAndCounter:96` · `testRepositioning:123` · `testTargetSelection:141` · `testAdaptiveRetargetPolicy:176` · `testDeadlock:239` · `testStrings:257` · `main:263`

### tests/cloud/CombatTargetRetargetRegressionTests.cpp

`main:9`

### tests/cloud/ResourceNameTests.cpp

`main:4`

### tests/cloud/ScriptTraceTests.cpp

`check:9` · `main:15`

### tests/cloud/VisualFindingsTests.cpp

`check:10` · `has:14` · `healthy:18` · `main:26`

### tests/navigation/FollowTests.cpp

`check:10` · `main:16`

### tests/navigation/LocalAvoidanceTests.cpp

`check:8` · `sweptMargin:15` · `main:26`

### tests/navigation/LocalPlannerTests.cpp

`check:9` · `clearSegment:12` · `main:22`

### tests/navigation/RoutePlannerTests.cpp

`check:11` · `diamond:19` · `testShortest:27` · `testBlocking:37` · `testDirected:51` · `testTruncation:61` · `testAlternatives:71` · `testTracker:84` · `main:139`

### tests/navigation/RouteSupervisorTests.cpp

`check:10` · `grid:16` · `key:28` · `simulate:39` · `main:69`

### tests/test_devbridge_read_example.py

`run_example:17` · `test_success:27` · `test_engine_error_is_preserved:30` · `test_invalid_or_inconsistent_reply:35`

### tools/Package-ApiAccessibility.ps1

`Hash-Bytes:24` · `Read-Entry:27` · `Write-Entry:33`

### tools/Package-Navigation.ps1

`Get-BytesHash:34` · `Read-ZipEntry:35` · `Resolve-PackageLinks:37` · `Write-ZipEntry:50`

### tools/check-api-contract.mjs

`validate:34`

### tools/generate-api-schemas.mjs

`requestSchema:47`

### tools/native-contract.mjs

`inspectNative:4`
