# Changelog

All notable changes to 4PlayersCoop will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [1.1.0]

### Fixed

- Player tags P1–P4 remain visible above active players while the co-op menu is open.
- Clone removal waits for a valid game script context before deleting a clone ped or transferring mission ownership. Persistent story characters use their own despawn path. After deletion, the slot and device become available and the clone is removed from the player tags and Dynamic Camera. The menu shows `Removing...` while the game processes the request and offers `Retry removal` if it times out.
- The keyboard can start the game and control the protagonist even when the protagonist is assigned to a controller. An active clone can still take exclusive control of the keyboard.

### Changed

- Dynamic Camera turns on when the first clone appears and restores the original camera when the last clone is removed. Manual changes carry through the current clone session.
