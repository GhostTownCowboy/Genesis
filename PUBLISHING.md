# Genesis · One run for Classic and Wide

This patch updates the web service and release tooling. It leaves the firmware at v0.11.3 and v0.11.3-wide.1. Keep the existing OTA key and Docker volume.

## Install this patch

Extract the overlay into the existing v0.11.3 checkout with the AdSense patch, including .github/workflows. Commit and push main with GitHub Desktop. Ordinary pushes build and test without publishing. No firmware releases are needed for these web changes.

On Ubuntu, keep your existing .env, Cloudflare and HAProxy settings.

    cd /opt/stacks/genesis
    git pull --ff-only
    docker compose up -d --build observatory
    curl -sSIL http://idchq.com/ | grep -iE '^HTTP|^location:'
    curl -fsSL https://idchq.com/ads.txt

The homepage check should show 301 then 200. GET and HEAD use the same routes. Both domains serve the account meta tag when the publisher ID is set. GENESIS_PUBLIC_URL remains the single canonical origin for both hosts, the sitemap and sharing cards. Leave ADSENSE_ENABLED=false during review.

## Publish a future firmware update

1. As part of the firmware build, bump VERSION and BUILD in release.py. Keep the version in package_image.py, package_wide.py, observatory/factory.py, both build workflow artifact names and any pinned tests in sync. Update the previous Wide fallback as needed. Never reuse a published tag for changed binaries.
2. Keep RELEASE.txt headings Title, Description and Maintainer steps. Keep WIDE.md headings Suggested title, Suggested release description and First test. Include the appropriate version tag in each title. The workflow reads these sections for GitHub automatically.
3. Push main and deploy the corresponding Observatory changes before publishing. Check the existing GENESIS_SIGNING_KEY Actions secret is available. Never put the key in the repository.
4. In GitHub open Actions → Publish Genesis - Classic and Wide → Run workflow. Select main. Leave the checkbox clear for a dry run, or check Publish missing releases to go live. Run once. A separate dry run is optional.
5. Both existing workflows run for the same commit. The new job uses only their Publish artifacts. It validates both installer images, catalog hashes and matching Classic OTA files. Signing and signature verification remain in the Classic build. The publishing job uses GitHub's automatic token with contents write permission. Repository policy must allow release creation.
6. Wide is created as a prerelease with two files. Classic follows as Latest with four files. Check both tags on the Releases page. The installer can cache successful downloads for five minutes.

## Recovery

The two releases are separate GitHub operations. Already published versions with the expected channel are skipped, never replaced or repaired. A failed run can be repeated on the same main commit if a release is missing. If a draft or a tag without a release remains, inspect it and its attached files before resolving it manually. The workflow stops on those conflicts, a newer release on the same channel, missing signed assets or a changed main tip. A dry run makes no release changes and does not prove write access. The old manual download instructions remain available as a fallback.
