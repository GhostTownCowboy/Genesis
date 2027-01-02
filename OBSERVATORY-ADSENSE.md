# Genesis Observatory · Optional Google AdSense

This overlay is for Genesis v0.11.3 including Wide. It changes only the web service. No GitHub Release, OTA, database reset or signing key is needed for this patch. Existing firmware workflows may run on a push. You can ignore their artifacts for a web-only change.

## 1. Deploy in verification mode

Extract the ZIP into the existing Genesis checkout. Include .dockerignore and .env.example. Review the changes in GitHub Desktop, commit and push main. Keep your real .env on Ubuntu and out of Git.

On the Docker host run

    cd /opt/stacks/genesis
    git pull --ff-only
    nano .env

Append these settings once, keeping your existing values for everything else. Replace the Xs with the 16 digits from your AdSense publisher code. If Google shows pub- followed by digits, add ca- at the front. An Analytics ID beginning with G- is a separate setting.

    ADSENSE_PUBLISHER_ID=ca-pub-XXXXXXXXXXXXXXXX
    ADSENSE_ENABLED=false
    ADSENSE_SLOT_LEADERBOARD=
    ADSENSE_SLOT_GUIDE=
    ADSENSE_SLOT_SCREENSHOTS=

Save with Ctrl+O, Enter, Ctrl+X. Run

    docker compose up -d --build observatory
    curl -fsS http://localhost:8097/ads.txt
    curl -fsS https://observatory.idchq.com/ads.txt
    curl -fsS https://observatory.idchq.com/ | grep google-adsense-account

The two seller lines should match. The homepage should show the account meta tag. If local works and public fails, check Cloudflare caching, bot challenges and HAProxy routing. Leave the public verification resources accessible without login. A missing or invalid publisher ID disables verification and returns 404 for /ads.txt.

## 2. Connect the site

Open https://www.google.com/adsense/ and choose Sites. Follow Google's instructions for idchq.com. The Observatory container serves only observatory.idchq.com. It cannot publish files at idchq.com.

For a root-domain ads.txt check, add the exact Google seller line from the curl output to https://idchq.com/ads.txt on the root site's host. Preserve existing entries. To delegate the subdomain file you can also add a separate line there

    subdomain=observatory.idchq.com

Confirm with curl -fsS https://idchq.com/ads.txt. If verifying the apex by meta tag, put the supplied tag in the apex homepage head too. Use the verification method offered for the actual site in AdSense, then Verify and Request review. Approval and ad availability are Google's decisions.

Keep Auto ads off for this site to avoid automatic placements, overlays and interstitials. Check any inherited domain settings. Before enabling ad delivery, update your public privacy policy for Google advertising, cookies, identifiers and user choices. Configure applicable consent messages under Privacy & messaging. The local opt-in is an extra gate. It is not a Google-certified consent management platform. Configure a certified CMP for personalized ads in the EEA, UK and Switzerland and confirm the consent flow works for your audience before enabling ads.

## 3. Turn on individual placements

In AdSense go to Ads → By ad unit → Display ads. Choose responsive sizing. Create a separate unit for each wanted placement. Copy only the numeric data-ad-slot value for each unit into the matching .env setting. Leave unwanted slots blank. No HTML snippets are needed.

- LEADERBOARD goes below the table, outside the periodic refresh.
- GUIDE and SCREENSHOTS go above their footers.
- The installer, achievements, museum and device APIs have no ad placements.

Set ADSENSE_ENABLED=true and save. Apply changes in the stack directory with

    docker compose up -d observatory

A plain restart keeps the old environment. Check the public site in a fresh browser session. The inline choice appears near each enabled placement. Google ad code loads only after Allow ads. Analytics consent is separate. No thanks is remembered locally when browser storage works. Reopen Advertising preferences to change your choice. Do not click your own ads. Empty slots can occur during review or when no ad is available.

To pause all placements, set ADSENSE_ENABLED=false and rerun docker compose up -d observatory. Keep the publisher ID for verification. Clearing the ID also removes the local seller file and homepage tag. Manage the apex ads.txt separately.

## Google documentation

- https://support.google.com/adsense/answer/7584263
- https://support.google.com/adsense/answer/9785052
- https://support.google.com/adsense/answer/9274025
- https://support.google.com/adsense/answer/13554116
