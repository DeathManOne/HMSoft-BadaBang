<h1 align="center">HMSoft</h1>

<p align="center">
  <img src="https://img.shields.io/github/v/release/DeathManOne/HMSoft-BadaBang" alt="Latest release">
  <img src="https://img.shields.io/github/release-date/DeathManOne/HMSoft-BadaBang" alt="Release date">
  <img src="https://img.shields.io/github/last-commit/DeathManOne/HMSoft-BadaBang" alt="Last commit">
  <img src="https://img.shields.io/github/languages/top/DeathManOne/HMSoft-BadaBang" alt="Primary language">
  <img src="https://img.shields.io/badge/Platform-ESP32-blue" alt="ESP32 platform">
  <img src="https://img.shields.io/badge/Framework-Arduino%20Core-blue" alt="Arduino Core framework">
  <img src="https://img.shields.io/badge/OTA-Ready-success" alt="OTA ready">
  <img src="https://img.shields.io/github/license/DeathManOne/HMSoft-BadaBang" alt="Project license">
</p>

<p align="center">
  <strong>Bluetooth timing and scoring for a four-target unit</strong>
</p>

HMSoft is firmware for the Arduino Nano ESP32 that connects to a four-target unit over Bluetooth Low Energy. The MSP4021 touchscreen lets you choose from 26 game modes and view the results.

---

## Features

### Bluetooth and Game Modes

* Touchscreen BLE scanning for named devices, device selection, and optional automatic connection
* 26 four-target game modes with configurable players and rounds, including a solo guest mode
* Live timing, cumulative rankings, and per-round interval views

### Touchscreen Interface

* Landscape display with persistent touchscreen calibration
* Partial refreshes for changing controls, times, and target indicators
* Dedicated screens for player and equipment records, target testing, and settings

### System Features

* Persistent player, equipment, and game records on the SD card
* Wi-Fi credentials and automatic connection settings stored in NVS
* HTTPS firmware checks and installation from the touchscreen

---

## Game Rules and Timing

Each player completes one passage per round by hitting all four targets. Free-order play accepts the first hit on each target. Ordered play requires the selected sequence. The timers apply to that player's passage.

- **Total time** starts when the passage begins, updates every 100 ms, and freezes on the hit that completes the passage.
- **Latest interval** measures the time between the two most recent hits, including hits on targets already counted.
- **Distinct-target interval** measures the time between the two most recent hits that advanced the score.

All modes support up to nine rounds and 310 passages per game, calculated as players multiplied by rounds. HMSoft divides up to 4,096 saved all-hit intervals across the passages and reduces the allowance when needed to fit the game in an empty 64 KiB archive. When a passage reaches its limit, the live interval keeps updating and the passage details show **All hits (partial)**. The recording limit does not affect the total time or first-hit intervals.

If the BLE link drops or a target notification is lost or incomplete, the game screen displays **Latest interval (BLE interrupted)**. Each interval waits for two fresh events of its own type. The total timer continues and the saved passage is marked **All hits (partial)**.

The touchscreen separates seconds and milliseconds with a spaced decimal point, such as `1 . 545 sec`. During play, the TFT redraws the values and target indicators that change. **Cancel game** abandons the current game and returns to the first passage of the same setup. Round counters already saved to SD remain recorded.

If Bluetooth drops during a passage, tap **Reconnect Bluetooth** to reconnect to the same device. Manual and automatic reconnection attempts run in the background. The passage keeps its target progress and the live timer continues to update.

After the final round, **Results** ranks players by cumulative time, using the fastest passage as the tiebreaker. Tap a player for round times, then tap a round for both interval series. The ranking reports archive errors and incomplete round counters separately. **Retry** reattempts the archive write after a recoverable error. If the archive is full, **Clear history** clears the existing history and its backup after confirmation, then retries the current game. **Play again** starts a new game with the same setup.

The BLE service reassembles message fragments from characteristic `FFE1`. A target held down may send the same message repeatedly. That target can register a new hit after **500 ms** without another message from it.

---

## Game Modes

On the **Play** setup screen, use the arrows beside the mode number to cycle through modes 01 to 26 in either direction. The selected fixed sequence appears below the controls. In ordered modes, the next required target is highlighted in blue. An out-of-order hit is recorded in the all-hit timing series and leaves the target sequence unchanged.

| Mode | Target sequence | Notes |
|:---:|:---|:---|
| `01` | Free order | Special mode |
| `02` | 1 → 2 → 3 → 4 | Ascending order |
| `03` | 1 → 2 → 4 → 3 |  |
| `04` | 1 → 3 → 2 → 4 |  |
| `05` | 1 → 3 → 4 → 2 |  |
| `06` | 1 → 4 → 2 → 3 |  |
| `07` | 1 → 4 → 3 → 2 |  |
| `08` | 2 → 1 → 3 → 4 |  |
| `09` | 2 → 1 → 4 → 3 |  |
| `10` | 2 → 3 → 1 → 4 |  |
| `11` | 2 → 3 → 4 → 1 | Reverse of mode `07` |
| `12` | 2 → 4 → 1 → 3 |  |
| `13` | 2 → 4 → 3 → 1 | Reverse of mode `05` |
| `14` | 3 → 1 → 2 → 4 |  |
| `15` | 3 → 1 → 4 → 2 | Reverse of mode `12` |
| `16` | 3 → 2 → 1 → 4 |  |
| `17` | 3 → 2 → 4 → 1 | Reverse of mode `06` |
| `18` | 3 → 4 → 1 → 2 | Reverse of mode `09` |
| `19` | 3 → 4 → 2 → 1 | Reverse of mode `03` |
| `20` | 4 → 1 → 2 → 3 | Reverse of mode `16` |
| `21` | 4 → 1 → 3 → 2 | Reverse of mode `10` |
| `22` | 4 → 2 → 1 → 3 | Reverse of mode `14` |
| `23` | 4 → 2 → 3 → 1 | Reverse of mode `04` |
| `24` | 4 → 3 → 1 → 2 | Reverse of mode `08` |
| `25` | 4 → 3 → 2 → 1 | Descending order, reverse of mode `02` |
| `26` | Random order | Randomly selects one sequence from modes `02`–`25` |

Mode 26 draws one of the 24 fixed sequences at the start of each game and uses it for all players and rounds. Play again performs another draw. The results and archived history identify the selected random sequence.

---

## Storage

The home screen opens separate **Players and stats** and **Weapons** pages. Players are sorted by last name, then first name. Tap a player to view completed rounds, archived passages, and the best time for each mode. Use the arrows beside the best-time rows to browse pairs of modes in either direction. From that page, **History** lists archived passages from newest to oldest, with their game mode. Tap a passage to see its two interval series.

Both catalogues offer **Add** and **Delete**. Tap **Edit** on a player's statistics page to update their name or nickname. Tap a weapon entry to edit its name, optional **Max shots**, or optional **Energy (J)**. Energy accepts up to three decimal places. Deletion requires selecting and confirming an entry.

The files are stored under `/HMSoft/` on the SD card. The touchscreen shows catalogue availability and archive save status.

If a data file is unreadable, remove the SD card with HMSoft powered off. Keep a copy of both the unreadable file and its matching `.bak` file. After checking that the backup contains the expected records, copy it over the original file, reinsert the card, and restart HMSoft. A backup may contain fewer records than the original. To recover a completed game still on the results screen, use a card with a valid archive and the original player catalogue, then tap **Retry**. HMSoft checks the IDs and display names of registered participants before saving. Guest games can be saved without a player catalogue.

| File | Contents | Size limit |
|---|---|---|
| `players.json` | `players` array with unique IDs, names, nicknames, and completed-round counters. | 16 KiB and 64 active players |
| `weapons.json` | `weapons` array with `name`, optional `max_shots`, optional `energy_j` in joules, and a completed-round counter. | 16 KiB |
| `games.json` | `games` array with the game mode, the drawn sequence for Mode 26, and optional weapon name. Each passage stores the player ID, round, total time, and both interval series in milliseconds. | 64 KiB |

Example `players.json`

```json
{
  "players": [
    { "id": 1, "firstname": "Alex", "lastname": "Martin", "surname": "Ace", "count_game_played": 0 },
    { "id": 2, "firstname": "Camille", "lastname": "Bernard", "surname": "", "count_game_played": 3 }
  ]
}
```

Each name field accepts up to 63 UTF-8 bytes. At least one of `firstname` and `lastname` must be non-empty. Use an empty `surname` for players without a nickname. Earlier entries using `name` or `username` are still accepted.

Despite its historical name, `count_game_played` counts completed rounds. At the end of a round, each registered player and the selected equipment entry receive one increment. These counters are stored in the catalogue files. Clearing the game archive alone preserves them.

Archived games without a mode identifier are displayed as Mode 01. Random games store `mode: "26"` and the drawn fixed mode under `sequence_mode`. Archived passages with player ID `0` use the `guest` flag to distinguish guests from registered players with that ID. Earlier ID `0` entries without the flag are treated as guest passages.

**Clear history** empties the game archive and removes its `.bak` copy while preserving both catalogue counters. **Clear all statistics** empties the game archive and zeroes both catalogue counters, then removes any `.bak` and `.tmp` files for the three data files.

The statistics reset writes each file separately. If a write fails, the confirmation screen identifies the failed step and any counter resets already saved. After either history or statistics are cleared, HMSoft reads back the empty archive before reporting success. **Stats cleared. SD cleanup incomplete.** appears if the statistics reset cannot remove a leftover file or verify the empty archive. You can retry from the same screen.

---

## OTA Firmware Updates

HMSoft downloads firmware directly to the inactive OTA partition over HTTPS. The update runs in the background and shows progress on the touchscreen.

1. In **Settings**, tap **Next** twice, then tap **Firmware update**. If Wi-Fi is disconnected, HMSoft uses the saved network when available or opens Wi-Fi setup. Enter the network name and password, then tap **Connect**. Leave the password blank for an open network.
2. After connecting, HMSoft checks the published manifest over HTTPS and shows whether a newer version is available.
3. If an update is available, tap **Install update**. HMSoft downloads the firmware, verifies its size and SHA-256 checksum, and restarts after selecting the new firmware.

After restarting, HMSoft confirms the new firmware once it detects the TFT, loads or completes touchscreen calibration, and reaches the main loop. **Boot confirmation failed** appears in **Settings** if the image cannot be confirmed. If the TFT is unavailable and the previous image is eligible for rollback, HMSoft restarts into that image.

HMSoft saves the network name and password in NVS after a successful manual connection. The **Wi-Fi** screen shows the saved network name, including after a restart. Tap **Connect** to reuse the saved credentials, or edit the network name or password to connect with new details.

Once connected, **Connect** changes to **Disconnect**. Tap it to end the current Wi-Fi session and keep the saved credentials. Enable **Auto Wi-Fi** to use that network at startup. The setting defaults to off.

---

## Architecture

HMSoft separates startup, game rules, storage, hardware services, and touchscreen views.

```text
HMSoft
|-- core        Startup and shared target state
|-- games       Game mode rules
|-- database    NVS settings and SD data formats
|-- utilities   JSON, text, hashing, and version comparison
|-- services    Hardware access and application state
`-- screens     Touchscreen views and controls
```

`services::display` coordinates screen navigation, touch input, and redraws.

Headers are in `include/`, and their implementations are in `src/`.

| Location | Responsibility |
|---|---|
| [src/HMSoft.cpp](src/HMSoft.cpp) | Firmware setup and main loop coordination. |
| [core/boot](src/core/boot.cpp) | Startup sequence. |
| [core/game](src/core/game.cpp), [games/freeOrder](src/games/freeOrder.cpp), [games/ordered](src/games/ordered.cpp), [services/gameMode](src/services/gameMode.cpp) | Shared target state, free-order and fixed-sequence rules, and the mode catalogue. |
| [services/bluetooth](src/services/bluetooth.cpp) | BLE scanning, connection, and notification handling. |
| [services/wifi](src/services/wifi.cpp), [services/update](src/services/update.cpp) | Wi-Fi connection and HTTPS firmware updates. |
| [services/gameplay](src/services/gameplay.cpp) | Game lifecycle, progress, and timing. |
| [services/display](src/services/display.cpp) | TFT initialization, touch input, and refresh coordination. |
| [screens/main](src/screens/main.cpp) | Shared game screen and button hit areas. |
| [screens/home](src/screens/home.cpp) | Home navigation and Bluetooth connection controls. |
| [screens/gameSelection](src/screens/gameSelection.cpp) | Game mode, player order, round count, and equipment selection. |
| [screens/gameResults](src/screens/gameResults.cpp), [screens/playerHistory](src/screens/playerHistory.cpp) | End-of-game ranking, round details, and archived passages. |
| [screens/passageIntervals](src/screens/passageIntervals.cpp) | Shared view of all-hit and first-hit intervals, used in game results and player history. |
| [screens/players](src/screens/players.cpp), [screens/weapons](src/screens/weapons.cpp) | Player and equipment catalogues. |
| [screens/playerEditor](src/screens/playerEditor.cpp), [screens/removeEntry](src/screens/removeEntry.cpp) | Catalogue entry forms and deletion confirmation. |
| [screens/settings](src/screens/settings.cpp) | Bluetooth and Wi-Fi settings, calibration, SD card controls, and firmware updates. |
| [screens/targetTest](src/screens/targetTest.cpp) | Individual target hit counts and rearm status. |
| [screens/bluetooth](src/screens/bluetooth.cpp) | Bluetooth scan results and device selection on the touchscreen. |
| [services/settings](src/services/settings.cpp), [database/nvs](src/database/nvs.cpp) | Application settings and non-volatile storage. |
| [services/storage](src/services/storage.cpp) | SD mounting, catalogue updates, counters, and game archives. |

---

## Hardware Requirements

### Supported Controller

* Arduino Nano ESP32

### Supported Target Unit

* HMSoft four-target unit with Bluetooth Low Energy

### Supported Display

* MSP4021 touchscreen with a 480 x 320 landscape interface

### Supported SD Reader

* SPI SD card reader for player, equipment, and game data

---

## Dependencies

| Component | Dependency | Version |
|---|---|---|
| BLE | [Bluetooth](https://github.com/DeathManOne/Bluetooth) | 2.0.0 |
| Display and touch | [ST7796 MSP4020/MSP4021](https://github.com/DeathManOne/Screen-4inch-320x480-ST7796---MSP4020-and-MSP4021) | 1.5.0 |
| SD card | [SDCard](https://github.com/DeathManOne/SDCard) | 2.1.0 |
| Wi-Fi, HTTPS, and OTA | Arduino ESP32 core and ESP-IDF OTA APIs | Provided by PlatformIO Espressif 32 7.0.1 |

---

## Installation

### PlatformIO

For a fresh checkout, place a copy of the [Basic sketch](examples/Basic/Basic.ino) in `src/` as the local Arduino entry point. If `src/` already contains a sketch defining `setup()` and `loop()`, use that sketch.

```sh
pio run -e arduino_nano_esp32
pio run -e arduino_nano_esp32 -t upload
```

The display, touchscreen, and SD card pins are defined in [platformio.ini](platformio.ini). After upload, HMSoft is operated from the touchscreen.

---

## Configuration

The project uses compile-time settings in [platformio.ini](platformio.ini).

```ini
-D COUNT_TARGET=4
-D PROJECT_VERSION="1.1.0"
-D DL_FIRMWARE="https://github.com/DeathManOne/HMSoft-BadaBang/releases/latest/download/firmware.bin"
-D DL_FIRMWARE_MANIFEST="https://github.com/DeathManOne/HMSoft-BadaBang/releases/latest/download/update.json"
-D SD_CS=4
-D SD_CLK=5
-D SD_MOSI=6
-D SD_MISO=7
-D TFT_TOUCH_CS=8
-D TFT_TOUCH_MISO=12
-D TFT_SCREEN_CS=9
-D TFT_SCREEN_DC=10
-D TFT_SCREEN_RST=17
-D TFT_SCREEN_MISO=20
-D TFT_SHARED_MOSI=11
-D TFT_SHARED_CLK=13
-D TFT_WIDTH=480
-D TFT_HEIGHT=320
```

`DL_FIRMWARE_MANIFEST` points to the published version, file size, and SHA-256 checksum. `DL_FIRMWARE` points to the firmware image. The SD file paths are defined in the `[SDCard]` section.

---

## Usage

The [Basic sketch](examples/Basic/Basic.ino) shows how to call `HMSoft::setup()` and `HMSoft::loop()`.

### Connect and Play

1. If no valid calibration is stored, the touchscreen starts calibration automatically. Tap each point as it appears. The calibration is saved in non-volatile storage (NVS). An incomplete calibration save triggers recalibration at startup.
2. Turn on the HMSoft target unit. From the home screen, tap **Connect Bluetooth** to scan. Use **Next** to browse the results and **Connect** to select HMSoft. Once connected, the home screen offers **Disconnect Bluetooth**.
   HMSoft confirms the subscription to the target characteristic `FFE1` before saving the device or allowing play. The home screen shows **Target signal received** after the first valid hit message on that connection.
3. Tap **Play**, then use the mode selection arrows to choose a mode from **01** to **26**. Set the number of players and rounds, then select the players in the order they will play. Solo play offers **Guest**. Use the weapon selector to choose a catalogue entry or **No weapon**.
4. Tap **Continue**, then **Start**. Use **Next player** between players and **Next round** after everyone has played.

### Settings

The installed firmware version appears at the top. Use **Next** and **Previous** to switch between three pages.

- The first page offers **Auto BLE**, **Calibrate touchscreen**, **Remount SD card**, and **Test targets**. Auto BLE defaults to off and is saved in NVS. When enabled, the firmware reconnects to the last saved device, with automatic attempts paused while the Bluetooth selection screen is open.
- The second page offers **Delete all weapons**, **Delete all players**, **Clear history**, and **Clear all statistics**. Each action requires confirmation.
- The third page offers **Wi-Fi**, **Auto Wi-Fi**, and **Firmware update**. **Install update** appears when a newer version is available.

In **Test targets**, each target lights up on its first detected hit and displays its hit count. **Rearming** changes to **Ready** after 500 ms without a message from that target. **Reset test** clears the hit counts.

---

## License

HMSoft is licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later). See [LICENSE](LICENSE) for the full text.

---

## Author

[DeathManOne](https://github.com/DeathManOne)

[HMSoft project repository](https://github.com/DeathManOne/HMSoft-BadaBang)
