# The documentation site

[tuct.github.io/levoit](https://tuct.github.io/levoit/), built with
[Starlight](https://starlight.astro.build/) from the markdown in this repo:
the README, `docs/`, `devices/` and `components/`. Write the pages where they
are; nothing here needs a change for a new page, apart from the menu.

- `prepare.py` copies the pages and the images they use into the Starlight
  project, rewrites their links to the site's URLs, and writes the menu
  (`sidebar.json`) and the home page (from the README's device tables).
  A new device goes in its lists at the top.
- Plans, drafts and checklists (`PLANS` in `prepare.py`: the firmware update
  and humidifier plans, the shared core, the esphome-devices drafts) stay on
  GitHub; a link to one opens it there.
- The home page's Home Assistant projects and Ko-fi link are at the top of
  `prepare.py` too.
- `astro.config.mjs` and `src/styles/custom.css`: the site's settings and look.
- `.github/workflows/pages.yml` builds it for every pull request that touches
  the docs, and publishes it from `main`.

To see it locally (Python 3 and Node 22):

```sh
python site/prepare.py
cd site && npm ci && npm run dev
```
