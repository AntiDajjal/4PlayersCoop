# VODKA 0.7.3 local migration log (historical)

> **Historical note:** This file records the pre-v2.0.0 local VODKA v0.7.3 port and validation checks using `scripts/build-vodka.py`. For the official **v2.0.0** player setup, build pipeline, and release changes, see [README.md](../README.md), [BUILD.md](../BUILD.md), and [CHANGELOG.md](../CHANGELOG.md).

This local Windows x64 lab workflow started from 4PlayersCoop v1.1.0.
Use an independent portable test installation with its own data, cache, bindings
and launcher configuration. The game directory still points at the installed title.
Keep the normal VODKA launcher closed while running COOP.

## Build

From the product worktree, use Python 3.11+, Rust 1.98.1 MSVC x64, a VS 2022 x64
developer shell with CMake/CTest and Windows SDK 10.0.22621.0 with DXC.
The CPU must support x86-64-v3. Keep both official ZIPs in the same directory.
Start with a fresh test portable. The recipe creates probe/build/vodka-local
and probe/build/vodka-core and refuses to overwrite an existing build.

~~~powershell
python -B scripts/build-vodka.py <vodka-repo> <official-v1.1.0-Windows-x64.zip> <portable-test-folder>
~~~

The script exports VODKA bd9b7c28d36625fc541f960445a4099ea6f001ff from Git
and applies the consolidated `patches/vodka-v0.7.3-coop.patch`.
The VODKA patch registers the hook, reserves F8, publishes independent physical
samples before merging, routes P1's input and motor target, and suppresses
keyboard/mouse emulation when the plugin requests a pad or mute. The portable
reads XInput and native PlayStation HID. Adaptive effects remain disabled.
Use the physical DualShock 4 directly. Avoid exposing its virtual Xbox copy
at the same time. Live devices retain their slots while another disconnects.
The NativeDB and initial INI come from the Windows ZIP. The VODKA recipe
adds patches/shvi-idle-overlay.patch to the published SHVI source and builds
the DLL locally. It also builds the ASI from this worktree and runs coop_regression. The INI is
editable. Component hashes and patch origins are in coop-runtime/local.json.

## P1 frame time comparison

Run Play-VODKA-Control.cmd first, exit fully, then Play-VODKA-Coop.cmd.
These use the same x86-64-v3 host (fat LTO, one codegen unit), data, settings,
cache and native controller support. Control leaves hosted SHVI disabled.
The COOP input route is only active in the modded run. Jugar VODKA.cmd
remains the original launcher.

Load the same save, wait 30 seconds and follow the same 90-second route with
P1 alone. Keep F8 closed and use the same device. Record any hitch times.
If needed repeat in reverse order to check cache warming. After the timed
run, verify F8 opens, P2 can join and the menu still draws after closing it.

Compare play-control-*.err.log against play-coop-*.err.log in coop-runtime.
Use the same gameplay window and compare frame intervals and hitches above
100 ms, not loading screens. Check GPU waits, preparation and texture pressure.
COOP also saves play-coop-*.shvi.log on exit. The coop perf lines report
overlay submissions, idle skips and CPU elapsed microseconds for DrawFrame
and script callbacks/scheduler plus publishing. Overlay peak is cumulative.
Script peak resets at each report. These are wall times, not GPU execution times.

## Manual acceptance

1. Run Jugar VODKA.cmd in the test portable. Confirm the intended save and
   location in Story Mode. Quit the title and launcher completely.
2. Connect two controllers. Play-VODKA-Coop.cmd --check reports isolated
   paths without starting the title. Double-click Play-VODKA-Coop.cmd to play.
3. In free roam press F8. Use arrows, Enter and Backspace to select P1 >
   Device > Controller 1, P2 > Create P2, then P2 > Device > Controller 2.
   For a single DualShock 4, select P1 > Device > Keyboard before creating
   P2, then P2 > Device > Controller 1. A device marked P1 is reserved.
   Use the connected slots if numbered differently. Close with F8.
4. Walk with controller 1 alone, then 2 alone, then both in opposite directions
   briefly. Only the assigned character should respond. Release one stick and
   keep moving the other. F8 should leave vehicle auto-centering unchanged.
5. Optionally unassign P2, give P1 the second controller and P2 the first,
   then repeat. Reconnect P2 and verify its slot before moving. Remove P2
   from the menu. Quit and use Jugar VODKA.cmd to return to single player.

Check coop-runtime/play-*.err.log for hosted startup and COOP input changes,
play-*.out.log for host output, and coop-runtime/shvi/shvi.log for
"story_probe: shared LARP input ready". Host slots in the log are zero-based.
The settings file data/coop-input.cfg belongs to the portable profile.
The two launches share this test profile and cache. The stock host ignores COOP.
The first XInput-only build loaded the plugin and spawned P2 but missed a
USB DualShock 4. The player confirmed movement after the HID fix.

## Dynamic camera check

VODKA redirects the scene camera call for its first-person field of view
override even in third person. SHVI checks the original call before installing
the shared camera. The COOP launcher leaves that call intact for SHVI.
The custom first-person FOV override is inactive throughout COOP, including
solo play. Control and stock VODKA retain the override.

Start a fresh COOP session on foot. Create P2 and check that Dynamic camera
turns on automatically. Move apart and back together, then toggle Ctrl+6
off and on. Remove P2 and check that the original camera returns.
In shvi.log, look for "scene camera, control heading and viewport hooks installed".
The dynamic camera was confirmed in game with P2.

## Clone creation check

The first camera build stalled in SET_ENTITY_COORDS while initializing the
next clone after P2. The plugin now supplies the formation position in the
creation request on each attempt and skips the immediate teleport.
On open ground, create P2, P3 and P4 in order. Wait for each READY entry
in shvi.log. Confirm the game continues rendering and the characters occupy
separate positions. Remove P3 and create it again.

On December 15, 2026, the tester confirmed all four players in game and
successful creation and removal of P3 on build 6ff9b84 (formation-spawn).
The 17:18:11 session logged one exhausted spawn retry sequence, then all
four slots active at 17:20:17 without the previous stall. P3 and P4 had
no assigned device at creation. Independent input on four controllers
remains unverified. Milestone sign-off is pending.

See the [functional audit against v1.1.0](VODKA-AUDIT.md) for coverage and open checks.

## Boarding and menu retest (coop-boarding-v3 / live-menu)

The 18:51:45 session on the previous build recorded two HID controllers,
P1 on keyboard, P2 and P3 on pads and P4 initially unassigned. F6 toggled
cursor lock three times. The host lacked LARP's passenger request forwarding.
The plugin also muted gameplay on ordinary menu pages. The exact sequence
that displaced the driver was not captured.

- On foot, use F6 twice, then Ctrl+6 twice. Verify that only Shift+F6
  releases the cursor in COOP. Control and stock keep the original F6.
- Open F8 outside Testing. Walk with WASD and both left sticks at once.
  Use arrows or D-pad to navigate without steering the menu with the sticks.
- Stop a four-seat car with P2 driving. Use F with P1 and Y/Triangle with
  P3. Check that both enter different seats and can leave independently.
  Repeat with P3 and P4 driving. Try simultaneous entry and a full car.
  If a rider is hanging on the outside, press enter once and note the result.
- Look in the session SHVI log for "received host passenger request",
  "protagonist assigned a free passenger seat", "boarding seat=" and
  "unseated rider". Note player, device, time and current driver on failure.

Only the VODKA host remaps F6. Menu and seat handling are shared plugin
changes. The tester confirmed the other fixes, including clone passengers,
but P1 still displaced P2. The 19:15:30 SHVI log shows two P1 requests
followed by two passenger placements. It did not record the driver afterward.

## P1 passenger retest (coop-passenger-v3 / p1-seat)

VODKA now consumes the redirected boarding press through release. Previously
the game could receive the held button again as soon as P1 entered the car.
The previous p1-seat plugin tried to restore the driver for 2.5 seconds.
In the 19:25:45 session one host request led to 23 P1 placements and 22
driver restorations. A driver confirmation was followed by another forced
entry roughly 0.7 seconds later. The tester observed repeated interruptions
to driving. The original cause of the first ejection is still uncertain.

## Single passenger task (coop-passenger-v3 / single-boarding)

The plugin now sends one native passenger entry task per explicit request.
While P1 approaches the car the seat is reserved for up to eight seconds.
An interruption never requests another entry. That build never locked doors, warped P1 or returned the driver to the wheel.

Stop with P2 driving, approach the passenger door as P1 and tap F once.
Let the entry animation finish, then drive for at least 15 seconds.
Check that P1 remains a passenger and P2 keeps control continuously.
Exit and repeat with P3 already in another passenger seat. Check that P2
can still leave voluntarily. Record the time of any interruption or refusal.
Look in the session SHVI log for "P1 passenger task requested" followed
by a seating or cancellation message. (Historical note: passenger seat hold and voluntary shuffle were later verified in-game on VODKA v0.7.3 for v2.0.0; LARP v1.2.4 remains on v1.1.0.)

## Passenger fallback retest (coop-passenger-v3 / passenger-fallback)

The 19:36:10 session requested seat 0 at 19:37:54.685 and closed before the
eight-second deadline. The tester reported that P1 did not board.
The new plugin checks for a native approach. If none is observed after
650 ms, it can issue TASK_WARP_PED_INTO_VEHICLE once for the same seat
after rechecking distance, occupancy and teammate driver. It also refreshes
the stopped driver's idle task while P1 boards or rides. A 2.5-second
observation logs both occupants without repositioning either one.

With P2 at the wheel, stand beside the passenger door, tap F once and wait
ten seconds without pressing it again. Drive for 15 seconds, then let P1
exit. Check play-coop-*.shvi.log for P1 boarding, fallback and passenger
check messages. A clean pass requires uninterrupted driver control.
In the 19:53:40 session P1 reached seat 0 after one fallback at 659 ms.
The original driver was present at 677 ms and absent 2.5 seconds later,
while P1 still occupied the passenger seat. Idle refresh alone was insufficient.

## Exclusive driver test (coop-passenger-v3 / driver-guard)

Reserve the wheel for the current clone driver with SET_VEHICLE_EXCLUSIVE_DRIVER
when P1 is nearby, boarding or riding. Release slot 0 with an empty ped reference
when protection ends. Failed releases remain tracked for cleanup. No driver
reseating or repeated passenger tasks are added. The local build's native
accepts indices 0 and 1 and has a clear path for a null ped. A successful
dispatch alone cannot prove that the engine enforces the reservation.

Repeat with P2 driving and P1 entering once. Drive for 15 seconds, then
exit voluntarily as P2 and check P1 can take the wheel. Verify the release
log. If P2 leaves unexpectedly, capture the P1 passenger driver lost line
and the subsequent passenger check. In the 20:06:08 session P1 stayed in seat 0
with P2 at the wheel for ~30 seconds without ejecting P2, confirming
`SET_VEHICLE_EXCLUSIVE_DRIVER` prevents takeover while active. However,
releasing the reservation immediately on `TASK_LEAVE_VEHICLE` caused P1 to
shove/shuffle into the driver seat as P2 stepped out.

## Passenger seat hold (coop-passenger-v3 / passenger-seat-hold)

Retain the vehicle's `SET_VEHICLE_EXCLUSIVE_DRIVER` reservation while P1 remains
seated as a passenger, even while the clone driver exits and stands outside.
The engine's seat-shuffle gate (`IsAllowedToDrive`) blocks P1 from shoving the
departing driver or auto-shuffling into the vacant driver seat while allowing
the original driver to re-enter seat -1. If another live clone boards seat -1,
ownership transfers atomically before `TASK_ENTER_VEHICLE`. Releasing occurs as
soon as P1 exits the vehicle (or the held clone dies/is removed), restoring
normal solo driving for P1. Confirmed in-game: P1 stays seated in seat 0 when P2
steps out and P2 can re-enter the driver seat.

## Voluntary front-passenger shuffle (coop-passenger-v3 / passenger-shuffle)

Allow whoever is seated in front passenger seat `0` (P1 or any clone P2-P4) to
move voluntarily into a vacant, unreserved driver seat `-1` on a fresh press of
their accelerate control (`W` on keyboard without `Ctrl`, `RT`/`R2` on gamepad
without aiming `LT`/`L2`). For P1, the vehicle's exclusive-driver guard is
released first and `TASK_SHUFFLE_TO_NEXT_VEHICLE_SEAT(ped, veh, -1)` is
dispatched (verified in build `1794606036` at `0x1444DE150` to take the target
script seat index). For clones, ownership transfers to the shuffling clone while
reserving seat `-1` and suppressing passenger drive-by during the animation.
Confirmed in-game: P1 and clones stay seated when the driver steps out and can
shuffle voluntarily to the driver seat on accelerate without accidental triggers.
