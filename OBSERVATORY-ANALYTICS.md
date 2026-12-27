# Genesis Observatory · Support and analytics

Apply these files over Genesis v0.9.0, keeping the existing .env, database volume, and firmware. Commit the two dotfiles as well. Never commit .env. The homepage links to https://ko-fi.com/ghosttowncowboy without requiring Analytics.

## Optional GA4

At https://analytics.google.com create a property for Genesis Observatory, then add a Web data stream for https://observatory.idchq.com. Turn off Enhanced measurement to avoid extra automatic events such as URL history changes that may include a world ID. Copy the G- measurement ID. There is no additional script to paste.

On the Docker host run

    cd /opt/stacks/genesis
    git pull --ff-only
    nano .env

Append GA4_MEASUREMENT_ID=G-XXXXXXXXXX using your real ID. Keep the Amazon link and all other settings intact. Save with Ctrl+O, Enter and Ctrl+X. Then run

    docker compose up -d --build observatory
    docker compose exec observatory printenv GA4_MEASUREMENT_ID

Open the site, accept analytics, then open the field guide. Check Reports → Realtime. Google may take 30 minutes to begin collecting data. Ad blockers and extra proxy content security policies may prevent collection. Clear the variable and run docker compose up -d observatory to disable. Restart alone does not replace the environment.

## Measurement scope

Only the Docker-served dashboard, gallery, guide and achievement pages offer analytics. The tag waits for consent. Analytics preferences lets visitors decline or change their choice. Consent is stored locally in the browser. The tag is configured to use the page path without query or fragment, the referring origin, and no advertising features. Review your site's privacy notice before enabling. Google may receive standard browser, network and cookie data for consenting visitors.

The custom events install_click and kofi_click measure link clicks, not completed flashes or contributions. The installer, device reports and APIs have no Analytics script. No firmware release, database reset or extra port is needed.
