# Genesis Wide · v0.11.2-wide.1

One main branch, two builds. A separate GitHub prerelease serves only the S3 installer. Existing CYDs remain on signed v0.11.2. No stable release or new signing secret is needed.

## Community test boards

Only these standard Waveshare capacitive models with 800 × 480 RGB, 16 MB flash, 8 MB octal PSRAM and CH422G expansion are candidates. Each needs physical testing.

- [ESP32-S3-Touch-LCD-4.3](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3)
- [ESP32-S3-Touch-LCD-5](https://docs.waveshare.com/ESP32-S3-Touch-LCD-5)
- [ESP32-S3-Touch-LCD-7](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7)

Exclude other revisions with changed wiring, letters B or C, non-touch models, 1024 × 600 screens and generic boards with similar names. USB chip detection cannot verify the panel. Check the PCB before installing.

## Publish from main

1. In GitHub Desktop, commit the project including both new .github files. Suggested summary is “Add Waveshare S3 wide beta and separate Observatory installer”.
2. Push main. Check both Genesis factory image and Genesis Wide beta workflows. Only use the Genesis Wide beta artifact for this prerelease.
3. Download and extract Genesis-v0.11.2-wide.1-Publish. Create tag v0.11.2-wide.1 at the tested commit. Mark as a pre-release, leave latest unchecked and attach wide.json and Genesis-wide.bin individually. Keep the existing CYD release as Latest. Never attach the S3 image to stable or reuse the stable OTA metadata.
4. Update the Observatory from the Ubuntu stack directory. Keep .env and the data volume.

    cd /opt/stacks/genesis
    git pull --ff-only
    docker compose up -d --build observatory
    curl -fsS http://localhost:8097/wide.json

5. Visit https://observatory.idchq.com/install#wide and select each beta. If GitHub assets are unavailable the beta stays disabled. Failed lookups cache for 30 seconds. CYD uses its own catalog. Subsequent betas should use a new immutable prerelease tag and update the pin in observatory/factory.py, package_wide.py, tests and workflow artifact name. Align the base version in src/ota.h with the core at that time.

## Suggested title

Genesis Wide v0.11.2-wide.1 — Waveshare 4.3″, 5″ and 7″ community beta

## Suggested release description

Give your villagers a bigger desk. This first experimental port targets the standard Waveshare ESP32-S3-Touch-LCD-4.3, -5 and -7 capacitive 800 × 480 models. The village renders at 2× pixel size. Tap the right BOOT pad to cycle pages or hold for two seconds and release to save.

Hardware testing needed. Use a spare board and a blank FAT32 card. Back up the factory firmware first. A USB installation can erase internal data. Keep your existing town and its SD card on the original board. The beta has fixed brightness and USB-only firmware updates.

[Install the beta](https://observatory.idchq.com/install#wide) · [Report success or a bug](https://github.com/GhostTownCowboy/Genesis/issues/new?template=wide.yml)

## First test

- Confirm a centered 640 × 480 game area, legible text, stable colors and a working BOOT pad. Physical GPIO0 carries green data. Avoid using the hardware BOOT button while playing.
- Try taps near all four corners, keyboard entry and clock. Verify touch and display stay aligned. Test a 2-second save and check SD OK. Reboot with the same card and compare world ID and population.
- Try Wi-Fi, Observatory reporting and BLE. Watch for flicker during SD writes and radio activity. Send the board revision, outcome and sanitized serial output at 115200. Never upload device backups.
- If startup fails, stop and report it. Do not try a different model's image or move a live town into the beta.
