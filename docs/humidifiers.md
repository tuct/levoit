[← Back to the project README](../README.md)

# Levoit humidifiers on the `levoit` component: plan

Until now, three different persons opened, probed and decoded three Levoit
humidifiers. Each result has a different shape:

* One is a `model:` on the component.
* One is a separate component in an open PR.
* One is a standalone YAML in an issue.

This page is the plan to move all of them, and the next ones, onto the
[`levoit`](../components/levoit/README.md) component as plain `model:` entries.
The plan has one shared set of entities, one device-folder layout and one
chapter in [LEVOIT_UART.md](../LEVOIT_UART.md).

The humidifiers use the same frame as the purifiers, so the component already
fits. They add a second baud rate, two more status layouts, and a
small number of entities that the purifiers do not have.

## Where each device stands

| Device | Protocol | Status | Who | Where |
|--------|----------|--------|-----|-------|
| **Superior 6000S** (LEH-S601S / S602S) | TLV, 115200, `cmd[0] = 02`, status `02 30 55` | `model: SUPERIOR6000S` from #64; runs on the stock module on two units | decode by Jyers, pins and tests by egoleos, jasongill, rebpdx | [issue #10](https://github.com/tuct/levoit/issues/10), [discussion #78](https://github.com/tuct/levoit/discussions/78), [`devices/levoit-superior-6000s`](../devices/levoit-superior-6000s/) |
| **LV600S** (LUH-A602S-WEUR, EU) | fixed layout, **9600**, `cmd[0] = 01`, status `01 10 41` / `01 11 41`, 20 bytes in the captures | development component `lv600s_humidifier` merged in [#152](https://github.com/tuct/levoit/pull/152), tested on one EU unit with MCU 1.0.56 | mvs90 | [device notes and UART captures](../devices/levoit-lv600s/) |
| **Dual 200S** (LUH-D302S-WDE) | fixed layout, **9600**, `cmd[0] = 01`, status `01 C1 40`, 25 bytes | standalone single-file YAML (MIT) with an inline parser, works on one unit with a XIAO ESP32-C3 added | gorischek | [issue #66](https://github.com/tuct/levoit/issues/66) |
| **OasisMist 450S** (LUH-O451S-WEU, EU) | fixed layout, **9600**, `cmd[0] = 01`, status `01 11 41` / `01 10 41`, 28 bytes; the MCU pushes status on every panel press | `model: OASISMIST450S` on the component, decoded from captures of the stock ESP and MCU 1.0.21; tested on hardware with an added XIAO ESP32-C3 | tuct | [UART captures](../devices/levoit-oasismist-450s/uart/), [common.yaml](../devices/levoit-oasismist-450s/common.yaml) |
| **Classic 300S** (EU) | fixed layout, **9600**, `cmd[0] = 01`, status `01 85 40` / `01 84 40`, 16 bytes; the MCU pushes status on every panel press | `model: CLASSIC300S` on the component, decoded from captures of the stock ESP 3.0.0 and MCU 1.0.25; works on an added XIAO ESP32-C3 | tuct, with the notes of Taxom and alray31 | [UART captures](../devices/levoit-classic-300s/uart/), [PROTOCOL.md](../devices/levoit-classic-300s/PROTOCOL.md) |
| **NeoClassic 650S** (LUH-N651S-WUS) | TLV, 115200, `cmd[0] = 02`, status `02 30 55` / `02 31 55` | `model: NEOCLASSIC650S` on the component, read from the stock ESP firmware; runs on the original modules of two units, one with MCU 1.0.05; no capture of the stock ESP | WStameris4 | [PROTOCOL.md](../devices/levoit-neoclassic-650s/PROTOCOL.md), [captures](../devices/levoit-neoclassic-650s/uart/) |
| OasisMist LV450S / LV600S (US) | unknown | FCC filings only, nobody has opened one | — | [adding-a-new-device.md](./adding-a-new-device.md) |

The tested EU LV600S uses the original ESP32-SOLO-1C with the MCU link on
GPIO17 (TX) and GPIO16 (RX). Before you use a replacement ESP, refer to the
hardware notes of each device for its module and UART connections.

## The protocols side by side

For every model, the frame, counter and checksum are the ones in
[LEVOIT_UART.md](../LEVOIT_UART.md#frame-format). The
Superior is a TLV device like the Vital. The two LUH models are fixed-field
devices like the Core purifiers, and the two share most of their command set.

### Fixed-layout humidifiers (LV600S, Dual 200S) against the Core purifiers

| Function | Core purifiers | LV600S (#152) | Dual 200S (#66) |
|----------|----------------|---------------|-----------------|
| Baud | 115200 | 9600 | 9600 |
| Status | pushed, `01 30/B0/60 40`, `01 40 41` | polled with `01 10 41`, pushed as `01 11 41`; 16 or 20 bytes | polled with `01 C0 40`, reply `01 C1 40` in the `0x12` ACK; 25 bytes |
| Power | `01 00 A0` `{00/01}` | same | same |
| Display | `01 05 A1` `{00/64}` | same | same |
| Wi-Fi LED | `01 29 A1` `{state, on_ms LE16, off_ms LE16, reps}` | same | same |
| Mist / fan level | `01 60 A2` `{01, 01, speed}` | `01 60 A2` `{warm_en, mist_en, level}`, level 1..9 | `01 60 A2` `{00, 01, level}`, level 1..2 |
| Mist level, direct | — | `01 13 41` `{level, 00, 00, 00}` | — |
| Warm mist | — | `01 12 41` `{0..3, 00 ×4}` | not on this model |
| Humidity target | — | `01 E8 A2` `{00, target}`; `01 14 41` `{target, 00 ×3}` (Humidity mode); `01 82 40` `{target, 00 ×5}` (Sleep) | `01 80 40` `{t, t-5, t+5, 02, 01, 01}`, switches to Auto |
| Auto-off at target | — | — | `01 E5 A5` `{00/01}` |
| Timer | `01 64/65/66 A2` | same | not seen yet |
| Power-button hold | `01 02 D1` | same, plus `01 03 D1` reset | not seen yet |

Status layouts, payload offsets:

| Field | LV600S (20 bytes) | Dual 200S (25 bytes) |
|-------|-------------------|----------------------|
| MCU version patch, minor, major | 0..2 | 0..2 |
| power | 3 | 3 |
| tank removed | 4 | 4 |
| water shortage | 5 | unknown, suspected in 14..24 |
| display setting (0/100) | 6 | unknown |
| fog / humidifying | 7 | unknown |
| target % | 8 | 9 |
| current % | 9 | 10 |
| temperature °C | 10 | 11 |
| mode | 11: 0 Auto (read-only), 1 Manual, 2 Sleep, 3 Humidity | 12: 0 Auto, 1 Manual |
| mist level | 12: 1..9 | 13: 0 off, 1 low, 2 high |
| warm level | 13: 0..3 | — |
| fault code | 15 | unknown |

The family has two layouts, so a model guard protects each decode, as for the
Core 300S. Everything in the Dual 200S column comes from the YAML of gorischek.
The captures behind it are not in the issue yet.

### Superior 6000S

The status is TLV under `02 30 55`. The decoder is
[`superior_status.cpp`](../components/levoit/superior_status.cpp). It decodes
these fields:

* power, MCU version, cover, tank, display, humidifying
* target, humidity, temperature
* mode (Manual, Sleep, Humidity, Auto), fan speed 1..9, auto profile
* dry mode block, filter life, display lock

The commands are under `02 xx 55` and `02 xx 50`. The builder is
[`superior_commands.cpp`](../components/levoit/superior_commands.cpp).
This model is already on the component. The only gap: LEVOIT_UART.md does not
describe any of it.

## One entity set for all humidifiers

ESPHome has no humidifier domain, so the Superior maps the device onto the
`fan` entity: power, mist level as speed, operating mode as preset. The other
two do the same. Thus the Home Assistant panel sees the same entities on every
model. The panel is
[levoit-esphome-ha](https://github.com/tuct/levoit-esphome-ha), with the
humidifier work of mvs90 in its PR #64, and the
[humidifier-card](https://github.com/gorischek/humidifier-card) of gorischek.

| Platform | `type` | Superior 6000S | LV600S | Dual 200S | State |
|----------|--------|----------------|--------|-----------|-------|
| `fan` | — | speeds 1..9; Manual, Sleep, Auto, Humidity, Dry | speeds 1..9 (app shows 3); Manual, Sleep, Humidity; Auto read-only | speeds 1..2; Manual, Auto | exists |
| `number` | `humidity_target` | yes | 40..80 | 30..80 | exists; bounds per model |
| `sensor` | `humidity`, `temperature` | yes | yes | yes | exists |
| `binary_sensor` | `water_tank_empty` | yes | shortage flag | suspected | exists |
| `binary_sensor` | `tank_removed` | `cover_open` today | yes | yes | **new**, or rename |
| `binary_sensor` | `humidifying` | yes | derived | mist level > 0 | exists |
| `switch` | `display` | yes | yes | yes, no status field | exists |
| `switch` | `child_lock` | yes | — | — | exists |
| `switch` | `auto_off` | — | — | yes, no status field | **new** |
| `select` or `number` | `warm_level` | — | 0..3 | — | **new** |
| `select` | `auto_profile`, `humidity_subtype`, `dry_level` | yes | — | — | exists |
| `number` | `timer` | hours | seconds LE32, same frames as Core | not seen | exists |
| `text_sensor` | `mcu_version` | yes | yes | yes | exists |
| `text_sensor` | `fault` | — | E1..E6 from offset 15 | — | **new** |

Two of the switches (display on the Dual, auto-off) have no status field in
the frames seen until now. The component keeps them at the last acknowledged
value, as the YAML of gorischek does, and the README says so. A capture with
each switch toggled can possibly find the byte.

## Steps

### 0. Shared-core step 3

[#158](https://github.com/tuct/levoit/pull/158) moved the decoders onto
`LevoitDevice *` and separated the ESPHome adapter. The model port can use
that interface and replay the UART captures through the shared core.

### 1. Collect what is missing (now)

* **Dual 200S, issue #66**: ask gorischek these questions:
  * Can the project integrate the YAML, teardown notes and photos, with
    credit to them?
  * Can they send the UART logs that the decode came from? The receive-only
    mode of the YAML prints both directions. Ask for one action per file.
    The actions: power on and off, each mist level, a target change, auto-off
    on and off. Also display on and off, tank off and on, a minute idle.
  * What is the MCU version?
  * Will they flash a test build?
* **LV600S, #152**: the [90 captured frames](../devices/levoit-lv600s/uart/README.md)
  cover status polls, panel changes, mode and mist writes, timer expiry and
  button events on EU MCU 1.0.56. The stock ESP's cold-start handshake
  remains outside those captures.
* **Superior 6000S**: put the Jyers protocol sheet from issue #10 and the
  frames of egoleos from #78 under `devices/levoit-superior-6000s/uart/`. Then
  the decoder has a capture to cite, as every other model has.

### 2. Device folders

All device folders have one shape. The template is
[`devices/levoit-superior-6000s/`](../devices/levoit-superior-6000s/). It
contains these files:

* `README.md` (quick facts, teardown, pins, both installs, entities, credits)
* `common.yaml`, `<model>.yaml` and `_dev.yaml`, `-c3` variants
* builder files from `make-builder-yaml.ps1`
* `uart/`, `secrets-example.yaml`

The LUH models use `uart:` at 9600. Photos only with permission, with EXIF
stripped.

* `devices/levoit-dual200s/` from the issue: six screws, two under the rubber
  feet. The housing pulls off. The board is coated. The XIAO is on IO18 / IO19
  with `EN` of the original module to GND.
* `devices/levoit-lv600s/` comes with #152 (`HARDWARE.md`, `PROTOCOL.md`,
  wiring photos). It receives the common file layout when the model moves onto
  the component.

### 3. Component: the fixed-layout humidifier family

* `types.h`: `ModelType::LV600S`, `ModelType::DUAL200S`; `SwitchType::AUTO_OFF`;
  `BinarySensorType::TANK_REMOVED`; `SelectType::WARM_LEVEL` (or a number);
  `TextSensorType::FAULT`; `CommandType::requestHumidifierStatus`,
  `setAutoOffOn/Off`, `setWarmLevel`. `__init__.py`: both models in
  `VALID_MODELS`; the platforms receive the new `type:` names.
* `humidifier_status.cpp`: `decode_lv600s_status()` (20 bytes, the table above)
  and `decode_dual200s_status()` (25 bytes), each with a `payload_len` check
  first, publishing through the existing `publish_*` and `apply_fan_status()`.
  Raw mode values differ per model and from the component's fan modes (component
  Auto is raw 2): one small per-model map, not a shared guess.
* `humidifier_commands.cpp`: the shared frames (power, display, Wi-Fi LED,
  timer) fall through to the Core builders. This file builds the frames of the
  family itself (mist level payload, warm level, humidity target per mode,
  auto-off, status request). A model guard applies where the two differ.
* `decoder.cpp`: route `01 11 41` and the `0x12` reply to `01 10 41` for the
  LV600S, `01 C1 40` and the `0x12` reply to `01 C0 40` for the Dual 200S; add
  both to the status-frame predicate so dedup treats them as status.
* Polling: the LV600S pushes `01 11 41` between `01 10 41` polls as shown in
  [panel-mode-timer.csv](../devices/levoit-lv600s/uart/panel-mode-timer.csv).
  Keep polling for refresh and recovery. Accept status feedback separately
  from the empty ACK after a settings write. Unsolicited Dual 200S reporting
  still needs capture evidence.
* Command confirmation: #152 confirms setters from the next status, not the
  ACK alone. It drops pending writes on a tank, water or fault condition. Keep
  that as the behaviour for both LUH models. The one hardware test verified
  this behaviour.
  The LV600S also requires fresh confirmed power for settings writes, accepts
  explicit power-off, and keeps an unconfirmed timer preset for the next
  power-on. Carry those rules forward with the #152 startup tests.
* Nothing changes for the Superior 6000S or any purifier. Two ESPHome versions
  must build, the minimum in the component READMEs and the newest release.

### 4. Tests

* Frames from the captures into
  `components/levoit/tests/test_uart_integrity.py`: checksum, length, both
  layouts, a `0x12` reply that carries a status payload.
* The protocol and start-up tests from #152 ported into the host regression
  instead of a second test runner and workflow.
* Both LUH models in the compile matrix of `components/run-compile-tests.ps1`.

### 5. Docs and change log

* `LEVOIT_UART.md`: a **Humidifiers** chapter with these items:
  * The Superior TLV tags and commands (missing today).
  * The fixed-layout family with both status layouts and the command table
    above. Each row has the capture it rests on.
* `README.md`: the humidifier table receives a row per model with the install
  methods and the hardware status as reported, no more.
  `components/levoit/README.md`: the model list and the entity table.
* Fragments per PR, area "Levoit humidifiers" for the shared pieces, the model
  name for a single-model change.

### 6. Hardware tests

Owners run the `_dev` build and report entity by entity: jasongill and egoleos
(Superior 6000S), mvs90 (LV600S), gorischek (Dual 200S). Until a report
arrives, a model says "compiles, not tested on hardware". After the report, it
says what the report says.

## Decisions and open questions

* **`fan` stays the humidifier's main entity.** ESPHome has no humidifier
  component, the Superior already works this way, and the HA panel builds on it.
  The level and mode vocabulary differs per model. The YAML of each device
  only exposes what the model has.
* **Separate component or `model:`?** `model:`. The models share the frame,
  counter, checksum, ACK handling, Wi-Fi LED, timer and most entities. A second
  component (the #152 stepping stone) duplicates them and drifts. The
  stepping stone can merge first if that brings the LV600S to users sooner. The
  move onto the component then follows step 3.
* **Baud rate** stays a YAML setting. Nothing in the component reads it.
* **Status without a push.** Do the LUH MCUs push status on a panel button
  press, or only answer polls? The answer decides how often the component
  asks. The captures from step 1 answer it.
* **Unknown bytes** in the Dual 200S status (5..8, 14..24): display, auto-off
  and water-shortage are the candidates, by analogy with the LV600S.
* **OasisMist LV450S / LV600S (US)**: likely the same family as the EU LV600S,
  but nobody has opened one. A request is in the discussion thread. The EU
  OasisMist 450S is captured: LV600S offsets 0–14 shifted by one byte, plus
  a night light, in [its captures](../devices/levoit-oasismist-450s/uart/).
* **Home Assistant's `humidifier` entity: parked.** HA has a
  [humidifier domain](https://www.home-assistant.io/integrations/humidifier/)
  (on/off, target humidity, current humidity, modes, action). It can hold
  the target and modes natively. ESPHome cannot produce one:
  * The native API of ESPHome 2026.5.3 defines no humidifier entity kind
    (Climate, Fan, WaterHeater and the rest, no humidifier).
  * aioesphomeapi has no type for it either.

  These routes exist, but they are all out of scope for now:
  * An MQTT `humidifier` with discovery, adjacent to the native API.
  * An HA-side wrapper in levoit-esphome-ha.
  * A humidifier component upstream in ESPHome.

  The upstream route is the right one, and it is in progress. The draft PR
  [esphome/esphome#23796](https://github.com/esphome/esphome/pull/23796)
  adds a native `humidifier` entity. The client side is
  [esphome/aioesphomeapi#2054](https://github.com/esphome/aioesphomeapi/pull/2054),
  and the request is
  [esphome/feature-requests#1859](https://github.com/esphome/feature-requests/issues/1859).
  On 2026-12-18 we offered a `levoit` platform and tests on real units in that
  PR. Build the platform when its API is stable.

  The HA entity also has no slot for tank, water or fault. These stay binary
  and text sensors.
