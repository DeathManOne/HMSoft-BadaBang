# HMSoft

HMSoft is firmware for the Arduino Nano ESP32 that connects to a four-target unit over Bluetooth Low Energy. The MSP4021 touchscreen lets you start a Mode 01 game and view the results.

## Build and upload

For a fresh checkout, place a copy of the [Basic sketch](examples/Basic/Basic.ino) in `src/` as the local Arduino entry point. If `src/` already contains a sketch defining `setup()` and `loop()`, use that sketch.

~~~sh
pio run -e arduino_nano_esp32
pio run -e arduino_nano_esp32 -t upload
~~~

The display, touchscreen, and SD card pins are defined in [platformio.ini](platformio.ini). After upload, HMSoft is operated from the touchscreen.

## Connect and play

1. If no calibration is stored, the touchscreen starts calibration automatically. Tap each point as it appears. The calibration is saved in non-volatile storage (NVS).
2. Turn on the HMSoft target unit. From the home screen, tap **Connect Bluetooth** to scan. Use **Next** to browse the results and **Connect** to select HMSoft. Once connected, the home screen offers **Disconnect Bluetooth**.
   The home screen shows **Target signal received** after the first valid hit message on that connection.
3. Tap **Play** to configure Mode 01. Set the number of players and rounds, then select the players in the order they will play. Solo play offers **Guest**. Use the weapon selector to choose a catalogue entry or **No weapon**.
4. Tap **Continue**, then **Start**. Use **Next player** between players and **Next round** after everyone has played.

## Settings

The installed firmware version appears at the top. Use **Next** and **Previous** to switch between three pages.

- The first page offers **Auto BLE**, **Calibrate touchscreen**, **Remount SD card**, and **Test targets**. Auto BLE defaults to off and is saved in NVS. When enabled, the firmware reconnects to the last saved device, with automatic attempts paused while the Bluetooth selection screen is open.
- The second page offers **Delete all weapons**, **Delete all players**, **Clear history**, and **Clear all statistics**. Each action requires confirmation.
- The third page offers **Wi-Fi**, **Auto Wi-Fi**, and **Firmware update**. **Install update** appears when a newer version is available.

In **Test targets**, each target lights up on its first detected hit and displays its hit count. **Rearming** changes to **Ready** after 500 ms without a message from that target. **Reset test** clears the hit counts.

## Firmware updates

1. In **Settings**, tap **Next** twice, then tap **Firmware update**. If Wi-Fi is disconnected, HMSoft uses the saved network when available or opens Wi-Fi setup. Enter the network name and password, then tap **Connect**. Leave the password blank for an open network.
2. After connecting, HMSoft checks the published manifest over HTTPS and shows whether a newer version is available.
3. If an update is available, tap **Install update**. HMSoft downloads the firmware, verifies its size and SHA-256 checksum, and restarts after selecting the new firmware.

HMSoft saves the network name and password in NVS after a successful manual connection. Enable **Auto Wi-Fi** to use that network at startup. The setting defaults to off.

The update service reads `DL_FIRMWARE_MANIFEST` and `DL_FIRMWARE` from the `[PROJECT]` build flags in [platformio.ini](platformio.ini).

## Players, equipment, and SD storage

The home screen opens separate **Players and stats** and **Weapons** pages. Players are sorted by last name, then first name. Tap a player to view completed rounds, archived passages, and timing statistics. From that page, **History** lists archived passages from newest to oldest. Tap a passage to see its two interval series.

Both catalogues offer **Add** and **Delete**. Tap **Edit** on a player's statistics page to update their name or nickname. Tap a weapon entry to edit its name, optional **Max shots**, or optional **Energy (J)**. Energy accepts up to three decimal places. Deletion requires selecting and confirming an entry.

The files are stored under `/HMSoft/` on the SD card. The touchscreen shows catalogue availability and archive save status.

| File | Contents | Size limit |
|---|---|---|
| `players.json` | `players` array with unique IDs, names, nicknames, and completed-round counters. | 16 KiB and 64 active players |
| `weapons.json` | `weapons` array with `name`, optional `max_shots`, optional `energy_j` in joules, and a completed-round counter. | 16 KiB |
| `games.json` | `games` array with one entry per archived game, including each passage's player ID, round, total time, and both interval series in milliseconds. | 64 KiB |

Example `players.json`

~~~json
{
  "players": [
    { "id": 1, "firstname": "Alex", "lastname": "Martin", "surname": "Ace", "count_game_played": 0 },
    { "id": 2, "firstname": "Camille", "lastname": "Bernard", "surname": "", "count_game_played": 3 }
  ]
}
~~~

Each name field accepts up to 63 UTF-8 bytes. At least one of `firstname` and `lastname` must be non-empty. Use an empty `surname` for players without a nickname. Earlier entries using `name` or `username` are still accepted.

Despite its historical name, `count_game_played` counts completed rounds. At the end of a round, each registered player and the selected equipment entry receive one increment. These counters are stored in the catalogue files. Clearing the game archive alone preserves them.

Archived passages with player ID `0` use the `guest` flag to distinguish guests from registered players with that ID. Earlier ID `0` entries without the flag are treated as guest passages.

**Clear history** empties the game archive and removes its `.bak` copy while preserving both catalogue counters. **Clear all statistics** empties the game archive and zeroes both catalogue counters.

## Mode 01

The first hit on each target advances the score. Each player completes one passage per round by hitting all four targets. The timers apply to that player's passage.

- **Total time** starts when the passage begins, updates every 100 ms, and freezes on the hit that completes the passage.
- **Latest interval** measures the time between the two most recent hits, including hits on targets already counted.
- **Distinct-target interval** measures the time between the two most recent hits that advanced the score.

The touchscreen separates seconds and milliseconds with a spaced decimal point, such as `1 . 545 sec`. During play, the TFT redraws the values and target indicators that change. **Cancel game** abandons the current game and returns to the first passage of the same setup. Round counters already saved to SD remain recorded.

If Bluetooth drops during a passage, tap **Reconnect Bluetooth** to reconnect to the same device. The passage keeps its target progress and the timer continues through the interruption.

After the final round, **Results** ranks players by cumulative time, using the fastest passage as the tiebreaker. Tap a player for round times, then tap a round for both interval series. The ranking reports archive errors and incomplete round counters separately. **Retry** reattempts the archive write after a recoverable error. If the archive is full, **Clear history** clears the existing history and its backup after confirmation, then retries the current game. **Play again** starts a new game with the same setup.

The BLE service reassembles message fragments from characteristic `FFE1`. A target held down may send the same message repeatedly. That target can register a new hit after **500 ms** without another message from it.

## Project structure

Headers are in `include/`, and their implementations are in `src/`.

| Location | Responsibility |
|---|---|
| [src/HMSoft.cpp](src/HMSoft.cpp) | Firmware setup and main loop coordination. |
| [core/boot](src/core/boot.cpp) | Startup sequence. |
| [core/game](src/core/game.cpp), [games/01](src/games/01.cpp) | Target state and Mode 01 rules. |
| [services/bluetooth](src/services/bluetooth.cpp) | BLE scanning, connection, and notification handling. |
| [services/wifi](src/services/wifi.cpp), [services/update](src/services/update.cpp) | Wi-Fi connection and HTTPS firmware updates. |
| [services/gameplay](src/services/gameplay.cpp) | Game lifecycle, progress, and timing. |
| [services/display](src/services/display.cpp) | TFT initialization, touch input, and refresh coordination. |
| [screens/main](src/screens/main.cpp) | Mode 01 display and button hit areas. |
| [screens/home](src/screens/home.cpp) | Home navigation and Bluetooth connection controls. |
| [screens/gameSelection](src/screens/gameSelection.cpp) | Player order, round count, and equipment selection. |
| [screens/gameResults](src/screens/gameResults.cpp), [screens/playerHistory](src/screens/playerHistory.cpp) | End-of-game ranking, round details, and archived passages. |
| [screens/passageIntervals](src/screens/passageIntervals.cpp) | Shared view of all-hit and first-hit intervals, used in game results and player history. |
| [screens/players](src/screens/players.cpp), [screens/weapons](src/screens/weapons.cpp) | Player and equipment catalogues. |
| [screens/playerEditor](src/screens/playerEditor.cpp), [screens/removeEntry](src/screens/removeEntry.cpp) | Catalogue entry forms and deletion confirmation. |
| [screens/settings](src/screens/settings.cpp) | Automatic BLE connection, calibration, and SD card controls. |
| [screens/targetTest](src/screens/targetTest.cpp) | Individual target hit counts and rearm status. |
| [screens/bluetooth](src/screens/bluetooth.cpp) | Bluetooth scan results and device selection on the touchscreen. |
| [services/settings](src/services/settings.cpp), [database/nvs](src/database/nvs.cpp) | Application settings and non-volatile storage. |
| [services/storage](src/services/storage.cpp) | SD mounting, catalogue updates, counters, and game archives. |

The [Basic sketch](examples/Basic/Basic.ino) shows how to call `HMSoft::setup()` and `HMSoft::loop()`.
