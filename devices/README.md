

# Project - Free Levoit Air Purifiers - Supported Device List

* [Levoit Core 200s](./levoit-core200s) – Custom ESPHome Firmware 
* [Levoit Core 300s](./levoit-core300s) – Custom ESPHome Firmware
* [Levoit Core 400s](./levoit-core400s) – Custom ESPHome Firmware
* [Levoit Core 600s](./levoit-core600s) – Custom ESPHome Firmware 
* [Levoit Vital 100s](./levoit-vital100s) – Custom ESPHome Firmware
* [Levoit Vital 200S](./levoit-vital200s) – Custom ESPHome Firmware 
* [Levoit Everest Air](./levoit-everest-air) – Custom ESPHome Firmware
* [Levoit Sprout](./levoit-sprout) – Custom ESPHome Firmware
* [Levoit Eleva 300X](./levoit-eleva-300x) – Custom ESPHome Firmware, work in progress

Humidifiers:
* [Levoit Superior 6000S](./levoit-superior-6000s) – Custom ESPHome Firmware
* [Levoit NeoClassic 650S](./levoit-neoclassic-650s) – Custom ESPHome Firmware
* [Levoit LV600S](./levoit-lv600s) – Custom ESPHome Firmware, separate `lv600s_humidifier` component

Philips (`philips` component):
* [Philips 600 series](./philips-600-series) – AC0650 / AC0651
* [Philips 900 series](./philips-900-series) – AC0950 / AC0951

Special:
* [Levoit LV PUR 131s](./levoit-lv131s/) – Custom Firmware + MCU & sensor upgrade + hardware hack
* [Levoit LV PUR 131](./levoit-lv131/) – Custom Firmware + temperature sensor + MCU & sensor upgrade + hardware hack
* [Levoit Mini](./levoit-mini) – Custom PCB, 3D parts, hardware hack

Core 200S/300S/400S and Vital100/200 only need disassembly to flash the firmware (no hardware modifications necessary).
They use the ESPHome external component. You can flash these devices on the original ESP32, or easily mod them with a new ESP32!
The Mini, LV-PUR 131 and LV-PUR 131S need custom hardware hacks and PCB modifications.

Every device guide has the same steps: build the firmware, disassembly,
flash the original ESP32 or add your own, assembly. The
[install guide](../docs/installing.md) has the steps that are the same for all devices.
The `PROTOCOL.md` in each folder has the reverse-engineering notes. The rest of this
page is for maintainers, and for building the configs from a clone.

## Building Firmware

### Production build (component from GitHub)

Each device folder contains a YAML file for each board variant, for example:

```
levoit-core300s/levoit-core300s.yaml        # original ESP32-SOLO-1C
levoit-core300s/levoit-core300s-c3.yaml     # ESP32-C3 replacement
levoit-core300s/levoit-core300s-s3.yaml     # Seeed XIAO ESP32-S3 replacement
```

These files pull the `levoit` component directly from GitHub at each compile:

```powershell
esphome compile .\levoit-core300s\levoit-core300s.yaml
```

### Development build (component from local source)

If you work on the component code locally, use the `_dev` variants.
They load the component from `../../components` (the repo root), not from GitHub:

```powershell
esphome compile .\levoit-core300s\levoit-core300s_dev.yaml
```

The only difference between the two is the source package that they include:

| File | Component source |
|------|-----------------|
| `levoit-core300s.yaml` | `packages/source_git.yaml` → GitHub |
| `levoit-core300s_dev.yaml` | `packages/source_local.yaml` → `../../components` |

### Build all dev variants at once

Run the PowerShell script from the `devices/` folder:

```powershell
.\build-all-dev.ps1
```

This script compiles every supported device with the local component. Then it prints a pass/fail summary.

### ESPHome web builder / dashboard (no local setup)

Each device folder contains pre-generated `*-builder*.yaml` files. They have all the configuration inline, so you need no local clone and no package includes. Upload a file directly to the [ESPHome web builder](https://builder.esphome.io), or paste it into the ESPHome Device Builder.

| File | Board |
|------|-------|
| `levoit-core300s-builder.yaml` | original ESP32-SOLO-1C |
| `levoit-core300s-builder-c3.yaml` | Seeed XIAO ESP32-C3 replacement |
| `levoit-core300s-builder-s3.yaml` | Seeed XIAO ESP32-S3 replacement |

(Same pattern for all devices. A file whose name does not start with the folder name, such as `philips-ac0650.yaml`, becomes `philips-ac0650-builder.yaml`.)

They read `wifi_ssid`, `wifi_password`, `wifi_ap_password`, `api_key` and `ota_password` from your `secrets.yaml`. They pull the component from the **`stable`** branch, which moves to each release. With `refresh: always`, each build fetches the component. (The ESPHome default is one time each day. With that default, a build right after a release uses an old commit.) To follow each merge, change `ref: stable` to `ref: main` in your copy.

**Do not edit them in the repo.** The script generates them from the device yaml and its `common.yaml`. Edit those files, then regenerate (Windows PowerShell 5.1 or PowerShell 7):

```powershell
.\make-builder-yaml.ps1           # regenerate all
.\make-builder-yaml.ps1 -Check    # what CI runs: fails if one is out of date
```

CI (`Builder files` workflow) runs the check and compiles every builder file against the components of the PR.

The script also writes [`templates.json`](./templates.json). It lists the builder files that the [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha) integration offers when you add a device. Each entry has the variant (`original`, `xiao_c3` or `c3`), the model, the title, the board and the default name. The integration does not offer S3 builder files. The script generates and checks `templates.json` the same as the builder files. For a new device folder, add a title in `$Titles` in the script. The Sprout is the exception. Its full config needs the local `levoit_audio` component, so maintainers edit `levoit-sprout-builder.yaml` by hand (no sound).

[`onboarding.json`](./onboarding.json) has what the *Add device* page of the integration shows for each device:

- A photo from [`docs/images/devices/`](../docs/images/devices/)
- The status, the spec and a few words from the [README](../README.md) gallery
- How easy it is to open
- The routes (`flash` the original ESP32, `add_esp`, `custom` hardware)

`models` lists the model codes of the component for the folder (`CORE300S`, `AC0650` ...). With these codes, the integration shows the photo on every device, in its sidebar page and in the dashboard cards.
The file also lists the devices without a template, with a link to their guide.
Maintainers edit it by hand. When a device, its photo or its gallery card changes, change its entry too.
The integration reads it from `main`. Thus an edit shows without a release of either project.
CI checks it (`.github/scripts/check_onboarding.py`):

- It has only known fields and values.
- Every photo and guide exists.
- Every folder with a template has an entry.

---

## Install Methods (ESP32)

This section is now in the [install guide](../docs/installing.md#choosing-a-route):

- How to add your own ESP32
- How to flash the original ESP32
- The dual-ESP switch
- The FCC photos to check before you open a unit
