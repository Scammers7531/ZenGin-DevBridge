[🇵🇱 Polski](VISUAL-AUDIO-DIAGNOSTICS.md) | [🇬🇧 English](VISUAL-AUDIO-DIAGNOSTICS.en.md)

# Visual, audio and resource diagnostics

`music.playing` contains the raw result of `zCMusicTheme::IsActive()` for the theme returned by `GetActiveTheme()`. It can be `false` for a recognized theme and does not establish whether music is audible. `null` means no theme was available. Theme and zone changes are separate observations.

The v0.7.0 extensions run on the game thread and provide read-only observations. They do not load assets for diagnostics, play sounds or change rendering. Results describe the state available at the time of the request.

## Responsiveness

`Get-DevBridgeRuntimeHealth.ps1` reads local window and IPC state and a plugin activity snapshot without calling ZenGin. The snapshot reports the age of the last render hook entry, menu handling, pump start and end, and file-worker activity. Fields are sampled independently and can change between reads. An unavailable snapshot means unknown state. An active pump does not establish an engine hang. Engine-busy state remains unknown. The client does not retry mutations with an unknown outcome.

## Reads

| Command | Scope |
| --- | --- |
| `visual_diagnostics` | `inspect` reads visuals, bounds, transforms and available model, animation and material data. `scan` supports result, time and area limits. |
| `resource_diagnostics` | Checks up to 16 logical asset names through VDFS. It does not confirm content validity or use. |
| `audio_diagnostics` | Reads a bounded list of active Miles backend sounds and the music theme and zone state. Audibility remains unconfirmed. |
| `monitor` | `target_type: visual` observes a named VOb, `audio` observes sounds and music, and `resource` checks the supplied names. Changes enter the bounded event buffer. |

```powershell
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command visual_diagnostics -PayloadJson '{"mode":"inspect","name":"PC_HERO","animation_name":"S_WALK","trace_occlusion":true}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command resource_diagnostics -PayloadJson '{"names":["HUMANS.MDS","HUMANS.MDL"]}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command audio_diagnostics -PayloadJson '{"limit":16}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"start","target_type":"audio","duration_ms":5000,"interval_ms":250,"max_changes":20}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"read"}'
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $gameRoot -Command monitor -PayloadJson '{"action":"stop"}'
```

`animation_name` checks loaded prototypes. `animation_details` reports frame, ID, layer and channel data. Availability in a prototype and an active channel are distinct observations. `expected_visual`, `expected_animation`, `expected_effect` and `expected_center_in_viewport` add evidence-based expectation results. `expected_sound` works with `audio_diagnostics`.

Example sequences are in `tests/sequences/visual-audio-readonly.json` and `visual-audio-observe.json`. The latter requires an isolated, controllable world and explicit movement permission. The `visual-audio-observe-suite.json` suite can run with confirmed baseline restoration as described in the [automation guide](AUTOMATED-TESTING.en.md).

## Interpretation and cost

Existence in VDFS does not establish validity, loading or use. Names must be simple filenames with a supported extension. Paths, wildcards and device names are rejected.

Center projection describes the object's position relative to the camera image. The read includes camera position and direction, distance and bounding-corner samples. Corners cannot establish visibility of the entire object. Optional `trace_occlusion` checks a ray to the center against static geometry. `last_time_drawn_raw` is a raw engine value. `actually_visible` remains null. A screenshot can provide additional evidence.

Sound observation means an entry in the Miles backend list. Absence does not prove that no sound is playing. A call, active state and audibility are separate stages. Sampling can miss short events. `audio.sound_observed_started` and `audio.sound_observed_ended` describe changes to the observed list, not confirmed audio output.

The visual monitor accepts a name in `target` or a current `target_vob_id`. The `visual.effect_observed_started` and `visual.effect_observed_ended` events describe sample changes. A disappearing handle does not establish why an effect ended. A sound's `source_vob_id` is available when its source already has a registered handle.

A monitor with `action:start` runs in the background for at most 30 s. Visual and audio intervals are at least 250 ms and resource intervals at least 1000 ms. The change buffer holds at most 64 entries. `action:read` reads changes and `action:stop` stops observation. `exists_virtual` and `exists_physical` report separate VDFS results. The particular archive source remains null. Scanning has `max_scanned`, `limit`, `budget_ms` and `cursor` limits. The engine's initial VOb enumeration is synchronous and cannot be interrupted by the budget. `budget_ms` therefore limits only the analysis of the objects, and `enumeration_ms` reports the enumeration time separately. Use `center` and `radius` to limit object analysis. Run costly diagnostics only for the required measurement.
The `visual-audio-negative.json` sequence intentionally checks a false expectation. With diagnostics available, it should return `FAIL` with an assertion failure. It checks failure classification.
