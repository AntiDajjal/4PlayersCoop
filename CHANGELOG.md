# Changelog

## Unreleased

### Fixed

- `Remove` waits for a valid game script context before deleting a clone ped or transferring mission ownership. Persistent story characters use their own despawn path. Once the character is gone, the slot and its device are available again and the clone drops out of the player tags and Dynamic Camera.
- The Co-op menu shows `Removing...` while the game processes a removal and offers `Retry removal` if it times out.
- The keyboard can start the game and control the protagonist alongside a controller until an active clone takes the keyboard.
