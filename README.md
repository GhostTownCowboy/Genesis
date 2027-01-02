# Genesis v0.11.3 · Beyond Westmere

[Waveshare 4.3″, 5″ and 7″ community beta](WIDE.md) · [Experimental installer](https://observatory.idchq.com/install#wide)

An autonomous settlement on an ESP32-2432S028 single Micro-USB or dual-USB board with XPT2046 touch and an ILI9341 or ST7789 screen, 4 MiB flash and an optional FAT32 microSD card. The simulation works offline. Public reporting is optional.

## Town names

New towns choose from 8,192 names using the world ID. Existing towns keep their original names. The Observatory adds a regional label when two worlds share a name, except for founding Oakhollow. Look up the eight-digit ID whenever you need an exact match. The label only appears online. No reset is needed.

Update the Observatory before deploying new firmware. Updated boards learn the new naming style from periodic BLE broadcasts. A visitor may briefly appear under an old name until its naming frame arrives. Older boards keep showing the classic visitor name until updated.

## Flash-only play and SD upgrades

Read [the transfer and USB upgrade guide](FLASH-TO-SD.md) before changing cards or updating flash-only firmware. With v0.11.3 installed, save and confirm FLASH OK, power off, add a blank FAT32 card and power on. Look for SD OK and verify the world ID. Existing SD saves take priority. Keep the card in the board after transfer.

## Room to Breathe

The [Observatory gallery](https://observatory.idchq.com/screenshots) has 23 new captures from a simulated world. Choose Slides for eight new 1080 × 1350 posts or Artifacts for three spoilers.

The main loop shares 3,520 bytes of temporary memory across routing, map occupancy, UI commands and OTA transfer. Keep these phases sequential. Never use the workspace from BLE, Wi-Fi callbacks or background tasks. The persistent screen hashes, world and save verification buffers remain separate.

## Great Works

Open **Log → Town → Great Works**. Eight illustrated landmarks unlock automatically at 5, 15, 30, 50, 75, 110, 150 and 200 full years since becoming a kingdom, subject to research goals. The seed assigns each landmark a time slot. Every project has a total discovery goal and a research field goal. They can finish independently. Tap a segment to jump to a project.

The Observatory uses the same rules on the last shared report, including reports from older builds with era and research data. Credit reflects the report used to verify eligibility. No historical completion dates are inferred. The ten new achievements bring the catalog to 260. The device journal and Observatory are the two places to see the illustrations. Gameplay, save format, SD writes and report size are unchanged from v0.10.1.

## Display refresh

v0.11.3 draws status and menu updates in small strips. System → Diagnostics shows **UI buffered** when the scratch space is available or **UI direct** for fallback rendering. The save format, clock settings and simulation are unchanged from v0.10.0. Update the Observatory first. When sharing is enabled, each report includes the firmware version, visible in the public world profile.

## A Matter of Time

Use **System → Clock** for an optional time and date overlay on the living map. Tap **System → Keeper → Artifacts** for six intergenerational stories. Follow a world in the [Artifact Museum](https://observatory.idchq.com/museum).

**Back up your card before OTA.** v0.11.3 reads v0.9 saves and extends them on the next checkpoint. Versions before v0.10.0 cannot read extended saves. Self-hosters should rebuild the Observatory first. See [upgrade, publishing, clock and Search Console instructions](UPGRADE-0.10.md).

## The World Beyond

Upgrade the Observatory first using [the deployment steps](OBSERVATORY-ACHIEVEMENTS.md). Back up each SD before OTA. Never use reset or the factory image to update a running civilization.

Open **System → Keeper**. Menus pause the simulation and return to the map after two minutes of inactivity. Assistance and Adversity require confirmation and share a 360-day cooldown. Assistance favors food when stores are low. Adversity can reduce supplies, energy or research. Neither action directly kills a resident. The intervention is saved immediately. The Journal holds the latest six events, including harmless sightings.

Sightings use existing passive BLE scans and optional passive Wi-Fi scans while disconnected. The Wi-Fi target interval is 30 seconds when memory, reconnection and BLE activity allow. If no network is configured, enable Offline Wi-Fi in Sightings to scan without joining. Turning effects off stops scenery scans. BLE meetings still follow the BLE setting. Sightings use a 96-entry temporary cache and at most one event per minute. Rotating addresses, cache eviction and restarts can produce repeats. No device names or radio addresses enter the save or Observatory. The optional report includes the terrain, totals, latest sighting or intervention and most recent intervention. Expect extra battery use from scanning.

**Reset is permanent.** New civilization replaces the active town, assigns a fresh ID and keeps settings. Full factory reset also clears Genesis settings, calibration and flash fallback saves. Neither formats the card or erases firmware. Only attached storage can be cleared. Both remove older Genesis fallback saves on the active medium. Back up the card first. Select an option, verify the name, hold BOOT for three seconds and release before seven seconds. Cancel or wait 30 seconds to leave without confirming. Keep power and the original storage connected. A paused reset requires the original medium. If online the board attempts to archive its last published report before rotating credentials. If this fails the old profile stays public and eventually appears offline. Archiving retains achievements. Valid reporting from the old identity reactivates its profile.

## First contact

Install v0.11.3 on both boards using OTA. Under System → Network, the button shows the action available. “BLE off?” means BLE is already enabled. On the map, a mint B means advertising started, peach means enabled without a successful start, and blue means disabled.

Open Log → More → Visitors or System → Diagnostics. TX on means NimBLE reports advertising active. Scans counts successful scan starts, RX counts valid beacons processed from other worlds, including repeats. Both counters restart at boot. A visitor entry confirms contact on that device. Check the other device separately. The two directions can arrive at different times.

## New keepers

For a blank board, open [Install Genesis](https://observatory.idchq.com/install) in desktop Chrome or Edge over HTTPS. Confirm the exact board and back up any data first. The factory image overwrites internal flash including settings. Use the device updater for a running Genesis world.

## Choosing the display

Both 4 MiB CYDs use the same factory and signed update images. This build assumes the original CYD pinout, GPIO 21 backlight and a 320 × 240 landscape display. Port count is a hint. It cannot identify the LCD controller. Other resolutions, touch controllers and ESP32-S3 boards are outside this release.

On a fresh installation the display test comes before calibration. Tap BOOT once per step, waiting a second between taps. Even a completely blank first screen can accept the button.

| Taps from first screen | LCD |
| --- | --- |
| 0 | ST7789 normal |
| 1 | ILI9341 normal |
| 2 | ILI9341 inverted |
| 3 | ST7789 inverted |

Match red, green, blue, white and black from left to right on a dark background. Hold BOOT for two seconds and release to save locally. Revisit System → Diagnostics → Display. If the screen is unreadable, wait for startup to finish and hold BOOT for eight seconds, then release. Never press it during power-up. A later preview reverts after a minute of inactivity. On the map a four-second hold and release restarts calibration.

OTA retains the saved display selection. Deploy the updated Observatory before publishing the new catalog. The updated installer still handles older dual-USB images and disables Micro-USB for those releases.

## The Age of Society

- **Wi-Fi recovery** starts after 15 seconds without a station connection and a usable IP. The first retry uses the saved credentials. The next follows 20 seconds later. After another 40 seconds, the board cycles just the Wi-Fi radio and rejoins. Longer outages use minute intervals with a radio cycle every third retry. Recovery stops on success and respects Wi-Fi Off. Exit keyboard, network selection or phone setup to resume automatic recovery. Open System → Network for a countdown. Clock sync and opted-in reporting resume on connection.
- **Log → Society** shows leadership, policy and the latest civic event. The first leadership review happens at the next 30-day boundary after migration. Laws, Councils and Elections unlock a chieftain, a council and a republic. Republics vote every four simulated years. Leaders are chosen from living adults. Experience in politics, hero status and trust can influence selection.
- Food relief exchanges timber for emergency provisions. The town watch reduces crime. Open books helps limit corruption. Festivals become more likely under a festival policy once music is known. Priests and religious traditions affect faith, which can encourage feasts. Thefts cost timber. Protests can slow current research. These rules run locally without player orders.
- **Log → Legend** contains five pages of six icons. Tap an icon for a description. Choose Inspect and tap the map for terrain or a structure beneath a citizen. Tap Map to cancel. Normal citizen, ocean and cemetery taps still work outside Inspect.
- The [Field guide](https://observatory.idchq.com/guide) includes all 30 map icons in day and night colors, status indicators, optional unlock hints, society and recovery help. Society reports include public leader ID, term, policy, civic scores, event counters and latest civic news. Older reports remain supported.
- For an existing installation, back up your SD and database, update the Observatory first, publish the signed assets and use OTA. The v0.7.0 snapshot is imported to a new generation. No database reset, new port or environment variable is needed.

## The Age of Progress

Tap the **map header or bottom resource strip** to open Town. Trades shows the occupation census. Ideas opens the research browser. Use the Field arrows for ten branches, then tap an unlocked item for its story. Log → More → Discoveries also opens research. The Town label on either journal index is another shortcut.

| Era | Discoveries | Historic peak | Residents with SD |
|---|---:|---:|---:|
| Settlement | 0 | 12 | 50 |
| Village | 8 | 20 | 75 |
| Township | 20 | 40 | 100 |
| City | 38 | 65 | 150 |
| Kingdom | 62 | 100 | 200 |

Every 30 simulated days the settlement checks its peak, four-home minimum and discoveries. Only one advancement and one public building can occur per review. Public buildings use 32 wood above a reserve. They are map overlays. Housing remains four people per home. Advanced roles support the shared economy, and citizens still help gather food and wood. The counters include retirees. Clergy and politicians are currently cultural roles. Trade experience grows monthly and some apprentices follow a parent's trade.

All 13 original discoveries carry forward. The 100 entries include cultural and comedic milestones, branch bonuses and individual unlocks. Raising population, meeting a peer, employing scholars and building a university can improve monthly research. A full bar waits for an eligible idea. Navigation needs eight voyages, aqueducts need two floods, and germ theory needs a fever outbreak recorded after upgrade. Diplomacy needs contact or 150 expeditions. Two of the ten final discoveries can arise locally depending on seed. The other eight require a visiting teacher, so a solo world can reach at most 92. Each visitor teaches at most one eligible discovery over its lifetime. Update both devices for advanced teaching and populations above 50.

The Observatory labels first **reported** discoveries. It records the first accepted claim per idea in SQLite. On upgrade it uses the earliest retained report among existing worlds with that discovery. Historical discovery order cannot be reconstructed. Claims and names are device-reported. Projected lifespan models aging alone for a neutral family under current conditions. The mean age at death uses actual recorded deaths including illness, hunger and expedition losses.

## Generations

- Open **People** and tap the **Tree** area to see four levels of ancestry. Up follows the recorded parent. Child follows the first living child in slot order. People returns to the selected living citizen. The simulation keeps the original single-parent model. Unknown roots are not assigned to an invented founder.
- **Log → Families** opens the largest recorded house. Tap left or right for the twelve founder lines. Each line shows living membership, generation depth and combined living skill XP. Only families with eligible adults compete for a birth, then one eligible adult is selected inside the chosen family.
- **Log → Census** shows living age groups, longest living line, deepest recorded generation, oldest survivor and completed lifespans since migration. Mean age at death is an observed average. The all-time record here covers completed lives only.
- **Log → Memorials** opens the last 50 recorded deaths, newest first. Tap either half to browse. The three stones south of camp appear after the first recorded death and open this same view. Older entries move beyond the on-device window. The tree follows links available in the living population and this recent register.
- **Log → Customs** shows six unlocks. Nepotism biases the family trade, inheritance grants up to four starting XP per craft, funerals add farewells, midlife crises send some adults on quests, and life insurance returns six food when space permits. Retirement allows rest from age 70 when supplies are healthy. Elders can teach teenagers even before retirement.
- **Log → More** contains the previous discovery, trait, harbor and encounter pages. Age groups are 0–9, 10–17, 18–59 and 60+. Children have shorter sprites, teens wear blue and elders carry canes.

### Storage and sharing

The GEN09A.SAV and GEN09B.SAV snapshots alternate on the original five-minute running schedule. A verified checkpoint also flushes new deaths to F<seed>.CSV on SD. Its fixed-width rows contain the entry number, citizen and parent IDs, zero-based world day of death, lifetime in days, surname, generation, food and timber XP, distinction, cause, nature and seed. Trim the trailing spaces when importing. Copy this file with the saves. Do not edit it in place. Data from before migration cannot reconstruct every deceased person. The older G<seed>.CSV event log continues separately.

An incomplete final record can be retried from a valid snapshot. Diverging archives or more than 50 unflushed deaths can require manual recovery. On a Family archive error preserve the card before proceeding. Flash-only play has no CSV. Keep an SD backup for upgrades. Flash-only saves use a compact 50-resident layout. NVS space is limited, especially with prior snapshots. Use SD for full play.

The Observatory adds a separate vital table automatically. Keep the original Compose project and database. Birth and death totals over the visible chart window start with the first upgraded server sample. Publishing sends aggregate family data, oldest and longest-lived citizen IDs and ages, latest legendary memorial and customs. The full register stays on the card. The gallery includes virtual-display captures.

## Earlier discoveries



- **Tap the ocean** to see Harbor. Sailing is discovery 13. Every 30 days a settlement with Sailing, four residents and at least 24 wood has at least a 40% chance to spend six wood on a 12-day voyage. Watch for the moving white sail. Fish bring at least 24 food, wrecks yield 20 wood and an old boot does absolutely nothing.
- **Log → More → The guild** shows the four inventions after Insurance. Each year the guild takes two food per hut when that leaves more than four per citizen. One claim in four is denied on average. Claims adjusters and deductibles reduce damage, fine print helps against fire, and extended warranties let victorious expeditions contribute research.
- **Log → More → Visitors** retains a first story and the first eligible invention each visitor taught you. Tap the page to switch visitors. Enable BLE on two distinct worlds. The devices alternate old technique packets with compact story codes and discovery lists. Old boards still get basic skills. The stories use built-in phrases. No free text, credentials or keeper names travel by BLE. Publishing includes peer IDs, story codes and shared discoveries.
- **New traits** adjust birth odds, the length of the growing season and expedition frequency by small amounts. Existing titles stay the same. Ruins can yield research. Floods and drought reduce food, and fever affects health.

## Existing installations

Use the same repository, signing key and Docker Compose project as before. Copy the project contents including .github into the checkout, commit and push. Wait for the signed Publish artifact. Update the Observatory before publishing this firmware. The older service rejects the extended report with HTTP 400 or 413. The updated service also understands older devices.

On the Ubuntu host, from your existing checkout:

```sh
cd /opt/stacks/genesis
git pull --ff-only
docker compose up -d --build
docker compose ps
curl -fsS http://127.0.0.1:8097/stats.json
```

Keep .env and the worlds volume. Do not run docker compose down -v. Back up the SQLite volume before changing the server. The new profile data is stored inside the existing JSON body. The dashboard marks ID 509EE113 as the founding civilization. This is a display badge only. Adjust the two occurrences in docs/index.html for independent installations.

### Project and hardware links

The header links to the repository and latest release. Start a civilization links to the setup guide and all releases. The default is GhostTownCowboy/Genesis. Optional settings for the Docker service belong in the existing .env file:

```
GENESIS_REPO=GhostTownCowboy/Genesis
CYD_AMAZON_URL=
```

Use the actual Amazon US product URL or SiteStripe short URL for the matching dual USB ST7789 model. Keep the entire link, including any Associates tag, on one line. Use single quotes around the URL if needed. The page shows the paid-link disclosure next to the button. Empty or invalid URLs hide the button. HTTPS on www.amazon.com, amazon.com, link.amazon, amzn.to or a.co is accepted. The operator is responsible for choosing the correct product and registering their site with Associates. Run docker compose up -d after editing .env. The links are part of the hosted dashboard. The optional offer is absent on static Pages exports.

### Updating the CYD from v0.3.5 through v0.8.2

1. Hold BOOT for about two seconds. Confirm SD OK. Record the world ID, date and population. Power off and make a complete copy of the card. Reinsert it with power off.
2. Publish the signed OTA pair as described below after upgrading the server. Keep power connected through System → Updates → Check → Install.
3. The newest valid GEN07 SD slot is imported to a separate GEN09 save and read back for verification. If GEN07 is absent the loader checks GEN06, GEN05, GEN04, GEN03, GEN02 and then GEN01. An existing invalid generation blocks fallback. Older files stay on the card. Stop and preserve the card if you see RAM LOCK, TRIAL LOCK or a failed save.
4. Verify the original ID, census, SD OK and Network → Upload OK. Checkpoint again and power-cycle. Older firmware can only use its older save generation. Going backward loses progress since conversion and the server may reject the older tick. Never delete the newer saves on the only copy of a world.

## Open Log to explore

Tap Log for the topic index. Recent shows routine events. Tales opens the three history pages. Use Prev, Index and Next inside a topic. The first page shows eight recent events. World traits uses eleven fixed scores between -5 and +5, derived only from the world ID. Higher soil and forest scores improve delivery yields. Ingenuity changes discovery odds, curiosity and courage influence expeditions, resilience reduces disaster severity, luck improves victories and work ethic changes recovery at the extremes. All eleven traits can determine the title. A separate seeded score breaks ties among the strongest traits identically on the CYD and the Observatory.

Tap a learned discovery to see its story. Starting on day 90, an event check occurs every 30 simulated days. Discoveries are permanent. Quakes, wildfires and blizzards begin after a year and affect supplies or energy. Expeditions target only local monsters. They cost supplies and take an adult away from ordinary work for 6–12 simulated days. Success brings supplies, and a retreat can cause injury. A champion earns legendary status with three wins. Tales I–III retain the last 24 special events including encounters. New counters start at zero on migration. The Observatory receives counters, the latest tale and the champion with the usual opt-in reports.


## First-time signing setup only

Use a public GitHub repo for the release feed. Extract this directory into the existing GitHub Desktop checkout including dotfiles. Keep the existing .git directory. Do not place private keys, saves or your .env inside the committed files.

Generate the signing key once on a trusted Ubuntu machine outside the checkout. Keep a protected backup. Never send the key in chat or a GitHub issue.

```sh
umask 077
mkdir -p "$HOME/.genesis-private"
cd "$HOME/.genesis-private"
test -e signing.pem || openssl genrsa -out signing.pem 2048
cat signing.pem
```

Copy the entire PEM including both boundary lines into the Genesis repo under Settings → Secrets and variables → Actions → New repository secret. Name it **GENESIS_SIGNING_KEY**. Keep write access and workflow changes restricted to trusted maintainers. Clear the terminal and clipboard afterward. Every signed build embeds the corresponding public key. Changing or losing the private key requires another USB installation for existing devices unless a key transition is arranged first.

Commit summary — Genesis v0.11.3 Expand town names and distinguish duplicate worlds

Push and open the successful Actions run. Verify BOTH Genesis-v0.11.3-FlashDock and Genesis-v0.11.3-OTA artifacts exist. A build without the secret only creates the USB artifact with updates disabled. If the size check fails, keep the existing installation. The custom dual.csv reserves 2,031,616 bytes per application. Never bypass the guard.

## USB installation from older single-slot versions

1. On v0.2.1, v0.2.0 or v0.1.0 hold BOOT two seconds. Confirm SD OK, note world ID, date and population. If it says FLASH, stop here. The merged image erases internal settings and there is no v1 flash-only migration. Power down, remove card and copy GEN02A.SAV, GEN02B.SAV, older GEN01 files and the CSV archive (whichever exist) to a PC. Keep private. Do not format.
2. Complete the signing steps above. On GitHub open Actions → Genesis factory image → successful run → Artifacts → Genesis-v0.11.3-FlashDock. Extract the artifact. In FlashDock use Local file, ESP32 and Genesis-v0.11.3-factory.bin at 0x0. Verify the 64 hex digits from SHA256SUMS.txt. Back up other flash contents before installing. Never flash the plain PlatformIO firmware.bin at zero.
3. Disconnect power after installation. Insert the original SD and reboot. Recalibrate with three separate taps. Check System for the original seed and SD OK. The first boot migrates supported older saves as explained above.
4. Save again and reset. Check the same ID and residents. A blank card can import a flash world on v0.11.3. Existing worlds never merge. Internal settings must be provisioned again after factory flashing.

## Controls and new behavior

Tap a resident or People. Use Prev and Next to cycle through residents. Tap Parent to jump to a living parent or Oldest to find the oldest surviving resident when that parent is unavailable. System groups Network, Updates, Trends and Diagnostics. Hardy citizens tire more slowly, Curious citizens roam more, Thrifty citizens favor food and Crafty citizens favor timber. One delivery earns one XP. The dominant skill names the occupation. A skill yields an extra unit after 12 deliveries. At 40, the world gains a shared Harvest or Timber technique. The first implementation shares these automatically with nearby worlds when BLE is enabled. No full text story transfer yet.

Map uses revised shoreline, mountain, tree and cottage tiles. Log shows eight recent entries plus 24 special events. Tap System → Trends for actual people, food and wood totals. Each chart scales independently and shows up to 24 samples every 30 game days plus the current value. Speed cycles 1x/6x/24x/pause. Tap BOOT to change screens, hold two seconds to save and pause, four to recalibrate. Year length 360 days. Up to 200 residents with SD.

SD autosave every five real minutes while running. Flash-only every 15 minutes. The CSV archive G<seed>.CSV appends event number, zero-based day, event code, subject ID, population, food and wood at logging. Codes 0–7 are founding, shelter, birth, death, shortage, recovery, encounter and learning. Code 8 is a discovery, 9–11 disasters, 12–15 departures, 16–19 victories, 20–23 retreats, 24 hero and 25 legend. Subject is decimal, including foreign seeds (hex on screen). Import can retain only the last 12 existing notes. The archive is best effort. A reset between event logging and checkpoint can repeat numbers. No import of unrecorded events.

## On-device setup

A newly created SD world offers Connect to Wi-Fi or Continue offline after touchscreen calibration. Existing saves go directly to the map. Setup dialogs pause the simulation and return to the map after five idle minutes. BOOT backs out. The map shows connection bars, a B for BLE and an exclamation point for available updates. Mint indicates connected or broadcasting. Amber indicates waiting.

1. Open System → Network → Choose WiFi. Scan the 2.4 GHz list, page through results or select Manual for hidden networks. A less negative dBm value means a stronger signal.
2. Tap the password field. Use Caps, #+=, Space and Del. Show reveals only the current entry. Tap Done, then Test. Open networks can use a blank password. The keyboard handles printable ASCII. For other characters use the phone form. Saved passwords are never prefilled in this editor.
3. Wait for a local address, then Save to checkpoint and restart. A successful test verifies local Wi-Fi and DHCP. Cancel restores the previous connection. Turn off retains credentials and leaves BLE independent.
4. Under Observatory set the keeper name (up to 24 ASCII letters, digits, spaces or underscores) and hostname. Tap Clear to replace the hostname. Test checks the public HTTPS stats response without publishing. Enable Publish and Save to report. Upload OK on the Network page confirms acceptance. Changing host replaces the previous device key. Disabling publication keeps the existing key and public history.
5. BLE controls remain on Network. Advanced contains Phone setup and Forget Wi-Fi. Forget clears both Wi-Fi and Observatory credentials. Settings are stored unencrypted in device NVS.

## Optional phone setup

- Tap System → Network. BLE on? or BLE off? opens confirmation. This works offline and saves before restarting. Forget WiFi removes both Wi-Fi and Observatory details, retaining BLE.
- Tap System → Network → Advanced → Phone setup. The world saves and pauses. Connect your phone to Genesis-XXXX using the one-time key shown on the CYD. Stay connected without internet. Type http://192.168.4.1 in the phone browser. This is a local HTTP form on the temporary protected hotspot, not a captive portal. Keep the key private.
- Enter the exact 2.4 GHz name and password. Set the nearby encounters checkbox. For public reporting, expand Public Observatory, tick Publish, enter an optional public display name and confirm the hostname. Leave the device key blank for automatic setup. Clearing Publish pauses reports. Save to restart, then check System → Network. The board validates the form but does not test login before saving. Reopen setup if the connection stays on waiting. Wireless settings live in unencrypted NVS, not the world save.
- BOOT cancels. Setup times out in five minutes and restarts with prior settings. Factory installs require reconfiguration. USB remains optional.

## USB setup (optional, Windows)

Close the FlashDock connection, save first and leave the powered board connected. In desktop Chrome or Edge open tools/setup.html locally. If Web Serial is unavailable serve tools on localhost with python -m http.server 8765 --bind 127.0.0.1 --directory tools then open http://localhost:8765/setup.html. No backend is needed for setup. Select the board and wait for confirmation. The USB serial port can reset the board. Settings replace previous ones, bind to the current world and are stored unencrypted in device NVS. Use only a trusted computer. Never commit credentials. Sending blank settings disables both radios.

- BLE only: check BLE, leave other fields blank. Passive scans run for 4 seconds roughly every 9–11 seconds until first contact, then every 20–23 seconds. Two enabled boards with distinct world seeds should meet. Each broadcasts ID, year, population and two technique bits in an unpaired beacon. A receiver remembers up to 24 distinct worlds, records the first encounter and learns missing techniques. Encounter reports are unauthenticated, can be spoofed and may be one-sided. Use in trusted surroundings. Same-seed clones ignore one another. There is no pairing, mesh relay or citizen transfer.
- Wi-Fi only: enter a 2.4 GHz SSID and password. Leave host and key empty for local connection testing. Check System → Network for Wi-Fi online.
- Upload: supply Wi-Fi again, the HTTPS host only (no scheme, path or port) and a private 64-character lowercase hex key. Tick BLE again if wanted. Requires working DNS, NTP and a trusted HTTPS chain to ISRG Root X1/X2, GTS Root R4 or GlobalSign ECC Root R4. Uploads run about every 15 real minutes, retry after 60 seconds and can briefly pause the simulation. The next report replaces missed reports. Low heap skips a post. The original ISRG trust anchors are from letsencrypt.org/certs/isrgrootx1.pem and letsencrypt.org/certs/isrg-root-x2.pem.

## Public installer

The Docker Observatory serves /install separately from the leaderboard. Keep FlashDock private. Allow GET on /install, /factory.json and /factory/<digest>.bin through the HTTPS proxy. The server needs outbound HTTPS to GitHub and its release CDN. The browser loads ESP Web Tools v10 from unpkg.com. Factory assets are fetched only from the configured repository’s latest release. Keep that repository under trusted control. A matching SHA-256 checks transfer integrity, it does not independently authenticate the publisher. Signed OTA remains separate.

The factory cache lasts five minutes in memory. Failed downloads retry on demand after 30 seconds. An unavailable or inconsistent release blocks installation. Check /factory.json for the expected version and digest and test /install on a spare device before announcing it. The public installer does not need any access to FlashDock.

## Publishing updates

On GitHub, extract the Genesis-v0.11.3-Publish artifact. Create a stable release from that exact commit tagged v0.11.3. Upload **genesis.meta**, **genesis-ota.bin**, **catalog.json** and **Genesis-v0.11.3-factory.bin** as individual assets with exactly those names. Mark latest. The CI workflow does not publish automatically. Never put a factory image in place of the OTA file. First confirm the baseline shows Up to date under System → Updates → Check. No release published means the asset is absent, private or unpublished.

For subsequent versions increase both VERSION and BUILD in release.py (for example 0.6.1 and 601). Match the version labels in src/main.cpp, package_image.py, and .github/workflows/build.yml. Build with the same secret and repeat the stable release process. Test on a spare SD and device before updating a valued save. Devices check about 45 seconds after startup if Wi-Fi and clock are ready, then daily while running. A check can briefly pause simulation. Tap Update → Updates → Install to approve. Keep the board powered and card inserted. Checks use GitHub HTTPS independently of the Observatory. Offline play continues without an update. Low RAM can require disabling BLE and restarting.

The metadata contains a board tag, build, size, version and SHA-256 digest signed with RSA-2048. Only a newer, verified application can be selected by the updater. The inactive partition is written after verifying an SD checkpoint. The new application attempts to restore the same SD world before continuing. A trial that reaches the startup guard but fails the save check, or restarts before completing that check, attempts to select the prior slot. This is application-level recovery. It cannot handle every early crash, a missing guard in a future version or faults after the trial clears. Keep FlashDock and a known working factory image available. Hardware secure boot is not enabled. Future releases must preserve the trial check and a compatible save reader.

## Observatory v0.4.0 · Ubuntu

Use the existing Genesis checkout or clone the public repository. Port 8097 is configurable in .env. Keep the same Compose project name to retain the named volume.

```sh
test -e .env || cp .env.example .env
docker compose up -d --build
docker compose ps
curl -fsS http://127.0.0.1:8097/stats.json
```

The example enables public registration for up to 500 worlds. With no .env file registration defaults closed. Set OPEN_REGISTRATION=false and rerun docker compose up -d after enrolling your own devices to close enrollment. Existing registered devices can still report. Old GENESIS_KEYS entries are optional preauthorized enrollment keys. The first accepted key claims an ID. Self-reported statistics, world IDs and nicknames are unverified. A public operator should expect spam and false submissions. Anyone who knows an unregistered ID can claim it first. Register your own saved worlds before advertising the service.

Route observatory.idchq.com (editable on the CYD or phone) via pfSense HAProxy to HTTP 192.168.1.99 port 8097. Use HTTPS on the frontend with a valid chain trusted by src/roots.h. If using Cloudflare proxying, verify the edge certificate chain is trusted by the board. Keep the Docker port private and restrict access to the proxy and trusted LAN. Keep FlashDock on its LAN listener. Before public exposure, enforce connection and request limits at the edge, cap POST bodies to 768 bytes, allow POST only on /api/report and exempt this machine endpoint from browser challenges. Never log Authorization headers. The built-in HTTP server is intended for small groups behind a reverse proxy. Use a production service stack for substantial public traffic.

Open the HTTPS dashboard. Current reports appear after a successful POST, then normally every 15 minutes. Network → Upload OK confirms acceptance. 403 indicates closed enrollment, 409 a different key or older checkpoint, 503 a full registry. Negative codes can indicate network or TLS errors. Check the clock and DNS. The board keeps its reporting secret in NVS. A factory reflash, changing reporting hosts or forgetting Wi-Fi can lose access.

On the server, after independently confirming ownership, replace 00000003 with the correct eight-digit uppercase world ID and run:

```sh
docker compose exec observatory python recover.py 00000003
```

Confirm the ID and enter the replacement key in the phone form once. It revokes the old key. An older save must catch up to the last reported tick. Never share the recovery output.

The container stores the latest report indefinitely and keeps up to 2,880 quarter-hour samples per world, pruned on write. An offline or extinct world remains listed. Stopping reporting leaves published data on the server. Back up the SQLite volume before upgrades. Avoid docker compose down -v. The live dashboard is served by Docker. For a static GitHub Pages snapshot replace docs/stats.json with a public export. History requires the live service and snapshot status reflects export time.

## Development

Run python -m unittest, node checks/dashboard.js, node checks/installer.js and build the C++ checks individually with g++ -std=c++11 -O2. For local PlatformIO run python release.py prepare first, then pio run -e dual, python package_image.py and python release.py sign. Use the same GENESIS_SIGNING_KEY environment variable in the preparation and signing steps. Set GITHUB_REPOSITORY to owner/repo when building locally. Never publish an untested release over a known-good one.
