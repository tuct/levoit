# The documentation site

[tuct.github.io/levoit](https://tuct.github.io/levoit/). It is built with
[Starlight](https://starlight.astro.build/) from the markdown in this repo:
the README, `docs/`, `devices/` and `components/`. Write the pages where they
are. For a new page, only the menu here needs a change.

- `prepare.py` does these tasks:
  - It copies the pages and their images into the Starlight project.
  - It changes their links to the site's URLs.
  - It writes the menu (`sidebar.json`) and the home page (from the README's
    device tables).

  A new device goes in its lists at the top.
- Plans, drafts and checklists stay on GitHub. A link to one opens it there.
  These are `PLANS` in `prepare.py`: the firmware update and humidifier plans,
  the shared core, the esphome-devices drafts.
- The Home Assistant projects and the Ko-fi link of the home page are also at
  the top of `prepare.py`.
- `astro.config.mjs` and `src/styles/custom.css`: the site's settings and look.
- `.github/workflows/pages.yml` builds the site for every pull request that
  touches the docs. It publishes the site from `main`.

To view the site locally (Python 3 and Node 22):

```sh
python site/prepare.py
cd site && npm ci && npm run dev
```
