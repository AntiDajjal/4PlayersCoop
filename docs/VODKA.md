# VODKA 0.7.3 local two-controller check

This is a local Windows x64 experiment based on 4PlayersCoop v1.1.0.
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

The script exports VODKA bd9b7c28d36625fc541f960445a4099ea6f001ff from Git.
It reuses the run hook, SHVI host and input page from the LARP patch.
The VODKA patch registers the hook, reserves F8, publishes independent physical
samples before merging, routes P1's input and motor target, and suppresses
keyboard/mouse emulation when the plugin requests a pad or mute. The portable
reads XInput and native PlayStation HID. Adaptive effects remain disabled.
Use the physical DualShock 4 directly. Avoid exposing its virtual Xbox copy
at the same time. Live devices retain their slots while another disconnects.
The NativeDB and initial INI come from the Windows ZIP. The VODKA recipe
adds patches/shvi-idle-overlay.patch to the published SHVI source and builds
the DLL locally. It also builds the ASI from this worktree and runs coop_regression. The LARP recipe is unchanged. The INI is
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
separate positions. Remove P3 and create it again. In-game retest pending.
