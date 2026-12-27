# Genesis Observatory · The Trophy Room

Deploy this server before the v0.9.0 device release. It accepts old reports and adds 17 achievements to the original 233. The denominator changes to 250. Existing credits remain. Allow authenticated POST to /api/archive through the same proxy as /api/report. Keep registration open when starting a new town so its new ID can register.

## Deployment

Keep the existing Compose project, database volume and .env. Before deploying, back up the SQLite database on the Docker host from /opt/stacks/genesis. This produces a consistent snapshot even while the server accepts reports.

    cd /opt/stacks/genesis
    docker compose exec -T observatory python -c 'import os,sqlite3; src=sqlite3.connect(os.getenv("GENESIS_DB","/data/worlds.sqlite")); dst=sqlite3.connect("/data/before-v090.sqlite"); src.backup(dst); print(dst.execute("PRAGMA quick_check").fetchone())'
    git pull --ff-only
    docker compose up -d --build observatory
    docker compose logs --tail=20 observatory

Check /achievements, /api/achievements/509EE113 and the existing /stats.json over HTTPS. The new routes need the same GET access as the dashboard. Only upgraded firmware sends Keeper data. Older servers may reject those reports. No new environment variables are required.

## Recording rules

A persistent achievements table stores the world ID, badge key, observation time and simulation tick. The unique key prevents duplicates. The initial import uses each world's most recent retained report. Older milestones are credited when current evidence supports them. Exact unlock dates and missed events cannot be reconstructed. Records persist through lower inventories, hero changes and restarts. A new world ID starts its own collection.

The server accepts the existing payload. Sightings depend on which event reached the server. Received stories and gifts credit the receiving world. A contact is mutual only when both peer lists name each other. All quantities are device-reported. The collection, world and keeper names are public. Achievement counts live in the top-level earned map in /stats.json. Detailed per-world data is fetched on demand.

## Checks

    python -m unittest
    node checks/dashboard.js
    node checks/installer.js

In a browser, select a world, open Encounters, then follow a visitor. Verify the two learning rows from both perspectives. Open Achievements, switch worlds, search for turnip and try Earned and Locked. Restart the service and confirm previously observed milestones remain recorded.
