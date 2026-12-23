# Genesis v0.2.1 · First contact

Autonomous pixel settlements on ESP32-2432S028 dual USB, ST7789 Normal, 4 MiB. Works offline. Both radios default off. The optional Observatory is a separate container. The workflow builds a merged factory image for FlashDock with a larger 3 MiB app partition and no OTA.

## Upgrade Oakhollow first

1. On v0.2.0 or v0.1.0 hold BOOT two seconds. Confirm SD OK, note world ID, date and population. If it says FLASH, stop here. The merged image erases internal settings and there is no v1 flash-only migration. Power down, remove card and copy GEN02A.SAV, GEN02B.SAV, older GEN01 files and the CSV archive (whichever exist) to a PC. Keep private. Do not format.
2. Copy this source including .github into the Genesis repository. Push. On GitHub open Actions → Genesis factory image → successful run → Artifacts → Genesis-v0.2.1-FlashDock. Extract the artifact. In FlashDock use Local file, ESP32 and Genesis-v0.2.1-factory.bin at 0x0. Verify the 64 hex digits from SHA256SUMS.txt. Back up other flash contents before installing. Never flash the plain PlatformIO firmware.bin at zero.
3. Disconnect power after installation. Insert the original SD and reboot. Recalibrate with three separate taps. Check System for the original seed and SD OK. The first mount without GEN02 saves imports the highest valid v1 SD save. It keeps v1 files untouched, uses GEN02A.SAV and GEN02B.SAV, and adds the new counters from zero. Peak starts at migration population. If there is a save error, stop and retain both generations. To roll back, flash the previous image with the card removed, then return the card while powered off. v1 cannot read post-upgrade progress.
4. Save again and reset. Check the same ID and residents. Flash-only fallback creates a separate world. It never merges with SD. Internal settings must be provisioned again after factory flashing.

## Controls and new behavior

Tap a resident or People. Tap the details to cycle. Hardy citizens tire more slowly, Curious citizens roam more, Thrifty citizens favor food and Crafty citizens favor timber. One delivery earns one XP. The dominant skill names the occupation. A skill yields an extra unit after 12 deliveries. At 40, the world gains a shared Harvest or Timber technique. The first implementation shares these automatically with nearby worlds when BLE is enabled. No full text story transfer yet.

Map uses revised shoreline, mountain, tree and cottage tiles. Log holds twelve entries. Tap System → Trends for actual people, food and wood totals. Each chart scales independently and shows up to 24 samples every 30 game days plus the current value. Speed cycles 1x/6x/24x/pause. Tap BOOT to change screens, hold two seconds to save and pause, four to recalibrate. Year length 360 days. Up to 50 residents.

SD autosave every minute while running. Flash-only every 15 minutes. The CSV archive G<seed>.CSV appends event number, zero-based day, event code, subject ID, population, food and wood at logging. Codes 0–7 are founding, shelter, birth, death, shortage, recovery, encounter and learning. Subject is decimal, including foreign seeds (hex on screen). Import can retain only the last 12 existing notes. The archive is best effort. A reset between event logging and checkpoint can repeat numbers. No import of unrecorded events.

## Phone and touchscreen setup

- Tap System → Network. BLE on? or BLE off? opens confirmation. This works offline and saves before restarting. Forget WiFi removes both Wi-Fi and Observatory details, retaining BLE.
- Tap Wi-Fi phone setup. The world saves and pauses. Connect your phone to Genesis-XXXX using the one-time key shown on the CYD. Stay connected without internet. Type http://192.168.4.1 in the phone browser. This is a local HTTP form on the temporary protected hotspot, not a captive portal. Keep the key private.
- Enter the exact 2.4 GHz name and password. Set the nearby encounters checkbox. Leave the optional Observatory section closed to keep existing reporting settings. Save to restart, then check System → Network. The board validates the form but does not test login before saving. Reopen setup if the connection stays on waiting. Wireless settings live in unencrypted NVS, not the world save.
- BOOT cancels. Setup times out in five minutes and restarts with prior settings. New firmware installs require reconfiguration. USB remains optional.

## USB setup (optional, Windows)

Close the FlashDock connection, save first and leave the powered board connected. In desktop Chrome or Edge open tools/setup.html locally. If Web Serial is unavailable serve tools on localhost with python -m http.server 8765 --bind 127.0.0.1 --directory tools then open http://localhost:8765/setup.html. No backend is needed for setup. Select the board and wait for confirmation. The USB serial port can reset the board. Settings replace previous ones, bind to the current world and are stored unencrypted in device NVS. Use only a trusted computer. Never commit credentials. Sending blank settings disables both radios.

- BLE only: check BLE, leave other fields blank. Passive scans run for 4 seconds roughly every 20–25 seconds. Two enabled boards with distinct world seeds should meet. Each broadcasts ID, year, population and two technique bits in an unpaired beacon. A receiver remembers up to 24 distinct worlds, records the first encounter and learns missing techniques. Encounter reports are unauthenticated, can be spoofed and may be one-sided. Use in trusted surroundings. Same-seed clones ignore one another. There is no pairing, mesh relay or citizen transfer.
- Wi-Fi only: enter a 2.4 GHz SSID and password. Leave host and key empty for local connection testing. Check System → Network for Wi-Fi online.
- Upload: supply Wi-Fi again, the HTTPS host only (no scheme, path or port) and the 64-character key below. Tick BLE again if wanted. Requires working DNS, NTP and a trusted HTTPS chain to ISRG Root X1/X2. Uploads run about every 15 real minutes, retry after 60 seconds and can briefly pause the simulation. The next report replaces missed reports. Low heap skips a post. The compiled trust anchors are from letsencrypt.org/certs/isrgrootx1.pem and letsencrypt.org/certs/isrg-root-x2.pem.

## Observatory (optional, Ubuntu)

From a writable stacks directory, after publishing this repository:

    git clone https://github.com/GhostTownCowboy/Genesis.git genesis
    cd genesis
    (umask 077; set -C; printf 'GENESIS_KEYS=%s\n' "$(openssl rand -hex 32)" > .env)
    docker compose up -d --build
    docker compose ps

Generate .env once. Retrieve the value privately on your server. Keep that key for this world. To add devices append comma-separated unique 64-character lowercase hex tokens to GENESIS_KEYS and run docker compose up -d. The first key that reports a seed owns that world. Losing a key requires administrator recovery. SQLite lives in the worlds volume. Do not run compose down -v unless deleting all records is intended.

Dashboard http://192.168.1.99:8097 (set GENESIS_PORT in .env if occupied). Use a separate internal HAProxy hostname e.g. observatory.idchq.com with a production certificate and LAN DNS override, the same pattern as FlashDock. Route HTTPS to the container HTTP port. Restrict backend access to trusted clients. No WAN rules needed. Do not send credentials over direct HTTP. This small server is for a trusted LAN only. Stats GET is unauthenticated. Reports include world seed and aggregate counters, never network credentials or personal names. API POST /api/report checks key, payload, seed ownership and nondecreasing tick. 401 key rejected, 409 ownership or older tick, 400 malformed. World IDs are random 32-bit seeds, not guaranteed globally unique. Rankings are self-reported, not cheat-proof.

## GitHub Pages

The Docker dashboard refreshes every minute. The public option is a manual snapshot. Review the exported stats.json for publication, replace docs/stats.json, commit, then enable Settings → Pages → Deploy from a branch → main → /docs. No real data is shipped. Updating docs/stats.json publishes all registered IDs, names, counters and report timestamps. Do not put .env, credentials or saves under docs. The page never calls your private host. For automated public updates a separate publishing path is needed.

## Development

Python 3.11, platformio 6.1.18, pio run -e dual then python package_image.py. Output in dist. Python unittest exercises packaging and the API. Native C++ tests use checks/world.cpp and checks/migration.cpp (with the archived v1 engine). Hardware and dual-radio validation pending.
