# SOK Documentation Site

The official documentation is maintained in two separate source editions:

- English: `en/`
- Basa Sunda: `su/`

The site is built as two independent Material for MkDocs projects so each edition has its own navigation and language metadata. The root landing page only presents the language choices.

## Build locally

Use Python 3.10 or newer:

```sh
python -m pip install -r requirements-docs.txt
sh scripts/build-docs-site.sh
```

The generated site is written to `site/`:

- `site/index.html`
- `site/en/`
- `site/su/`

## Continuous integration

The Documentation Site workflow builds both editions in strict mode on pull requests and pushes affecting documentation sources. It uploads a preview artifact; this is a build verification, not a public deployment.

## GitHub Pages activation

The repository currently has GitHub Pages disabled. A repository administrator must open **Settings → Pages** and select **GitHub Actions** as the publishing source. After that, open **Actions → Deploy Documentation Site → Run workflow** to publish the latest bilingual build. Until that deployment succeeds and the public URL is verified, do not describe the site as live.

Expected project-site URL after Pages is enabled:

`https://rdentertainment.github.io/sok-language/`
