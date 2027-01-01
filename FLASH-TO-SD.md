# Genesis v0.11.2 • Moving a flash town to SD

## Already on v0.11.2

1. Hold BOOT for two seconds and release. Record the world ID, date and population under System. Look for FLASH OK. If you see FLASH FAIL, photograph Diagnostics before rebooting. The transfer can only recover a verified checkpoint. Unsaved changes in RAM disappear on power loss.
2. Turn the board off. Insert a blank FAT32 microSD card. A known working 32 GB card is a good choice. Never hot-swap storage.
3. Power on and leave power connected. Look for Town moved to SD, then SD OK. Check that the ID matches. Save again and reboot with the same card. Back up the card.
4. The world keeps its age, residents, family totals, research, Keeper history and artifacts. The last 50 individual memorials are available at most. Older entries cannot be reconstructed. Growth depends on food, housing, births and the current era. Settlement still caps at 50. Village allows 75, Township 100, City 150 and Kingdom 200.

Settings and Observatory credentials stay on the original board. Flash saves alternate every 15 minutes while running, SD every five minutes. Flash supports optional reporting. OTA still requires SD. If a town already exists on the card it takes priority. No towns are merged. For legacy firmware predating v0.9, verify a current flash checkpoint first.

After a successful move, the internal copy remains a frozen backup. Missing or unrecognized media can pause startup to prevent duplicate timelines. Reinsert the original card with power off. A failed rename can resume on the same card. If GENMOVE.TMP fails verification, preserve the whole card and the internal backup before troubleshooting. Do not reset or erase. A corrupt or full device cannot guarantee recovery.

## Existing v0.11.1 flash-only town on a stock 4 MiB CYD

**Do not use the factory web installer to update this town. Do not insert a new card into the old firmware first.** That release requires SD for OTA and can create a separate town on a blank card. SD-based users should use the normal signed OTA path instead.

The following optional Windows USB procedure is for experienced users of the original Genesis dual-slot layout. It has been tested on synthetic files only. Try it on a spare board first. It requires Python and esptool 5. Use a trusted matching release and the original board. Use a private folder outside Git and replace COM7 with the correct port. Close serial apps. Leave the card out. **Do not post the backup. It can contain Wi-Fi credentials and device keys.**

1. Copy tools/prepare_flash_upgrade.py, catalog.json and Genesis-v0.11.2-factory.bin from the trusted project and release to the private folder. Save the town first. If FLASH FAIL persists, the backup will only capture data already on flash.
2. In PowerShell, read the entire flash. Choose a fresh backup filename for every board. Keep a second copy of the backup.

```powershell
py -m pip install "esptool>=5,<6"
py -m esptool --chip esp32 --port COM7 read-flash 0x0 0x400000 backup.bin
py prepare_flash_upgrade.py backup.bin Genesis-v0.11.2-factory.bin catalog.json
```

3. Stop if any check fails. The helper only prepares a file. It compares partition layouts, checks Genesis identifiers and validates the image against the supplied catalog. The catalog does not authenticate an untrusted download. Proceed only after a successful check, with the same board connected and a protected backup. The following writes the boot selection and application slot 0 starting at 0xE000, leaving the internal NVS partition at 0x9000–0xDFFF untouched. Never use offset zero, erase-all, or the factory file here. Do not interrupt power.

```powershell
py -m esptool --chip esp32 --port COM7 write-flash 0xE000 Genesis-at-0xE000.bin
```

4. Verify the version, ID and FLASH OK before following the SD steps above. If the town or ID is unexpected, stop and retain your backup.

Espressif command reference https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html
