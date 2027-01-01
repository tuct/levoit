<a name="readme-top"></a>

<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="./docs/images/logo/levoit-esphome-dark.svg">
  <img src="./docs/images/logo/levoit-esphome.svg" width="112" alt="Levoit ESPHome logo: a teal chip with the letters LE, the E's middle arm a wave of air">
</picture>

# Levoit ESPHome

**Local firmware for Levoit air purifiers and humidifiers.**<br>
No cloud, native Home Assistant, and the features of the stock app.

[![Release](https://img.shields.io/github/v/release/tuct/levoit?label=release&color=0E8F8A)](https://github.com/tuct/levoit/releases/latest)
[![Docs](https://img.shields.io/badge/docs-tuct.github.io%2Flevoit-0E8F8A)](https://tuct.github.io/levoit/)
[![ESPHome](https://img.shields.io/badge/ESPHome-%E2%89%A5%202026.6.0-16232C)](./components/levoit/README.md)
[![Home Assistant integration](https://img.shields.io/badge/Home%20Assistant-integration-18BCF2?logo=homeassistant&logoColor=white)](https://github.com/tuct/levoit-esphome-ha)
[![License](https://img.shields.io/github/license/tuct/levoit?color=6B7A83)](./LICENSE)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/P4P721ETB5)

[Devices](#devices) · [Get started](#get-started) · [Home Assistant](#home-assistant) · [Matter](#matter-and-apple-home) · [Components](#components) · [Contributing](#contributing)

<img src="./header.jpg" alt="Levoit air purifiers lined up on a shelf, all running ESPHome">

</div>

## Why

I like Wi-Fi air purifiers, but not that they all depend on a cloud service.
Most of them have an ESP32 for Wi-Fi and a separate MCU that runs the purifier
(fan, sensors, auto mode). The ESP32 and the MCU connect over UART. This project
replaces the ESP32 firmware with ESPHome. ESPHome uses the MCU protocol, so the
purifier works without the vendor app.

- **No cloud.** The device talks to Home Assistant over the local ESPHome API. No VeSync account.
- **The stock features.** Speeds, modes, sensors, filter life, display and child lock, if the model has them.
- **Updates from Home Assistant.** The [Levoit ESPHome](#home-assistant) integration installs new releases for you.
- **Reversible.** Back up the stock firmware before you flash. Or leave the original ESP in place and add your own.

The protocol, frame by frame: [LEVOIT_UART.md](./LEVOIT_UART.md).

## Devices

Click a model for its guide: teardown, wiring and YAML. The methods to put the firmware on the device:

- 🟢 **Flash**: flash the device's own ESP32. This method works on most Levoits. Back up the stock firmware first.
- 🔵 **Add ESP**: connect your own ESP32 and hold the original in reset (`EN` to GND). Use this method where secure boot blocks flashing. It is reversible.
- 🔴 **Custom HW**: replace the controller board.

How easy the unit is to open: 🟩🟩🟩 Easy · 🟧🟧⬜ Medium · 🟥⬜⬜ Hard.

💡 Before you open or buy a unit, look at its FCC filing. Most filings have internal photos of the bare board. Levoit uses the grantees [`2ARBY`](https://fccid.io/2ARBY) and [`2AB22`](https://fccid.io/2AB22). Refer to [Check the PCB before you open anything](./docs/adding-a-new-device.md#check-the-pcb-before-you-open-anything).

### Levoit air purifiers

All use the <a href="./components/levoit/README.md"><code>levoit</code></a> component.

<table>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-core200s"><img src="./docs/images/devices/levoit-core200s.jpg" width="150" alt="Core 200S"></a><br>
<b><a href="./devices/levoit-core200s">Core 200S</a></b><br>
<sub>✅ Tested · 167 m³/h</sub><br>
<sub>3 speeds, no air-quality sensor</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-core200s">Guide</a> · <a href="https://amzn.to/3SGH513">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-core300s"><img src="./docs/images/devices/levoit-core300s.jpg" width="150" alt="Core 300S"></a><br>
<b><a href="./devices/levoit-core300s">Core 300S</a></b><br>
<sub>✅ Tested · 214 m³/h</sub><br>
<sub>PM2.5 and Auto mode</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-core300s">Guide</a> · <a href="https://amzn.to/4aMVbnO">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-core400s"><img src="./docs/images/devices/levoit-core400s.jpg" width="150" alt="Core 400S"></a><br>
<b><a href="./devices/levoit-core400s">Core 400S</a></b><br>
<sub>✅ Tested · 442 m³/h</sub><br>
<sub>4 speeds</sub><br>
<sub>🟥⬜⬜ Hard to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-core400s">Guide</a> · <a href="https://amzn.to/4vOT9vt">Amazon</a></sub>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-core600s"><img src="./docs/images/devices/levoit-core600s.jpg" width="150" alt="Core 600S"></a><br>
<b><a href="./devices/levoit-core600s">Core 600S</a></b><br>
<sub>✅ Tested · 641 m³/h</sub><br>
<sub>4 auto modes</sub><br>
<sub>🟥⬜⬜ Hard to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-core600s">Guide</a> · <a href="https://amzn.to/4opVx9z">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-vital100s"><img src="./docs/images/devices/levoit-vital100s.jpg" width="150" alt="Vital 100S"></a><br>
<b><a href="./devices/levoit-vital100s">Vital 100S</a></b><br>
<sub>✅ Tested · 221 m³/h</sub><br>
<sub>Pet mode, detailed teardown</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-vital100s">Guide</a> · <a href="https://amzn.to/3SaFron">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-vital200s"><img src="./docs/images/devices/levoit-vital200s.jpg" width="150" alt="Vital 200S (Pro)"></a><br>
<b><a href="./devices/levoit-vital200s">Vital 200S (Pro)</a></b><br>
<sub>✅ Tested · 415 m³/h</sub><br>
<sub>Pet mode</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-vital200s">Guide</a> · <a href="https://amzn.to/4xMiJn1">Amazon</a></sub>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-everest-air"><img src="./docs/images/devices/levoit-everest-air.jpg" width="150" alt="Everest Air"></a><br>
<b><a href="./devices/levoit-everest-air">Everest Air</a></b><br>
<sub>✅ Tested · 612 m³/h</sub><br>
<sub>Vent louver, PM1.0/2.5/10, Turbo</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-everest-air">Guide</a> · <a href="https://link.amazon/B0hWvoUMh">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-eleva-300x"><img src="./docs/images/devices/levoit-eleva-300x.jpg" width="150" alt="Eleva 300X"></a><br>
<b><a href="./devices/levoit-eleva-300x">Eleva 300X</a></b><br>
<sub>✅ Tested on a XIAO C3 · 273 m³/h</sub><br>
<sub>PM1.0/2.5/10, quiet period, timer</sub><br>
<sub>🟧🟧⬜ Medium to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-eleva-300x">Guide</a> · <a href="https://link.amazon/B057hJduV">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-sprout"><img src="./docs/images/devices/levoit-sprout.jpg" width="150" alt="Sprout"></a><br>
<b><a href="./devices/levoit-sprout">Sprout</a></b><br>
<sub>🚧 Work in progress · 145 m³/h</sub><br>
<sub>White-noise audio (I2S MP3)</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-sprout">Guide</a> · <a href="https://amzn.to/4oAJs1n">Amazon</a></sub>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-vital-pet-pro"><img src="./docs/images/devices/levoit-vital-pet-pro.jpg" width="150" alt="Vital Pet Pro"></a><br>
<b><a href="./devices/levoit-vital-pet-pro">Vital Pet Pro</a></b><br>
<sub>✅ Tested, stock module and XIAO C3 · 251 m³/h</sub><br>
<sub>Self clean, TVOC, one EU unit on MCU 1.0.01</sub><br>
<sub>🟥⬜⬜ Hard to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-vital-pet-pro">Guide</a></sub>
</td>
</tr>
</table>

### Levoit humidifiers

The same approach applies: a Levoit humidifier is another `model:` of the <a href="./components/levoit/README.md"><code>levoit</code></a>
component. The status of each humidifier: [docs/humidifiers.md](./docs/humidifiers.md).

<table>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-superior-6000s"><img src="./docs/images/devices/levoit-superior-6000s.jpg" width="150" alt="Superior 6000S"></a><br>
<b><a href="./devices/levoit-superior-6000s">Superior 6000S</a></b><br>
<sub>🚧 Untested on hardware · 6 L · 500 mL/h</sub><br>
<sub>Evaporative, 9 fan speeds, target humidity, auto-dry</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-superior-6000s">Guide</a> · <a href="https://link.amazon/B0gWAbu66">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-lv600s"><img src="./docs/images/devices/levoit-lv600s.jpg" width="150" alt="LV600S"></a><br>
<b><a href="./devices/levoit-lv600s">LV600S</a></b><br>
<sub>🚧 Development · 6 L</sub><br>
<sub>Warm and cool mist, one EU unit on MCU 1.0.56</sub><br>
<sub>On <a href="./devices/levoit-lv600s/levoit-lv600s-shared_dev.yaml"><code>levoit</code>, <code>model: LV600S</code></a></sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash original ESP</sub><br>
<sub><a href="./devices/levoit-lv600s">Guide</a> · <a href="https://link.amazon/B05PReF5t">Amazon</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./docs/humidifiers.md"><img src="./docs/images/devices/levoit-dual200s.jpg" width="150" alt="Dual 200S"></a><br>
<b><a href="./docs/humidifiers.md">Dual 200S</a></b><br>
<sub>📋 Planned</sub><br>
<sub>Ultrasonic; YAML and teardown in <a href="https://github.com/tuct/levoit/issues/66">#66</a></sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🔵 Add ESP · 🟢 Flash (untried)</sub><br>
<sub><a href="./docs/humidifiers.md">Plan</a></sub>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-oasismist-450s"><img src="./docs/images/devices/levoit-oasismist-450s.jpg" width="150" alt="OasisMist 450S"></a><br>
<b><a href="./devices/levoit-oasismist-450s">OasisMist 450S</a></b><br>
<sub>✅ Tested on a XIAO C3 · 4.5 L</sub><br>
<sub>Warm and cool mist, RGB night light, one EU unit on MCU 1.0.21</sub><br>
<sub>On <a href="./devices/levoit-oasismist-450s/levoit-oasismist-450s_dev.yaml"><code>levoit</code>, <code>model: OASISMIST450S</code></a></sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash · 🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-oasismist-450s">Guide</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-classic-300s"><img src="./docs/images/devices/levoit-classic-300s.jpg" width="150" alt="Classic 300S"></a><br>
<b><a href="./devices/levoit-classic-300s">Classic 300S</a></b><br>
<sub>✅ Tested on a XIAO C3 · 6 L</sub><br>
<sub>Cool mist, night light, one EU unit on MCU 1.0.25</sub><br>
<sub>On <a href="./devices/levoit-classic-300s/levoit-classic-300s-c3.yaml"><code>levoit</code>, <code>model: CLASSIC300S</code></a></sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🔵 Add ESP</sub><br>
<sub><a href="./devices/levoit-classic-300s">Guide</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-neoclassic-650s"><img src="./docs/images/devices/levoit-neoclassic-650s.jpg" width="150" alt="NeoClassic 650S"></a><br>
<b><a href="./devices/levoit-neoclassic-650s">NeoClassic 650S</a></b><br>
<sub>✅ Tested on the original module · 6.2 L</sub><br>
<sub>Cool mist, white night light, two US units, one on MCU 1.0.05</sub><br>
<sub>On <a href="./devices/levoit-neoclassic-650s/levoit-neoclassic-650s_dev.yaml"><code>levoit</code>, <code>model: NEOCLASSIC650S</code></a></sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🟢 Flash original ESP</sub><br>
<sub><a href="./devices/levoit-neoclassic-650s">Guide</a></sub>
</td>
</tr>
</table>

<details>
<summary><b>Specs and comparison</b>: CADR, noise, disassembly effort</summary>

| Model | Methods | CADR (spec) | Noise | Disassembly | Comments |
|-------|---------|-------------|-------|-------------|----------|
| [Core 200S](./devices/levoit-core200s) | 🟢 / 🔵 | 167 m³/h | 24–48 dB | Easy | 3 speeds, no air-quality sensor |
| [Core 300S](./devices/levoit-core300s) | 🟢 / 🔵 | 214 m³/h | 24–50 dB | Easy | PM2.5 + Auto mode |
| [Core 400S](./devices/levoit-core400s) | 🟢 / 🔵 | 442 m³/h | 24–52 dB | Hard | 4 speeds |
| [Core 600S](./devices/levoit-core600s) | 🟢 / 🔵 | 641 m³/h | 26–54 dB | Hard | 4 auto modes |
| [Vital 100S](./devices/levoit-vital100s) | 🟢 / 🔵 | 221 m³/h | 23–52 dB | Easy | Pet mode; [detailed teardown](./devices/levoit-vital100s/README.md#2-disassembly) |
| [Vital 200S (Pro)](./devices/levoit-vital200s) | 🟢 / 🔵 | 415 m³/h | 23–58 dB | Easy | |
| [Everest Air](./devices/levoit-everest-air) | 🟢 / 🔵 | 612 m³/h | 24–56 dB | Easy | Vent louver, PM1.0/2.5/10, Turbo |
| [Sprout](./devices/levoit-sprout) | 🟢 / 🔵 | 145 m³/h | 22–47 dB | Easy | White-noise audio (I2S MP3) with [`levoit_audio`](./components/levoit_audio/README.md) |
| [Eleva 300X](./devices/levoit-eleva-300x) | 🟢 / 🔵 | 273 m³/h | 20–50 dB | Medium | Runs on a XIAO ESP32-C3 replacement (fan speed, PM/AQI confirmed); stock-module config untested |
| [Vital Pet Pro](./devices/levoit-vital-pet-pro) | 🟢 / 🔵 | 251 m³/h | — | Hard | Self clean, TVOC; tested on the stock module and on a XIAO ESP32-C3 |
| [LV-PUR 131S](./devices/levoit-lv131s/) | 🔴 | — | — | Medium | ESP12F → ESP32-C3, PM1003 → PM5003 |
| [LV-PUR 131](./devices/levoit-lv131/) | 🔴 | — | — | Medium | As above + temperature sensor |
| [Levoit Mini](./devices/levoit-mini) | 🔴 | 78 m³/h | 41.8–53.6 dBA | Easy | Custom PCB + 3D parts; original PCB bypassed, reversible |
| [Philips AC0650](./devices/philips-600-series) | 🔵 | 170 m³/h | 19–49 dB | Easy | Secure boot → replace module; no AQ sensor |
| [Philips AC0651](./devices/philips-600-series) | 🔵 | 170 m³/h | 19–49 dB | Easy | Adds PM2.5 (PM1003), allergen index, Auto mode |
| [Philips AC0951](./devices/philips-900-series) | 🔵 | — | — | Easy | MXCHIP module parked, ESP32-C3 added |
| [Philips AC0950](./devices/philips-900-series) | 🔵 | — | — | Easy | Untested; same protocol assumed as the AC0951, minus the PM sensor |

| Humidifier | Methods | Tank | Output (spec) | Disassembly | Comments |
|------------|---------|------|---------------|-------------|----------|
| [LV600S / LUH-A602S-WEUR](./devices/levoit-lv600s) | 🟢 | 6 L | — | Easy | Warm/cool mist, verified on one EU unit with MCU 1.0.56 |
| [Superior 6000S](./devices/levoit-superior-6000s) | 🟢 / 🔵 | 6 L | 500 mL/h | Easy | Untested on hardware; temperature + humidity sensors |
| [NeoClassic 650S / LUH-N651S-WUS](./devices/levoit-neoclassic-650s) | 🟢 | 6.2 L | — | Easy | Cool mist, white night light; runs on the original modules of two units, one with MCU 1.0.05 |
| Dual 200S (LUH-D302S) | 🔵 / 🟢 untried | — | — | Easy | Planned as `model: DUAL200S`, refer to [#66](https://github.com/tuct/levoit/issues/66) |

CADR, noise, tank and output are manufacturer specs. Disassembly is an approximate
estimate of the effort. Read the guide before you start.

</details>

### More Levoit: custom hardware

Older or non-smart models, rebuilt with a new controller. Each model has a full
build guide and YAML in this repository.

<table>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-lv131s"><img src="./docs/images/devices/levoit-lv131s.jpg" width="150" alt="LV-PUR 131S"></a><br>
<b><a href="./devices/levoit-lv131s">LV-PUR 131S</a></b><br>
<sub>🏠 Guide + YAML</sub><br>
<sub>ESP12F → ESP32-C3, PM1003 → PM5003</sub><br>
<sub>🟧🟧⬜ Medium to open</sub><br>
<sub>🔴 Custom HW</sub><br>
<sub><a href="./devices/levoit-lv131s">Guide</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-lv131"><img src="./docs/images/devices/levoit-lv131.jpg" width="150" alt="LV-PUR 131"></a><br>
<b><a href="./devices/levoit-lv131">LV-PUR 131</a></b><br>
<sub>🏠 Guide + YAML</sub><br>
<sub>As the 131S, plus a temperature sensor</sub><br>
<sub>🟧🟧⬜ Medium to open</sub><br>
<sub>🔴 Custom HW</sub><br>
<sub><a href="./devices/levoit-lv131">Guide</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/levoit-mini"><img src="./docs/images/devices/levoit-mini.jpg" width="150" alt="Levoit Mini"></a><br>
<b><a href="./devices/levoit-mini">Levoit Mini</a></b><br>
<sub>🏠 Guide + YAML · 78 m³/h</sub><br>
<sub>Custom PCB and 3D parts, reversible</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🔴 Custom HW</sub><br>
<sub><a href="./devices/levoit-mini">Guide</a> · <a href="https://amzn.to/4acovEh">Amazon</a></sub>
</td>
</tr>
</table>

Elsewhere:

- A [non-smart Core 300 with a defective PCB](https://www.reddit.com/r/homeassistant/comments/1rqz9gq/turned_a_broken_dumb_air_purifier_into_a_smart/),
  wired directly to an ESP32 (Reddit).
- [thennen/esp32_levoit_core_300](https://github.com/thennen/esp32_levoit_core_300):
  a XIAO ESP32-C6 in a non-smart Core 300. It presses the touch buttons and reads
  the speed. The panel continues to work.
- The [Core300-P](https://shop.silocitylabs.com/products/core300-p): a ready-made
  ESP32-C6 controller from Silo City Labs for the non-smart Core 300-P. Before you
  order, check the Intertek number on the back: 5014566 or 5030453.

### Levoit models not supported yet

These smart models do not have a guide or firmware here yet:

- **Air purifiers:** Eleva 500X, Eleva 500Z, Vital Pet, Core 300S Pro, LV-RH131S, LAP-C311S
- **Humidifiers:** Dual 200S (planned, [#66](https://github.com/tuct/levoit/issues/66)), Superior Studio 450S ([#239](https://github.com/tuct/levoit/issues/239)), NeoClassic 450S, 650S, Plus and Max, OasisMist 600S and 1000S, Sprout humidifier, Classic 200S, LV550SH, LUH-M102S

Model codes, FCC filings and board photos: [docs/missing-devices.md](./docs/missing-devices.md). Do you have one of these? Refer to [Adding a new device](./docs/adding-a-new-device.md).

### Philips

On the [`philips`](./components/philips/README.md) component.

<table>
<tr>
<td align="center" valign="top" width="33%">
<a href="./devices/philips-600-series"><img src="./docs/images/devices/philips-600-series.jpg" width="150" alt="600 series: AC0650, AC0651"></a><br>
<b><a href="./devices/philips-600-series">600 series: AC0650, AC0651</a></b><br>
<sub>✅ Tested · 170 m³/h</sub><br>
<sub>Secure boot, so add an ESP; the AC0651 adds PM2.5, allergen index, Auto</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🔵 Add ESP</sub><br>
<sub><a href="./devices/philips-600-series">Guide</a> · <a href="https://amzn.to/4vS5Ohs">AC0650</a> · <a href="https://amzn.to/4elkSyg">AC0651</a></sub>
</td>
<td align="center" valign="top" width="33%">
<a href="./devices/philips-900-series"><img src="./docs/images/devices/philips-900-series.jpg" width="150" alt="900 series: AC0951, AC0950"></a><br>
<b><a href="./devices/philips-900-series">900 series: AC0951, AC0950</a></b><br>
<sub>✅ AC0951 tested · ⚠️ AC0950 untested</sub><br>
<sub>PM2.5, allergen index, child lock, beep, sleep timer</sub><br>
<sub>🟩🟩🟩 Easy to open</sub><br>
<sub>🔵 Add ESP</sub><br>
<sub><a href="./devices/philips-900-series">Guide</a> · <a href="https://link.amazon/B0g6TbYbk">Amazon</a></sub>
</td>
</tr>
</table>

Many Philips / Versuni purifiers also work locally on stock firmware over
CoAP, with no flashing: [docs/philips-coap.md](./docs/philips-coap.md).

### Other brands

Projects by other people, listed so that you can find them. This repository does not maintain them.

| Model | Brand | Method | Project |
|-------|-------|--------|---------|
| Förnuftig | IKEA | 🔴 ESP added to a 3-speed fan | [Blog](https://edvoncken.net/2024/04/ikea-fornuftig-with-esphome/) · [ESP32-C6 build](https://github.com/horvathgergo/esp32c6-for-fornuftig) |
| Uppåtvind | IKEA | 🔴 ESP added to a desk purifier | [esphome-ikea-uppatvind](https://github.com/jonathonlui/esphome-ikea-uppatvind) |
| Mi Air Purifier 3 / 3H / 3C, Pro H, Smart 4 / 4 Lite / 4 Pro / Elite | Xiaomi | 🟢 Flashes the built-in ESP | [dhewg/esphome-miot](https://github.com/dhewg/esphome-miot), also other MIoT devices |

> [!TIP]
> **Do you have another purifier or humidifier that runs ESPHome?** Open a
> [pull request](https://github.com/tuct/levoit/pulls) or start a
> [discussion](https://github.com/tuct/levoit/discussions). In-repo components
> and external projects are both welcome.

<sub>[↑ Back to top](#readme-top)</sub>

## Get started

1. **Find your model** above.
2. **Open its guide.**
3. **Choose a route.**
   - 🟢 Flash the purifier's own ESP32. Back up the stock firmware first.
   - 🔵 Or add your own board and leave the original in place.
     The recommended modules are the [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link) and
     [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link).

   <table>
   <tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
   <tr>
   <td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="./docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
   <td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="./docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
   </tr>
   </table>

4. **Make the config.** In Home Assistant, use *Add device* in the
   [Levoit ESPHome](#home-assistant) integration. It builds a ready-to-flash
   config from the template of the model. You add a name and your Wi-Fi. Or start
   from the YAML in the device folder and the [component README](./components/levoit/README.md).

Every guide follows the same steps: build, disassembly, flash the original or
add your own ESP32, assembly. The [install guide](./docs/installing.md) has the
parts that all guides share.

<sub>[↑ Back to top](#readme-top)</sub>

## Home Assistant

<img src="./docs/images/logo/levoit-esphome-ha.svg" width="56" align="left" alt="Levoit ESPHome for Home Assistant logo">

**[Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)** is the
companion integration. It finds every device that runs the `levoit` or `philips`
component.

<br clear="left">

- **Updates**: a new release appears under *Settings → Updates*. *Install* compiles it and uploads it through the ESPHome Device Builder.
- **Add device**: builds a ready-to-flash config from a template. It supports the original ESP, a [XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link) or [ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link), or your own board.
- **Sidebar page**: shows every purifier as a card (power, mode, speed, PM2.5, AQI, CADR). Each device has a page with its settings and air quality history. A tab shows versions, channel and filter %.

[![Open your Home Assistant instance and open this repository in HACS](https://my.home-assistant.io/badges/hacs_repository.svg)](https://my.home-assistant.io/redirect/hacs_repository/?owner=tuct&repository=levoit-esphome-ha&category=integration)
or follow the [setup steps](https://github.com/tuct/levoit-esphome-ha#installation).

![The Levoit ESPHome sidebar page in Home Assistant: seven purifiers as cards, each with power, mode and speed buttons, PM2.5, AQI and CADR, and an Update chip](./docs/images/levoit-esphome-ha-overview.png)

<sub>[↑ Back to top](#readme-top)</sub>

## Matter and Apple Home

No Home Assistant? [@tadhglewis](https://github.com/tadhglewis) puts these
purifiers on Matter. This work uses the [shared protocol core](./docs/shared-core.md)
of the `levoit` component. You pair the purifiers with a QR code. No cloud and
no hub are necessary.

- **[levoit-matter](https://github.com/tadhglewis/levoit-matter)**: Matter
  firmware on the purifier's own ESP32, without ESPHome. It supports power, speed,
  Auto, filter life, air quality and Matter OTA updates. It runs on a Core 300S.
  It also builds for the other Core models, Vital, Everest Air, Sprout and
  Eleva 300X, but it has not run on that hardware yet.
- **[esphome-levoit-matter](https://github.com/tadhglewis/esphome-levoit-matter)**
  (work in progress): the same function with ESPHome and the `levoit` component,
  on a fork of esphome-matter. It runs on one Core 300S.

<sub>[↑ Back to top](#readme-top)</sub>

## Components

The ESPHome external components in this repository. Each component README gives
the supported models, the configuration reference and the change log.

| Component | Devices |
|-----------|---------|
| [`levoit`](./components/levoit/README.md) | Levoit air purifiers and the Superior 6000S humidifier ([compile tests](./components/levoit/tests)) |
| [`levoit_audio`](./components/levoit_audio/README.md) | White-noise audio on the Sprout |
| [`lv600s_humidifier`](./components/lv600s_humidifier/README.md) | The LV600S humidifier |
| [`philips`](./components/philips/README.md) | Philips / MUJI 600 and 900 series purifiers |

The wiring, teardown and example YAML for each device are in
[`devices/`](./devices/README.md), with one folder for each model.

## Related projects

Not mine, but worth a look:

- [targor/levoit_vital](https://github.com/targor/levoit_vital/?tab=readme-ov-file): Vital 200S and 200S Pro
- [mulcmu/esphome-levoit-core300s](https://github.com/mulcmu/esphome-levoit-core300s)
- [acvigue/esphome-levoit-air-purifier](https://github.com/acvigue/esphome-levoit-air-purifier)

Opening a Levoit: [video 1](https://www.youtube.com/watch?v=6wxHpUVcGFc) · [video 2, smaller models](https://www.youtube.com/watch?v=rAjLNR1jQkw)

## Contributing

Refer to [CONTRIBUTING.md](./CONTRIBUTING.md) for issues, pull requests, what CI
runs, and what a good contribution looks like. To add a model that is not in the
list, start with [docs/adding-a-new-device.md](./docs/adding-a-new-device.md).

- Change log: [CHANGELOG.md](./CHANGELOG.md) for the project, and the [levoit component change log](./components/levoit/README.md#change-log) for component releases
- Firmware updates from Home Assistant, prebuilt images and a way back to stock: [docs/firmware-updates.md](./docs/firmware-updates.md)

<sub>[↑ Back to top](#readme-top)</sub>
