# Changelog

## [1.1.0] - 2026-12-19

### Added

- Modes 03 through 25 complete the 24 fixed target permutations.
- Mode 26 selects a random fixed sequence for all players and rounds of a game.
- Per-mode best times and archived random sequence identifiers.

### Changed

- All ordered modes use the same sequence engine and mode catalogue.
- The game mode service owns the catalogue and uniform random sequence selection.
- The game setup screen supports forward and backward navigation through all 26 modes.
- Player statistics support forward and backward navigation through pairs of mode-specific best times.
- Simplified target-state checks, BLE state resets, and player-field updates using standard C++ algorithms.

### Fixed

- Reject inconsistent mode and sequence identifiers when reading or saving game archives.
- Invalidate the stored touchscreen calibration before updating its coefficients so an interrupted save triggers recalibration.

## [1.0.0] - 2026-12-18

### Added

- Mode 02 requires hits in target order 1, 2, 3, 4. The touchscreen highlights the next target, and out-of-order hits are included in timing without advancing the sequence.

- BLE scanning and device selection from the MSP4021 touchscreen.
- Automatic BLE connection to the last successfully connected device, with the on/off setting and device address saved in NVS.
- Automatic first-run touchscreen calibration with settings saved in NVS and restored at startup.
- A touchscreen home screen with separate player and equipment pages, a play shortcut, and Bluetooth connection and disconnection controls.
- Mode 01 setup with configurable rounds, an optional equipment selection, and a guest option for solo play.
- A three-page Settings screen for Bluetooth, calibration, SD controls, target testing, confirmed data deletion, Wi-Fi, and firmware updates.
- Touchscreen Wi-Fi setup with credentials saved in NVS after a successful connection and optional automatic connection at startup.
- The Wi-Fi screen displays the saved network after a restart and can reconnect with the saved credentials.
- A Wi-Fi disconnect control that ends the current connection and preserves the saved network credentials.
- HTTPS firmware update checks, a separate installation control, download progress, and size and SHA-256 verification before booting the new firmware.
- A target test screen with per-target hit counts and rearm status, plus a connection indicator that distinguishes a BLE link from the first valid hit message.
- SD card mounting and checks for the three data files at startup.
- Player and equipment catalogue management from the touchscreen, including add, edit, and confirmed deletion.
- Optional energy in joules in the weapon catalogue and touchscreen editor.
- Alphabetical player lists, player statistics, and archived passage history with both interval series.
- Persistent completed-round counters for registered players and the selected equipment entry.
- Multiplayer Mode 01 with a configurable player order and one turn per player in each round.
- Mode 01 for four targets, with Start and Play again controls on the touchscreen. Each target advances the score on its first hit.
- A live total timer, an interval between successive hits, and a separate interval between hits that advance the score.
- End-of-game rankings by cumulative time, with the fastest passage as the tiebreaker and drill-down views for each round.
- SD game archives containing the selected equipment label, all passage times, and both interval series.
- Archive status, round-counter errors, and a retry action on the results screen.
- Touchscreen controls to cancel a running game or reconnect to the same BLE device during a passage.
- Organized the firmware into startup, BLE, gameplay, display, and settings modules, with separate touchscreen views.
- Switched the TFT to partial refreshes so target indicators, timers, and controls update independently.
- Formatted TFT durations as seconds with a spaced millisecond separator, such as `1 . 545 sec`.

### Changed

- Show the game mode in player history and report each mode's best time separately.
- Consolidated shared logic for game modes, touchscreen controls, and SD storage.
- Removed unused game methods, legacy NVS functions, and text and JSON helpers.
- Limited stored all-hit intervals to 4,096 per game, shared across passages. The TFT and SD history identify passages with partial interval records.
- Limited games to 310 passages in either mode and adjusted the interval budget so each supported setup fits an empty 64 KiB game archive.
- Pinned the PlatformIO Espressif 32 platform to version 7.0.1.

### Fixed

- Verify temporary SD files before replacing the active catalogue or game archive.
- Reject malformed archived passages before appending a new game and check the mode when opening passage details.
- Remount the SD card when retrying an archive save after an invalid history error.
- Reopen game setup before replaying with player or weapon selections from before an SD remount.
- Read the player catalogue from the SD card before saving registered results or incrementing round counters.
- Distinguish an SD read error from a player catalogue mismatch on the results screen.
- Reset interval timing when an unfinished BLE target frame is replaced, ends early, or exceeds its expected length.
- Ignore hits whose first BLE fragment arrived before the current passage started.
- Retry the saved Wi-Fi network when checking for firmware updates after a connection failure.
- Reassembled fragmented BLE messages from characteristic `FFE1` before decoding impacts from the four targets.
- Filtered repeated messages from a held target. Each target rearms after 500 ms without another message from it.
- Allowed new games to be appended to UTF-8 archives with a byte-order mark and enforced the archive size limit during serialization.
- Deferred OTA boot confirmation until the TFT is detected, touchscreen calibration is ready, and the main loop starts. Settings reports confirmation errors, and rollback remains available when the previous image is eligible.
- Reported which statistics reset step failed and which counter resets had already been saved.
- Rejected weapon edits or round-counter updates when a field being changed appears more than once in the SD catalogue.
- Rejected player edits, round-counter increments, and statistics resets when an affected field is duplicated.
- Moved Bluetooth reconnection into a background task so the touchscreen and live timer can keep updating during an attempt.
- Reset BLE frame assembly and interval timing when a target notification is lost and marked affected passages as partial.
- Reported each BLE notification gap once and reset both interval references when the BLE link drops during a passage.
- Required a confirmed subscription to `FFE1` before saving a Bluetooth device or allowing play.
- Rejected duplicate optional fields when reading archived passages.
- Removed old SD backups and temporary files after clearing all statistics and reported cleanup failures.
- Verified that the empty archive can be read from the SD card after clearing history or statistics.

### Documentation

- Documented the firmware headers in English with Doxygen comments covering parameters, return values, and usage constraints.
- Updated the README project structure to include the shared interval view, catalogue editor, and deletion confirmation screen.
- Reorganized the README to follow the RoverQTH layout and added hardware, dependencies, and configuration references.
