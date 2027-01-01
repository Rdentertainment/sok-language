# SOK Documentation Site

The official documentation is maintained in two separate source editions:

- English: `en/`
- Basa Sunda: `su/`

The site is built as two independent Material for MkDocs projects so each edition has its own navigation and language metadata. The root landing page introduces the SOK project, explains its current implementation status, provides a first code example and installation path, and links to the two documentation editions.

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

## Continuous integration and deployment

The Documentation Site workflow builds both editions in strict mode and verifies the generated language outputs. The separate Deploy Documentation Site workflow uploads the Pages artifact and deploys it through GitHub Actions.

The latest recorded deployment on 23 December 2026 was successful:

- Workflow run: [51210217811](https://github.com/Rdentertainment/sok-language/actions/runs/51210217811)
- Build job: successful
- GitHub Pages configuration: successful
- Deploy site step: successful

This confirms that the repository's Pages deployment workflow completed. It does not, by itself, prove that the public URL is reachable from every network. The public URL still requires an independent HTTP check.

## Public project-site URL

Expected URL:

`https://rdentertainment.github.io/sok-language/`

If the URL is unavailable, check **Repository Settings → Pages** and the latest **Deploy Documentation Site** workflow run before changing deployment configuration. Do not create a second hosting setup or duplicate the existing workflow without evidence that the current deployment is broken.
