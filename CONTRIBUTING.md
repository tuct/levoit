[← Back to the project README](./README.md)

# Contributing

Contributions are welcome: a new device, a fix, a firmware dump, or a
correction to the docs. This page covers the **GitHub side**: issues, pull
requests and CI. For the hardware work, refer to
[Adding a new device](./docs/adding-a-new-device.md).

## Issues

Open an issue for these items:

- **A device that is not supported yet.** Include the model number, photos of
  the PCB, and all chip markings. Refer to
  [Adding a new device](./docs/adding-a-new-device.md) for the data that helps
  most.
- **A supported device that operates incorrectly.** Include these items:
  - The model.
  - The component version (the `esp_version` entity, or `get_version()` in the
    component).
  - The MCU firmware version (`mcu_version`).
  - A log with `logger: level: DEBUG`.

  `VERBOSE` also logs raw UART frames. Usually, these frames are the data we
  need.
- **A newer MCU firmware** on a device that already works. A UART dump is the
  most useful item to attach.

Attach dumps as files, not pasted inline. Dumps are long, and the raw bytes are
important.

## Pull requests

- **Branch from `main`** and open the PR against `main`.
- **One concern per PR** where you can. A device folder, a component fix and a
  docs restructure are three PRs, not one. We review and revert each of them
  independently.
- **Branch names** follow `type/short-description`, for example
  `fix/core200s-filter-life`, `feat/levoit-superior-6000s`,
  `docs/split-readme`.
- **Commit messages** use the [Conventional Commits](https://www.conventionalcommits.org/)
  prefixes that are already in the history: `feat(levoit):`, `fix(philips):`,
  `docs(...)`, `test(...)`, `chore(...)`. In the body, explain *why*, not only
  what. The diff already shows what.

### What a good PR includes

| Change | Also include |
|--------|--------------|
| New device | `devices/<model>/` with example YAML, wiring notes and a README; the UART dumps you decoded it from; a row in the README table |
| Component behaviour | The model(s) it affects, and how you verified it: on hardware, or with a compile test |
| Protocol decode | The capture that the decode comes from, committed under the device's folder |
| Anything user-visible | A change log fragment, `changelog.d/<pr>-<slug>.md`. For a component change, also one under `components/levoit/changelog.d/`. Refer to [Change log](#change-log) |

Say clearly what you **did** and **did not** verify. "Compiles, not tested on
hardware" is a good PR. A PR that silently implies more is not.

## Change log

There are two logs. Both come from small files, so open PRs never conflict on
them:

| Log | Fragment goes in | For |
|-----|------------------|-----|
| [CHANGELOG.md](./CHANGELOG.md), the project log | `changelog.d/<pr>-<slug>.md` | Every user-visible change: devices, configs, docs, component |
| [Component change log](./components/levoit/README.md#change-log) | `components/levoit/changelog.d/<pr>-<slug>.md` | Changes in what the component does; released with a version bump |

The first line of a fragment has three parts:

- Where the change lands: `[project]`, `[levoit]`, or a model family such as
  `[levoit-core]`, `[lv600s]`, `[philips]`.
- What it is: `[new]`, `[enhancement]`, `[fix]`.
- Its area.

The rest says in one sentence, two at most, what changed. At release, the
script puts the entry under one heading for each scope. Fragments with the same
kind and area become one bullet with the PR links inline. Thus the log reads by
change, not by PR. Refer to [`changelog.d/README.md`](./changelog.d/README.md)
for the format and an example.

Do not edit the *Unreleased* section of CHANGELOG.md. Do not add an
*Unreleased* heading to the component README. If you do, the `Change log`
workflow fails the PR with a pointer to this page. The workflow also shows
the assembled sections in its job summary. `python tools/changelog.py preview`
does the same locally.

To release (maintainer):

1. If there are component fragments, bump `components/levoit/VERSION`.
2. Run `python tools/changelog.py release`.
3. Write the lead paragraph where the script left a `release lead` comment.
4. Commit.

The script dates the new entry, appends the PR links, and deletes the
fragments.

## CI

[`.github/workflows/compile-tests.yml`](.github/workflows/compile-tests.yml)
runs on every PR that touches `components/`. It builds these configs from
[`components/levoit/tests`](./components/levoit/tests) and
[`components/philips/tests`](./components/philips/tests). The Ethernet config
exists for levoit only.

| Config | Covers |
|--------|--------|
| `test-all-entities.yaml` | Every entity type on every platform |
| `test-fan-only.yaml` | Only a fan configured. Finds unguarded platform includes |
| `test-foreign-platforms.yaml` | Other components supply the platforms. Finds guards on the generic `USE_*` macros |
| `test-ethernet.yaml` | Ethernet instead of Wi-Fi. Finds code that depends on the `wifi` component (levoit only) |

Run them locally before you push. They need no `secrets.yaml`. For each
platform, one script builds every `components/<component>/tests/test-*.yaml`.
The script prints a PASS/FAIL summary (exit code = number of failures). The
scripts find a new test config automatically. In the workflow, a config that
exists for only one component goes in the matrix `include`, one time for each
ESPHome version. Refer to the comment in the workflow.

| | Newest / your installed ESPHome | Minimum supported ESPHome |
|---|---|---|
| macOS / Linux | `components/run-compile-tests.sh` | `components/run-compile-tests.sh min` |
| Windows (PowerShell) | `.\components\run-compile-tests.ps1` | `.\components\run-compile-tests.ps1 min` |

- `min` reads the pinned version from the workflow. It installs that version
  one time into `.venv-esphome-<version>/` at the repo root (git-ignored). It
  does not change your normal ESPHome install. Any other version works the same
  way, for example `2026.10.0`.
- Limit to one component: `run-compile-tests.sh min levoit` /
  `run-compile-tests.ps1 min -Component levoit`.
- Full build logs go to `components/<component>/tests/.esphome/<config>.log`.
- When the ESPHome version is different from the last run, the scripts first
  delete the generated `components/<component>/tests/.esphome/build`. Files
  from another version break the link, and `esphome clean` does not remove
  them. For example, from 2026.11 back to 2026.5.3 you receive `undefined reference to
  __wrap___cxa_atexit`.
- Windows: use PowerShell, not Git Bash. Under MSYS, the ESP-IDF build does not
  run, but ESPHome still reports success. If Windows blocks the scripts, use
  `powershell -ExecutionPolicy Bypass -File components\run-compile-tests.ps1 min`.

A single config by hand:

```bash
cd components/levoit/tests
esphome compile test-all-entities.yaml
```

### ESPHome versions

CI builds every config two times:

- With the **newest** ESPHome. This version is not pinned, so a new ESPHome
  release can turn the checks red without a change in this repo.
- With the **minimum** given in the component READMEs: currently **2026.6.0**,
  the `esphome` matrix in the workflow. Raise both together.

To build with the minimum version locally, use the `min` argument of the
scripts above.

If an API changed between the two versions, keep both working with a version
check, instead of a higher minimum:

```cpp
#include "esphome/core/version.h"
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
  // new API
#else
  // old API
#endif
```

**If you add an entity type**, add it to `test-all-entities.yaml` in the same
PR, or CI will not cover it.

CI does *not* build the device configs under `devices/`, because they need a
`secrets.yaml`. Build those locally with `devices/build-all-dev.ps1`.

Users paste the **builder files** (`devices/*/*-builder*.yaml`) into the
ESPHome Device Builder. A script generates these files. After you change a
device yaml or its `common.yaml`, run `devices/make-builder-yaml.ps1` and
commit the result.

The `Builder files` workflow fails when a builder file is out of date. It also
compiles the builder files against the components of the PR, with dummy
secrets:

- A PR that only touches `devices/<x>/` builds `<x>`'s builder files.
- A PR that touches `components/` or `.github/` builds all of them, in jobs of
  up to five files (`.github/scripts/builder_ci_matrix.py`).
- Pushes to `main` build all.

A key such as `logger:` must be set in only one of the device yaml and
`common.yaml`. ESPHome merges packages, but a single inlined file cannot.

Builder files pull the component from the `stable` branch (the latest
release), but CI builds them against the PR. Thus a device yaml or
`common.yaml` may use a new component option only after that option is in a
release. Until then, keep it in the `_dev` configs.

## Versioning

The repo has one version, for both components, in one place:
[`components/levoit/VERSION`](./components/levoit/VERSION). The build compiles
it in (`LEVOIT_VERSION`, `PHILIPS_VERSION`), together with the git commit of
the build. The `esp_version` sensors report it (`1.7.0+3fa21c4 esphome`;
refer to [`version_info.py`](./components/levoit/version_info.py)). It must
match the newest released entry (`#### ESP Version: X.Y.Z - date`) in the
[change log](./components/levoit/README.md#change-log). Bump both in the same
PR, or neither. A changelog entry for a version that the binary does not report
is worse than no entry. The `Version check` workflow enforces this on every PR
that touches the component. It also checks that a release tag matches the file.

`python tools/changelog.py release` writes both entries from the fragments
(refer to [Change log](#change-log)). It does not bump VERSION, so do that
first.

When you publish a release on GitHub (tag `X.Y.Z`, notes written by hand), the
`Release` workflow runs. It moves the `stable` branch forward to that tag.
Configs that pull the components with `ref: stable` receive releases only.
`main` receives every merge.

## Secrets

`secrets.yaml` is gitignored everywhere and must stay that way. Never commit
credentials. Also make sure that photos and captures do not contain them.
Phone photos usually include GPS EXIF, and device labels can show MAC
addresses.

CI fails on an image with GPS data. `python tools/photo_gps.py check` runs the
same check. `python tools/photo_gps.py strip <file>` removes the EXIF from a
JPEG without recompressing it. Strip before the first commit, because a later
strip leaves the location in the git history.

## AI assistants

[AGENTS.md](./AGENTS.md) is the short version of this page for coding
assistants. Codex, Copilot, Claude Code and Cursor read it.
[`.github/PULL_REQUEST_TEMPLATE.md`](./.github/PULL_REQUEST_TEMPLATE.md) asks
for the same things. If an assistant wrote part of your PR, that is fine. Say
so, and make sure that the PR description claims only what *you* verified. An
assistant cannot run the firmware on a purifier. A description that says
"tested" for a change that only compiled costs the reviewer more than the
change saved.

## Reviews

PRs receive an automated review. The review is worth reading, because it has
found real bugs here.
Push a fix or explain why the finding is wrong. Either is fine, but do not
merge over an unanswered finding.
