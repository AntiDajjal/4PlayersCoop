# Changelog

All notable changes to 4PlayersCoop will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- **Ammo Display** (Display, on by default) shows the equipped weapon's native ammo count by type, reload status, UNARMED or red OUT OF AMMO on the side HUD independently of Health Bars. The SDK lacks a verified equipped inventory UID for separate clip and reserve counts. Failed reads leave the count hidden.
- **Infinite Ammo** (Gameplay, off by default) lets P2-P4 keep firing at zero and restores observed ammo consumption while retaining reloads. Both ammo settings persist in `coop.ini`. P1 keeps the original firing behavior.
- P2-P4 can hold the right mouse button or C and press Q for the previous target or E for the next, on foot or as passengers. Each press switches once using the controller's target order, sticky lock and Friendly Fire rules. E still interacts outside aim and prioritizes escaping grabs.
- Health Bars displays individual P1-P4 health in both the side HUD and the overhead tags by default. Switch modes or turn bars off from the co-op menu. The choice is saved in `coop.ini`.
- Dynamic Camera can be enabled for solo play. Testing in the standard co-op launcher lets the main device control an active clone.
- Friendly Fire can be toggled from the main co-op menu during gameplay. It defaults to off and is saved in `coop.ini`.
- P2-P4 Revive can be set to Manual or Auto from the main menu. Manual is the default and the choice is saved in `coop.ini`.

### Changed

- The main co-op menu now groups player controls, display options, gameplay settings and secondary features with small headings built into the separators.

### Fixed

- **Clone damage and ammo consumption** (validated in game). With Infinite Ammo off, P2-P4 use `_SHOOT_TRIGGER_AT_COORDS` for native consumption and reloads. Empty or unreadable stock blocks firing. The plugin saves the original aim and muzzle position and waits for the same ammo type to drop by one. Each confirmed round, including the last, permits one assisted volley through `SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY` or its basic variant. The plugin skips the volley if it detects a fresh native hit on the locked target and restores any second debit observed during the volley. Retrying an equip no longer refills ammunition.
  - **Native limitations.** Assisted bullets alone can leave stock unchanged, while the trigger alone consumed ammo without dealing reliable damage. Dispatch success and `IS_PED_SHOOTING` cannot confirm consumption. Inventory updates can take several ticks. A pickup can mask a debit, and unconfirmed requests expire after 250 ms. Damage attribution can persist across hits, so the guard also checks target health. Free aim and late impacts lack reliable per-shot attribution. `SET_PED_AMMO_BY_TYPE` can replenish stock but cannot reliably reduce it.
- Assigning the keyboard and mouse to P2-P4 now excludes P1 in the same frame, including after shortcut changes and clone creation. The launcher checks the LARP executable to prevent duplicate input from a mismatched host.
- **M-04** A player’s device becomes available again when their actor or body disappears. Revivable players and pending spawns keep their assignments.
- **M-05** Ctrl+7/8/9 now respect reserved devices and save assignments just like the co-op menu. Testing still transfers control temporarily.

- **H-01** Clone creation can retry after a completed task returns no live actor. If the task becomes unreadable, its slot stays reserved while the game checks for a late result. Other slots remain available. If the task could not be retained, restart the game before reusing that slot to avoid a duplicate clone.
- **M-03** P2-P4 now leave the active team immediately when removal starts. A five-second timeout keeps the slot reserved, hides tags and health bars, and offers a retry. Late confirmation still completes the request.
- **H-02** Borrowed NPCs regain their saved relationship groups and event behavior. Their return never calls `DELETE_PED`. Story actors require a matching persistent identity before despawn.
- **H-03** Appearance changes track the outgoing actor until cleanup is confirmed. Another change cannot accumulate hidden actors in the same slot.
- Removal now checks eligible script ticks separately from native retries and logs dispatch failures, mission ownership, full actor references and elapsed time. Use the matching co-op ABI 1.8 core and plugin together.
- With Friendly Fire enabled, co-op auto-aim follows a teammate's torso as they crouch, move or stand up.
- P1 releases the aiming pose when changing equipment and retries an unconfirmed aim request. Binoculars keep their normal controls.
- Co-op auto-aim skips animals and ranks NPCs and teammates by the same angle and distance rules when Friendly Fire is on. Switching sideways no longer skips NPCs, and holding the right stick switches only once.
- On-foot shots now register independently of the aiming animation. P1 raises the weapon with Dynamic Camera and shots use the weapon model muzzle when available.

- Player creation, Testing, overhead badges and targeting use P1 for the protagonist and P2 through P4 for teammates. Numbers stay fixed after removal or revival.
- After a protagonist respawn, the mod waits for gameplay to resume before reuniting the team, then allows clone revivals and restores Dynamic Camera in separate stages.
- The co-op menu keeps drawing when ScriptHook cannot allocate the optional late-attach hook. If the overlay stops rendering, the menu releases gameplay controls and ignores hidden selections.
- Friendly Fire targeting includes co-op players in crowded areas and handles clone interaction lock-on with the standard camera.
- A pending clone creation keeps its slot until the game confirms the result, preventing duplicate clones when a creation finishes late.
- Dead clones leave the active team. Their bodies stay in the world and their slot offers Revive while the body exists.

## [1.1.0]

### Fixed

- Player tags P1–P4 remain visible above active players while the co-op menu is open.
- Clone removal waits for a valid game script context before deleting a clone ped or transferring mission ownership. Persistent story characters use their own despawn path. After deletion, the slot and device become available and the clone is removed from the player tags and Dynamic Camera. The menu shows `Removing...` while the game processes the request and offers `Retry removal` if it times out.
- The keyboard can start the game and control the protagonist even when the protagonist is assigned to a controller. An active clone can still take exclusive control of the keyboard.

### Changed

- Dynamic Camera turns on when the first clone appears and restores the original camera when the last clone is removed. Manual changes carry through the current clone session.
