# Genesis · v0.1.0

A tiny offline settlement for the 320 × 240 ESP32-2432S028 dual USB board. This first edition uses ST7789 Normal (rotation 1), resistive touch and the original 4 MiB ESP32 partition layout. Other display variants are untested. No network account or Wi-Fi needed.

## Get a factory image

1. Extract the source into the Genesis repository, preserving .github/workflows and your LICENSE. Commit and push. In GitHub Actions open the completed Genesis factory image run. Download and extract Genesis-v0.1.0-FlashDock under Artifacts.
2. Back up old firmware and settings. Close serial monitors. In FlashDock choose Local file, ESP32, Genesis-v0.1.0-factory.bin. Paste the 64 hex digits from SHA256SUMS.txt and check the digest matches. Confirm the merged image for offset zero. Connect and install. A merged image overwrites the program, partitions and settings including NVS. Never install the standalone PlatformIO firmware.bin at offset zero.
3. Power down before inserting or removing the backed-up card. Boot with the desired card inserted. Tap the three targets, lifting fully between them. Touch calibration is stored in flash. Tap BOOT to skip touch setup if needed.
4. Check for SD OK. Tap System, note the world ID and save number. After some progress hold BOOT for two seconds then release. This pauses and saves. Wait for the save number to advance and SD OK. Press RST, return to System and compare the ID and number. The world resumes at 1x. Never disconnect during writes.

## Observe

- Map shows a 40 × 22 tile coast, woods, berries, mountains and a central fire. Tap a citizen to inspect. People opens an individual record. Tap the panel to cycle residents. Ten ticks make a day, 360 days a year. At 1x a year takes about an hour. Night darkens the map. Winter slows regrowth.
- The speed button cycles 1x, 6x, 24x, pause and 1x. Tap BOOT to cycle screens, hold two seconds and release for manual save and pause, or hold over four seconds to recalibrate. Tap Pause to resume.
- Twelve founders share stores. They eat at camp, forage, cut wood, explore and rest. The village spends 12 wood per shelter for four people. Births are possible each quarter with food, housing and an eligible parent. Children start working at ten simulated years. This is a simplified one-parent model. Starvation and old age can cause deaths. The population cap is 50. Extinction stops time.
- Log keeps the 12 latest events. System displays world seed, save number and heap. Green LED means supplies are adequate, red means less than one ration per resident, off means extinction. There is no full historical archive, multiplayer or Observatory yet.

## Storage

SD OK means a valid stored snapshot was loaded or written and checked. SD saves alternate /GEN01A.SAV and /GEN01B.SAV every minute while running. The 4 MHz SD bus uses pins 18/19/23/5. Names are reserved for this app. Copy both files while powered down for backups. To start fresh, move both files off the card and reboot. Never format a card to reset a world.

FLASH OK means the SD mount failed and a separate internal world is in use, with a 15-minute save interval. Flash and SD worlds never merge. Firmware flashing can erase the flash world. If switching media, check the world ID. RAM ONLY is temporary. RAM LOCK ONLY means existing save files could not be validated. Writes are disabled to protect them. FAIL means the last write or readback failed. Do not count on persistence in these modes. The checksum detects accidental corruption and the newest valid slot is preferred. Slots cannot protect against failure of the whole card. Save format 0x474e0100 is specific to this layout. Back up before upgrades.

## Build locally (optional)

Use Python 3.11 and PlatformIO 6.1.18 with its default home.

    python -m pip install platformio==6.1.18
    python -m unittest
    g++ -O2 -std=c++11 checks/world.cpp -o test-world
    ./test-world
    pio run -e dual
    python package_image.py

Check dist/ for the merged binary, hash and optional FlashDock catalog entry. Hardware testing is pending. The desktop checks exercise the simulation, snapshot validation and image offsets, not LCD, touch, filesystem or power loss.
