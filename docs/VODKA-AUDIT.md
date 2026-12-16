# VODKA 0.7.3 functional audit against 4PlayersCoop v1.1.0

Local review, 2026-12-15. Product base 7ce334b, candidate 6ff9b84 on
vodka-p1-p2, host coop-camera-v3 and plugin formation-spawn. Sign-off pending.
See [portable setup](VODKA.md) and [controls](../CONTROLS.md).

## Evidence and limits

The installed host, core, ASI, NativeDB and three patches matched local.json.
The product uses the same menu, camera geometry and input bridge as the release.
The shared plugin now passes formation coordinates to the creation request,
checks coordinate dispatch and skips the first teleport. This also affects a
new LARP build. The published LARP binaries remain unchanged.

| Area | Evidence | Open check |
| --- | --- | --- |
| Physical input | One USB DualShock 4 and keyboard in game. Rust tests cover simultaneous simulated pads, slot order and motor targets. | Two independent controllers, reconnect, reversed roles and four physical devices. |
| Camera and menu | Player confirmed dynamic framing. SHVI logged scene, heading and frustum updates. | Solo toggle, last removal, vehicle transitions, F8 vs F10, Testing handoff. |
| Creation and removal | Four active together. Player confirmed P3 removal. Pinned-task tests cover late and failed creation. | Retry latency, same-slot reuse and team reunion. |
| Vehicles | Mock seat selection covers driver, passenger, occupied, reserved and full vehicles. | Actual entry, concurrent steering and exit in both roles. |
| Recovery | Mock downed, respawn and removal cases pass. | Manual and automatic revival, P1 respawn and retained assignments. |
| HUD and preferences | Automated bars, ammo, friendly fire and device file tests. HUD logged four slots. | Visual output, item sharing, persistence after restart and restore. |
| Appearance | Mock source selection and prompt checks. | Story swap and NPC borrowing on a disposable session. Beta limitations from v1.1.0 apply. |
| Performance | Frame window below. | Controlled runs with identical route, settings and warm cache. |
| LARP | Stock plugin regression passed. | Updated shared plugin on LARP in game. |

Host differences include F8 reserved for COOP, VODKA settings via F10, disabled
adaptive effects and no custom first-person FOV override during COOP. Data lives
in data/coop-input.cfg and coop-runtime/shvi/coop.ini. The portable launcher
differs from the release launcher. The legacy clones setting remains ignored.

## Reproducible checks

- Re-ran both release110/plugin/Release/coop_regression.exe and the candidate
  probe/build/spawn/plugin/Release/coop_regression.exe outside the game. Both passed.
- Historical release110 retained 12 core passes and one plugin pass. Re-ran
  13 candidate core tests including the extra overlay_warp_idle, all passed.
  Use ctest --test-dir probe/build/perf/core -C Release -R "^(shvi_tests|trainer_logic|overlay_warp_.*)$".
- Existing candidate logs in probe/build/hid-tests.log and camera/tests.log
  show 177 input passes (three hardware cases skipped by default), a separate
  connected HID bridge pass and six first-person FOV passes.
- Offline results cover selected suites. They cannot establish frame pacing,
  engine scheduling or save continuity in game.

## Last session

Portable coop-runtime/play-coop-20261215-171811.{err,shvi}.log.
SHVI timestamps are local (UTC-3). Host timestamps are UTC.

- P2 ready at 17:19:46.124. One request exhausted retries from 17:19:47.866
  to 17:20:01.126 (13.26 s). The failed log line lacks a slot identifier.
  P4 ready at 17:20:05.053, P3 at 17:20:17.587. Both initialized unassigned.
  The host reported at most one physical controller. Four active slots were
  logged at 17:20:17.588. The player later reported removing P3.
- Group host reports by timestamp from 20:20:23 through 20:24:45 UTC, after
  all slots became active. Median of 52 reported FPS values was 24.5
  (range 22.9 to 25.7). One reporting window exceeded 100 ms between
  presents, peaking at 162.3 ms near 17:21:57 local. Removal time is unknown.
  This interval cannot isolate four-player overhead or establish a regression.
- The retry budget predates the port. Reunite, revival and appearance changes
  still use SET_ENTITY_COORDS on other paths. No stall was observed there
  in this evidence. Test separately before changing shared behavior.
