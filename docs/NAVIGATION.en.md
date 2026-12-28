[🇵🇱 Polski](NAVIGATION.md) | [🇬🇧 English](NAVIGATION.en.md)

# Autonomous navigation

## Version v0.9.0

Waypoint targets are compared with the player model origin using its measured
height above the ground. Projection requires valid ground hits near the
waypoint and the player.

The client also sends cancellation after the plugin has read the request file.
If no response arrives, the outcome remains unconfirmed.

The hybrid design and limitations are described in the [research report](archive/v0.9.0/V0.9.0-NAVIGATION-RESEARCH.en.md).
The controller predicts short movements of active NPCs. `navigation.obstacle_samples`
and `navigation.avoidance_steps` count samples and avoidance updates.
`navigation.observed_traversal_states` contains sampled jump, climb, swim and dive
states. A state does not establish traversal. A persistent moving obstacle can
produce `dynamic_obstacle`. The controller does not activate ladders.

A closed door on the route is a passage, not a wall. With
`allow_world_interactions` enabled, the controller opens it through the same
native interaction as `vob_interact`. The phase is then `opening_door`. A locked door requires its key.
Without it the controller looks for another way and, if none exists, ends with
`door_locked`. It does not pick locks or bypass story locks. The
`navigation.passage` field describes the last door, including
`required_key_instance`, and `navigation.doors_opened` counts opened doors.
Opening and passing two doors with a key was confirmed in the game, as was the
`door_locked` result without the key. The `passage.locked` field reports the
state at the moment the door was detected.

When the ordinary way fails and the goal is higher, the controller looks for the
edge of the goal's floor. It handles height differences from 50 to 320 units and
goals up to 700 away. It walks to the foot of the wall and climbs only after the
engine confirms that the edge can be reached. It uses the same jump as
`player_move` with `native_jump:"standing"`. The phases are `finding_ledge`,
`approaching_ledge` and `climbing_ledge`. `navigation.ledges_climbed` counts
climbed edges, and `navigation.rejected_ledges` lists rejected places with a
`state` field: `not_reached`, `not_offered` or `not_climbed`. The controller does
not jump down from edges or across gaps. Climbing does not apply to following or
to targets given by `vob_id`. It is experimental: in some places it ends with
`navigation_blocked`.

If a standing NPC blocks the way for more than 1.5 seconds, the local planner
finds a way around it. `navigation.obstacle_detours` counts these attempts, up to
three. `navigation.goal_occupied` means that the goal point lies inside an object
such as a tree stump. The controller then stops beside it within `tolerance`. A
tolerance that is too small ends with `navigation_blocked`. Bodies lying on the
ground are not obstacles.

After the input is released the character can still move and leave `tolerance`.
The controller then returns to the goal, at most twice, as counted by
`navigation.arrival_corrections`. It judges the final position with the same
tolerance. If the attempts are not enough, the result is `target_overshot`. The
correction does not apply to following or interactive targets.

The initial-overlap escape requires actual overlap. For other obstacles each
candidate direction must preserve clearance along the predicted trajectory.

See the [v0.9.0 validation report](archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md) for results and limitations.

The `player_navigate` command moves the player using ordinary input. It requires
`allow_player_control:true` in the local configuration. The protocol remains version 1.
Existing commands retain their contracts.

## Examples

```json
{"command":"player_navigate","target":[1200,900,4500],"mode":"auto","duration_ms":90000}
```

```json
{"command":"player_navigate","waypoint":"NW_CITYHALL_UPSTAIRS_01","mode":"waynet"}
```

```json
{"command":"player_navigate","vob_id":"w2-v1","follow":true,"tolerance":250,"follow_start_distance":450,"duration_ms":30000}
```

Provide exactly one of `target`, `waypoint`, or `vob_id`. A VOb identifier
belongs to the current world. `follow` requires an NPC identifier. `mode` accepts
`auto`, `direct`, or `waynet`. Automatic mode tries WayNet for longer trips
and handles short segments locally. An interactive target uses its free
interaction position when the engine provides one. Otherwise, the controller
checks a bounded set of positions around the object using its orientation,
ground and walkability. It can retry from another side. The `interaction_ready`
reason means the engine confirmed readiness after stopping. `target_reached`
and `target_distance` still describe reaching the positional tolerance. Arrival
does not trigger interaction or dialogue. Check readiness with the corresponding
command before interacting.

`duration_ms` ranges from 1000 to 175000 ms, and the IPC deadline also limits
the request. `tolerance` ranges from 30 to 600 units. Following stops movement
inside the tolerance and resumes when `follow_start_distance` is exceeded.
Cancellation uses the request cancellation marker. The response includes
positions, a reason, `input_released`, and a `navigation` object containing
the phase, replan and detour counts, and geometry probe count.

`follow_completed` only means that the following time has passed. The fields of
the `navigation` object show how well it went: `follow_in_band_ms` gives the time
during which the distance did not exceed `follow_start_distance`,
`follow_target_present_at_end` whether the target was there at the end, and
`follow_distance_at_end` the last distance or `null`.

## Algorithm and limitations

The WayNet graph is built in batches across successive updates. The Dijkstra planner considers several
possible graph entry and exit points. WayNet edges were laid
out by the world author, so only a lack of movement establishes a block on them.
Outside the graph the controller uses rays at body height, measured from the feet
with the native step height, and ground samples. On detecting an obstacle, the controller
uses local A* search on a bounded grid. It checks transitions with rays across
successive updates. A progress monitor detects sustained route deviation.
It follows shortcuts in which the controller skips an intermediate point because
the next one is already directly reachable.
On failure it can
exclude an edge and replan. There is no global walkability mesh. Rays do not
simulate the full character collision shape or animations. Narrow passages,
moving obstacles, doors, ladders, steep slopes and multiple floors can require
separate interaction or end without a route. Apart from doors, the controller
does not activate objects.

Combat, damage, dialogue, target loss and world changes interrupt movement.
After interruption the client can send a new request. Automatic resumption
after combat or dialogue is unavailable. The `navigation_tick` and
`navigation_geometry` counters appear in the `combat_status` performance data.
The `local_expanded` field counts cells expanded in local searches.
The `position_samples` field contains up to 100 position samples taken about
every 2 seconds, with elapsed time since the request began. The `steering`,
`heading`, `phase` and `movement_requested` fields describe the steering point,
character orientation, phase and movement request at the sample time. The first
sample can contain a zero steering point before movement begins.
Exhausting the local budget returns `navigation_blocked` without deciding reachability
in the entire world. Runtime results and known limitations will be recorded
in the version report.

If the player fails to move at least 30 horizontal units within 8 seconds of
steering, the controller tries another WayNet entry if its replan budget permits.
Otherwise it ends the request with `navigation_blocked`. Changing a
detour waypoint does not reset this measurement. `navigation.stall_detected`
reports a stall even if the controller attempts another WayNet route.
Waiting while following resets the measurement.

The engine interaction position is queried within 300 units of the object.
A selected detour remains active until its point is reached or lack of progress
is detected. Check interaction readiness separately.

If the engine cannot supply a free position, the controller samples candidates
using the ground and the player's height above it. The search is spread across
updates and bounded by an attempt limit. This does not confirm interaction
readiness. Repeated detours
without an improvement in distance can trigger replanning.
`navigation.detour_loop_detected` reports this kind of loop. Some multi-level
passages and enclosed spaces remain inaccessible.

After an unstable stop, object approach may select another position and resume
movement within the attempt limit. `settlement_max_horizontal_step` and
`settlement_max_vertical_step` report the largest displacement between samples
of the last settling phase, in world units. Engine readiness does not guarantee
interaction success. Check the result of the separate interaction command.

## Update timing

`combat_status` exposes disjoint `navigation_update.histogram_us` buckets.
Differences between counters before and after a route provide an upper bound
for p95 update time in microseconds. The `gt_1000us` bucket does not give an exact p95.

## Connection checks with the WayNet

The controller projects intermediate WayNet points to the hero model
origin height. Graph connection checks are spread across bounded portions on
the game thread. When the nearest points lack a direct connection, the
controller checks a wider, still bounded candidate set. Raycasts approximate
the corridor and do not prove traversability of the entire route.

The optional `last_geometry_failure` navigation result contains `reason`,
`from` and `to` for the last recorded rejected segment. An absent field means
no rejection was recorded. Results and limitations are in the
[validation report](archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md).