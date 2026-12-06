# Changelog

## [1.0.0] - Unreleased

### Added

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

- Removed unused game methods, legacy NVS functions, and text and JSON helpers.

### Fixed

- Reassembled fragmented BLE messages from characteristic `FFE1` before decoding impacts from the four targets.
- Filtered repeated messages from a held target. Each target rearms after 500 ms without another message from it.
- Allowed new games to be appended to UTF-8 archives with a byte-order mark and enforced the archive size limit during serialization.

### Documentation

- Documented the firmware headers in English with Doxygen comments covering parameters, return values, and usage constraints.
- Updated the README project structure to include the shared interval view, catalogue editor, and deletion confirmation screen.
