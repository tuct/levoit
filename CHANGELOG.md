[← Back to the project README](./README.md)

# Change Log

Project-level changes. Component releases have their own log:
[levoit](./components/levoit/README.md#change-log).

### Unreleased

Changes merged since the last release are collected in
[`changelog.d/`](./changelog.d/), one file per pull request, and land here at
the next release. `python tools/changelog.py preview` shows them as they will
appear.

### 2027.01.01 (component 1.12.0)

* **Component [1.12.0](./components/levoit/README.md#change-log)**: the
  NeoClassic 650S humidifier is a new model, every purifier counts the filter
  life as the stock Vital firmware does, and timers run to the end. The Vital
  200S gets the sleep settings of the VeSync app, its panel filter reset and
  fixes from captures of the original module. The UART listener is a new tool
  for such captures.
* **Breaking, Vital 200S config**: selects replace "Sleep Fan Level (5=auto)",
  "Quick Clean Fan Level", "Daytime Fan Level" and "Daytime Fan Mode". Change
  the automations that use them
  ([#290](https://github.com/tuct/levoit/pull/290)). The "Error" entity is gone;
  the value was the air quality
  ([#280](https://github.com/tuct/levoit/pull/280)).

**Project**

* **New** · **Vital 200S**: capture of the display, light detection and child
  lock with the original module
  ([`display_light_lock.txt`](./devices/levoit-vital200s/uart/listener/display_light_lock.txt)),
  with the status tags in `LEVOIT_UART.md`
  ([#291](https://github.com/tuct/levoit/pull/291))
* **New** · **UART listener**:
  [`tools/uart-listener/`](./tools/uart-listener/README.md) records the MCU and
  ESP lines with a spare ESP32, RX only, with a start time for each frame and
  the lines since its start over Wi-Fi; record helpers write the capture to
  `devices/<model>/uart/listener/`
  ([#286](https://github.com/tuct/levoit/pull/286))
* **New** · **List of missing Levoit models**:
  [`docs/missing-devices.md`](./docs/missing-devices.md) compares the US and EU
  range with the supported models, with model codes and FCC filings; the FCC
  link for the Sprout air purifier now points to its own filing
  ([#282](https://github.com/tuct/levoit/pull/282))
* **Enhancement** · **List of missing Levoit models**: The
  [README](./README.md#levoit-models-not-supported-yet) names the smart Levoit
  models that are not supported yet, with a link to the full list
  ([#284](https://github.com/tuct/levoit/pull/284))
* **Fix** · **UART listener**: the history replay is paced to approximately 50
  lines/s, as a full history at approximately 160 lines/s lost blocks of 26 and
  39 lines over Wi-Fi; `record.py` keeps each line by its number, so a later
  replay or a second log (`--log` more than one time) fills a gap
  ([#289](https://github.com/tuct/levoit/pull/289))

**Levoit component**

* **Enhancement** · **Filter life**: on every purifier it is counted as the
  stock Vital firmware does (#272): the wear follows PM2.5, and the use time
  keeps it between the lifetime and 2/3 of it. The default lifetime is now 8
  months ([#279](https://github.com/tuct/levoit/pull/279))
* **Fix** · **Timer**: shows the last minute and goes to 0 at the end, on Core,
  Vital, Everest Air, Sprout and Eleva 300X; the Vital 200S shows the time left
  of a new timer
  ([`timer_and_reset.txt`](./devices/levoit-vital200s/uart/listener/timer_and_reset.txt))
  ([#292](https://github.com/tuct/levoit/pull/292))
* **Fix** · **Device guides**: the Vital 200S guide notes that a Vital 200S-P
  can have MCU TX on the pad adjacent to R18 (#245); the Superior 6000S page
  shows the LEH-S602S-WUS photos as the two sides of one board (#78)
  ([#269](https://github.com/tuct/levoit/pull/269))

**Levoit Core models**

* **Fix** · **Core 200S**: the answer to a `01 61 40` status query is decoded,
  so a config that sends this query gets the right state back after a command
  the MCU never got. The component does not send it by itself. Frames in
  [`startup.txt`](./devices/levoit-core200s/uart/startup.txt)
  ([#271](https://github.com/tuct/levoit/pull/271)); the ESP now answers each
  MCU frame with the same ACK as the stock firmware: type `52`, the MCU's
  sequence and a trailing `01`, in place of `12` with byte 4 `FF`. Frames in
  [`startup.txt`](./devices/levoit-core200s/uart/startup.txt) (#274)
  ([#275](https://github.com/tuct/levoit/pull/275))

**Levoit Vital models**

* **New** · **Eleva 300X**: decoded frames of the other 18 Logic 2 captures, one
  `.txt` file adjacent to each `.sal` in
  [`devices/levoit-eleva-300x/uart/saleae/`](./devices/levoit-eleva-300x/uart/saleae/),
  so the frames can be read without Logic 2
  ([#283](https://github.com/tuct/levoit/pull/283))
* **New** · **Air quality sensor**: the Vital 200S and Eleva 300X get
  `air_quality_percent`, TLV `0A`: 100 in clean air, falling as PM2.5 rises. It
  is no sensor error, so the Vital 200S stops reporting "Sensor Error" (#272)
  ([#280](https://github.com/tuct/levoit/pull/280))
* **Enhancement** · **Vital 200S custom sleep mode**: white noise stage, fan
  speeds and daytime work mode as selects, and timers in 1 min steps, as in the
  VeSync app
  ([`cmd_from_app_2.txt`](./devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt)).
  The selects replace the sleep, quick clean and daytime level numbers and
  Daytime Fan Mode ([#290](https://github.com/tuct/levoit/pull/290))
* **Enhancement** · **Vital 200S Pro stock firmware notes**: the command table
  names the factory, test, status query and filter LED commands from the
  decompile in #272, and marks which of them a capture shows
  ([findings](./docs/STOCK_FIRMWARE_FINDINGS.md#33-identified-key--cmd-mappings))
  ([#278](https://github.com/tuct/levoit/pull/278))
* **Fix** · **Vital 200S**: ACKs use `04 00` and the MCU's sequence, as in all
  37 stock ACKs of
  [`boot.txt`](./devices/levoit-vital200s/uart/listener/boot.txt), recorded with
  the original module (#274) ([#287](https://github.com/tuct/levoit/pull/287));
  the filter reset on the panel (`02 05 55 {03 01 00}`) now resets the filter
  life, as on the Eleva 300X and the Vital Pet Pro. Frame at 755.4 s of
  [`filter_reset_from_device.txt`](./devices/levoit-vital200s/uart/listener/filter_reset_from_device.txt)
  ([#288](https://github.com/tuct/levoit/pull/288))
* **Fix** · **Eleva 300X**: ACKs use `04 00` and the MCU's sequence, a report's
  ACK the sequence of the last MCU command, as in all 349 stock ACKs of
  [`filter_reset.txt`](./devices/levoit-eleva-300x/uart/saleae/filter_reset.txt)
  (#274) ([#281](https://github.com/tuct/levoit/pull/281))
* **Fix** · **Vital 100S / 200S status**: the Vital 200S display switch follows
  the display setting (TLV `07`), so it no longer turns off in sleep mode
  ([baseline](./docs/MCU_2.0.0_baseline.md)). On both models, a PM2.5 of
  `0xFFFF` keeps the last reading (#272)
  ([#276](https://github.com/tuct/levoit/pull/276))

**Levoit humidifiers**

* **New** · **NeoClassic 650S**: add `model: NEOCLASSIC650S` (LUH-N651S, MCU
  1.0.05) for the original module: mist 1–5, target humidity, night light,
  display, timer, from the stock ESP firmware and [MCU
  frames](./devices/levoit-neoclassic-650s/uart/)
  ([#277](https://github.com/tuct/levoit/pull/277))

### 2026.12.23 (component 1.11.0)

* **Component [1.11.0](./components/levoit/README.md#change-log)**: the component
  builds on ESPHome 2026.12 again, the Vital Pet Pro gets auto clean, and the
  Superior 6000S gets the fixes from discussion #78 and a Fan Output sensor;
  the documentation site moves to Starlight, and the guides and references use
  Simplified Technical English.

**Project**

* **New** · **Documentation site**:
  [tuct.github.io/levoit](https://tuct.github.io/levoit/) is a Starlight site
  built from the repo's markdown, with a menu by device, search and a home page
  of the devices, in place of the Jekyll theme; plans and drafts stay on GitHub
  ([#242](https://github.com/tuct/levoit/pull/242))
* **Enhancement** · **Reference documents in Simplified Technical English**: the
  MCU 2.0.0 baseline, the stock firmware findings and the shared-core and
  humidifier plans use short sentences, active voice and STE words, with the
  same headings, hex, offsets and evidence wording
  ([#259](https://github.com/tuct/levoit/pull/259)); LEVOIT_UART.md and the
  device protocol and hardware notes use short sentences, active voice and STE
  words, with the same hex, offsets, captures and evidence wording
  ([#260](https://github.com/tuct/levoit/pull/260)); the Philips protocol notes,
  the CoAP page and the Philips component README use short sentences, active
  voice and STE words, with the same datapoints, hex and evidence wording
  ([#261](https://github.com/tuct/levoit/pull/261)); the component READMEs,
  CONTRIBUTING.md and the Logic 2, test and site READMEs use short sentences,
  active voice and STE words; the released change log is unchanged
  ([#262](https://github.com/tuct/levoit/pull/262))
* **Enhancement** · **FCC internal photos**: the README now says to check the
  FCC filing of a unit before opening it, and names the newer Levoit grantee
  `2AB22`, with the Eleva 300X filing
  [`2AB22-LAPC341S`](https://fccid.io/2AB22-LAPC341S) from discussion #245
  ([#257](https://github.com/tuct/levoit/pull/257))
* **Enhancement** · **Device guides in Simplified Technical English**: the
  LV-PUR131, LV-PUR131S and Mini guides and the device index use short
  sentences, one action per numbered step and STE words, with the same headings,
  links and facts ([#252](https://github.com/tuct/levoit/pull/252)); the Philips
  600 and 900 series guides use short sentences, one action per numbered step
  and STE words, with the same headings, links, test status and facts
  ([#253](https://github.com/tuct/levoit/pull/253)); the Core 200S, 300S, 400S
  and 600S guides use short sentences, one action per numbered step and STE
  words, with the same headings, links, test status and facts
  ([#254](https://github.com/tuct/levoit/pull/254)); the Superior 6000S,
  OasisMist 450S, Classic 300S and LV600S guides use short sentences, one action
  per numbered step and STE words, with the same headings, links, test status
  and facts ([#255](https://github.com/tuct/levoit/pull/255)); the Vital 100S,
  Vital 200S, Everest Air, Sprout, Eleva 300X and Vital Pet Pro guides use short
  sentences, one action per numbered step and STE words, with the same headings,
  links, test status and facts ([#256](https://github.com/tuct/levoit/pull/256))
* **Enhancement** · **User guides in Simplified Technical English**: the README,
  the install, capture, new-device and firmware-update guides use short
  sentences, one action per numbered step and STE words, with the same headings,
  links and facts ([#251](https://github.com/tuct/levoit/pull/251))
* **Fix** · **Documentation site**: the "Edit page" links open the page's own
  file on GitHub, the home page has a title that says what it is, and shared
  links show a preview picture ([#243](https://github.com/tuct/levoit/pull/243))

**Levoit component**

* **Fix** · **Builds on ESPHome 2026.12**: the light platform (Sprout LED ring,
  OasisMist night light) failed to compile on 2026.12, which declares
  `add_effects()` only with `USE_LIGHT_EFFECTS`; the platform now sets it for
  the Breathing effect ([#249](https://github.com/tuct/levoit/pull/249))

**Levoit Core models**

* **Fix** · **Core 200S original ESP32 pins**: The Core 200S configs for the
  original ESP32 now use rx GPIO16 / tx GPIO17, which every unit flashed on its
  own module has needed (#60, #240); the old GPIO17 / GPIO16 came from a XIAO
  install ([#241](https://github.com/tuct/levoit/pull/241))

**Levoit Vital models**

* **New** · **Vital Pet Pro auto clean**: off, every day at a set time, or at
  that time once a set % of the filter is used since the last clean, run on the
  ESP as the stock ESP does; no capture shows the setting reaching the MCU, only
  start and pause (session14) ([#236](https://github.com/tuct/levoit/pull/236))
* **Fix** · **Vital 200S guide**: the RX and TX pad text uses the MCU-side names
  of the diagrams (the pad by R18 is MCU RX, to TX of the new ESP32); the old
  wording read as TX to TX and made a Vital 200S-P owner swap the lines (#245)
  ([#266](https://github.com/tuct/levoit/pull/266))

**Levoit humidifiers**

* **Enhancement** · **Superior 6000S**: the device page lists the three units
  from #78, with the board photos and J1 flashing steps of the LEH-S602S-WUS,
  and notes that water_tank_empty is also on while the tank is out
  ([#263](https://github.com/tuct/levoit/pull/263)); New Fan Output sensor
  (`type: fan_output`, status tag 0x0C): the fan level the MCU runs now, 0 when
  Humidity or Smart mode idles, where the fan entity shows 1
  (capture_2.0.11.txt) ([#267](https://github.com/tuct/levoit/pull/267))
* **Fix** · **Superior 6000S**: decode status tag `0x1F` as Auto Dry (Water
  Empty) so the switch reflects MCU state, backed by the LEH-S601S-WCA / MCU
  2.0.11 capture
  ([`capture_2.0.11.txt`](./devices/levoit-superior-6000s/uart/capture_2.0.11.txt))
  ([#246](https://github.com/tuct/levoit/pull/246)); send the five zero-timer
  frames at 1-second intervals on expiry instead of waiting 60 seconds each, so
  the timer clears and powers off in ~5 seconds rather than 5 minutes late
  (discussion #78) ([#247](https://github.com/tuct/levoit/pull/247)); drive
  `filter_low` from MCU filter life (tag `0x17` < 5%) instead of the ESP CADR
  estimate, and send the MCU filter reset command (`02 44 55`,
  `protocol_sheet_1.0.5.txt` c21) from the reset filter stats button
  ([#248](https://github.com/tuct/levoit/pull/248)); the configs drop "Filter
  Life %" and "Filter Months", an air-purifier CADR estimate that measures
  nothing on the wick and can disagree with "Filter Life (MCU)"; delete the two
  unavailable entities in Home Assistant after the update
  ([#258](https://github.com/tuct/levoit/pull/258)); Humidity Target offers
  30–80 % in 1 % steps, not 0–1000 without a unit, and five entities get an id
  so packages such as an MQTT humidifier can extend them (#78)
  ([#264](https://github.com/tuct/levoit/pull/264))

### 2026.12.04 (component 1.10.0)

* **Component [1.10.0](./components/levoit/README.md#change-log)**: the Vital
  Pet Pro joins as a model, on its stock ESP32-C3 or an added XIAO, with its
  guide and wiring diagrams; the device guides show smaller photos.

**Project**

* **Enhancement** · **Device guides**: photos in the device READMEs show at 420
  px, pairs side by side, as in the Vital Pet Pro guide, so a guide no longer
  scrolls through full-width photos; wiring diagrams stay full width
  ([#234](https://github.com/tuct/levoit/pull/234))
* **Enhancement** · **Project README**: links thennen's XIAO ESP32-C6 mod for
  the non-smart Core 300, which presses the original touch buttons
  ([#230](https://github.com/tuct/levoit/pull/230))
* **Enhancement** · **Other projects**: the README links
  [thennen/esp32_levoit_core_300](https://github.com/thennen/esp32_levoit_core_300),
  a XIAO ESP32-C6 added to the non-smart Core 300
  ([#228](https://github.com/tuct/levoit/pull/228))

**Levoit Vital models**

* **New** · **Vital Pet Pro**: guide with disassembly photos, flashing the stock
  ESP32-C3 over J10, and the protocol decoded from 25 UART captures of an EU
  unit (LAP-P501S-WEU, MCU 1.0.01):
  [`devices/levoit-vital-pet-pro`](./devices/levoit-vital-pet-pro/README.md)
  ([#231](https://github.com/tuct/levoit/pull/231))
* **Enhancement** · **Wiring diagrams**: add-ESP (XIAO C3 and S3) and flash
  diagrams for the Vital Pet Pro, J10 from its labelled front; its guide says
  ESPHome runs on the stock module and a XIAO C3, and keeps board photos and
  notes in PROTOCOL.md ([#233](https://github.com/tuct/levoit/pull/233))

### 2026.12.02 (component 1.9.0)

* **Component [1.9.0](./components/levoit/README.md#change-log)**: three
  humidifiers join as models, the Classic 300S, the OasisMist 450S and the
  LV600S, the Superior 6000S gets fixes for its speeds, modes and MCU 1.0.9,
  and filter life is counted in speed-weighted seconds.

**Project**

* **New** · **Add your own ESP32 on the Sprout and LV600S**: the Sprout gets a
  XIAO ESP32-S3 config and the LV600S XIAO ESP32-C3 and S3 configs, with wiring
  from the Sprout pad photos and the LV600S HARDWARE.md; they compile, not yet
  run on hardware ([#195](https://github.com/tuct/levoit/pull/195))
* **New** · **Add device content**: `devices/onboarding.json` gives the Levoit
  ESPHome integration's Add device page a photo, status, spec and short notes
  per device, taken from the README gallery and checked in CI
  ([#185](https://github.com/tuct/levoit/pull/185))
* **New** · **Change log**: release entries are laid out by where a change lands
  (project, the Levoit component or one of its model families, LV600S, Philips)
  and what it is (new, enhancement, fix); a fragment carries both tags and one
  sentence, so the release step summarises and groups on its own
  ([#172](https://github.com/tuct/levoit/pull/172))
* **Enhancement** · **Logo**: a teal chip with the letters LE replaces the house
  in the README, the social preview and the integration's icons, as the house
  was close to Home Assistant's own logo
  ([#222](https://github.com/tuct/levoit/pull/222))
* **Enhancement** · **Add device content**: model codes per device in
  `devices/onboarding.json`, so the Levoit ESPHome integration shows each
  device's photo on its sidebar page and dashboard cards
  ([#188](https://github.com/tuct/levoit/pull/188)); per device the guide's
  disassembly, flash, add-ESP and assembly sections, and for the OasisMist 450S
  wiring diagrams on its board photo, drawn by `tools/wiring_diagrams.py`, for
  Add device to link by the chosen ESP
  ([#207](https://github.com/tuct/levoit/pull/207))
* **Enhancement** · **Device guides**: every install-your-own-ESP section
  recommends the Seeed XIAO ESP32-S3 and C3 with store links, and points to Add
  device in the Levoit ESPHome integration for a ready-made config from the
  model's template ([#180](https://github.com/tuct/levoit/pull/180)); every
  Levoit and Philips guide follows one order (build with Home Assistant or by
  hand, disassembly, flash the original or add your own ESP32, assembly), the
  shared steps are in [docs/installing.md](./docs/installing.md), and protocol
  notes move to each folder's `PROTOCOL.md`
  ([#189](https://github.com/tuct/levoit/pull/189)); every add-your-own-ESP
  section shows the Seeed XIAO ESP32-S3 and C3 from the top, and the pins that
  model's configs use, seen from below with RX and TX marked; the README shows
  both boards in Get started ([#204](https://github.com/tuct/levoit/pull/204));
  the install guide shows the XIAO ESP32-C3 and S3 under Choosing a route and
  all their pads from below under Wire it in, and the component READMEs, the
  LV131S and the Mini show the board they link to
  ([#205](https://github.com/tuct/levoit/pull/205)); the XIAO ESP32-S3 and C3
  images sit in a table, a column per board with its name as the header and its
  pin view under its top view ([#206](https://github.com/tuct/levoit/pull/206))
* **Enhancement** · **Project README**: the README opens with the new Levoit
  ESPHome logo and shows every device as a photo card, Levoit first, then custom
  builds, Philips and other brands, with a short Home Assistant section
  ([#182](https://github.com/tuct/levoit/pull/182)); the humidifier gallery
  shows the LV600S product photo
  ([#187](https://github.com/tuct/levoit/pull/187))
* **Fix** · **Photos**: no GPS data in the device photos: the EXIF of 49 photos
  (Vital 100S, Philips 600 series, Everest Air, Core 400S) is blanked, the
  pictures are unchanged, and CI now refuses an image with GPS data
  ([#223](https://github.com/tuct/levoit/pull/223)); the short videos a phone
  had attached to 16 photos (Philips 600 series, Everest Air, Vital 100S) are
  gone, 40 MB less in the checkout; the pictures are unchanged
  ([#224](https://github.com/tuct/levoit/pull/224))
* **Fix** · **Sprout build**: levoit-sprout.yaml builds again on ESPHome 2026.6
  and 2026.11: minimum_chip_revision moves under framework: advanced, and
  levoit_audio adds its IDF components and include path itself and, on 2026.11's
  native ESP-IDF toolchain, has ESP-IDF build the sound image
  ([#194](https://github.com/tuct/levoit/pull/194))
* **Fix** · **Philips 900 series**: the file list no longer calls the UART
  sniffer the only flashable config: it is for capturing the MCU link, and the
  AC0950 and AC0951 board configs are the ones to flash
  ([#191](https://github.com/tuct/levoit/pull/191)); the file list adds the
  AC0950 XIAO ESP32-S3 config and the two builder files, and the CoAP route no
  longer reads as a stopgap until ESPHome works
  ([#192](https://github.com/tuct/levoit/pull/192))
* **Fix** · **Levoit Mini**: the guide says the schematic's XIAO ESP32C3 symbol
  stands for the XIAO ESP32-S3 the BOM and YAML use (same footprint), with a
  table of the nets by D-pin and their S3 GPIOs
  ([#190](https://github.com/tuct/levoit/pull/190))
* **Fix** · **LV-PUR131 config**: the fallback hotspot reads the
  `wifi_ap_password` secret like every other device (it read `ap_password`), and
  the folder gets a `secrets-example.yaml`; rename the secret in an existing
  `secrets.yaml` ([#189](https://github.com/tuct/levoit/pull/189))
* **Fix** · **Project README**: the Everest Air Amazon link reaches the product
  again (the old one only opened the amazon.com home page), and the Eleva 300X,
  Superior 6000S, LV600S and Philips 900 cards get one
  ([#186](https://github.com/tuct/levoit/pull/186))

**Levoit component**

* **New** · **Device hardware notes**: the READMEs name the MCU: SinOne
  SC95F8616P (8051) on the Core 200S/300S/400S, Chipsbank CBM7?32FLQ16 on the
  Vital 100S, and a Cortex-M0+ on the Eleva 300X, read from its MCU update
  image; background for [#177](https://github.com/tuct/levoit/issues/177)
  ([#179](https://github.com/tuct/levoit/pull/179))
* **Enhancement** · **Filter life**: is counted in speed-weighted seconds on
  every loop pass instead of whole cubic metres once a minute, and saved once
  per hour of wear and at shutdown instead of every minute; an existing counter
  is converted once at the first boot, so no filter jumps back to 100 %
  ([#175](https://github.com/tuct/levoit/pull/175))
* **Enhancement** · **Towards one protocol core for ESPHome and Matter**
  ([#147](https://github.com/tuct/levoit/issues/147)): `LevoitDevice` exposes
  per-model capabilities (`speed_count`, `has_auto`, `has_air_quality`,
  `display_name`) and `set_filter_percent`, so a firmware that is not ESPHome
  reads them instead of keeping its own table. No change for ESPHome
  ([#173](https://github.com/tuct/levoit/pull/173))

**Levoit Core models**

* **Enhancement** · **Wiring diagrams**: add-ESP (XIAO C3 and S3) and flash
  diagrams on the Core 300S board photos, and section 4 names the supply: 5 V
  from U3, or 3.3 V from the header
  ([#210](https://github.com/tuct/levoit/pull/210)); add-ESP (XIAO C3 and S3)
  and flash diagrams on the Core 600S board photos
  ([#211](https://github.com/tuct/levoit/pull/211)); add-ESP (XIAO C3 and S3)
  and flash diagrams on the Core 200S board photo; the flash one runs the board
  from a 5 V supply on ISP1, and section 4 names the TXD/RXD pads by R31/R32
  ([#215](https://github.com/tuct/levoit/pull/215)); add-ESP (XIAO C3 and S3)
  and flash diagrams on kocy33's Core 400S V1.2 board photos, with close-ups of
  TP33/TP29 and J4 ([#216](https://github.com/tuct/levoit/pull/216))

**Levoit Vital models**

* **Enhancement** · **Wiring diagrams**: add-ESP (XIAO C3 and S3) and flash
  diagrams on the Eleva 300X board photo
  ([#212](https://github.com/tuct/levoit/pull/212)); add-ESP (XIAO C3 and S3)
  and flash diagrams on the Vital 100S pinout photo, and a note that the photo's
  GPIO 16/17 pad labels are module pins 27/28 (IO18/IO19)
  ([#213](https://github.com/tuct/levoit/pull/213)); add-ESP (XIAO C3 and S3)
  and flash diagrams on the Everest Air board photo, with close-ups of the power
  and UART pads; TP33 is the MCU's TX, as the working XIAO C3 is wired
  ([#214](https://github.com/tuct/levoit/pull/214)); add-ESP (XIAO C3 and S3)
  and flash diagrams on a Vital 200S module-side photo, the board version, and
  the 5 V pin of the MCU's programming header named
  ([#217](https://github.com/tuct/levoit/pull/217))
* **Fix** · **Everest Air on a Seeed XIAO ESP32-S3**: wiring notes name pad D4
  (RX) from TP33 and D5 (TX) to TP82, as the C3 config running on a working unit
  is wired; the GPIOs are unchanged
  ([#209](https://github.com/tuct/levoit/pull/209))
* **Fix** · **Everest Air debug header**: pads listed in their silkscreen order,
  TXD0, RXD0, GND, 3.3V, IO0, EN, instead of the Vital header's pin order, as
  [`uart_connected.jpg`](./devices/levoit-everest-air/images/uart_connected.jpg)
  shows ([#208](https://github.com/tuct/levoit/pull/208))

**Levoit humidifiers**

* **New** · **Classic 300S**: add `model: CLASSIC300S` (EU, MCU 1.0.25): fan
  with mist 1–9 and Manual/Sleep/Auto, target humidity, night light, display,
  auto-off and an ESP-side timer, built from [the UART
  captures](./devices/levoit-classic-300s/uart/)
  ([#225](https://github.com/tuct/levoit/pull/225)); the guide and the XIAO C3 /
  S3 wiring diagrams show a divider (10 kΩ, 22 kΩ + 4.7 kΩ) in front of the
  XIAO's RX: the MCU TX line idles at 3.97 V, above the ESP32's 3.6 V
  ([#226](https://github.com/tuct/levoit/pull/226))
* **New** · **OasisMist 450S**: first UART captures of the EU LUH-O451S-WEU (MCU
  1.0.21, 9600 baud): app commands, boot, panel buttons and tank, with the
  status and command decode in [the capture
  notes](./devices/levoit-oasismist-450s/uart/)
  ([#196](https://github.com/tuct/levoit/pull/196)); add `model: OASISMIST450S`
  (EU LUH-O451S-WEU, MCU 1.0.21): fan with mist 1–9 and Manual/Auto, RGB night
  light, target humidity, warm mist, display, auto-off and an ESP-side timer,
  built from [the UART captures](./devices/levoit-oasismist-450s/uart/)
  ([#197](https://github.com/tuct/levoit/pull/197))
* **New** · **Superior 6000S**: MCU 1.0.5 captures from Jyers' protocol sheet
  ([#10](https://github.com/tuct/levoit/issues/10)): stock-app commands, panel
  timer and 38 status reports in
  [`protocol_sheet_1.0.5.txt`](./devices/levoit-superior-6000s/uart/protocol_sheet_1.0.5.txt),
  replayed in the host tests ([#193](https://github.com/tuct/levoit/pull/193))
* **Enhancement** · **Classic 300S**: works on hardware: an EU unit (MCU 1.0.25)
  runs the component on an added Seeed XIAO ESP32-C3; guide, gallery card and
  Add device status say so, the S3 config and the original ESP stay untested
  ([#227](https://github.com/tuct/levoit/pull/227))
* **Enhancement** · **Wiring diagrams**: add-ESP (XIAO C3 and S3) and flash
  diagrams on the LV600S board photo; the flash one runs the board from a 5 V
  supply on CN1 ([#218](https://github.com/tuct/levoit/pull/218))
* **Enhancement** · **OasisMist 450S**: Device Builder files and Add device
  templates for the original ESP32-SOLO-1C, a XIAO ESP32-C3 and a XIAO ESP32-S3,
  with the cleaning reminder folded into `common.yaml` and its interval a
  *Cleaning Interval* number ([#200](https://github.com/tuct/levoit/pull/200));
  tested on hardware: an EU LUH-O451S-WEU (MCU 1.0.21) runs the component on an
  added Seeed XIAO ESP32-C3; guide, gallery card and Add device status say so,
  the S3 config and the original ESP stay untested
  ([#201](https://github.com/tuct/levoit/pull/201)); the guide says the control
  board is clipped into the front cover, left and right (unclip it to take it
  out, press it in until both clips hold), and to tape the added wires to the
  back of the board, clear of the screw posts
  ([#203](https://github.com/tuct/levoit/pull/203))
* **Fix** · **Superior 6000S**: the fan entity offers speeds 1 to 9, as the
  README always said; it had 4, and clamped the speeds 5 to 9 the MCU reports to
  4 ([#174](https://github.com/tuct/levoit/pull/174)); Send commands in order
  ([mode_speed.txt](devices/levoit-superior-6000s/uart/mode_speed.txt), §06),
  report MCU 1.0.9 power
  ([power.txt](devices/levoit-superior-6000s/uart/power.txt)), fix Dry
  state/level/time ([drying.txt](devices/levoit-superior-6000s/uart/drying.txt))
  ([#176](https://github.com/tuct/levoit/pull/176)); Stop repeated status pushes
  on MCU 1.0.9 by acknowledging with protocol 02; [before/after
  capture](devices/levoit-superior-6000s/uart/status_acks.txt)
  ([#183](https://github.com/tuct/levoit/pull/183)); the fan offers the Humidity
  preset, Auto Profile (50%/55%) and Humidity Mode (Smart/Fan) get their two
  options, and the timer number is in hours (0–12 h) as the code always read it;
  found in [#78](https://github.com/tuct/levoit/discussions/78)
  ([#184](https://github.com/tuct/levoit/pull/184))

**LV600S component**

* **New** · **LV600S on the shared core**: Add `model: LV600S` with a fan
  entity, MCU-confirmed controls and timer feedback based on the [LV600S UART
  captures](./devices/levoit-lv600s/uart/)
  ([#181](https://github.com/tuct/levoit/pull/181))

**Philips component**

* **Enhancement** · **Wiring diagrams**: add-ESP (XIAO C3 and S3) diagrams on
  the annotated AC0650 board photo
  ([#219](https://github.com/tuct/levoit/pull/219)); add-ESP (XIAO C3 and S3)
  diagrams on the annotated MXCHIP photo, pad C straight to GND
  ([#220](https://github.com/tuct/levoit/pull/220))

### 2026.11.27 (component 1.8.0)

* **Component [1.8.0](./components/levoit/README.md#change-log)**: the
  protocol core stands on its own, the Core 300S `01 32 40` status is fully
  supported, and the LV600S humidifier arrives as a development component.

**Project**

* **New** · **Change log fragments**: one file per PR under `changelog.d/`,
  assembled at release, so open PRs stop conflicting; [AGENTS.md](./AGENTS.md)
  and a PR template ([#156](https://github.com/tuct/levoit/pull/156))
* **New** · **Core plasma** (`01 E8 A5`) documented in
  [LEVOIT_UART.md](./LEVOIT_UART.md#plasma-01-e8-a5), not used yet ([#144](https://github.com/tuct/levoit/pull/144))

**Levoit component**

* **New** · **One protocol core for ESPHome and Matter**
  ([#147](https://github.com/tuct/levoit/issues/147)): `LevoitDevice` holds
  the whole MCU protocol (framing, decoding, commands, timers, filter tracking,
  LEDs) in namespace `levoit`, builds without ESPHome, and ships as an ESP-IDF
  component that [levoit-matter](https://github.com/tadhglewis/levoit-matter)
  runs on. The ESPHome component is a shell around it; nothing changes in Home
  Assistant. A YAML lambda that spelled out `esphome::levoit::` needs
  `esphome::levoit_component::` ([#155](https://github.com/tuct/levoit/pull/155), [#157](https://github.com/tuct/levoit/pull/157), [#158](https://github.com/tuct/levoit/pull/158), [#163](https://github.com/tuct/levoit/pull/163), [#170](https://github.com/tuct/levoit/pull/170))
* **Enhancement** · **Auto mode room size** (Core 300S / 400S / 600S, Vital
  100S / 200S): one number to set, applied at once; the reported value moves to
  *Diagnostic*; the Core 600S limit is 147 m² and the Vital 100S rounds to
  whole m² ([#137](https://github.com/tuct/levoit/pull/137), [#154](https://github.com/tuct/levoit/pull/154))
* **Fix** · **UART frame handling**: both length bytes decoded, impossible and
  truncated frames dropped, long bursts survive; Core 600S and Vital 100S echo
  the sequence in ACKs and reject error frames ([#153](https://github.com/tuct/levoit/pull/153))
* **Fix** · **Status dedup**: a 32-bit fingerprint; before, one changed push in
  256 was skipped as unchanged ([#165](https://github.com/tuct/levoit/pull/165)). A command the MCU did not carry out
  no longer sticks on the entity ([#166](https://github.com/tuct/levoit/pull/166))

**Levoit Core models**

* **New** · **Core 300S on the `01 32 40` status** (LAP-C302S-WGC, MCU 1.0.0):
  decoded and requested at boot, filter reset from the panel, new
  `power_button_held` binary sensor on Core models ([#140](https://github.com/tuct/levoit/pull/140), [#141](https://github.com/tuct/levoit/pull/141), [#142](https://github.com/tuct/levoit/pull/142), [#143](https://github.com/tuct/levoit/pull/143)).
  Capture in
  [`status_32_40.txt`](./devices/levoit-core300s/uart/status_32_40.txt)
* **Enhancement** · **Filter LED** (300S / 400S / 600S): lit under 5 % filter
  life, off otherwise; the boot blink is gone, the Core 200S keeps it off
  ([#168](https://github.com/tuct/levoit/pull/168))
* **Fix** · **Core 300S on the `01 32 40` status**: Display reads off in Sleep
  and while off ([#148](https://github.com/tuct/levoit/pull/148)); speed reads the running speed in Sleep ([#151](https://github.com/tuct/levoit/pull/151))

**Levoit humidifiers**

* **New** · **Plan** for every Levoit humidifier as a `model:` of the
  component, in [`docs/humidifiers.md`](./docs/humidifiers.md); Home
  Assistant's `humidifier` entity cannot come from ESPHome yet
  ([#159](https://github.com/tuct/levoit/pull/159), [#164](https://github.com/tuct/levoit/pull/164))
* **Enhancement** · **Statistics**: Superior 6000S humidity, temperature and MCU
  filter life get `state_class: measurement` and their units, as do the Philips
  filter sensors ([#138](https://github.com/tuct/levoit/pull/138))

**LV600S component**

* **New** · **LV600S** (LUH-A602S-WEUR): local ESPHome support as the
  `lv600s_humidifier` development component, with an original-ESP32 example
  and a wiring and protocol guide ([#152](https://github.com/tuct/levoit/pull/152))

### 2026.11.23 (component 1.7.3)

* **Component [1.7.3](./components/levoit/README.md#change-log)**: the
  `philips` UART check moves to config validation, ahead of ESPHome 2027.3.0
  ([#129](https://github.com/tuct/levoit/pull/129)); `levoit` code unchanged
* **Eleva 300X runs on real hardware**: first install with a replacement Seeed
  XIAO ESP32-C3 (RX GPIO5 = D3 / TX GPIO4 = D2 on the stock module's MCU link), fan speed
  and PM / AQI confirmed. The stock-module config is still untested. The guide
  now has the disassembly steps, the board pins labelled, the wiring at both
  ends and where the XIAO goes ([#135](https://github.com/tuct/levoit/pull/135))
* **Superior 6000S on its stock ESP32-C3-SOLO-1**: the configs used `esp32dev`
  with GPIO16 / GPIO17, a guess carried over from the purifiers. They now use
  the C3 module with the MCU link on GPIO18 / GPIO19, as egoleos confirmed on an
  LEH-S601S-WUS ([#78](https://github.com/tuct/levoit/discussions/78)); DIO
  flash, the log on UART0, ESPHome 2026.6.0 or newer. The README has the
  flashing steps (GPIO9 low for download mode)
  ([#128](https://github.com/tuct/levoit/pull/128))
* **Seeed XIAO ESP32-S3 configs for the remaining models**: Everest Air,
  Superior 6000S, Eleva 300X, Philips 600 series (AC0650) and 900 series
  (AC0950), with builder files and Add device templates. Everest Air keeps the
  GPIO numbers of its XIAO C3 config; the Philips configs keep the XIAO C3's
  pads (GPIO20 / GPIO21 / GPIO10 are not on the XIAO S3). All untested on
  hardware so far. Philips builder files are named `…-builder-s3.yaml` like the
  Levoit ones ([#127](https://github.com/tuct/levoit/pull/127))
* **Seeed XIAO ESP32-C3 replacement configs for the Eleva 300X and Superior
  6000S**, the two models that had the original (stock C3 module) and a XIAO
  ESP32-S3 replacement but no XIAO C3 one. Wired to the stock module's MCU link
  (pins 27 / 28), RX GPIO5 / TX GPIO4, with builder files and Add device
  templates. The Eleva one works on hardware (above); the Superior one is
  untested. Every Levoit model now offers original,
  XIAO ESP32-C3 and XIAO ESP32-S3 ([#134](https://github.com/tuct/levoit/pull/134))
* **Docs**: Core 400S CORE400S Ctrl V1.2 pads, 5 V from J4 and opening it
  without extensions ([#130](https://github.com/tuct/levoit/pull/130)); flashing
  the Core 400S over the air without opening it, a third-party proof of concept,
  cross-linked from the Core 300S ([#132](https://github.com/tuct/levoit/pull/132));
  Core 200S-P flash header photos ([#133](https://github.com/tuct/levoit/pull/133));
  Philips AC0650 wiring photos and ESP32-S3 pins
  ([#131](https://github.com/tuct/levoit/pull/131), by fgibertoni); a current
  screenshot of the Levoit ESPHome sidebar page ([#125](https://github.com/tuct/levoit/pull/125))

### 2026.11.22 (component 1.7.2)

* **Levoit component [1.7.2](./components/levoit/README.md#change-log)**: Vital
  timer, filter wear, Wi-Fi LED and daytime fan mode fixes, `dark_detected`
  shown the right way round
* **Device configs report their model**: every device config and builder file
  has the `model` text sensor (component 1.7.1); the Philips configs also get
  the `esp_version` sensor. The Levoit ESPHome integration reads both
  ([#108](https://github.com/tuct/levoit/pull/108))
* **Vital 100S / 200S configs in line with each other**: room-size limits
  9–52 m² / 9–87 m², `efficiency_counter` and `dark_detected` added, the Vital
  100S logger at `DEBUG` instead of `VERBOSE`, the Vital 200S stock configs get
  `flash_mode: dio` and `min_version: 2026.6.0` like the 100S
  ([#117](https://github.com/tuct/levoit/pull/117), by wasdennnoch)
* **Vital 100S and Eleva 300X: flash at 80 MHz** (DIO, as before), as the stock
  firmware runs it. This replaces the 40 MHz from 1.7.1: tested at 80 MHz on a
  Vital 100S and a Vital 200S, and the Eleva's stock image headers set DIO at
  80 MHz ([#117](https://github.com/tuct/levoit/pull/117), [#119](https://github.com/tuct/levoit/pull/119))
* **Device builder templates** (`devices/templates.json`) for the Levoit
  ESPHome integration's *Add device*: original ESP, XIAO ESP32-C3, ESP32-C3 and,
  for the Core and Vital models, ESP32-S3 ([#109](https://github.com/tuct/levoit/pull/109),
  [#121](https://github.com/tuct/levoit/pull/121)); S3 needs the integration 0.4.1 or newer
* **S3 configs for the Seeed XIAO ESP32-S3**: the Core 200S / 300S / 400S / 600S
  and Vital 100S / 200S S3 configs use `board: seeed_xiao_esp32s3` instead of the
  generic DevKitC-1. Same GPIO numbers, so existing wiring keeps working; the
  pin lines name the XIAO pads (GPIO4 = D3, GPIO5 = D4, GPIO6 = D5)
  ([#123](https://github.com/tuct/levoit/pull/123))
* **CI**: the builder-file check builds only the devices a PR touches (all of
  them for component changes), up to five files per job
  ([#122](https://github.com/tuct/levoit/pull/122))

### 2026.11.22

* **Levoit component [1.7.1](./components/levoit/README.md#change-log)**: the
  version carries the build commit, a new `model` text sensor, the Everest Air
  set-speed fix, no ESP32-C3 compiler warnings; ESPHome 2026.6.0 or newer
* **`model` text sensor** for `levoit` and `philips`, reporting the configured
  model ([#104](https://github.com/tuct/levoit/pull/104)); the device configs
  get it in the next PR, now that it is released
* **Minimum ESPHome is now 2026.6.0** (CI, READMEs, the esphome-devices configs)
  ([#105](https://github.com/tuct/levoit/pull/105))
* **Vital 100S / Eleva 300X on the stock ESP32-C3-SOLO-1: DIO at 40 MHz again
  with current ESPHome.** The override was set through `platformio_options`,
  which ESPHome's native ESP-IDF build ignores, leaving the board default
  (QIO, 80 MHz) that can fail to boot on that module. They now use
  `esp32: flash_mode: dio` / `flash_frequency: 40MHz` (ESPHome 2026.6.0+) and
  set `min_version: 2026.6.0`; the Vital 100S `_dev` config gets them too
* **C3 / S3 replacement configs** (and the Mini): removed a copied
  `platformio_options` block (`BOARD_HAS_PSRAM`, `qio_opi`, QIO / 80 MHz). It
  only applies to Arduino builds and the board defaults, and produced
  deprecation / ignored warnings
* **One version for the repo.** `philips` now reports the same version as
  `levoit` (from `components/levoit/VERSION`) and has an `esp_version` text
  sensor, e.g. `1.7.1+3fa21c4 esphome` ([#100](https://github.com/tuct/levoit/pull/100))
* **`stable` branch**: a release workflow moves it to every published release,
  so a config can pull the component with `ref: stable` and get releases only
  ([#100](https://github.com/tuct/levoit/pull/100))
* **Builder files follow `stable`** and are checked by CI: the `Builder files`
  workflow fails when one does not match its device yaml / `common.yaml`, and
  compiles every one. New builder files for the Eleva 300X, Everest Air,
  Superior 6000S and Philips AC0650 / AC0950; `make-builder-yaml.ps1` no
  longer garbles `—`, handles the Philips configs and has a `-Check` mode
  ([#101](https://github.com/tuct/levoit/pull/101)). They fetch the component on
  every build (`refresh: always`), so a build right after a release gets it
  ([#102](https://github.com/tuct/levoit/pull/102))
* **Everest Air on a Seeed XIAO ESP32-C3**: `levoit-everest-air-c3.yaml` and its
  builder file, pins D4 / D3 as on a tested unit
  ([#103](https://github.com/tuct/levoit/pull/103))
* **Core 600S:** the README pointed original-ESP users at
  `levoit-core600s-builder-solo-1c.yaml`, which has no `esphome:` section and
  does not validate. It is removed; use `levoit-core600s-builder.yaml`
  ([#101](https://github.com/tuct/levoit/pull/101))

### 2026.11.21

* **Levoit component [1.7.0](./components/levoit/README.md#change-log)** — the
  Eleva 300X, ESPHome 2026.11 support and Ethernet boards
* **New device: Levoit Eleva 300X** (`model: ELEVA300X`) — Vital protocol on
  the stock ESP32-C3, decoded from 19 Saleae captures of the stock firmware:
  fan levels 1–4, auto/sleep, PM1.0/2.5/10 and AQI, mute, AQI ring brightness,
  the MCU-side quiet period (light or time window, with local-time sync),
  adaptive start, dynamic manual/sleep, timer and filter reset. MCU UART on
  GPIO18 / GPIO19, the same ESP32-C3-SOLO-1 module and pins as the Vital
  100S / 200S. Compiles, **not tested on hardware yet**. See
  [devices/levoit-eleva-300x](./devices/levoit-eleva-300x)
  ([#95](https://github.com/tuct/levoit/pull/95))
* **ESPHome 2026.11 compatibility** for both components, still building on the
  minimum 2026.5.3 (@Scags104, [#93](https://github.com/tuct/levoit/pull/93))
  * `format_hex_pretty()` returning a `std::string` was removed in 2026.11; the
    levoit and philips UART logs now use `format_hex_pretty_to()` (available
    since 2026.3)
  * Sprout light: `add_effects()` takes a pointer and a count since 2026.11 and
    keeps the pointer, so the breathing effect table is now a member; older
    releases still get the initializer-list call
* **CI builds every config against the newest ESPHome and the minimum
  (2026.5.3)**, so a fix for a new release cannot silently break older ones
* **Run the CI compile tests locally** with `components/run-compile-tests.sh`
  (macOS / Linux) or `components\run-compile-tests.ps1` (Windows); `min` builds
  against the minimum version in its own venv. See
  [CONTRIBUTING](./CONTRIBUTING.md#ci)
* **Levoit component: Ethernet boards build.** A config without the `wifi`
  component no longer fails on `wifi/wifi_component.h`; the Wi-Fi LED now shows
  the network state on Wi-Fi and Ethernet alike, with a new `test-ethernet`
  compile test (@benedikt-bartscher, [#86](https://github.com/tuct/levoit/pull/86))
* **Vital 100S:** the MCU UART for an added ESP is on test pads TP57 / TP64,
  not on the debug header (@benedikt-bartscher,
  [#87](https://github.com/tuct/levoit/pull/87))
* **Core 200S-P:** the MCU UART pins are swapped compared with the Core 200S,
  and the board should be powered from +5V while flashing (@njanik,
  [#88](https://github.com/tuct/levoit/pull/88))
* **Vital 200S:** a standalone install guide for an added ESP, tested with a
  Seeed XIAO ESP32-C6 on a Vital 200S-P (@bcrook,
  [#90](https://github.com/tuct/levoit/pull/90))
* **Core 200S / 400S:** the two install routes and their serial pads are now
  documented separately (@gemivnet, [#94](https://github.com/tuct/levoit/pull/94))

### 2026.10.25

* **Levoit component [1.6.0](./components/levoit/README.md#change-log)** — the
  Core 200S filter life finally works, and the 1.5.0 attempt at it is reverted.
  Three separate bugs, found with the help of the reports and UART captures in
  [#60](https://github.com/tuct/levoit/issues/60)
  * The per-minute CADR accumulation **truncated to zero below 60 m³/h**, so a
    Core 200S on low or Sleep — and a Sprout on speed 1 — accumulated nothing
    at all and sat at 100% for months
  * A further 25% undercount from a 4-speed divisor on a 3-speed unit, and the
    Superior 6000S lost speeds 5–9 from the calculation entirely
  * ⚠️ **1.5.0 is superseded for the Core 200S**: it read the wrong status byte
    as a percentage, reporting 0.0% on some firmwares and a constant 100% on
    others
  * Status bytes 6 and 7 **swap roles between MCU firmware versions**, so the
    decoder now matches on value rather than position — the full byte map and
    both layouts are in
    [devices/levoit-core200s](./devices/levoit-core200s/README.md)
* **Core 300S: a no-disassembly flashing route.** Added
  [nico202/levoit-core300s-ota-wifi-flash](https://github.com/nico202/levoit-core300s-ota-wifi-flash)
  to the device page — a third-party proof of concept that gets ESPHome onto
  the stock ESP32 by hijacking the VeSync OTA on the LAN, with no teardown and
  no soldering. The teardown section now opens with a table of all three routes
* **Core 400S: board `Core400S_C_V2.2P2.2SP3` confirmed working** on the
  existing config (MCU 2.0.18), so the page lists confirmed revisions rather
  than implying V1.2 is the only one. Plus a warning to keep the backup baud
  low, and a note that the board can be flashed outside the unit
  ([#79](https://github.com/tuct/levoit/issues/79))
* **Vital 100S: an "Install New ESP32" section**, which this page was missing
  entirely — built around an install photo contributed in
  [#72](https://github.com/tuct/levoit/issues/72), showing an external FPC
  antenna and the wiring to the debug header. The auto-mode fan speed reading
  25% at the lowest rate is recorded there as a known issue, with the
  datapoint it most likely comes from

### 2026.09.26

* **Levoit component 1.5.0** — Superior 6000S support, the `filter_low` device
  class fix, and build fixes for optional platforms.
  ⚠️ **Superseded for the Core 200S by 1.6.0**, see above
* **Compile tests in CI.** Both components gained a `tests/` folder of
  self-contained configs, run by GitHub Actions on every pull request that
  touches `components/`. They caught two real build failures on their first run
* **The root README split into focused docs** — it had grown to ~650 lines.
  Device and component specifics moved to their own pages, leaving an overview,
  plus new [CONTRIBUTING.md](./CONTRIBUTING.md), this change log,
  [adding a new device](./docs/adding-a-new-device.md) and
  [capturing a UART dump](./docs/capturing-uart.md)
* **FCC internal photos** documented as a way to check a PCB *before* buying or
  opening a device — most Levoit filings are under grantee
  [`2ARBY`](https://fccid.io/2ARBY) and include photos of the bare board

### 2026.09.12

* Levoit component **1.4.3** — `filter_low` corrected to a `problem` binary
  sensor rather than a `battery` one, so a spent filter shows as a problem in
  Home Assistant
* Added the Silo City Labs ESP32-C6 replacement controller for the non-smart
  **Core 300-P**, which has no Wi-Fi module to convert
* Vital 100S: use `board_build.f_flash` for the 40 MHz override

### 2026.09.11

* **Philips Series 900 — an AC0951 now runs ESPHome.** The MCU↔module protocol
  is decoded and turns out to be the *same* one the
  [`philips`](./components/philips/README.md) component already speaks for the
  AC0650/AC0651 — 115200 8N1, `FE FF` framing, CRC-16/CCITT-FALSE, almost the
  same datapoint map. `model: AC0950` / `AC0951` added; every write frame was
  verified byte-for-byte against logic-analyzer captures before it was flashed
  ([devices/philips-900-series](./devices/philips-900-series))
  * New entities the 900 adds: **child lock**, **beep**, **display brightness**
    (off / low / bright) and a **sleep timer** in hours with a minutes-remaining
    sensor
  * Two values differ from the 600 series: medium fan mode is `0x13` (not
    `0x01`) and the HEPA filter total is 9600 (not 4800)
  * Wiring guide with annotated pads, the 10k pull-up measured on the module's
    reset pin, the XIAO ESP32-C3 pin mapping (`D7` RX / `D10` TX, avoiding the
    C3's strapping pins) and an install walkthrough with photos
  * ⚠️ The **AC0950** is still unverified — every capture and the working
    install are from an AC0951
* **Levoit Superior 6000S humidifier support** — the first non-purifier in the
  repo. It speaks the same MCU protocol as the Levoit air purifiers, so it is a
  new `model: SUPERIOR6000S` on the existing
  [`levoit`](./components/levoit/README.md) component rather than a new one.
  Ported from [Jyers/esphome-projects](https://github.com/Jyers/esphome-projects)
  (thanks [@Jyers](https://github.com/Jyers) for the reverse-engineering)
  ([devices/levoit-superior-6000s](./devices/levoit-superior-6000s))
  * ⚠️ Compiles and its frames match the captures it came from, but **not run on
    hardware here** — nobody in this repo owns a Superior 6000S
* Added a **Humidifiers** section to the overview above, alongside the purifiers
* Fixed a latent build bug in both the `philips` and `levoit` components:
  platform includes were guarded on the generic `USE_SWITCH` / `USE_SENSOR` /
  … macros, which *any* component defines, so a config with an unrelated
  switch/select platform failed to compile

### 2026.09.09

* Added a [Philips Series 900](./devices/philips-900-series) research folder — AC0950 / AC0951: teardown notes, board observations, a reverse-engineering log and a passive both-direction UART sniffer config
* **Module identified: the Series 900 uses an MXCHIP `EMC6069-P`** (Wi-Fi + BLE, FCC ID [`P53-EMC6069`](https://fccid.io/P53-EMC6069)) — *not* an EMW3080, so the LibreTiny reflash route does not carry over. The working plan there is 🔵 *Add ESP*; the MCU protocol is still undecoded

### 2026.09.08

* Levoit component **1.4.1** — compiler-warning cleanup for the ESP-IDF build, plus a `total_runtime` log-label fix (@EdenNelson, #59; details in the [component change log](#change-log---levoit-component))

### 2026.09.07

* Levoit component **1.4.1** — `fan_operating_mode` select, coherent fan mode commands, Core room size round-trip fix, fan-speed fix when leaving a preset, and `auto_profile_room_size_input` (details in the [component change log](#change-log---levoit-component))
* Added "Cloud-free without ESPHome" section — Philips / Versuni MXCHIP models controllable locally over CoAP
* Research note: the MXCHIP EMW3080 is a relabelled Realtek RTL8710BN, a LibreTiny/ESPHome target — so those Philips models may be reflashable rather than needing an added ESP32 (unverified, needs a teardown)
* Overview table reworked: new **Support** column separating in-repo components from external projects, rows grouped by manufacturer
* Removed the `clock_clock` and `lvgl_clock` components — split out into their own repo

### 2026.08.29

* Added MIT License

### 2026.08.13

* Fixed fan speed not being sent when leaving a preset at an unchanged level (@Bleialf, #53)

### 2026.07.20

* LV-PUR 131: added PMS5003 and DHT22 support (@X3NOOO, #52)
* Added `fan_operating_mode` select for dashboards that don't render fan presets (@EdenNelson, #50)

### 2026.07.04

* Added Levoit LV-PUR 131 support (@X3NOOO, #51)
* Fixed Core room size round trip (@EdenNelson, #46)
* Made Manual/Auto fan mode commands coherent (@EdenNelson, #48)

### 2026.06.20 

* Added Philips Series 600 Support
* Rework started to esphome hacked air purifiers from free levoit project
* added Links to Ikea hacks

### 2026.06.14

* Added Levoit Everest Air via Levoit component 
