# Changelog

All notable changes to 4PlayersCoop will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Fixed

- Player tags remain visible above characters while the co-op menu is open.
- `Remove` waits for a valid game script context before deleting a clone ped or transferring mission ownership. Persistent story characters use their own despawn path. Once the character is gone, the slot and its device are available again and the clone drops out of the player tags and Dynamic Camera.
- The Co-op menu shows `Removing...` while the game processes a removal and offers `Retry removal` if it times out.
- The keyboard can start the game and control the protagonist alongside a controller until an active clone takes the keyboard.

### Changed

- Dynamic Camera turns on when the first clone appears and restores the original camera when the last clone is removed. Manual changes carry through the current clone session.
