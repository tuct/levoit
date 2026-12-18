[← Back to the project README](../README.md)

# Firmware updates from Home Assistant — plan

> **Status: plan.** Phases 1–3 are merged
> ([#98](https://github.com/tuct/levoit/pull/98),
> [#100](https://github.com/tuct/levoit/pull/100),
> [#101](https://github.com/tuct/levoit/pull/101)). The other phases are not
> implemented yet. This page describes the target design and the build order.
> Before you start work on a part of it, comment in an issue.

Today, every user builds their own firmware from a device YAML. The YAML pulls
the component with `ref: main`
([`devices/packages/source_git.yaml`](../devices/packages/source_git.yaml)).
To learn of new releases, users watch this repo.

The goal is a Home Assistant integration that the user installs from the
**Marketplace** (HACS, built into Home Assistant from version 2026.11). The
integration **lists every device that runs the `levoit` or `philips`
component**, with its type, name, ESPHome version and component version. It
connects each device to **its config in the ESPHome Device Builder**. It makes
the move to a **new component or ESPHome version** one step: recompile, then
upload. This works the same way for every device:

| Hardware | Config | Built by |
|----------|--------|----------|
| The device's **original ESP** (Core 200S/300S/400S/600S, Everest Air, Sprout, Superior 6000S, Vital 100S/200S, Eleva 300X, Philips 600/900 …) | **Ready-made** from this repo: board, pins, model and entities filled in; the user only adds a **name** and **Wi-Fi credentials** | The user's ESPHome Device Builder |
| An **additional ESP** (XIAO C3/S3/C6, Ethernet boards, own wiring and pins) | The user's own config | The user's ESPHome Device Builder |

The original ESP is not a separate track. Its config is an ordinary user config,
with everything filled in except the name and the Wi-Fi.

## Goals

* Home Assistant lists every device that runs `levoit` or `philips`, on an
  original or an additional ESP. For each device, it shows the type, name,
  ESPHome version and component version. It also shows the Device Builder
  config that the device firmware comes from
* From Home Assistant, connect and manage that config in the Device Builder.
  Later, also create a config from Home Assistant
* **New component or ESPHome version → recompile every device, then upload**,
  per device or all at the same time
* **"Update available"** with release notes in Home Assistant when this repo
  publishes a newer component version
* To set up an original ESP, the user selects the model and enters a name and
  Wi-Fi credentials. No YAML editing is necessary
* Later: **upload a `.bin`** to a device, at the user's own risk (for example a
  stock app image)
* A **channel** per device: `stable` (tagged releases) or `main` (every merge)
* **One firmware version number**: the release tag of this repo, for both
  components and the `ESP Version` sensor. The integration has its own
  releases in its own repo. It reads the releases of this repo
* Later: flash a **stock** device without opening it. DNS (the Dnsmasq add-on,
  which the integration sets up) sends the VeSync OTA to the user's ESPHome
  build
* A way **back to the original VeSync firmware**

## Non-goals

* **No prebuilt firmware images** and no `http_request` updates from GitHub
  Pages. The user's Device Builder builds every device from its config. This
  makes sure that a device never runs a build that its config does not describe
* No custom update protocol on the device. The integration works through
  Home Assistant, the Device Builder and ESPHome's own OTA
* Not a replacement for the Device Builder: the user continues to edit configs
  in the Device Builder

## Building blocks already in ESPHome

Checked against ESPHome 2026.11 and the minimum 2026.5.3 unless marked
*to verify*:

* **Build records.** The Device Builder keeps one build record for each config
  (`.esphome/storage/<config>.yaml.json`), with `name`, `address`,
  `esphome_version` and `loaded_integrations`. The records also list external
  components (a `levoit` test build lists `levoit`). As a result, the records
  show which configs use `levoit` or `philips`, also for devices that are
  offline
* **Device ↔ config.** Home Assistant's ESPHome integration matches its devices
  to Device Builder configs by device name. To install, its firmware update
  entity asks the Device Builder to compile and upload the config.
  **The integration uses the Device Builder API for all work on configs**:
  listing, reading and changing a config, compiling and uploading. It never
  writes into the config folder directly. *To verify:* the endpoints for
  listing, reading and saving a config. Also to verify: can the integration use
  the Device Builder connection that Home Assistant's ESPHome integration
  already has? That connection is internal code and can change between
  releases. If not, the integration needs its own connection (same client
  library, `esphome-dashboard-api`, at Home Assistant's version)
* **Uploading a prebuilt image.** `esphome upload --file <app.bin> --device <ip>`
  (2026.11) sends an app image over native OTA without a config. It refuses
  factory images. `--partition-table` / `--bootloader` send those instead. OTA
  cannot write data partitions (`nvs`, `fac_data`). *To verify:* the same on
  2026.5.3

## Design

### 1. One version, from one place — done (#98, #100)

`components/levoit/VERSION` is the single source of the version. The file is in
the component folder, so it ships with the component wherever
`external_components` pulls it from
([#98](https://github.com/tuct/levoit/pull/98)):

* the component reads it in `__init__.py` and compiles it in as
  `LEVOIT_VERSION`. `get_version()` reports it (`"1.7.0 esphome"`)
* a `Version check` workflow requires it to match the newest released change
  log entry on every PR, and the tag on release tags

Added in #100:

* **The commit.** When the component comes from git, `__init__.py` also
  compiles in the source commit of the build. A build from `main` between
  releases then reports, for example, `1.7.0+3fa21c4`. Without the commit,
  every `main` build after 1.7.0 looks like 1.7.0. Then the integration cannot
  tell that the device is behind
* **`philips` reports the same version.** This is a mono repo with one release
  number. `components/philips/__init__.py` reads `../levoit/VERSION` and
  compiles it in. The file is always there, because `external_components`
  clones the whole repo. `philips` has no version sensor yet. It receives an
  `esp_version` text sensor like `levoit`. The `philips` changes go into the
  same release notes

### 2. Ready-made configs for original ESPs — done (#101)

These configs exist already: the **builder files**. Every device config with a
`packages:` block has a self-contained `*-builder.yaml` adjacent to it (for
example
[`levoit-core300s-builder.yaml`](../devices/levoit-core300s/levoit-core300s-builder.yaml),
`-builder-c3`, `-builder-s3`). The script
[`make-builder-yaml.ps1`](../devices/make-builder-yaml.ps1) generates these
files. A builder file contains the device header (board, pins), the component
from git, and a copy of `common.yaml`. The copy is necessary because relative
`!include` does not work in the Device Builder. The builder files read
`wifi_ssid`, `wifi_password`, `wifi_ap_password`, `api_key` and `ota_password`
from `secrets.yaml`. They read the name from the `device_name` substitution.

Phase 3 made them fit for the integration:

* **Channel** = the `ref:` of the component's git source. The script writes
  `ref: stable` (until phase 3, it wrote `ref: main`). To change the channel,
  the integration rewrites that line
* **Per-device keys** (with *create*, phase 4b). All builder files read the
  same `!secret api_key` and `ota_password`. For a **new** device, the
  integration writes a fresh API encryption key and OTA password into its
  config. This way, devices do not share one key. A device that already runs
  ESPHome **keeps its own** (refer to onboarding in phase 4b)
* **Always in step with the sources.** CI regenerates the builder files. It
  fails if they differ from the committed files. Then it compiles them with
  dummy secrets
* the existing full device YAMLs stay as they are, for local development and as
  the example for additional ESPs

**Templates offered for new configs**: the **original ESP** and the **Seeed
XIAO ESP32-C3** of each device. Other builder files (S3, the Sprout's
hand-made one) stay in the repo, but the integration does not offer them.

Ways to obtain a ready-made config:

* **Paste** a builder file into a new config in the Device Builder, as today.
  This is the method at the start: the integration expects the device's config
  to be in the Device Builder already
* Later, **create** one from the integration. Select the model and original /
  XIAO C3, then enter a name. The Wi-Fi credentials come from the Device
  Builder's `secrets.yaml`, or the user enters them. The integration fetches
  the builder file at the channel's ref. It saves the file through the Device
  Builder API

A builder file is a full copy. Releases bring new **component** code through
`ref:`. Changes to the device config itself (new entities in `common.yaml`, a
pin fix) arrive only with a new copy of the config. The integration can offer
this as *refresh from template*. The refresh keeps the name, keys and channel.

The first flash of a stock device is still over USB, from the Device Builder or
ESPHome Web, until the DNS route (phase 6) exists.

### 3. Release flow — done (#100, #101)

| Trigger | What happens |
|---------|--------------|
| Release `X.Y.Z` published (notes written by hand) | The `Release` workflow checks the tag against `VERSION` and moves the `stable` branch forward to it |
| Merge to `main` | Nothing extra: `main` is the `main` channel |
| Every PR | CI checks the builder files are regenerated and compiles them (on top of the current compile tests) |

No firmware binaries are published.

### 4. Integration "Levoit ESPHome" (Marketplace)

A Home Assistant custom integration that the user installs from the
**Marketplace** (HACS, built into Home Assistant from version 2026.11, on every
install type). No add-on: the heavy work (compiling and uploading) already
occurs in the Device Builder. Home Assistant's own ESPHome integration drives
the Device Builder in the same way.

**Its own repository** (suggested name `tuct/levoit-esphome-ha`), because the
Marketplace rules do not fit this repo
([contributor docs](https://contributors.home-assistant.io/marketplace/)):

* "A repository holds one item of one type", one integration in
  `custom_components/<domain>/`. This repo also holds the ESPHome components,
  device configs and docs
* the Marketplace limits a download to 100 MiB / 50,000 files. This repo
  tracks approximately 315 MiB, mostly photos

Publishing requirements, from those docs:

| What | Requirement |
|------|-------------|
| Layout | `custom_components/levoit_esphome/` with everything it needs; `hacs.json` (`name`, `homeassistant` minimum `2026.11.0`) and `README.md` at the root; public repo |
| `manifest.json` | `domain`, `name`, `version` (= the release tag), `documentation`, `issue_tracker`, `codeowners`; `requirements` only what Home Assistant does not ship |
| Versions | The tag of the latest published **GitHub release**; a tag alone is not enough |
| Icon | `custom_components/levoit_esphome/brand/icon.png` (and a logo) in the repo; no Home Assistant branding |
| CI | `hacs/action` (category `integration`) and `hassfest`, on push, PR and nightly; both must pass |
| Default catalog | Description, topics, issues on, a release, passing actions; then a PR to `hacs/default`. Until it is listed, users add it as a custom repository ("Add from link", needs a one-time GitHub sign-in) |

The integration has **its own releases and version**. The firmware keeps the
one version of this repo. To find if a device is behind, the integration reads
the releases of this repo (and the `stable` / `main` heads).

#### 4a. First version: list, connect, update

The first version uses Home Assistant's own UI (devices, entities, config /
options flows). A custom sidebar panel is phase 4c.

**Devices** — every device running `levoit` or `philips`, linked to its ESPHome
device:

| Shown as | From |
|----------|------|
| Name | Home Assistant device / Device Builder config |
| Type | `model:` in the config (`CORE300S`, `AC0951` …) and the board; original or additional ESP |
| ESPHome version | The firmware running on the device (ESPHome integration) and the Device Builder's current version |
| Component version | The `esp_version` sensor (`1.7.0+3fa21c4`) against the newest release / commit of the device's channel |
| Config | Linked config file, or *no config* (a repair issue) |
| Channel | `stable` / `main`, from the component's `ref:` in the config |

The integration finds these devices through the Device Builder's build records
(`loaded_integrations`, also for devices that are offline). It also finds
Home Assistant devices that have an `esp_version` sensor but no config.

**Configs** (all through the Device Builder API). The integration expects the
device's config to be in the Device Builder already (a pasted builder file or
the user's own). The integration links the two and works with that config.

* **Connect** a device to its existing config (matched by device name, or
  picked by hand in the options flow)
* **Manage**: open in the Device Builder, switch the channel (rewrites the
  `ref:`), refresh from template (refer to phase 2)

**Updates.** A device is behind when a newer component version is available
on its channel. One **update entity** per device shows: installed component
version, latest version of the channel, release notes from the GitHub release.
*Install* asks the Device Builder to compile, then upload. A failed build never
touches the device. A **compile** button per device builds without uploading.
"Update all" means installing several update entities at the same time.
Home Assistant's own ESPHome firmware update entity already offers a newer
ESPHome in the Device Builder.

#### 4b. Later: create a config, onboard a device

* **Create** a config from a template (original or XIAO C3), with fresh keys
* **Onboard** a device whose config is elsewhere, keeping its keys and secrets:

**Onboarding an existing device.** Most devices already run ESPHome with a
config of their own. A move to a builder-file config must keep the values that
the device and Home Assistant already use. If it does not, the first upload
breaks it. A new OTA password makes the device refuse the upload. A new API key
makes Home Assistant lose the device. A new name makes it a new device.

| Kept | Read from |
|------|-----------|
| API encryption key | The device's current config, resolving `!secret` through the Device Builder's `secrets.yaml` (both read through the Device Builder API). No config there: the Home Assistant ESPHome config entry of the device (`noise_psk`); the integration runs inside Home Assistant and reads it only for the device being onboarded, only when the user starts it |
| OTA password | The current config / `secrets.yaml`. Home Assistant does not store it, so without a config the user enters it (or the first install goes over USB) |
| Name (`esphome.name`, `friendly_name`) | The current config, else the Home Assistant device |
| Wi-Fi, fallback AP password, static IP / `use_address` | The current config; Wi-Fi otherwise from `secrets.yaml` or entered |
| Board / ESP variant | The current config or build record, checked against the builder file chosen |

Rules:

* **References stay references.** If the old config reads a value with
  `!secret xyz`, the new config also uses `!secret xyz`. The integration does
  not copy the value in as plain text
* **The old config is kept**: before the new config replaces it, the
  integration renames it to `<name>.yaml.bak` (or saves a copy). This way, the
  user can undo onboarding
* **Preview first**: the user sees the new config and the values that the
  integration carried over. The integration saves or compiles nothing before
  the user confirms
* **Validate before upload**: the integration compiles the new config first.
  If the integration cannot read a value, it stops onboarding with a message.
  It does not guess the value

*To verify:* a device on an Arduino config that moves to the ESP-IDF builder
file over OTA. The partition table differs. ESPHome 2026.11 can send one with
`--partition-table`.

#### 4c. Later: a device page

A custom sidebar panel (JavaScript) with the device table above in one place,
if Home Assistant's own UI is not enough. The panel must continue to work with
each new Home Assistant frontend release.

### 5. Backup and restore page

A page on GitHub Pages, with ESP Web Tools / esptool-js, for the first USB
flash of an original ESP. The user must **back up the stock flash first** and
keep the file locally. Then the user flashes the factory image that they
downloaded from their own Device Builder. To restore, the user opens the same
page with the backup file (refer to phase 7).

### 6. Later: DNS route for stock devices

DNS answers the VeSync firmware host with Home Assistant's address. The device
then receives the user's own ESPHome build (from the Device Builder) in place
of the VeSync firmware. This way, the user can flash a stock device without
opening it.
[nico202/levoit-core300s-ota-wifi-flash](https://github.com/nico202/levoit-core300s-ota-wifi-flash)
uses this approach for the Core 300S.

**How:** no add-on of our own. The integration sets a host entry for
`fw.vesync.com` in Home Assistant's **Dnsmasq** add-on through the Supervisor
API. Home Assistant's Z-Wave JS integration manages its add-on in the same
way. Afterwards, the integration removes the host entry again. Conditions:

* the purifier takes its DNS server from the router (DHCP). For this reason,
  the router must hand out Home Assistant's address as DNS during the device
  update. Dnsmasq forwards every other name
* the stock OTA fetches plain HTTP on **port 80**. Home Assistant listens on
  8123, so a different service must serve the image on port 80. *To verify:* a
  small server that the integration starts, or a proxy add-on
* the Dnsmasq add-on needs Home Assistant OS / Supervised. On other
  installations, the user sets the host entry in their own DNS (router,
  Pi-hole …)


Findings from the Eleva 300X:

* the stock OTA downloads from **`fw.vesync.com`**, looked up by hostname
  (`failed to resolve host=fw.vesync.com` in the UART log when DNS fails)
* the full download URL is **not** in the firmware or the UART log. The cloud
  sends it with the update command (MQTT). The firmware has both `http://` and
  `https://` handling and a certificate for `*.vesync.com`
* the downloads are **public, plain HTTP, no credentials**. URLs from the
  issues of other projects all answer `200` without login, for example
  `http://fw.vesync.com/WiFiBTOnboardingNotify_AirPurifier_Core300S_EU/mainFirmware/v2.0.00/Core300s_EU_ota_v2.0.00.rel.bin`
  and
  `http://fw.vesync.com/WFON_AHM_LUH-D301S-WUSR_US/v1.0.03/LUH-D301S-WUSR_WIFI_C1_ota_v1.0.03.rel.bin`.
  The pattern is `<configModule>/[mainFirmware|mcuFirmware/]v<version>/<file>`.
  A missing file answers `403`. For this reason, probing cannot tell a missing
  file name from a forbidden one
* the Eleva 300X (EU) is model **`LAP-C341S-WEU`**, configModule
  **`VS_WFON_APR_LAP-C341S-WEU_EU`**. pyvesync 3.5.1 drops the Eleva from its
  device list, so the raw list must be used. The cloud's firmware info
  (`/cloud/v2/deviceManaged/getFirmwareUpdateInfoList`, as in nico202's
  `scripts/fetch_ota_info.py`) gives a newer path scheme:
  `http://fw.vesync.com/firmwareUpload/<configModule>/<mainFw|mcuFw>/v1/<file>`
  * ESP: `…/mainFw/v1/LAP-C341S-WEU_WIFI_C1_ota_v1.0.08.rel.bin` (1 187 009 B)
  * MCU: `…/mcuFw/v1/LAP-C341S-WEU_MCU_C1_ota_v1.0.13.bin` (64 284 B)
  * older versions are not on the server any more (1.0.07 answers `403`)
* **The package header differs from the Core 300S.** The Core 300S `.rel.bin`
  is a 128-byte plain-text header (uppercase MD5 of the payload, name, version,
  region; refer to nico202's `make_ota.py`) + the ESP app image. The Eleva
  header is **129 bytes: `01` + 128 bytes that look random** (no MD5 or SHA-256
  of the payload in plain form). After the header comes an app image that is
  byte-identical to the one the OTA wrote to `ota_1`. Either the header is
  encrypted (128 bytes = the old header size, AES-aligned) or it is a signature
  (RSA-1024 size). The firmware has `vesync_ota_get_header` /
  `vesync_ota_check_header`. **If it is a signature, the DNS route cannot work
  for devices on this newer VeSync SDK (v1.3.1)**. Answer this question before
  you build the DNS route
* the stock partition table has two 1.5 MB app slots (`ota_0` / `ota_1`). The
  Eleva's ESPHome build is approximately 0.95 MB, so it fits

* the stock OTA checks an **MD5** that comes with the URL
  (`vesync_ota_check_md5`, `invalid md5:%s`). The strings show no signature
  check, and Secure Boot is off
* the cloud connection is MQTT over TLS with username / password and a client
  certificate. The firmware download itself needs none of these (refer to the
  downloads item above)

Research these questions before building:

* What triggers the update (only the cloud?)
* Do newer firmwares switch the download to HTTPS with a checked certificate?
* How to avoid the MCU pass-through update path

### 7. Back to stock

The plan includes a way back to the original VeSync firmware. This way, the
user can try ESPHome and go back. The method depends on how ESPHome came onto
the device:

| Installed through | Stock firmware afterwards | Back to stock |
|---------------|---------------------------|---------------|
| DNS route (phase 6) | Still in the other app slot, together with `nvs` and the factory keys in `fac_data` | Point `otadata` at the stock slot and reboot — a button in the integration, no download |
| USB, with ESPHome's partition table | Overwritten | Write back the user's **own** flash backup (phase 5) |

Rules for the second case:

* **Only the device's own backup.** A full dump holds the factory keys of that
  device (`fac_data`, cloud identity). Do not share a backup, and do not use it
  on another device
* **No VeSync binaries are hosted here.** The stock firmware belongs to VeSync.
  The repo only provides the tooling to take and restore a backup. The current
  stock app is also available from VeSync's public URL (refer to phase 6).
  Without the package header, that file is the exact app image. But the app
  image alone does not restore a device. The stock bootloader, partition table,
  `nvs` and the `fac_data` of the device must also be there. For this reason,
  the device's own backup stays the restore path

For the DNS route, the ESPHome build must keep the stock partition table (two
1.5 MB slots). It must not bring its own. This way, the stock slot and
`fac_data` stay untouched.

### 8. Later: upload a `.bin` — at your own risk

The user selects a device and an app image. The integration then sends the
image over native OTA (key / password from the device's config). The
integration cannot ship the `esphome` CLI together with Home Assistant. For
this reason, it needs its own copy of ESPHome's OTA upload protocol.
(`esphome upload --file` does the same from a shell.) One example image is the
stock app image from the user's own backup. Another example is an image from
VeSync's server, with the package header removed. Before the upload, the page
states these limits:

* app images only. ESPHome refuses factory images. A full flash dump
  (bootloader, partition table, `nvs`, `fac_data`) goes back over USB
  (phase 5)
* after the upload, the device runs the image, whatever it is. If the image is
  not ESPHome, the integration cannot reach the device any more
* a stock app on ESPHome's partition table does not find its `nvs` /
  `fac_data` where it expects them, so it can fail to work. A stock app upload
  is for devices that kept the stock partition table (the DNS route, phase 6)

### Help wanted: stock firmware URLs per model

Both the DNS route and "back to stock" need the download URL of the stock
firmware for each model. The VeSync cloud answers only for Wi-Fi devices in the
account that asks. For this reason, this work needs device owners. The request
also takes a `configModelList` of plain configModule strings. The VeSync app
6.0.10 builds the list this way, in
`com.vesync.firmware.cloud.UpgradeCheckRequest`. But the cloud answers this
list only for Bluetooth devices, which have no cid. The app's own value
`VS_BT_MTM_R161SB_ONL_US` works. The cloud rejects the Eleva's
`VS_WFON_APR_LAP-C341S-WEU_EU` as `illegal argument`. The cloud rate-limits
repeated queries (`device or ip request is too frequent`).

**If a Levoit device is still in your VeSync app**, run
[`tools/vesync_firmware_info.py`](../tools/vesync_firmware_info.py) with these
commands:

```
pip install pyvesync
python tools/vesync_firmware_info.py
```

Then post the output in an issue.

The script asks for your VeSync e-mail, password and the country code of the
account (`DE`, `AT`, `US`, …). If the login fails, try `US`. The script lists
your devices with `deviceType`, `configModule` and the installed / latest
firmware. It also checks the file server for the matching downloads. The output
contains no e-mail, device ID or MAC address. The script is read-only: login,
device list, firmware info, and `HEAD` requests to `fw.vesync.com`.

Known so far:

| Model | Part | Version | URL |
|-------|------|---------|-----|
| Eleva 300X EU (`LAP-C341S-WEU`) | ESP | 1.0.08 | `http://fw.vesync.com/firmwareUpload/VS_WFON_APR_LAP-C341S-WEU_EU/mainFw/v1/LAP-C341S-WEU_WIFI_C1_ota_v1.0.08.rel.bin` |
| Eleva 300X EU (`LAP-C341S-WEU`) | MCU | 1.0.13 | `http://fw.vesync.com/firmwareUpload/VS_WFON_APR_LAP-C341S-WEU_EU/mcuFw/v1/LAP-C341S-WEU_MCU_C1_ota_v1.0.13.bin` |
| Core 300S EU | ESP | 2.0.00 | `http://fw.vesync.com/WiFiBTOnboardingNotify_AirPurifier_Core300S_EU/mainFirmware/v2.0.00/Core300s_EU_ota_v2.0.00.rel.bin` (from nico202) |
| Core 400S EU | ESP | 2.0.00 | `http://fw.vesync.com/WiFiBTOnboardingNotify_AirPurifier_Core400S_EU/mainFirmware/v2.0.00/Core400s_EU_ota_v2.0.00.rel.bin` (from nico202 #1) |

Only the current version of each file stays on the server. Older versions
answer `403`.

## Order

| Phase | Deliverable | Depends on |
|-------|-------------|------------|
| 1 | `components/levoit/VERSION`, component define, CI consistency check ([#98](https://github.com/tuct/levoit/pull/98)) — **done** | — |
| 2 | Commit in the version string; `philips` reports the same version; release workflow, `stable` branch ([#100](https://github.com/tuct/levoit/pull/100)) — **done** | 1 |
| 3 | Builder files on `ref: stable`, CI keeps them regenerated and compiles them ([#101](https://github.com/tuct/levoit/pull/101)) — **done** | 2 |
| 4a | Integration "Levoit ESPHome" in its own repo, from the Marketplace: devices, connect to the config already in the Device Builder, manage, update entities | 2, 3 |
| 4b | Create a config from a template (original / XIAO C3), onboarding with the existing keys and secrets | 4a |
| 4c | Custom device page (sidebar panel), if needed | 4a |
| 5 | Backup and restore page | — |
| 6 | DNS route through the Dnsmasq add-on (research first) | 4a |
| 7 | Back to stock: restore on the page, slot switch for DNS installs | 5, 6 |
| 8 | `.bin` upload from the integration, at the user's own risk | 4a |

Phases 2 and 3 work without the integration. The user can paste builder files
on `ref: stable` into the Device Builder. These configs receive releases with
their next install.

## Decisions

* **One version for the repo.** `levoit` and `philips` report the same
  release number from `components/levoit/VERSION`
* **An integration only, from the Marketplace, in its own repository.** No
  add-on: compiling and uploading occur in the Device Builder. The Marketplace
  is built into every Home Assistant from version 2026.11. The integration has
  its own repo, because the Marketplace takes one item per repository and
  limits the download size. The integration has its own releases
* **DNS route through Home Assistant's Dnsmasq add-on**, which the integration
  sets up through the Supervisor API. It is not an add-on of our own
* **Configs go through the Device Builder API**, never through the config
  folder
* **Onboarding keeps the device's own keys and secrets** (API key, OTA
  password, name, Wi-Fi); fresh keys only for new devices
* **The integration keeps the name "Levoit ESPHome"**, although it also covers
  the Philips devices
* **`.bin` upload comes later** (phase 8), at the user's own risk, with the
  limits stated on the page
