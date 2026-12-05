# Website deployment

The public website lives in `website/` and is designed for GitHub Pages at:

**https://royraw.github.io/milkycat/**

All page assets use relative paths (`styles.css`, `assets/...`), so the site
works under the project path `/milkycat/` without a build step.

## GitHub Pages setup

The workflow is `.github/workflows/pages.yml`.

1. The repository must be the planned public `ROYRAW/milkycat` repository.
2. In **Settings → Pages**, set **Source** to **GitHub Actions**.
3. Publish the workflow on the default branch (`main`).
4. The workflow uploads only `website/` and deploys it with the official
   GitHub Pages actions.

No deployment is triggered by preparing these files. The workflow runs only
after the public repository exists and the workflow is pushed to `main` (or
manually started with `workflow_dispatch`).

## Files

- `website/index.html` — page content and SEO/Open Graph metadata
- `website/styles.css` — Catppuccin Mocha design
- `website/script.js` — navigation toggle and footer year only
- `website/.nojekyll` — bypass Jekyll processing
- `website/robots.txt` — crawl policy and sitemap URL
- `website/sitemap.xml` — canonical site URL

## Launch checklist

Update these only when the public beta is actually available:

- Replace the download “not yet available” status with the live GitHub
  Release URL.
- Replace the planned Homebrew tap wording with the live tap command.
- Update the Homebrew cask after the release DMG checksum is final.
- Confirm the public source repository and website URL in the footer/links.
- Recheck Open Graph image and canonical URL after the final deployment.
- Keep the ad-hoc signing/not-notarized disclosure.

Do not disable Gatekeeper globally. The site should continue to point users to
the normal macOS confirmation flow.
