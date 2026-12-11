# Co-op lifecycle integration

The integrated build from commit `0fab3c0` passed in-game validation on December 11, 2026. The player confirmed that the following changes worked together.

- Player tags P1–P4 stayed visible while opening and navigating the co-op menu.
- Dynamic Camera started when the first clone appeared and restored the protagonist camera after the last clone was removed. The manual camera control remained available.
- Clone removal completed and freed the relevant slots and devices.
- The keyboard could start the game after the protagonist had been assigned exclusively to a controller.

The shared clone removal path notifies Dynamic Camera after confirmed deletion. Immediate removal, a successful retry and pruning a disappeared actor all end the camera session when the last clone leaves.

## Observations

- Creation required retries in some cases. ScriptHook recorded six six-second spawn timeouts. The camera worktree also logged this timeout before integration.
- Removal required retries in some cases. Six five-second removal windows expired before all three removals completed. ScriptHook logged restoration of the gameplay camera on the final removal at 18:52:59.846.
- A white strip was visible at the bottom of the screen from the moment the game opened. The host log recorded a 1920×1080 swap chain and a request for borderless fullscreen. The player reproduced the same strip in a separate 4PlayersCoop installation, which points away from an integration regression. The visual cause remains unconfirmed.

The integrated build's session logs were `play-test/runtime/shvi/shvi.log` and `play-test/profile/logs/play.log`.
