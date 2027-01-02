# Genesis v0.11.3 · Beyond Westmere

For a flash-only board, read [FLASH-TO-SD.md](FLASH-TO-SD.md) first. The OTA steps below require an SD town.

## Publish and deploy

1. Back up each board. Hold BOOT for two seconds, release and check SD OK, then power off and copy the entire card. Record the world ID and day. Leave the original card in its board during OTA. No reset is required.
2. Merge the archive contents at the repository root, including .github and .dockerignore. Retain the existing .env. Commit and push in GitHub Desktop. Use the summary in RELEASE.txt.
3. Rebuild the Observatory before publishing firmware. It accepts previous reports. New worlds send the optional naming edition. Deploy the server first. The gallery update is independent of the firmware. The original database volume, GA4 and Amazon settings stay in place.

    cd /opt/stacks/genesis
    docker compose exec -T observatory python -c 'import os,sqlite3; src=sqlite3.connect(os.getenv("GENESIS_DB","/data/worlds.sqlite")); dst=sqlite3.connect("/data/before-0113.sqlite"); src.backup(dst); print(dst.execute("PRAGMA quick_check").fetchone())'
    git pull --ff-only
    docker compose up -d --build observatory
    docker compose logs --tail=20 observatory

4. Check /stats.json, /museum, /guide, /genesis-card.png, /robots.txt and /sitemap.xml through your public hostname. No new port or .env entry is required for observatory.idchq.com. Other operators should set GENESIS_PUBLIC_URL to their own HTTPS origin without a path. Ensure Cloudflare and HAProxy allow the new public routes. Purge cached HTML if necessary. The firmware installation page remains free of Analytics.
5. After the Actions build passes, use Genesis-v0.11.3-Publish from that commit. Extract the ZIP. Create a stable GitHub release tagged v0.11.3 using RELEASE.txt. Attach genesis.meta, genesis-ota.bin, catalog.json and Genesis-v0.11.3-factory.bin individually. Keep the same signing key. Do not publish the source ZIP as a flash image.
6. Use System → Updates → Check → Install on Greywater first. Check the world ID, simulation date, SD, clock, network, free heap and Observatory report. Let two checkpoints pass and power cycle. Repeat on Oakhollow. The public release makes the update available to other keepers too. For a private trial use a spare board before publishing.

## Clock

System → Clock starts at Off, UTC. Tap each control to cycle. Save applies settings and returns to the map. Idle options are 30 seconds, 2 minutes and 5 minutes on the map. Tap the overlay for an unobstructed view for at least 15 seconds. A lower tab still opens directly. The clock needs Wi-Fi for initial NTP synchronization after a cold start, then keeps time while powered. It is independent of speed and pause. Seasonal rules are built into the applicable regional presets. Brightness levels are PWM duty targets for 10 PM to 7 AM local time while the overlay is visible. Test actual brightness on both boards.

## Museum

Each civilization keeps six records. New finds occur on monthly reviews starting after 180 days, at least twelve simulated years apart. A visiting traveler can also leave the brass key early. A clue appears eight years later. Solving takes 24 to 39 years and an available adult aged at least 16 born after the find. Outcomes are lore only. No internet or second CYD is needed.

The last six pre-upgrade Keeper entries are checked for a brass key. An old entry lacks a finder ID and is marked accordingly. Events outside that window cannot be reconstructed. A fresh museum is normal. The Observatory reflects the latest report, so allow about 15 minutes. Same-name towns have distinct world IDs. Existing population caps are unchanged.

GEN09A.SAV and GEN09B.SAV still alternate, and compact flash retains its existing slot names. The loader accepts the old 64-byte extension and verifies it before conversion. New snapshots have a 160-byte extension. Firmware prior to v0.10.0 will not read these extended slots. Never downgrade in place. Preserve both the original backup and any newer saves.

## Search Console

1. Sign in at https://search.google.com/search-console/ and select Add property.
2. Choose URL prefix and enter https://observatory.idchq.com/ exactly. If you already own the parent Domain property you can use it instead.
3. For DNS verification, choose the domain name provider option. Copy the TXT value Google supplies into Cloudflare DNS for idchq.com. Use the exact host that Google requests. For the subdomain this is typically observatory. Keep existing records and leave the verification record in place. Click Verify after propagation.
4. In Sitemaps, submit https://observatory.idchq.com/sitemap.xml (enter sitemap.xml if the prefix is already displayed).
5. Inspect the home page and /museum in URL Inspection. Test the live URL and request indexing if appropriate. Submission does not guarantee indexing or rankings.

Public metadata covers six canonical pages. Per-world links use their parent canonical page. No private installation page, device credential, individual world URL or telemetry endpoint is listed in the sitemap.
