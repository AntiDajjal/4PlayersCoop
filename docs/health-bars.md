# Player health bars

The last root menu item cycles Both, OFF, HUD and Overhead with the existing Select action. Missing and invalid values use Both. Existing valid preferences take precedence. The normal settings writer preserves unrelated entries and inline comments.

## Sampling and display

- The script builds four permanent slots from P1 and the live clone list, independently of input assignments. Pending removals and corpses leave the display. The last removal also hides P1, even with solo Dynamic Camera. The protagonist transition guard clears interpolation history.
- Each active player supplies GET_ENTITY_HEALTH and GET_ENTITY_MAX_HEALTH(actor, false) once per tick in any enabled mode. This follows the bundled trainer's healing calls. The build 1794606036 native table and SDK provide no confirmed minimum for these actors. The current assumption is zero. Clamp current / maximum to [0,1] and suppress invalid maxima. Verify the lower end against the game HUD before assuming any offset.
- Percentages use the current sample. Fill moves exponentially toward that value with a 50 ms time constant. A zero reading, replacement, changed maximum or newly active slot resets the filter. OFF skips health reads and retains the existing co-op labels.
- The fixed stack starts 27.5% down the right side with a 3% outer margin. The script logs the mode and occupied slots on changes for crash comparisons. World projection only affects overhead badges. The bar shares the head bone or vehicle fallback and ends above the existing pointer. The menu and existing ScriptHook backend remain in use. No new graphics hooks.
- The frame reuses a reserved draw list. Four visible players in Both produce up to 48 commands for the HUD and badges together, including the original tags.

## Verification on the isolated build

The co-op and bridge regressions passed, including the new preference, mode, keyboard, controller, lifetime, slot, color, smoothing and geometry checks. Geometry was checked at 1024x768, 1280x720, 1920x1080, 3440x1440 and 3840x2160. These checks cover rectangles and text anchors. They cannot detect font clipping or overlap with the original game HUD.

The local Release test measured 2.96 microseconds per simulated frame over 10,000 iterations for four players in Both. This measures mock reads and draw list construction only. Projection, real native latency, overlay submission and GPU time are excluded. All ten ScriptHook overlay WARP cases passed, including creationonly.

## Gameplay checks pending

Use probe/build/play-test/Play-Coop.cmd from the feature worktree. The isolated profile starts with Series S, 30 FPS, 2500 MB streaming, frame generation off, Friendly Fire on and Auto revive. The normal launcher leaves DRED disabled.

1. Open F8 or RB + D-pad Left. Cycle each mode with Enter and A, keep the menu open, then restart to verify persistence. Check OFF preserves labels.
2. Create P2-P4 in different orders, remove and recreate each repeatedly, transfer control and change devices. Check gaps, off-camera HUD, the last removal and solo Dynamic Camera.
3. Toggle Friendly Fire and Dynamic Camera independently. Compare damage from NPCs, shots, falls and crashes with recovery and the game health display. Check readings close to death and after borrowing appearances with different maximum health.
4. Check manual and automatic revival, death of the entire clone team and protagonist respawn. Verify moving, fighting, driving and passenger tags with the menu open and closed.
5. Inspect actual text, screen edges and game HUD overlap at the tested sizes. Compare frame times for OFF and Both in the same scene with four active players.
