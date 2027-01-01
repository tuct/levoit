[← Back to the project README](../README.md)

# Levoit models: supported and missing

This page compares the Levoit air purifiers and humidifiers on sale in the US
and in Europe with the models in this repo. It gives the FCC filing for each
model, because the filing often shows the board.

Do you have a missing model? Refer to [Adding a new device](./adding-a-new-device.md).
Photos of the board and the marking on the Wi-Fi module are a good start.

> **Status: 2027-01-01.** The data comes from the [sources](#sources) below.
> Nobody in this project opened the missing models, unless the table says so.
> The FCC is a US authority, and there is no public EU equivalent. Refer to
> [Europe](#europe-no-public-filing).

## Missing smart models

These models use the VeSync app, so they contain a radio. "Photos" links to the
internal photos in the FCC filing. The Wi-Fi module and the MCU are unknown
until someone reads them from the photos or from a unit.

### Air purifiers

| Model | US code | EU code | FCC ID (date) | Photos | What is known |
|-------|---------|---------|---------------|--------|---------------|
| **Eleva 500X** | `LAP-C511S-WUS` | Not found | [`2AB22-LAPC511S`](https://fccid.io/2AB22-LAPC511S) (2026-08) | [Yes](https://fccid.io/2AB22-LAPC511S/Internal-Photos/Internal-Photos-9549447) | AHAM smoke CADR 301 CFM (511 m³/h). Sensors: PM1.0, PM2.5, PM10, VOC and NO₂. Larger model of the supported [Eleva 300X](../devices/levoit-eleva-300x/) |
| **Eleva 500Z** | `LAP-C541S` | Not found | [`2AB22-LAPC541S`](https://fccid.io/2AB22-LAPC541S) (2026-11) | [Yes](https://fccid.io/2AB22-LAPC541S/Internal-Photos/Internal-photo-9792962) | Not in the US, UK or German shop yet |
| **Vital Pet** | `LAP-P201S-WUS` | Not found | [`2AB22-LAPP201S`](https://fccid.io/2AB22-LAPP201S) (2026-05) | [Yes](https://fccid.io/2AB22-LAPP201S/Internal-Photos/Internal-Photos-9318262) | 3 fan levels in the app. Related to the supported [Vital Pet Pro](../devices/levoit-vital-pet-pro/) |
| **LAP-C311S** (name unknown) | `LAP-C311S` | Not found | [`2AB22-LAPC311S`](https://fccid.io/2AB22-LAPC311S) (2026-06) | [Yes](https://fccid.io/2AB22-LAPC311S/Internal-Photos/Internal-Photos-9372672) | The filing also lists a [circuit diagram](https://fccid.io/2AB22-LAPC311S/Schematics/Circuit-Diagram-9372667) and a [block diagram](https://fccid.io/2AB22-LAPC311S/Block-Diagram/Block-Diagram-9372666) |
| **Core 300S Pro** | — | Code unknown | Not found | — | In the German shop, for rooms up to 50 m². Possibly a variant of the supported [Core 300S](../devices/levoit-core300s/) |
| **LV-RH131S** | `LV-RH131S-WM` | Not found | Not found | — | Old model, 3 fan levels. Possibly related to the [LV-PUR131S](../devices/levoit-lv131s/) |

### Humidifiers

| Model | US code | EU code | FCC ID (date) | Photos | What is known |
|-------|---------|---------|---------------|--------|---------------|
| **Superior Studio 450S** | `LEH-S451S-WUS` | In the German shop, code unknown | [`2AB22-LEHS451S`](https://fccid.io/2AB22-LEHS451S) (2026-03) | [Yes](https://fccid.io/2AB22-LEHS451S/Internal-Photos/Internal-Photos-9125641) | **Opened by a user**, refer to [#239](https://github.com/tuct/levoit/issues/239). An ESP32-C3-SOLO-1 controls the appliance itself, and the MCU only reads the touch keys. The `levoit` UART component does not fit. Evaporative, 4.5 L |
| **Dual 200S** | `LUH-D301S-WUSR` | `LUH-D301S-WEU`, `LUH-D302S-WDE` | [`2ARBY-DUAL200S`](https://fccid.io/2ARBY-DUAL200S) (2021-07), [`2ARBY-DUAL200SA`](https://fccid.io/2ARBY-DUAL200SA) (2023-07) | [Yes](https://fccid.io/2ARBY-DUAL200S/Internal-Photos/Internal-Photos-5337877) | **Opened and decoded by a user**, refer to [#66](https://github.com/tuct/levoit/issues/66) and the [humidifier plan](./humidifiers.md). Ultrasonic, 2 mist levels |
| **NeoClassic 450S** | `LUH-N451S` | In the UK and German shops, code unknown | [`2ARBY-LUHN451S`](https://fccid.io/2ARBY-LUHN451S) (2026-01) | [Yes](https://fccid.io/2ARBY-LUHN451S/Internal-Photos/1-STC-SZCR2511005116HS-Appendix-InternalPhoto-8959710) | Ultrasonic, cool mist, 4.2 L, 270 mL/h. Night light. The supported [NeoClassic 650S](../devices/levoit-neoclassic-650s/) has a board marked `NYD-450S&650S`, so the 450S probably has the same one |
| **NeoClassic Plus, NeoClassic Max** | Code unknown | Not found | Not found | — | Ultrasonic, cool mist, VeSync app. Possibly variants of the 450S and the 650S. Sold out in the US shop |
| **OasisMist 1000S** | `LUH-M101S-WUS`, `-WUSR` | `LUH-M101S-WEUR` | [`2ARBY-M101S`](https://fccid.io/2ARBY-M101S) (2022-12) | [Yes](https://fccid.io/2ARBY-M101S/Internal-Photos/INTERNAL-PHOTO-6273252) | Ultrasonic tower, cool mist, 350 mL/h, 9 mist levels |
| **LUH-M102S** (name unknown) | `M102S` | Not found | [`2ARBY-M102S`](https://fccid.io/2ARBY-M102S) (2023-11) | [Yes](https://fccid.io/2ARBY-M102S/Internal-Photos/Internal-Photo-6894728) | Ultrasonic tower with warm and cool mist |
| **OasisMist 600S** | `LUH-O601S-WUS` | Not found | Not found | — | Warm and cool mist. The VeSync library handles it as the US OasisMist 450S |
| **Sprout humidifier** | `LEH-B381S-WUS` | `LEH-B381S-WEU`, not in the UK or German shop | [`2ARBY-B381S`](https://fccid.io/2ARBY-B381S) (2024-12) | [Yes](https://fccid.io/2ARBY-B381S/Internal-Photos/Internal-Photos-7925318) | Evaporative, night light, 2 levels. It has a separate humidity sensor, [`2ARBY-B0201EH`](https://fccid.io/2ARBY-B0201EH). It is not the supported [Sprout air purifier](../devices/levoit-sprout/) |
| **Classic 200S** | `Classic200S` | Not found | [`2ARBY-CLASSIC-200S`](https://fccid.io/2ARBY-CLASSIC-200S) (2020-09) | [Yes](https://fccid.io/2ARBY-CLASSIC-200S/Internal-Photos/09-Classic-200S-IntPho-4884343) | Ultrasonic, cool mist, 9 mist levels. Not in the US shop. Possibly related to the supported [Classic 300S](../devices/levoit-classic-300s/) |
| **S121S, S801S** (names unknown) | `S121S`, `S801S` | Not found | [`2AB22-S121S`](https://fccid.io/2AB22-S121S), [`2AB22-S801S`](https://fccid.io/2AB22-S801S) (2026-12) | Not published | New filings, described only as "Humidifier". The brand is not confirmed |
| **LV550SH** | `LV550SH` | Not found | [`2ARBY-LV550SH`](https://fccid.io/2ARBY-LV550SH) (2018-11) | Not checked | Old hybrid ultrasonic humidifier. Not in the US shop |

"Possibly" marks a guess from the name or the specification. No capture or
board photo confirms it.

## Supported models: codes and filings

A new FCC ID for a known model can mean a new board. Compare your unit with the
board in the device guide before you flash it.

| Model | US code | EU code | FCC IDs |
|-------|---------|---------|---------|
| [Core 200S](../devices/levoit-core200s/) | `LAP-C202S-WUSR` | In the UK and German shops | [`2ARBY-CORE-200S`](https://fccid.io/2ARBY-CORE-200S), [`-200SA`](https://fccid.io/2ARBY-CORE-200SA), [`-200SB`](https://fccid.io/2ARBY-CORE-200SB), [`2ARBY-C202S-WUSR`](https://fccid.io/2ARBY-C202S-WUSR), Core 200S-P: [`2AB22-CORE-200S`](https://fccid.io/2AB22-CORE-200S) |
| [Core 300S](../devices/levoit-core300s/) | `LAP-C302S-WUSB` | In the UK and German shops | [`2ARBY-CORE-300S`](https://fccid.io/2ARBY-CORE-300S) |
| [Core 400S](../devices/levoit-core400s/) | `LAP-C401S-WUSR` | In the UK and German shops | [`2ARBY-CORE400S`](https://fccid.io/2ARBY-CORE400S), [`2ARBY-CORE400S-1`](https://fccid.io/2ARBY-CORE400S-1) (2026-07). For a 400S-P on MCU 1.1.11, refer to [#237](https://github.com/tuct/levoit/issues/237) |
| [Core 600S](../devices/levoit-core600s/) | `LAP-C601S-WUS`, `-WUSR` | `LAP-C601S-WEU` | [`2ARBY-CORE600S`](https://fccid.io/2ARBY-CORE600S) |
| [Vital 100S](../devices/levoit-vital100s/) | `LAP-V102S-WUS` | `LAP-V102S-WEU`, `-AEUR` | [`2ARBY-VITAL100S`](https://fccid.io/2ARBY-VITAL100S), [`2ARBY-LAPV102S`](https://fccid.io/2ARBY-LAPV102S) |
| [Vital 200S (Pro)](../devices/levoit-vital200s/) | `LAP-V201S-WUS` | `LAP-V201S-WEU`, `-AEUR` | [`2ARBY-VITAL200S`](https://fccid.io/2ARBY-VITAL200S) |
| [Vital Pet Pro](../devices/levoit-vital-pet-pro/) | `LAP-P501S-WUSR` | `LAP-P501S-WEU` | [`2AB22-LAPP501S`](https://fccid.io/2AB22-LAPP501S) |
| [Everest Air](../devices/levoit-everest-air/) | `LAP-EL551S-WUS` | `LAP-EL551S-WEU`, `-AEUR` | [`2ARBY-EL551S`](https://fccid.io/2ARBY-EL551S) |
| [Eleva 300X](../devices/levoit-eleva-300x/) | `LAP-C341S-WUSZ` | `LAP-C341S-WEU` | [`2AB22-LAPC341S`](https://fccid.io/2AB22-LAPC341S) |
| [Sprout air purifier](../devices/levoit-sprout/) | `LAP-B851S-WUS`, `-WNA` | `LAP-B851S-WEU`, `-AEUR` | [`2ARBY-B851S`](https://fccid.io/2ARBY-B851S) |
| [LV-PUR131S](../devices/levoit-lv131s/) (custom hardware) | `LV-PUR131S` | — | [`2ARBY-LV-PUR131S`](https://fccid.io/2ARBY-LV-PUR131S) |
| [Superior 6000S](../devices/levoit-superior-6000s/) | `LEH-S601S-WUS`, `LEH-S602S-WUS` | `LEH-S601S-WEUR` | [`2ARBY-LEHS601S`](https://fccid.io/2ARBY-LEHS601S), [`2ARBY-LEHS602S`](https://fccid.io/2ARBY-LEHS602S) |
| [Classic 300S](../devices/levoit-classic-300s/) | `LUH-A601S-WUSB` | In the German shop | [`2ARBY-CLASSIC-300S`](https://fccid.io/2ARBY-CLASSIC-300S), [`2ARBY-CLASSIC-300SB`](https://fccid.io/2ARBY-CLASSIC-300SB), [`2ARBY-300S`](https://fccid.io/2ARBY-300S) |
| [NeoClassic 650S](../devices/levoit-neoclassic-650s/) | `LUH-N651S-WUS` | In the UK and German shops, code unknown | [`2AB22-LUHN651S`](https://fccid.io/2AB22-LUHN651S) |
| [LV600S](../devices/levoit-lv600s/) | `LUH-A602S-WUS`, `-WUSR`, `-WUSC`, `LUH-A603S-WUS` | `LUH-A602S-WEU`, `-WEUR` | [`2ARBY-LV600S`](https://fccid.io/2ARBY-LV600S), [`2ARBY-LUH-A603S`](https://fccid.io/2ARBY-LUH-A603S), [`2AB22-LUHA602S`](https://fccid.io/2AB22-LUHA602S) |
| [OasisMist 450S](../devices/levoit-oasismist-450s/) | `LUH-O451S-WUS`, `-WUSR` | `LUH-O451S-WEU` | [`2ARBY-LV450S`](https://fccid.io/2ARBY-LV450S) |

The LV600S and the OasisMist 450S are only tested on EU units. The protocol of
the US versions is not confirmed.

## Models without the app

These models have no S in the name, and this search found no FCC filing for
them. They need custom hardware, as the [Levoit Mini](../devices/levoit-mini/)
does.

- **Air purifiers, US:** Core Mini-P, Core 300-P, Core P350-P, LV-H128, LV-H132.
- **Air purifiers, Europe:** Core Mini, Core 300, desktop air purifier (UK).
- **Humidifiers, US:** Classic 100, Classic 160, Classic 300 Lite, Dual 150,
  NeoClassic 350, LV600HH, Superior Studio, Superior Nook.
- **Humidifiers, Europe:** Classic 160, Dual 150, NeoClassic 350, NeoClassic 450
  (Germany), Superior Nook (Germany).

## Europe: no public filing

The EU has no equivalent of the FCC database. The Radio Equipment Directive
(2014/53/EU) lets the manufacturer declare conformity. The manufacturer keeps
the technical file, with the board photos, and gives it only to the authorities.
The public part is the EU Declaration of Conformity. It names the model and the
standards, but it has no photos.

For an EU unit, use the FCC filing of the US model with the same base code. For
example, use `2AB22-LAPC341S` for `LAP-C341S-WEU`. The EU board can be
different: it can have a different power supply, module or MCU firmware.

In the codes, `LAP` is an air purifier, `LUH` is an ultrasonic humidifier and
`LEH` is an evaporative humidifier. `WUS` is a US version, and `WEU` and `AEUR`
are European versions.

## Sources

- FCC filings of the grantees [`2ARBY`](https://fccid.io/2ARBY) (Arovast) and
  [`2AB22`](https://fccid.io/2AB22) (Vesync). The newer Levoit filings are under `2AB22`.
  These lists are limited to 100 IDs for each grantee, so a filing can be
  absent. Dates are the latest date on the list.
- Product lists of the Levoit shops in the [US](https://levoit.com),
  the [UK](https://levoit.co.uk) and [Germany](https://levoit.de). Other
  European shops were not checked.
- Model codes and levels: the
  [pyvesync device map](https://github.com/webdjoe/pyvesync/blob/master/src/pyvesync/device_map.py).
- Eleva 500X: [Levoit](https://levoit.com/pages/eleva-500x-for-large-rooms) and
  [HouseFresh](https://housefresh.com/levoit-eleva-500x-review/).
