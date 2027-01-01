# Cloudflare Pages Deployment

The SOK project site is being prepared for Cloudflare Pages.

## Cloudflare project

- Project: `sok`
- Production branch: `main`
- Build output: `site/`
- Build command: `sh scripts/build-docs-site.sh`
- Current Cloudflare-assigned URL: `https://sok-1c9.pages.dev`

Cloudflare did not assign the requested `sok.pages.dev` hostname when the project was created. The project was assigned the unique subdomain above instead. Do not advertise `sok.pages.dev` as active unless Cloudflare later makes it available.

## GitHub Actions secrets

The deployment workflow requires these repository Actions secrets:

- `CLOUDFLARE_API_TOKEN`: an API token with Cloudflare Pages write/edit permission for the account.
- `CLOUDFLARE_ACCOUNT_ID`: the Cloudflare account ID that owns the Pages project.

Do not put either value in repository files, workflow YAML, commits, or public issues.

Add them in **GitHub → repository Settings → Secrets and variables → Actions → New repository secret**. Then run **Actions → Deploy SOK to Cloudflare Pages → Run workflow** on `main`.

## Migration safety

The existing GitHub Pages deployment is intentionally left unchanged until a Cloudflare deployment succeeds and the Cloudflare URL is verified. After that, a separate reviewed change can disable the GitHub Pages deploy job. This avoids taking the current site offline during migration.

## Local build

```sh
python -m pip install -r requirements-docs.txt
sh scripts/build-docs-site.sh
```

The build generates the root landing page plus independent English (`/en/`) and Basa Sunda (`/su/`) documentation editions.
